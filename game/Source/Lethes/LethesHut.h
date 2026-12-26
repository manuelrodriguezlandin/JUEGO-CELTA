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

#include "LethesHut.generated.h"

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

	// Places the hut on its plot and shows the layers of the day. Cheap when nothing changed.
	void ShowWork(const FGalSimWork& Work, const FLethesPlaces& Places);

	int32 GetWorkId() const { return WorkId; }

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

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	// One per row of the table, created the first time the row shows (index = row).
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PieceMeshes;

	TArray<float> ShownAdvance; // by row; -1 hidden
	int32 WorkId = 0;
	float DiameterCm = 0.0f;
	bool bPlaced = false;
};
