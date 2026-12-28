// The stores of the castro as they grow and go down (U3, criterion 4; docs/tareas-pc.md 3.24): the woodpile, shared out
// among the huts where somebody sleeps, and the pile of stone and clay on the open ground of the croa. How much there
// is comes from the core (FGalSimCastro, in loads of 25 kg); which piece shows it, from "escalones" of
// game/Fuentes/Montones.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesHeaps.generated.h"

class UStaticMeshComponent;
class FLethesPlaces;
struct FGalSimSnapshot;

UCLASS()
class LETHES_API ALethesHeaps : public AActor
{
	GENERATED_BODY()

public:
	ALethesHeaps();

	// The heaps with so many loads of wood and of stone (bValid false: none), as they stand at this moment of the day
	// (FLethesDayShow); Homes, the huts where somebody sleeps (their pose and their radius in cm).
	void Sync(bool bValid, double WoodLoads, double StoneLoads, const TArray<TPair<FTransform, double>>& Homes, const FLethesPlaces& Places);

	// Where the stone is (for the tests).
	FVector GetStoneYard() const { return Yard; }

	// The heaps on the ground now, for the clicks on them.
	struct FHeap
	{
		FVector At = FVector::ZeroVector;
		bool bStone = false;
	};
	const TArray<FHeap>& GetHeaps() const { return Heaps; }

private:
	struct FStep
	{
		FString Piece;
		double From = 0.0;  // loads
		double Loads = 0.0; // what the piece looks like
	};

	bool Load(const TCHAR* Material, TArray<FStep>& Out) const;
	// The pieces for so many loads: the biggest while there is more, then the one of what is left.
	TArray<FString> PiecesFor(const TArray<FStep>& Steps, double Loads) const;
	void Put(int32& Next, const FString& Piece, const FTransform& Where, bool bStone = false);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces; // made once and used again

	TArray<FHeap> Heaps;
	TArray<FStep> Wood;
	TArray<FStep> Stone;
	FVector Yard = FVector::ZeroVector;
	bool bTried = false;
};
