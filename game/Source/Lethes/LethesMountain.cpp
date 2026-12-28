// The mountain through the years. See LethesMountain.h.
#include "LethesMountain.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "GalSimTypes.h"
#include "LethesFields.h"
#include "LethesGround.h"
#include "LethesPlaces.h"
#include "LethesSmoke.h"
#include "LethesZones.h"

namespace LethesMountainRules
{
	constexpr double CellCm = LethesFieldLand::CellCm;
	constexpr double HalfDepthCm = 60000.0;
	// tools/unreal/monte_crear.py: a height of 1 (as baked) is 204 of 255.
	constexpr double HeightRange = 1.25;
	constexpr double BlackShare = 0.6;   // under it, what is left of the burn is green, not black
	constexpr int32 GreenDays = 100;     // since the burn: the new green has faded into the rest
	constexpr double BurntHeight = 0.38; // the black sticks that stay up
	constexpr double FireFrom = 0.12;    // of the afternoon: the crew has got there and lights it
	constexpr double FireTo = 0.9;
	constexpr int32 Steps = 64;          // of the front, for the flames
	constexpr int32 FlamesEach = 240;    // in a step; two steps are alight
	constexpr int32 ColumnsEach = 6;     // of smoke, on each patch that burns
	const TCHAR* const Scrub[] = {TEXT("tojo"), TEXT("xesta"), TEXT("brezo"), TEXT("brecina"), TEXT("helecho"), TEXT("zarza")};

	// How tall the scrub stands after so many days without work, over the baked one (closed scrub, stage 3): the ages of
	// monte.md 3.1 (bramble within the year, gorse from the second, closed at four to eight).
	double HeightAfter(int32 Days)
	{
		static const FVector2D Ages[] = {{0.0, 0.2}, {240.0, 0.4}, {730.0, 0.72}, {1500.0, 1.0}, {2900.0, 1.2}};
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Ages); ++Index)
		{
			if (Days < Ages[Index].X)
			{
				return FMath::Lerp(Ages[Index - 1].Y, Ages[Index].Y, (Days - Ages[Index - 1].X) / (Ages[Index].X - Ages[Index - 1].X));
			}
		}
		return Ages[UE_ARRAY_COUNT(Ages) - 1].Y;
	}

	uint8 Code(double Height)
	{
		return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Height / HeightRange * 255.0), 0, 255));
	}

	double Own(int32 A, int32 B)
	{
		return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(A), static_cast<uint32>(B)));
	}
}

ALethesMountain::ALethesMountain()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	Flames = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Flames"));
	Flames->SetupAttachment(RootComponent);
	Flames->SetMobility(EComponentMobility::Movable);
	Flames->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flames->SetCanEverAffectNavigation(false);
	Flames->SetCastShadow(false);
	Flames->bAffectDistanceFieldLighting = false;
	Flames->SetNumCustomDataFloats(1); // its seed
}

bool ALethesMountain::Follows(const UInstancedStaticMeshComponent& Plants)
{
	const FString Name = Plants.GetStaticMesh() != nullptr ? Plants.GetStaticMesh()->GetName() : FString();
	for (const TCHAR* Key : LethesMountainRules::Scrub)
	{
		if (Name == FString(TEXT("SM_Arbol_")) + Key)
		{
			UTexture* Any = nullptr;
			const UMaterialInterface* Material = Plants.GetMaterial(Plants.GetNumMaterials() - 1);
			return Material != nullptr && Material->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("Monte")), Any);
		}
	}
	return false;
}

FVector ALethesMountain::CellCm(int32 Cell) const
{
	return FVector(Crop.Min.X + (Cell % Across + 0.5) * LethesMountainRules::CellCm, Crop.Min.Y + (Cell / Across + 0.5) * LethesMountainRules::CellCm, 0.0);
}

void ALethesMountain::Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	using namespace LethesMountainRules;
	bLaid = true;
	const double Start = FPlatformTime::Seconds();
	FLethesSiteCells Land;
	Land.Lay(Snapshot, Places);
	Crop = Land.Crop;
	Across = Land.Across;
	Down = Land.Down;
	Cells.Init(FColor(0, Code(1.0), Code(1.0), 0), Across * Down);

	// The cells of each site, without its fields, shared out among its patches by their distance from the croa (the first
	// one is the nearest: "junto_casas" of zonas.json), and those of each field.
	TMap<int32, TArray<int32>> OfSite;
	TMap<int32, TArray<int32>> OfField;
	for (int32 Cell = 0; Cell < Land.Sites.Num(); ++Cell)
	{
		const int32 Site = Land.Sites[Cell] - 1;
		if (Site < 0)
		{
			continue;
		}
		if (Land.Parcels[Cell] != 0)
		{
			OfField.FindOrAdd(Site << 8 | (Land.Parcels[Cell] >> 3)).Add(Cell);
		}
		else
		{
			OfSite.FindOrAdd(Site).Add(Cell);
		}
	}
	for (TPair<int32, TArray<int32>>& Pair : OfSite)
	{
		Pair.Value.Sort([this](int32 A, int32 B)
		{
			const double Far = CellCm(A).SizeSquared2D() - CellCm(B).SizeSquared2D();
			return Far != 0.0 ? Far < 0.0 : A < B;
		});
	}
	for (const FGalSimMountainNode& Node : Snapshot.Mountain)
	{
		if (Node.Kind == EGalSimNode::Path)
		{
			continue;
		}
		FNode& One = Nodes.AddDefaulted_GetRef();
		One.bField = Node.Kind == EGalSimNode::Field;
		One.Site = Node.Site;
		One.Key = Node.Site << 8 | Node.Index << 1 | (One.bField ? 1 : 0);
		One.From = Snapshot.SiteWorkPointsCm.IsValidIndex(Node.Site) ? Snapshot.SiteWorkPointsCm[Node.Site] : FVector::ZeroVector;
		if (One.bField)
		{
			if (const TArray<int32>* Mine = OfField.Find(Node.Site << 8 | (Node.Index + 1)))
			{
				One.Cells = *Mine;
			}
		}
		else if (const TArray<int32>* All = OfSite.Find(Node.Site))
		{
			const int32 Count = FMath::Max(Node.Count, 1);
			const int32 First = static_cast<int32>(static_cast<int64>(All->Num()) * Node.Index / Count);
			const int32 Last = static_cast<int32>(static_cast<int64>(All->Num()) * (Node.Index + 1) / Count);
			One.Cells.Append(All->GetData() + First, Last - First);
		}
		One.bOutside = One.Cells.Num() == 0;
		if (One.bOutside || One.bField)
		{
			continue;
		}
		// The woods are never burnt on purpose: the fire gets in from the side of the castro, late (the second half of the afternoon).
		One.bLate = Node.Kind == EGalSimNode::Wood;
		if (One.bLate)
		{
			One.From = FVector(CellCm(One.Cells[0]).X, CellCm(One.Cells[0]).Y, One.From.Z);
		}
		// The fire spreads from the crew, with tongues: not a ring drawn with a compass.
		const FVector From = One.From;
		TMap<int32, double> When;
		When.Reserve(One.Cells.Num());
		for (const int32 Cell : One.Cells)
		{
			const FVector At = CellCm(Cell);
			const double Tongue = 1.0 + 0.22 * FMath::Sin(At.X * 0.00071 + 2.1 * FMath::Sin(At.Y * 0.00043)) + 0.13 * FMath::Sin(At.Y * 0.0019 + At.X * 0.0011);
			When.Add(Cell, FVector::Dist2D(At, From) * Tongue + 500.0 * Own(Cell, 5));
		}
		One.Cells.Sort([&When](int32 A, int32 B)
		{
			const double WhenA = When[A];
			const double WhenB = When[B];
			return WhenA != WhenB ? WhenA < WhenB : A < B;
		});
	}

	Mask = UTexture2D::CreateTransient(Across, Down, PF_B8G8R8A8);
	if (Mask == nullptr)
	{
		return;
	}
	Mask->SRGB = false;
	Mask->Filter = TF_Bilinear;
	Mask->AddressX = TA_Clamp;
	Mask->AddressY = TA_Clamp;
	Mask->NeverStream = true;
	const FLinearColor Frame(static_cast<float>(Crop.Min.X), static_cast<float>(Crop.Min.Y), static_cast<float>(Crop.GetSize().X), static_cast<float>(Crop.GetSize().Y));
	const auto Take = [this, &Frame](UMaterialInstanceDynamic* Paint)
	{
		Paint->SetTextureParameterValue(TEXT("Monte"), Mask);
		Paint->SetVectorParameterValue(TEXT("Recorte"), Frame);
		Paints.Add(Paint);
	};
	int32 Kinds = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> Plants(*It);
		for (UInstancedStaticMeshComponent* Component : Plants)
		{
			if (Component == Flames)
			{
				continue;
			}
			// What lies on the ground lies under the plants (as LethesZones has it), but for the turf.
			if (Follows(*Component))
			{
				Component->SetReceivesDecals(false);
				++Kinds;
				for (int32 Slot = 0; Slot < Component->GetNumMaterials(); ++Slot)
				{
					Take(Component->CreateDynamicMaterialInstance(Slot));
				}
			}
		}
	}
	UMaterialInterface* Burnt = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Monte/M_Lethes_Quemado.M_Lethes_Quemado"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInterface* Fire = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Monte/M_Lethes_Llama.M_Lethes_Llama"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Burnt == nullptr || Fire == nullptr || Plane == nullptr || Kinds == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Monte, or the scrub does not follow it (tools/unreal/cabanas.ps1 -Solo Monte,Arboles, docs/tareas-pc.md 3.40)"));
	}
	if (Burnt != nullptr)
	{
		Ground = NewObject<UDecalComponent>(this);
		Ground->SetupAttachment(RootComponent);
		Ground->DecalSize = FVector(HalfDepthCm, Crop.GetSize().Y * 0.5, Crop.GetSize().X * 0.5);
		Ground->SetFadeScreenSize(0.0f);
		Ground->SetSortOrder(-10); // under the veil of the zones and the footprints
		Ground->SetWorldLocationAndRotation(FVector(Crop.GetCenter().X, Crop.GetCenter().Y, 30000.0),
			FMatrix(FVector(0.0, 0.0, -1.0), FVector(0.0, 1.0, 0.0), FVector(1.0, 0.0, 0.0), FVector::ZeroVector).Rotator());
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Burnt, this);
		Take(Paint);
		Ground->SetDecalMaterial(Paint);
		Ground->SetVisibility(false);
		Ground->RegisterComponent();
	}
	if (Fire != nullptr && Plane != nullptr)
	{
		Flames->SetStaticMesh(Plane);
		Flames->SetMaterial(0, Fire);
	}
	int32 Inside = 0;
	for (const FNode& One : Nodes)
	{
		Inside += One.bOutside ? 0 : 1;
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: monte, %d trozos, bosques y campos (%d en el recorte), %d especies de mata; %.0f ms"), Nodes.Num(), Inside, Kinds,
		(FPlatformTime::Seconds() - Start) * 1000.0);
}

void ALethesMountain::Forget()
{
	Idle.Reset();
	FieldBurnt.Reset();
	SeenDay = -1;
	Glow = 0.0;
	Columns.Reset();
}

void ALethesMountain::Test(int32 Mode, int32 Days, double Share)
{
	TestMode = Mode;
	TestDays = Days;
	TestShare = Share;
	bRepaint = true;
}

bool ALethesMountain::GetFire(FVector& Out) const
{
	for (int32 Index = 0; Index < ColumnsTo.Num() && Index < Columns.Num(); ++Index)
	{
		if (Crop.IsInside(FVector2D(ColumnsTo[Index].X, ColumnsTo[Index].Y)))
		{
			Out = ColumnsTo[Index];
			return true;
		}
	}
	return false;
}

void ALethesMountain::Paint(const FGalSimSnapshot& Snapshot)
{
	using namespace LethesMountainRules;
	const int32 Today = Snapshot.Date.DaysElapsed;
	TArray<FColor> Now;
	Now.Init(FColor(0, Code(1.0), Code(1.0), 0), Across * Down);
	Burning.Reset();
	bool bAnyBurnt = false;
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FNode& Mine = Nodes[Index];
		const FGalSimMountainNode* Node = Snapshot.Mountain.FindByPredicate([&Mine](const FGalSimMountainNode& One)
		{
			return One.Kind != EGalSimNode::Path && (One.Kind == EGalSimNode::Field) == Mine.bField && (One.Site << 8 | One.Index << 1 | (Mine.bField ? 1 : 0)) == Mine.Key;
		});
		if (Node == nullptr)
		{
			continue;
		}
		const bool bWood = Node->Kind == EGalSimNode::Wood;
		int32 Since = Node->LastBurnDay >= 0 ? Today - Node->LastBurnDay : -1;
		int32 Days = Node->IdleDays;
		bool bBlack = Node->bBlack;
		if (Mine.bField && Node->bBurnt)
		{
			// The core does not date it: from the day it is first seen, unless it was already so when the game began.
			const int32* First = FieldBurnt.Find(Mine.Key);
			const int32 Day = First != nullptr ? *First : FieldBurnt.Add(Mine.Key, SeenDay >= 0 ? Today : -GreenDays);
			Since = Today - Day;
			bBlack = Since < 20;
		}
		else if (Mine.bField)
		{
			FieldBurnt.Remove(Mine.Key);
		}
		if (TestMode != 0 && !Mine.bField && !bWood)
		{
			Since = TestMode == 1 ? TestDays : -1;
			Days = TestDays;
			bBlack = Since >= 0 && Since < 20;
		}
		const double Before = bWood ? 1.0 : HeightAfter(Idle.Contains(Mine.Key) ? Idle[Mine.Key] : 365);
		if (Since != 0 && TestMode == 0)
		{
			Idle.Add(Mine.Key, Node->IdleDays);
		}
		if (Since == 0)
		{
			Burning.Add(Index);
		}
		// A field a house works has no scrub.
		double After = Mine.bField && Node->House != 0 ? 0.0 : bWood ? 1.0 : HeightAfter(Days);
		double Burnt = 0.0;
		if (bBlack)
		{
			After = FMath::Min(After, BurntHeight);
			Burnt = 1.0;
		}
		else if (Since >= 0 && Since < GreenDays && !(Mine.bField && Node->House != 0))
		{
			Burnt = BlackShare * (1.0 - static_cast<double>(FMath::Max(Since - 20, 0)) / (GreenDays - 20));
		}
		bAnyBurnt = bAnyBurnt || Burnt > 0.0;
		FColor Colour(0, Code(After), Code(Since == 0 ? Before : After), static_cast<uint8>(FMath::RoundToInt32(Burnt * 255.0)));
		for (int32 Rank = 0; Rank < Mine.Cells.Num(); ++Rank)
		{
			Colour.R = Since == 0 ? static_cast<uint8>((Mine.bLate ? 128 : 2) + static_cast<int64>(Rank) * (Mine.bLate ? 127 : 253) / Mine.Cells.Num()) : 0;
			Now[Mine.Cells[Rank]] = Colour;
		}
	}
	SeenDay = Today;
	if (Burning.Num() == 0)
	{
		Glow = 0.0; // yesterday's smoke has gone in the night
	}
	if (Ground != nullptr)
	{
		Ground->SetVisibility(bAnyBurnt);
	}
	if (bPainted && Now == Cells)
	{
		return;
	}
	bPainted = true;
	bool bGroundChanged = Burning.Num() > 0; // the turf minds only the black, not the scrub that grows a little each day
	for (int32 Cell = 0; Cell < Now.Num() && !bGroundChanged; ++Cell)
	{
		bGroundChanged = Now[Cell].A != Cells[Cell].A && (Now[Cell].A > BlackShare * 255.0 || Cells[Cell].A > BlackShare * 255.0);
	}
	Version += bGroundChanged ? 1 : 0;
	Cells = MoveTemp(Now);
	FTexture2DMipMap& Mip = Mask->GetPlatformData()->Mips[0];
	FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Cells.GetData(), Cells.Num() * sizeof(FColor));
	Mip.BulkData.Unlock();
	Mask->UpdateResource();
	if (Burning.Num() > 0)
	{
		for (const int32 Index : Burning)
		{
			UE_LOG(LogTemp, Log, TEXT("Lethes: monte, dia %d: arde %s (%d celdas%s)"), Today, Snapshot.SiteLabels.IsValidIndex(Nodes[Index].Site) ? *Snapshot.SiteLabels[Nodes[Index].Site].ToString() : TEXT("?"),
				Nodes[Index].Cells.Num(), Nodes[Index].bOutside ? TEXT(", fuera del recorte: solo su humo") : TEXT(""));
		}
	}
}

void ALethesMountain::Sync(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
	if (!bLaid)
	{
		if (Snapshot.SiteLabels.Num() == 0 || Snapshot.Mountain.Num() == 0 || !Places.IsLoaded())
		{
			return;
		}
		Lay(Snapshot, Places);
		bRepaint = true;
	}
	if (Mask != nullptr && (bRepaint || Snapshot.Date.DaysElapsed != SeenDay))
	{
		bRepaint = false;
		Paint(Snapshot);
		FlameStep = -2; // the flames are placed again
	}
}

double ALethesMountain::BurntAt(double X, double Y) const
{
	using namespace LethesMountainRules;
	const int32 Column = Across > 0 ? FMath::FloorToInt32((X - Crop.Min.X) / LethesMountainRules::CellCm) : -1;
	const int32 Row = Across > 0 ? FMath::FloorToInt32((Y - Crop.Min.Y) / LethesMountainRules::CellCm) : -1;
	if (Column < 0 || Row < 0 || Column >= Across || Row >= Down)
	{
		return 0.0;
	}
	const FColor& Cell = Cells[Row * Across + Column];
	return Cell.R / 255.0 <= Front ? FMath::Max(Cell.A / 255.0 - BlackShare, 0.0) / (1.0 - BlackShare) : 0.0;
}

double ALethesMountain::BurntBefore(const FVector& Eyes, const FRotator& Looking) const
{
	if (Ground == nullptr || !Ground->IsVisible())
	{
		return 0.0;
	}
	// Where the middle of the view and the ground below it meet the ground, near enough.
	const double High = FMath::Max(Eyes.Z - LethesGround::Z(GetWorld(), Eyes.X, Eyes.Y, Eyes.Z - 200.0, this), 100.0);
	double Sum = 0.0;
	for (const double Lower : {0.0, 14.0, 28.0})
	{
		for (const double Side : {-22.0, 0.0, 22.0})
		{
			const double Angle = FMath::DegreesToRadians(FMath::Clamp(-Looking.Pitch + Lower, 4.0, 85.0));
			const FVector At = Eyes + FRotator(0.0, Looking.Yaw + Side, 0.0).Vector() * FMath::Min(High / FMath::Tan(Angle), 60000.0);
			Sum += BurntAt(At.X, At.Y) / 9.0;
		}
	}
	return Sum;
}

void ALethesMountain::PlaceFlames(int32 Step)
{
	using namespace LethesMountainRules;
	TArray<FTransform> Where;
	TArray<float> Seeds;
	ColumnsTo.Reset();
	for (const int32 Index : Burning)
	{
		const FNode& Mine = Nodes[Index];
		if (Mine.bOutside)
		{
			for (int32 One = 0; One < ColumnsEach; ++One)
			{
				const double Way = One * 2.0 * UE_DOUBLE_PI / ColumnsEach;
				ColumnsTo.Add(Mine.From + FVector(FMath::Cos(Way), FMath::Sin(Way), 0.0) * 9000.0);
			}
			continue;
		}
		const int32 Wide = FMath::Max(Mine.Cells.Num() / Steps, 1);
		const int32 At0 = Mine.bLate && Step < Steps ? (Step - Steps / 2) * 2 : Step;
		if (At0 < 0)
		{
			continue; // the fire has not got there yet
		}
		const int32 First = FMath::Clamp(At0 * Wide, 0, FMath::Max(Mine.Cells.Num() - Wide, 0));
		// Two steps alight: what has just been reached and what is dying down behind.
		const int32 Share = FMath::Clamp(FlamesEach * Wide / 800, 12, FlamesEach);
		for (int32 Behind = 0; Behind < 2 && Step < Steps; ++Behind)
		{
			for (int32 Flame = 0; Flame < Share; ++Flame)
			{
				const int32 Rank = First - Behind * Wide + static_cast<int32>(Own(Flame + Behind * 1000, Step - Behind + Index * 101) * Wide);
				if (!Mine.Cells.IsValidIndex(Rank))
				{
					continue;
				}
				FVector At = CellCm(Mine.Cells[Rank]);
				At.Z = LethesGround::Z(GetWorld(), At.X, At.Y, Mine.From.Z, this);
				const double Size = FMath::Lerp(0.9, 2.3, FMath::Square(Own(Rank, 3))) * (Behind == 0 ? 1.0 : 0.55);
				Where.Emplace(FQuat::Identity, At, FVector(Size));
				Seeds.Add(static_cast<float>(Own(Rank, 4)));
			}
		}
		for (int32 One = 0; One < ColumnsEach; ++One)
		{
			const double Wanted = One * 2.0 * UE_DOUBLE_PI / ColumnsEach - UE_DOUBLE_PI;
			double Best = UE_DOUBLE_BIG_NUMBER;
			FVector Foot = Mine.From;
			for (int32 Rank = First; Rank < FMath::Min(First + Wide, Mine.Cells.Num()); Rank += 7)
			{
				const FVector At = CellCm(Mine.Cells[Rank]);
				const double Off = FMath::Abs(FMath::FindDeltaAngleRadians(FMath::Atan2(At.Y - Mine.From.Y, At.X - Mine.From.X), Wanted));
				if (Off < Best)
				{
					Best = Off;
					Foot = At;
				}
			}
			Foot.Z = LethesGround::Z(GetWorld(), Foot.X, Foot.Y, Mine.From.Z, this);
			ColumnsTo.Add(Foot);
		}
	}
	Flames->ClearInstances();
	if (Where.Num() > 0 && Flames->GetStaticMesh() != nullptr)
	{
		Flames->AddInstances(Where, false, true);
		for (int32 Flame = 0; Flame < Seeds.Num(); ++Flame)
		{
			Flames->SetCustomDataValue(Flame, 0, Seeds[Flame], false);
		}
		Flames->MarkRenderStateDirty();
	}
	if (Columns.Num() != ColumnsTo.Num())
	{
		Columns = ColumnsTo;
	}
}

void ALethesMountain::Burn(int32 Phase, float Share, const FVector& Eyes, bool bWindy, const FLinearColor& Light, float DeltaSeconds)
{
	using namespace LethesMountainRules;
	if (Mask == nullptr)
	{
		return;
	}
	// The crew lights it once it is there and has it out before the evening.
	double Now = Phase < 1 ? 0.0 : Phase > 1 ? 1.0 : FMath::Clamp((Share - FireFrom) / (FireTo - FireFrom), 0.0, 1.0);
	if (TestMode == 1 && TestDays == 0)
	{
		Now = TestShare;
	}
	const bool bAlight = Burning.Num() > 0 && Now > 0.0 && Now < 1.0;
	if (Front != Now)
	{
		if (FMath::FloorToInt32(Front * 8.0) != FMath::FloorToInt32(Now * 8.0))
		{
			++Version;
		}
		Front = Now;
	}
	for (UMaterialInstanceDynamic* Paint : Paints)
	{
		Paint->SetScalarParameterValue(TEXT("Frente"), static_cast<float>(Front));
	}
	const int32 Step = bAlight ? FMath::Min(FMath::FloorToInt32(Now * Steps), Steps - 1) : Burning.Num() > 0 && Now >= 1.0 ? Steps : -1;
	if (Step != FlameStep)
	{
		FlameStep = Step;
		if (Step >= 0)
		{
			PlaceFlames(Step);
		}
		else
		{
			Flames->ClearInstances();
		}
	}
	// The smoke: thick while it burns, thin over the embers till the night is well on.
	const double Wanted = bAlight ? 1.0 : Burning.Num() == 0 || Now <= 0.0 ? 0.0 : Phase == 2 ? 0.35 : 0.12;
	Glow = FMath::FInterpTo(Glow, Wanted, static_cast<double>(DeltaSeconds), 0.25);
	if (Smoke == nullptr && Wanted > 0.0)
	{
		Smoke = GetWorld()->SpawnActor<ALethesSmoke>();
	}
	if (Smoke == nullptr)
	{
		return;
	}
	if (Glow < 0.01 && Wanted <= 0.0)
	{
		Columns.Reset();
	}
	TArray<ALethesSmoke::FHearth> Feet;
	for (int32 Index = 0; Index < Columns.Num(); ++Index)
	{
		if (ColumnsTo.IsValidIndex(Index))
		{
			Columns[Index] = FMath::VInterpTo(Columns[Index], ColumnsTo[Index], DeltaSeconds, 0.35f);
		}
		// Three on one foot, so that it is a column and not a row of puffs.
		for (int32 Part = 0; Part < 3; ++Part)
		{
			ALethesSmoke::FHearth& One = Feet.AddDefaulted_GetRef();
			One.Top = Columns[Index];
			One.RingCm = 2400.0;
			One.Size = 11.0 + 2.5 * Part;
			One.Rise = 30.0 + 4.0 * Part;
			One.Lean = 7.0;
			One.LifeTimes = 2.2;
			One.Flow = 0.9 + 0.3 * Own(Index, 9 + Part);
		}
	}
	Smoke->SetHearths(Feet);
	Smoke->Drift(Eyes, Glow, bWindy, Light * 0.72f, DeltaSeconds); // thicker than that of a hearth, and so darker
}
