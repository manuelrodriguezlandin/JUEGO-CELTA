// Worker thread of the simulation (ADR 0045, 0041): the only code that touches
// the galsim world. It creates the founding, steps whole days on request and,
// after each day, publishes an immutable snapshot that the game thread reads.
// The core is never called from the game thread, so a slow day never costs a
// frame (2 000 people cost 4-5 ms a day in the cloud, ADR 0041).
#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "HAL/Runnable.h"
#include "Templates/SharedPointer.h"

#include "GalSimTypes.h"

#include <atomic>

class FEvent;
class FRunnableThread;
struct galsim_world;
struct galsim_game;
struct galsim_weather;

DECLARE_LOG_CATEGORY_EXTERN(LogGalSim, Log, All);

class FGalSimWorker final : public FRunnable
{
public:
	// bInLife: Una vida (block 5), whose time moves with the player's commands, not with RequestDays.
	FGalSimWorker(uint64 InSeed, const FString& InDataDirectory, bool bInLife = false);
	virtual ~FGalSimWorker() override;

	// Starts the thread; false if it could not be created.
	bool Launch();
	// Stops the thread and waits for it (the world is destroyed on it).
	void Shutdown();

	// Game thread: ask for more days. The worker steps them one by one.
	void RequestDays(int32 Days);
	// Game thread: a command of galsim_texto for the worker (block 4); answered in the next snapshot.
	void QueueCommand(const FString& Command);
	int64 GetDaysRequested() const { return DaysRequested.load(); }
	int64 GetDaysCompleted() const { return DaysCompleted.load(); }

	// The last published day (null until the founding is created).
	FGalSimSnapshotPtr GetLatestSnapshot() const;
	bool HasFailed() const { return bFailed.load(); }
	FString GetError() const;

	// FRunnable
	virtual uint32 Run() override;
	virtual void Stop() override;

private:
	void Publish(double StepMilliseconds);
	static void CopyWeather(const galsim_weather& In, FGalSimWeather& Out);
	FName AgendaLabel(TMap<uint32, FName>& Cache, uint32 What, uint32 Code) const;
	FName WorkLabel(uint32 Type);
	const FString& PersonName(uint32 Id);
	void ReadLabels();
	void ReadSitePoints();
	void PublishBlocks(FGalSimSnapshot& Snapshot);
	void PublishTexts(FGalSimSnapshot& Snapshot);
	void PublishCommon(FGalSimSnapshot& Snapshot);
	void RunCommands();
	void PublishLife(FGalSimSnapshot& Snapshot);
	FString LifeText(uint32 What, uint32 Index);
	void ReadAnswers(uint32 Open, uint32 What, uint32 Index, TArray<int32>& Numbers, TArray<FString>& Texts);
	FString ProposalText(uint32 Index, uint32 What);
	FString ReadText(uint32 Part, uint32 Index, int64& Day, uint32& Flags);

	const uint64 Seed;
	const FString DataDirectory;
	const bool bLife;
	// Block 3 (ADR 0045, P1034): the game of galsim_texto, owned by the worker
	// thread, and the read-only view of its world that every read uses.
	galsim_game* Game = nullptr;
	const galsim_world* World = nullptr;
	TArray<char> TextBuffer; // worker thread only
	FRunnableThread* Thread = nullptr;
	FEvent* WakeEvent = nullptr;

	std::atomic<int64> DaysRequested{0};
	std::atomic<int64> DaysCompleted{0};
	std::atomic<bool> bStopRequested{false};
	std::atomic<bool> bFailed{false};

	mutable FCriticalSection Mutex; // guards Latest, ErrorMessage and Commands
	TArray<FString> Commands;       // waiting for the worker
	TArray<FGalSimAnswer> Answers;  // worker thread only: answered since the last snapshot
	TArray<FGalSimProposal> Catalogue; // worker thread only: read once
	FGalSimSnapshotPtr Latest;
	FString ErrorMessage;

	// Worker thread only.
	TMap<uint32, FName> ActivityLabels;
	TMap<uint32, FName> PlaceLabels;
	TMap<uint32, FName> WorkLabels;
	TMap<uint32, FString> Names;
	TArray<FName> SiteNames;  // by site code, read once after the founding
	TArray<FName> SkillNames; // by skill code
	TArray<FVector> SitePoints; // work point of each site code (cm, Unreal frame)
	TArray<bool> SiteHasPoint;
};
