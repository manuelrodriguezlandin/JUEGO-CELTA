// The zones of the castro on the ground. See LethesZones.h.
#include "LethesZones.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "GalSimTypes.h"
#include "LethesPlaces.h"

namespace LethesZoneRules
{
	constexpr double CellCm = 200.0;       // "losa_m" of the manifest of Solares
	constexpr double HalfDepthCm = 60000.0; // the relief spans some 300 m
	constexpr int32 Field = 0;             // GALSIM_ZONE_FIELD
	constexpr uint8 Open = 255;
	constexpr uint8 Tomorrow = 130;

	// The cells whose centre is inside a ring, a row at a time.
	template <class T>
	void Fill(const TArray<FVector2D>& Ring, const FBox2D& Crop, int32 Across, int32 Down, T Do)
	{
		for (int32 Row = 0; Row < Down && Ring.Num() >= 3; ++Row)
		{
			const double Y = Crop.Min.Y + (Row + 0.5) * CellCm;
			TArray<double> Cuts;
			for (int32 I = 0, J = Ring.Num() - 1; I < Ring.Num(); J = I++)
			{
				if ((Ring[I].Y > Y) != (Ring[J].Y > Y))
				{
					Cuts.Add((Ring[J].X - Ring[I].X) * (Y - Ring[I].Y) / (Ring[J].Y - Ring[I].Y) + Ring[I].X);
				}
			}
			Cuts.Sort();
			for (int32 Pair = 0; Pair + 1 < Cuts.Num(); Pair += 2)
			{
				const int32 From = FMath::Max(FMath::CeilToInt32((Cuts[Pair] - Crop.Min.X) / CellCm - 0.5), 0);
				const int32 To = FMath::Min(FMath::CeilToInt32((Cuts[Pair + 1] - Crop.Min.X) / CellCm - 0.5), Across);
				for (int32 Column = From; Column < To; ++Column)
				{
					Do(Row * Across + Column);
				}
			}
		}
	}
}

ALethesZones::ALethesZones()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

void ALethesZones::LoadParcels(TArray<TPair<FName, TArray<FVector2D>>>& Out, TArray<uint8>& Codes) const
{
	// "parcelas" of game/Fuentes/Campos/manifiesto.json: the field of a house ("campo", from 1) in two or three parts.
	FString Text;
	TSharedPtr<FJsonObject> Root;
	const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Campos"), TEXT("manifiesto.json"));
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() ||
		!Root->TryGetArrayField(TEXT("parcelas"), List) || List == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: sin las parcelas de game/Fuentes/Campos/manifiesto.json; los campos se pintan enteros"));
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
		FString Site;
		int32 Field = 0;
		int32 Part = 0;
		const TArray<TSharedPtr<FJsonValue>>* Ring = nullptr;
		if (!Record.IsValid() || !Record->TryGetStringField(TEXT("sitio"), Site) || !Record->TryGetNumberField(TEXT("campo"), Field) ||
			!Record->TryGetNumberField(TEXT("parte"), Part) || !Record->TryGetArrayField(TEXT("contorno_cm"), Ring) || Ring == nullptr)
		{
			continue;
		}
		TArray<FVector2D> Corners;
		for (const TSharedPtr<FJsonValue>& Corner : *Ring)
		{
			const TArray<TSharedPtr<FJsonValue>>* XY = nullptr;
			if (Corner.IsValid() && Corner->TryGetArray(XY) && XY != nullptr && XY->Num() >= 2)
			{
				Corners.Add(FVector2D((*XY)[0]->AsNumber(), (*XY)[1]->AsNumber()));
			}
		}
		Out.Emplace(FName(*Site), MoveTemp(Corners));
		Codes.Add(static_cast<uint8>((Field << 3) | (Part & 7)));
	}
}

void ALethesZones::Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesZoneRules;
	bLaid = true;
	const double Start = FPlatformTime::Seconds();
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
	TArray<TPair<FName, TArray<FVector2D>>> Rings;
	TArray<uint8> Codes;
	LoadParcels(Rings, Codes);
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		const int32 Site = Snapshot.SiteLabels.IndexOfByKey(Rings[Index].Key);
		if (Site != INDEX_NONE)
		{
			Fill(Rings[Index].Value, Crop, Across, Down, [this, Site, &Codes, Index](int32 Cell)
			{
				Sites[Cell] = static_cast<uint8>(Site + 1);
				Parcels[Cell] = Codes[Index];
			});
		}
	}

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
	UE_LOG(LogTemp, Log, TEXT("Lethes: zonas en el suelo, %d sitios y %d parcelas, %d de %d celdas, %.0f ms"), Order.Num(), Rings.Num(), Used,
		Sites.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

void ALethesZones::Show(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesZoneRules;
	if (!bLaid)
	{
		if (Snapshot.SiteLabels.Num() == 0 || !Places.IsLoaded())
		{
			return;
		}
		Lay(Snapshot, Places);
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
