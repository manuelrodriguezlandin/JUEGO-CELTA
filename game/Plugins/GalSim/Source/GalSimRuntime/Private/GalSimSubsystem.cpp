// The simulation in Unreal (ADR 0045). See GalSimSubsystem.h.
#include "GalSimSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

#include "GalSimClock.h"
#include "GalSimWorker.h"

THIRD_PARTY_INCLUDES_START
#include "galsim/c_frontend.h"
THIRD_PARTY_INCLUDES_END

void UGalSimSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DataDirectory = ResolveDataDirectory();
	bCardsRunAlone = FParse::Param(FCommandLine::Get(), TEXT("LethesSinParar"));
	if (SecondsPerDayBySpeed.Num() < 3)
	{
		SecondsPerDayBySpeed = {120.0f, 15.0f, 3.0f}; // P191, P1318
		SecondsPerDay = SecondsPerDayBySpeed[0];
	}
	bInitialized = true;
}

void UGalSimSubsystem::Deinitialize()
{
	StopSimulation();
	bInitialized = false;
	Super::Deinitialize();
}

TStatId UGalSimSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGalSimSubsystem, STATGROUP_Tickables);
}

ETickableTickType UGalSimSubsystem::GetTickableTickType() const
{
	// The class default object must never tick.
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UGalSimSubsystem::IsTickable() const
{
	return bInitialized && Worker != nullptr;
}

UWorld* UGalSimSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
}

FString UGalSimSubsystem::ResolveDataDirectory() const
{
	TArray<FString> Candidates;
	FString FromCommandLine;
	if (FParse::Value(FCommandLine::Get(), TEXT("GalSimData="), FromCommandLine))
	{
		Candidates.Add(FromCommandLine);
	}
	Candidates.Add(FPaths::Combine(FString(FPlatformProcess::BaseDir()), TEXT("GalSimData")));
	Candidates.Add(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("data")));
	for (const FString& Candidate : Candidates)
	{
		FString Full = FPaths::ConvertRelativePathToFull(Candidate);
		FPaths::NormalizeDirectoryName(Full);
		FPaths::CollapseRelativeDirectories(Full);
		if (FPaths::FileExists(FPaths::Combine(Full, TEXT("demografia.json"))))
		{
			return Full;
		}
	}
	return FString();
}

bool UGalSimSubsystem::StartFounding(int32 Seed)
{
	return Start(Seed, false);
}

bool UGalSimSubsystem::StartLife(int32 Seed)
{
	return Start(Seed, true);
}

bool UGalSimSubsystem::Start(int32 Seed, bool bLife)
{
	StopSimulation();
	LastError.Reset();
	DataDirectory = ResolveDataDirectory();
	if (DataDirectory.IsEmpty())
	{
		LastError = TEXT("GalSim: data/*.json not found (Binaries/Win64/GalSimData, ../data or -GalSimData=<dir>)");
		UE_LOG(LogGalSim, Error, TEXT("%s"), *LastError);
		return false;
	}
	Worker = new FGalSimWorker(static_cast<uint64>(Seed), DataDirectory, bLife);
	bLifeMode = bLife;
	bLed = false;
	if (!Worker->Launch())
	{
		delete Worker;
		Worker = nullptr;
		LastError = TEXT("GalSim: the worker thread could not be created");
		UE_LOG(LogGalSim, Error, TEXT("%s"), *LastError);
		return false;
	}
	Accumulator = 0.0;
	StopsSeen = 0;
	Worker->WatchSheets(WatchedSheets);
	Worker->WatchLarder(WatchedLarder);
	if (SpeedMode == EGalSimSpeed::UntilWarning)
	{
		Worker->RunUntilWarning(UntilWarningMaxDays);
	}
	return true;
}

void UGalSimSubsystem::SetSpeedMode(EGalSimSpeed Mode)
{
	if (IsLife())
	{
		return; // Una vida: her commands move the time (block 5)
	}
	if (SpeedMode == EGalSimSpeed::UntilWarning && Mode != EGalSimSpeed::UntilWarning && Worker != nullptr)
	{
		Worker->CancelUntilWarning();
	}
	if (Mode != EGalSimSpeed::Paused)
	{
		SpeedBeforePause = Mode;
	}
	const EGalSimSpeed Before = SpeedMode;
	SpeedMode = Mode;
	bPaused = Mode == EGalSimSpeed::Paused;
	const int32 Index = static_cast<int32>(Mode) - static_cast<int32>(EGalSimSpeed::Normal);
	if (Index >= 0 && Index < 3 && SecondsPerDayBySpeed.IsValidIndex(Index) && SecondsPerDayBySpeed[Index] > 0.0f)
	{
		// The clock counts SecondsPerDay / Speed real seconds a day: the x1 day stays the base.
		SecondsPerDay = SecondsPerDayBySpeed.IsValidIndex(0) && SecondsPerDayBySpeed[0] > 0.0f ? SecondsPerDayBySpeed[0] : SecondsPerDay;
		Speed = SecondsPerDay / SecondsPerDayBySpeed[Index];
	}
	if (Mode == EGalSimSpeed::UntilWarning && Before != EGalSimSpeed::UntilWarning)
	{
		Accumulator = 0.0;
		if (Worker != nullptr)
		{
			StopsSeen = Worker->GetUntilWarningStops();
			Worker->RunUntilWarning(UntilWarningMaxDays);
		}
	}
	UE_LOG(LogGalSim, Log, TEXT("galsim: velocidad %d (%.1f s por dia)"), static_cast<int32>(Mode),
		Mode == EGalSimSpeed::UntilWarning ? UntilWarningSecondsPerDay : (Speed > 0.0f ? SecondsPerDay / Speed : 0.0f));
}

void UGalSimSubsystem::TogglePause()
{
	SetSpeedMode(SpeedMode == EGalSimSpeed::Paused ? SpeedBeforePause : EGalSimSpeed::Paused);
}

void UGalSimSubsystem::StopSimulation()
{
	if (Worker != nullptr)
	{
		Worker->Shutdown();
		delete Worker;
		Worker = nullptr;
	}
	Snapshot.Reset();
	Accumulator = 0.0;
	bHeldByCard = false;
}

bool UGalSimSubsystem::IsRunning() const
{
	return Worker != nullptr && !Worker->HasFailed();
}

int64 UGalSimSubsystem::DaysPending() const
{
	return Worker != nullptr ? Worker->GetDaysRequested() - Worker->GetDaysCompleted() : 0;
}

void UGalSimSubsystem::SkipDays(int32 Days)
{
	if (Worker != nullptr && !IsLife() && Days > 0)
	{
		Worker->RequestDays(Days);
	}
}

void UGalSimSubsystem::Tick(float DeltaTime)
{
	if (Worker == nullptr)
	{
		return;
	}
	if (Worker->HasFailed())
	{
		LastError = Worker->GetError();
		StopSimulation();
		return;
	}

	// The newest day the worker has published.
	FGalSimSnapshotPtr Latest = Worker->GetLatestSnapshot();
	if (Latest.IsValid() && Latest != Snapshot)
	{
		const bool bNewDay = !Snapshot.IsValid() || Latest->Date.DaysElapsed != Snapshot->Date.DaysElapsed;
		const bool bLedNow = !bLifeMode && Latest->Life.bActive;
		if (bLedNow && !bLed && SpeedMode == EGalSimSpeed::UntilWarning)
		{
			SetSpeedMode(EGalSimSpeed::Normal); // it stops for her; going up, the days pass at x1
		}
		if (bLedNow != bLed)
		{
			// Down to a person the clock waits; up again it goes on from the slot she was living.
			Accumulator = 0.0;
			if (!bLedNow && Snapshot.IsValid())
			{
				const int Minutes[3] = {Latest->SlotMinutes[0], Latest->SlotMinutes[1], Latest->SlotMinutes[2]};
				double Start = 0.0;
				double End = 0.0;
				GalSimClock::PhaseWindow(Minutes, GetNightShare(), Snapshot->Life.Slot, Start, End);
				Accumulator = Start * static_cast<double>(SecondsPerDay);
			}
			bLed = bLedNow;
		}
		Snapshot = Latest;
		bHeldByCard = Snapshot->Cards.bStops && !bCardsRunAlone && !bLifeMode && !bLed;
		// A theft is of tonight and is answered tonight: its card holds the clock with the night already down.
		bNightCard = bHeldByCard && Snapshot->Cards.Cards.ContainsByPredicate([](const FGalSimCard& One) { return One.bStops && One.Source == EGalSimCardSource::Theft; });
		if (bNewDay && bNightCard)
		{
			GoToNight();
		}
		if (bNewDay)
		{
			OnDayAdvanced.Broadcast(Snapshot->Date.DaysElapsed);
		}
	}
	// "Until the next warning": the worker steps the days by itself; here only the sun turns, until it stops.
	if (SpeedMode == EGalSimSpeed::UntilWarning)
	{
		if (Worker->GetUntilWarningStops() != StopsSeen)
		{
			StopsSeen = Worker->GetUntilWarningStops();
			StopReason = Worker->GetStopReason();
			SpeedMode = EGalSimSpeed::Paused;
			bPaused = true;
			Accumulator = 0.0;
			if (bNightCard)
			{
				GoToNight();
			}
			UE_LOG(LogGalSim, Log, TEXT("galsim: hasta el proximo aviso, parada el dia %d: %s"),
				Snapshot.IsValid() ? Snapshot->Date.DaysElapsed : -1, *StopReason);
			OnStoppedAtWarning.Broadcast(Snapshot.IsValid() ? Snapshot->Date.DaysElapsed : -1);
			return;
		}
		Accumulator += static_cast<double>(DeltaTime);
		return;
	}
	// Block 5: in Una vida the player's commands move the time, not the clock.
	if (!Snapshot.IsValid() || IsLife() || bPaused || bHeldByCard || Speed <= 0.0f || SecondsPerDay <= 0.0f)
	{
		return; // a card that stops the time holds the clock where it is (ADR 0099)
	}

	// The game clock: ask the core for whole days, never more than MaxDaysAhead
	// ahead of what is visible; if the core falls behind, the clock waits.
	Accumulator += static_cast<double>(DeltaTime) * static_cast<double>(Speed);
	int64 Pending = DaysPending();
	while (Accumulator >= SecondsPerDay && Pending < MaxDaysAhead)
	{
		Worker->RequestDays(1);
		++Pending;
		Accumulator -= SecondsPerDay;
	}
	if (Accumulator > SecondsPerDay)
	{
		Accumulator = SecondsPerDay;
	}
}

void UGalSimSubsystem::GoToNight()
{
	Accumulator = static_cast<double>(SecondsPerDay) * (1.0 - static_cast<double>(GetNightShare()) * 0.98);
}

FGalSimDate UGalSimSubsystem::GetDate() const
{
	return Snapshot.IsValid() ? Snapshot->Date : FGalSimDate();
}

float UGalSimSubsystem::GetDayFraction() const
{
	if (SpeedMode == EGalSimSpeed::UntilWarning && UntilWarningSecondsPerDay > 0.0f)
	{
		return static_cast<float>(FMath::Frac(Accumulator / UntilWarningSecondsPerDay)); // only the sun moves
	}
	if (!Snapshot.IsValid() || SecondsPerDay <= 0.0f || DaysPending() > 0)
	{
		return 0.0f;
	}
	return FMath::Clamp(static_cast<float>(Accumulator / SecondsPerDay), 0.0f, 1.0f);
}

int32 UGalSimSubsystem::GetCurrentSlot() const
{
	if (!Snapshot.IsValid())
	{
		return 0;
	}
	if (IsLife())
	{
		// Una vida: the time is where her day is, not on the clock (the night, 3, keeps the evening).
		return Snapshot->Life.bActive && !Snapshot->Life.bChoosing ? FMath::Clamp(Snapshot->Life.Slot, 0, 2) : 0;
	}
	// The light part of the day by the same rule as the C test (galsim_fe_slot_at); the night keeps the evening.
	const int Permille = GalSimClock::LightPermille(GetDayFraction(), GetNightShare());
	if (Permille < 0)
	{
		return 2;
	}
	galsim_fe_person Lengths;
	FMemory::Memzero(&Lengths, sizeof(Lengths));
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		Lengths.minutes[Slot] = static_cast<uint32>(FMath::Max(Snapshot->SlotMinutes[Slot], 0));
		if (Lengths.minutes[Slot] > 0)
		{
			Lengths.has_agenda = 1;
		}
	}
	return static_cast<int32>(galsim_fe_slot_at(&Lengths, static_cast<uint32>(Permille)));
}

float UGalSimSubsystem::GetNightShare() const
{
	const float Normal = SecondsPerDayBySpeed.IsValidIndex(0) && SecondsPerDayBySpeed[0] > 0.0f ? SecondsPerDayBySpeed[0] : SecondsPerDay;
	return static_cast<float>(GalSimClock::NightShare(NightSecondsAtNormal, Normal));
}

bool UGalSimSubsystem::IsNight() const
{
	if (IsLife())
	{
		return Snapshot.IsValid() && Snapshot->Life.bActive && !Snapshot->Life.bChoosing && Snapshot->Life.Slot > 2;
	}
	return Snapshot.IsValid() && SpeedMode != EGalSimSpeed::UntilWarning &&
		GalSimClock::LightPermille(GetDayFraction(), GetNightShare()) < 0;
}

bool UGalSimSubsystem::GetPhaseWindow(int32& OutPhase, double& OutSecondsIn, double& OutSecondsLeft) const
{
	OutPhase = 0;
	OutSecondsIn = 0.0;
	OutSecondsLeft = 0.0;
	if (!Snapshot.IsValid() || IsLife() || bPaused || bHeldByCard || SpeedMode == EGalSimSpeed::UntilWarning || Speed <= 0.0f ||
		SecondsPerDay <= 0.0f)
	{
		return false;
	}
	OutPhase = IsNight() ? GalSimClock::Night : GetCurrentSlot();
	int Minutes[3];
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		Minutes[Slot] = Snapshot->SlotMinutes[Slot];
	}
	double Start = 0.0;
	double End = 1.0;
	GalSimClock::PhaseWindow(Minutes, GetNightShare(), OutPhase, Start, End);
	const double Fraction = GetDayFraction();
	const double RealDay = static_cast<double>(SecondsPerDay) / static_cast<double>(Speed);
	OutSecondsIn = FMath::Max(Fraction - Start, 0.0) * RealDay;
	OutSecondsLeft = FMath::Max(End - Fraction, 0.0) * RealDay;
	return true;
}

FGalSimWeather UGalSimSubsystem::GetWeather(bool bTomorrow) const
{
	if (!Snapshot.IsValid())
	{
		return FGalSimWeather();
	}
	return bTomorrow ? Snapshot->WeatherTomorrow : Snapshot->Weather;
}

TArray<FGalSimPerson> UGalSimSubsystem::GetPeople() const
{
	return Snapshot.IsValid() ? Snapshot->People : TArray<FGalSimPerson>();
}

TArray<FGalSimWork> UGalSimSubsystem::GetWorks() const
{
	return Snapshot.IsValid() ? Snapshot->Works : TArray<FGalSimWork>();
}

bool UGalSimSubsystem::GetPerson(int32 Id, FGalSimPerson& OutPerson) const
{
	if (!Snapshot.IsValid())
	{
		return false;
	}
	for (const FGalSimPerson& Person : Snapshot->People)
	{
		if (Person.Id == Id)
		{
			OutPerson = Person;
			return true;
		}
	}
	return false;
}

FGalSimCastro UGalSimSubsystem::GetCastro() const
{
	return Snapshot.IsValid() ? Snapshot->Castro : FGalSimCastro();
}

TArray<FGalSimHouse> UGalSimSubsystem::GetHouses() const
{
	return Snapshot.IsValid() ? Snapshot->Houses : TArray<FGalSimHouse>();
}

TArray<FGalSimMountainNode> UGalSimSubsystem::GetMountain() const
{
	return Snapshot.IsValid() ? Snapshot->Mountain : TArray<FGalSimMountainNode>();
}

TArray<FName> UGalSimSubsystem::GetSiteLabels() const
{
	return Snapshot.IsValid() ? Snapshot->SiteLabels : TArray<FName>();
}

TArray<FName> UGalSimSubsystem::GetSkillLabels() const
{
	return Snapshot.IsValid() ? Snapshot->SkillLabels : TArray<FName>();
}

FGalSimCommand UGalSimSubsystem::GetCommand() const
{
	return Snapshot.IsValid() ? Snapshot->Command : FGalSimCommand();
}

TArray<FGalSimLarderHouse> UGalSimSubsystem::GetLarder() const
{
	return Snapshot.IsValid() ? Snapshot->Larder : TArray<FGalSimLarderHouse>();
}

TArray<FGalSimProposal> UGalSimSubsystem::GetProposals() const
{
	return Snapshot.IsValid() ? Snapshot->Proposals : TArray<FGalSimProposal>();
}

void UGalSimSubsystem::SendCommand(const FString& Command)
{
	if (Worker != nullptr)
	{
		Worker->QueueCommand(Command);
	}
}

TArray<FGalSimAnswer> UGalSimSubsystem::GetAnswers() const
{
	return Snapshot.IsValid() ? Snapshot->Answers : TArray<FGalSimAnswer>();
}

void UGalSimSubsystem::WatchSheets(const TArray<FGalSimSheetKey>& Keys)
{
	WatchedSheets = Keys;
	if (Worker != nullptr)
	{
		Worker->WatchSheets(Keys);
	}
}

void UGalSimSubsystem::WatchLarder(const FGalSimLarderWatch& Watch)
{
	WatchedLarder = Watch;
	if (Worker != nullptr)
	{
		Worker->WatchLarder(Watch);
	}
}

FGalSimLarderView UGalSimSubsystem::GetLarderView() const
{
	return Snapshot.IsValid() ? Snapshot->LarderView : FGalSimLarderView();
}

FGalSimCardsView UGalSimSubsystem::GetCards() const
{
	return Snapshot.IsValid() ? Snapshot->Cards : FGalSimCardsView();
}

void UGalSimSubsystem::ChooseCard(int64 Key, int32 Option, bool bInsist)
{
	if (Worker != nullptr)
	{
		Worker->QueueChoice(Key, Option, bInsist);
	}
}

FGalSimSitesView UGalSimSubsystem::GetSites() const
{
	return Snapshot.IsValid() ? Snapshot->Sites : FGalSimSitesView();
}

bool UGalSimSubsystem::GetSheet(EGalSimSheet Kind, int32 Id, FGalSimSheet& OutSheet) const
{
	if (!Snapshot.IsValid())
	{
		return false;
	}
	for (const FGalSimSheet& Sheet : Snapshot->Sheets)
	{
		if (Sheet.Key.Kind == Kind && Sheet.Key.Id == Id)
		{
			OutSheet = Sheet;
			return true;
		}
	}
	return false;
}

FGalSimLife UGalSimSubsystem::GetLife() const
{
	return Snapshot.IsValid() ? Snapshot->Life : FGalSimLife();
}

FGalSimReport UGalSimSubsystem::GetReport() const
{
	return Snapshot.IsValid() ? Snapshot->Report : FGalSimReport();
}

TArray<FGalSimWarning> UGalSimSubsystem::GetWarnings() const
{
	return Snapshot.IsValid() ? Snapshot->Warnings : TArray<FGalSimWarning>();
}

float UGalSimSubsystem::GetLastStepMilliseconds() const
{
	return Snapshot.IsValid() ? static_cast<float>(Snapshot->StepMilliseconds) : 0.0f;
}

float UGalSimSubsystem::GetLastReadMilliseconds() const
{
	return Snapshot.IsValid() ? static_cast<float>(Snapshot->ReadMilliseconds) : 0.0f;
}
