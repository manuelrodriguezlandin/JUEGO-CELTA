// The zones of the castro painted on the ground (U3b, demo-unreal.md 5.1; docs/tareas-pc.md 3.30): the outline of every
// site of the valley and, over the ones marked, the veil of what is done there (the fields of each house by their
// parcels). One decal over the whole crop with a mask of 2 m cells, so it lies on the relief whatever its shape.
// What is marked and what can be comes from the core (FGalSimZonesView); here it is only drawn and found.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesZones.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
class FLethesPlaces;
struct FGalSimSnapshot;

// The crop in cells of 2 m, with the site and the field of each one (the zones on the ground and the mountain).
struct FLethesSiteCells
{
	FBox2D Crop = FBox2D(ForceInit);
	int32 Across = 0;
	int32 Down = 0;
	TArray<uint8> Sites;   // by cell: site + 1
	TArray<uint8> Parcels; // by cell: field << 3 | part (1...), 0 outside the fields
	int32 Used = 0;        // sites drawn

	void Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);
};

UCLASS()
class LETHES_API ALethesZones : public AActor
{
	GENERATED_BODY()

public:
	ALethesZones();

	// Paints the zones of the day (again only when they change), or takes the paint away.
	// The site of each cell of the ground, without painting anything yet (SiteAt).
	void Prepare(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);
	void Show(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);
	void Hide();

	// The site lit up (its code; -1 none).
	void SetOver(int32 Site);

	// The site under a point of the ground (its code), or -1.
	int32 SiteAt(const FVector2D& GroundCm) const;

private:
	void Lay(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places);

	UPROPERTY()
	TObjectPtr<UDecalComponent> Veil;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Paint;

	UPROPERTY()
	TObjectPtr<UTexture2D> Mask;

	FBox2D Crop = FBox2D(ForceInit);
	int32 Across = 0; // cells
	int32 Down = 0;
	TArray<uint8> Sites;   // by cell: site + 1
	TArray<uint8> Parcels; // by cell: field << 3 | part (1...), 0 outside the fields
	TArray<uint32> Painted; // what the mask shows, to paint it again only when it changes
	bool bLaid = false;
};
