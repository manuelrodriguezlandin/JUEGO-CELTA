// The smoke of the hearths: with no chimney, it oozes through the thatch near the top of the cone (biblia, houses 4.1;
// "humos" of game/Fuentes/AltoDoCastro/manifiesto.json), slow, grey blue, and lies down with the wind of the day. One
// column on each house of Alto do Castro and on each hut of Castrolandin where somebody sleeps. A handful of soft cards
// for each, instanced and turned to the camera; no Niagara, so that the laptop can draw it too (decision 0090).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesSmoke.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class LETHES_API ALethesSmoke : public AActor
{
	GENERATED_BODY()

public:
	ALethesSmoke();

	virtual void BeginPlay() override;

	struct FHearth
	{
		FVector Top = FVector::ZeroVector; // the tip of the roof
		double RingCm = 90.0;              // the ring of thatch it comes through
		double Flow = 1.0;                 // 0 to 1
		// Over those of a hearth, for the burn of a mountain (ALethesMountain).
		double Size = 1.0;                 // of the puffs
		double Rise = 1.0;                 // how high they go
		double Lean = 1.0;                 // how far the wind takes them
		double LifeTimes = 1.0;            // how long they last
	};
	void SetHearths(const TArray<FHearth>& InHearths) { Hearths = InHearths; }

	// Every frame: Fire, how much the hearths are lit (0 to 1); Light, the colour of the air (ALethesSky).
	void Drift(const FVector& Eyes, double Fire, bool bWindy, const FLinearColor& Light, float DeltaSeconds);

private:
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cards;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Paint;

	TArray<FHearth> Hearths;
	double Age = 0.0;
	double Lit = -1.0;
	double WindCmPerSecond = 40.0;
};
