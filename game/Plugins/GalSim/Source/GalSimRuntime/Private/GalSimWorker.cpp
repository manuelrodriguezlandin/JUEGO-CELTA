// Worker thread of the simulation (ADR 0045). See GalSimWorker.h.
#include "GalSimWorker.h"

#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "Misc/ScopeLock.h"

THIRD_PARTY_INCLUDES_START
#include "galsim/c_frontend.h"
THIRD_PARTY_INCLUDES_END

DEFINE_LOG_CATEGORY(LogGalSim);

FGalSimWorker::FGalSimWorker(uint64 InSeed, const FString& InDataDirectory)
	: Seed(InSeed)
	, DataDirectory(InDataDirectory)
{
	WakeEvent = FPlatformProcess::GetSynchEventFromPool(false);
}

FGalSimWorker::~FGalSimWorker()
{
	Shutdown();
	if (WakeEvent != nullptr)
	{
		FPlatformProcess::ReturnSynchEventToPool(WakeEvent);
		WakeEvent = nullptr;
	}
}

bool FGalSimWorker::Launch()
{
	if (Thread != nullptr)
	{
		return true;
	}
	Thread = FRunnableThread::Create(this, TEXT("GalSimWorker"), 0, TPri_Normal);
	return Thread != nullptr;
}

void FGalSimWorker::Shutdown()
{
	if (Thread != nullptr)
	{
		Thread->Kill(true); // calls Stop() and waits for Run() to return
		delete Thread;
		Thread = nullptr;
	}
}

void FGalSimWorker::RequestDays(int32 Days)
{
	if (Days > 0)
	{
		DaysRequested.fetch_add(Days);
		WakeEvent->Trigger();
	}
}

FGalSimSnapshotPtr FGalSimWorker::GetLatestSnapshot() const
{
	FScopeLock Lock(&Mutex);
	return Latest;
}

FString FGalSimWorker::GetError() const
{
	FScopeLock Lock(&Mutex);
	return ErrorMessage;
}

void FGalSimWorker::Stop()
{
	bStopRequested.store(true);
	if (WakeEvent != nullptr)
	{
		WakeEvent->Trigger();
	}
}

uint32 FGalSimWorker::Run()
{
	// The founding simulates decades of history first: about a second.
	char ErrorText[512] = {0};
	const double Started = FPlatformTime::Seconds();
	World = galsim_fe_start(Seed, TCHAR_TO_UTF8(*DataDirectory), ErrorText, sizeof(ErrorText));
	if (World == nullptr)
	{
		{
			FScopeLock Lock(&Mutex);
			ErrorMessage = FString::Printf(TEXT("galsim: %s (data: %s)"), UTF8_TO_TCHAR(ErrorText), *DataDirectory);
		}
		bFailed.store(true);
		UE_LOG(LogGalSim, Error, TEXT("%s"), *GetError());
		return 1;
	}
	UE_LOG(LogGalSim, Log, TEXT("galsim: founding created in %.0f ms (seed %llu, data %s)"),
		(FPlatformTime::Seconds() - Started) * 1000.0, static_cast<unsigned long long>(Seed), *DataDirectory);
	Publish(0.0);

	while (!bStopRequested.load())
	{
		if (DaysCompleted.load() < DaysRequested.load())
		{
			const double StepStart = FPlatformTime::Seconds();
			galsim_world_step_days(World, 1);
			Publish((FPlatformTime::Seconds() - StepStart) * 1000.0);
			DaysCompleted.fetch_add(1); // after Publish: "completed" means "visible"
		}
		else
		{
			WakeEvent->Wait(50); // ms; RequestDays and Stop wake it at once
		}
	}

	galsim_world_destroy(World);
	World = nullptr;
	return 0;
}

FName FGalSimWorker::AgendaLabel(TMap<uint32, FName>& Cache, uint32 What, uint32 Code) const
{
	if (const FName* Found = Cache.Find(Code))
	{
		return *Found;
	}
	char Buffer[128] = {0};
	const size_t Length = galsim_world_agenda_label(World, What, Code, Buffer, sizeof(Buffer));
	const FName Label = (Length > 0 && Length < sizeof(Buffer)) ? FName(UTF8_TO_TCHAR(Buffer))
	                                                            : FName(*FString::Printf(TEXT("%u"), Code));
	Cache.Add(Code, Label);
	return Label;
}

FName FGalSimWorker::WorkLabel(uint32 Type)
{
	if (const FName* Found = WorkLabels.Find(Type))
	{
		return *Found;
	}
	char Buffer[128] = {0};
	const size_t Length = galsim_world_work_label(World, Type, Buffer, sizeof(Buffer));
	const FName Label = (Length > 0 && Length < sizeof(Buffer)) ? FName(UTF8_TO_TCHAR(Buffer))
	                                                            : FName(*FString::Printf(TEXT("work%u"), Type));
	WorkLabels.Add(Type, Label);
	return Label;
}

const FString& FGalSimWorker::PersonName(uint32 Id)
{
	if (const FString* Found = Names.Find(Id))
	{
		return *Found;
	}
	FString Name;
	const size_t Length = galsim_world_person_name(World, Id, nullptr, 0);
	if (Length > 0)
	{
		TArray<char> Buffer;
		Buffer.SetNumZeroed(static_cast<int32>(Length) + 1);
		galsim_world_person_name(World, Id, Buffer.GetData(), static_cast<size_t>(Buffer.Num()));
		Name = FString(UTF8_TO_TCHAR(Buffer.GetData()));
	}
	return Names.Add(Id, Name);
}

static_assert(static_cast<uint32>(EGalSimRain::Storm) == GALSIM_RAIN_STORM, "EGalSimRain is GALSIM_RAIN_...");
static_assert(static_cast<uint32>(EGalSimBed::DrizzleWind) == GALSIM_FE_BED_DRIZZLE_WIND &&
	static_cast<uint32>(EGalSimBed::RainWind) == GALSIM_FE_BED_RAIN_WIND &&
	static_cast<uint32>(EGalSimBed::Storm) == GALSIM_FE_BED_STORM, "EGalSimBed is GALSIM_FE_BED_...");

static EGalSimRain ToRain(uint8 Code)
{
	return Code <= GALSIM_RAIN_STORM ? static_cast<EGalSimRain>(Code) : EGalSimRain::Dry;
}

void FGalSimWorker::CopyWeather(const galsim_weather& In, FGalSimWeather& Out)
{
	Out.bValid = true;
	Out.RainMorning = ToRain(In.rain[GALSIM_SLOT_MORNING]);
	Out.RainAfternoon = ToRain(In.rain[GALSIM_SLOT_AFTERNOON]);
	Out.RainEvening = ToRain(In.rain[GALSIM_SLOT_EVENING]);
	Out.RainNight = ToRain(In.rain[GALSIM_PERIOD_NIGHT]);
	Out.Beds.SetNum(static_cast<int32>(GALSIM_WEATHER_PERIODS));
	for (uint32 Period = 0; Period < GALSIM_WEATHER_PERIODS; ++Period)
	{
		const uint32 Bed = galsim_fe_bed_state(&In, Period);
		Out.Beds[static_cast<int32>(Period)] = Bed < GALSIM_FE_BED_STATES ? static_cast<EGalSimBed>(Bed) : EGalSimBed::Calm;
	}
	Out.bFrost = In.frost != 0;
	Out.bHeat = In.heat != 0;
	Out.bWind = In.wind != 0;
	Out.RainStreak = In.streak;
	Out.DryRun = In.dry_run;
}

void FGalSimWorker::Publish(double StepMilliseconds)
{
	const double ReadStart = FPlatformTime::Seconds();
	TSharedRef<FGalSimSnapshot, ESPMode::ThreadSafe> Snapshot = MakeShared<FGalSimSnapshot, ESPMode::ThreadSafe>();

	const galsim_date Date = galsim_world_date(World);
	Snapshot->Date.Year = Date.year;
	Snapshot->Date.bBCE = Date.year <= 0;
	Snapshot->Date.DisplayYear = Date.year <= 0 ? 1 - Date.year : Date.year;
	Snapshot->Date.DayOfYear = Date.day_of_year;
	Snapshot->Date.DaysElapsed = static_cast<int32>(galsim_world_days_elapsed(World));

	// People of the player's castro, in id order (the same calls as
	// sim/tests/c_frontend_sequence.c).
	const uint64 PersonCount = galsim_world_person_count(World);
	for (uint64 Index = 1; Index <= PersonCount; ++Index)
	{
		const uint32 Id = static_cast<uint32>(Index);
		galsim_fe_person Person;
		if (galsim_fe_read_person(World, Id, GALSIM_FE_PLAYER_SETTLEMENT, &Person) == 0)
		{
			continue;
		}
		FGalSimPerson& Out = Snapshot->People.AddDefaulted_GetRef();
		Out.Id = static_cast<int32>(Id);
		Out.Name = PersonName(Id);
		Out.bMale = Person.sex != 0;
		Out.AgeYears = Person.age_years;
		Out.Household = static_cast<int32>(Person.household);
		Out.Housing = Person.housing <= GALSIM_HOUSING_OWN_FINISHED ? static_cast<EGalSimHousing>(Person.housing)
		                                                            : EGalSimHousing::None;
		Out.SleepsInWork = static_cast<int32>(Person.sleeps_in);
		Out.Slots.SetNum(static_cast<int32>(GALSIM_AGENDA_SLOTS));
		for (uint32 Slot = 0; Slot < GALSIM_AGENDA_SLOTS; ++Slot)
		{
			FGalSimSlot& S = Out.Slots[static_cast<int32>(Slot)];
			S.Activity = static_cast<int32>(Person.activity[Slot]);
			S.ActivityLabel = AgendaLabel(ActivityLabels, GALSIM_AGENDA_LABEL_ACTIVITY, Person.activity[Slot]);
			S.Place = static_cast<int32>(Person.place[Slot]);
			S.PlaceLabel = AgendaLabel(PlaceLabels, GALSIM_AGENDA_LABEL_PLACE, Person.place[Slot]);
			S.Work = static_cast<int32>(Person.work[Slot]);
			S.Minutes = static_cast<int32>(Person.minutes[Slot]);
			if (Person.has_agenda != 0 && Snapshot->SlotMinutes[Slot] == 0)
			{
				Snapshot->SlotMinutes[Slot] = static_cast<int32>(Person.minutes[Slot]);
			}
		}
	}

	// Every work, in id order (index = id - 1).
	const uint32 WorkCount = galsim_world_work_count(World);
	Snapshot->Works.Reserve(static_cast<int32>(WorkCount));
	for (uint32 Id = 1; Id <= WorkCount; ++Id)
	{
		galsim_work Work;
		FGalSimWork& Out = Snapshot->Works.AddDefaulted_GetRef();
		if (galsim_world_work(World, Id, &Work) == 0)
		{
			Out.Id = static_cast<int32>(Id);
			Out.Status = EGalSimWorkStatus::Closed;
			continue;
		}
		Out.Id = static_cast<int32>(Work.id);
		Out.Type = static_cast<int32>(Work.type);
		Out.TypeLabel = WorkLabel(Work.type);
		Out.WorkClass = Work.work_class;
		Out.Status = Work.status <= GALSIM_WORK_CLOSED ? static_cast<EGalSimWorkStatus>(Work.status)
		                                               : EGalSimWorkStatus::Closed;
		Out.Condition = Work.condition;
		Out.OwnerPerson = static_cast<int32>(Work.owner);
		Out.PositionCm = FVector2D(Work.x_dm * 10.0, Work.y_dm * 10.0);
		Out.DiameterCm = static_cast<float>(Work.diameter_dm) * 10.0f;
		Out.DoorDegrees = static_cast<float>(Work.door_deg);
		Out.Progress = static_cast<float>(Work.progress) / 1000.0f;
		Out.HabitableProgress = static_cast<float>(Work.habitable_progress) / 1000.0f;
		Out.Roof = static_cast<float>(Work.roof) / 1000.0f;
		Out.Posts = static_cast<float>(Work.posts) / 1000.0f;
		Out.bPaused = Work.paused != 0;
	}

	// The weather of today and tomorrow (the same calls as the C test).
	galsim_weather Today;
	galsim_weather Tomorrow;
	FMemory::Memzero(&Today, sizeof(Today));
	FMemory::Memzero(&Tomorrow, sizeof(Tomorrow));
	if (galsim_fe_read_weather(World, &Today, &Tomorrow) != 0)
	{
		CopyWeather(Today, Snapshot->Weather);
		CopyWeather(Tomorrow, Snapshot->WeatherTomorrow);
	}

	Snapshot->StepMilliseconds = StepMilliseconds;
	Snapshot->ReadMilliseconds = (FPlatformTime::Seconds() - ReadStart) * 1000.0;

	FScopeLock Lock(&Mutex);
	Latest = Snapshot;
}
