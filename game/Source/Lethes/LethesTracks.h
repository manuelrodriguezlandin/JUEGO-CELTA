// The footprints of a theft in the mud (U3c; docs/tareas-pc.md 3.29, game/Fuentes/Huellas): from the fold of the house
// robbed, along the way out of the castro, the prints of the beasts and of who drove them, as fresh as the core says
// (galsim_theft_case: the rain wears or wipes them). Near the camera each print is its own decal; farther away, the
// strip of trail. They stop at the edge of the castro: where the trail goes is for the text to say, never the picture.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesTracks.generated.h"

class UDecalComponent;
class UMaterialInterface;
class FLethesPlaces;
struct FGalSimTheft;

UCLASS()
class LETHES_API ALethesTracks : public AActor
{
	GENERATED_BODY()

public:
	ALethesTracks();

	// Lays the trail of a theft from the fold. Winter: half the year when most go shod.
	void Lay(const FGalSimTheft& Theft, const FVector& Fold, bool bWinter, const FLethesPlaces& Places);

	// 0 fresh, 1 worn, 2 wiped; a day of rain takes it one down.
	void SetWear(int32 Step);
	int32 GetWear() const { return Wear; }

	// The step the core gives for the first morning ("estado_del_rastro" of the manifest).
	static int32 WearAtDawn(const FGalSimTheft& Theft);

	// Each frame: the prints of the stretches near the camera, the strips of the rest.
	void Watch(const FVector& Camera);

	// The trail, stretch by stretch, for the clicks on it.
	void ForEachStretch(TFunctionRef<void(const FVector&)> Do) const
	{
		for (const FStretch& Stretch : Stretches)
		{
			Do(Stretch.From);
		}
	}

	FVector GetStart() const { return Stretches.Num() > 0 ? Stretches[0].From : GetActorLocation(); }
	FVector GetAhead() const { return Stretches.Num() > 0 ? Stretches[0].Ahead : FVector::ForwardVector; }

private:
	struct FStretch
	{
		FVector From = FVector::ZeroVector;
		FVector Ahead = FVector::ForwardVector;
		TArray<UDecalComponent*> Prints; // owned by PrintParts
		TArray<int32> Kinds;
		UDecalComponent* Strip = nullptr;
		bool bNear = false;
		bool bMade = false;
	};

	void MakePrints(FStretch& Stretch, int32 Index);
	UDecalComponent* MakeDecal(const FVector& Where, const FVector& Ahead, bool bStrip, bool bMirror, double SideCm, double LengthCm);
	UMaterialInterface* Look(int32 Kind) const;

	TArray<FStretch> Stretches;

	UPROPERTY()
	TArray<TObjectPtr<UDecalComponent>> PrintParts;

	int32 Beasts[4] = {0, 0, 0, 0};
	int32 Drivers = 2;
	int32 Wear = 0;
	uint32 Seed = 0;
	bool bShod = true;
};
