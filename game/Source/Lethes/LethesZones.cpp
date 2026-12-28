// The zones of the castro on the ground. See LethesZones.h.
#include "LethesZones.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "GalSimTypes.h"
#include "LethesFields.h"
#include "LethesPlaces.h"

namespace LethesZoneRules
{
	constexpr double CellCm = LethesFieldLand::CellCm;
	constexpr double HalfDepthCm = 60000.0; // the relief spans some 300 m
	constexpr int32 Field = 0;             // GALSIM_ZONE_FIELD
	constexpr uint8 Open = 255;
	constexpr uint8 Tomorrow = 130;

	// The cells of the crop inside a ring.
	template <class T>
	void Fill(const TArray<FVector2D>& Ring, const FBox2D& Crop, int32 Across, int32 Down, T Do)
	{
		LethesFieldLand::Cells(Ring, Crop.Min, [Across, Down, &Do](int32 Column, int32 Row)
		{
			if (Column >= 0 && Row >= 0 && Column < Across && Row < Down)
			{
				Do(Row * Across + Column);
			}
		});
	}
}

ALethesZones::ALethesZones()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

void FLethesSiteCells::Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesZoneRules;
	Crop = Places.CropCm();
	Across = FMath::RoundToInt32(Crop.GetSize().X / CellCm);
	Down = FMath::RoundToInt32(Crop.GetSize().Y / CellCm);
	Sites.SetNumZeroed(Across * Down);
	Parcels.SetNumZeroed(Across * Down);
	// The largest first: where two areas meet, the small one (a field in the edge of the wood) is seen.
	TArray<TPair<double, int32>> Order;
	for (int32 Site = 0; Site < Snapshot.SiteLabels.Num() && Site < 255; ++Site)
	{
		const FLethesArea* Area = Places.Site(Snapshot.SiteLabels[Site]);
		if (Area != nullptr && !Area->bOutsideCrop && Area->PolygonCm.Num() >= 3)
		{
			Order.Emplace(FBox2D(Area->PolygonCm).GetArea(), Site);
		}
	}
	Order.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key != B.Key ? A.Key > B.Key : A.Value < B.Value; });
	TArray<uint8> Before;
	for (const TPair<double, int32>& Entry : Order)
	{
		const FLethesArea& Area = *Places.Site(Snapshot.SiteLabels[Entry.Value]);
		Before = Sites;
		Fill(Area.PolygonCm, Crop, Across, Down, [this, &Entry](int32 Cell) { Sites[Cell] = static_cast<uint8>(Entry.Value + 1); });
		for (const TArray<FVector2D>& Hole : Area.HolesCm)
		{
			Fill(Hole, Crop, Across, Down, [this, &Before](int32 Cell) { Sites[Cell] = Before[Cell]; });
		}
	}
	const TArray<FLethesParcel>& Land = LethesFieldLand::Parcels();
	for (const FLethesParcel& Parcel : Land)
	{
		const int32 Site = Snapshot.SiteLabels.IndexOfByKey(Parcel.Site);
		const uint8 Code = static_cast<uint8>((Parcel.Field << 3) | (Parcel.Part & 7));
		if (Site != INDEX_NONE)
		{
			Fill(Parcel.RingCm, Crop, Across, Down, [this, Site, Code](int32 Cell)
			{
				Sites[Cell] = static_cast<uint8>(Site + 1);
				Parcels[Cell] = Code;
			});
		}
	}
	Used = Order.Num();
}

void ALethesZones::Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesZoneRules;
	bLaid = true;
	const double Start = FPlatformTime::Seconds();
	FLethesSiteCells Land;
	Land.Lay(Snapshot, Places);
	Crop = Land.Crop;
	Across = Land.Across;
	Down = Land.Down;
	Sites = MoveTemp(Land.Sites);
	Parcels = MoveTemp(Land.Parcels);

	// The veil lies on the ground: not on the plants that stand on it.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> Plants(*It);
		for (UInstancedStaticMeshComponent* Component : Plants)
		{
			Component->SetReceivesDecals(false);
		}
	}

	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Solares/M_Lethes_Pintar.M_Lethes_Pintar"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	Mask = UTexture2D::CreateTransient(Across, Down, PF_B8G8R8A8);
	if (Material == nullptr || Mask == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Solares/M_Lethes_Pintar (tools/unreal/cabanas.ps1 -Solo Solares, docs/tareas-pc.md 3.30)"));
		return;
	}
	Mask->SRGB = false;
	Mask->Filter = TF_Nearest;
	Mask->AddressX = TA_Clamp;
	Mask->AddressY = TA_Clamp;
	Mask->NeverStream = true;
	Paint = UMaterialInstanceDynamic::Create(Material, this);
	Paint->SetTextureParameterValue(TEXT("Mascara"), Mask);
	// Thrown downwards, with U (its Z) to the east and V (its Y) to the south, as LethesTracks has it.
	Veil = NewObject<UDecalComponent>(this);
	Veil->SetupAttachment(RootComponent);
	Veil->DecalSize = FVector(HalfDepthCm, Crop.GetSize().Y * 0.5, Crop.GetSize().X * 0.5);
	Veil->SetFadeScreenSize(0.0f);
	Veil->SetWorldLocationAndRotation(FVector(Crop.GetCenter().X, Crop.GetCenter().Y, 30000.0),
		FMatrix(FVector(0.0, 0.0, -1.0), FVector(0.0, 1.0, 0.0), FVector(1.0, 0.0, 0.0), FVector::ZeroVector).Rotator());
	Veil->SetDecalMaterial(Paint);
	Veil->SetVisibility(false);
	Veil->RegisterComponent();
	int32 Used = 0;
	for (const uint8 Site : Sites)
	{
		Used += Site != 0 ? 1 : 0;
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: zonas en el suelo, %d sitios y %d parcelas, %d de %d celdas, %.0f ms"), Land.Used, LethesFieldLand::Parcels().Num(), Used,
		Sites.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

void ALethesZones::Prepare(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	if (!bLaid && Snapshot.SiteLabels.Num() > 0 && Places.IsLoaded())
	{
		Lay(Snapshot, Places);
		Hide();
	}
}

void ALethesZones::Show(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesZoneRules;
	Prepare(Snapshot, Places);
	if (!bLaid)
	{
		return;
	}
	if (Veil == nullptr)
	{
		return;
	}
	// By site, the kind drawn (the lowest code: the pasture before the wood) and whether it is open or for tomorrow;
	// by site and field, the same for its parcels.
	TArray<uint32> Now;
	const int32 Count = Snapshot.SiteLabels.Num();
	Now.SetNumZeroed(Count * 33);
	const auto Mark = [&Now](int32 Slot, int32 Kind, uint8 How)
	{
		const uint32 Was = Now[Slot];
		if (Was == 0 || static_cast<int32>(Was >> 8) > Kind + 1 || (static_cast<int32>(Was >> 8) == Kind + 1 && (Was & 0xFF) < How))
		{
			Now[Slot] = (static_cast<uint32>(Kind + 1) << 8) | How;
		}
	};
	for (const FGalSimZone& Zone : Snapshot.Zones.Zones)
	{
		if (Zone.Kind != Field && Zone.Site < Count)
		{
			Mark(Zone.Site * 33 + 32, Zone.Kind, Zone.Id != 0 ? Open : Tomorrow);
		}
	}
	for (const FGalSimMountainNode& Node : Snapshot.Mountain)
	{
		if (Node.Kind == EGalSimNode::Field && Node.House != 0 && Node.Site < Count && Node.Index < 31)
		{
			Mark(Node.Site * 33 + Node.Index + 1, Field, Open);
		}
	}
	if (Now != Painted)
	{
		Painted = Now;
		FTexture2DMipMap& Mip = Mask->GetPlatformData()->Mips[0];
		FColor* Texels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
		for (int32 Cell = 0; Cell < Sites.Num(); ++Cell)
		{
			const int32 Site = Sites[Cell] - 1;
			const int32 Slot = Site < 0 ? 0 : Site * 33 + (Parcels[Cell] != 0 ? FMath::Min(Parcels[Cell] >> 3, 31) : 32);
			const uint32 What = Site < 0 ? 0 : Now[Slot];
			Texels[Cell] = FColor(Sites[Cell], static_cast<uint8>(What >> 8), static_cast<uint8>(What & 0xFF), Parcels[Cell]);
		}
		Mip.BulkData.Unlock();
		Mask->UpdateResource();
	}
	Veil->SetVisibility(true);
}

void ALethesZones::Hide()
{
	if (Veil != nullptr)
	{
		Veil->SetVisibility(false);
	}
}

void ALethesZones::SetOver(int32 Site)
{
	if (Paint != nullptr)
	{
		Paint->SetScalarParameterValue(TEXT("Encima"), static_cast<float>(Site + 1));
	}
}

int32 ALethesZones::SiteAt(const FVector2D& GroundCm) const
{
	const int32 Column = FMath::FloorToInt32((GroundCm.X - Crop.Min.X) / LethesZoneRules::CellCm);
	const int32 Row = FMath::FloorToInt32((GroundCm.Y - Crop.Min.Y) / LethesZoneRules::CellCm);
	return bLaid && Column >= 0 && Row >= 0 && Column < Across && Row < Down ? Sites[Row * Across + Column] - 1 : -1;
}
