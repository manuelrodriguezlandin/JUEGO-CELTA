// The weather beds of U1a (docs/diseno/sonido.md 17.3-17.4): with each snapshot of the core and the
// period shown, it picks the bed (FGalSimWeather::Beds, galsim_fe_bed_state), fades the four
// AmbientSounds that tools/unreal/sonido_primera.py puts in the level (found by their sound,
// lecho_*) and plays the one-shots of /Game/Sonido/U1a with their waits. It only reads the
// snapshot: it never calls the core (ADR 0041). Presentation only, so its own FMath random is fine.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "LethesAmbienceComponent.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UCLASS(ClassGroup = (Lethes), meta = (BlueprintSpawnableComponent))
class LETHES_API ULethesAmbienceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULethesAmbienceComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Fade between beds, real seconds (U1a-3); the speed of the clock never hastens it (P1036).
	UPROPERTY(EditAnywhere, Category = "Lethes|Sound")
	float FadeSeconds = 10.0f;

	// When the next period brings rain, the change starts this many real seconds before it (U1a-3).
	UPROPERTY(EditAnywhere, Category = "Lethes|Sound")
	float RainLeadSeconds = 30.0f;

	// The one-shots (robin, tawny owl, thunder) on or off.
	UPROPERTY(EditAnywhere, Category = "Lethes|Sound")
	bool bOneShots = true;

	// Name of a bed state ("calma" ... "temporal", the keys of BED_GAINS); "-" for none.
	static const TCHAR* BedName(int32 Bed);

	// Bed state now (0 calm ... 6 storm, EGalSimBed); -1 before the first snapshot.
	UPROPERTY(VisibleInstanceOnly, Category = "Lethes|Sound")
	int32 CurrentBed = -1;

private:
	enum EShot { Robin = 0, Owl = 1, Thunder = 2, ShotKinds = 3 };

	int32 ChooseBed(int32& OutSlot) const;
	void ApplyBed(int32 Bed, float Seconds);
	void UpdateShot(int32 Kind, bool bAllowed, float MinWait, float MaxWait, double Now);

	UPROPERTY()
	TArray<TObjectPtr<UAudioComponent>> Beds; // lecho_calma, lecho_viento, lecho_orballo, lecho_lluvia

	// The one-shots by kind (EShot); UHT takes no static arrays of containers.
	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> RobinShots;

	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> OwlShots;

	UPROPERTY()
	TArray<TObjectPtr<USoundBase>> ThunderShots;

	TArray<TObjectPtr<USoundBase>>& ShotsOf(int32 Kind)
	{
		return Kind == Robin ? RobinShots : (Kind == Owl ? OwlShots : ThunderShots);
	}

	UPROPERTY()
	TObjectPtr<USoundAttenuation> PanOnly; // spatialised, never attenuated: a 2D sound with a side

	double NextShotAt[ShotKinds] = {-1.0, -1.0, -1.0};
	int32 LastThunder = -1;
	int32 ForcedBed = -1; // -LethesTiempo=<state> (primera.ps1 -Tiempo): a fixed bed for listening tests
};
