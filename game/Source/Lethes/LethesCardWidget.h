// The decision cards of El comun in Unreal (ADR 0099, decision 0098; interfaz-decidir.md 4, Xoan's
// docs/arte/tarjetas-unreal.md): the open card on the right (title, the time stopped or running, its step in the
// queue, the situation, the chips, 2-4 buttons with a verb and what each brings, «lo que harán», «Si no decides» and
// «¿Por qué?» folded, which opens the long text of today), the cards that wait as tabs at its left edge and «Lo que
// toca» under the bar, with «Cómo» lighting the card it opens. A UUserWidget whose tree is built in C++.
//
// Every word is the core's (FGalSimSnapshot::Cards, galsim_game_card_text): here only the fixed labels of
// game/Datos/interfaz.json. A button is UGalSimSubsystem::ChooseCard (galsim_game_choose): the command of each
// button is the core's, never written here. While a card stops the time the clock waits (UGalSimSubsystem).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "GalSimTypes.h"

#include "LethesCardWidget.generated.h"

class ALethesHud;
class UCanvasPanel;
class UCanvasPanelSlot;
class UGalSimSubsystem;
class UVerticalBox;
class UWidget;

UCLASS()
class LETHES_API ULethesCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetHud(ALethesHud* InHud) { Hud = InHud; }

	// Every frame in El comun (ALethesHud::Tick): rebuilds only when the snapshot or what is open here changes.
	// bLeftPanel: a panel of the gestor is open on the left, where «Lo que toca» goes (it waits under it).
	void Refresh(UGalSimSubsystem& Sim, const FGalSimSnapshotPtr& Snapshot, double Now, bool bLeftPanel, bool bRightTaken);

	// Shows the card of that source (and subject, if not 0) if it is on the queue; for a proposal without its own card
	// yet, the card of tomorrow's assembly that opens them. False if there is none (then the old way).
	bool OpenSource(EGalSimCardSource Source, int32 Subject = 0);
	bool HasCards() const;

	// The house whose hut the open card places (its stakes are lit on the ground), 0 none.
	int32 SiteHouse() const;

	// The cursor is on a card, a tab or «Lo que toca»: not on the ground.
	bool IsOver() const;

	// A step of primera.ps1 -Recorrido, as if pressed: porque, como, siguiente (the next of the queue), the number of a
	// button, insistir:<n> or sobre:<n> (the cursor on it: its probe).
	void TourStep(const FString& What);

protected:
	virtual void NativeOnInitialized() override;

private:
	const FGalSimCard* ShownCard() const;
	void Select(int64 Key);
	void Press(const FGalSimCard& Card, int32 Index, bool bInsist = false);
	void FollowSteps(const FGalSimSnapshotPtr& Before); // a step (P1816) opens where its proposal was, and back
	void ShowHow(int64 Card); // «Cómo»: opens it with the halo
	void Rebuild();
	void BuildCard(const FGalSimCard& Card, int32 Position);
	void BuildChips(const FGalSimCard& Card, int32 Option); // the card's own (-1) or the probe of an option (P1804)
	void BuildQueue(const FGalSimCard& Card);
	void BuildTodo();
	UWidget* MakeInsist(const FGalSimCard& Card, int32 Index);
	UWidget* MakeOption(const FGalSimCard& Card, int32 Index, float Width, int32 Count);

	UPROPERTY()
	TObjectPtr<ALethesHud> Hud;
	UPROPERTY()
	TObjectPtr<UGalSimSubsystem> Sim;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> Root;
	UPROPERTY()
	TObjectPtr<UWidget> CardPanel;  // the size box of the open card
	UPROPERTY()
	TObjectPtr<UVerticalBox> CardBody;
	UPROPERTY()
	TObjectPtr<UWidget> CardFrame;  // its border: the frame that asks or the one that only tells
	UPROPERTY()
	TObjectPtr<UVerticalBox> QueueBox; // the tabs at its left edge
	UPROPERTY()
	TObjectPtr<UWidget> TodoPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> TodoBody;
	UPROPERTY()
	TObjectPtr<UWidget> Halo;       // «Cómo»: around the buttons of the card it opened

	UPROPERTY()
	TObjectPtr<UVerticalBox> ChipRow; // rebuilt alone when the cursor goes to another option
	UPROPERTY()
	TArray<TObjectPtr<UWidget>> OptionButtons; // by option, of the open card

	FGalSimSnapshotPtr Shown;
	int32 ChipsOf = -1;      // the option whose probe the chips show, -1 the card's
	int32 TourOver = -1;     // sobre:<n>
	int64 StepFrom = 0;      // the card whose option opened a step: «Volver» comes back to it
	int64 Selected = 0;      // the card chosen in the tabs; 0 or gone: the first of the queue
	int64 WhyOpenFor = 0;    // the card whose «¿Por qué?» is open (folded again on another card)
	int64 HaloFor = 0;       // the card «Cómo» lit, until a button of it is pressed or HaloSeconds pass
	double HaloSince = -1.0;
	double LastNow = 0.0;
	bool bDirty = true;
	EGalSimCardSource TourRest = EGalSimCardSource::None; // the tests: tarjeta:resto
	int64 TourRestKey = 0;
	bool bLeftShown = false;
	bool bRightShown = false; // a sheet (a person, a hut, a site) has the place of the card
};
