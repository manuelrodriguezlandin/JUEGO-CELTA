// The fields of the castro through the year (U3, criterion 4; docs/tareas-pc.md 3.24): the parcels of each house's field
// with what it has sown, tile by tile of 2 m, as the crop stands that day (dug, sown, sprouting, grown, ripe, reaped,
// stubble), and the boundaries of the fields taken. What each house sows and the days of sowing and reaping come from
// the core; the pieces and the parcels, from game/Fuentes/Campos; the looks of the year, from game/Datos/campos.json.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesFields.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class FJsonObject;
struct FGalSimCrop;
struct FGalSimSnapshot;

// "parcelas" of game/Fuentes/Campos/manifiesto.json: the field of a house ("campo", from 1) in two or three parts.
struct FLethesParcel
{
	FString Piece;
	FName Site;
	int32 Field = 0;
	int32 Part = 0;
	FVector PlaceCm = FVector::ZeroVector;
	TArray<FVector2D> RingCm;
};

namespace LethesFieldLand
{
	constexpr double CellCm = 200.0; // "losa_m"

	// The manifest of the fields, read once (null without it), and its parcels.
	LETHES_API TSharedPtr<FJsonObject> Manifest();
	LETHES_API TSharedPtr<FJsonObject> ReadJson(const FString& Path);
	LETHES_API const TArray<FLethesParcel>& Parcels();

	// The cells of 2 m, counted from a corner, whose centre is inside a ring, a row at a time (column, row).
	LETHES_API void Cells(const TArray<FVector2D>& RingCm, const FVector2D& CornerCm, TFunctionRef<void(int32, int32)> Do);
}

UCLASS()
class LETHES_API ALethesFields : public AActor
{
	GENERATED_BODY()

public:
	ALethesFields();

	// The fields as they are on the day of the snapshot at this moment of it (FLethesDayShow): what is sown today laid
	// as far as SownShare (0..1), today's reaping shown once bReapingDone. Each new day and when either changes.
	void Sync(const FGalSimSnapshot& Snapshot, double SownShare = 1.0, bool bReapingDone = true);

	// Where someone of a house works in its own field on that site: the house together, on another stretch each week.
	// False if it has no field there.
	bool WorkPoint(FName Site, int32 House, uint32 Person, int32 Today, FVector& Out) const;

private:
	enum class EStage : uint8
	{
		None,
		Dug,
		Sown,
		Sprout,
		Grown,
		Ripe,
		Reaped,
		Stubble,
	};

	// What a house has in its field: a run of its cells with a crop.
	struct FStrip
	{
		int32 Crop = 0;
		int32 From = 0;
		int32 Count = 0;
		int32 SownDay = 0;   // days elapsed, as FGalSimDate: a snapshot may come many days after the last one
		int32 ReapedDay = 0;
	};

	struct FField
	{
		FName Site;
		int32 Number = 0;             // from 1
		TArray<FTransform> Tiles;     // laid on the ground, part by part
		TArray<int32> PartOfTile;     // the index of its parcel
		TArray<FStrip> Strips;
		int32 House = 0;
		bool bCleared = false;
	};

	struct FCropLook
	{
		FName Label;
		bool bWinter = false;
		FString Pieces[8]; // by EStage
		FString Sheaves;
		FLinearColor Green;
		FLinearColor Ripe;
		FLinearColor Dry;
		TMap<FString, FVector2D> Look; // by piece: "madurez" and "cubierta_suelo"
	};

	bool Load(const FGalSimSnapshot& Snapshot);
	void LayTiles();
	void ClearPlants(const TArray<int32>& Taken); // the shrubs and young trees of the level on the fields just taken
	EStage StageOf(const FGalSimCrop& Crop, bool bWinter, bool bSown, int32 Today, bool bReapingDone, double& OutRipeness) const;
	bool SowStrips(FField& Field, const FGalSimSnapshot& Snapshot, int32 Members, const TArray<int32>& SownM2);
	UHierarchicalInstancedStaticMeshComponent* Make(const TCHAR* Name, double CullCm);
	void Dress(UHierarchicalInstancedStaticMeshComponent& Component, const FString& Piece, double Ripeness, double Wet);
	UStaticMesh* Piece(const FString& Name) const;

	UPROPERTY()
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> CropTiles; // by crop code

	UPROPERTY()
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> CropSheaves;

	UPROPERTY()
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Boundaries;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Soils; // by parcel

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SoilPaint;

	TArray<FCropLook> Looks; // by crop code
	TArray<FField> Fields;
	TArray<FString> PieceShown; // by crop code
	TArray<int32> HousesShown;
	bool bTried = false;
	bool bReady = false;
	int32 ShownSown = -1; // the tiles of today's sowing laid last (FieldSteps of a share)

	// game/Datos/campos.json
	double HaPerPerson = 0.44;
	int32 DugDays = 25;
	int32 SownDays = 12;
	int32 RipeDays = 28;
	int32 ReapedDays = 20;
	double SproutWinter = 0.55;
	double SproutSpring = 0.3;
	double SheavesM2 = 175.0;
};
