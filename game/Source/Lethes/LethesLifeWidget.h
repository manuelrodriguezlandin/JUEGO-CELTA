// The interface of Una vida (U4 ahead, block 5 of ADR 0045; menus.md 5 and 20.6-20.7; Xoan's plate
// docs/capturas/interfaz/kit-una-vida.jpg): the line of the slot at the top (the text's view: the slot, the day,
// who she is and what is expected of her), "Quien eres" while choosing, the subtitle of who comes up with the
// answers of the wheel of the text (responder <n> <answer>), the night (dormir, dormir-aqui, velar) and the wheel
// of seven sectors (Q) with its pickers: who to talk to, what else to do, where to go. A UUserWidget built in C++.
//
// In Una vida the time moves with her commands (SendCommand), not with the clock: nothing here slows the time
// (the wheel's "a la cuarta parte" of P194 waits for the person on foot of U4). Every sentence is the text's
// (FGalSimLife); the names of the pickers are the data's (the people's names, the agenda's activities and places
// in the text's words, GALSIM_AGENDA_LABEL_..._NAME).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "Types/SlateEnums.h"

#include "GalSimTypes.h"
#include "LethesUi.h"

#include "LethesLifeWidget.generated.h"

class ALethesHud;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UEditableTextBox;
class UVerticalBox;
class UWidget;
class UGalSimSubsystem;

UCLASS()
class LETHES_API ULethesLifeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetHud(ALethesHud* InHud) { Hud = InHud; }

	// Every frame in Una vida (ALethesHud::Tick): rebuilds what changed (a new view, an answer).
	void Refresh(UGalSimSubsystem& Sim, const FGalSimSnapshotPtr& Snapshot, double Now);

	// Q: the wheel opens or closes (menus.md 20.7).
	void ToggleWheel();

	// Enter: the line for any other order of the text (rutina, pedir, mesa...).
	void ToggleTyping();
	bool IsTyping() const { return bTyping; }

	TFunction<void()> OpenMap; // "Ir a..." of the wheel (ALethesHud)

	bool IsWheelOpen() const { return bWheelOpen; }

	// E (P52): the wheel open on that person, with what can be said to her.
	void TalkTo(int32 PersonId);

	// The small point in the middle and, looking at somebody, her name and kinship (P53) with the word of the key.
	void ShowLookedAt(bool bPoint, const FString& Words);

	// F and 1-3 (ALethesHud): follow the task; the answer n of who came up.
	void Follow();
	void Answer(int32 Number);

	// In El comun she can be left (Tab, or "Subir" of the wheel): «soltar». Leave puts this screen away.
	bool CanGoUp() const;
	void Leave();

	// The card of a theft whose party she leads (P1100) is open: the mouse is for its buttons.
	bool IsStopOpen() const { return bStopOpen; }
	void SayStop(const FString& Command); // a button of the card

	// R: the thefts of her house, when she heads it (P1449): what is known of each and what to do about it.
	void ToggleThefts();
	bool IsTheftsOpen() const { return bTheftsOpen; }
	void PickTheft(const LethesUi::FTheftPick& Pick);

	// I: "Tu" (menus.md 20.5): how she is, what she knows, her house (EGalSimSheet::Me, Known, Home).
	void ToggleYou();
	bool IsYouOpen() const { return bYouOpen; }
	EGalSimSheet YouSheet() const { return YouTab; }
	void ShowYou(EGalSimSheet Tab);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UFUNCTION()
	void OnCommandCommitted(const FText& Text, ETextCommit::Type How);

	UPROPERTY()
	TObjectPtr<UEditableTextBox> CommandBox;
	UPROPERTY()
	TObjectPtr<UWidget> CommandPanel;
	bool bTyping = false;

	void Send(const FString& Command);
	void Rebuild(const FGalSimSnapshot& Snapshot);
	void AddThefts(const FGalSimSnapshot& Snapshot);
	void RebuildYou(const FGalSimSnapshot& Snapshot);
	UWidget* FaceOf(int32 PersonId, float Size) const; // null if she is not in sight
	void BuildWheel();
	void ShowWheelHover(int32 Sector);
	int32 SectorAt(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) const;
	void DoSector(int32 Sector);
	void ShowPicker(FName What);
	void AddTalkTopics(int32 PersonId, const FString& Name);
	FString PersonName(int32 Id) const;

	UPROPERTY()
	TObjectPtr<UTextBlock> PointText;

	UPROPERTY()
	TObjectPtr<UTextBlock> LookedText;

	UPROPERTY()
	TObjectPtr<UTextBlock> LookedKeyText;

	FString LookedShown;
	bool bPointShown = false;
	bool bStopOpen = false;
	bool bTheftsOpen = false;
	bool bYouOpen = false;
	EGalSimSheet YouTab = EGalSimSheet::Me;
	TArray<FString> YouLines;
	LethesUi::FTheftPick TheftPick;
	TArray<FString> TheftLines; // as shown: another reading of «robos» rebuilds the card
	TArray<FString> StopSaid;
	int32 StopSaidView = -1;
	int32 StopView = -1; // the view whose card was put away
	int32 FirstDay = -1; // the first day lived: the keys are said

	UPROPERTY()
	TObjectPtr<ALethesHud> Hud;

	UPROPERTY()
	TObjectPtr<UGalSimSubsystem> Sim;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY()
	TObjectPtr<UVerticalBox> TopBox;     // the slot's line, what is expected, why the time stopped

	UPROPERTY()
	TObjectPtr<UVerticalBox> SceneBox;   // where she is, the dawn, how she is (the text's view)

	UPROPERTY()
	TObjectPtr<UWidget> BandPanel;       // the subtitle with its answers, the night, the cards

	UPROPERTY()
	TObjectPtr<UVerticalBox> BandBox;

	UPROPERTY()
	TObjectPtr<UWidget> AnswerPanel;

	UPROPERTY()
	TObjectPtr<UTextBlock> AnswerText;

	UPROPERTY()
	TObjectPtr<UWidget> WheelPanel;

	UPROPERTY()
	TArray<TObjectPtr<UImage>> SectorImages;

	UPROPERTY()
	TObjectPtr<UTextBlock> HubText;

	UPROPERTY()
	TObjectPtr<UWidget> YouPanel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> YouBody;

	UPROPERTY()
	TObjectPtr<UVerticalBox> YouFooter;

	UPROPERTY()
	TObjectPtr<UWidget> PickerPanel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> PickerBox;

	FGalSimSnapshotPtr Shown;
	int32 ShownView = -1;
	int32 ShownAnswered = 0; // of the chats of the day: an answered one leaves the band
	int32 ShownAnswer = 0;
	double AnswerUntil = 0.0;
	bool bWheelOpen = false;
	int32 HoverSector = -1;
	TArray<FString> AnswerCommands; // the commands of the answers in the band, by their number - 1
};
