// The simulation in Unreal (ADR 0045). See GalSimSubsystem.h.
#include "GalSimSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

#include "GalSimWorker.h"

THIRD_PARTY_INCLUDES_START
#include "galsim/c_frontend.h"
THIRD_PARTY_INCLUDES_END

void UGalSimSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DataDirectory = ResolveDataDirectory();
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
	if (!Worker->Launch())
	{
		delete Worker;
		Worker = nullptr;
		LastError = TEXT("GalSim: the worker thread could not be created");
		UE_LOG(LogGalSim, Error, TEXT("%s"), *LastError);
		return false;
	}
	Accumulator = 0.0;
	return true;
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
}

bool UGalSimSubsystem::IsRunning() const
{
	return Worker != nullptr && !Worker->HasFailed();
}

int64 UGalSimSubsystem::DaysPending() const
{
	return Worker != nullptr ? Worker->GetDaysRequested() - Worker->GetDaysCompleted() : 0;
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
		Snapshot = Latest;
		if (bNewDay)
		{
			OnDayAdvanced.Broadcast(Snapshot->Date.DaysElapsed);
		}
	}
	// Block 5: in Una vida the player's commands move the time, not the clock.
	if (!Snapshot.IsValid() || bLifeMode || bPaused || Speed <= 0.0f || SecondsPerDay <= 0.0f)
	{
		return;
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

FGalSimDate UGalSimSubsystem::GetDate() const
{
	return Snapshot.IsValid() ? Snapshot->Date : FGalSimDate();
}

float UGalSimSubsystem::GetDayFraction() const
{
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
	// The same rule as the C test (galsim_fe_slot_at).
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
	const uint32 Permille = static_cast<uint32>(FMath::Clamp(GetDayFraction() * 1000.0f, 0.0f, 999.0f));
	return static_cast<int32>(galsim_fe_slot_at(&Lengths, Permille));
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
