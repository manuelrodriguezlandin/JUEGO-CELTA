// The simulation in Unreal (ADR 0045): one per game instance. It owns the worker
// thread that runs the galsim core (FGalSimWorker), keeps the clock of the game
// time (SecondsPerDay x Speed) and hands Blueprint and C++ the last simulated
// day. The core advances whole days; within the day the clock is this
// subsystem's (GetDayFraction, GetCurrentSlot), as c_api.h asks.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"

#include "GalSimTypes.h"

#include "GalSimSubsystem.generated.h"

class FGalSimWorker;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGalSimDayAdvanced, int32, DaysElapsed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGalSimStopped, int32, DaysElapsed);

UCLASS()
class GALSIMRUNTIME_API UGalSimSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	// USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }
	virtual UWorld* GetTickableGameObjectWorld() const override;

	// Creates the founding of Castrolandin (300 BCE, 70 people, 28 leave) on the
	// worker thread. The first day appears a second or so later (HasSnapshot).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	bool StartFounding(int32 Seed = 42);

	// Block 5: the same founding in Una vida (galsim_texto --modo vida). The clock does
	// not move the days: the player's commands do, slot by slot (SendCommand "elegir 2",
	// "seguir", "dormir"...), and GetLife says what to paint after each one.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	bool StartLife(int32 Seed = 42);

	UFUNCTION(BlueprintPure, Category = "GalSim")
	bool IsLife() const { return bLifeMode || bLed; } // the day is lived slot by slot in a person

	// The same in El comun: a person taken with «llevar», until «soltar» (U4 criterion 1).
	UFUNCTION(BlueprintPure, Category = "GalSim")
	bool IsLedInCommon() const { return bLed; }

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	void StopSimulation();

	UFUNCTION(BlueprintPure, Category = "GalSim")
	bool IsRunning() const;

	UFUNCTION(BlueprintPure, Category = "GalSim")
	bool HasSnapshot() const { return Snapshot.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "GalSim")
	FString GetLastError() const { return LastError; }

	// Where the core reads data/*.json: -GalSimData=<dir> on the command line,
	// else Binaries/<Platform>/GalSimData, else ../data from the project.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	FString GetDataDirectory() const { return DataDirectory; }

	// Real seconds of one game day at speed 1 (x1: 120 s, P1318).
	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	float SecondsPerDay = 120.0f;

	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	float Speed = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	bool bPaused = false;

	// The clock waits for the core when it is this many days behind.
	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	int32 MaxDaysAhead = 30;

	// The speeds of the gestor (U2 criterion 7, P191, P1318): pause, x1 (a day in SecondsPerDayBySpeed[0], 120 s),
	// x2 (15 s), x3 (3 s) and "until the next warning": the worker steps day after day as fast as the core goes
	// until a day brings a warning of the text (TextGame::warnings, the one definition of what stops
	// "seguir hasta aviso"), the eve of an assembly or a theft to answer, or UntilWarningMaxDays pass; then
	// the clock pauses and OnStoppedAtWarning says so. Meanwhile only the sun moves (P1036). The worker does
	// the stepping: the game thread never calls the core (ADR 0041). In Una vida it does nothing (her commands
	// move the time).
	UFUNCTION(BlueprintCallable, Category = "GalSim|Clock")
	void SetSpeedMode(EGalSimSpeed Mode);

	// Tests only (primera.ps1 -Recorrido dias:60): that many days as fast as the worker goes, whatever they bring.
	void SkipDays(int32 Days);
	// Tests only (primera.ps1 -Recorrido momento:0.6): the clock at that share of the day shown (0..1), forward or back.
	void JumpInDayForTest(float Fraction);

	UFUNCTION(BlueprintPure, Category = "GalSim|Clock")
	EGalSimSpeed GetSpeedMode() const { return SpeedMode; }

	// Space (menus.md 12): pause, or back to the speed before the pause.
	UFUNCTION(BlueprintCallable, Category = "GalSim|Clock")
	void TogglePause();

	// Real seconds of a day at x1, x2 and x3 (P1318, provisional until the demo: 120, 15 and 3; set in Initialize).
	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	TArray<float> SecondsPerDayBySpeed;

	// The night that closes each day (P1318): these seconds of the x1 day (15 of 120); the same share of the
	// day at x2 and x3. The three slots share the rest by their minutes of the month (GalSimClock.h).
	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	float NightSecondsAtNormal = 15.0f;

	// "Until the next warning": how long the sun takes over a day, and the most days without a warning.
	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	float UntilWarningSecondsPerDay = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "GalSim|Clock")
	int32 UntilWarningMaxDays = 365;

	// Broadcast on the game thread when "until the next warning" stops (the clock is then paused); the
	// warnings are those of the snapshot (GetWarnings), and GetStopReason says which stop it was.
	UPROPERTY(BlueprintAssignable, Category = "GalSim|Clock")
	FGalSimStopped OnStoppedAtWarning;

	UFUNCTION(BlueprintPure, Category = "GalSim|Clock")
	FString GetStopReason() const { return StopReason; }

	UFUNCTION(BlueprintPure, Category = "GalSim")
	FGalSimDate GetDate() const;

	// 0..1 within the day shown (1, its end, while the next day is on its way from the core).
	UFUNCTION(BlueprintPure, Category = "GalSim")
	float GetDayFraction() const;

	// How far into the phase shown (0..1), also in the pause and while a stop holds the clock; 0.5 in Una vida and in
	// "until the next warning" (FLethesDayShow: what of the day's change is seen now).
	float GetPhaseShare() const;

	// Agenda slot shown now: 0 morning, 1 afternoon, 2 evening by the hearth (also at night: the evening's
	// agenda is the last of the day).
	UFUNCTION(BlueprintPure, Category = "GalSim")
	int32 GetCurrentSlot() const;

	// The night of the clock (P1318): the sun down, the people inside.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	bool IsNight() const;

	// Share of the day that is night (0..0.5), for the sun.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	float GetNightShare() const;

	// The phase shown (0-2 the slot, 3 the night) and the real seconds, at the speed of now, since it began
	// and until it ends. False before the first day, in the pause, in "until the next warning" (only the sun
	// moves) and in Una vida.
	bool GetPhaseWindow(int32& OutPhase, double& OutSecondsIn, double& OutSecondsLeft) const;

	// The weather of the day shown (bTomorrow: of the next day); a calm dry day before the first.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	FGalSimWeather GetWeather(bool bTomorrow = false) const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimPerson> GetPeople() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimWork> GetWorks() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	bool GetPerson(int32 Id, FGalSimPerson& OutPerson) const;

	// Block 1 of the demo (demo-unreal.md 5.1): the castro's stores, its houses and the mountain.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	FGalSimCastro GetCastro() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimHouse> GetHouses() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimMountainNode> GetMountain() const;

	// Identifiers of the site codes (data/zonas.json) and the skill codes (data/habilidades.json).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FName> GetSiteLabels() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FName> GetSkillLabels() const;

	// Block 3 (ADR 0045, P1034): the report of the last day and its warnings, as galsim_texto writes them.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	FGalSimReport GetReport() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimWarning> GetWarnings() const;

	// Block 4 (El comun): prestige and rank, the larder's lights and the assembly's catalogue.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	FGalSimCommand GetCommand() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimLarderHouse> GetLarder() const;

	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimProposal> GetProposals() const;

	// Sends a command of galsim_texto ("proponer racion b", "zona caza bosque",
	// "encargo 7 cazar bosque 3", "mandar 7"...) to the worker. The text checks
	// it and answers; the answer comes in the next snapshot (GetAnswers). Commands
	// that move the time ("dia", "seguir") are refused: the clock steps the days
	// (in Una vida only the days at a time: "seguir" and "dormir" are hers).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	void SendCommand(const FString& Command);

	// The last answers of the text (by FGalSimAnswer::Number, the newest last).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	TArray<FGalSimAnswer> GetAnswers() const;

	// U2-U3: the sheets and panels each snapshot carries from now on, as the text writes them (galsim_game_sheet).
	// A change is published at once on the same day (the sheet of a click, U2 criterion 5); then every day.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	void WatchSheets(const TArray<FGalSimSheetKey>& Keys);

	// Despensa v2, D5: the larder by states, categories and charts every snapshot carries while the
	// panel is open (bOn), with the charts of one house and the unit of the charts; a change is published at once.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	void WatchLarder(const FGalSimLarderWatch& Watch);

	// The larder of the snapshot shown (bValid false while not watched, before its first day or in Una vida).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	FGalSimLarderView GetLarderView() const;

	// Colocar (P1480): the houses with a hut to place on the day shown and every solar for each (empty
	// the other days). Choosing is SendCommand("sitio <house> <site>").
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	FGalSimSitesView GetSites() const;

	// ADR 0099: the decision cards of the day shown (the queue in the core's order, the open one first) and «Lo que
	// toca», with the text's words. Empty in Una vida.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	FGalSimCardsView GetCards() const;

	// Chooses option Option (0-based) of the card Key: the worker runs it with galsim_game_choose, the core's own
	// command for that button (the same path as SendCommand); the answer comes in GetAnswers and the queue changes in
	// the next snapshot. A key no longer on the queue, a grey button or a refused command do nothing and say why.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	void ChooseCard(int64 Key, int32 Option, bool bInsist = false);

	// A card of the day shown stops the time (0078, ADR 0099): the clock waits, whatever the speed, until it is
	// decided. Never in Una vida, nor with -LethesSinParar (primera.ps1 -Recorrido and the measures run alone).
	UFUNCTION(BlueprintPure, Category = "GalSim|Clock")
	// The day plays until the moment of its stop (GalSimClock::CardHold): the cards of the huts hold it when the group is
	// on the croa, those of tonight's theft at the end of the day, the others at once. Without a card, a theft the text
	// stops «dia» for (GalSimClock::WarningStops) pauses the clock at the end of its day, as «hasta el proximo aviso»
	// does (OnStoppedAtWarning, GetStopReason), until a speed is chosen again.
	bool IsHeldByCard() const { return bHeldByCard; }
	// The clock waits now for a stop of the day: a card, or the theft it paused for.
	bool IsHeld() const { return bHeldByCard || bHeldByWarning; }

	// The sheet of the snapshot shown; false while it has not come yet (or it is not watched).
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	bool GetSheet(EGalSimSheet Kind, int32 Id, FGalSimSheet& OutSheet) const;

	// Block 5: Una vida (bActive false in El comun): who she is, her slot, the view
	// part by part, who came up and the wheel of answers, the chats of today.
	UFUNCTION(BlueprintCallable, Category = "GalSim")
	FGalSimLife GetLife() const;

	// Cost of the last day in the core and of reading it, in milliseconds.
	UFUNCTION(BlueprintPure, Category = "GalSim")
	float GetLastStepMilliseconds() const;

	UFUNCTION(BlueprintPure, Category = "GalSim")
	float GetLastReadMilliseconds() const;

	// Broadcast on the game thread when a new day is visible.
	UPROPERTY(BlueprintAssignable, Category = "GalSim")
	FGalSimDayAdvanced OnDayAdvanced;

	// C++: the day shown, without copies (game thread; null before the first).
	FGalSimSnapshotPtr GetSnapshot() const { return Snapshot; }

private:
	FString ResolveDataDirectory() const;
	bool Start(int32 Seed, bool bLife);
	int64 DaysPending() const;

	FGalSimWorker* Worker = nullptr; // owned; raw so that UHT never sees the private type
	FGalSimSnapshotPtr Snapshot;
	double Accumulator = 0.0; // seconds into the day shown
	FString LastError;
	FString DataDirectory;
	bool bInitialized = false;
	bool bLifeMode = false;
	bool bLed = false;
	bool bHeldByCard = false;    // ADR 0099: the clock waits at the moment of a card of the day shown (UpdateHold, Tick)
	bool bHeldByWarning = false; // it paused at the end of the day for a theft without a card
	bool bHoldIsWarning = false; // the hold of the day shown is a theft's, not a card's
	double HoldShare = -1.0;     // where in the day the clock waits (share of the day); below 0, nowhere
	double HoldCame = -1.0;      // where the clock was when the stops of this day came
	int32 HoldDay = -1;
	int64 DaysShown = 0;         // the days the worker had done when the snapshot shown was taken
	int32 ReleasedStopDay = -1;  // the day whose theft the player went on from
	FString HoldReason;
	void UpdateHold();
	double CroaShare() const;
	bool bCardsRunAlone = false; // -LethesSinParar
	EGalSimSpeed SpeedMode = EGalSimSpeed::Normal;
	EGalSimSpeed SpeedBeforePause = EGalSimSpeed::Normal;
	int32 StopsSeen = 0;
	FString StopReason;
	TArray<FGalSimSheetKey> WatchedSheets; // given again to a new worker (StartLife after StartFounding)
	FGalSimLarderWatch WatchedLarder;      // the same
};
