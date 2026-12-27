// The inside of a dwelling (U4a, docs/tareas-pc.md 3.32): the layout of game/Fuentes/Interiores/manifiesto.json
// ("distribucion" and "estados"), read once. ALethesHut places its rows with the camera near; nothing of the
// layout or of the lights is written here but the flicker, which the manifest gives in words.
#pragma once

#include "CoreMinimal.h"

// The states of the light in the manifest; by day the door is open.
enum class ELethesInside : uint8
{
	Day = 0,
	Evening = 1,
	Night = 2
};

struct FLethesInsideRow
{
	FString Mesh;
	FString Folder;                    // Interiores, Objetos or Herramientas, in /Game/Castro
	uint8 States = 0;                  // a bit per ELethesInside
	FVector PlaceCm = FVector::ZeroVector;
	float YawDeg = 0.0f;
	bool bOfHut = false;               // a piece made for this diameter (SM_Int_D4_*): it scales with the plan
	bool bCollides = false;            // "colision" of the manifest (only the bench)
	bool bOld = false;                 // "edad_minima" 1: only in a hut with a winter or two of smoke
	bool bUnderRoof = false;           // hangs from the roof: goes with it
	bool bDoor = false;                // takes the place of SM_Vivienda_D<n>_Puerta
	bool bHearth = false;              // takes the place of SM_Vivienda_D<n>_Hogar
	bool bSleepers = false;            // the beds with people in them, only while somebody sleeps there ...
	bool bEmptyBeds = false;           // ... and the beds they take the place of
};

// Where somebody sits, grinds, weaves or sleeps inside ("sitios" of the manifest).
struct FLethesInsideSpot
{
	FName Gesture;
	FVector PlaceCm = FVector::ZeroVector;
	float YawDeg = 0.0f;
};

struct FLethesInsideLight
{
	FVector PlaceCm = FVector::ZeroVector;
	float Kelvin = 1500.0f;
	float Lumens = 100.0f;
	float SourceRadiusCm = 16.0f;
	float ReachCm = 300.0f;
	bool bShadows = true;
};

class LETHES_API FLethesInterior
{
public:
	static const FLethesInterior& Get();

	bool IsLoaded() const { return bLoaded; }

	// The rows of the 4 m hut or of the 5 m one.
	const TArray<FLethesInsideRow>& Rows(bool bSmall) const { return bSmall ? Small : Large; }
	const TArray<FLethesInsideSpot>& Spots(bool bSmall) const { return bSmall ? SmallSpots : LargeSpots; }
	const TArray<FLethesInsideLight>& Lights(ELethesInside State) const { return ByState[static_cast<int32>(State)]; }

	// 1 +- a few per cent: how the embers beat in that state (Index: each light on its own).
	static float Flicker(ELethesInside State, double Seconds, int32 Index);

	static const TCHAR* NameOf(ELethesInside State);
	static bool StateOf(const FString& Name, ELethesInside& Out);

private:
	bool Load(const FString& Path);

	bool bLoaded = false;
	TArray<FLethesInsideRow> Small;
	TArray<FLethesInsideRow> Large;
	TArray<FLethesInsideSpot> SmallSpots;
	TArray<FLethesInsideSpot> LargeSpots;
	TArray<FLethesInsideLight> ByState[3];
};
