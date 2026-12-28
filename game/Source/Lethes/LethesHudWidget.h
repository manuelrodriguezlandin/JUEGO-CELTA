// The interface of the gestor (U2-U3; menus.md 4, demo-unreal.md 5.4; Xoan's plate docs/capturas/interfaz/
// kit-gestor.jpg): the bar at the top (season and date, larder, people, "Te escuchan", assembly, prestige and the
// speeds), the warnings (a click takes the camera to their place), the buttons at the bottom, the sheet of what
// is selected (person, house, hut or work, herd), the panels of the castro (houses, larder, herd, skills, works),
// the assembly (propose and probe), the zones (with a line for any order of the text) and the chronicle, and
// the short menu of the right button. A UUserWidget whose tree is built in C++ (no Blueprint: ADR 0045).
//
// Every sentence is a line of the text, from the snapshot of the day (the report, the warnings, the sheets and
// panels of galsim_game_sheet, the answers of the commands); here they are only placed, split where the text
// itself separates them (" · ", "Despensa: ...") and given the kit's look. The orders are the text's commands
// (UGalSimSubsystem::SendCommand) and their answer is the text's.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"

#include "GalSimTypes.h"
#include "LethesChronicle.h"

#include "LethesHudWidget.generated.h"

class ALethesHud;
class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UEditableTextBox;
class UWrapBox;
class UHorizontalBox;
class UImage;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class ULethesButton;
class UGalSimSubsystem;

UCLASS()
class LETHES_API ULethesHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetHud(ALethesHud* InHud) { Hud = InHud; }

	// Every frame (ALethesHud::Tick): rebuilds only what changed in the snapshot (a new day, a new answer, a
	// sheet that came) and the speeds.
	void Refresh(UGalSimSubsystem& Sim, const FGalSimSnapshotPtr& Snapshot, double Now);

	// The sheet on the right: a person, a house (household id), a work or a house's herd. Sheet NAME_None closes.
	void ShowSheet(EGalSimSheet Kind, int32 Id);
	void CloseSheet();
	void OpenAt(FName InPanel, FName InTab); // the panel open (not closed if it was) on that tab
	void AskRole() { bGivingRole = true; bFooterChanged = true; } // -Recorrido papel
	void AskErrand() { bAskingErrand = true; bFooterChanged = true; } // the tests (primera.ps1 -Recorrido encargar)
	bool HasSheet() const { return SheetKind != ESheetShown::None; }
	int32 SheetPerson() const { return SheetKind == ESheetShown::Person ? SheetId : 0; }
	// The thefts not known yet, and what to do about them («acusar», «ver-ganado», «preguntar», «dejarlo», «ir-a-por»):
	// a theft, what to do and to whom, with the numbers the text gives.
	void AddThefts(UVerticalBox& Box, const TArray<FString>& Lines, const FGalSimSnapshot& Snapshot);
	FString PickedTheft;     // its number; empty: nothing being chosen
	FName PickedVerb;
	FString PickedNeighbour;
	TArray<FString> TheftSaid; // what was answered today to a theft
	int32 TheftSaidDay = -1;
	void Say(const FString& Words); // a line of the interface where the answers go

	// The panels on the left: "castro", "asamblea", "zonas", "cronica"; the same again or NAME_None closes.
	void TogglePanel(FName Panel);
	void ClosePanels();
	FName OpenPanel() const { return Panel; }
	bool IsOverPanel() const; // the cursor is on the left panel, not on the ground

	// A tab of the open panel by its name (the click of its button), and a command as if typed in the zones panel.
	void ShowTab(FName Name);
	void PickTheft(const FString& Theft, FName Verb, const FString& Neighbour); // in the tab of the thefts
	void RunCommand(const FString& Command) { Send(Command); }

	// The tour of the PC (tareas-pc.md 3.41): the Cronica's filter (0 todo, 1 mi casa, 2 el castro, 3 vecinos), and
	// «Ir alli» or unfolding the Index-th entry in view.
	void ChronicleForTest(FName What, int32 Index);

	// The short menu of the right button on a person (menus.md 4.2): sheet, follow with the camera, "Llevar" and
	// "Que se sabe" (off until U4 and the codex). At the cursor.
	void ShowPersonMenu(int32 PersonId);
	void ShowGameMenu(); // save and load
	void HideMenu();
	bool HasMenu() const;

	// The command line of the zones panel has the keyboard: the keys of the gestor must not act.
	bool IsTyping() const;

	// Opens the zones panel with a command begun ("encargo 59 "), for the player to finish.
	void BeginCommand(const FString& Begun);

	// What the worker must read each day for this interface (the sheet and panel open, the assembly).
	TArray<FGalSimSheetKey> WatchedSheets() const;

	// A sheet asked by a click (ALethesHud): the time until it shows is measured (U2 criterion 5, <= 0.2 s).
	void MarkAsked(double Now) { AskedAt = Now; }

protected:
	virtual void NativeOnInitialized() override;

private:
	enum class ESheetShown : uint8
	{
		None,
		Person,
		House,
		Work,
		Herd,
	};

	struct FShownWarning
	{
		FString Date;
		FString Text;
		int32 Day = 0;
		int32 Cause = 0;  // GALSIM_WARNING_...; 0 a line of the news
		int32 Who = 0;
		bool bAsks = false; // asks for something (the assembly's eve, a theft): it stays until clicked
		int32 Number = 0;
	};

	void BuildTopBar(UCanvasPanel& Root);
	void BuildBottom(UCanvasPanel& Root);
	// A panel of cristal with its blur behind: a header, a body that scrolls and a footer. Returns the outer widget.
	UWidget* MakePanel(UCanvasPanel& Root, bool bRight, float Width, float MaxHeight, UVerticalBox*& OutHeader,
		UVerticalBox*& OutBody, UVerticalBox*& OutFooter);
	void BuildPanelHeader();
	void AddSheetButtons(UWrapBox& Row, const FGalSimSnapshot& Snapshot);
	void UpdateTopBar(UGalSimSubsystem& Sim, const FGalSimSnapshot& Snapshot);
	void UpdateSpeeds(UGalSimSubsystem& Sim);
	void TakeWarnings(const FGalSimSnapshot& Snapshot);
	void UpdateWarnings(int32 Today);
	void TakeAnswers(const FGalSimSnapshot& Snapshot, double Now);
	void UpdateSheet(const FGalSimSnapshot& Snapshot, double Now);
	void AddErrands(UWrapBox& Row, const FGalSimSnapshot& Snapshot);
	void AddRoles(UWrapBox& Row);
	void UpdatePanel(const FGalSimSnapshot& Snapshot);
	const FGalSimSheet* FindSheet(const FGalSimSnapshot& Snapshot, EGalSimSheet Kind, int32 Id) const;
	void AddLines(UVerticalBox& Box, const TArray<FString>& Lines, int32 From, bool bOnPaper = false);
	void AddLarderTable(UVerticalBox& Box, const TArray<FString>& Lines);
	// The assembly as the text writes it, with a button for each goal of the year; what the catalogue below repeats with
	// its own buttons (the proposals) and the lines that say what to type are left out.
	void AddAssembly(UVerticalBox& Box, const TArray<FString>& Lines, const FGalSimSnapshot& Snapshot);
	void AddProposals(UVerticalBox& Box, const FGalSimSnapshot& Snapshot);
	void AddAnswer(UVerticalBox& Box);
	void AddTabs(UVerticalBox& Box, const TArray<FName>& Tabs);
	void Send(const FString& Command);
	FString PersonName(int32 Id) const;
	int32 HouseOfPerson(int32 Id) const;
	// «Mi casa» of the Cronica: the house of the person led (Una vida, «llevar») or, leading nobody, of the one the
	// camera follows; 0 none.
	int32 ChronicleMyPerson() const;

	UFUNCTION()
	void OnCommandCommitted(const FText& Text, ETextCommit::Type How);

	UPROPERTY()
	TObjectPtr<ALethesHud> Hud;

	// The bar.
	UPROPERTY()
	TObjectPtr<UTextBlock> SeasonText;
	UPROPERTY()
	TObjectPtr<UTextBlock> DateText;
	UPROPERTY()
	TObjectPtr<UImage> LarderLight;
	UPROPERTY()
	TObjectPtr<UTextBlock> LarderText;
	UPROPERTY()
	TObjectPtr<UTextBlock> PeopleText;
	UPROPERTY()
	TObjectPtr<UTextBlock> TrustText;
	UPROPERTY()
	TObjectPtr<UTextBlock> RankText;
	UPROPERTY()
	TObjectPtr<UTextBlock> NextRankText;
	UPROPERTY()
	TObjectPtr<UTextBlock> AssemblyText;
	UPROPERTY()
	TObjectPtr<UTextBlock> PrestigeText;
	UPROPERTY()
	TArray<TObjectPtr<ULethesButton>> SpeedButtons; // pause, x1, x2, x3, until the next warning

	// The warnings, the bottom row, the answer of the last command.
	UPROPERTY()
	TObjectPtr<UVerticalBox> WarningsBox;
	UPROPERTY()
	TArray<TObjectPtr<ULethesButton>> BottomRow;
	UPROPERTY()
	TObjectPtr<UWidget> AnswerPanel;
	UPROPERTY()
	TObjectPtr<UTextBlock> AnswerText;

	// The sheet (right) and the panel (left).
	UPROPERTY()
	TObjectPtr<UGalSimSubsystem> Sim;
	UPROPERTY()
	TObjectPtr<UWidget> SheetPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetHeader;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetBody;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetFooter;
	UPROPERTY()
	TObjectPtr<UWidget> LeftPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> LeftHeader;
	UPROPERTY()
	TObjectPtr<UVerticalBox> LeftBody;
	UPROPERTY()
	TObjectPtr<UVerticalBox> LeftFooter;
	UPROPERTY()
	TObjectPtr<UWidget> CommandRow;
	UPROPERTY()
	TObjectPtr<UEditableTextBox> CommandBox;
	UPROPERTY()
	TObjectPtr<UWidget> MenuPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> MenuBody;
	UPROPERTY()
	TObjectPtr<UCanvasPanelSlot> MenuSlot;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	FGalSimSnapshotPtr Shown;
	int32 ShownReport = -1;
	EGalSimSpeed ShownSpeed = EGalSimSpeed::Paused;
	bool bSpeedsShown = false;
	bool bShownHeld = false; // the clock waits for a stop of the day (UGalSimSubsystem::IsHeld): the pause is lit too
	TArray<FShownWarning> Warnings;
	int32 WarningsMade = 0;
	int32 WarningsDay = -1;
	FLethesChronicle Chronicle; // the news seen, kept from report to report (the "Cronica" panel, decision 0102)
	ELethesChronicleFilter ChronicleFilter = ELethesChronicleFilter::All;
	FLethesChronicleView ChronicleView();
	int32 AnswerSeen = 0;
	FGalSimAnswer LastAnswer;
	double AnswerUntil = 0.0;

	ESheetShown SheetKind = ESheetShown::None;
	int32 SheetId = 0;
	static constexpr int32 GameMenu = -1; // MenuPerson when the menu is the game's
	int32 ShownGame = 0;
	bool bGivingRole = false;    // the buttons of the sheet are her part if they come to steal
	bool bAskingErrand = false;  // the buttons of the sheet are what to ask her
	bool bFooterChanged = false; // the same text with other buttons
	int32 ErrandDays = 3;
	TArray<FString> SheetShownLines; // what the sheet shows now, to rebuild only on change
	double AskedAt = -1.0;
	int32 SheetsMeasured = 0;
	double SheetWorstMs = 0.0;

	FName Panel;
	FName Tab;
	TArray<FString> PanelShownLines;
	int32 PanelShownAnswer = -1;
	int32 PanelShownDay = -1;
	int32 MenuPerson = 0;
};
