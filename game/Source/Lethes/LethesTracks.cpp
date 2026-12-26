// The footprints of a theft. See LethesTracks.h.
#include "LethesTracks.h"

#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"

#include "GalSimTypes.h"
#include "LethesGround.h"
#include "LethesPlaces.h"

namespace LethesTrackRules
{
	// game/Fuentes/Huellas/manifiesto.json: the prints, their decals ("calca_cm") and the gait ("cadencia").
	struct FPrintKind
	{
		const TCHAR* Name;
		double DecalCm;  // side of the square decal
		double StrideCm; // from one foot to the same foot (animals), two steps (people)
		double SideCm;   // of each foot from the line it walks
	};
	const FPrintKind Kinds[] = {
		{TEXT("Vaca"), 16.0, 110.0, 10.0},
		{TEXT("Oveja"), 10.0, 55.0, 5.5},
		{TEXT("Cabra"), 10.0, 55.0, 5.5},
		{TEXT("Cerdo"), 10.0, 60.0, 6.0},
		{TEXT("Pie"), 32.0, 116.0, 5.5},
		{TEXT("Zapato"), 32.0, 116.0, 5.5},
	};
	constexpr int32 Barefoot = 4;
	constexpr int32 Shod = 5;
	constexpr int32 StripKind = 6;
	const TCHAR* const Steps[3] = {TEXT("Fresca"), TEXT("Media"), TEXT("Perdida")};

	constexpr double StretchCm = 640.0; // the strip is 640 x 80 cm
	constexpr double StripWidthCm = 80.0;
	constexpr double MaxTrailCm = 9000.0;
	constexpr double NearCm = 1500.0;   // "de cerca, calcas sueltas" (the manifest: the strip beyond some 15 m)
	constexpr double FarCm = 1900.0;
	constexpr double DepthCm = 12.0;    // half of what the decal is projected through: the relief is not flat
	constexpr int32 MaxBeasts = 4;      // drawn of one species (a cap of some 300 prints in view)
	constexpr int32 MaxDrivers = 4;
}

ALethesTracks::ALethesTracks()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

int32 ALethesTracks::WearAtDawn(const FGalSimTheft& Theft)
{
	constexpr int32 WipedByRain = 4; // GALSIM_TRAIL_RAIN
	return Theft.Trail == WipedByRain ? 2 : Theft.bRained ? 1 : 0;
}

UMaterialInterface* ALethesTracks::Look(int32 Kind) const
{
	using namespace LethesTrackRules;
	const FString Name = Kind == StripKind ? FString::Printf(TEXT("MI_Rastro_Tira_%s"), Steps[Wear])
		: FString::Printf(TEXT("MI_Huella_%s_%s"), Kinds[Kind].Name, Steps[Wear]);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Castro/Huellas/%s.%s"), *Name, *Name),
		nullptr, LOAD_NoWarn | LOAD_Quiet);
	static bool bTold = false;
	if (Material == nullptr && !bTold)
	{
		bTold = true;
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Huellas/%s (tools/unreal/cabanas.ps1 -Solo Huellas, docs/tareas-pc.md 3.29)"), *Name);
	}
	return Material;
}

UDecalComponent* ALethesTracks::MakeDecal(const FVector& Where, const FVector& Ahead, bool bStrip, bool bMirror, double SideCm, double LengthCm)
{
	// A decal is thrown along its X; its texture has U along Z and V along Y. The toe of a print looks at -V and the
	// strip walks towards +U, so Y (or Z) is laid on the way walked.
	const FVector Down(0.0, 0.0, -1.0);
	const FVector Y = bStrip ? FVector(-Ahead.Y, Ahead.X, 0.0) : -Ahead;
	const FMatrix Axes(Down, Y, FVector::CrossProduct(Down, Y), FVector::ZeroVector);
	UDecalComponent* Decal = NewObject<UDecalComponent>(this);
	Decal->SetupAttachment(RootComponent);
	Decal->DecalSize = FVector(LethesTrackRules::DepthCm, (bStrip ? SideCm : LengthCm) * 0.5, (bStrip ? LengthCm : SideCm) * 0.5);
	Decal->SetFadeScreenSize(0.001f);
	Decal->SetWorldLocationAndRotation(FVector(Where.X, Where.Y, LethesGround::Z(GetWorld(), Where.X, Where.Y, Where.Z, this)), Axes.Rotator());
	Decal->SetRelativeScale3D(FVector(1.0, 1.0, bMirror ? -1.0 : 1.0));
	Decal->RegisterComponent();
	PrintParts.Add(Decal);
	return Decal;
}

void ALethesTracks::Lay(const FGalSimTheft& Theft, const FVector& Fold, bool bWinter, const FLethesPlaces& Places)
{
	using namespace LethesTrackRules;
	for (int32 Species = 0; Species < 4; ++Species)
	{
		Beasts[Species] = Theft.Heads.IsValidIndex(Species) ? FMath::Min(Theft.Heads[Species], MaxBeasts) : 0;
	}
	Drivers = FMath::Clamp(Theft.Thieves, 2, MaxDrivers); // unknown: two, as in the strip
	Seed = FLethesPlaces::StableHash(FString::Printf(TEXT("robo/%d/%d"), Theft.Number, Theft.Day));
	bShod = bWinter;
	Wear = WearAtDawn(Theft);
	SetActorLocation(Fold);

	// The way out: the path of the castro that passes nearest to the fold, from there outwards.
	const FLethesPath* Best = nullptr;
	int32 BestPoint = 1;
	double BestCm = 1.0e12;
	for (const TPair<FName, FLethesPath>& Pair : Places.Paths())
	{
		for (int32 Index = 1; Index < Pair.Value.PointsCm.Num(); ++Index)
		{
			const double Cm = FVector::Dist2D(Pair.Value.PointsCm[Index], Fold);
			if (Cm < BestCm || (Cm == BestCm && Best != nullptr && Pair.Key.LexicalLess(Best->To)))
			{
				Best = &Pair.Value;
				BestPoint = Index;
				BestCm = Cm;
			}
		}
	}
	TArray<FVector> Way = {Fold};
	for (int32 Index = BestPoint; Best != nullptr && Index < Best->PointsCm.Num(); ++Index)
	{
		Way.Add(Best->PointsCm[Index]);
	}
	double Walked = 0.0;
	for (int32 Index = 1; Index < Way.Num() && Walked < MaxTrailCm; ++Index)
	{
		const FVector Leg(Way[Index].X - Way[Index - 1].X, Way[Index].Y - Way[Index - 1].Y, 0.0);
		const double Length = Leg.Size();
		const int32 Count = FMath::RoundToInt(Length / StretchCm);
		for (int32 Part = 0; Part < Count && Walked < MaxTrailCm; ++Part)
		{
			FStretch& Stretch = Stretches.AddDefaulted_GetRef();
			Stretch.From = Way[Index - 1] + Leg * (static_cast<double>(Part) / Count);
			Stretch.From.Z = FMath::Lerp(Way[Index - 1].Z, Way[Index].Z, static_cast<double>(Part) / Count);
			Stretch.Ahead = Leg / Length;
			Walked += Length / Count;
		}
	}
	// The strip has three cows and two people: only for a theft with cattle.
	for (FStretch& Stretch : Stretches)
	{
		if (Beasts[0] > 0)
		{
			Stretch.Strip = MakeDecal(Stretch.From + Stretch.Ahead * (StretchCm * 0.5), Stretch.Ahead, true, false, StripWidthCm, StretchCm);
			Stretch.Strip->SetDecalMaterial(Look(StripKind));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: huellas del robo %d (noche del dia %d): %d vacas, %d ovejas, %d cabras, %d cerdos y %d personas, %s, %.0f m"),
		Theft.Number, Theft.Day, Beasts[0], Beasts[1], Beasts[2], Beasts[3], Drivers, Steps[Wear], Walked / 100.0);
}

void ALethesTracks::MakePrints(FStretch& Stretch, int32 Index)
{
	using namespace LethesTrackRules;
	Stretch.bMade = true;
	const FVector Right(-Stretch.Ahead.Y, Stretch.Ahead.X, 0.0);
	uint32 Draw = FLethesPlaces::Mix(Seed, static_cast<uint32>(1000 + Index));
	const auto Next = [&Draw]() // -1 to 1
	{
		Draw = FLethesPlaces::Mix(Draw, 17);
		return FLethesPlaces::Unit(Draw) * 2.0 - 1.0;
	};
	// Each one keeps her line across the trail; the people go behind and among them, so theirs are laid last.
	TArray<int32> Walkers;
	for (int32 Species = 0; Species < 4; ++Species)
	{
		for (int32 Number = 0; Number < Beasts[Species]; ++Number)
		{
			Walkers.Add(Species);
		}
	}
	for (int32 Number = 0; Number < Drivers; ++Number)
	{
		// Two in three shod in the cold half of the year, one in three in summer.
		const bool bThisShod = bShod ? Number % 3 != 2 : Number % 3 == 0;
		Walkers.Add(bThisShod ? Shod : Barefoot);
	}
	const int32 AnimalCount = Walkers.Num() - Drivers;
	for (int32 Walker = 0; Walker < Walkers.Num(); ++Walker)
	{
		const int32 Kind = Walkers[Walker];
		const FPrintKind& Print = Kinds[Kind];
		const bool bPerson = Kind >= Barefoot;
		const int32 Across = bPerson ? Walker - AnimalCount : Walker;
		const int32 Of = bPerson ? Drivers : AnimalCount;
		const double Line = (Across - (Of - 1) * 0.5) * (bPerson ? 60.0 : 45.0) +
			(FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, static_cast<uint32>(50 + Walker))) - 0.5) * 30.0;
		const double Start = FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, static_cast<uint32>(80 + Walker))) * Print.StrideCm * 0.5;
		const double Step = Print.StrideCm * 0.5;
		for (int32 Foot = 0; Start + Foot * Step < StretchCm; ++Foot)
		{
			const bool bLeft = Foot % 2 == 1;
			const double Along = Start + Foot * Step + Next() * 3.0;
			const double Side = Line + (bLeft ? -Print.SideCm : Print.SideCm) + Next() * 1.5;
			const double Turn = FMath::DegreesToRadians((bPerson ? (bLeft ? -7.0 : 7.0) : 0.0) + Next() * 3.0);
			const FVector Toe = Stretch.Ahead * FMath::Cos(Turn) + Right * FMath::Sin(Turn);
			const double Size = Print.DecalCm * (0.99 + 0.07 * Next());
			UDecalComponent* Decal = MakeDecal(Stretch.From + Stretch.Ahead * Along + Right * Side, Toe, false, bPerson && bLeft, Size, Size);
			Decal->SetDecalMaterial(Look(Kind));
			Decal->SetSortOrder(bPerson ? 2 : 1);
			Stretch.Prints.Add(Decal);
			Stretch.Kinds.Add(Kind);
		}
	}
}

void ALethesTracks::SetWear(int32 Step)
{
	const int32 Wanted = FMath::Clamp(Step, 0, 2);
	if (Wanted == Wear)
	{
		return;
	}
	Wear = Wanted;
	for (FStretch& Stretch : Stretches)
	{
		if (Stretch.Strip != nullptr)
		{
			Stretch.Strip->SetDecalMaterial(Look(LethesTrackRules::StripKind));
		}
		for (int32 Index = 0; Index < Stretch.Prints.Num(); ++Index)
		{
			Stretch.Prints[Index]->SetDecalMaterial(Look(Stretch.Kinds[Index]));
		}
	}
}

void ALethesTracks::Watch(const FVector& Camera)
{
	using namespace LethesTrackRules;
	for (int32 Index = 0; Index < Stretches.Num(); ++Index)
	{
		FStretch& Stretch = Stretches[Index];
		const double Cm = FVector::Dist(Camera, Stretch.From + Stretch.Ahead * (StretchCm * 0.5));
		// Without a strip (no cattle), the prints are all there is: seen from a little farther.
		const double Reach = (Stretch.bNear ? FarCm : NearCm) * (Stretch.Strip == nullptr ? 2.0 : 1.0);
		const bool bNear = Cm < Reach;
		if (bNear == Stretch.bNear)
		{
			continue;
		}
		Stretch.bNear = bNear;
		if (bNear && !Stretch.bMade)
		{
			MakePrints(Stretch, Index);
		}
		for (UDecalComponent* Print : Stretch.Prints)
		{
			Print->SetVisibility(bNear);
		}
		if (Stretch.Strip != nullptr)
		{
			Stretch.Strip->SetVisibility(!bNear);
		}
	}
}
