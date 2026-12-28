// The words of the zones on the ground. See LethesZonesWidget.h.
#include "LethesZonesWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"

#include "LethesUi.h"

using LethesUi::AddV;
using LethesUi::EFont;

namespace LethesZonesLayout
{
	constexpr float SheetWidth = 430.0f;
	constexpr float MaxHeight = 640.0f;
	constexpr float Top = 78.0f; // under the bar
	constexpr double NamesWithinCm = 150000.0;
	constexpr int32 Field = 0; // GALSIM_ZONE_FIELD

	FString Capital(const FString& Words)
	{
		return LethesUi::Upper(Words.Left(1)) + Words.Mid(1);
	}
}

using namespace LethesZonesLayout;

void ULethesZonesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree == nullptr)
	{
		return;
	}
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesZonas"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;
	NamesLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	NamesLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* LayerSlot = Root->AddChildToCanvas(NamesLayer);
	LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	LayerSlot->SetOffsets(FMargin(0.0f));
	UVerticalBox* Body = nullptr;
	UVerticalBox* Footer = nullptr;
	SheetPanel = LethesUi::GlassPanel(*WidgetTree, *Root, true, SheetWidth, MaxHeight, Top, Body, Footer);
	SheetPanel->SetVisibility(ESlateVisibility::Collapsed);
	SheetBody = Body;
	SheetFooter = Footer;
}

bool ULethesZonesWidget::IsOver() const
{
	return IsVisible() && bShownChosen && SheetPanel != nullptr && SheetPanel->IsHovered();
}

void ULethesZonesWidget::Offer(int32 Zone)
{
	Offering = Zone;
}

void ULethesZonesWidget::AddButton(const FString& Words, TFunction<void()> Do)
{
	ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), MoveTemp(Do));
	Button->SetLabel(*WidgetTree, Words, nullptr, 14.0f);
	AddV(*SheetFooter, Button, 4.0f);
}

void ULethesZonesWidget::BuildNames(const FGalSimSnapshot& Snapshot)
{
	NamesLayer->ClearChildren();
	Names.Reset();
	const FGalSimZonesView& View = Snapshot.Zones;
	for (int32 Site = 0; Site < View.SiteNames.Num(); ++Site)
	{
		if (!Snapshot.SiteHasWorkPoint.IsValidIndex(Site) || !Snapshot.SiteHasWorkPoint[Site])
		{
			continue;
		}
		// Its name and what is marked there, if anything.
		TArray<FString> Kinds;
		for (const FGalSimZone& Zone : View.Zones)
		{
			if (Zone.Site == Site && View.KindNames.IsValidIndex(Zone.Kind))
			{
				Kinds.AddUnique(View.KindNames[Zone.Kind]);
			}
		}
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("cristal_simple")));
		Border->SetPadding(FMargin(10.0f, 4.0f));
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(Column);
		AddV(*Column, LethesUi::Text(*WidgetTree, Capital(View.SiteNames[Site]), EFont::BodyMedium, 15.0f, Kinds.Num() > 0 ? TEXT("texto") : TEXT("texto_suave"), false));
		if (Kinds.Num() > 0)
		{
			AddV(*Column, LethesUi::Text(*WidgetTree, FString::Join(Kinds, TEXT(", ")), EFont::Body, 13.0f, TEXT("ocre"), false));
		}
		FSiteName& Name = Names.AddDefaulted_GetRef();
		Name.Site = Site;
		Name.WhereCm = Snapshot.SiteWorkPointsCm[Site];
		Name.Widget = Border;
		Name.Slot = LethesUi::Place(*NamesLayer, Border, FVector2D(0.0, 0.0), FVector2D(0.5, 1.0), FVector2D(-1000.0, -1000.0));
	}
}

void ULethesZonesWidget::BuildSheet(const FGalSimSnapshot& Snapshot)
{
	SheetBody->ClearChildren();
	SheetFooter->ClearChildren();
	const FGalSimZonesView& View = Snapshot.Zones;
	const int32 Site = ShownSite;
	TArray<FString> Lines;
	if (View.Sheets.IsValidIndex(Site))
	{
		View.Sheets[Site].ParseIntoArrayLines(Lines);
	}
	SheetPanel->SetVisibility(Lines.Num() == 0 ? ESlateVisibility::Collapsed : bShownChosen ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	if (Lines.Num() == 0)
	{
		return;
	}
	// "La vega del rio: 18 min, 3 ha; campo y pasto.": the name as the title and what follows under it.
	FString Name;
	FString Rest;
	if (Lines[0].Split(TEXT(": "), &Name, &Rest))
	{
		AddV(*SheetBody, LethesUi::Text(*WidgetTree, Name, EFont::Title, 18.0f, TEXT("ocre"), true, 60), 4.0f);
		Lines[0] = Capital(Rest);
	}
	for (const FString& Line : Lines)
	{
		AddV(*SheetBody, LethesUi::Text(*WidgetTree, Line, EFont::Body, 14.0f, TEXT("texto")), 5.0f);
	}
	if (!bShownChosen)
	{
		return;
	}
	const FString Where = View.SiteNames[Site];
	const auto Order = [this](const FString& Command)
	{
		Offering = -1;
		if (Send)
		{
			Send(Command);
		}
	};
	AddV(*SheetFooter, LethesUi::Band(*WidgetTree), 6.0f);
	if (Offering >= 0)
	{
		AddV(*SheetFooter, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("campo_para")), EFont::BodyMedium, 15.0f, TEXT("ocre")), 4.0f);
		for (int32 Index = 0; Index < View.Houses.Num(); ++Index)
		{
			const FString Command = Offering > 0 ? FString::Printf(TEXT("zona ofrecer %d %d"), Offering, View.Houses[Index])
				: FString::Printf(TEXT("zona %s %s %d"), *View.KindWords[Field], *Where, View.Houses[Index]);
			AddButton(Capital(View.HouseNames[Index]), [Order, Command]() { Order(Command); });
		}
		AddButton(LethesUi::LabelString(TEXT("volver")), [this]() { Offering = -1; });
		return;
	}
	bool bAny = false;
	for (int32 Kind = 0; Kind < View.KindNames.Num() && View.KindsOpen.IsValidIndex(Site); ++Kind)
	{
		if (((View.KindsOpen[Site] >> Kind) & 1) == 0)
		{
			continue;
		}
		if (!bAny)
		{
			bAny = true;
			AddV(*SheetFooter, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("marcar_aqui")), EFont::BodyMedium, 15.0f, TEXT("ocre")), 4.0f);
		}
		if (Kind == Field)
		{
			AddButton(View.KindNames[Kind], [this]() { Offering = 0; });
		}
		else
		{
			const FString Command = FString::Printf(TEXT("zona %s %s"), *View.KindWords[Kind], *Where);
			AddButton(View.KindNames[Kind], [Order, Command]() { Order(Command); });
		}
	}
	// The mountain (orders 720 and 722): burning asks when, as it cannot be undone; a covered path can be opened.
	const FString Label = Shown->SiteLabels.IsValidIndex(Site) ? Shown->SiteLabels[Site].ToString() : FString();
	const auto Has = [this, Site](EGalSimNode Kind, int32 FromStage)
	{
		return Shown->Mountain.ContainsByPredicate([Site, Kind, FromStage](const FGalSimMountainNode& One) { return One.Site == Site && One.Kind == Kind && One.Stage >= FromStage; });
	};
	if (bBurning)
	{
		AddV(*SheetFooter, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("quemar_cuando")), EFont::BodyMedium, 15.0f, TEXT("ocre")), 4.0f);
		const auto Burn = [this, Order](const TCHAR* Key, const FString& Command)
		{
			AddButton(LethesUi::LabelString(Key), [this, Order, Command]() { bBurning = false; Order(Command); });
		};
		Burn(TEXT("quemar_buen_dia"), TEXT("quemar ") + Label);
		Burn(TEXT("quemar_manana"), TEXT("quemar ") + Label + TEXT(" ma\u00F1ana"));
		Burn(TEXT("no_quemar"), TEXT("no-quemar ") + Label);
		AddButton(LethesUi::LabelString(TEXT("volver")), [this]() { bBurning = false; });
		return;
	}
	if (Has(EGalSimNode::Patch, 0))
	{
		AddButton(LethesUi::LabelString(TEXT("quemar_monte")), [this]() { bBurning = true; });
	}
	if (Has(EGalSimNode::Path, 2))
	{
		AddButton(LethesUi::LabelString(TEXT("abrir_senda")), [Order, Label]() { Order(TEXT("abrir-senda ") + Label); });
	}
	// Asking somebody to go there: the core's card asks whom (ADR 0099, T5.1).
	bool bAsks = false;
	for (const FGalSimErrand& Errand : View.Errands)
	{
		if (!Errand.Sites.Contains(Site))
		{
			continue;
		}
		if (!bAsks)
		{
			bAsks = true;
			AddV(*SheetFooter, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("pedir_aqui")), EFont::BodyMedium, 15.0f, TEXT("ocre")), 4.0f);
			AddV(*SheetFooter, LethesUi::DaysRow(*WidgetTree, Days, [this](int32 Chosen) { Days = Chosen; }), 4.0f);
		}
		const FString Asked = Errand.Command;
		AddButton(Errand.Name, [this, Order, Asked]()
		{
			Order(FString::Printf(TEXT("encargo %s %d"), *Asked, Days));
			if (Asks)
			{
				Asks();
			}
		});
	}
	for (const FGalSimZone& Zone : View.Zones)
	{
		if (Zone.Site != Site || Zone.Id == 0 || !View.KindNames.IsValidIndex(Zone.Kind))
		{
			continue;
		}
		const FString Which = FString::Printf(TEXT("%d. %s"), Zone.Id, *View.KindNames[Zone.Kind]);
		const int32 Id = Zone.Id;
		if (Zone.Kind == Field && Zone.House == 0)
		{
			AddButton(LethesUi::LabelString(TEXT("ofrecer_campo")) + TEXT(" ") + Which, [this, Id]() { Offering = Id; });
		}
		AddButton(LethesUi::LabelString(TEXT("quitar_zona")) + TEXT(" ") + Which, [Order, Id]() { Order(FString::Printf(TEXT("zona quitar %d"), Id)); });
	}
}

void ULethesZonesWidget::Refresh(const FGalSimSnapshotPtr& Snapshot, int32 Site, bool bChosen)
{
	if (!Snapshot.IsValid())
	{
		return;
	}
	if (Site != ShownSite)
	{
		bBurning = false;
		Offering = -1;
	}
	const bool bNewDay = Snapshot != Shown;
	if (bNewDay)
	{
		// The names and the sheet are made again only if what they say changed: a button must not go from under the cursor.
		const bool bSame = Shown.IsValid() && Shown->Zones.Sheets == Snapshot->Zones.Sheets && Shown->Zones.Zones.Num() == Snapshot->Zones.Zones.Num() &&
			Shown->Zones.HouseNames == Snapshot->Zones.HouseNames;
		Shown = Snapshot;
		if (!bSame)
		{
			BuildNames(*Snapshot);
			ShownSite = -2;
		}
	}
	if (Site != ShownSite || bChosen != bShownChosen || Offering != ShownOffering || Days != ShownDays || bBurning != bShownBurning)
	{
		ShownSite = Site;
		bShownChosen = bChosen;
		ShownOffering = Offering;
		ShownDays = Days;
		bShownBurning = bBurning;
		BuildSheet(*Snapshot);
	}
	const APlayerController* Player = GetOwningPlayer();
	const FVector Eyes = Player != nullptr && Player->PlayerCameraManager != nullptr ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const float Dpi = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f);
	for (const FSiteName& Name : Names)
	{
		FVector2D Pixel;
		const bool bSeen = Player != nullptr && FVector::Dist(Eyes, Name.WhereCm) < NamesWithinCm &&
			Player->ProjectWorldLocationToScreen(Name.WhereCm + FVector(0.0, 0.0, 300.0), Pixel, true);
		Name.Widget->SetVisibility(bSeen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bSeen)
		{
			Name.Slot->SetPosition(Pixel / Dpi);
			Name.Slot->SetZOrder(Name.Site == Site ? 2 : 1);
		}
	}
}
