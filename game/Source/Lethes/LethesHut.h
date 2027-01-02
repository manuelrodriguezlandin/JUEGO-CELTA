// A hut of the core (U1, criterion 4): one actor per open work with a plot of its own (dwelling or
// shelter), built from Xoan's pieces (game/Fuentes/Cabanas, imported to /Game/Castro/Cabanas by
// tools/unreal/cabanas.ps1). Each layer shows when the core gives its task as begun (galsim_world_work_tasks):
// posts, wattle, daub, roof, door and hearth; the wattle and the daub grow round the wall with the
// material parameter "Avance" (UV_Avance of the manifest). Beside a hut being built, the piles of its
// materials: logs, stone, earth and heather, while the task that uses them is not done.
//
// The pieces are a table in LethesHut.cpp (HutLayers, HutPiles); tools/validar_unreal.py checks it
// against game/Fuentes/Cabanas/manifiesto.json and data/construccion.json.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "GalSimTypes.h"

#include "LethesInterior.h"

#include "LethesHut.generated.h"

class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class FLethesPlaces;

UCLASS()
class LETHES_API ALethesHut : public AActor
{
	GENERATED_BODY()

public:
	ALethesHut();

	// Whether the work is drawn as a hut (a type of the table with a plot of its own).
	static bool IsDrawn(const FGalSimWork& Work);

	// Where a hut stands on the plot under a point: on the ground, with the plot's small shift and its door (yaw 0 the
	// door to +X); DoorDegrees, the bearing of the core if it gives one (0: none). The one rule of the huts and of the
	// sites to choose (ALethesSites).
	static FTransform PlotPose(const UWorld* World, const FLethesPlaces& Places, const FVector2D& PositionCm, float DoorDegrees,
		double FallbackZ, const AActor* Ignore);

	// Whether a dwelling of that interior diameter takes the pieces of 4 m (else those of 5).
	static bool IsSmall(float InDiameterCm);

	// Places the hut on its plot and shows the layers of the day. Cheap when nothing changed.
	void ShowWork(const FGalSimWork& Work, const FLethesPlaces& Places);

	// What is inside (docs/tareas-pc.md 3.32), each frame. A hut where nobody sleeps has nothing inside; with the
	// camera near, the bench, the beds, the hearth and the objects of the state of the light, and its embers lit. The
	// closed door of the evening and the night shows from any distance.
	// bAsleep: somebody sleeps in there now, and the beds of the night have people in them.
	void ShowInside(ELethesInside State, bool bLivedIn, bool bAsleep, const FVector& Camera, double Seconds);

	// 0 the first year; 1 after a winter or two of smoke (ALethesScene counts from the first night somebody slept there).
	UPROPERTY(EditAnywhere, Category = "Lethes")
	float SmokeAge = 0.0f;

	// Whether a point (the camera) is inside the walls, and how high its floor is over the ground at its centre.
	bool Contains(const FVector& Point) const;
	float GetFloorCm() const { return FloorCm; }

	// How strong the sun of the level is beside the real one (100 000 lux): by day the embers go down with it, or in
	// a level with a sun of 10 lux they would light the hut like a second sun.
	static float SunShare;

	int32 GetWorkId() const { return WorkId; }

	// The piles shown beside it: X, Y and how far from there a beast can lie down (ALethesAnimal::Piles).
	void AddPiles(TArray<FVector>& Out) const;

	// Interior diameter of the work (cm): how far from its centre a click still picks it (ALethesHud).
	float GetDiameterCm() const { return DiameterCm; }

	// Its type and status (the sheet itself is the text's «obra <n>», ALethesHud).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lethes")
	FName WorkType;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lethes")
	EGalSimWorkStatus Status = EGalSimWorkStatus::Building;

private:
	UStaticMeshComponent* LayerComponent(int32 Index, const TCHAR* MeshName);
	void SetAdvance(UStaticMeshComponent* Component, float Advance);
	UStaticMeshComponent* InsideComponent(int32 Index, const FLethesInsideRow& Row);
	void ShowInsideRow(int32 Index, const FLethesInsideRow& Row, bool bShow);
	void ShowOuterPieces(); // the door and the hearth of the hut, unless the inside has its own now

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	// One per row of the table, created the first time the row shows (index = row).
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PieceMeshes;

	TArray<float> ShownAdvance; // by row; -1 hidden
	// One per row of the layout of its diameter, created the first time the row shows, and the embers.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> InsideMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> InsideLights;

	TArray<float> LampLumens;   // of each light in the state shown
	TSet<int32> InsideMissing;  // rows whose mesh is not imported: not tried again
	int32 InsideKey = -1;       // what is shown (state, near, lived in, roof): nothing is done while it is the same
	bool bInsideNear = false;
	bool bInsideDoor = false;
	bool bInsideHearth = false;
	bool bRoofless = false;
	float FloorCm = 0.0f;       // the plot is levelled to its highest ground: the relief does not come up through the floor
	int32 WorkId = 0;
	float DiameterCm = 0.0f;
	bool bPlaced = false;
	FVector2D PlacedCm = FVector2D::ZeroVector;
};
