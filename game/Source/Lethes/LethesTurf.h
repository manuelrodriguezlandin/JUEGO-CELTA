// The grass, the dead leaves and the low heather at one's feet: tufts of a few blades on the ground round the camera, by
// squares that come and go with it. What grows where comes from the same layers as the colour of the ground
// (game/Fuentes/Terreno/capas_*.png), and the tufts take its colours, season included (tools/unreal/suelo_crear.py), so
// that where they end the ground goes on. Only near the ground: from the height of the gestor there are none.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesTurf.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;

UCLASS()
class LETHES_API ALethesTurf : public AActor
{
	GENERATED_BODY()

public:
	ALethesTurf();

	virtual void BeginPlay() override;

	// Where nothing grows: the huts and the old houses (X, Y and the radius in Z).
	void SetBare(const TArray<FVector>& InBare);

	// How black the ground is there (0 to 1; ALethesMountain::BurntAt): no tufts where it burnt. Asked again when the version changes.
	void SetBurnt(TFunction<double(double, double)> InBurnt, int32 InVersion);

	// Every frame.
	void Attend(const FVector& Eyes, bool bWindy);

	// How far it reaches at the lowest quality of the foliage (sg.FoliageQuality), and what each level adds.
	UPROPERTY(EditAnywhere, Category = "Lethes")
	float ReachCm = 3600.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	float ReachPerLevelCm = 1100.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	float TuftsPerM2 = 4.5f;

private:
	static constexpr int32 Kinds = 4; // grass, dead leaves, heather, pebbles

	struct FSquare
	{
		FIntPoint At = FIntPoint::ZeroValue;
		int32 Parts = INDEX_NONE; // its components: Pool[Parts * Kinds + kind]
		int32 Lod = -1;
	};

	void ReadLayers();
	// The share of each kind there, 0 to 1; what is missing to 1 is bare ground.
	void SharesAt(double X, double Y, double (&Out)[Kinds]) const;
	void Fill(FSquare& Square);
	int32 TakeParts();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Tufts;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pool;

	TArray<int32> FreeParts;
	TArray<FSquare> Squares;
	TArray<FVector> Bare;
	TFunction<double(double, double)> Burnt;
	int32 BurntVersion = 0;
	void Renew(); // the squares come back in a second
	TArray<uint8> Shares; // Kinds bytes for each square of the bake
	int32 Side = 0;       // squares of the bake on each side
	double StepCm = 400.0;
	FVector2D CornerCm = FVector2D::ZeroVector; // west and north
	double Reach = 0.0;
	double Wind = -1.0;
	bool bReady = false;
};
