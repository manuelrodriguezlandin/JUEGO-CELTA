// Blueprint view of the simulation (ADR 0045): plain copies of what the C
// interface gives for one simulated day. Codes are those of data/*.json and of
// sim/include/galsim/c_api.h; labels are their identifiers (e.g. "construir").
#pragma once

#include "CoreMinimal.h"

#include "GalSimTypes.generated.h"

// Where a person's house sleeps (GALSIM_HOUSING_..., design P314).
UENUM(BlueprintType)
enum class EGalSimHousing : uint8
{
	None = 0,
	OldCastro = 1,
	Shelter = 2,
	WithKin = 3,
	OwnHabitable = 4,
	OwnFinished = 5
};

// Status of a work (GALSIM_WORK_...).
UENUM(BlueprintType)
enum class EGalSimWorkStatus : uint8
{
	Building = 0,
	Habitable = 1,
	Finished = 2,
	Closed = 3
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimDate
{
	GENERATED_BODY()

	// Astronomical year: 0 = 1 BCE, -299 = 300 BCE.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Year = 0;

	// Year as written in the game (300 for 300 BCE); see bBCE.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DisplayYear = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bBCE = true;

	// 0..364.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DayOfYear = 0;

	// Days since the start of the history (the founding starts after decades of it).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DaysElapsed = 0;
};

// One slot of a person's day (morning, afternoon, evening by the hearth).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimSlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Activity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName ActivityLabel;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Place = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName PlaceLabel;

	// Work built on in this slot; 0 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Work = 0;

	// Length of the slot today, in minutes.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Minutes = 0;
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimPerson
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Id = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bMale = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 AgeYears = 0;

	// House: the id of its lowest member; 0 if not known yet.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Household = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimHousing Housing = EGalSimHousing::None;

	// Work (hut, shelter) where the house sleeps; 0 none (e.g. the old castro).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 SleepsInWork = 0;

	// Morning, afternoon and evening.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimSlot> Slots;
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimWork
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Id = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Type = 0;

	// Identifier of the type in data/construccion.json (e.g. "cabana").
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName TypeLabel;

	// GALSIM_WORK_CLASS_...: 0 house, 1 shelter, 2 repair, 3 common.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 WorkClass = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimWorkStatus Status = EGalSimWorkStatus::Building;

	// GALSIM_CONDITION_...: 0 sound, 1 leaking, 2 roofless, 3 twisted.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Condition = 0;

	// Reference person (owner); 0 vacant or common.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 OwnerPerson = 0;

	// Centre on the plan of the castro, in centimetres (the core keeps decimetres).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FVector2D PositionCm = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float DiameterCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float DoorDegrees = 0.0f;

	// 0..1: every task, and the tasks needed to sleep in it.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float Progress = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float HabitableProgress = 0.0f;

	// 0..1: what is left of the roof and of the posts (dwellings).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float Roof = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float Posts = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bPaused = false;
};

// Everything of one simulated day, built on the worker thread and then only read.
struct GALSIMRUNTIME_API FGalSimSnapshot
{
	FGalSimDate Date;
	TArray<FGalSimPerson> People; // living people of the player's castro, by id
	TArray<FGalSimWork> Works;    // every work, by id (closed ones included)
	int32 SlotMinutes[3] = {0, 0, 0};
	double StepMilliseconds = 0.0; // cost of the day in the core
	double ReadMilliseconds = 0.0; // cost of building this snapshot
};

using FGalSimSnapshotPtr = TSharedPtr<const FGalSimSnapshot, ESPMode::ThreadSafe>;
