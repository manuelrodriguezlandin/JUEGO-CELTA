// The light of the day (demo-unreal.md, U1 point 7): the sun where it is over Castrolandin on that day of the year, the
// moon by its age, and the grey of the rain. The morning goes from sunrise to noon, the afternoon to a little
// before sunset, the evening through the twilight and the night to the next dawn. Only at x1: a day in 15 or 3 seconds would flash, so
// from x2 on, and until the next warning, it stays mid-morning. Moves the lights that primera_nivel.py puts.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesSky.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
struct FGalSimSnapshot;

UCLASS()
class LETHES_API ALethesSky : public AActor
{
	GENERATED_BODY()

public:
	ALethesSky();

	virtual void BeginPlay() override;

	// Each frame while the clock goes: the phase (0-2 the slots, 3 the night) and how far into it. bMoves false: the
	// light stands still at the middle of the phase (Una vida) or, with bFlashes, in the middle of the morning.
	void Follow(const FGalSimSnapshot& Snapshot, int32 Phase, double Share, bool bFlashes, float DeltaSeconds);

	// Tests: that hour of the sun (0-24, 12 the noon) whatever the clock says; negative, the clock again.
	void SetTestHour(double Hour) { TestHour = Hour; }
	bool IsTesting() const { return TestHour >= 0.0; }

	// How dark it is outside: 0 by day, 1 in the night (the eye of the camera).
	float GetDarkness() const { return Darkness; }

	// Towards the sun or the moon at an hour of the sun: X east, Y south, Z up. Ahead: degrees along the ecliptic ahead
	// of the sun (the age of the moon).
	static FVector Towards(int32 DayOfYear, double Hour, double AheadDeg);
	static double SunsetHour(int32 DayOfYear);

	// The light of the full moon beside the sun of the level, far above the real one: the player has to see.
	UPROPERTY(EditAnywhere, Category = "Lethes")
	float FullMoon = 0.035f;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	float Starlight = 0.008f;

private:
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Moon;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	float SunLux = 10.0f;
	float FogDensity = 0.004f;
	FLinearColor FogColour = FLinearColor::Black;
	FLinearColor FogSunColour = FLinearColor::Black;
	double ShownHour = -1.0;
	double TestHour = -1.0;
	double Grey = 0.0; // 0 clear to 1 heavy rain
	float Darkness = 0.0f;
};
