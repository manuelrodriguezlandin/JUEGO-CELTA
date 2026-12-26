// First scene without art (ADR 0045): each person of Castrolandin is a
// cylinder (a stand-in for a capsule) at a test position for the activity of
// the slot shown, and each work a box that grows with its progress. Positions
// are test positions around the actor, not the real plan of the castro: the
// works do use the plots of data/construccion.json (decimetres -> centimetres).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "GalSimTypes.h"

#include "GalSimTestActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UGalSimSubsystem;
class ULethesAmbienceComponent;

UCLASS()
class LETHES_API AGalSimTestActor : public AActor
{
	GENERATED_BODY()

public:
	AGalSimTestActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Start the founding on BeginPlay if no simulation is running.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, Category = "GalSim")
	int32 Seed = 42;

	// Real seconds of one game day at x1 (handed to the subsystem; P1318: two minutes, 15 s of them night). -LethesVelocidad=1|2|3|aviso
	// on the command line starts at that speed (tools/unreal/primera.ps1 -Velocidad).
	UPROPERTY(EditAnywhere, Category = "GalSim")
	float SecondsPerDay = 120.0f;

	// Places of the agenda (field, forest, pasture...) sit on a ring this far away.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	float PlaceRingRadiusCm = 4500.0f;

	// Houses that sleep back in Alto do Castro gather here.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	FVector OldCastroOffsetCm = FVector(-9000.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "GalSim")
	float WalkSpeedCmPerSecond = 600.0f;

	// Move the player's pawn to look at the castro once it exists.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	bool bPlaceViewer = true;

	// Where the pawn starts, from the actor (cm). 212 m to the north-west and 40 m up, looking at
	// the actor: about 10.7 degrees down, so the horizon is in the first frame (docs/tareas-pc.md
	// 3.7). tools/unreal/primera_nivel.py puts the PlayerStart at the same place.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	FVector ViewerOffsetCm = FVector(-15000.0, -15000.0, 4000.0);

	// Said on screen after the date while the relief is today's MDT05 (finished rampart and ditches,
	// modern tracks), not the relief of year 1 (demo-unreal.md 12, R1). Empty it when that changes.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	FString ReliefNote = TEXT("relieve actual");

	UPROPERTY(EditAnywhere, Category = "GalSim")
	bool bShowOnScreenInfo = true;

	// The cylinders and boxes of the first scene. ALethesScene turns them off: it draws the huts, the people
	// and the livestock with the real pieces.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	bool bDrawStandIns = true;

	// Stand people and works on the ground below them (a vertical trace against WorldStatic, as
	// on the relief of Castrolandin in /Game/Maps/Primera); without a hit they stay at the
	// actor's height. About 28 traces per frame in the founding.
	UPROPERTY(EditAnywhere, Category = "GalSim")
	bool bSnapToGround = true;

private:
	UGalSimSubsystem* GetSim() const;
	UInstancedStaticMeshComponent* MakeLayer(const TCHAR* Name, UStaticMesh* Mesh);
	void ColorLayer(UInstancedStaticMeshComponent* Layer, const FLinearColor& Color);
	void RebuildWorks();
	void UpdatePeople(float DeltaSeconds);
	FVector TargetOf(const FGalSimPerson& Person, int32 Slot) const;
	// Height of the ground under a point in actor space, in actor space (0 without a hit).
	double GroundZ(const FVector& Local) const;

	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<USceneComponent> SceneRoot;

	// People by what they do in the slot shown.
	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<UInstancedStaticMeshComponent> PeopleAtHome;

	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<UInstancedStaticMeshComponent> PeopleBuilding;

	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<UInstancedStaticMeshComponent> PeopleAway;

	// Works: being built, and dwellings.
	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<UInstancedStaticMeshComponent> WorksBuilding;

	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<UInstancedStaticMeshComponent> WorksDwelling;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	// Weather beds and one-shots of U1a (sonido.md 17.4).
	UPROPERTY(VisibleAnywhere, Category = "GalSim")
	TObjectPtr<ULethesAmbienceComponent> Ambience;

	// -LethesCaptura=S and -LethesSalir=S on the command line (tools/unreal/primera.ps1 -Jugar):
	// a screenshot with the on-screen text S seconds after the first snapshot, and quit S seconds
	// after it. Negative = off.
	void CaptureAndQuit();
	float CaptureAfterSeconds = -1.0f;
	float QuitAfterSeconds = -1.0f;
	// -LethesCapturaCada=S: after the first, one more every S seconds (primera_juego_02.png, _03...).
	float CaptureEverySeconds = 0.0f;
	int32 CaptureCount = 0;
	double FirstSnapshotSeconds = -1.0;
	bool bCaptureRequested = false;
	bool bQuitRequested = false;

	TMap<int32, FVector> Positions; // current position of each person (actor space)
	int32 ShownDay = -1;
	bool bViewerPlaced = false;
};
