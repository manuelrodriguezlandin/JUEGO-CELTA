// An animal of a house's herd (U2): Xoan's livestock (game/Fuentes/Animales, imported to /Game/Castro/Animales
// by tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.20). ALethesScene spawns round(heads) of each species of
// each house (block 1, FGalSimHouse::Heads) and tells the herd where it is: the site where it grazed today
// (PastureSite) or by its house. Each animal keeps its coat and its size for good (a hash of house, species
// and number), wanders round the herd's centre at the velocidad_cm_s of its walk (times its size, so the
// hooves do not slide), grazes or stands, and lies down in the evening.
//
// The kinds are a table in LethesAnimal.cpp (AnimalKinds); tools/validar_unreal.py checks it against
// game/Fuentes/Animales/manifiesto.json when the manifest is there.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesAnimal.generated.h"

class ALethesPerson;
class UAnimSequence;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class LETHES_API ALethesAnimal : public AActor
{
	GENERATED_BODY()

public:
	ALethesAnimal();

	virtual void Tick(float DeltaSeconds) override;

	// Number of species of the core (GALSIM_SPECIES: cattle, sheep, goats, pigs).
	static constexpr int32 Species = 4;

	// Once: which animal it is. False when its meshes are not imported (the scene then stops trying).
	bool Setup(int32 House, int32 InSpecies, int32 Number);

	// Where its herd is: the centre and how far the animals stray from it. bEvening: they lie down.
	// bJump: put it there at once (the first time, or a herd that moved far while nobody looked).
	void SetHerd(const FVector& Centre, double RadiusCm, bool bEvening, bool bJump);

	// On a rope behind that person, until Lead(nullptr): a beast that passes from one house to another (P1832, ES1). Then
	// it goes to its herd (SetHerd).
	void Lead(ALethesPerson* Who);
	bool IsLedBy(const ALethesPerson* Who) const { return Who != nullptr && Leader.Get() == Who; }
	bool IsLed() const { return Leader.IsValid(); }

	// It is of another house from now on, with the same coat and size.
	void GiveTo(int32 House) { HouseId = House; }

	// The huts and shelters of the day (X, Y and the radius kept clear, cm), written by ALethesScene::SyncHuts: the
	// herd neither rests in them nor walks through them.
	static TArray<FVector> Obstacles;
	// The piles of earth, stone, logs and heather beside the works (the same shape): no beast rests on them, though one may
	// walk over an edge.
	static TArray<FVector> Piles;

	// Its house (household id) and species: a click on it opens the sheet of the house's herd (U2 criterion 5).
	int32 GetHouse() const { return HouseId; }
	int32 GetSpecies() const { return SpeciesIndex; }

	// The pause of the clock: it stops where it is, and so do its animations.
	void SetPaused(bool bInPaused);

	// The asset paths of a kind, for the log and the checks.
	static FString MeshPath(int32 InSpecies, bool bRam);

private:
	void Play(UAnimSequence* Animation, float Rate);
	void PickNextSpot();
	// A step towards Spot on the ground, round the huts; the cm that were left.
	double StepToSpot(double Step, float DeltaSeconds);
	void Follow(const ALethesPerson& Who, float DeltaSeconds);
	void DrawRope(const ALethesPerson* Who);

	TWeakObjectPtr<ALethesPerson> Leader;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Rope; // pieces of the cord, from her hand to its neck

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> StandAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> GrazeAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> LyingAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Playing;

	uint32 Seed = 0;
	uint32 Draws = 0;
	int32 HouseId = 0;
	int32 SpeciesIndex = 0;
	float Size = 1.0f;
	float WalkCmPerSecond = 80.0f;
	FVector HerdCentre = FVector::ZeroVector;
	double HerdRadiusCm = 800.0;
	bool bLying = false;
	bool bPlaced = false;
	bool bWalking = false;
	FVector Spot = FVector::ZeroVector;
	double RestUntil = 0.0;
	UAnimSequence* RestAnim = nullptr;
	float FacingYaw = 0.0f;
	bool bPaused = false;
};
