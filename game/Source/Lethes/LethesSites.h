// The sites of the huts to place today, on the ground (colocar, U3b; construccion.md 5.8, docs/tareas-pc.md 3.30,
// game/Fuentes/Solares): for the house chosen, the marked ones with their stakes, cord and the finial of their state,
// the other free ones with their stakes only, and the hut that is not there yet over the one under the cursor.
// What each site is worth and its words come from the core (FGalSimSitesView); here they are only drawn.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesSites.generated.h"

class UDecalComponent;
class UStaticMeshComponent;
class FLethesPlaces;
struct FGalSimSitePlot;
struct FGalSimSnapshot;

UCLASS()
class LETHES_API ALethesSites : public AActor
{
	GENERATED_BODY()

public:
	ALethesSites();

	// The sites for a house (0: nothing on the ground).
	void ShowHouse(const FGalSimSnapshot& Snapshot, int32 House, const FLethesPlaces& Places);

	// The hut that is not there yet, on that site (0: none).
	void SetHover(int32 Site);

	// The top of the central stake of a site of the house shown (where its word goes); false if it is not shown.
	bool TopOf(int32 Site, FVector& Out) const;

	// Interior radius of the hut of the house shown (cm), for the picking.
	double GetRadiusCm() const { return bSmall ? 230.0 : 280.0; }

private:
	UStaticMeshComponent* Piece(const FString& Name, const FTransform& Where);
	void Clear();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	UPROPERTY()
	TArray<TObjectPtr<UDecalComponent>> Furrows;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ghost;

	TMap<int32, FTransform> Upright; // by site: where its hut would stand, with its door
	TMap<int32, FVector> Tops;
	TSet<int32> Impossible;
	bool bSmall = true;
	int32 Hover = 0;
};
