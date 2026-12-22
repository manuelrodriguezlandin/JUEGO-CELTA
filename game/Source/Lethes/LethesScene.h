// The castro as the game shows it (U1-U2): the huts of the core's works, a person per living member of the
// castro and the livestock of each house, kept in step with the snapshot of the day (UGalSimSubsystem).
// Only reads the snapshot on the game thread; the core is never called from here (ADR 0041, 0045).
// ALethesGameMode spawns it when the level has none; it hides the stand-ins of AGalSimTestActor.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "GalSimTypes.h"

#include "LethesScene.generated.h"

class ALethesAnimal;
class ALethesHut;
class ALethesPerson;
class FLethesPlaces;
class UAnimSequence;
class UGalSimSubsystem;
class USkeletalMesh;

UCLASS()
class LETHES_API ALethesScene : public AActor
{
	GENERATED_BODY()

public:
	ALethesScene();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowHuts = true;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowPeople = true;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowHerds = true;

	// How far from her site's work point a person may stand (her corner of the field or the wood).
	UPROPERTY(EditAnywhere, Category = "Lethes")
	float SiteSpreadCm = 2500.0f;

	// The animals drawn of one species of one house at most.
	UPROPERTY(EditAnywhere, Category = "Lethes")
	int32 MaxAnimalsPerHerd = 40;

	// The mannequin (Epic's Third Person pack, /Game/Characters/Mannequins; tools/unreal/maniqui.ps1),
	// found by name at BeginPlay unless given here.
	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<USkeletalMesh> MaleMesh;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<USkeletalMesh> FemaleMesh;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<UAnimSequence> WalkAnim;

	// The pace of the walk animation at scale 1 (the mannequin's walk, about 1.5 m/s; to measure on the PC).
	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	float WalkAnimCmPerSecond = 150.0f;

	UGalSimSubsystem* GetSim() const;

private:
	void FindMannequin();
	void SyncHuts(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);
	void SyncPeople(const FGalSimSnapshot& Snapshot, int32 Slot, bool bNewDay, const FLethesPlaces& Places);
	void SyncHerds(const FGalSimSnapshot& Snapshot, int32 Slot, const FLethesPlaces& Places);
	// Where a person is in a slot, and the site or place it belongs to (for the route).
	FVector TargetOf(const FGalSimPerson& Person, int32 Slot, const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places,
		FName& OutArea) const;
	FVector HomeOf(int32 Work, const FGalSimSnapshot& Snapshot, FVector2D& OutCentre, float& OutDiameter) const;
	// Seconds of real time the slot lasts at the speed of now (to arrive in a part of it).
	double SlotRealSeconds(const FGalSimSnapshot& Snapshot, int32 Slot) const;
	bool FastForward() const;
	UAnimSequence* GestureAnimation(const FGalSimPerson& Person, int32 Slot);
	void SetPaused(bool bPaused);

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TMap<int32, TObjectPtr<ALethesHut>> Huts; // by work id

	UPROPERTY()
	TMap<int32, TObjectPtr<ALethesPerson>> People; // by person id

	UPROPERTY()
	TMap<int64, TObjectPtr<ALethesAnimal>> Animals; // by house, species and number (AnimalKey)

	// The animation of each gesture of game/Datos/gestos.json, loaded once (null while it has none).
	UPROPERTY()
	TMap<FName, TObjectPtr<UAnimSequence>> GestureAnims;

	FGalSimSnapshotPtr Shown;
	bool bShownPaused = false;
	int32 ShownDay = -1;
	int32 ShownSlot = -1;
	bool bMannequinMissing = false;
	TSet<int32> MissingSpecies; // species whose meshes are not imported: not tried again
	double NextLogSeconds = 0.0;
};
