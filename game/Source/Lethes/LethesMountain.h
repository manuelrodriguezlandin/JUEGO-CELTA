// The mountain through the years (diseno/monte.md 3.1 and 3.6; docs/tareas-pc.md 3.40): the scrub of each patch, wood and
// free field as tall as the days without work the core counts, the burn of the day running over its patch with its
// flames and its smoke, the black ground of the weeks after and the green that comes back. The core says which node
// burns, the day, and how long it is black (FGalSimMountainNode); how the fire runs over the afternoon is only drawn.
//
// One mask of 2 m cells over the crop says it all to the materials (tools/unreal/monte_crear.py, arboles_crear.py), so
// that no plant is touched one by one: R, when in the afternoon the fire of today gets there (0: not today); G, how tall
// the scrub is, and B how tall it was before today's fire (HeightRange); A, burnt (1 black; from BlackShare down, green).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesMountain.generated.h"

class ALethesSmoke;
class FLethesPlaces;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
struct FGalSimMountainNode;
struct FGalSimSnapshot;

UCLASS()
class LETHES_API ALethesMountain : public AActor
{
	GENERATED_BODY()

public:
	ALethesMountain();

	// Each new snapshot.
	void Sync(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);

	// Every frame: Phase, 0-2 the slot, 3 the night; Share, how far into it. Light, the colour of the air (ALethesSky).
	void Burn(int32 Phase, float Share, const FVector& Eyes, bool bWindy, const FLinearColor& Light, float DeltaSeconds);

	// A saved game was loaded: what was seen before does not count.
	void Forget();

	// How black the ground is there now (0 to 1), and a number that changes when it does (the turf).
	double BurntAt(double X, double Y) const;
	// How much black ground there is before a camera (0 to 1).
	double BurntBefore(const FVector& Eyes, const FRotator& Looking) const;
	int32 BurntVersion() const { return Version; }

	// Plants whose height this mask sets: nobody has to take them away from a field that is worked.
	static bool Follows(const UInstancedStaticMeshComponent& Plants);

	// For the tests (primera.ps1 -Recorrido monte:...): the patches of the crop as burnt so many days ago (0: burning, as
	// far as Share) or left so many days without work; Mode: 0 the core's, 1 burnt, 2 left.
	void Test(int32 Mode, int32 Days, double Share);
	bool GetFire(FVector& Out) const; // the foot of a column of smoke, for the camera of the tests

private:
	struct FNode
	{
		int32 Key = 0; // site << 8 | index << 1 | field
		int32 Site = 0;
		bool bField = false;
		TArray<int32> Cells; // in the order the fire takes them, from where the crew works
		FVector From = FVector::ZeroVector;
		bool bLate = false;    // reached in the second half of the afternoon
		bool bOutside = false; // beyond the crop: only its smoke is seen
	};

	void Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);
	void Paint(const FGalSimSnapshot& Snapshot);
	void PlaceFlames(int32 Step);
	FVector CellCm(int32 Cell) const;

	UPROPERTY()
	TObjectPtr<UTexture2D> Mask;

	UPROPERTY()
	TObjectPtr<UDecalComponent> Ground;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints; // the ground and every scrub

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Flames;

	UPROPERTY()
	TObjectPtr<ALethesSmoke> Smoke;

	FBox2D Crop = FBox2D(ForceInit);
	int32 Across = 0;
	int32 Down = 0;
	TArray<FNode> Nodes;
	TArray<FColor> Cells;      // what the mask shows
	TMap<int32, int32> Idle;   // by node: the days without work seen last, before a burn sets them to 0
	TMap<int32, int32> FieldBurnt; // by node: the day a field was first seen burnt
	TArray<int32> Burning;     // nodes that burn today
	TArray<FVector> Columns;   // the foot of each column of smoke
	TArray<FVector> ColumnsTo;
	int32 SeenDay = -1;
	int32 FlameStep = -1;
	double Front = 1.0;
	double Glow = 0.0; // how much still smokes after the fire
	int32 Version = 0;
	int32 TestMode = 0;
	int32 TestDays = 0;
	double TestShare = 0.0;
	bool bRepaint = false;
	bool bLaid = false;
	bool bPainted = false; // the mask has been written once
};
