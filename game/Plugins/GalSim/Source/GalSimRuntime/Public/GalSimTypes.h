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

// Rain of a period of the day (GALSIM_RAIN_...).
UENUM(BlueprintType)
enum class EGalSimRain : uint8
{
	Dry = 0,
	Drizzle = 1, // orballo
	Rain = 2,
	Storm = 3 // temporal
};

// Sound bed of a period (GALSIM_FE_BED_..., sonido.md 17.3; BED_GAINS of tools/unreal/sonido_primera.py).
UENUM(BlueprintType)
enum class EGalSimBed : uint8
{
	Calm = 0,
	Wind = 1,
	Drizzle = 2,
	DrizzleWind = 3,
	Rain = 4,
	RainWind = 5,
	Storm = 6
};

// The weather of one day (galsim_world_weather): the same for the whole district.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimWeather
{
	GENERATED_BODY()

	// False when the core gave no weather (then everything reads as a calm dry day).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	// Rain of each period: the three agenda slots and the night.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimRain RainMorning = EGalSimRain::Dry;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimRain RainAfternoon = EGalSimRain::Dry;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimRain RainEvening = EGalSimRain::Dry;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimRain RainNight = EGalSimRain::Dry;

	// Sound bed of each period (the same order), from the rain and the wind.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<EGalSimBed> Beds;

	// Frost at dawn, hot afternoon, windy day.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bFrost = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bHeat = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bWind = false;

	// Days in a row with rain (0 if dry) and without rain (0 if it rains), this one included.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 RainStreak = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DryRun = 0;

	// Rain of a period: 0..2 the slots, 3 the night.
	EGalSimRain RainOf(int32 Period) const
	{
		switch (Period)
		{
		case 0: return RainMorning;
		case 1: return RainAfternoon;
		case 2: return RainEvening;
		default: return RainNight;
		}
	}

	EGalSimBed BedOf(int32 Period) const
	{
		return Beds.IsValidIndex(Period) ? Beds[Period] : EGalSimBed::Calm;
	}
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
struct FGalSimSnapshot
{
	FGalSimDate Date;
	TArray<FGalSimPerson> People; // living people of the player's castro, by id
	TArray<FGalSimWork> Works;    // every work, by id (closed ones included)
	int32 SlotMinutes[3] = {0, 0, 0};
	FGalSimWeather Weather;         // today (the day of Date)
	FGalSimWeather WeatherTomorrow; // tomorrow, for the change that starts before the next period
	double StepMilliseconds = 0.0; // cost of the day in the core
	double ReadMilliseconds = 0.0; // cost of building this snapshot
};

using FGalSimSnapshotPtr = TSharedPtr<const FGalSimSnapshot, ESPMode::ThreadSafe>;
