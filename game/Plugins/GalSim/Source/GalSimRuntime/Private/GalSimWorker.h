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
	// Game thread: option Option (0-based) of the card Key (ADR 0099), run on the worker by galsim_game_choose (the
	// core's own command for that button, through galsim_game_execute); answered in the next snapshot like a command.
	void QueueChoice(int64 Key, int32 Option, bool bInsist);
	// Game thread: the sheets and panels every snapshot carries from now on (U2-U3); a change publishes a
	// snapshot of the same day at once, so that a click opens its sheet within a frame or two of the worker.
	void WatchSheets(const TArray<FGalSimSheetKey>& Keys);
	// Game thread: the larder v2 every snapshot carries while the panel is open (D5); a change publishes at once.
	void WatchLarder(const FGalSimLarderWatch& Watch);
	// Game thread: step day after day, as fast as the core goes, until a day brings a warning of the text, the
	// eve of an assembly or a theft to answer, or MaxDays pass (U2 criterion 7). Days asked for before are
	// dropped, so the stop day is the last one stepped. GetUntilWarningStops grows by one at each stop.
	void RunUntilWarning(int32 MaxDays);
	void CancelUntilWarning();
	int32 GetUntilWarningStops() const { return UntilWarningStops.load(); }
	FString GetStopReason() const;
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
	void StepUntilWarning();
	static void CopyWeather(const galsim_weather& In, FGalSimWeather& Out);
	FName AgendaLabel(TMap<uint32, FName>& Cache, uint32 What, uint32 Code) const;
	FName WorkLabel(uint32 Type);
	const TArray<FName>& TaskLabelsOf(uint32 Type, uint32 Count);
	static constexpr uint32 MaxWorkTasks = 32;
	const FString& PersonName(uint32 Id);
	void ReadLabels();
	void ReadSitePoints();
	void PublishBlocks(FGalSimSnapshot& Snapshot);
	void PublishTexts(FGalSimSnapshot& Snapshot);
	void PublishCommon(FGalSimSnapshot& Snapshot);
	void RunCommands();
	FString SaveFile() const;
	FString SaveGame() const; // what to tell the player
	FString LoadGame();
	int32 GamesLoaded = 0; // worker thread only
	void PublishSheets(FGalSimSnapshot& Snapshot);
	void PublishLarder(FGalSimSnapshot& Snapshot);
	void PublishSites(FGalSimSnapshot& Snapshot);
	void PublishZones(FGalSimSnapshot& Snapshot);
	FString ZoneText(uint32 What, uint32 Index);
	FString ErrandText(uint32 What, uint32 Errand, uint32 Person);
	void ReadErrands();
	void PublishThefts(FGalSimSnapshot& Snapshot);
	void PublishHandovers(FGalSimSnapshot& Snapshot); // P1830, P1832
	void PublishCards(FGalSimSnapshot& Snapshot);
	FString CardText(uint64 Key, uint32 What, uint32 Index);
	FString LarderText(uint32 What, uint32 Category, uint32 Index);
	void ReadLarderSeries(uint32 House, uint32 Resolution, uint32 Unit, TArray<FGalSimLarderPoint>& Out);
	void ReadLarderAhead(uint32 House, uint32 Unit, FGalSimLarderAhead& Out);
	void ReadLarderPulls(uint32 Category, uint32 Span, TArray<FGalSimLarderPull>& Out);
	void ReadLarderCounts(uint32 Category, uint32 Resolution, TArray<FGalSimLarderCount>& Out);
	void ReadNames();
	void PublishLife(FGalSimSnapshot& Snapshot);
	void NoteLed(const FString& Word);
	FString LifeText(uint32 What, uint32 Index);
	void ReadAnswers(uint32 Open, uint32 What, uint32 Index, TArray<int32>& Numbers, TArray<FString>& Texts);
	FString ProposalText(uint32 Index, uint32 What);
	FString ReadText(uint32 Part, uint32 Index, int64& Day, uint32& Flags, uint32* Who = nullptr);
	// The Cronica (decision 0102): what galsim_news and its words say of news line Index (c_game_sequence's check_news).
	void ReadNews(uint32 Index, FGalSimReportLine& Line);
	FString ReadNewsText(uint32 Index, uint32 What);

	const uint64 Seed;
	const FString DataDirectory;
	const bool bLife;
	bool bLed = false; // worker thread only: somebody led in El comun («llevar»): her commands move the time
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
	std::atomic<int32> UntilWarningLeft{0};  // days left to step "until the next warning" (0: off)
	std::atomic<int32> UntilWarningStops{0};
	std::atomic<bool> bUntilWarningStarted{false};
	// ADR 0099: the last day published has a card that stops the time, so no day is stepped until it is decided
	// (worker thread only). Off with -LethesSinParar (primera.ps1 -Recorrido, the measures): they run alone.
	bool bCardHolds = false;
	const bool bCardsRunAlone;

	mutable FCriticalSection Mutex; // guards Latest, ErrorMessage, StopReason, Commands and Watched
	// A command of the text, or the choice of a card (bCard: Key and Option), waiting for the worker in order.
	struct FQueued
	{
		FString Command;
		bool bCard = false;
		int64 Key = 0;
		int32 Option = 0;
		bool bInsist = false; // P1804
	};
	TArray<FQueued> Commands;       // waiting for the worker
	TArray<FGalSimSheetKey> Watched; // the sheets every snapshot carries
	bool bWatchedChanged = false;    // guarded by Mutex: publish at once
	FGalSimLarderWatch LarderWatch;  // guarded by Mutex (bWatchedChanged too)
	TArray<FGalSimAnswer> Answers;  // worker thread only: the last answers (at most MaxAnswersKept)
	int32 AnswersGiven = 0;         // worker thread only
	static constexpr int32 MaxAnswersKept = 16;
	TArray<FString> ActivityNames;  // worker thread only: read once
	TArray<FName> ActivityIds;
	TArray<FString> PlaceNames;
	TArray<FName> PlaceIds;
	TArray<FGalSimProposal> Catalogue; // worker thread only: read once
	TArray<uint32> ErrandCodes;        // worker thread only: read once, like Errands
	TArray<FGalSimErrand> Errands;
	FGalSimSnapshotPtr Latest;
	FString ErrorMessage;
	FString StopReason; // guarded by Mutex

	// Worker thread only.
	TMap<uint32, FName> ActivityLabels;
	TMap<uint32, FName> PlaceLabels;
	TMap<uint32, FName> WorkLabels;
	TMap<uint32, TArray<FName>> TaskLabelCache; // by work type: the identifiers of its tasks
	TMap<uint32, FString> Names;
	TArray<FName> SiteNames;  // by site code, read once after the founding
	TArray<FName> SkillNames; // by skill code
	TArray<FGalSimCrop> Crops; // by crop code
	TArray<FVector> SitePoints; // work point of each site code (cm, Unreal frame)
	TArray<bool> SiteHasPoint;
	// What each day began with (GalSimDayShow.h): the end of the last day published (EndOfDay) and the dawn given to
	// the snapshots of the day published now (DawnOfDay, the same for every snapshot of that day). Worker thread only.
	FGalSimDawn EndOfDay;
	FGalSimDawn DawnOfDay;
	void KeepDawn(FGalSimSnapshot& Snapshot);
};
