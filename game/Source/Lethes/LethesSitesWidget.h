// Choosing the site of each hut (colocar, U3b; construccion.md 5.8): the card of the houses on the left (the text's own
// lines: who wants what and what each has got), the word of each marked site over its stake with one icon, and the
// sheet of the site under the cursor. ALethesHud opens it, says which site is under the cursor and sends the order
// of a click ("sitio <house> <site>"); nothing here judges a site.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "GalSimTypes.h"

#include "LethesSitesWidget.generated.h"

class ALethesHud;
class ALethesSites;
class UCanvasPanel;
class UCanvasPanelSlot;
class UVerticalBox;
class UWidget;

UCLASS()
class LETHES_API ULethesSitesWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetHud(ALethesHud* InHud) { Hud = InHud; }

	// Each frame while it is open: the card (made again only when it changes), the words over the stakes and the sheet.
	// bWordsOnly: a decision card (ADR 0099) places this hut, so only the words over the stakes are shown.
	void ShowWordsOnly(bool bWordsOnly);
	void Refresh(const FGalSimSnapshotPtr& Snapshot, int32 House, int32 HoverSite, const ALethesSites& Sites);

protected:
	virtual void NativeOnInitialized() override;

private:
	void BuildCard(const FGalSimSnapshot& Snapshot, int32 House);
	void AddSheetLine(const FString& Line, bool bHead);
	void BuildWords(const FGalSimSnapshot& Snapshot, int32 House);

	struct FWord
	{
		int32 Site = 0;
		TObjectPtr<UWidget> Widget;
		TObjectPtr<UCanvasPanelSlot> Where;
	};

	UPROPERTY()
	TObjectPtr<ALethesHud> Hud;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> Root;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> WordsLayer;
	UPROPERTY()
	TObjectPtr<UWidget> CardPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> CardBody;
	UPROPERTY()
	TObjectPtr<UWidget> SheetPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetBody;

	TArray<FWord> Words;           // the widgets live in WordsLayer
	TMap<int32, FString> Names;    // of each house, from the card
	FGalSimSnapshotPtr Shown;
	int32 ShownHouse = -1;
	int32 ShownSheet = -1;
	bool bOnlyWords = false;
};
