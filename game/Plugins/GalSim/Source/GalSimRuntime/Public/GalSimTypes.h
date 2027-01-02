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

// The speeds of the gestor (U2 criterion 7; P191, menus.md 4.4): pause, x1, x2, x3 and "until the next warning".
UENUM(BlueprintType)
enum class EGalSimSpeed : uint8
{
	Paused = 0,
	Normal = 1,      // x1: a day in SecondsPerDayBySpeed[0] (120 s, P1318)
	Fast = 2,        // x2: 15 s
	Faster = 3,      // x3: 3 s
	UntilWarning = 4 // day after day until a warning of the text; only the sun moves (P1036)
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

// Season of the day (GALSIM_SEASON_..., astronomical).
UENUM(BlueprintType)
enum class EGalSimSeason : uint8
{
	Winter = 0,
	Spring = 1,
	Summer = 2,
	Autumn = 3
};

// Tiredness at the end of the day (GALSIM_TIRED_...): the words of the text.
UENUM(BlueprintType)
enum class EGalSimTired : uint8
{
	Rested = 0,
	ABit = 1,
	Tired = 2,
	VeryTired = 3,
	Exhausted = 4
};

// Cold of last night (GALSIM_COLD_...).
UENUM(BlueprintType)
enum class EGalSimCold : uint8
{
	None = 0,
	Much = 1,
	Frozen = 2
};

// Wet (GALSIM_WET_...).
UENUM(BlueprintType)
enum class EGalSimWet : uint8
{
	Dry = 0,
	WetAtNight = 1, // went to sleep wet
	Soaked = 2      // soaked beyond the tolerance
};

// Health (GALSIM_HEALTH_...).
UENUM(BlueprintType)
enum class EGalSimHealth : uint8
{
	Well = 0,
	Cough = 1,       // catarro
	Fever = 2,       // catarro with fever: stays home
	Chest = 3,       // mal de pecho: in bed, may die
	Convalescent = 4
};

// The fire of a house tonight (GALSIM_HEARTH_...).
UENUM(BlueprintType)
enum class EGalSimHearth : uint8
{
	Full = 0,
	Poor = 1, // wet wood, gorse: less warmth, smoke
	None = 2
};

// A node of the mountain (GALSIM_NODE_...).
UENUM(BlueprintType)
enum class EGalSimNode : uint8
{
	Patch = 0,
	Field = 1,
	Path = 2,
	Wood = 3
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

	// 0 = January (galsim_world_day).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Month = 0;

	// 1..31.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DayOfMonth = 1;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimSeason Season = EGalSimSeason::Winter;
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

	// When the slot is at home, the house she is in (household id): the mother's for who stays
	// with her the afternoon of a birth (calidad 0082); 0 when not at home.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 AtHouse = 0;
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

	// Block 2 (galsim_world_person_state): the needs in words at the end of the day.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	EGalSimTired Tired = EGalSimTired::Rested;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	bool bHungry = false;

	// Days going short of food.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 HungerDays = 0;

	// Share of the day's food eaten yesterday, 0..100.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 AtePercent = 100;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	EGalSimCold Cold = EGalSimCold::None;

	// The night that closes the day counts as a cold one (cold_night of galsim_person_state): what the news call «frío».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	bool bColdNight = false;

	// Cold of last night, whole degrees.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 ColdDegrees = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	EGalSimWet Wet = EGalSimWet::Dry;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	EGalSimHealth Health = EGalSimHealth::Well;

	// Fever, mal de pecho or a wound keep them in bed.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	bool bInBed = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	bool bWounded = false;

	// GALSIM_WOUND_...: 0 blow, 1 cut, 2 stab (when wounded).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 Wound = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	bool bWoundInfected = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 WoundDays = 0;

	// GALSIM_SEQUEL_... bits: 1 lame, 2 clumsy hand, 4 weak chest, 8 scar.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	int32 Sequels = 0;

	// Who minds this small child in each slot (person id; 0 nobody or not a small child).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	TArray<int32> Minders;

	// Site worked in the morning and the afternoon (code of FGalSimSnapshot::SiteLabels; -1 none).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	TArray<int32> Sites;

	// Skill levels 0..10 by skill code (FGalSimSnapshot::SkillLabels): the oficios.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim|Needs")
	TArray<int32> Skills;
};

// Block 1: the castro's stores (galsim_world_castro).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCastro
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	// Loads (about 25 kg each) in the woodpile and in the pile of stone and clay.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float WoodLoads = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float StoneLoads = 0.0f;

	// Days the woodpile lasts at this month's use; -1 unknown.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 WoodDays = -1;

	// People who should go for wood today (the woodpile is short).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 WoodRunners = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Houses = 0;

	// The mountain's grazing for the herd, 0..1 (1 good).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float Pasture = 1.0f;
};

// Block 1: a house (galsim_world_houses).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimHouse
{
	GENERATED_BODY()

	// Id of its lowest member (FGalSimPerson::Household).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Members = 0;

	// Expected heads of cattle, sheep, goats and pigs (round them for the animals shown).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<float> Heads;

	// Sown square metres by crop code (data/cultivos.json).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> SownM2;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 AcornsKcal = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bAcornsFull = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimHearth Hearth = EGalSimHearth::Full;

	// Site where its herd grazed today (-1: none; stabled or nobody herding).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 PastureSite = -1;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName PastureSiteLabel;

	// P854, P1549: days of mourning left counting today (0: not in mourning) and
	// whether today is its first day (the rite, the gathering at the door, P1546).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 MourningDaysLeft = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bMourningFirstDay = false;
};

// A crop of the food (galsim_world_crop): its code is its index in FGalSimHouse::SownM2.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCrop
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName Label; // data/cultivos.json

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 SowDay = 0; // days of the year, as FGalSimDate::DayOfYear

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 HarvestDay = 0;
};

// Block 1: a node of the mountain (galsim_world_mountain).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimMountainNode
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimNode Kind = EGalSimNode::Patch;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Site = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName SiteLabel;

	// In its site (patches and fields), and the patches of its site.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Count = 1;

	// Patches, woods and fields: 0 worked, 1 bramble, 2 gorse, 3 closed scrub.
	// Paths: 0 open, 1 narrow, 2 covered, 3 closed.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Stage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 IdleDays = 0;

	// Patches: days elapsed of the last burn; -1 never.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 LastBurnDay = -1;

	// Patches: burnt recently, still black.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bBlack = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 SoilLost = 0;

	// Fields: the house that has it (0 free), the days of clearing left before ploughing, burnt to open it.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	float ClearDaysLeft = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bBurnt = false;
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

	// Centre on the plan of the castro, in Unreal centimetres from the centre of the croa: X east,
	// Y = -north (the core keeps decimetres with y to the north; data/lugares_terreno.json "marco").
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

	// 0..1 of each task of the work, in the order of its "tareas" in data/construccion.json
	// (galsim_world_work_tasks), with their identifiers ("levantar_armazon", "mantear"...): each layer of a
	// hut shows by its own task (U1, ALethesHut).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<float> TaskProgress;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FName> TaskLabels;
};

// Block 3 (ADR 0045, P1034): a line of the report exactly as galsim_texto writes it
// (galsim/c_game.h). Unreal never writes its own phrases: it shows these.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimReportLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;

	// The day it tells of (news) or the report's day; days elapsed.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Day = 0;

	// False: the text cuts it with "... y N mas" (news only).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bShown = true;

	// Never cut: the war and the deaths of the castro (news only).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bKept = false;

	// ---- News only: what the Cronica reads (decision 0102; galsim_line and galsim_news of c_game.h). Every
	// word is the text's (GALSIM_NEWS_TEXT_...); the flags are decided in the core (news_text.cpp).
	// Who it is about: a person, or a house (its household id) with bWhoIsHouse; 0 nobody.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Who = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bWhoIsHouse = false;

	// 1 the grave, 2 what asks you to decide, 3 what changes, 4 the usual (P1297).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Block = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 FirstDay = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 LastDay = 0;

	// «Lo importante»: stays on top until looked at.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bImportant = false;

	// It came of an order of yours (the mark).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bYours = false;

	// The filters «El castro» and «Vecinos».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bCastro = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bOutside = false;

	// The event kind of its first line (event_kinds.hpp), for its icon; 0 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Kind = 0;

	// The theft case of a story (its number in «robos»); 0 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Story = 0;

	// The site it is about (as galsim_world_site_label); -1 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Site = -1;

	// The houses it touches (household ids): the filter «Mi casa».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Houses;

	// The line without its date, its days («26–29 de marzo»), a story's title and how it is.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Words;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString When;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Title;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString State;

	// A story's steps in order, each with its day (one step for a line of its own).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Steps;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> StepWhens;
};

// Block 3: the report of the day ("el parte"), part by part in the order the text writes them.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	// Reports written so far in the game (1 = the first); a new number is a new report.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Number = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 FromDay = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Header;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Population;

	// The bar: food, larder, firewood, acorns, prestige, weather, the eve of a burn, the cold.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Bar;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Today;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Assembly;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> News;

	// The eve of an assembly: the houses, the norms and the menu.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Eve;

	// The stop of a theft (what the party can do).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimReportLine> Theft;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Hidden = 0;
};

// Block 3: a warning of the day lived (what stops "seguir hasta aviso"), with its cause.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimWarning
{
	GENERATED_BODY()

	// GALSIM_WARNING_... of c_game.h: 7 death, 8 chest illness, 9 assembly eve, 10 food low,
	// 13 fire, 14 eve of a burn, 100 theft (other values may come).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Cause = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Detail = 0;

	// The person or house it is about (0 if none): where the camera goes.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Who = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Day = 0;

	// The words of the text ("ha muerto ...").
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;
};

// Block 4 (El comun): the command, prestige and rank (galsim_game_command).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCommand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	// What is left today, as the bar says it.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Prestige = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 MeanTrust = 0;

	// 0 "Te oyen", 1 "Te escuchan", 2 "Te siguen", 3 "Mandas".
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Rank = 0;

	// The rank in the text's words.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString RankLabel;

	// The rival voice (a person id), 0 if none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Rival = 0;
};

// Block 4: the lights of a house in the larder (galsim_game_larder).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderHouse
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Members = 0;

	// 0 food, 1-5 the seed of each crop, 6-9 the herd of each species; 0 red, 1 amber, 2 green, 3 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Lights;
};

// Despensa v2, D5 (despensa-v2.md §3-§5; decision 0086, without Tratos): the larder
// by states, categories and charts, as galsim_texto shows it. The figures and codes
// of galsim_game_larder_* and the words of galsim_game_larder_text: Unreal draws,
// never computes a state, a raya, a projection nor a phrase. States: 0 none («—»),
// 1 escasez, 2 justo por ahora, 3 suficiente, 4 para un año malo, 5 sobra.
// Categories: 0 food, 1 seed, 2 herd, 3 wood, 4 works. Units: GALSIM_LARDER_UNIT_...

// What the larder panel asks the worker for (UGalSimSubsystem::WatchLarder).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderWatch
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "GalSim")
	bool bOn = false;

	// A house (its household id) for its charts A and its month ahead; 0 none.
	UPROPERTY(BlueprintReadWrite, Category = "GalSim")
	int32 House = 0;

	// The unit of the charts: 0 kg, 1 days of food, 5 kg per person.
	UPROPERTY(BlueprintReadWrite, Category = "GalSim")
	int32 Unit = 0;

	bool operator==(const FGalSimLarderWatch& Other) const
	{
		return bOn == Other.bOn && House == Other.House && Unit == Other.Unit;
	}
};

// A card of the castro (galsim_larder_card and its words).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderCard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Category = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 State = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Unit = 0;

	// GALSIM_LARDER_CARD_...
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Flags = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Amount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 PerDay = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 RunsOut = -1;

	// By state (6): the bar of five steps.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Houses;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Word;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString HousesText;
};

// A row of «qué hay» (galsim_larder_item and its words).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Item = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Unit = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 State = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Flags = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Amount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Exact = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 PerDay = 0;

	// The rayas C, J, M and S of the woodpile and the pile (-1 none).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> Lines;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString AmountText;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString GoesText;
};

// A house in chart B (galsim_larder_bar and its words).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderBar
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Members = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 State = 0;

	// GALSIM_LARDER_BAR_...
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Flags = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Amount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Just = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Margin = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Slack = 0;

	// 8 parts: the food by class, the seed by crop, the herd by species.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> Parts;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> PartsHigh;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> PartStates;

	// GALSIM_LARDER_PART_...
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> PartFlags;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Cell;

	// The holgura as the player sees it («unos 40 kg por encima de lo justo»); empty with a range.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString SlackText;
};

// A point of chart A (galsim_larder_point), with its day in the text's words.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderPoint
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Value = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Seen = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 SeenHigh = 0;

	// The rayas C, J, M and S in the unit (the bands behind the line).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> Lines;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 People = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 State = 0;

	// GALSIM_LARDER_POINT_... (a harvest, a range)
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Flags = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 WoodDays = -1;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 WoodState = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 StoneLoads = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 StoneState = 0;

	// «7-III»
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString DayLabel;
};

// Chart D, part 1: the houses (and people) in each state on a day (6 each).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderCount
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Houses;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> People;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 CastroState = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString DayLabel;
};

// Chart D, part 2: «Quién tira del total», a house's change of holgura (kg or heads).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderPull
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Line = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 FromDay = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Change = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 SlackFrom = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 SlackTo = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name;
};

// The month that comes (galsim_larder_projection), day by day.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderAhead
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> Low;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> High;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> SeenLow;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int64> SeenHigh;

	// Bit k: day k is said without «?».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Known = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 StateLow = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 StateHigh = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> DayLabels;

	// «en un mes: entre justo por ahora y suficiente»
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Words;
};

// One category open: «qué hay», chart B and chart D (counts by weeks and by days, and who pulls
// over the month, the season and the year). Wood and works: only their item.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderCategory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderItem> Items;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderBar> Bars;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderCount> CountsDaily;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderCount> CountsWeekly;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPull> PullsMonth;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPull> PullsSeason;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPull> PullsYear;
};

// The whole larder of a day, while the panel watches it (bValid false otherwise, or in Una vida).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLarderView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FGalSimLarderWatch Watch;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderCard> Cards;

	// By category code (5).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderCategory> Categories;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPoint> CastroDaily;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPoint> CastroWeekly;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FGalSimLarderAhead CastroAhead;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPoint> HouseDaily;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLarderPoint> HouseWeekly;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FGalSimLarderAhead HouseAhead;

	// The words of the states, by state: «SUFICIENTE», «¿SUFICIENTE?», «suficiente».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> StateWords;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> StateWordsUnsure;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> StateWordsLower;

	// «la siega: a finales de julio»
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Harvest;

	// «sin contar robos, fuegos, tratos ni lo que decida la asamblea»
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString AheadNote;

	// «lo justo hoy: unos … kg · el margen: … · sobra desde …» (kg only)
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString CastroRayas;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString HouseRayas;
};

// Block 4: a proposal of the assembly's catalogue. The order is the command
// "proponer <Key> <letter>" (or "sondear", read only), sent with SendCommand.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimProposal
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Kind = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Key;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Letters;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> OptionTexts;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DefaultOption = 0;

	// It can go to the next assembly.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bInSeason = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 NextAssemblyDay = -1;
};

// Block 4: the answer of the text to a command sent with SendCommand.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimAnswer
{
	GENERATED_BODY()

	// 1 = the first command of the game; each snapshot keeps the last answers (FGalSimSnapshot::Answers), so a
	// widget shows those above the last Number it showed (two snapshots may come between two frames).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Number = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Command;

	// What galsim_texto would print (its checks and its "no", P686).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;

	// Orders it gave to the world (0: none; the text says why).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 OrdersSent = 0;
};

// The sheets and panels of the gestor as the text writes them (galsim_game_sheet; U2-U3). The values are the
// GALSIM_SHEET_... and GALSIM_PANEL_... of c_game.h. Id: the person, house (household id) or work of a sheet; 0 for a panel.
UENUM(BlueprintType)
enum class EGalSimSheet : uint8
{
	Person = 0,
	House = 1,
	Work = 2,
	Larder = 3,
	Herd = 4,
	PeoplePanel = 10,
	HerdPanel = 11,
	LarderPanel = 12,
	Commons = 13,
	Mountain = 14,
	Zones = 15,
	Works = 16,
	Skills = 17,
	Assembly = 18,
	Orders = 19,
	Plan = 20,
	Sites = 21,
	Thefts = 22,
	Me = 23,
	Home = 24,
	Known = 25,
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimSheetKey
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "GalSim")
	EGalSimSheet Kind = EGalSimSheet::Person;

	UPROPERTY(BlueprintReadWrite, Category = "GalSim")
	int32 Id = 0;

	bool operator==(const FGalSimSheetKey& Other) const { return Kind == Other.Kind && Id == Other.Id; }
};

// A sheet or panel of the day: its lines, as the text writes them (bValid false: nothing to show).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimSheet
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FGalSimSheetKey Key;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Lines;

	// A person: what she would surely answer to each errand of FGalSimZonesView::Errands (empty: she may go).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> ErrandNo;
};

// Block 5 (Una vida): a card of "Quien eres" ("elegir <n>", n = index + 1).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLifeCard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Person = 0;

	// Its two lines, as the text writes them.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;
};

// Block 5: the lines of one part of the view (galsim_game_view_line).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimViewPart
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Lines;
};

// Block 5: someone who came up in the slot being lived. The wheel: each open
// answer (AnswerNumbers, 1-3, with its AnswerTexts) is the command
// "responder <Talk> <n>" if Talk > 0, else "responder comida <n>" (a house
// asking for food). A HELP approach is answered with "hacer ..." (Detail is
// the activity); CARE_FOR_ME with "hacer cuidar".
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimApproach
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Who = 0;

	// GALSIM_APPROACH_...: 1 care for me, 2 assembly, 3 how are you, 4 food, 5 help, 6 chat, 7 lend, 8 trade.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Motive = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Detail = 0;

	// It stopped the time (else said in passing).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bCuts = false;

	// Its chat's number + 1 (0 none).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Talk = 0;

	// Its line as the slot says it (the subtitle).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Line;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> AnswerNumbers;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> AnswerTexts;
};

// Block 5: a chat of today (M2). Its answer: "responder <Number + 1> <n>".
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimTalk
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Number = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Who = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Slot = 0;

	// 0: a line of company, nothing to answer.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Topic = 0;

	// What is said, without who nor quotes.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Said;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> AnswerNumbers;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> AnswerTexts;

	// 1-3 if given today; 0 not yet (the default at night).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Answered = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bCuts = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bEvening = false;
};

// Block 5: Una vida (galsim_game_life and the last view). The time moves with
// the player's commands (SendCommand: "elegir 2", "seguir", "dormir"...).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimLife
{
	GENERATED_BODY()

	// False in El comun.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bActive = false;

	// Nobody led yet (or her life ended): choose one of Cards.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bChoosing = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimLifeCard> Cards;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Person = 0;

	// 0 morning, 1 afternoon, 2 evening, 3 the night.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Slot = 0;

	// Her plan in this slot after her decisions (the people's Slots of this snapshot are the day lived).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Activity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName ActivityLabel;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Place = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FName PlaceLabel;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Secondary = 0;

	// Site code of the slot (SiteLabels), -1 none.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Site = -1;

	// The evening of a visit: who receives her (0 none).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Visiting = 0;

	// The stop before leaving for a visit: "seguir" goes, "hacer cuidar" stays.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bLeaving = false;

	// A theft whose party she leads: "perseguir ...", "encuentro ...".
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bLeadStop = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bDead = false;

	// The thefts of her house, not known yet, that she decides on (their numbers in «robos», EGalSimSheet::Thefts).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Thefts;

	// The last view (slot or night), part by part: 0 header, 1 scene, 2 expected, 3 dawn, 4 state, 5 people, 6 prompt.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 ViewNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimViewPart> ViewParts;

	// The time stopped before this view: why (the core's cut_code) and its words.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bCut = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 CutKind = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString CutWords;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimApproach> Approaches;

	// Whom she sees from her own eyes, by person id (P53): «Camalus, tu tío».
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TMap<int32, FString> LookedAt;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimTalk> Talks;
};

// Colocar (construccion.md 5.8, P1480-P1489): one solar for one house, as the text values it
// (galsim_game_sites). Unreal paints the stakes, the finial by State and, on the marked ones, a
// widget with the icon of Reason and its Word over the central stake; the sheet on hover is Sheet.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimSitePlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0; // the household id it is valued for

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Site = 0; // its number: the command is "sitio <house> <site>"

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FVector PositionCm = FVector::ZeroVector; // X east, Y = -north, from the centre of the croa (Z 0: lay it on the ground)

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 DiameterDm = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Free = 0; // GALSIM_SITE_FREE, TOO_SMALL (hatched), TAKEN (not shown)

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 State = 1; // GALSIM_SITE_GOOD (ramo), FAIR (madeja), BAD (aspa)

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Reason = 255; // GALSIM_SITE_FLAT... or GALSIM_SITE_NO_REASON (no icon)

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Rank = 0; // 1-3: a marked one (finial and icon); 0 a plain stake

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 ChosenBy = 0; // the house given it today, 0 none

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Word; // the word over the stake (the main reason), from the text

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString StateWord;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Sheet; // the sheet on hover, as the text writes it (free solars only)
};

// The houses with a hut to place today (the card of the report) and their solars; empty otherwise.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimSitesView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Houses; // in the card's order

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimSitePlot> Plots; // every solar of the castro for every house of the card
};

// The zones on the ground (galsim_game_zones): one open, or marked for tomorrow (Id 0).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimZone
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Id = 0; // "zona quitar <id>"; 0 marked for tomorrow

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 House = 0; // a field: the house that took it (tomorrow's: that it is offered to); 0 none

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Kind = 0; // GALSIM_ZONE_FIELD, PASTURE, WOOD, HUNT, FISH, GATHER, STONE

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Site = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 People = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bStopped = false;
};

// The zones of El comun with the text's words, to paint and mark them on the ground (in Una vida, only SiteNames).
// An errand that can be asked (galsim_game_errands): «encargo <person> <Command> <days>» to somebody, or
// «encargo <Command> <days>» for the card of whom to ask.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimErrand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Name; // «Cazar en el bosque»

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Command; // «cazar bosque»

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Sites; // the sites of its place
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimZonesView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimZone> Zones;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> KindNames; // by kind

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> KindWords; // by kind, for the command: "zona <kind word> <site name> [house id]"

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> SiteNames; // by site

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> KindsOpen; // by site: bit k, kind k can still be marked there

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Sheets; // by site: what the text says of it

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Houses; // whom a field can be offered to, and how the text names each

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> HouseNames;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimErrand> Errands; // the same every day
};

// P1832: what passed from one house to another today (galsim_handover), carried in the evening.
UENUM(BlueprintType)
enum class EGalSimHandover : uint8
{
	None = 0,
	Loan = 1,
	Repaid = 2,
	Compensation = 3,
	Trade = 4,
	Seed = 5,
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimHandover
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 FromMember = 0; // someone of the house that gives

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 ToMember = 0; // someone of the house that receives

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimHandover Kind = EGalSimHandover::None;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Good = 14; // 0-5 a food class, 6-9 a species (cattle, sheep, goats, pigs), 14 food of several kinds

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Amount = 0; // kg of food, or whole heads
};

// P1830: the gesture of a head at the end of the assembly's gathering (galsim_head_vote).
UENUM(BlueprintType)
enum class EGalSimVote : uint8
{
	None = 0,
	Agree = 1,
	Doubt = 2,
	Refuse = 3,
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimHeadVote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Household = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Head = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimVote Vote = EGalSimVote::None;
};

// ADR 0104 (P1840): a meeting of this evening for a dispute the player mediated or settled (galsim_plea_meeting), before
// the door of who mediates; who goes is the agenda's evening (FGalSimSlot::AtHouse).
UENUM(BlueprintType)
enum class EGalSimPlea : uint8
{
	Pending = 0,
	Peace = 1,
	Failed = 2,
	Settled = 3,
	RefusedByHouse = 4,
	RefusedByAccused = 5,
};

USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimPleaMeeting
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Conflict = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Host = 0; // the person who mediates; 0: in the croa

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 HouseMember = 0; // someone of the house that complains

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 AccusedMember = 0; // someone of the house pointed at

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bSettled = false; // you settled it; false, you mediated

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimPlea Result = EGalSimPlea::Pending;
};

// A theft against the castro (galsim_theft_case), for the footprints at dawn (docs/tareas-pc.md 3.29). Never who
// robbed: the text says it when the castro knows it.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimTheft
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Day = 0; // the night of the theft (days elapsed)

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Number = 0; // the number of "robos"

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 HouseMember = 0; // someone of the house robbed

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Trail = 255; // GALSIM_TRAIL_...: 0 to one neighbour, 4 wiped by the rain, 5 lost in the river, 6 not followed, 7 to several

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bRained = false; // that night or the morning after: the prints are not fresh

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Thieves = 0; // 0: unknown

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<int32> Heads; // that left the enclosure: cattle, sheep, goats, pigs
};

// The decision cards (ADR 0099, decision 0098; galsim_game_cards of c_game.h): where a card comes from
// (GALSIM_CARD_SOURCE_...) and what kind it is (GALSIM_CARD_CHOOSE...). The worker checks the values.
UENUM(BlueprintType)
enum class EGalSimCardSource : uint8
{
	None = 0,
	Sites = 1,     // the huts to place (P1480)
	SiteHouse = 2, // the hut of one house (Subject: the household id): light its stakes on the ground
	Goal = 3,      // the goal of the year (P1349)
	Proposal = 4,  // a proposal for tomorrow's assembly (Subject: its kind, 100-115)
	Assembly = 5,  // tomorrow's assembly, that opens its proposals
	SiteMove = 6,  // T1.3: the chosen site displaces a begun hut (Subject: the household id)
	Step = 7,      // the second step of a proposal (Subject: its kind)
	NotPassed = 8, // T2.20: a proposal of yours that did not pass
	Food = 9,      // T3.1: a house the food does not reach the harvest (Subject: the household id)
	Seed = 10,     // T3.2: a house without the seed of a crop
	LifeLend = 11, // T3.3, Una vida: they ask your house for food
	Theft = 12,    // T4.1: tonight's theft (the cards of the robo, ADR 0099 third part): they hold the clock at night
	TheftMet = 13, // T4.2: if you catch them and they stand
	TheftDrop = 14, // T4.3: if they drop the cattle
	ErrandNo = 15, // T5.2: the «no» to an errand (Subject: the person)
	FieldNo = 16,  // T5.3: the «no» to a field
	ErrandAsk = 17, // T5.1: whom to ask an errand
	ErrandList = 18, // T5.1, «Otra persona»
	Plea = 19,       // ADR 0104: a dispute between houses, Mediar, Zanjar or Dejarlo (Subject: its id)
	PleaSide = 20,   // its step «¿Das la razón a alguna?»
	PleaSettle = 21, // its step «¿Qué arreglo?» (the last one known: FGalSimWorker::PublishCards; a newer one comes as None)
};


UENUM(BlueprintType)
enum class EGalSimCardType : uint8
{
	Choose = 0,   // a dilemma, 2-4 buttons
	Map = 1,      // many options with a place (the huts)
	Sequence = 2, // one of several in a row (the assembly)
	Know = 3,     // nothing to decide
};

// A chip of a card: an icon of the closed list (GALSIM_ICON_..., P1808: 1 food, 2 seed, 3 people, 4 child, 5 hut,
// 6 herd, 7 wood, 8 trust, 9 prestige, 10 days, 11 danger, 12 track, 13 site, 14 assembly) and its words.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCardChip
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Icon = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;
};

// A button of a card: its verb and what it will bring as the people know it, or, grey, why it cannot. The command
// it runs is the core's (galsim_game_choose): Unreal never sees nor writes it.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCardOption
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Verb;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Then;

	// Empty when it can.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString WhyNot;

	// «lo que harán»: what happens if the player does not decide.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bDefault = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bPossible = true;

	// It opens other cards (the huts house by house, the proposals of the assembly, a step of a proposal).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bOpens = false;

	// P1804: it can be insisted (UGalSimSubsystem::ChooseCard with bInsist).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bInsist = false;

	// Its own chips (the probe of this option), shown while the cursor is on it; the card's are those of its first one.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FString> Chips;

	// GALSIM_CARD_REASON_... when not possible.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Reason = 0;
};

// One decision, as the text writes it (TextGame::cards): every word is the core's.
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCard
{
	GENERATED_BODY()

	// For UGalSimSubsystem::ChooseCard; stable during the day, never the same another day.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Key = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimCardSource Source = EGalSimCardSource::None;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	EGalSimCardType Type = EGalSimCardType::Choose;

	// The household id of a hut, the kind of a proposal; 0.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Subject = 0;

	// It stops the time until it is decided (0078).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bStops = false;

	// One of the at most 3 in sight (the rest, «y N más»).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bShown = false;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Title;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Situation;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimCardChip> Chips;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimCardOption> Options;

	// What happens if the player does not decide (without its label «Si no decides:»).
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString IfNot;

	// «¿Por qué?»: the long text of today, as the text writes it.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Why;
};

// A thing of «Lo que toca» (P1810): its icon, its words and the card its «Cómo» opens (0: none).
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimTodo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int64 Card = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	int32 Icon = 0;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString Text;
};

// The cards of now (El comun; empty in Una vida): the queue in the core's order (the first is the open one) and
// «Lo que toca».
USTRUCT(BlueprintType)
struct GALSIMRUNTIME_API FGalSimCardsView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimCard> Cards;

	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	TArray<FGalSimTodo> Todo;

	// What insisting brings (P1804), as the text says it.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	FString InsistThen;

	// Some card of the queue stops the time.
	UPROPERTY(BlueprintReadOnly, Category = "GalSim")
	bool bStops = false;

	const FGalSimCard* Find(int64 Key) const
	{
		return Cards.FindByPredicate([Key](const FGalSimCard& One) { return One.Key == Key; });
	}
};

// What the day of a snapshot began with: the end of the day before, as the worker published it (GalSimDayShow.h;
// docs/qa/unreal-sincronia.md 4.1). Only what the scene shows growing through the day. bValid false on the first day
// or after a jump (then the scene shows the end of the day, as before).
struct FGalSimDawn
{
	bool bValid = false;
	int32 Day = -1; // days elapsed of the day it is the end of
	float WoodLoads = 0.0f;
	float StoneLoads = 0.0f;
	TArray<FGalSimWork> Works; // by id, as FGalSimSnapshot::Works
	TSet<int32> SleptCold;     // who was cold the night this day began with (FGalSimPerson::bColdNight is of the night that closes its day)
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
	FGalSimCastro Castro;                  // block 1: the player's castro
	TArray<FGalSimHouse> Houses;           // block 1: in house-id order
	TArray<FGalSimMountainNode> Mountain;  // block 1: patches and woods, fields, paths
	TArray<FGalSimCrop> Crops;             // by crop code, the same every day
	TArray<FName> SiteLabels;              // by site code (data/zonas.json), shared by every day
	TArray<FName> SkillLabels;             // by skill code (data/habilidades.json)
	// Work point of each site code (data/lugares_terreno.json "punto_trabajo"), in Unreal cm from the
	// centre of the croa (X east, Y = -north, Z the year-1 height); bSiteHasWorkPoint false when unknown.
	TArray<FVector> SiteWorkPointsCm;
	TArray<bool> SiteHasWorkPoint;
	FGalSimReport Report;             // block 3: the report written this day
	TArray<FGalSimWarning> Warnings;  // block 3: the warnings of this day
	FGalSimCommand Command;                 // block 4: prestige and rank
	TArray<FGalSimLarderHouse> Larder;      // block 4: the lights of each house
	FGalSimLarderView LarderView;           // D5: the larder v2, while watched (UGalSimSubsystem::WatchLarder)
	FGalSimSitesView Sites;                 // colocar (P1480): the huts to place today and their solars
	FGalSimZonesView Zones;                 // the zones open or marked for tomorrow and the words of each site
	TArray<FGalSimTheft> Thefts;            // the thefts against the castro, by number
	TArray<FGalSimHandover> Handovers;      // P1832: what passes from one house to another today
	TArray<FGalSimPleaMeeting> Pleas;       // ADR 0104: the meetings of this evening for the disputes you spoke in
	bool bAssemblyDay = false;              // P1830: today the assembly meets (in the croa, in the evening)
	TArray<FGalSimHeadVote> HeadVotes;      // P1830: the gesture of each head at the end of it
	FGalSimCardsView Cards;                 // ADR 0099: the decision cards of now and «Lo que toca»
	TArray<FGalSimProposal> Proposals;      // block 4: the assembly's catalogue
	TArray<FGalSimAnswer> Answers;          // block 4: the last answers (by Number), the newest last
	TArray<FGalSimSheet> Sheets;            // U2-U3: the sheets and panels watched (UGalSimSubsystem::WatchSheets)
	// The names of the activity, place and slot codes in the text's words (GALSIM_AGENDA_LABEL_..._NAME):
	// the wheel of Una vida lists them; its commands take the identifiers (FGalSimSlot::ActivityLabel).
	TArray<FString> ActivityNames;
	TArray<FName> ActivityIds;
	TArray<FString> PlaceNames;
	TArray<FName> PlaceIds;
	FGalSimLife Life;                       // block 5: Una vida (People and Date are then the day lived)
	FGalSimDawn Dawn;                       // the end of the day before: what this day began with (GalSimDayShow.h)
	int32 GameNumber = 0; // grows when a saved game is loaded: the scene starts again
	double StepMilliseconds = 0.0; // cost of the day in the core
	double ReadMilliseconds = 0.0; // cost of building this snapshot
};

using FGalSimSnapshotPtr = TSharedPtr<const FGalSimSnapshot, ESPMode::ThreadSafe>;
