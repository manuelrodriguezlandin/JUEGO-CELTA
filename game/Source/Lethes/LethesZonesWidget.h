// The words of the zones on the ground (U3b; docs/tareas-pc.md 3.30): the name of each site over it, and at the right
// what the text says of the one under the cursor or chosen, with a button for each thing that can be marked there, to
// take a zone away or to offer a field to a house. Every sentence is the text's; a button sends the text's command.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "GalSimTypes.h"

#include "LethesZonesWidget.generated.h"

class ULethesButton;
class UCanvasPanel;
class UCanvasPanelSlot;
class UTextBlock;
class UVerticalBox;
class UWidget;

UCLASS()
class LETHES_API ULethesZonesWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// What a button orders ("zona pasto la vega del rio").
	TFunction<void(const FString&)> Send;

	// An errand was asked: its card comes in the place of this sheet.
	TFunction<void()> Asks;

	// Each frame while the zones are on the ground; Site -1 none, bChosen with its buttons.
	void Refresh(const FGalSimSnapshotPtr& Snapshot, int32 Site, bool bChosen);

	// The cursor is on the sheet, not on the ground.
	bool IsOver() const;

	// Whom to offer a field: the zone (0 a field yet to mark), or -1 back to the sheet.
	void Offer(int32 Zone);

protected:
	virtual void NativeOnInitialized() override;

private:
	void BuildNames(const FGalSimSnapshot& Snapshot);
	void BuildSheet(const FGalSimSnapshot& Snapshot);
	void AddButton(const FString& Words, TFunction<void()> Do);

	struct FSiteName
	{
		int32 Site = 0;
		FVector WhereCm = FVector::ZeroVector;
		TObjectPtr<UWidget> Widget;
		TObjectPtr<UCanvasPanelSlot> Slot;
	};

	UPROPERTY()
	TObjectPtr<UCanvasPanel> Root;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> NamesLayer;
	UPROPERTY()
	TObjectPtr<UWidget> SheetPanel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetBody;
	UPROPERTY()
	TObjectPtr<UVerticalBox> SheetFooter;

	TArray<FSiteName> Names; // the widgets live in NamesLayer
	FGalSimSnapshotPtr Shown;
	int32 ShownSite = -2;
	bool bShownChosen = false;
	int32 Offering = -1;
	int32 ShownOffering = -1;
	int32 Days = 3; // of the errand to ask
	int32 ShownDays = 3;
	bool bBurning = false; // when to burn the mountain of the site
	bool bShownBurning = false;
};
