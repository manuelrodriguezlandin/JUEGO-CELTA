// Worker thread of the simulation (ADR 0045). See GalSimWorker.h.
#include "GalSimWorker.h"

#include "HAL/Event.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

THIRD_PARTY_INCLUDES_START
#include "galsim/c_frontend.h"
THIRD_PARTY_INCLUDES_END

DEFINE_LOG_CATEGORY(LogGalSim);

FGalSimWorker::FGalSimWorker(uint64 InSeed, const FString& InDataDirectory, bool bInLife)
	: Seed(InSeed)
	, DataDirectory(InDataDirectory)
	, bLife(bInLife)
	, bCardsRunAlone(FParse::Param(FCommandLine::Get(), TEXT("LethesSinParar")))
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

void FGalSimWorker::QueueCommand(const FString& Command)
{
	{
		FScopeLock Lock(&Mutex);
		FQueued& Queued = Commands.AddDefaulted_GetRef();
		Queued.Command = Command;
	}
	WakeEvent->Trigger();
}

void FGalSimWorker::QueueChoice(int64 Key, int32 Option, bool bInsist)
{
	if (Key <= 0 || Option < 0)
	{
		return;
	}
	{
		FScopeLock Lock(&Mutex);
		FQueued& Queued = Commands.AddDefaulted_GetRef();
		Queued.bCard = true;
		Queued.Key = Key;
		Queued.Option = Option;
		Queued.bInsist = bInsist;
		// What the answer says it was: the text's own command for a card (galsim_game_choose writes the same).
		Queued.Command = FString::Printf(TEXT("tarjeta %lld %d%s"), static_cast<long long>(Key), Option + 1, bInsist ? TEXT(" insistir") : TEXT(""));
	}
	WakeEvent->Trigger();
}

void FGalSimWorker::WatchSheets(const TArray<FGalSimSheetKey>& Keys)
{
	{
		FScopeLock Lock(&Mutex);
		if (Keys.Num() == Watched.Num())
		{
			bool bSame = true;
			for (int32 Index = 0; Index < Keys.Num() && bSame; ++Index)
			{
				bSame = Keys[Index] == Watched[Index];
			}
			if (bSame)
			{
				return;
			}
		}
		Watched = Keys;
		bWatchedChanged = true;
	}
	WakeEvent->Trigger();
}

void FGalSimWorker::WatchLarder(const FGalSimLarderWatch& Watch)
{
	{
		FScopeLock Lock(&Mutex);
		if (Watch == LarderWatch)
		{
			return;
		}
		LarderWatch = Watch;
		bWatchedChanged = true;
	}
	WakeEvent->Trigger();
}

void FGalSimWorker::RunUntilWarning(int32 MaxDays)
{
	bUntilWarningStarted.store(false);
	UntilWarningLeft.store(FMath::Max(MaxDays, 1));
	WakeEvent->Trigger();
}

void FGalSimWorker::CancelUntilWarning()
{
	UntilWarningLeft.store(0);
}

FString FGalSimWorker::GetStopReason() const
{
	FScopeLock Lock(&Mutex);
	return StopReason;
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
	// Block 3 (ADR 0045, P1034): the game of galsim_texto (the same founding and
	// systems), so that its report and warnings are the text's; every read goes
	// through the read-only view of its world.
	// Block 5: Una vida is the same game with GALSIM_GAME_LIFE (galsim_texto --modo vida).
	// -LethesPruebas (primera.ps1 -Pruebas): with the commands of galsim_texto --pruebas, to see a rare thing at will.
	const uint32 Flags = GALSIM_GAME_TEXT | (bLife ? GALSIM_GAME_LIFE : 0u) | (FParse::Param(FCommandLine::Get(), TEXT("LethesPruebas")) ? GALSIM_GAME_TEST : 0u);
	Game = galsim_fe_start_game_flags(Seed, Flags, TCHAR_TO_UTF8(*DataDirectory), ErrorText, sizeof(ErrorText));
	World = Game != nullptr ? galsim_game_world(Game) : nullptr;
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
	ReadLabels();
	ReadSitePoints();
	ReadNames();
	Publish(0.0);

	while (!bStopRequested.load())
	{
		bool bHasCommands = false;
		bool bSheets = false;
		{
			FScopeLock Lock(&Mutex);
			bHasCommands = Commands.Num() > 0;
			bSheets = bWatchedChanged;
			bWatchedChanged = false;
		}
		if (bHasCommands || bSheets)
		{
			// Block 4: the answers go out at once, in a snapshot of the same day; and so does a sheet just opened.
			RunCommands();
			Publish(0.0);
		}
		else if (!bLife && !bLed && UntilWarningLeft.load() > 0)
		{
			StepUntilWarning();
		}
		else if (!bLife && !bLed && bCardHolds && DaysCompleted.load() < DaysRequested.load())
		{
			// ADR 0099: a card stops the time; the days the clock asked for go (it does not ask while it holds).
			DaysRequested.store(DaysCompleted.load());
		}
		else if (!bLife && !bLed && DaysCompleted.load() < DaysRequested.load())
		{
			const double StepStart = FPlatformTime::Seconds();
			if (galsim_fe_step_game(Game) == 0)
			{
				UE_LOG(LogGalSim, Warning, TEXT("galsim: the day did not advance"));
			}
			World = galsim_game_world(Game);
			Publish((FPlatformTime::Seconds() - StepStart) * 1000.0);
			DaysCompleted.fetch_add(1); // after Publish: "completed" means "visible"
		}
		else
		{
			WakeEvent->Wait(50); // ms; RequestDays and Stop wake it at once
		}
	}

	galsim_game_destroy(Game);
	Game = nullptr;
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

const TArray<FName>& FGalSimWorker::TaskLabelsOf(uint32 Type, uint32 Count)
{
	TArray<FName>& Labels = TaskLabelCache.FindOrAdd(Type);
	if (Labels.Num() != static_cast<int32>(Count))
	{
		Labels.Reset();
		for (uint32 Position = 0; Position < Count; ++Position)
		{
			char Buffer[64] = {0};
			const size_t Length = galsim_world_work_task_label(World, Type, Position, Buffer, sizeof(Buffer));
			Labels.Add(Length > 0 && Length < sizeof(Buffer) ? FName(UTF8_TO_TCHAR(Buffer)) : NAME_None);
		}
	}
	return Labels;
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

// Site and skill identifiers do not change during a game: read once.
void FGalSimWorker::ReadLabels()
{
	char Buffer[128] = {0};
	const uint32 Sites = galsim_world_site_count(World);
	SiteNames.Reset(static_cast<int32>(Sites));
	for (uint32 Site = 0; Site < Sites; ++Site)
	{
		const size_t Length = galsim_world_site_label(World, Site, Buffer, sizeof(Buffer));
		SiteNames.Add((Length > 0 && Length < sizeof(Buffer)) ? FName(UTF8_TO_TCHAR(Buffer)) : FName(*FString::Printf(TEXT("site%u"), Site)));
	}
	Crops.Reset();
	for (uint32 Crop = 0; Crop < GALSIM_CROPS; ++Crop)
	{
		galsim_crop In;
		const size_t Length = galsim_world_crop_label(World, Crop, Buffer, sizeof(Buffer));
		if (galsim_world_crop(World, Crop, &In) == 0 || Length == 0 || Length >= sizeof(Buffer))
		{
			break;
		}
		FGalSimCrop& Out = Crops.AddDefaulted_GetRef();
		Out.Label = FName(UTF8_TO_TCHAR(Buffer));
		Out.SowDay = In.sow_day;
		Out.HarvestDay = In.harvest_day;
	}
	SkillNames.Reset();
	for (uint32 Skill = 0; Skill < 64; ++Skill)
	{
		const size_t Length = galsim_world_skill_label(World, Skill, Buffer, sizeof(Buffer));
		if (Length == 0 || Length >= sizeof(Buffer))
		{
			break;
		}
		SkillNames.Add(FName(UTF8_TO_TCHAR(Buffer)));
	}
}

// "Until the next warning" (U2 criterion 7): one day, as «dia» does, published like any other; then whether it
// stops. What stops is what the text says (no rule of its own here): a warning of the day (TextGame::warnings),
// the eve of an assembly or a theft to answer (the parts of the report), or a day that did not advance.
void FGalSimWorker::StepUntilWarning()
{
	if (bCardHolds)
	{
		// ADR 0099: a card of today stops the time; it is decided before any day goes.
		{
			FScopeLock Lock(&Mutex);
			StopReason = TEXT("una tarjeta que para el tiempo");
		}
		DaysRequested.store(DaysCompleted.load());
		UntilWarningLeft.store(0);
		UntilWarningStops.fetch_add(1);
		return;
	}
	if (!bUntilWarningStarted.exchange(true))
	{
		// The days the clock asked for before go: the stop day must be the last one stepped. The clock does
		// not ask for more while this runs (UGalSimSubsystem::Tick).
		DaysRequested.store(DaysCompleted.load());
	}
	DaysRequested.fetch_add(1);
	const double StepStart = FPlatformTime::Seconds();
	const bool bAdvanced = galsim_fe_step_game(Game) != 0;
	World = galsim_game_world(Game);
	Publish((FPlatformTime::Seconds() - StepStart) * 1000.0);
	DaysCompleted.fetch_add(1);

	FString Why;
	const FGalSimSnapshotPtr Day = GetLatestSnapshot();
	if (!bAdvanced)
	{
		Why = TEXT("el dia no avanzo (una parada del texto)");
	}
	else if (Day.IsValid() && Day->Warnings.Num() > 0)
	{
		Why = Day->Warnings[0].Text;
	}
	else if (Day.IsValid() && Day->Cards.bStops && !bCardsRunAlone)
	{
		const FGalSimCard* Stops = Day->Cards.Cards.FindByPredicate([](const FGalSimCard& One) { return One.bStops; });
		Why = Stops != nullptr ? Stops->Title : FString(TEXT("una tarjeta"));
	}
	else if (Day.IsValid() && Day->Report.Theft.Num() > 0)
	{
		Why = TEXT("un robo por responder");
	}
	else if (Day.IsValid() && Day->Report.Eve.Num() > 0)
	{
		Why = TEXT("la vispera de la asamblea");
	}
	else if (UntilWarningLeft.fetch_sub(1) <= 1)
	{
		Why = TEXT("los dias de UntilWarningMaxDays sin avisos");
	}
	if (!Why.IsEmpty())
	{
		{
			FScopeLock Lock(&Mutex);
			StopReason = Why;
		}
		UntilWarningLeft.store(0);
		UntilWarningStops.fetch_add(1);
	}
}

// Where each site is worked on the relief (data/lugares_terreno.json, Xoan; P1035): read once, so that
// the game puts a person in her site's work point (block 2, FGalSimPerson::Sites). Without the file
// (an old data folder) nobody has a point and the game keeps its ring of places.
void FGalSimWorker::ReadSitePoints()
{
	SitePoints.Init(FVector::ZeroVector, SiteNames.Num());
	SiteHasPoint.Init(false, SiteNames.Num());
	FString Text;
	const FString Path = FPaths::Combine(DataDirectory, TEXT("lugares_terreno.json"));
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		UE_LOG(LogGalSim, Warning, TEXT("galsim: no site points (%s)"), *Path);
		return;
	}
	const TArray<TSharedPtr<FJsonValue>>* Records = nullptr;
	if (!Root->TryGetArrayField(TEXT("registros"), Records) || Records == nullptr)
	{
		return;
	}
	int32 Found = 0;
	for (const TSharedPtr<FJsonValue>& Value : *Records)
	{
		TSharedPtr<FJsonObject> Record;
		if (Value.IsValid())
		{
			Record = Value->AsObject();
		}
		FString Kind;
		FString Site;
		const TArray<TSharedPtr<FJsonValue>>* Point = nullptr;
		if (!Record.IsValid() || !Record->TryGetStringField(TEXT("tipo"), Kind) || Kind != TEXT("sitio") ||
			!Record->TryGetStringField(TEXT("sitio"), Site) || !Record->TryGetArrayField(TEXT("punto_trabajo"), Point) ||
			Point == nullptr || Point->Num() < 3)
		{
			continue;
		}
		const int32 Code = SiteNames.IndexOfByKey(FName(*Site));
		if (Code == INDEX_NONE)
		{
			continue;
		}
		SitePoints[Code] = FVector((*Point)[0]->AsNumber() * 100.0, -(*Point)[1]->AsNumber() * 100.0, (*Point)[2]->AsNumber() * 100.0);
		SiteHasPoint[Code] = true;
		++Found;
	}
	UE_LOG(LogGalSim, Log, TEXT("galsim: %d of %d sites with their work point"), Found, SiteNames.Num());
}

static_assert(static_cast<uint32>(EGalSimSeason::Autumn) == GALSIM_SEASON_AUTUMN, "EGalSimSeason is GALSIM_SEASON_...");
static_assert(static_cast<uint32>(EGalSimTired::Exhausted) == GALSIM_TIRED_EXHAUSTED, "EGalSimTired is GALSIM_TIRED_...");
static_assert(static_cast<uint32>(EGalSimCold::Frozen) == GALSIM_COLD_FROZEN, "EGalSimCold is GALSIM_COLD_...");
static_assert(static_cast<uint32>(EGalSimWet::Soaked) == GALSIM_WET_SOAKED, "EGalSimWet is GALSIM_WET_...");
static_assert(static_cast<uint32>(EGalSimHealth::Convalescent) == GALSIM_HEALTH_CONVALESCENT, "EGalSimHealth is GALSIM_HEALTH_...");
static_assert(static_cast<uint32>(EGalSimHearth::None) == GALSIM_HEARTH_NONE, "EGalSimHearth is GALSIM_HEARTH_...");
static_assert(static_cast<uint32>(EGalSimNode::Wood) == GALSIM_NODE_WOOD, "EGalSimNode is GALSIM_NODE_...");

// Block 1 (demo-unreal.md 5.1): the castro, the houses and the mountain, with
// the same calls in the same order as sim/tests/c_frontend_sequence.c.
void FGalSimWorker::PublishBlocks(FGalSimSnapshot& Snapshot)
{
	Snapshot.SiteLabels = SiteNames;
	Snapshot.Crops = Crops;
	Snapshot.SkillLabels = SkillNames;
	Snapshot.SiteWorkPointsCm = SitePoints;
	Snapshot.SiteHasWorkPoint = SiteHasPoint;
	const auto SiteName = [this](uint32 Site) { return SiteNames.IsValidIndex(static_cast<int32>(Site)) ? SiteNames[static_cast<int32>(Site)] : NAME_None; };

	galsim_day Day;
	galsim_castro Castro;
	FMemory::Memzero(&Day, sizeof(Day));
	FMemory::Memzero(&Castro, sizeof(Castro));
	if (galsim_fe_read_castro(World, &Day, &Castro) != 0)
	{
		Snapshot.Date.Month = Day.month;
		Snapshot.Date.DayOfMonth = Day.day_of_month;
		Snapshot.Date.Season = Day.season <= GALSIM_SEASON_AUTUMN ? static_cast<EGalSimSeason>(Day.season) : EGalSimSeason::Winter;
		FGalSimCastro& Out = Snapshot.Castro;
		Out.bValid = true;
		Out.WoodLoads = static_cast<float>(Castro.wood_loads_x10) / 10.0f;
		Out.StoneLoads = static_cast<float>(Castro.stone_loads_x10) / 10.0f;
		Out.WoodDays = static_cast<int32>(FMath::Clamp<int64>(Castro.wood_days, -1, MAX_int32));
		Out.WoodRunners = static_cast<int32>(Castro.wood_runners);
		Out.Houses = static_cast<int32>(Castro.houses);
		Out.Pasture = static_cast<float>(Castro.pasture_permille) / 1000.0f;
	}

	TArray<galsim_house> Houses;
	Houses.SetNumZeroed(static_cast<int32>(galsim_fe_house_count(World)));
	const uint32 HouseCount = galsim_world_houses(World, GALSIM_FE_PLAYER_SETTLEMENT, Houses.GetData(), static_cast<uint32>(Houses.Num()));
	Snapshot.Houses.Reserve(Houses.Num());
	for (int32 Index = 0; Index < Houses.Num() && Index < static_cast<int32>(HouseCount); ++Index)
	{
		const galsim_house& In = Houses[Index];
		FGalSimHouse& Out = Snapshot.Houses.AddDefaulted_GetRef();
		Out.House = static_cast<int32>(In.house);
		Out.Members = static_cast<int32>(In.members);
		Out.Heads.SetNum(static_cast<int32>(GALSIM_SPECIES));
		for (uint32 Species = 0; Species < GALSIM_SPECIES; ++Species)
		{
			Out.Heads[static_cast<int32>(Species)] = static_cast<float>(In.heads_x100[Species]) / 100.0f;
		}
		Out.SownM2.SetNum(static_cast<int32>(GALSIM_CROPS));
		for (uint32 Crop = 0; Crop < GALSIM_CROPS; ++Crop)
		{
			Out.SownM2[static_cast<int32>(Crop)] = In.sown_m2[Crop];
		}
		Out.AcornsKcal = In.acorns_kcal;
		Out.bAcornsFull = In.acorns_full != 0;
		Out.Hearth = In.hearth <= GALSIM_HEARTH_NONE ? static_cast<EGalSimHearth>(In.hearth) : EGalSimHearth::Full;
		Out.PastureSite = In.pasture_site == GALSIM_NO_SITE ? -1 : static_cast<int32>(In.pasture_site);
		Out.PastureSiteLabel = In.pasture_site == GALSIM_NO_SITE ? NAME_None : SiteName(In.pasture_site);
		Out.MourningDaysLeft = static_cast<int32>(In.mourning & 0x7Fu);
		Out.bMourningFirstDay = (In.mourning & GALSIM_MOURNING_FIRST) != 0u;
	}

	TArray<galsim_mountain_node> Nodes;
	Nodes.SetNumZeroed(static_cast<int32>(galsim_fe_node_count(World)));
	const uint32 NodeCount = galsim_world_mountain(World, Nodes.GetData(), static_cast<uint32>(Nodes.Num()));
	Snapshot.Mountain.Reserve(Nodes.Num());
	for (int32 Index = 0; Index < Nodes.Num() && Index < static_cast<int32>(NodeCount); ++Index)
	{
		const galsim_mountain_node& In = Nodes[Index];
		FGalSimMountainNode& Out = Snapshot.Mountain.AddDefaulted_GetRef();
		Out.Kind = In.kind <= GALSIM_NODE_WOOD ? static_cast<EGalSimNode>(In.kind) : EGalSimNode::Patch;
		Out.Site = In.site;
		Out.SiteLabel = SiteName(In.site);
		Out.Index = In.index;
		Out.Count = In.count;
		Out.Stage = In.stage;
		Out.IdleDays = In.idle_days;
		Out.LastBurnDay = In.last_burn_day < 0 ? -1 : static_cast<int32>(FMath::Min<int64>(In.last_burn_day, MAX_int32));
		Out.bBlack = In.black != 0;
		Out.SoilLost = In.soil_lost;
		Out.House = static_cast<int32>(In.house);
		Out.ClearDaysLeft = static_cast<float>(In.clear_left_x10) / 10.0f;
		Out.bBurnt = In.burnt != 0;
	}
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

// Block 3: one line of the last report, UTF-8 from the core.
FString FGalSimWorker::ReadText(uint32 Part, uint32 Index, int64& Day, uint32& Flags, uint32* Who)
{
	galsim_line Info;
	FMemory::Memzero(&Info, sizeof(Info));
	const size_t Length = galsim_game_report_line(Game, Part, Index, &Info, nullptr, 0);
	Day = Info.day;
	Flags = Info.flags;
	if (Who != nullptr)
	{
		*Who = Info.who;
	}
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_report_line(Game, Part, Index, &Info, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

FString FGalSimWorker::ReadNewsText(uint32 Index, uint32 What)
{
	const size_t Length = galsim_game_news_text(Game, Index, What, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_news_text(Game, Index, What, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

// The Cronica (decision 0102): the same calls as check_news of sim/tests/c_game_sequence.c.
void FGalSimWorker::ReadNews(uint32 Index, FGalSimReportLine& Line)
{
	galsim_news News;
	FMemory::Memzero(&News, sizeof(News));
	if (galsim_game_news(Game, Index, &News) == 0)
	{
		return;
	}
	Line.FirstDay = static_cast<int32>(News.first_day);
	Line.LastDay = static_cast<int32>(News.last_day);
	Line.bImportant = (News.flags & GALSIM_NEWS_IMPORTANT) != 0;
	Line.bYours = (News.flags & GALSIM_NEWS_YOURS) != 0;
	Line.bCastro = (News.flags & GALSIM_NEWS_CASTRO) != 0;
	Line.bOutside = (News.flags & GALSIM_NEWS_OUTSIDE) != 0;
	Line.Kind = static_cast<int32>(News.kind);
	Line.Story = static_cast<int32>(News.story);
	Line.Site = News.site != 0 ? static_cast<int32>(News.site) - 1 : -1;
	if (News.houses > 0)
	{
		TArray<uint32> Houses;
		Houses.SetNumZeroed(static_cast<int32>(News.houses));
		const uint32 Count = galsim_game_news_houses(Game, Index, Houses.GetData(), News.houses);
		for (uint32 At = 0; At < Count && At < News.houses; ++At)
		{
			Line.Houses.Add(static_cast<int32>(Houses[static_cast<int32>(At)]));
		}
	}
	Line.Words = ReadNewsText(Index, GALSIM_NEWS_TEXT_WORDS);
	Line.When = ReadNewsText(Index, GALSIM_NEWS_TEXT_WHEN);
	Line.Title = ReadNewsText(Index, GALSIM_NEWS_TEXT_TITLE);
	Line.State = ReadNewsText(Index, GALSIM_NEWS_TEXT_STATE);
	for (uint32 Step = 0; Step < News.steps; ++Step)
	{
		Line.Steps.Add(ReadNewsText(Index, GALSIM_NEWS_TEXT_STEP(Step)));
		Line.StepWhens.Add(ReadNewsText(Index, GALSIM_NEWS_TEXT_STEP_WHEN(Step)));
	}
}

// Block 3 (ADR 0045, P1034): the report of the day part by part and its warnings,
// the same calls as sim/tests/c_game_sequence.c.
void FGalSimWorker::PublishTexts(FGalSimSnapshot& Snapshot)
{
	galsim_report Report;
	FMemory::Memzero(&Report, sizeof(Report));
	if (galsim_game_report(Game, &Report) != 0)
	{
		FGalSimReport& Out = Snapshot.Report;
		Out.bValid = true;
		Out.Number = static_cast<int32>(Report.number);
		Out.Day = static_cast<int32>(Report.day);
		Out.FromDay = static_cast<int32>(Report.from_day);
		Out.Hidden = static_cast<int32>(Report.hidden);
		TArray<FGalSimReportLine>* Parts[GALSIM_REPORT_PARTS] = {
			&Out.Header, &Out.Population, &Out.Bar, &Out.Today, &Out.Assembly, &Out.News, &Out.Eve, &Out.Theft};
		for (uint32 Part = 0; Part < GALSIM_REPORT_PARTS; ++Part)
		{
			Parts[Part]->Reserve(static_cast<int32>(Report.lines[Part]));
			for (uint32 Index = 0; Index < Report.lines[Part]; ++Index)
			{
				int64 Day = 0;
				uint32 Flags = 0;
				uint32 Who = 0;
				FGalSimReportLine& Line = Parts[Part]->AddDefaulted_GetRef();
				Line.Text = ReadText(Part, Index, Day, Flags, &Who);
				Line.Day = static_cast<int32>(Day);
				Line.bShown = (Flags & GALSIM_LINE_SHOWN) != 0;
				Line.bKept = (Flags & GALSIM_LINE_KEPT) != 0;
				if (Part == GALSIM_REPORT_NEWS)
				{
					Line.Who = static_cast<int32>(FMath::Min<uint32>(Who, static_cast<uint32>(MAX_int32)));
					Line.bWhoIsHouse = (Flags & GALSIM_LINE_HOUSE) != 0;
					Line.Block = static_cast<int32>(GALSIM_LINE_BLOCK(Flags));
					ReadNews(Index, Line);
				}
			}
		}
	}
	const uint32 Count = galsim_game_warning_count(Game);
	Snapshot.Warnings.Reserve(static_cast<int32>(Count));
	for (uint32 Index = 0; Index < Count; ++Index)
	{
		galsim_warning In;
		FMemory::Memzero(&In, sizeof(In));
		if (galsim_game_warning(Game, Index, &In) == 0)
		{
			continue;
		}
		FGalSimWarning& Out = Snapshot.Warnings.AddDefaulted_GetRef();
		Out.Cause = static_cast<int32>(In.cause);
		Out.Detail = static_cast<int32>(In.detail);
		Out.Who = static_cast<int32>(FMath::Min<uint64>(In.who, static_cast<uint64>(MAX_int32)));
		Out.Day = static_cast<int32>(In.day);
		const size_t Length = galsim_game_warning_text(Game, Index, nullptr, 0);
		if (Length > 0)
		{
			TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
			galsim_game_warning_text(Game, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
			Out.Text = FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
		}
	}
}

// One game kept for each mode, in Saved/Partidas: the bytes of «guardar» of galsim_texto.
FString FGalSimWorker::SaveFile() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Partidas"), bLife ? TEXT("vida.partida") : TEXT("comun.partida"));
}

FString FGalSimWorker::SaveGame() const
{
	TArray<uint8> Bytes;
	Bytes.SetNumUninitialized(static_cast<int32>(galsim_game_save(Game, nullptr, 0)));
	const size_t Written = Bytes.Num() > 0 ? galsim_game_save(Game, Bytes.GetData(), static_cast<size_t>(Bytes.Num())) : 0;
	// To another file first: a cut in the middle must not lose the game saved before.
	const FString File = SaveFile();
	const FString Draft = File + TEXT(".nueva");
	const bool bDone = Written == static_cast<size_t>(Bytes.Num()) && Bytes.Num() > 0 && FFileHelper::SaveArrayToFile(Bytes, *Draft) &&
		IFileManager::Get().Move(*File, *Draft, true);
	UE_LOG(LogGalSim, Display, TEXT("galsim: partida guardada (%s): %d bytes en %s"), bDone ? TEXT("bien") : TEXT("MAL"), Bytes.Num(), *File);
	return bDone ? TEXT("Partida guardada.") : TEXT("No se ha podido guardar la partida.");
}

FString FGalSimWorker::LoadGame()
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *SaveFile(), FILEREAD_Silent) || Bytes.Num() == 0)
	{
		return TEXT("No hay ninguna partida guardada.");
	}
	char ErrorText[512] = {};
	galsim_game* Loaded = galsim_game_load(Bytes.GetData(), static_cast<size_t>(Bytes.Num()), TCHAR_TO_UTF8(*DataDirectory), ErrorText, sizeof(ErrorText));
	if (Loaded == nullptr)
	{
		return FString(UTF8_TO_TCHAR(ErrorText)); // the core says why, and the game goes on
	}
	galsim_game_destroy(Game);
	Game = Loaded;
	World = galsim_game_world(Game);
	Names.Reset(); // another game may have other people
	ReadNames();
	++GamesLoaded;
	galsim_life Life;
	FMemory::Memzero(&Life, sizeof(Life));
	bLed = !bLife && galsim_game_life(Game, &Life) != 0;
	UntilWarningLeft.store(0);
	DaysRequested.store(DaysCompleted.load());
	UE_LOG(LogGalSim, Display, TEXT("galsim: partida cargada, dia %lld"), static_cast<long long>(galsim_world_days_elapsed(World)));
	return TEXT("Partida cargada.");
}

// Block 4: the commands of the game thread, in order, as a player of galsim_texto
// types them; the time only moves with the clock (RequestDays).
void FGalSimWorker::RunCommands()
{
	TArray<FQueued> Pending;
	{
		FScopeLock Lock(&Mutex);
		Pending = MoveTemp(Commands);
		Commands.Reset();
	}
	for (const FQueued& Queued : Pending)
	{
		const FString& Command = Queued.Command;
		FGalSimAnswer& Answer = Answers.AddDefaulted_GetRef();
		Answer.Number = ++AnswersGiven;
		Answer.Command = Command;
		if (Queued.bCard)
		{
			// ADR 0099: the button of a card runs the core's own command for it (galsim_game_choose, through
			// galsim_game_execute): its checks, its answer and the next card are the text's. It never moves the time.
			const uint64 Key = static_cast<uint64>(Queued.Key);
			const uint32 Option = static_cast<uint32>(Queued.Option);
			if ((Queued.bInsist ? galsim_game_choose_insist(Game, Key, Option) : galsim_game_choose(Game, Key, Option)) < 0)
			{
				UE_LOG(LogGalSim, Warning, TEXT("galsim: no game for the card %lld"), static_cast<long long>(Queued.Key));
			}
			Answer.OrdersSent = static_cast<int32>(galsim_game_orders_sent(Game));
			const size_t Said = galsim_game_text(Game, nullptr, 0);
			TextBuffer.SetNumZeroed(static_cast<int32>(Said) + 1);
			galsim_game_text(Game, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
			Answer.Text = FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
			// After a blank line the text writes the next card with what to type: here it is on the screen.
			const int32 Next = Answer.Text.Find(TEXT("\n\n"), ESearchCase::CaseSensitive);
			Answer.Text = Answer.Text.StartsWith(TEXT("\n")) ? FString() : Next != INDEX_NONE ? Answer.Text.Left(Next) : Answer.Text;
			continue;
		}
		FString Word = Command.TrimStartAndEnd();
		int32 Space = INDEX_NONE;
		if (Word.FindChar(TEXT(' '), Space))
		{
			Word = Word.Left(Space);
		}
		Word = Word.ToLower();
		if (Word == TEXT("guardar") || Word == TEXT("cargar"))
		{
			Answer.Text = Word == TEXT("guardar") ? SaveGame() : LoadGame();
			continue;
		}
		// The words of galsim_texto that move the time or end or swap the game. In Una vida
		// (block 5) the time moves slot by slot with the player's own words ("seguir",
		// "dormir", "esperar"...), or by days («dias», which stops by itself when something happens to her),
		// and "llevar" chooses who she is. In El comun "llevar" goes down to a person, whose words move the time
		// like those, and "soltar" goes up again (NoteLed).
		static const TCHAR* const TimeWords[] = {TEXT("dia"), TEXT("dias"), TEXT("semana"), TEXT("seguir"), TEXT("estacion"),
			TEXT("fin"), TEXT("salir"), TEXT("cargar"), TEXT("guardar")};
		static const TCHAR* const LifeRefused[] = {TEXT("dia"), TEXT("semana"), TEXT("estacion"),
			TEXT("fin"), TEXT("salir"), TEXT("cargar"), TEXT("guardar")};
		bool bRefused = Word.IsEmpty();
		if (bLife || bLed)
		{
			for (const TCHAR* Time : LifeRefused)
			{
				bRefused = bRefused || Word == Time;
			}
		}
		else
		{
			for (const TCHAR* Time : TimeWords)
			{
				bRefused = bRefused || Word == Time;
			}
		}
		if (bRefused)
		{
			UE_LOG(LogGalSim, Warning, TEXT("galsim: command refused by the layer (the clock moves the time): %s"), *Command);
			continue; // the answer stays with no text and no orders
		}
		galsim_game_execute(Game, TCHAR_TO_UTF8(*Command));
		Answer.OrdersSent = static_cast<int32>(galsim_game_orders_sent(Game));
		const size_t Length = galsim_game_text(Game, nullptr, 0);
		TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
		galsim_game_text(Game, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
		Answer.Text = FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
		NoteLed(Word);
	}
}

// After a command of El comun: whether somebody is led now. Going down, the days the clock had asked for are dropped
// (hers move the time); going up with «soltar», the day she was living is played at once with what she decided, so that
// the castro goes on from that same moment (UGalSimSubsystem::Tick sets the clock there). When she dies or leaves, the
// text has closed the day itself.
void FGalSimWorker::NoteLed(const FString& Word)
{
	galsim_life Life;
	FMemory::Memzero(&Life, sizeof(Life));
	const bool bNow = !bLife && galsim_game_life(Game, &Life) != 0;
	if (bNow == bLed)
	{
		return;
	}
	bLed = bNow;
	DaysRequested.store(DaysCompleted.load());
	UntilWarningLeft.store(0);
	if (!bLed && Word == TEXT("soltar") && galsim_fe_step_game(Game) == 0)
	{
		UE_LOG(LogGalSim, Warning, TEXT("galsim: the day did not advance"));
	}
	World = galsim_game_world(Game);
	UE_LOG(LogGalSim, Log, TEXT("galsim: El comun, %s"), bLed ? *FString::Printf(TEXT("llevando a %u"), Life.person) : TEXT("nadie llevado"));
}

FString FGalSimWorker::ProposalText(uint32 Index, uint32 What)
{
	const size_t Length = galsim_game_proposal_text(Game, Index, What, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_proposal_text(Game, Index, What, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

// Block 4 (El comun): the command, the larder's lights and the catalogue (read
// once; whether each proposal fits the next assembly, every day).
void FGalSimWorker::PublishCommon(FGalSimSnapshot& Snapshot)
{
	galsim_command Command;
	FMemory::Memzero(&Command, sizeof(Command));
	if (galsim_game_command(Game, &Command) != 0)
	{
		FGalSimCommand& Out = Snapshot.Command;
		Out.bValid = true;
		Out.Prestige = Command.prestige;
		Out.MeanTrust = Command.mean_trust;
		Out.Rank = static_cast<int32>(Command.rank);
		Out.Rival = static_cast<int32>(Command.rival);
		char Label[64] = {0};
		if (galsim_game_rank_label(Command.rank, Label, sizeof(Label)) > 0)
		{
			Out.RankLabel = FString(UTF8_TO_TCHAR(Label));
		}
	}

	TArray<galsim_larder_house> Houses;
	Houses.SetNumZeroed(static_cast<int32>(galsim_game_larder(Game, nullptr, 0)));
	const uint32 HouseCount = galsim_game_larder(Game, Houses.GetData(), static_cast<uint32>(Houses.Num()));
	for (int32 Index = 0; Index < Houses.Num() && Index < static_cast<int32>(HouseCount); ++Index)
	{
		FGalSimLarderHouse& Out = Snapshot.Larder.AddDefaulted_GetRef();
		Out.House = static_cast<int32>(Houses[Index].house);
		Out.Members = static_cast<int32>(Houses[Index].members);
		Out.Lights.SetNum(static_cast<int32>(GALSIM_LARDER_THINGS));
		for (uint32 Thing = 0; Thing < GALSIM_LARDER_THINGS; ++Thing)
		{
			Out.Lights[static_cast<int32>(Thing)] = Houses[Index].light[Thing];
		}
	}

	const uint32 ProposalCount = galsim_game_proposal_count(Game);
	if (Catalogue.Num() != static_cast<int32>(ProposalCount))
	{
		Catalogue.Reset(static_cast<int32>(ProposalCount));
		for (uint32 Index = 0; Index < ProposalCount; ++Index)
		{
			galsim_proposal In;
			FMemory::Memzero(&In, sizeof(In));
			FGalSimProposal& Out = Catalogue.AddDefaulted_GetRef();
			if (galsim_game_proposal(Game, Index, &In) == 0)
			{
				continue;
			}
			Out.Kind = static_cast<int32>(In.kind);
			Out.Key = ProposalText(Index, GALSIM_PROPOSAL_KEY);
			Out.Name = ProposalText(Index, GALSIM_PROPOSAL_NAME);
			Out.DefaultOption = static_cast<int32>(In.default_option);
			for (uint32 Option = 0; Option < In.options; ++Option)
			{
				Out.Letters.Add(ProposalText(Index, GALSIM_OPTION_LETTER + Option));
				Out.OptionTexts.Add(ProposalText(Index, GALSIM_OPTION_TEXT + Option));
			}
		}
	}
	Snapshot.Proposals = Catalogue;
	for (int32 Index = 0; Index < Snapshot.Proposals.Num(); ++Index)
	{
		galsim_proposal In;
		FMemory::Memzero(&In, sizeof(In));
		if (galsim_game_proposal(Game, static_cast<uint32>(Index), &In) != 0)
		{
			Snapshot.Proposals[Index].bInSeason = In.in_season != 0;
			Snapshot.Proposals[Index].NextAssemblyDay = static_cast<int32>(In.next_assembly);
		}
	}
	// The last answers, by number (not only those since the last snapshot: two snapshots can come between two
	// frames of the game thread, and the second would hide the answer of the first).
	if (Answers.Num() > MaxAnswersKept)
	{
		Answers.RemoveAt(0, Answers.Num() - MaxAnswersKept);
	}
	Snapshot.Answers = Answers;
}

// The names of the agenda's codes in the text's words, read once (the wheel of Una vida lists them).
void FGalSimWorker::ReadNames()
{
	char Buffer[128] = {0};
	for (uint32 Code = 0; Code < 64; ++Code)
	{
		const size_t Length = galsim_world_agenda_label(World, GALSIM_AGENDA_LABEL_ACTIVITY_NAME, Code, Buffer, sizeof(Buffer));
		if (Length == 0 || Length >= sizeof(Buffer))
		{
			break;
		}
		ActivityNames.Add(FString(UTF8_TO_TCHAR(Buffer)));
		ActivityIds.Add(AgendaLabel(ActivityLabels, GALSIM_AGENDA_LABEL_ACTIVITY, Code));
	}
	for (uint32 Code = 0; Code < 64; ++Code)
	{
		const size_t Length = galsim_world_agenda_label(World, GALSIM_AGENDA_LABEL_PLACE_NAME, Code, Buffer, sizeof(Buffer));
		if (Length == 0 || Length >= sizeof(Buffer))
		{
			break;
		}
		PlaceNames.Add(FString(UTF8_TO_TCHAR(Buffer)));
		PlaceIds.Add(AgendaLabel(PlaceLabels, GALSIM_AGENDA_LABEL_PLACE, Code));
	}
}

static_assert(static_cast<uint32>(EGalSimSheet::Herd) == GALSIM_SHEET_HERD && static_cast<uint32>(EGalSimSheet::Larder) == GALSIM_SHEET_LARDER &&
	static_cast<uint32>(EGalSimSheet::PeoplePanel) == GALSIM_PANEL_PEOPLE && static_cast<uint32>(EGalSimSheet::Plan) == GALSIM_PANEL_PLAN &&
	static_cast<uint32>(EGalSimSheet::Sites) == GALSIM_PANEL_SITES && static_cast<uint32>(EGalSimSheet::Thefts) == GALSIM_PANEL_THEFTS &&
	static_cast<uint32>(EGalSimSheet::Me) == GALSIM_PANEL_ME && static_cast<uint32>(EGalSimSheet::Known) == GALSIM_PANEL_KNOWN,
	"EGalSimSheet is GALSIM_SHEET_... and GALSIM_PANEL_...");

// Colocar (construccion.md 5.8, P1480-P1489): the houses of the card of today and every solar for each,
// with the words and the sheets the text writes (the same calls as check_sites of c_game_sequence.c).
// Only the days a house opens its hut: the rest of the days the view is empty.
void FGalSimWorker::PublishSites(FGalSimSnapshot& Snapshot)
{
	uint32 Houses[64];
	const uint32 HouseCount = galsim_game_site_houses(Game, Houses, 64u);
	char Word[64];
	for (uint32 H = 0; H < HouseCount && H < 64u; ++H)
	{
		Snapshot.Sites.Houses.Add(static_cast<int32>(Houses[H]));
		TArray<galsim_site> Sites;
		Sites.SetNumZeroed(static_cast<int32>(galsim_game_sites(Game, Houses[H], nullptr, 0)));
		const uint32 Count = galsim_game_sites(Game, Houses[H], Sites.GetData(), static_cast<uint32>(Sites.Num()));
		for (int32 Index = 0; Index < Sites.Num() && Index < static_cast<int32>(Count); ++Index)
		{
			const galsim_site& In = Sites[Index];
			FGalSimSitePlot& Plot = Snapshot.Sites.Plots.AddDefaulted_GetRef();
			Plot.House = static_cast<int32>(Houses[H]);
			Plot.Site = static_cast<int32>(In.site);
			Plot.PositionCm = FVector(In.x_dm * 10.0, -In.y_dm * 10.0, 0.0);
			Plot.DiameterDm = static_cast<int32>(In.diameter_dm);
			Plot.Free = In.free;
			Plot.State = In.state;
			Plot.Reason = In.reason;
			Plot.Rank = In.rank;
			Plot.ChosenBy = static_cast<int32>(In.chosen_by);
			if (galsim_game_site_label(GALSIM_SITE_LABEL_REASON + In.reason, Word, sizeof(Word)) > 0)
			{
				Plot.Word = FString(UTF8_TO_TCHAR(Word));
			}
			if (galsim_game_site_label(GALSIM_SITE_LABEL_STATE + In.state, Word, sizeof(Word)) > 0)
			{
				Plot.StateWord = FString(UTF8_TO_TCHAR(Word));
			}
			if (In.free == GALSIM_SITE_FREE)
			{
				const size_t Length = galsim_game_site_sheet(Game, Houses[H], In.site, nullptr, 0);
				TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
				if (Length > 0 && galsim_game_site_sheet(Game, Houses[H], In.site, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num())) == Length)
				{
					Plot.Sheet = FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
				}
			}
		}
	}
}

FString FGalSimWorker::ZoneText(uint32 What, uint32 Index)
{
	const size_t Length = galsim_game_zone_text(Game, What, Index, nullptr, 0);
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	if (Length == 0 || galsim_game_zone_text(Game, What, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num())) != Length)
	{
		return FString();
	}
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

FString FGalSimWorker::ErrandText(uint32 What, uint32 Errand, uint32 Person)
{
	const size_t Length = galsim_game_errand_text(Game, What, Errand, Person, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_errand_text(Game, What, Errand, Person, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

// The errands and the sites of each: the same every day, so once.
void FGalSimWorker::ReadErrands()
{
	ErrandCodes.SetNumZeroed(static_cast<int32>(galsim_game_errands(Game, GALSIM_ERRAND_ANYWHERE, nullptr, 0)));
	galsim_game_errands(Game, GALSIM_ERRAND_ANYWHERE, ErrandCodes.GetData(), static_cast<uint32>(ErrandCodes.Num()));
	for (const uint32 Code : ErrandCodes)
	{
		FGalSimErrand& Errand = Errands.AddDefaulted_GetRef();
		Errand.Name = ErrandText(GALSIM_ERRAND_TEXT_NAME, Code, 0);
		Errand.Command = ErrandText(GALSIM_ERRAND_TEXT_COMMAND, Code, 0);
	}
	for (uint32 Site = 0; Site < static_cast<uint32>(SiteNames.Num()); ++Site)
	{
		TArray<uint32> Here;
		Here.SetNumZeroed(static_cast<int32>(galsim_game_errands(Game, Site, nullptr, 0)));
		galsim_game_errands(Game, Site, Here.GetData(), static_cast<uint32>(Here.Num()));
		for (const uint32 Code : Here)
		{
			const int32 Index = ErrandCodes.IndexOfByKey(Code);
			if (Index != INDEX_NONE)
			{
				Errands[Index].Sites.Add(static_cast<int32>(Site));
			}
		}
	}
}

// The zones on the ground, the same calls as check_zones of c_game_sequence. After PublishBlocks: the houses of the day.
void FGalSimWorker::PublishZones(FGalSimSnapshot& Snapshot)
{
	FGalSimZonesView& Out = Snapshot.Zones;
	for (uint32 Site = 0; Site < static_cast<uint32>(SiteNames.Num()); ++Site)
	{
		Out.SiteNames.Add(ZoneText(GALSIM_ZONE_TEXT_NAME, Site)); // also for the map of the person
	}
	if (bLife || bLed)
	{
		return;
	}
	TArray<galsim_zone> Zones;
	Zones.SetNumZeroed(static_cast<int32>(galsim_game_zones(Game, nullptr, 0)));
	const uint32 Count = galsim_game_zones(Game, Zones.GetData(), static_cast<uint32>(Zones.Num()));
	for (int32 Index = 0; Index < Zones.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		const galsim_zone& In = Zones[Index];
		FGalSimZone& Zone = Out.Zones.AddDefaulted_GetRef();
		Zone.Id = static_cast<int32>(In.id);
		Zone.House = static_cast<int32>(In.house);
		Zone.Kind = In.kind;
		Zone.Site = In.site;
		Zone.People = In.people;
		Zone.bStopped = In.stopped != 0;
	}
	for (uint32 Kind = 0; Kind <= GALSIM_ZONE_STONE; ++Kind)
	{
		Out.KindNames.Add(ZoneText(GALSIM_ZONE_TEXT_KIND, Kind));
		Out.KindWords.Add(ZoneText(GALSIM_ZONE_TEXT_WORD, Kind));
	}
	for (uint32 Site = 0; Site < static_cast<uint32>(SiteNames.Num()); ++Site)
	{
		Out.KindsOpen.Add(static_cast<int32>(galsim_game_zone_kinds(Game, Site)));
		Out.Sheets.Add(ZoneText(GALSIM_ZONE_TEXT_SHEET, Site));
	}
	for (const FGalSimHouse& House : Snapshot.Houses)
	{
		Out.Houses.Add(House.House);
		Out.HouseNames.Add(ZoneText(GALSIM_ZONE_TEXT_HOUSE, static_cast<uint32>(House.House)));
	}
	if (Errands.Num() == 0)
	{
		ReadErrands();
	}
	Out.Errands = Errands;
}

// The thefts as the castro knows them (galsim_world_theft_cases, the same call as c_frontend_sequence).
void FGalSimWorker::PublishThefts(FGalSimSnapshot& Snapshot)
{
	TArray<galsim_theft_case> Cases;
	Cases.SetNumZeroed(static_cast<int32>(galsim_world_theft_cases(World, nullptr, 0)));
	const uint32 Count = galsim_world_theft_cases(World, Cases.GetData(), static_cast<uint32>(Cases.Num()));
	for (int32 Index = 0; Index < Cases.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		const galsim_theft_case& In = Cases[Index];
		FGalSimTheft& Out = Snapshot.Thefts.AddDefaulted_GetRef();
		Out.Day = static_cast<int32>(In.day);
		Out.Number = static_cast<int32>(In.number);
		Out.HouseMember = static_cast<int32>(In.house);
		Out.Trail = In.dawn;
		Out.bRained = In.night_rain != 0 || In.morning_rain != 0;
		Out.Thieves = In.thieves;
		Out.bOpen = In.phase == GALSIM_CASE_OPEN;
		Out.Heads = {In.heads[0], In.heads[1], In.heads[2], In.heads[3]};
	}
}

// P1832 and P1830: what passes between houses today and the assembly gathered (galsim_fe_read_handovers and
// galsim_fe_read_assembly, the same calls as c_frontend_sequence).
static_assert(static_cast<uint32>(EGalSimHandover::Seed) == GALSIM_HANDOVER_SEED && static_cast<uint32>(EGalSimVote::Refuse) == GALSIM_VOTE_REFUSE &&
	static_cast<uint32>(EGalSimPlea::Settled) == GALSIM_PLEA_SETTLED && static_cast<uint32>(EGalSimPlea::RefusedByAccused) == GALSIM_PLEA_REFUSED_B,
	"EGalSimHandover, EGalSimVote and EGalSimPlea follow c_api.h");
void FGalSimWorker::PublishHandovers(FGalSimSnapshot& Snapshot)
{
	galsim_handover Moves[GALSIM_FE_MAX_HANDOVERS];
	const uint32 Count = galsim_fe_read_handovers(World, Moves);
	for (uint32 Index = 0; Index < Count; ++Index)
	{
		FGalSimHandover& Out = Snapshot.Handovers.AddDefaulted_GetRef();
		Out.FromMember = static_cast<int32>(Moves[Index].from);
		Out.ToMember = static_cast<int32>(Moves[Index].to);
		Out.Kind = Moves[Index].kind <= GALSIM_HANDOVER_SEED ? static_cast<EGalSimHandover>(Moves[Index].kind) : EGalSimHandover::None;
		Out.Good = Moves[Index].good;
		Out.Amount = static_cast<int32>(FMath::Min<uint32>(Moves[Index].amount, static_cast<uint32>(MAX_int32)));
	}
	galsim_plea_meeting Meetings[GALSIM_FE_MAX_PLEAS];
	const uint32 Pleas = galsim_fe_read_pleas(World, Meetings);
	for (uint32 Index = 0; Index < Pleas; ++Index)
	{
		FGalSimPleaMeeting& Out = Snapshot.Pleas.AddDefaulted_GetRef();
		Out.Conflict = static_cast<int32>(Meetings[Index].conflict);
		Out.Host = static_cast<int32>(Meetings[Index].host);
		Out.HouseMember = static_cast<int32>(Meetings[Index].house);
		Out.AccusedMember = static_cast<int32>(Meetings[Index].accused);
		Out.bSettled = Meetings[Index].what != 0;
		Out.Result = Meetings[Index].result <= GALSIM_PLEA_REFUSED_B ? static_cast<EGalSimPlea>(Meetings[Index].result) : EGalSimPlea::Pending;
	}
	galsim_head_vote Votes[GALSIM_FE_MAX_HOUSES];
	uint32 Heads = 0;
	Snapshot.bAssemblyDay = galsim_fe_read_assembly(World, Votes, &Heads) != 0;
	for (uint32 Index = 0; Index < Heads; ++Index)
	{
		FGalSimHeadVote& Out = Snapshot.HeadVotes.AddDefaulted_GetRef();
		Out.Household = static_cast<int32>(Votes[Index].house);
		Out.Head = static_cast<int32>(Votes[Index].head);
		Out.Vote = Votes[Index].gesture <= GALSIM_VOTE_REFUSE ? static_cast<EGalSimVote>(Votes[Index].gesture) : EGalSimVote::None;
	}
}

// Despensa v2, D5: a word of the larder (galsim_game_larder_text), as the text writes it.
static_assert(static_cast<uint32>(EGalSimCardSource::Sites) == GALSIM_CARD_SOURCE_SITES &&
	static_cast<uint32>(EGalSimCardSource::SiteHouse) == GALSIM_CARD_SOURCE_SITE_HOUSE &&
	static_cast<uint32>(EGalSimCardSource::Goal) == GALSIM_CARD_SOURCE_GOAL &&
	static_cast<uint32>(EGalSimCardSource::Proposal) == GALSIM_CARD_SOURCE_PROPOSAL &&
	static_cast<uint32>(EGalSimCardSource::Assembly) == GALSIM_CARD_SOURCE_ASSEMBLY &&
	static_cast<uint32>(EGalSimCardSource::SiteMove) == GALSIM_CARD_SOURCE_SITE_MOVE &&
	static_cast<uint32>(EGalSimCardSource::Step) == GALSIM_CARD_SOURCE_STEP &&
	static_cast<uint32>(EGalSimCardSource::NotPassed) == GALSIM_CARD_SOURCE_NOT_PASSED &&
	static_cast<uint32>(EGalSimCardSource::Food) == GALSIM_CARD_SOURCE_FOOD &&
	static_cast<uint32>(EGalSimCardSource::Seed) == GALSIM_CARD_SOURCE_SEED &&
	static_cast<uint32>(EGalSimCardSource::LifeLend) == GALSIM_CARD_SOURCE_LIFE_LEND &&
	static_cast<uint32>(EGalSimCardSource::Theft) == GALSIM_CARD_SOURCE_THEFT &&
	static_cast<uint32>(EGalSimCardSource::TheftMet) == GALSIM_CARD_SOURCE_THEFT_MET &&
	static_cast<uint32>(EGalSimCardSource::TheftDrop) == GALSIM_CARD_SOURCE_THEFT_DROP &&
	static_cast<uint32>(EGalSimCardSource::ErrandNo) == GALSIM_CARD_SOURCE_ERRAND_NO &&
	static_cast<uint32>(EGalSimCardSource::FieldNo) == GALSIM_CARD_SOURCE_FIELD_NO &&
	static_cast<uint32>(EGalSimCardSource::ErrandAsk) == GALSIM_CARD_SOURCE_ERRAND_ASK &&
	static_cast<uint32>(EGalSimCardSource::ErrandList) == GALSIM_CARD_SOURCE_ERRAND_LIST &&
	static_cast<uint32>(EGalSimCardSource::Plea) == GALSIM_CARD_SOURCE_PLEA &&
	static_cast<uint32>(EGalSimCardSource::PleaSide) == GALSIM_CARD_SOURCE_PLEA_SIDE &&
	static_cast<uint32>(EGalSimCardSource::PleaSettle) == GALSIM_CARD_SOURCE_PLEA_SETTLE &&
	static_cast<uint32>(EGalSimCardType::Choose) == GALSIM_CARD_CHOOSE && static_cast<uint32>(EGalSimCardType::Map) == GALSIM_CARD_MAP &&
	static_cast<uint32>(EGalSimCardType::Sequence) == GALSIM_CARD_SEQUENCE && static_cast<uint32>(EGalSimCardType::Know) == GALSIM_CARD_KNOW &&
	GALSIM_ICON_ASSEMBLY == 14u && GALSIM_ICON_ZONE == 15u,
	"EGalSimCardSource, EGalSimCardType and the icons of LethesCardWidget.cpp are those of c_game.h");

FString FGalSimWorker::CardText(uint64 Key, uint32 What, uint32 Index)
{
	const size_t Length = galsim_game_card_text(Game, Key, What, Index, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_card_text(Game, Key, What, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

// ADR 0099: the decision cards of now (the queue, the open one first) and «Lo que toca», with the words the text
// writes: the same calls as check_cards of c_game_sequence.c. Every day and after every command or choice (a
// choice changes the queue: «Elegir yo» opens a card per house).
void FGalSimWorker::PublishCards(FGalSimSnapshot& Snapshot)
{
	FGalSimCardsView& Out = Snapshot.Cards;
	TArray<galsim_card> Cards;
	Cards.SetNumZeroed(static_cast<int32>(galsim_game_cards(Game, nullptr, 0)));
	const uint32 Count = galsim_game_cards(Game, Cards.GetData(), static_cast<uint32>(Cards.Num()));
	for (int32 Index = 0; Index < Cards.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		const galsim_card& In = Cards[Index];
		FGalSimCard& Card = Out.Cards.AddDefaulted_GetRef();
		Card.Key = static_cast<int64>(In.key);
		// The sources up to 21 (EGalSimCardSource; 19-21 are the disputes of ADR 0104): a newer one, None.
		Card.Source = In.source <= static_cast<uint8>(EGalSimCardSource::PleaSettle) ? static_cast<EGalSimCardSource>(In.source) : EGalSimCardSource::None;
		Card.Type = In.type <= GALSIM_CARD_KNOW ? static_cast<EGalSimCardType>(In.type) : EGalSimCardType::Choose;
		Card.Subject = static_cast<int32>(In.subject);
		Card.bStops = (In.flags & GALSIM_CARD_STOPS) != 0u;
		Card.bShown = (In.flags & GALSIM_CARD_SHOWN) != 0u;
		Card.Title = CardText(In.key, GALSIM_CARD_TEXT_TITLE, 0u);
		Card.Situation = CardText(In.key, GALSIM_CARD_TEXT_SITUATION, 0u);
		for (uint32 Chip = 0; Chip < In.chips && Chip < GALSIM_CARD_CHIPS; ++Chip)
		{
			FGalSimCardChip& Made = Card.Chips.AddDefaulted_GetRef();
			Made.Icon = In.chip_icon[Chip];
			Made.Text = CardText(In.key, GALSIM_CARD_TEXT_CHIP, Chip);
		}
		for (uint32 Option = 0; Option < In.options && Option < GALSIM_CARD_OPTIONS; ++Option)
		{
			const galsim_card_option& O = In.option[Option];
			FGalSimCardOption& Made = Card.Options.AddDefaulted_GetRef();
			Made.Verb = CardText(In.key, GALSIM_CARD_TEXT_VERB, Option);
			Made.Then = CardText(In.key, GALSIM_CARD_TEXT_THEN, Option);
			Made.WhyNot = CardText(In.key, GALSIM_CARD_TEXT_WHY_NOT, Option);
			Made.bDefault = (O.flags & GALSIM_OPTION_DEFAULT) != 0u;
			Made.bPossible = (O.flags & GALSIM_OPTION_POSSIBLE) != 0u;
			Made.bOpens = (O.flags & GALSIM_OPTION_OPENS) != 0u;
			Made.Reason = static_cast<int32>(O.reason);
			Made.bInsist = (O.flags & GALSIM_OPTION_INSIST) != 0u;
			for (uint32 Chip = 0; (O.flags & GALSIM_OPTION_CHIPS) != 0u && Chip < GALSIM_CARD_CHIPS; ++Chip)
			{
				FString Words = CardText(In.key, GALSIM_CARD_TEXT_OPTION_CHIP, Option * GALSIM_CARD_CHIPS + Chip);
				if (!Words.IsEmpty())
				{
					Made.Chips.Add(MoveTemp(Words));
				}
			}
		}
		Card.IfNot = CardText(In.key, GALSIM_CARD_TEXT_IF_NOT, 0u);
		Card.Why = CardText(In.key, GALSIM_CARD_TEXT_WHY, 0u);
		Out.bStops = Out.bStops || Card.bStops;
	}
	Out.InsistThen = CardText(0u, GALSIM_CARD_TEXT_LABEL, GALSIM_CARD_LABEL_INSIST_THEN);
	galsim_todo Todo[4];
	FMemory::Memzero(Todo, sizeof(Todo));
	const uint32 Items = galsim_game_todo(Game, Todo, 4u);
	for (uint32 Index = 0; Index < Items && Index < 4u; ++Index)
	{
		FGalSimTodo& Made = Out.Todo.AddDefaulted_GetRef();
		Made.Card = static_cast<int64>(Todo[Index].card);
		Made.Icon = Todo[Index].icon;
		Made.Text = CardText(0u, GALSIM_CARD_TEXT_TODO, Index);
	}
	bCardHolds = Out.bStops && !bCardsRunAlone && !bLife && !bLed;
}

FString FGalSimWorker::LarderText(uint32 What, uint32 Category, uint32 Index)
{
	const size_t Length = galsim_game_larder_text(Game, What, Category, Index, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_larder_text(Game, What, Category, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

void FGalSimWorker::ReadLarderSeries(uint32 House, uint32 Resolution, uint32 Unit, TArray<FGalSimLarderPoint>& Out)
{
	TArray<galsim_larder_point> Points;
	Points.SetNumZeroed(static_cast<int32>(galsim_game_larder_series(Game, House, Resolution, Unit, nullptr, 0)));
	const uint32 Count = galsim_game_larder_series(Game, House, Resolution, Unit, Points.GetData(), static_cast<uint32>(Points.Num()));
	for (int32 Index = 0; Index < Points.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		const galsim_larder_point& In = Points[Index];
		FGalSimLarderPoint& Point = Out.AddDefaulted_GetRef();
		Point.Day = In.day;
		Point.Value = In.value;
		Point.Seen = In.seen;
		Point.SeenHigh = In.seen_hi;
		Point.Lines = {In.line[0], In.line[1], In.line[2], In.line[3]};
		Point.People = In.people;
		Point.State = static_cast<int32>(In.state);
		Point.Flags = static_cast<int32>(In.flags);
		Point.WoodDays = In.wood_days;
		Point.WoodState = static_cast<int32>(In.wood_state);
		Point.StoneLoads = In.stone_loads;
		Point.StoneState = static_cast<int32>(In.stone_state);
		Point.DayLabel = LarderText(GALSIM_LARDER_TEXT_DAY, 0, static_cast<uint32>(In.day));
	}
}

void FGalSimWorker::ReadLarderAhead(uint32 House, uint32 Unit, FGalSimLarderAhead& Out)
{
	galsim_larder_projection In;
	FMemory::Memzero(&In, sizeof(In));
	if (galsim_game_larder_projection(Game, House, Unit, &In) == 0)
	{
		return;
	}
	Out.bValid = true;
	for (uint32 Day = 0; Day < GALSIM_LARDER_AHEAD; ++Day)
	{
		Out.Low.Add(In.lo[Day]);
		Out.High.Add(In.hi[Day]);
		Out.SeenLow.Add(In.seen_lo[Day]);
		Out.SeenHigh.Add(In.seen_hi[Day]);
		Out.DayLabels.Add(LarderText(GALSIM_LARDER_TEXT_DAY, 0, static_cast<uint32>(In.day + 1 + Day)));
	}
	Out.Known = static_cast<int32>(In.known);
	Out.StateLow = static_cast<int32>(In.state_lo);
	Out.StateHigh = static_cast<int32>(In.state_hi);
	Out.Words = LarderText(GALSIM_LARDER_TEXT_AHEAD, 0, House);
}

void FGalSimWorker::ReadLarderPulls(uint32 Category, uint32 Span, TArray<FGalSimLarderPull>& Out)
{
	TArray<galsim_larder_pull> Pulls;
	Pulls.SetNumZeroed(static_cast<int32>(galsim_game_larder_pulls(Game, Category, Span, nullptr, 0)));
	const uint32 Count = galsim_game_larder_pulls(Game, Category, Span, Pulls.GetData(), static_cast<uint32>(Pulls.Num()));
	for (int32 Index = 0; Index < Pulls.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		FGalSimLarderPull& Pull = Out.AddDefaulted_GetRef();
		Pull.House = static_cast<int32>(Pulls[Index].house);
		Pull.Line = static_cast<int32>(Pulls[Index].line);
		Pull.FromDay = Pulls[Index].from_day;
		Pull.Change = Pulls[Index].change;
		Pull.SlackFrom = Pulls[Index].slack_from;
		Pull.SlackTo = Pulls[Index].slack_to;
		Pull.Name = LarderText(GALSIM_LARDER_TEXT_HOUSE, 0, Pulls[Index].house);
	}
}

void FGalSimWorker::ReadLarderCounts(uint32 Category, uint32 Resolution, TArray<FGalSimLarderCount>& Out)
{
	TArray<galsim_larder_count> Counts;
	Counts.SetNumZeroed(static_cast<int32>(galsim_game_larder_counts(Game, Category, Resolution, nullptr, 0)));
	const uint32 Count = galsim_game_larder_counts(Game, Category, Resolution, Counts.GetData(), static_cast<uint32>(Counts.Num()));
	for (int32 Index = 0; Index < Counts.Num() && Index < static_cast<int32>(Count); ++Index)
	{
		FGalSimLarderCount& Row = Out.AddDefaulted_GetRef();
		Row.Day = Counts[Index].day;
		for (uint32 State = 0; State < GALSIM_LARDER_STATES; ++State)
		{
			Row.Houses.Add(Counts[Index].houses[State]);
			Row.People.Add(Counts[Index].people[State]);
		}
		Row.CastroState = static_cast<int32>(Counts[Index].castro_state);
		Row.DayLabel = LarderText(GALSIM_LARDER_TEXT_DAY, 0, static_cast<uint32>(Counts[Index].day));
	}
}

// Despensa v2, D5 (ADR 0045 «Bloque 4»): the larder while its panel is open, in
// the order of c_game_sequence's check_larder: the cards, each category (its
// items, its bars, its counts and who pulls), the castro's charts and month
// ahead, the watched house's, and the words of the states. Nothing is composed here.
void FGalSimWorker::PublishLarder(FGalSimSnapshot& Snapshot)
{
	FGalSimLarderWatch Watch;
	{
		FScopeLock Lock(&Mutex);
		Watch = LarderWatch;
	}
	FGalSimLarderView& View = Snapshot.LarderView;
	View.Watch = Watch;
	galsim_larder_card Probe;
	FMemory::Memzero(&Probe, sizeof(Probe));
	if (!Watch.bOn || galsim_game_larder_card(Game, GALSIM_LARDER_FOOD, &Probe) == 0)
	{
		return;
	}
	View.bValid = true;
	const uint32 Unit = static_cast<uint32>(Watch.Unit);
	for (uint32 Category = 0; Category < GALSIM_LARDER_CATEGORIES; ++Category)
	{
		galsim_larder_card In;
		FMemory::Memzero(&In, sizeof(In));
		if (galsim_game_larder_card(Game, Category, &In) != 0)
		{
			FGalSimLarderCard& Card = View.Cards.AddDefaulted_GetRef();
			Card.Category = static_cast<int32>(In.category);
			Card.State = static_cast<int32>(In.state);
			Card.Unit = static_cast<int32>(In.unit);
			Card.Flags = static_cast<int32>(In.flags);
			Card.Amount = In.amount;
			Card.PerDay = In.per_day;
			Card.RunsOut = In.runs_out;
			for (uint32 State = 0; State < GALSIM_LARDER_STATES; ++State)
			{
				Card.Houses.Add(In.houses[State]);
			}
			Card.Label = LarderText(GALSIM_LARDER_TEXT_CATEGORY, Category, 0);
			Card.Word = LarderText(GALSIM_LARDER_TEXT_CARD_WORD, Category, 0);
			Card.Text = LarderText(GALSIM_LARDER_TEXT_CARD, Category, 0);
			Card.HousesText = LarderText(GALSIM_LARDER_TEXT_CARD_HOUSES, Category, 0);
		}
		FGalSimLarderCategory& Open = View.Categories.AddDefaulted_GetRef();
		TArray<galsim_larder_item> Items;
		Items.SetNumZeroed(static_cast<int32>(galsim_game_larder_items(Game, Category, nullptr, 0)));
		const uint32 ItemCount = galsim_game_larder_items(Game, Category, Items.GetData(), static_cast<uint32>(Items.Num()));
		for (int32 Index = 0; Index < Items.Num() && Index < static_cast<int32>(ItemCount); ++Index)
		{
			const galsim_larder_item& Item = Items[Index];
			FGalSimLarderItem& Row = Open.Items.AddDefaulted_GetRef();
			Row.Item = static_cast<int32>(Item.item);
			Row.Unit = static_cast<int32>(Item.unit);
			Row.State = static_cast<int32>(Item.state);
			Row.Flags = static_cast<int32>(Item.flags);
			Row.Amount = Item.amount;
			Row.Exact = Item.exact;
			Row.PerDay = Item.per_day;
			Row.Lines = {Item.line[0], Item.line[1], Item.line[2], Item.line[3]};
			Row.Name = LarderText(GALSIM_LARDER_TEXT_ITEM_NAME, Category, static_cast<uint32>(Index));
			Row.AmountText = LarderText(GALSIM_LARDER_TEXT_ITEM_AMOUNT, Category, static_cast<uint32>(Index));
			Row.GoesText = LarderText(GALSIM_LARDER_TEXT_ITEM_GOES, Category, static_cast<uint32>(Index));
		}
		if (Category > GALSIM_LARDER_HERD)
		{
			continue;
		}
		TArray<galsim_larder_bar> Bars;
		Bars.SetNumZeroed(static_cast<int32>(galsim_game_larder_bars(Game, Category, nullptr, 0)));
		const uint32 BarCount = galsim_game_larder_bars(Game, Category, Bars.GetData(), static_cast<uint32>(Bars.Num()));
		for (int32 Index = 0; Index < Bars.Num() && Index < static_cast<int32>(BarCount); ++Index)
		{
			const galsim_larder_bar& Source = Bars[Index];
			FGalSimLarderBar& Bar = Open.Bars.AddDefaulted_GetRef();
			Bar.House = static_cast<int32>(Source.house);
			Bar.Members = static_cast<int32>(Source.members);
			Bar.State = static_cast<int32>(Source.state);
			Bar.Flags = static_cast<int32>(Source.flags);
			Bar.Amount = Source.amount;
			Bar.Just = Source.just;
			Bar.Margin = Source.margin;
			Bar.Slack = Source.slack;
			for (uint32 Part = 0; Part < GALSIM_LARDER_PARTS; ++Part)
			{
				Bar.Parts.Add(Source.part[Part]);
				Bar.PartsHigh.Add(Source.part_hi[Part]);
				Bar.PartStates.Add(static_cast<int32>(Source.part_state[Part]));
				Bar.PartFlags.Add(static_cast<int32>(Source.part_flags[Part]));
			}
			Bar.Name = LarderText(GALSIM_LARDER_TEXT_BAR_NAME, Category, static_cast<uint32>(Index));
			Bar.Cell = LarderText(GALSIM_LARDER_TEXT_BAR_CELL, Category, static_cast<uint32>(Index));
			Bar.SlackText = LarderText(GALSIM_LARDER_TEXT_BAR_SLACK, Category, static_cast<uint32>(Index));
		}
		ReadLarderCounts(Category, GALSIM_LARDER_DAILY, Open.CountsDaily);
		ReadLarderCounts(Category, GALSIM_LARDER_WEEKLY, Open.CountsWeekly);
		ReadLarderPulls(Category, 30, Open.PullsMonth);
		ReadLarderPulls(Category, 91, Open.PullsSeason);
		ReadLarderPulls(Category, 365, Open.PullsYear);
	}
	ReadLarderSeries(0, GALSIM_LARDER_DAILY, Unit, View.CastroDaily);
	ReadLarderSeries(0, GALSIM_LARDER_WEEKLY, Unit, View.CastroWeekly);
	ReadLarderAhead(0, Unit, View.CastroAhead);
	View.CastroRayas = LarderText(GALSIM_LARDER_TEXT_RAYAS, 0, 0);
	if (Watch.House > 0)
	{
		const uint32 House = static_cast<uint32>(Watch.House);
		ReadLarderSeries(House, GALSIM_LARDER_DAILY, Unit, View.HouseDaily);
		ReadLarderSeries(House, GALSIM_LARDER_WEEKLY, Unit, View.HouseWeekly);
		ReadLarderAhead(House, Unit, View.HouseAhead);
		View.HouseRayas = LarderText(GALSIM_LARDER_TEXT_RAYAS, 0, House);
	}
	for (uint32 State = 0; State < GALSIM_LARDER_STATES; ++State)
	{
		View.StateWords.Add(LarderText(GALSIM_LARDER_TEXT_STATE, 0, State));
		View.StateWordsUnsure.Add(LarderText(GALSIM_LARDER_TEXT_STATE, 0, State | GALSIM_LARDER_UNSURE));
		View.StateWordsLower.Add(LarderText(GALSIM_LARDER_TEXT_STATE_LOWER, 0, State));
	}
	View.Harvest = LarderText(GALSIM_LARDER_TEXT_HARVEST, 0, 0);
	View.AheadNote = LarderText(GALSIM_LARDER_TEXT_AHEAD_NOTE, 0, 0);
}

// U2-U3: the sheets and panels watched by the game thread, as the text writes them, line by line.
void FGalSimWorker::PublishSheets(FGalSimSnapshot& Snapshot)
{
	TArray<FGalSimSheetKey> Keys;
	{
		FScopeLock Lock(&Mutex);
		Keys = Watched;
	}
	Snapshot.Sheets.Reserve(Keys.Num());
	for (const FGalSimSheetKey& Key : Keys)
	{
		FGalSimSheet& Out = Snapshot.Sheets.AddDefaulted_GetRef();
		Out.Key = Key;
		const uint32 Kind = static_cast<uint32>(Key.Kind);
		const uint32 Id = static_cast<uint32>(FMath::Max(Key.Id, 0));
		const size_t Length = galsim_game_sheet(Game, Kind, Id, nullptr, 0);
		if (Length == 0)
		{
			continue;
		}
		TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
		galsim_game_sheet(Game, Kind, Id, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
		FString(UTF8_TO_TCHAR(TextBuffer.GetData())).ParseIntoArrayLines(Out.Lines, false);
		Out.bValid = true;
		if (Key.Kind == EGalSimSheet::Person && !bLife && !bLed)
		{
			for (const uint32 Code : ErrandCodes)
			{
				Out.ErrandNo.Add(ErrandText(GALSIM_ERRAND_TEXT_NO, Code, Id));
			}
		}
	}
	Snapshot.ActivityNames = ActivityNames;
	Snapshot.ActivityIds = ActivityIds;
	Snapshot.PlaceNames = PlaceNames;
	Snapshot.PlaceIds = PlaceIds;
}

void FGalSimWorker::Publish(double StepMilliseconds)
{
	const double ReadStart = FPlatformTime::Seconds();
	TSharedRef<FGalSimSnapshot, ESPMode::ThreadSafe> Snapshot = MakeShared<FGalSimSnapshot, ESPMode::ThreadSafe>();

	// Block 5: in Una vida every read of the day is of the day lived (the copy, after her
	// decisions); the real world stays at the day before until she sleeps the night.
	const galsim_world* const RealWorld = World;
	if (bLife || bLed)
	{
		if (const galsim_world* Lived = galsim_game_life_world(Game))
		{
			World = Lived;
		}
	}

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
			S.AtHouse = static_cast<int32>(Person.at_house[Slot]);
			if (Person.has_agenda != 0 && Snapshot->SlotMinutes[Slot] == 0)
			{
				Snapshot->SlotMinutes[Slot] = static_cast<int32>(Person.minutes[Slot]);
			}
		}

		// Block 2: the needs in words, health and wounds, who minds a small child,
		// the sites worked and the skills.
		galsim_person_state State;
		FMemory::Memzero(&State, sizeof(State));
		if (galsim_world_person_state(World, Id, &State) != 0)
		{
			Out.Tired = State.tired <= GALSIM_TIRED_EXHAUSTED ? static_cast<EGalSimTired>(State.tired) : EGalSimTired::Rested;
			Out.bHungry = State.hungry != 0;
			Out.HungerDays = State.hunger_days;
			Out.AtePercent = State.ate_pct;
			Out.Cold = State.cold_word <= GALSIM_COLD_FROZEN ? static_cast<EGalSimCold>(State.cold_word) : EGalSimCold::None;
			Out.ColdDegrees = State.cold;
			Out.bColdNight = State.cold_night != 0;
			Out.Wet = State.wet <= GALSIM_WET_SOAKED ? static_cast<EGalSimWet>(State.wet) : EGalSimWet::Dry;
			Out.Health = State.health <= GALSIM_HEALTH_CONVALESCENT ? static_cast<EGalSimHealth>(State.health) : EGalSimHealth::Well;
			Out.bInBed = State.in_bed != 0;
			Out.bWounded = State.wounded != 0;
			Out.Wound = State.wound;
			Out.bWoundInfected = State.wound_infected != 0;
			Out.WoundDays = State.wound_days;
			Out.Sequels = State.sequels;
			Out.Minders.SetNum(static_cast<int32>(GALSIM_AGENDA_SLOTS));
			for (uint32 Slot = 0; Slot < GALSIM_AGENDA_SLOTS; ++Slot)
			{
				Out.Minders[static_cast<int32>(Slot)] = static_cast<int32>(State.minder[Slot]);
			}
			Out.Sites.SetNum(2);
			for (int32 Slot = 0; Slot < 2; ++Slot)
			{
				Out.Sites[Slot] = State.site[Slot] == GALSIM_NO_SITE ? -1 : static_cast<int32>(State.site[Slot]);
			}
		}
		uint8 Levels[64] = {0};
		const uint32 SkillCount = galsim_world_person_skills(World, Id, Levels, 64);
		Out.Skills.SetNum(static_cast<int32>(FMath::Min<uint32>(SkillCount, 64)));
		for (int32 Skill = 0; Skill < Out.Skills.Num(); ++Skill)
		{
			Out.Skills[Skill] = Levels[Skill];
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
		Out.PositionCm = FVector2D(Work.x_dm * 10.0, -Work.y_dm * 10.0); // Unreal Y = -north
		Out.DiameterCm = static_cast<float>(Work.diameter_dm) * 10.0f;
		Out.DoorDegrees = static_cast<float>(Work.door_deg);
		Out.Progress = static_cast<float>(Work.progress) / 1000.0f;
		Out.HabitableProgress = static_cast<float>(Work.habitable_progress) / 1000.0f;
		Out.Roof = static_cast<float>(Work.roof) / 1000.0f;
		Out.Posts = static_cast<float>(Work.posts) / 1000.0f;
		Out.bPaused = Work.paused != 0;
		// Each task of the work (the same call as c_frontend_sequence): the layers of a hut.
		uint16 Tasks[MaxWorkTasks] = {0};
		const uint32 TaskCount = FMath::Min<uint32>(galsim_world_work_tasks(World, Id, Tasks, MaxWorkTasks), MaxWorkTasks);
		Out.TaskLabels = TaskLabelsOf(Work.type, TaskCount);
		Out.TaskProgress.SetNum(static_cast<int32>(TaskCount));
		for (uint32 Position = 0; Position < TaskCount; ++Position)
		{
			Out.TaskProgress[static_cast<int32>(Position)] = static_cast<float>(Tasks[Position]) / 1000.0f;
		}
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

	PublishBlocks(*Snapshot);
	PublishTexts(*Snapshot);
	PublishCommon(*Snapshot);
	PublishZones(*Snapshot); // before the sheets: they need its errands
	PublishSheets(*Snapshot);
	PublishLarder(*Snapshot);
	PublishSites(*Snapshot);
	PublishThefts(*Snapshot);
	PublishHandovers(*Snapshot);
	PublishCards(*Snapshot);
	PublishLife(*Snapshot);
	KeepDawn(*Snapshot);
	World = RealWorld;

	Snapshot->GameNumber = GamesLoaded;
	Snapshot->StepMilliseconds = StepMilliseconds;
	Snapshot->ReadMilliseconds = (FPlatformTime::Seconds() - ReadStart) * 1000.0;

	FScopeLock Lock(&Mutex);
	Latest = Snapshot;
}

// What the day of this snapshot began with (docs/qa/unreal-sincronia.md 4.1): the end of the day before, if the day
// before was the last one published; every snapshot of the same day (the answers to a command, a sheet just opened)
// keeps the same dawn. In Una vida the snapshot is the day lived and the dawn the end of the last day lived.
void FGalSimWorker::KeepDawn(FGalSimSnapshot& Snapshot)
{
	const int32 Day = Snapshot.Date.DaysElapsed;
	if (Day != DawnOfDay.Day + 1 || !DawnOfDay.bValid)
	{
		DawnOfDay = EndOfDay.bValid && EndOfDay.Day == Day - 1 ? EndOfDay : FGalSimDawn();
		if (!DawnOfDay.bValid)
		{
			DawnOfDay.Day = Day - 1;
		}
	}
	Snapshot.Dawn = DawnOfDay;
	EndOfDay.bValid = Snapshot.Castro.bValid;
	EndOfDay.Day = Day;
	EndOfDay.WoodLoads = Snapshot.Castro.WoodLoads;
	EndOfDay.StoneLoads = Snapshot.Castro.StoneLoads;
	EndOfDay.Works = Snapshot.Works;
	EndOfDay.SleptCold.Reset();
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.bColdNight)
		{
			EndOfDay.SleptCold.Add(Person.Id);
		}
	}
}

// Block 5: a text of Una vida (galsim_game_life_text), as the text writes it.
FString FGalSimWorker::LifeText(uint32 What, uint32 Index)
{
	const size_t Length = galsim_game_life_text(Game, What, Index, nullptr, 0);
	if (Length == 0)
	{
		return FString();
	}
	TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
	galsim_game_life_text(Game, What, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
	return FString(UTF8_TO_TCHAR(TextBuffer.GetData()));
}

// The wheel: the open answers (bits of Open) with their words (What + n - 1).
void FGalSimWorker::ReadAnswers(uint32 Open, uint32 What, uint32 Index, TArray<int32>& Numbers, TArray<FString>& Texts)
{
	for (uint32 Answer = 0; Answer < 3; ++Answer)
	{
		if (((Open >> Answer) & 1u) != 0u)
		{
			Numbers.Add(static_cast<int32>(Answer) + 1);
			Texts.Add(LifeText(What + Answer, Index));
		}
	}
}

// Block 5: Una vida, the same calls as c_game_sequence (check_life): the state, the cards
// while choosing, the last view part by part, who came up and the chats with their answers.
void FGalSimWorker::PublishLife(FGalSimSnapshot& Snapshot)
{
	galsim_life Life;
	FMemory::Memzero(&Life, sizeof(Life));
	if (galsim_game_life(Game, &Life) == 0)
	{
		return;
	}
	FGalSimLife& Out = Snapshot.Life;
	Out.bActive = true;
	Out.bChoosing = (Life.flags & GALSIM_LIFE_CHOOSING) != 0u;
	Out.Day = static_cast<int32>(Life.day);
	if (Out.bChoosing)
	{
		for (uint32 Index = 0; Index < Life.cards; ++Index)
		{
			FGalSimLifeCard& Card = Out.Cards.AddDefaulted_GetRef();
			Card.Person = static_cast<int32>(galsim_game_life_card(Game, Index));
			Card.Text = LifeText(GALSIM_LIFE_TEXT_CARD, Index);
		}
		return;
	}
	Out.Person = static_cast<int32>(Life.person);
	Out.Slot = static_cast<int32>(Life.slot);
	Out.Activity = static_cast<int32>(Life.activity);
	Out.ActivityLabel = AgendaLabel(ActivityLabels, GALSIM_AGENDA_LABEL_ACTIVITY, Life.activity);
	Out.Place = static_cast<int32>(Life.place);
	Out.PlaceLabel = AgendaLabel(PlaceLabels, GALSIM_AGENDA_LABEL_PLACE, Life.place);
	Out.Secondary = static_cast<int32>(Life.secondary);
	Out.Site = Life.site == GALSIM_NO_SITE ? -1 : static_cast<int32>(Life.site);
	Out.Visiting = static_cast<int32>(Life.visiting);
	Out.bLeaving = (Life.flags & GALSIM_LIFE_LEAVING) != 0u;
	Out.bLeadStop = (Life.flags & GALSIM_LIFE_LEAD_STOP) != 0u;
	Out.bDead = (Life.flags & GALSIM_LIFE_DEAD) != 0u;
	for (uint32 Index = 0; Index < Life.thefts; ++Index)
	{
		Out.Thefts.Add(static_cast<int32>(galsim_game_life_theft(Game, Index)));
	}

	galsim_view View;
	FMemory::Memzero(&View, sizeof(View));
	if (galsim_game_view(Game, &View) != 0)
	{
		Out.ViewNumber = static_cast<int32>(View.number);
		Out.bCut = View.cut != 0u;
		Out.CutKind = static_cast<int32>(View.cut_kind);
		Out.CutWords = Out.bCut ? LifeText(GALSIM_LIFE_TEXT_CUT, 0) : FString();
		Out.ViewParts.SetNum(static_cast<int32>(GALSIM_VIEW_PARTS));
		for (uint32 Part = 0; Part < GALSIM_VIEW_PARTS; ++Part)
		{
			for (uint32 Index = 0; Index < View.lines[Part]; ++Index)
			{
				const size_t Length = galsim_game_view_line(Game, Part, Index, nullptr, 0);
				TextBuffer.SetNumZeroed(static_cast<int32>(Length) + 1);
				galsim_game_view_line(Game, Part, Index, TextBuffer.GetData(), static_cast<size_t>(TextBuffer.Num()));
				Out.ViewParts[static_cast<int32>(Part)].Lines.Add(FString(UTF8_TO_TCHAR(TextBuffer.GetData())));
			}
		}
	}

	for (const FGalSimPerson& Person : Snapshot.People)
	{
		const FString Words = LifeText(GALSIM_LIFE_TEXT_LOOKED, static_cast<uint32>(Person.Id));
		if (!Words.IsEmpty())
		{
			Out.LookedAt.Add(Person.Id, Words);
		}
	}
	for (uint32 Index = 0; Index < Life.approaches; ++Index)
	{
		galsim_approach In;
		FMemory::Memzero(&In, sizeof(In));
		if (galsim_game_life_approach(Game, Index, &In) == 0)
		{
			continue;
		}
		FGalSimApproach& A = Out.Approaches.AddDefaulted_GetRef();
		A.Who = static_cast<int32>(In.who);
		A.Motive = static_cast<int32>(In.motive);
		A.Detail = static_cast<int32>(In.detail);
		A.bCuts = In.cuts != 0u;
		A.Talk = static_cast<int32>(In.talk);
		A.Line = LifeText(GALSIM_LIFE_TEXT_APPROACH, Index);
		if (In.talk != 0u)
		{
			ReadAnswers(In.answers, GALSIM_LIFE_TEXT_ANSWER, In.talk - 1u, A.AnswerNumbers, A.AnswerTexts);
		}
		else
		{
			ReadAnswers(In.answers, GALSIM_LIFE_TEXT_FOOD, 0, A.AnswerNumbers, A.AnswerTexts);
		}
	}

	for (uint32 Number = 0; Number < Life.talks; ++Number)
	{
		galsim_talk In;
		FMemory::Memzero(&In, sizeof(In));
		if (galsim_game_life_talk(Game, Number, &In) == 0)
		{
			continue;
		}
		FGalSimTalk& T = Out.Talks.AddDefaulted_GetRef();
		T.Number = static_cast<int32>(Number);
		T.Who = static_cast<int32>(In.who);
		T.Slot = static_cast<int32>(In.slot);
		T.Topic = static_cast<int32>(In.topic);
		T.Said = LifeText(GALSIM_LIFE_TEXT_SAID, Number);
		T.Answered = static_cast<int32>(In.answered);
		T.bCuts = (In.flags & GALSIM_TALK_CUTS) != 0u;
		T.bEvening = (In.flags & GALSIM_TALK_EVENING) != 0u;
		ReadAnswers(In.answers, GALSIM_LIFE_TEXT_ANSWER, Number, T.AnswerNumbers, T.AnswerTexts);
	}
}
