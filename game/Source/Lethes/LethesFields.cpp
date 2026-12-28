// The fields of the castro through the year. See LethesFields.h.
#include "LethesFields.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "GalSimTypes.h"
#include "LethesGround.h"
#include "LethesMountain.h"
#include "LethesPlaces.h"

namespace LethesFieldLand
{
	TSharedPtr<FJsonObject> ReadJson(const FString& Path)
	{
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root))
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no se lee %s"), *Path);
			return nullptr;
		}
		return Root;
	}

	TSharedPtr<FJsonObject> Manifest()
	{
		static const TSharedPtr<FJsonObject> Root = ReadJson(FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Campos"), TEXT("manifiesto.json")));
		return Root;
	}

	TArray<FLethesParcel> ReadParcels()
	{
		TArray<FLethesParcel> Out;
		const TSharedPtr<FJsonObject> Root = Manifest();
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Root.IsValid() || !Root->TryGetArrayField(TEXT("parcelas"), List) || List == nullptr)
		{
			return Out;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Site;
			FLethesParcel Parcel;
			const TArray<TSharedPtr<FJsonValue>>* Ring = nullptr;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("sitio"), Site) || !Record->TryGetNumberField(TEXT("campo"), Parcel.Field) ||
				!Record->TryGetNumberField(TEXT("parte"), Parcel.Part) || !Record->TryGetStringField(TEXT("pieza"), Parcel.Piece) ||
				!Record->TryGetNumberField(TEXT("x_cm"), Parcel.PlaceCm.X) || !Record->TryGetNumberField(TEXT("y_cm"), Parcel.PlaceCm.Y) ||
				!Record->TryGetNumberField(TEXT("z_cm"), Parcel.PlaceCm.Z) || !Record->TryGetArrayField(TEXT("contorno_cm"), Ring) || Ring == nullptr)
			{
				continue;
			}
			Parcel.Site = FName(*Site);
			for (const TSharedPtr<FJsonValue>& Corner : *Ring)
			{
				const TArray<TSharedPtr<FJsonValue>>* XY = nullptr;
				if (Corner.IsValid() && Corner->TryGetArray(XY) && XY != nullptr && XY->Num() >= 2)
				{
					Parcel.RingCm.Add(FVector2D((*XY)[0]->AsNumber(), (*XY)[1]->AsNumber()));
				}
			}
			Out.Add(MoveTemp(Parcel));
		}
		return Out;
	}

	const TArray<FLethesParcel>& Parcels()
	{
		static const TArray<FLethesParcel> List = ReadParcels();
		return List;
	}

	void Cells(const TArray<FVector2D>& RingCm, const FVector2D& CornerCm, TFunctionRef<void(int32, int32)> Do)
	{
		if (RingCm.Num() < 3)
		{
			return;
		}
		const FBox2D Box(RingCm);
		const int32 FirstRow = FMath::FloorToInt32((Box.Min.Y - CornerCm.Y) / CellCm);
		const int32 LastRow = FMath::CeilToInt32((Box.Max.Y - CornerCm.Y) / CellCm);
		for (int32 Row = FirstRow; Row <= LastRow; ++Row)
		{
			const double Y = CornerCm.Y + (Row + 0.5) * CellCm;
			TArray<double> Cuts;
			for (int32 I = 0, J = RingCm.Num() - 1; I < RingCm.Num(); J = I++)
			{
				if ((RingCm[I].Y > Y) != (RingCm[J].Y > Y))
				{
					Cuts.Add((RingCm[J].X - RingCm[I].X) * (Y - RingCm[I].Y) / (RingCm[J].Y - RingCm[I].Y) + RingCm[I].X);
				}
			}
			Cuts.Sort();
			for (int32 Pair = 0; Pair + 1 < Cuts.Num(); Pair += 2)
			{
				const int32 To = FMath::CeilToInt32((Cuts[Pair + 1] - CornerCm.X) / CellCm - 0.5);
				for (int32 Column = FMath::CeilToInt32((Cuts[Pair] - CornerCm.X) / CellCm - 0.5); Column < To; ++Column)
				{
					Do(Column, Row);
				}
			}
		}
	}
}

namespace LethesFieldRules
{
	constexpr int32 DaysPerYear = 365;
	constexpr double TileCullCm = 45000.0;  // beyond, the soil has the colour of its crop ("cubierta_suelo")
	constexpr double SheafCullCm = 60000.0;
	constexpr double TogetherCm = 900.0;    // how far from one another those of a house work
	const TCHAR* const StageNames[8] = {TEXT(""), TEXT("cavada"), TEXT("sembrada"), TEXT("brote"), TEXT("crecido"), TEXT("maduro"), TEXT("segado"), TEXT("rastrojo")};

	int32 Since(int32 Day, int32 Today)
	{
		return (Today - Day + DaysPerYear) % DaysPerYear;
	}

	FLinearColor ReadColour(const TSharedPtr<FJsonObject>& Record, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>>* RGB = nullptr;
		return Record->TryGetArrayField(Field, RGB) && RGB != nullptr && RGB->Num() >= 3
			? FLinearColor((*RGB)[0]->AsNumber(), (*RGB)[1]->AsNumber(), (*RGB)[2]->AsNumber()) : FLinearColor(0.2f, 0.2f, 0.1f);
	}
}

ALethesFields::ALethesFields()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

UStaticMesh* ALethesFields::Piece(const FString& Name) const
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Campos/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	static bool bTold = false;
	if (Mesh == nullptr && !bTold)
	{
		bTold = true;
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Campos/%s (tools/unreal/cabanas.ps1 -Solo Campos, docs/tareas-pc.md 3.24)"), *Name);
	}
	return Mesh;
}

UHierarchicalInstancedStaticMeshComponent* ALethesFields::Make(const TCHAR* Name, double CullCm)
{
	UHierarchicalInstancedStaticMeshComponent* Component = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, FName(Name));
	Component->SetupAttachment(RootComponent);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->bReceivesDecals = false;
	Component->SetCullDistances(static_cast<int32>(CullCm * 0.85), static_cast<int32>(CullCm));
	Component->RegisterComponent();
	return Component;
}

bool ALethesFields::Load(const FGalSimSnapshot& Snapshot)
{
	const TSharedPtr<FJsonObject> Root = LethesFieldLand::Manifest();
	const TSharedPtr<FJsonObject> Year = LethesFieldLand::ReadJson(FPaths::Combine(FPaths::ProjectDir(), TEXT("Datos"), TEXT("campos.json")));
	const TSharedPtr<FJsonObject>* Kinds = nullptr;
	const TSharedPtr<FJsonObject>* Sprouts = nullptr;
	const TSharedPtr<FJsonObject>* Master = nullptr;
	const TSharedPtr<FJsonObject>* Colours = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Pieces = nullptr;
	if (!Root.IsValid() || !Year.IsValid() || !Year->TryGetObjectField(TEXT("cultivos"), Kinds) || !Year->TryGetObjectField(TEXT("brote_hasta"), Sprouts) ||
		!Root->TryGetObjectField(TEXT("maestro_cultivo"), Master) || !(*Master)->TryGetObjectField(TEXT("colores_cultivo"), Colours) ||
		!Root->TryGetArrayField(TEXT("piezas"), Pieces) || LethesFieldLand::Parcels().Num() == 0)
	{
		return false;
	}
	Year->TryGetNumberField(TEXT("ha_persona"), HaPerPerson);
	Year->TryGetNumberField(TEXT("dias_cavada"), DugDays);
	Year->TryGetNumberField(TEXT("dias_sembrada"), SownDays);
	Year->TryGetNumberField(TEXT("dias_maduro"), RipeDays);
	Year->TryGetNumberField(TEXT("dias_segado"), ReapedDays);
	Year->TryGetNumberField(TEXT("gavillas_m2"), SheavesM2);
	(*Sprouts)->TryGetNumberField(TEXT("invierno"), SproutWinter);
	(*Sprouts)->TryGetNumberField(TEXT("primavera"), SproutSpring);
	for (const FGalSimCrop& Crop : Snapshot.Crops)
	{
		FCropLook& Look = Looks.AddDefaulted_GetRef();
		Look.Label = Crop.Label;
		FString Kind;
		(*Kinds)->TryGetStringField(Crop.Label.ToString(), Kind);
		Look.bWinter = Kind == TEXT("invierno");
		const TSharedPtr<FJsonObject>* Colour = nullptr;
		if ((*Colours)->TryGetObjectField(TEXT("cultivo_") + Crop.Label.ToString(), Colour) && Colour != nullptr)
		{
			Look.Green = LethesFieldRules::ReadColour(*Colour, TEXT("verde"));
			Look.Ripe = LethesFieldRules::ReadColour(*Colour, TEXT("maduro"));
			Look.Dry = LethesFieldRules::ReadColour(*Colour, TEXT("seco"));
		}
		for (const TSharedPtr<FJsonValue>& Value : *Pieces)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Name;
			FString Sort;
			FString Stage;
			FString Species;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("nombre"), Name) || !Record->TryGetStringField(TEXT("obra"), Sort) ||
				!Record->TryGetStringField(TEXT("estado"), Stage))
			{
				continue;
			}
			Record->TryGetStringField(TEXT("especie"), Species);
			if (Sort != TEXT("campo_suelo") && Species != Crop.Label.ToString())
			{
				continue;
			}
			if (Sort == TEXT("gavilla"))
			{
				Look.Sheaves = Name.StartsWith(TEXT("SM_Gavillas_")) ? Name : Look.Sheaves;
				continue;
			}
			FVector2D Seen(0.0, 0.0);
			Record->TryGetNumberField(TEXT("madurez"), Seen.X);
			Record->TryGetNumberField(TEXT("cubierta_suelo"), Seen.Y);
			Look.Look.Add(Name, Seen);
			for (int32 Index = 1; Index < 8; ++Index)
			{
				if (Stage == LethesFieldRules::StageNames[Index])
				{
					Look.Pieces[Index] = Name;
				}
			}
		}
		CropTiles.Add(Make(*(TEXT("Cultivo_") + Crop.Label.ToString()), LethesFieldRules::TileCullCm));
		CropSheaves.Add(Make(*(TEXT("Gavillas_") + Crop.Label.ToString()), LethesFieldRules::SheafCullCm));
		PieceShown.AddDefaulted();
	}
	return Looks.Num() > 0;
}

void ALethesFields::LayTiles()
{
	const double Start = FPlatformTime::Seconds();
	const TArray<FLethesParcel>& Parcels = LethesFieldLand::Parcels();
	int32 Count = 0;
	for (int32 Index = 0; Index < Parcels.Num(); ++Index)
	{
		const FLethesParcel& Parcel = Parcels[Index];
		FField* Field = Fields.FindByPredicate([&Parcel](const FField& One) { return One.Site == Parcel.Site && One.Number == Parcel.Field; });
		if (Field == nullptr)
		{
			Field = &Fields.AddDefaulted_GetRef();
			Field->Site = Parcel.Site;
			Field->Number = Parcel.Field;
		}
		// The height of every cell with one trace; its slope, from its neighbours.
		TMap<FIntPoint, double> Heights;
		const auto Height = [this, &Heights, &Parcel](int32 Column, int32 Row)
		{
			const FIntPoint Key(Column, Row);
			if (const double* Known = Heights.Find(Key))
			{
				return *Known;
			}
			const double Z = LethesGround::Z(GetWorld(), (Column + 0.5) * LethesFieldLand::CellCm, (Row + 0.5) * LethesFieldLand::CellCm, Parcel.PlaceCm.Z, this);
			Heights.Add(Key, Z);
			return Z;
		};
		LethesFieldLand::Cells(Parcel.RingCm, FVector2D::ZeroVector, [this, &Height, Field, Index](int32 Column, int32 Row)
		{
			const double Across = 2.0 * LethesFieldLand::CellCm;
			const FVector Up = FVector((Height(Column - 1, Row) - Height(Column + 1, Row)) / Across, (Height(Column, Row - 1) - Height(Column, Row + 1)) / Across, 1.0).GetSafeNormal();
			const uint32 Draw = FLethesPlaces::Mix(static_cast<uint32>(Column) * 73856093u, static_cast<uint32>(Row));
			const FQuat Lie = FQuat::FindBetweenNormals(FVector::UpVector, Up) * FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI * (Draw % 4));
			Field->Tiles.Add(FTransform(Lie, FVector((Column + 0.5) * LethesFieldLand::CellCm, (Row + 0.5) * LethesFieldLand::CellCm, Height(Column, Row) + 3.0)));
			Field->PartOfTile.Add(Index);
		});

		UStaticMeshComponent* Soil = NewObject<UStaticMeshComponent>(this);
		Soil->SetStaticMesh(Piece(Parcel.Piece));
		Soil->SetupAttachment(RootComponent);
		Soil->SetMobility(EComponentMobility::Movable);
		Soil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Soil->SetCanEverAffectNavigation(false);
		Soil->SetCastShadow(false);
		Soil->SetWorldLocation(Parcel.PlaceCm);
		Soil->SetVisibility(false);
		Soil->RegisterComponent();
		Soils.Add(Soil);
		SoilPaint.Add(Soil->GetStaticMesh() != nullptr ? Soil->CreateDynamicMaterialInstance(0) : nullptr);
	}
	for (const FField& Field : Fields)
	{
		Count += Field.Tiles.Num();
	}
	for (const TCHAR* Name : {TEXT("SM_Linde_Piedra"), TEXT("SM_Linde_Ramas")})
	{
		UHierarchicalInstancedStaticMeshComponent* Component = Make(Name, LethesFieldRules::SheafCullCm);
		Component->SetStaticMesh(Piece(Name));
		Boundaries.Add(Component);
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: campos, %d de casa en %d parcelas, %d losas de 2 m; %.0f ms"), Fields.Num(), Parcels.Num(), Count,
		(FPlatformTime::Seconds() - Start) * 1000.0);
}

void ALethesFields::ClearPlants(const TArray<int32>& Taken)
{
	// The bake lets the scrub into the land for crops, as it is while nobody works it; a house clears its own.
	const double Start = FPlatformTime::Seconds();
	TSet<FIntPoint> Cells;
	const auto CellOf = [](const FVector& At)
	{
		return FIntPoint(FMath::FloorToInt32(At.X / LethesFieldLand::CellCm), FMath::FloorToInt32(At.Y / LethesFieldLand::CellCm));
	};
	for (const int32 Index : Taken)
	{
		Fields[Index].bCleared = true;
		for (const FTransform& Tile : Fields[Index].Tiles)
		{
			Cells.Add(CellOf(Tile.GetLocation()));
		}
	}
	int32 Cleared = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->GetOwner() == this || *It == this)
		{
			continue;
		}
		TInlineComponentArray<UInstancedStaticMeshComponent*> Plants(*It);
		for (UInstancedStaticMeshComponent* Component : Plants)
		{
			if (ALethesMountain::Follows(*Component))
			{
				continue; // the mask of the mountain lays them down, and lets them grow again in a field that is left
			}
			TArray<int32> Out;
			for (int32 Index = 0; Index < Component->GetInstanceCount(); ++Index)
			{
				FTransform Plant;
				if (Component->GetInstanceTransform(Index, Plant, true) && Cells.Contains(CellOf(Plant.GetLocation())))
				{
					Out.Add(Index);
				}
			}
			if (Out.Num() > 0 && Component->RemoveInstances(Out))
			{
				Cleared += Out.Num();
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: campos, %d matas y arboles quitados de %d campos con casa; %.0f ms"), Cleared, Taken.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

ALethesFields::EStage ALethesFields::StageOf(const FGalSimCrop& Crop, bool bWinter, bool bSown, int32 Today, bool bReapingDone, double& OutRipeness) const
{
	using namespace LethesFieldRules;
	const int32 Whole = Since(Crop.SowDay, Crop.HarvestDay);
	const int32 Grown = Since(Crop.SowDay, Today);
	OutRipeness = 0.0;
	// The day of the harvest it stands ripe until the reapers are done (FLethesDayShow).
	if (bSown && (Grown < Whole || (Grown == Whole && !bReapingDone)))
	{
		const double Share = static_cast<double>(Grown) / FMath::Max(Whole, 1);
		const double Sprout = bWinter ? SproutWinter : SproutSpring;
		if (Grown < SownDays)
		{
			return EStage::Sown;
		}
		if (Share < Sprout)
		{
			return EStage::Sprout;
		}
		const int32 Left = Whole - Grown;
		if (Left > RipeDays)
		{
			// Green until it begins to turn: 0 to 0.4 while it grows.
			const double RipeShare = 1.0 - static_cast<double>(RipeDays) / Whole;
			OutRipeness = 0.4 * FMath::Clamp((Share - Sprout) / FMath::Max(RipeShare - Sprout, 0.01), 0.0, 1.0);
			return EStage::Grown;
		}
		OutRipeness = 0.5 + 0.2 * (1.0 - static_cast<double>(Left) / FMath::Max(RipeDays, 1));
		return EStage::Ripe;
	}
	if (Since(Today, Crop.SowDay) <= DugDays)
	{
		return EStage::Dug;
	}
	const bool bReaped = Since(Crop.HarvestDay, Today) < ReapedDays;
	OutRipeness = bReaped ? 0.8 : 1.0;
	return bReaped ? EStage::Reaped : EStage::Stubble;
}

bool ALethesFields::SowStrips(FField& Field, const FGalSimSnapshot& Snapshot, int32 Members, const TArray<int32>& SownM2)
{
	// The winter cereal from the first parcel on and the spring crops from the last one back, as they are sown; what a
	// big house sows is shrunk so that a year's sowing fits in its field.
	const int32 Total = Field.Tiles.Num();
	const double TileM2 = LethesFieldLand::CellCm * LethesFieldLand::CellCm / 10000.0;
	const double Fit = FMath::Min(1.0, Total * TileM2 / FMath::Max(Members * HaPerPerson * 10000.0, 1.0));
	bool bChanged = false;
	for (int32 Crop = 0; Crop < Looks.Num() && SownM2.IsValidIndex(Crop); ++Crop)
	{
		const FGalSimCrop& Dates = Snapshot.Crops[Crop];
		const int32 Today = Snapshot.Date.DaysElapsed;
		const int32 SownDay = Today - LethesFieldRules::Since(Dates.SowDay, Snapshot.Date.DayOfYear);
		if (SownM2[Crop] <= 0 || Field.Strips.ContainsByPredicate([Crop, SownDay](const FStrip& One) { return One.Crop == Crop && One.SownDay == SownDay; }))
		{
			continue;
		}
		// It takes the place of what was reaped of its season (the stubble of last year).
		const bool bWinter = Looks[Crop].bWinter;
		Field.Strips.RemoveAll([this, Crop, bWinter, Today](const FStrip& One)
		{
			return One.Crop == Crop || (Looks[One.Crop].bWinter == bWinter && One.ReapedDay <= Today);
		});
		int32 WinterEnd = 0;
		int32 SpringStart = Total;
		for (const FStrip& One : Field.Strips)
		{
			if (Looks[One.Crop].bWinter)
			{
				WinterEnd = FMath::Max(WinterEnd, One.From + One.Count);
			}
			else
			{
				SpringStart = FMath::Min(SpringStart, One.From);
			}
		}
		const int32 Count = FMath::Clamp(FMath::RoundToInt32(SownM2[Crop] * Fit / TileM2), 1, FMath::Max(SpringStart - WinterEnd, 0));
		if (SpringStart > WinterEnd)
		{
			Field.Strips.Add({Crop, bWinter ? WinterEnd : SpringStart - Count, Count, SownDay, SownDay + LethesFieldRules::Since(Dates.SowDay, Dates.HarvestDay)});
		}
		bChanged = true;
	}
	return bChanged;
}

void ALethesFields::Dress(UHierarchicalInstancedStaticMeshComponent& Component, const FString& Name, double Ripeness, double Wet)
{
	UStaticMesh* Mesh = Name.IsEmpty() ? nullptr : Piece(Name);
	if (Component.GetStaticMesh() != Mesh)
	{
		Component.EmptyOverrideMaterials();
		Component.SetStaticMesh(Mesh);
	}
	for (int32 Slot = 0; Mesh != nullptr && Slot < Component.GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Component.GetMaterial(Slot));
		if (Paint == nullptr)
		{
			Paint = Component.CreateDynamicMaterialInstance(Slot);
		}
		if (Paint != nullptr)
		{
			Paint->SetScalarParameterValue(TEXT("Madurez"), Ripeness);
			Paint->SetScalarParameterValue(TEXT("Lluvia"), Wet);
		}
	}
}

bool ALethesFields::WorkPoint(FName Site, int32 House, uint32 Person, int32 Today, FVector& Out) const
{
	const FField* Field = House != 0 ? Fields.FindByPredicate([Site, House](const FField& One) { return One.Site == Site && One.House == House && One.Tiles.Num() > 0; }) : nullptr;
	if (Field == nullptr)
	{
		return false;
	}
	const FVector Middle = Field->Tiles[FLethesPlaces::Mix(static_cast<uint32>(House), static_cast<uint32>(Today / 7)) % Field->Tiles.Num()].GetLocation();
	Out = Middle;
	for (uint32 Try = 0; Try < 64; ++Try)
	{
		const FVector Spot = Field->Tiles[FLethesPlaces::Mix(Person, static_cast<uint32>(Today / 7) * 64 + Try) % Field->Tiles.Num()].GetLocation();
		if (FVector::Dist2D(Spot, Middle) <= LethesFieldRules::TogetherCm)
		{
			Out = Spot;
			break;
		}
	}
	return true;
}

void ALethesFields::Sync(const FGalSimSnapshot& Snapshot, double SownShare, bool bReapingDone)
{
	if (!bTried)
	{
		if (Snapshot.Crops.Num() == 0 || Snapshot.SiteLabels.Num() == 0)
		{
			return;
		}
		bTried = true;
		bReady = Load(Snapshot);
		if (bReady)
		{
			LayTiles();
		}
	}
	if (!bReady)
	{
		return;
	}
	bool bChanged = false;
	TArray<int32> Houses;
	TArray<int32> Taken;
	for (FField& Field : Fields)
	{
		const FGalSimMountainNode* Node = Snapshot.Mountain.FindByPredicate([&Field](const FGalSimMountainNode& One)
		{
			return One.Kind == EGalSimNode::Field && One.SiteLabel == Field.Site && One.Index + 1 == Field.Number;
		});
		const int32 House = Node != nullptr ? Node->House : 0;
		Houses.Add(House);
		// The house's lowest member may change without the field changing hands; a free field keeps what stands on it.
		Field.House = House;
		if (House != 0 && !Field.bCleared)
		{
			Taken.Add(static_cast<int32>(&Field - Fields.GetData()));
		}
		const FGalSimHouse* Sower = Snapshot.Houses.FindByPredicate([House](const FGalSimHouse& One) { return One.House == House; });
		if (Sower != nullptr)
		{
			bChanged = SowStrips(Field, Snapshot, Sower->Members, Sower->SownM2) || bChanged;
		}
	}

	if (Taken.Num() > 0)
	{
		ClearPlants(Taken);
	}

	// The day's stage and colour of each crop (the same day for every house).
	const double Wet = Snapshot.Weather.RainMorning != EGalSimRain::Dry || Snapshot.Weather.RainAfternoon != EGalSimRain::Dry ? 0.6 : 0.0;
	TArray<EStage> Stages;
	TArray<double> Ripeness;
	for (int32 Crop = 0; Crop < Looks.Num(); ++Crop)
	{
		const bool bSown = Snapshot.Houses.ContainsByPredicate([Crop](const FGalSimHouse& One) { return One.SownM2.IsValidIndex(Crop) && One.SownM2[Crop] > 0; });
		double Ripe = 0.0;
		const EStage Stage = StageOf(Snapshot.Crops[Crop], Looks[Crop].bWinter, bSown, Snapshot.Date.DayOfYear, bReapingDone, Ripe);
		Stages.Add(Stage);
		Ripeness.Add(Ripe);
		const FString& Name = Looks[Crop].Pieces[static_cast<int32>(Stage)];
		if (Name != PieceShown[Crop])
		{
			UE_LOG(LogTemp, Log, TEXT("Lethes: campos, dia %d del ano: %s, %s"), Snapshot.Date.DayOfYear, *Looks[Crop].Label.ToString(), *Name);
			PieceShown[Crop] = Name;
		}
		Dress(*CropTiles[Crop], Name, Ripe, Wet);
		Dress(*CropSheaves[Crop], Stage == EStage::Reaped ? Looks[Crop].Sheaves : FString(), Ripe, Wet);
	}
	// Today's sowing, laid as far as the sowers have gone (16 steps of the day's share).
	const int32 Today = Snapshot.Date.DaysElapsed;
	const int32 SownStep = FMath::Clamp(FMath::FloorToInt32(SownShare * 16.0 + 1e-6), 0, 16);
	const auto Laid = [Today, SownStep](const FStrip& Strip)
	{
		return Strip.SownDay == Today ? Strip.Count * SownStep / 16 : Strip.Count;
	};
	bChanged = bChanged || SownStep != ShownSown;
	ShownSown = SownStep;
	if (bChanged)
	{
		int32 Standing = 0;
		for (int32 Crop = 0; Crop < Looks.Num(); ++Crop)
		{
			TArray<FTransform> Tiles;
			TArray<FTransform> Sheaves;
			const int32 Every = FMath::Max(FMath::RoundToInt32(SheavesM2 / 4.0), 1);
			for (const FField& Field : Fields)
			{
				for (const FStrip& Strip : Field.Strips)
				{
					if (Strip.Crop != Crop)
					{
						continue;
					}
					Tiles.Append(Field.Tiles.GetData() + Strip.From, Laid(Strip));
					for (int32 Tile = Every / 2; Tile < Laid(Strip); Tile += Every)
					{
						Sheaves.Add(FTransform(Field.Tiles[Strip.From + Tile].GetLocation()));
					}
				}
			}
			Standing += Tiles.Num();
			CropTiles[Crop]->ClearInstances();
			CropTiles[Crop]->AddInstances(Tiles, false, true);
			CropSheaves[Crop]->ClearInstances();
			CropSheaves[Crop]->AddInstances(Sheaves, false, true);
		}
		UE_LOG(LogTemp, Log, TEXT("Lethes: campos, dia %d del ano: %d losas sembradas o segadas"), Snapshot.Date.DayOfYear, Standing);
	}

	// The soil of each parcel, with the colour of what covers most of it.
	const TArray<FLethesParcel>& Parcels = LethesFieldLand::Parcels();
	for (const FField& Field : Fields)
	{
		TMap<int32, TArray<int32>> Cover; // by parcel: its tiles, then those of each crop
		for (int32 Tile = 0; Tile < Field.Tiles.Num(); ++Tile)
		{
			TArray<int32>& Of = Cover.FindOrAdd(Field.PartOfTile[Tile]);
			Of.SetNumZeroed(Looks.Num() + 1);
			++Of[0];
		}
		for (const FStrip& Strip : Field.Strips)
		{
			for (int32 Tile = Strip.From; Tile < Strip.From + Laid(Strip); ++Tile)
			{
				++Cover[Field.PartOfTile[Tile]][Strip.Crop + 1];
			}
		}
		for (const TPair<int32, TArray<int32>>& Entry : Cover)
		{
			Soils[Entry.Key]->SetVisibility(Field.House != 0 || Field.Strips.Num() > 0);
			UMaterialInstanceDynamic* Paint = SoilPaint[Entry.Key];
			if (Paint == nullptr)
			{
				continue;
			}
			int32 Most = 0;
			for (int32 Crop = 1; Crop < Looks.Num(); ++Crop)
			{
				Most = Entry.Value[Crop + 1] > Entry.Value[Most + 1] ? Crop : Most;
			}
			const FCropLook& Look = Looks[Most];
			const FVector2D* Seen = Look.Look.Find(PieceShown[Most]);
			Paint->SetVectorParameterValue(TEXT("ColorVerde"), Look.Green);
			Paint->SetVectorParameterValue(TEXT("ColorMaduro"), Look.Ripe);
			Paint->SetVectorParameterValue(TEXT("ColorSeco"), Look.Dry);
			Paint->SetScalarParameterValue(TEXT("Madurez"), Ripeness[Most]);
			Paint->SetScalarParameterValue(TEXT("Cubierta"), (Seen != nullptr ? Seen->Y : 0.0) * Entry.Value[Most + 1] / FMath::Max(Entry.Value[0], 1));
			Paint->SetScalarParameterValue(TEXT("Lluvia"), Wet);
		}
	}
	if (Houses != HousesShown)
	{
		HousesShown = Houses;
		TArray<FTransform> Stretches[2];
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (LethesFieldLand::Manifest()->TryGetArrayField(TEXT("lindes"), List) && List != nullptr)
		{
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
				FString Name;
				FString Site;
				FVector Place;
				double Yaw = 0.0;
				const TArray<TSharedPtr<FJsonValue>>* Of = nullptr;
				if (!Record.IsValid() || !Record->TryGetStringField(TEXT("pieza"), Name) || !Record->TryGetStringField(TEXT("sitio"), Site) ||
					!Record->TryGetNumberField(TEXT("x_cm"), Place.X) || !Record->TryGetNumberField(TEXT("y_cm"), Place.Y) || !Record->TryGetNumberField(TEXT("z_cm"), Place.Z) ||
					!Record->TryGetNumberField(TEXT("yaw"), Yaw) || !Record->TryGetArrayField(TEXT("campos"), Of) || Of == nullptr)
				{
					continue;
				}
				// A stretch stands while a house has one of the fields it touches.
				const bool bTaken = Of->ContainsByPredicate([this, &Site](const TSharedPtr<FJsonValue>& Number)
				{
					return Fields.ContainsByPredicate([&Site, &Number](const FField& One)
					{
						return One.House != 0 && One.Site == FName(*Site) && One.Number == static_cast<int32>(Number->AsNumber());
					});
				});
				if (bTaken)
				{
					// One mesh per kind: turned about, taller or lower and a little out of line, so that the
					// eye does not find it again every two metres. Always the same for the same stretch.
					FRandomStream Draw(static_cast<int32>(HashCombine(GetTypeHash(FMath::RoundToInt(Place.X)), GetTypeHash(FMath::RoundToInt(Place.Y)))));
					const double Turned = Yaw + (Draw.FRand() < 0.5 ? 180.0 : 0.0) + Draw.FRandRange(-7.0, 7.0);
					const FVector Size(Draw.FRandRange(1.0, 1.18), Draw.FRandRange(0.8, 1.35), Draw.FRandRange(0.72, 1.25));
					Place += FRotator(0.0, Yaw, 0.0).RotateVector(FVector(0.0, Draw.FRandRange(-14.0, 14.0), 0.0));
					Stretches[Name == TEXT("SM_Linde_Ramas") ? 1 : 0].Add(FTransform(FRotator(0.0, Turned, 0.0), Place, Size));
				}
			}
		}
		for (int32 Kind = 0; Kind < 2; ++Kind)
		{
			Boundaries[Kind]->ClearInstances();
			Boundaries[Kind]->AddInstances(Stretches[Kind], false, true);
		}
		UE_LOG(LogTemp, Log, TEXT("Lethes: campos, %d tramos de linde de piedra y %d de ramas"), Stretches[0].Num(), Stretches[1].Num());
	}
}
