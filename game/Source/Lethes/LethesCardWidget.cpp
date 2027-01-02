// The decision cards in Unreal (ADR 0099). See LethesCardWidget.h.
#include "LethesCardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#include "GalSimSubsystem.h"
#include "LethesHud.h"
#include "LethesUi.h"

using LethesUi::AddH;
using LethesUi::AddV;
using LethesUi::EFont;

namespace LethesCardLayout
{
	// Design px of the 1600 x 900 canvas (docs/arte/tarjetas-unreal.md 2-5; tools/render/interfaz_kit/tarjetas_kit.py SPEC).
	constexpr float CardWidth = 560.0f;
	constexpr float CardPadding = 20.0f; // the frame's «relleno»: 520 inside
	constexpr float Inner = CardWidth - 2.0f * CardPadding;
	constexpr float CardRight = 30.0f;
	constexpr float CardTop = 120.0f;
	constexpr float CardMaxHeight = 836.0f - CardTop;
	constexpr float Shadow = 16.0f; // 8 in the kit: Slate draws the margins of a box at the pixels of its PNG, which is double
	constexpr float ButtonGap = 10.0f;
	constexpr float ButtonHeight = 84.0f;
	constexpr float NarrowButtonHeight = 118.0f; // with four: two lines of verb and three of what it brings
	constexpr float WhyMaxHeight = 260.0f;
	constexpr float TabFirst = 20.0f; // below the top of the card
	constexpr float TabStep = 46.0f;
	constexpr float TabHeight = 40.0f;
	constexpr float TabUnder = 6.0f;  // the tab goes under the frame by this much
	constexpr float TodoX = 30.0f;
	constexpr float TodoY = 84.0f;
	constexpr float TodoWidth = 420.0f;
	constexpr double HaloSeconds = 8.0;
	constexpr double HaloBeat = 1.2;

	// The icon of a chip by its code (GALSIM_ICON_... of c_game.h, P1808; the worker checks the last one). The child has
	// no piece of its own yet: the kin's.
	const TCHAR* ChipIcon(int32 Code)
	{
		switch (Code)
		{
			case 1: return TEXT("ic_comida");
			case 2: return TEXT("ob_grano");
			case 3: return TEXT("ic_gente");
			case 4: return TEXT("ic_parientes");
			case 5: return TEXT("ic_castro");
			case 6: return TEXT("ob_oveja");
			case 7: return TEXT("ic_lena");
			case 8: return TEXT("ic_confianza");
			case 9: return TEXT("ic_prestigio");
			case 10: return TEXT("ic_plazo");
			case 11: return TEXT("ic_defensa");
			case 12: return TEXT("ic_huellas");
			case 13: return TEXT("ic_sitio");
			case 14: return TEXT("ic_asamblea");
			case 15: return TEXT("ic_zona");
			default: return TEXT("ic_cronica");
		}
	}

	// The icon of the card's header by where it comes from.
	const TCHAR* CardIcon(EGalSimCardSource Source)
	{
		switch (Source)
		{
			case EGalSimCardSource::Sites:
			case EGalSimCardSource::SiteHouse:
			case EGalSimCardSource::SiteMove: return TEXT("ic_sitio");
			case EGalSimCardSource::Goal: return TEXT("ic_concordia");
			case EGalSimCardSource::Proposal:
			case EGalSimCardSource::Assembly:
			case EGalSimCardSource::Step:
			case EGalSimCardSource::NotPassed: return TEXT("ic_asamblea");
			case EGalSimCardSource::Food:
			case EGalSimCardSource::LifeLend: return TEXT("ic_comida");
			case EGalSimCardSource::Seed: return TEXT("ob_grano");
			case EGalSimCardSource::Theft:
			case EGalSimCardSource::TheftMet:
			case EGalSimCardSource::TheftDrop: return TEXT("ic_huellas");
			case EGalSimCardSource::ErrandNo:
			case EGalSimCardSource::ErrandAsk:
			case EGalSimCardSource::ErrandList: return TEXT("ic_tarea");
			case EGalSimCardSource::FieldNo: return TEXT("ic_zona");
			case EGalSimCardSource::Plea:
			case EGalSimCardSource::PleaSide:
			case EGalSimCardSource::PleaSettle: return TEXT("ic_hablar");
			default: return TEXT("ic_cronica");
		}
	}

	// A step that opens in the place of the card it comes from, and «Volver» goes back to it.
	bool IsStep(EGalSimCardSource Source)
	{
		return Source == EGalSimCardSource::Step || Source == EGalSimCardSource::SiteMove || Source == EGalSimCardSource::ErrandAsk ||
			Source == EGalSimCardSource::ErrandList || Source == EGalSimCardSource::PleaSide || Source == EGalSimCardSource::PleaSettle;
	}

	// A label of interfaz.json with its holes filled («y {0} más», «{0} de {1}»).
	FString Filled(const FText& Label, int32 First, int32 Second = 0)
	{
		return FText::Format(Label, FText::AsNumber(First), FText::AsNumber(Second)).ToString();
	}

	// The colours of the option's pieces that are not in the palette (manifest «color_texto», «color_consecuencia»).
	const FColor VerbOn(0xf6, 0xec, 0xd8);
	const FColor VerbOff(0x8f, 0x82, 0x6e);
	const FColor ThenDefault(0xe4, 0xd3, 0xb0);

	// Small letter-spaced capitals: at this size the space of the face is a pixel, so it goes twice.
	FString SmallCaps(const FString& Words)
	{
		return LethesUi::Upper(Words).Replace(TEXT(" "), TEXT("  "));
	}

	// The core breaks its lines at 100 characters for the console: a long line that goes on in small letters is one
	// paragraph here, and the box wraps it.
	TArray<FString> Unwrapped(const TArray<FString>& Lines)
	{
		TArray<FString> Out;
		int32 Last = 0; // characters of the last line taken, before joining
		for (const FString& Line : Lines)
		{
			const FString Trimmed = Line.TrimStart();
			// «c) El campo primero», «ninguna) sin meta»: another option.
			int32 Close = INDEX_NONE;
			Trimmed.FindChar(TEXT(')'), Close);
			const bool bLetter = Close > 0 && !Trimmed.Left(Close).Contains(TEXT(" ")) && !Trimmed.Left(Close).Contains(TEXT("("));
			if (Out.Num() > 0 && Last >= 60 && !Trimmed.IsEmpty() && !bLetter && FChar::IsLower(Trimmed[0]))
			{
				Out.Last() += TEXT(" ") + Trimmed;
			}
			else
			{
				Out.Add(Line);
			}
			Last = Line.Len();
		}
		return Out;
	}

	// The height of a button for its words: the box measures a wrapped text before it knows its width, a line or two short.
	float HeightFor(const FString& Verb, const FString& Then, float Width)
	{
		const auto Lines = [Width](const FString& Words, float CharPx)
		{
			const int32 Fits = FMath::Max(FMath::FloorToInt((Width - 34.0f) / CharPx), 4);
			TArray<FString> Each;
			Words.ParseIntoArrayWS(Each);
			int32 Count = 1;
			int32 Used = 0;
			for (const FString& One : Each)
			{
				if (Used > 0 && Used + 1 + One.Len() > Fits)
				{
					++Count;
					Used = 0;
				}
				Used += (Used > 0 ? 1 : 0) + One.Len();
			}
			return Count;
		};
		return 26.0f + 21.0f * static_cast<float>(Lines(Verb, 7.8f)) + 18.2f * static_cast<float>(Lines(Then, 6.3f));
	}

	USizeBox* Sized(UWidgetTree& Tree, UWidget* Content, float Width, float Height = 0.0f)
	{
		USizeBox* Size = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.0f)
		{
			Size->SetWidthOverride(Width);
		}
		if (Height > 0.0f)
		{
			Size->SetHeightOverride(Height);
		}
		Size->SetContent(Content);
		return Size;
	}
}

using namespace LethesCardLayout;

void ULethesCardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree == nullptr)
	{
		return;
	}
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesTarjetas"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible); // the empty screen is the game's
	WidgetTree->RootWidget = Root;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// The open card: the blur under the visible part of the frame (without its shadow), the frame, its rows.
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		// The 560 of the layout is the glass: the shadow of the piece goes outside it.
		Size->SetWidthOverride(CardWidth + 2.0f * Shadow);
		Size->SetMaxDesiredHeight(CardMaxHeight + 2.0f * Shadow);
		UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Size->SetContent(Layers);
		UBackgroundBlur* Blur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass());
		Blur->SetBlurStrength(10.0f);
		UOverlaySlot* BlurSlot = Layers->AddChildToOverlay(Blur);
		BlurSlot->SetPadding(FMargin(Shadow));
		BlurSlot->SetHorizontalAlignment(HAlign_Fill);
		BlurSlot->SetVerticalAlignment(VAlign_Fill);
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("tarjeta_marco")));
		Border->SetPadding(FMargin(CardPadding + Shadow));
		UOverlaySlot* BorderSlot = Layers->AddChildToOverlay(Border);
		BorderSlot->SetHorizontalAlignment(HAlign_Fill);
		BorderSlot->SetVerticalAlignment(VAlign_Fill);
		CardBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(CardBody);
		CardFrame = Border;
		UCanvasPanelSlot* CardSlot = LethesUi::Place(*Root, Size, FVector2D(1.0, 0.0), FVector2D(1.0, 0.0), FVector2D(-CardRight + Shadow, CardTop - Shadow));
		CardSlot->SetZOrder(2);
		CardPanel = Size;
	}
	// The tabs: their right edge under the frame by TabUnder.
	QueueBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	QueueBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UCanvasPanelSlot* QueueSlot = LethesUi::Place(*Root, QueueBox, FVector2D(1.0, 0.0), FVector2D(1.0, 0.0),
		FVector2D(-(CardRight + CardWidth - TabUnder), CardTop + TabFirst));
	QueueSlot->SetZOrder(1);
	// «Lo que toca».
	{
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("toca_marco")));
		Border->SetPadding(FMargin(12.0f));
		TodoBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(TodoBody);
		USizeBox* Size = Sized(*WidgetTree, Border, TodoWidth);
		LethesUi::Place(*Root, Size, FVector2D(0.0, 0.0), FVector2D(0.0, 0.0), FVector2D(TodoX, TodoY));
		TodoPanel = Size;
	}
	CardPanel->SetVisibility(ESlateVisibility::Collapsed);
	TodoPanel->SetVisibility(ESlateVisibility::Collapsed);
}

const FGalSimCard* ULethesCardWidget::ShownCard() const
{
	if (!Shown.IsValid() || Shown->Cards.Cards.Num() == 0)
	{
		return nullptr;
	}
	const FGalSimCard* Chosen = Selected != 0 ? Shown->Cards.Find(Selected) : nullptr;
	return Chosen != nullptr ? Chosen : &Shown->Cards.Cards[0];
}

bool ULethesCardWidget::HasCards() const
{
	return Shown.IsValid() && Shown->Cards.Cards.Num() > 0;
}

int32 ULethesCardWidget::SiteHouse() const
{
	const FGalSimCard* Card = ShownCard();
	return Card != nullptr && (Card->Source == EGalSimCardSource::SiteHouse || Card->Source == EGalSimCardSource::SiteMove) ? Card->Subject : 0;
}

bool ULethesCardWidget::IsOver() const
{
	return (CardPanel != nullptr && CardPanel->IsVisible() && CardPanel->IsHovered()) ||
		(QueueBox != nullptr && QueueBox->IsHovered()) || (TodoPanel != nullptr && TodoPanel->IsVisible() && TodoPanel->IsHovered());
}

bool ULethesCardWidget::OpenSource(EGalSimCardSource Source, int32 Subject)
{
	if (!Shown.IsValid())
	{
		return false;
	}
	const auto Find = [this](EGalSimCardSource What, int32 Which)
	{
		return Shown->Cards.Cards.FindByPredicate([What, Which](const FGalSimCard& One) { return One.Source == What && (Which == 0 || One.Subject == Which); });
	};
	const FGalSimCard* Card = Find(Source, Subject);
	if (Card == nullptr && Source == EGalSimCardSource::Sites)
	{
		Card = Find(EGalSimCardSource::SiteHouse, 0); // «Elegir yo» was pressed: the first house
	}
	if (Card == nullptr && Source == EGalSimCardSource::Proposal)
	{
		Card = Find(EGalSimCardSource::Step, Subject); // half way: its step is in its place
	}
	if (Card == nullptr && Source == EGalSimCardSource::Proposal)
	{
		Card = Find(EGalSimCardSource::Assembly, 0); // «Ver propuestas» opens it
	}
	if (Card == nullptr)
	{
		return false;
	}
	Select(Card->Key);
	return true;
}

void ULethesCardWidget::Press(const FGalSimCard& Card, int32 Index, bool bInsist)
{
	if (Sim != nullptr)
	{
		if (Card.Options.IsValidIndex(Index) && Card.Options[Index].bOpens && Card.Source != EGalSimCardSource::Step)
		{
			StepFrom = Card.Key;
		}
		Sim->ChooseCard(Card.Key, Index, bInsist); // the core runs the command of this button (galsim_game_choose)
	}
	if (HaloFor == Card.Key)
	{
		HaloFor = 0;
	}
	TourOver = -1;
	bDirty = true;
}

void ULethesCardWidget::FollowSteps(const FGalSimSnapshotPtr& Before)
{
	if (!Shown.IsValid() || !Before.IsValid())
	{
		return;
	}
	for (const FGalSimCard& One : Shown->Cards.Cards)
	{
		if (IsStep(One.Source) && Before->Cards.Find(One.Key) == nullptr)
		{
			Select(One.Key); // just opened, or «Volver» from the step after it
			return;
		}
	}
	if (Selected != 0 && StepFrom != 0 && Shown->Cards.Find(Selected) == nullptr)
	{
		const int64 From = StepFrom;
		StepFrom = 0;
		Select(Shown->Cards.Find(From) != nullptr ? From : 0); // «Volver»; decided, the first of the queue
	}
}

void ULethesCardWidget::TourStep(const FString& What)
{
	const FGalSimCard* Card = ShownCard();
	if (Card != nullptr)
	{
		UE_LOG(LogTemp, Display, TEXT("Lethes: tarjeta %s: %d en la cola, abierta la de %s (%s), %d botones"), *What, Shown->Cards.Cards.Num(),
			*Card->Title, Card->bStops ? TEXT("para") : TEXT("no para"), Card->Options.Num());
	}
	if (What == TEXT("como") && Shown.IsValid())
	{
		const FGalSimTodo* Item = Shown->Cards.Todo.FindByPredicate([this](const FGalSimTodo& One) { return One.Card != 0 && Shown->Cards.Find(One.Card) != nullptr; });
		if (Item != nullptr)
		{
			ShowHow(Item->Card);
		}
	}
	else if (What == TEXT("resto") && Card != nullptr)
	{
		TourRest = Card->Source; // the cards of that kind left, as they would do: one a refresh
		TourRestKey = 0;
	}
	else if (What == TEXT("meta"))
	{
		OpenSource(EGalSimCardSource::Goal, 0);
	}
	else if (What == TEXT("porque") && Card != nullptr)
	{
		WhyOpenFor = WhyOpenFor == Card->Key ? 0 : Card->Key;
		bDirty = true;
	}
	else if (What == TEXT("siguiente") && Card != nullptr)
	{
		const int64 Key = Card->Key;
		const int32 At = Shown->Cards.Cards.IndexOfByPredicate([Key](const FGalSimCard& One) { return One.Key == Key; });
		Select(Shown->Cards.Cards[(At + 1) % Shown->Cards.Cards.Num()].Key);
	}
	else if (Card != nullptr && What.StartsWith(TEXT("sobre:")))
	{
		TourOver = FCString::Atoi(*What.Mid(6)) - 1;
	}
	else if (Card != nullptr && What.StartsWith(TEXT("insistir:")))
	{
		const int32 Option = FCString::Atoi(*What.Mid(9)) - 1;
		if (Card->Options.IsValidIndex(Option) && Card->Options[Option].bInsist)
		{
			Press(*Card, Option, true);
		}
	}
	else if (Card != nullptr && Card->Options.IsValidIndex(FCString::Atoi(*What) - 1))
	{
		Press(*Card, FCString::Atoi(*What) - 1);
	}
}

void ULethesCardWidget::ShowHow(int64 Card)
{
	Select(Card);
	HaloFor = Card;
	HaloSince = LastNow;
	bDirty = true;
}

void ULethesCardWidget::Select(int64 Key)
{
	if (Selected != Key)
	{
		Selected = Key;
		bDirty = true;
	}
}

void ULethesCardWidget::Refresh(UGalSimSubsystem& InSim, const FGalSimSnapshotPtr& Snapshot, double Now, bool bLeftPanel, bool bRightTaken)
{
	if (CardBody == nullptr)
	{
		return; // no tree (NativeOnInitialized found none)
	}
	Sim = &InSim;
	LastNow = Now;
	if (Snapshot != Shown)
	{
		const FGalSimSnapshotPtr Before = Shown;
		Shown = Snapshot;
		FollowSteps(Before);
		bDirty = true;
	}
	if (bRightTaken != bRightShown)
	{
		bRightShown = bRightTaken;
		bDirty = true;
	}
	if (bLeftPanel != bLeftShown)
	{
		bLeftShown = bLeftPanel;
		bDirty = true;
	}
	if (HaloFor != 0 && (Now - HaloSince > HaloSeconds || ShownCard() == nullptr || ShownCard()->Key != HaloFor))
	{
		HaloFor = 0;
		bDirty = true;
	}
	if (bDirty)
	{
		bDirty = false;
		Rebuild();
	}
	if (TourRest != EGalSimCardSource::None && Shown.IsValid())
	{
		const FGalSimCard* Next = Shown->Cards.Cards.FindByPredicate([this](const FGalSimCard& One) { return One.Source == TourRest; });
		if (Next == nullptr)
		{
			TourRest = EGalSimCardSource::None;
		}
		else if (Next->Key != TourRestKey)
		{
			TourRestKey = Next->Key;
			Press(*Next, FMath::Max(Next->Options.IndexOfByPredicate([](const FGalSimCardOption& One) { return One.bDefault; }), 0));
		}
	}
	// P1804: the chips are the probe of the option under the cursor; with none, the card's.
	if (const FGalSimCard* Card = ShownCard())
	{
		int32 Over = Card->Options.IsValidIndex(TourOver) && Card->Options[TourOver].Chips.Num() > 0 ? TourOver : -1;
		for (int32 Index = 0; Index < OptionButtons.Num() && Index < Card->Options.Num(); ++Index)
		{
			if (OptionButtons[Index] != nullptr && OptionButtons[Index]->IsHovered() && Card->Options[Index].Chips.Num() > 0)
			{
				Over = Index;
			}
		}
		if (Over != ChipsOf)
		{
			BuildChips(*Card, Over);
		}
	}
	if (Halo != nullptr && HaloFor != 0)
	{
		// It beats: from 1 to 0.45 and back in HaloBeat seconds.
		const double Phase = FMath::Fmod(Now - HaloSince, HaloBeat) / HaloBeat;
		Halo->SetRenderOpacity(static_cast<float>(0.725 + 0.275 * FMath::Cos(Phase * 2.0 * UE_DOUBLE_PI)));
	}
}

void ULethesCardWidget::Rebuild()
{
	CardBody->ClearChildren();
	QueueBox->ClearChildren();
	Halo = nullptr;
	ChipRow = nullptr;
	OptionButtons.Reset();
	const FGalSimCard* Card = ShownCard();
	if (Card != nullptr && bRightShown)
	{
		CardPanel->SetVisibility(ESlateVisibility::Collapsed); // a sheet is open in its place: the card waits
	}
	else if (Card == nullptr)
	{
		Selected = 0;
		WhyOpenFor = 0;
		CardPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		if (WhyOpenFor != Card->Key)
		{
			WhyOpenFor = 0; // folded on another card
		}
		const int32 Position = Shown->Cards.Cards.IndexOfByPredicate([Card](const FGalSimCard& One) { return One.Key == Card->Key; });
		BuildCard(*Card, Position);
		BuildQueue(*Card);
		CardPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	BuildTodo();
}

void ULethesCardWidget::BuildChips(const FGalSimCard& Card, int32 Option)
{
	ChipsOf = Option;
	if (ChipRow == nullptr)
	{
		return;
	}
	UWidgetTree& Tree = *WidgetTree;
	ChipRow->ClearChildren();
	// Whose probe it is: the verb of its button (the text says «para 2):»).
	const int32 Whose = Option >= 0 ? Option : Card.Options.IndexOfByPredicate([](const FGalSimCardOption& One) { return One.bPossible && One.Chips.Num() > 0; });
	if (Card.Options.IsValidIndex(Whose))
	{
		AddV(*ChipRow, LethesUi::Text(Tree, SmallCaps(Card.Options[Whose].Verb), EFont::BodyMedium, 11.5f, TEXT("ocre"), false, 120), 4.0f);
	}
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const int32 Count = Option >= 0 ? Card.Options[Option].Chips.Num() : Card.Chips.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UBorder* One = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		One->SetBrush(LethesUi::Brush(TEXT("ficha_icono_normal")));
		One->SetPadding(FMargin(9.0f, 4.0f, 12.0f, 4.0f));
		UHorizontalBox* Inside = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		// The probe has the same chips for every option: the icon is the card's at the same place.
		AddH(*Inside, LethesUi::Icon(Tree, LethesCardLayout::ChipIcon(Card.Chips.IsValidIndex(Index) ? Card.Chips[Index].Icon : 0), 18.0f, TEXT("ocre")), 6.0f);
		AddH(*Inside, LethesUi::Text(Tree, Option >= 0 ? Card.Options[Option].Chips[Index] : Card.Chips[Index].Text, EFont::Body, 14.5f, TEXT("texto"), false));
		One->SetContent(Inside);
		AddH(*Row, One, 8.0f);
	}
	AddV(*ChipRow, Row);
}

void ULethesCardWidget::BuildCard(const FGalSimCard& Card, int32 Position)
{
	UWidgetTree& Tree = *WidgetTree;
	const int32 Count = Shown->Cards.Cards.Num();
	Cast<UBorder>(CardFrame.Get())->SetBrush(LethesUi::Brush(Card.Type == EGalSimCardType::Know ? TEXT("tarjeta_marco_saber") : TEXT("tarjeta_marco")));

	// 1. The header: icon, title, the time stopped or running.
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Row, LethesUi::Icon(Tree, LethesCardLayout::CardIcon(Card.Source), 26.0f, TEXT("ocre")), 10.0f);
		AddH(*Row, LethesUi::Text(Tree, LethesUi::Upper(Card.Title), EFont::Title, 22.0f, TEXT("texto"), true, 30), 8.0f, true);
		AddH(*Row, LethesUi::Icon(Tree, Card.bStops ? TEXT("ic_pausa") : TEXT("ic_v1"), 16.0f, TEXT("ambar")), 6.0f);
		AddH(*Row, LethesUi::Text(Tree, LethesUi::LabelString(Card.bStops ? TEXT("tarjeta_parado") : TEXT("tarjeta_corre")), EFont::Body, 13.0f, TEXT("ambar"), false));
		AddV(*CardBody, Sized(Tree, Row, 0.0f, 30.0f), 8.0f);
	}
	// 2. Its step in the queue («1 de 2»).
	if (Count > 1 && Position >= 0)
	{
		UBorder* Step = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		Step->SetBrush(LethesUi::Brush(TEXT("cola_paso")));
		Step->SetPadding(FMargin(8.0f, 2.0f));
		Step->SetContent(LethesUi::Text(Tree, SmallCaps(Filled(LethesUi::Label(TEXT("tarjeta_paso")), Position + 1, Count)), EFont::BodyMedium, 11.5f, TEXT("ocre"), false, 120));
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Row, Tree.ConstructWidget<USpacer>(USpacer::StaticClass()), 36.0f);
		AddH(*Row, Step);
		AddV(*CardBody, Row, 8.0f);
	}
	// 3. The situation, in the face of the people's phrases.
	AddV(*CardBody, LethesUi::Text(Tree, Card.Situation, EFont::Phrase, 18.0f, TEXT("texto")), 12.0f);
	// 4. The chips.
	if (Card.Chips.Num() > 0)
	{
		ChipRow = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		BuildChips(Card, -1); // Refresh puts the probe of the option under the cursor
		AddV(*CardBody, ChipRow, 16.0f);
	}
	// 5-6. The buttons, all of a width, «lo que harán» under the one that is.
	{
		const int32 Options = FMath::Clamp(Card.Options.Num(), 1, 4);
		const float Width = (Inner - ButtonGap * static_cast<float>(Options - 1)) / static_cast<float>(Options);
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBox* Under = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		bool bAnyDefault = false;
		bool bAnyInsist = false;
		for (int32 Index = 0; Index < Card.Options.Num() && Index < 4; ++Index)
		{
			const float Gap = Index + 1 < Options ? ButtonGap : 0.0f;
			AddH(*Row, MakeOption(Card, Index, Width, Options), Gap)->SetVerticalAlignment(VAlign_Fill); // all as tall as the tallest
			UWidget* Mark = Card.Options[Index].bDefault
				? static_cast<UWidget*>(LethesUi::Text(Tree, SmallCaps(LethesUi::LabelString(TEXT("lo_que_haran"))), EFont::BodyMedium, 11.5f, TEXT("ocre"), false, 140))
				: Card.Options[Index].bInsist ? MakeInsist(Card, Index)
				: static_cast<UWidget*>(Tree.ConstructWidget<USpacer>(USpacer::StaticClass()));
			bAnyInsist = bAnyInsist || Card.Options[Index].bInsist;
			bAnyDefault = bAnyDefault || Card.Options[Index].bDefault;
			UHorizontalBoxSlot* MarkSlot = AddH(*Under, Sized(Tree, Mark, Width), Gap);
			MarkSlot->SetHorizontalAlignment(HAlign_Center);
			if (UTextBlock* Words = Cast<UTextBlock>(Mark))
			{
				Words->SetJustification(ETextJustify::Center);
			}
		}
		// «Cómo» lit this card: the halo around what is to be pressed.
		UOverlay* Lit = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UOverlaySlot* RowSlot = Lit->AddChildToOverlay(Row);
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
		if (HaloFor == Card.Key)
		{
			UImage* Ring = Tree.ConstructWidget<UImage>(UImage::StaticClass());
			Ring->SetBrush(LethesUi::Brush(TEXT("resalta_aro")));
			Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
			// On a canvas, because an overlay does not draw a child larger than itself. The line of the piece is 32 inside
			// its edge (its glow, at double as the frame): 40 leaves it 8 outside the buttons, within the frame.
			UCanvasPanel* Around = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
			Around->SetVisibility(ESlateVisibility::HitTestInvisible);
			UCanvasPanelSlot* RingSlot = Around->AddChildToCanvas(Ring);
			RingSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			RingSlot->SetOffsets(FMargin(-40.0f));
			UOverlaySlot* AroundSlot = Lit->AddChildToOverlay(Around);
			AroundSlot->SetHorizontalAlignment(HAlign_Fill);
			AroundSlot->SetVerticalAlignment(VAlign_Fill);
			Halo = Ring;
		}
		AddV(*CardBody, Lit, 0.0f);
		if (bAnyDefault || bAnyInsist)
		{
			AddV(*CardBody, Sized(Tree, Under, 0.0f, bAnyInsist ? 26.0f : 18.0f), 0.0f);
		}
	}
	// 7. If you do not decide.
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBoxSlot* LabelSlot = AddH(*Row, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("si_no_decides")), EFont::Body, 15.0f, TEXT("texto_suave"), false), 6.0f);
		LabelSlot->SetVerticalAlignment(VAlign_Top);
		AddH(*Row, LethesUi::Text(Tree, Card.IfNot, EFont::Body, 15.0f, TEXT("texto")), 0.0f, true)->SetVerticalAlignment(VAlign_Top);
		AddV(*CardBody, Tree.ConstructWidget<USpacer>(USpacer::StaticClass()), 8.0f);
		AddV(*CardBody, Row, 10.0f);
	}
	// 8. The sogueado band.
	AddV(*CardBody, LethesUi::Band(Tree), 10.0f);
	// 9-10. «¿Por qué?», folded or open on the long text of today, as the text writes it.
	{
		const bool bOpen = WhyOpenFor == Card.Key;
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		const int64 Key = Card.Key;
		ULethesButton* Why = ULethesButton::MakeWith(Tree, None, LethesUi::Brush(TEXT("porque_encima")), LethesUi::Color(TEXT("ambar")), [this, Key]()
		{
			WhyOpenFor = WhyOpenFor == Key ? 0 : Key;
			bDirty = true;
		});
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetVisibility(ESlateVisibility::HitTestInvisible);
		AddH(*Row, LethesUi::Icon(Tree, bOpen ? TEXT("ic_abierto_24") : TEXT("ic_plegado_24"), 16.0f, TEXT("ambar")), 6.0f);
		AddH(*Row, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("por_que")), EFont::Body, 15.0f, TEXT("ambar"), false), 6.0f);
		Why->SetContent(Row);
		UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Line, Sized(Tree, Why, 0.0f, 30.0f));
		AddH(*Line, Tree.ConstructWidget<USpacer>(USpacer::StaticClass()), 0.0f, true);
		if (Card.Type == EGalSimCardType::Sequence && Count > 1)
		{
			// «Varias seguidas»: the next of the row, without deciding this one (it stays on the queue).
			const int64 Next = Shown->Cards.Cards[(FMath::Max(Position, 0) + 1) % Count].Key;
			ULethesButton* Go = ULethesButton::Make(Tree, TEXT("boton_principal"), [this, Next]() { Select(Next); });
			Go->SetLabel(Tree, LethesUi::LabelString(TEXT("siguiente")), nullptr, 15.0f);
			AddH(*Line, Sized(Tree, Go, 0.0f, 40.0f));
		}
		AddV(*CardBody, Line, bOpen ? 8.0f : 0.0f);
		if (bOpen)
		{
			UBorder* Well = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
			Well->SetBrush(LethesUi::Brush(TEXT("porque_fondo")));
			Well->SetPadding(FMargin(14.0f));
			UScrollBox* Scroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
			Scroll->SetScrollbarThickness(FVector2D(5.0, 5.0));
			UVerticalBox* Lines = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			TArray<FString> Said;
			Card.Why.ParseIntoArrayLines(Said, false);
			// What the long text tells to type has its button on the card (LethesUi::IsTyped, as everywhere else).
			Said.RemoveAll([](const FString& Line) { return LethesUi::IsTyped(Line); });
			LethesUi::AddLines(Tree, *Lines, Unwrapped(Said), 0);
			Scroll->AddChild(Lines);
			Well->SetContent(Scroll);
			USizeBox* Size = Sized(Tree, Well, Inner);
			Size->SetMaxDesiredHeight(WhyMaxHeight);
			AddV(*CardBody, Size, 0.0f);
		}
	}
}

UWidget* ULethesCardWidget::MakeOption(const FGalSimCard& Card, int32 Index, float Width, int32 Count)
{
	UWidgetTree& Tree = *WidgetTree;
	const FGalSimCardOption& Option = Card.Options[Index];
	const int64 Key = Card.Key;
	ULethesButton* Button = ULethesButton::Make(Tree, TEXT("boton_opcion"), [this, Key, Index]()
	{
		if (const FGalSimCard* Pressed = Shown.IsValid() ? Shown->Cards.Find(Key) : nullptr)
		{
			Press(*Pressed, Index);
		}
	});
	if (Option.bDefault && Option.bPossible)
	{
		// FButtonStyle has no fifth state: «lo que harán» is this button's normal brush (tarjetas-unreal.md 3.1).
		FButtonStyle Style = Button->GetStyle();
		Style.SetNormal(LethesUi::Brush(TEXT("boton_opcion_haran")));
		Button->SetStyle(Style);
	}
	UVerticalBox* Words = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Words->SetVisibility(ESlateVisibility::HitTestInvisible);
	UTextBlock* Verb = LethesUi::Text(Tree, Option.Verb, EFont::BodyMedium, Count >= 3 ? 16.0f : 17.0f, TEXT("texto"), true);
	// The colours of the pieces (manifest «color_texto», «color_consecuencia»): on, off, «lo que harán».
	Verb->SetColorAndOpacity(FSlateColor(FLinearColor(Option.bPossible ? VerbOn : VerbOff)));
	Verb->SetJustification(ETextJustify::Center);
	AddV(*Words, Verb, 2.0f);
	if (Option.bPossible)
	{
		UTextBlock* Then = LethesUi::Text(Tree, Option.Then, EFont::Body, 13.5f, TEXT("texto_suave"), true);
		if (Option.bDefault)
		{
			Then->SetColorAndOpacity(FSlateColor(FLinearColor(ThenDefault)));
		}
		Then->SetJustification(ETextJustify::Center);
		AddV(*Words, Then);
	}
	else
	{
		// Grey: why not, in italics, after its icon; the whole of it on the tooltip if it does not fit.
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Row, LethesUi::Icon(Tree, TEXT("ic_no_se_puede_24"), 13.0f, TEXT("texto_apagado")), 4.0f)->SetVerticalAlignment(VAlign_Top);
		AddH(*Row, LethesUi::Text(Tree, Option.WhyNot, EFont::Italic, 13.5f, TEXT("texto_apagado"), true), 0.0f, true);
		AddV(*Words, Row);
	}
	Button->SetContent(Words);
	if (!Option.bPossible)
	{
		Button->SetOn(false, Option.WhyNot);
	}
	OptionButtons.SetNum(FMath::Max(OptionButtons.Num(), Index + 1));
	OptionButtons[Index] = Button;
	USizeBox* Size = Sized(Tree, Button, Width);
	Size->SetMinDesiredHeight(FMath::Max(Count >= 4 ? NarrowButtonHeight : ButtonHeight, HeightFor(Option.Verb, Option.bPossible ? Option.Then : Option.WhyNot, Width)));
	return Size;
}

UWidget* ULethesCardWidget::MakeInsist(const FGalSimCard& Card, int32 Index)
{
	// P1804: the small link under its button; what insisting brings, on the tooltip.
	UWidgetTree& Tree = *WidgetTree;
	FSlateBrush None;
	None.DrawAs = ESlateBrushDrawType::NoDrawType;
	const int64 Key = Card.Key;
	ULethesButton* Link = ULethesButton::MakeWith(Tree, None, LethesUi::Brush(TEXT("porque_encima")), LethesUi::Color(TEXT("ambar")), [this, Key, Index]()
	{
		if (const FGalSimCard* Pressed = Shown.IsValid() ? Shown->Cards.Find(Key) : nullptr)
		{
			Press(*Pressed, Index, true);
		}
	});
	UTextBlock* Words = LethesUi::Text(Tree, LethesUi::LabelString(TEXT("insistir")), EFont::Body, 13.5f, TEXT("ambar"), false);
	Words->SetVisibility(ESlateVisibility::HitTestInvisible);
	Words->SetJustification(ETextJustify::Center);
	Link->SetContent(Words);
	Link->SetToolTipText(FText::FromString(Shown->Cards.InsistThen));
	return Link;
}

void ULethesCardWidget::BuildQueue(const FGalSimCard& Open)
{
	UWidgetTree& Tree = *WidgetTree;
	const TArray<FGalSimCard>& Cards = Shown->Cards.Cards;
	int32 Tabs = 0;
	int32 Hidden = 0;
	int64 FirstHidden = 0;
	for (const FGalSimCard& Card : Cards)
	{
		if (Card.Key == Open.Key)
		{
			continue;
		}
		if (!Card.bShown || Tabs >= 3)
		{
			Hidden += 1;
			FirstHidden = FirstHidden != 0 ? FirstHidden : Card.Key;
			continue;
		}
		const int64 Key = Card.Key;
		ULethesButton* Tab = ULethesButton::MakeWith(Tree, LethesUi::Brush(Card.bStops ? TEXT("cola_pestana_para") : TEXT("cola_pestana_normal")),
			LethesUi::Brush(TEXT("cola_pestana_encima")), LethesUi::Color(TEXT("texto")), [this, Key]() { Select(Key); });
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetVisibility(ESlateVisibility::HitTestInvisible);
		AddH(*Row, LethesUi::Icon(Tree, LethesCardLayout::CardIcon(Card.Source), 18.0f, TEXT("ocre")), 8.0f);
		AddH(*Row, LethesUi::Text(Tree, Card.Title, EFont::Body, 14.5f, TEXT("texto_suave"), false));
		UBorder* Pad = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		Pad->SetBrush(None);
		Pad->SetPadding(FMargin(10.0f, 0.0f, 10.0f + TabUnder, 0.0f));
		Pad->SetContent(Row);
		Pad->SetVisibility(ESlateVisibility::HitTestInvisible);
		Tab->SetContent(Pad);
		UVerticalBoxSlot* TabSlot = AddV(*QueueBox, Sized(Tree, Tab, 0.0f, TabHeight), TabStep - TabHeight);
		TabSlot->SetHorizontalAlignment(HAlign_Right);
		Tabs += 1;
	}
	if (Hidden > 0)
	{
		ULethesButton* More = ULethesButton::MakeWith(Tree, LethesUi::Brush(TEXT("cola_pestana_normal")), LethesUi::Brush(TEXT("cola_pestana_encima")),
			LethesUi::Color(TEXT("texto")), [this, FirstHidden]() { Select(FirstHidden); });
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetVisibility(ESlateVisibility::HitTestInvisible);
		AddH(*Row, LethesUi::Icon(Tree, TEXT("ic_plegado"), 18.0f, TEXT("ocre")), 8.0f);
		AddH(*Row, LethesUi::Text(Tree, Filled(LethesUi::Label(TEXT("y_mas")), Hidden), EFont::Body, 14.5f, TEXT("texto_suave"), false));
		UBorder* Pad = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		Pad->SetBrush(None);
		Pad->SetPadding(FMargin(10.0f, 0.0f, 10.0f + TabUnder, 0.0f));
		Pad->SetContent(Row);
		Pad->SetVisibility(ESlateVisibility::HitTestInvisible);
		More->SetContent(Pad);
		AddV(*QueueBox, Sized(Tree, More, 0.0f, TabHeight), 0.0f)->SetHorizontalAlignment(HAlign_Right);
	}
}

void ULethesCardWidget::BuildTodo()
{
	UWidgetTree& Tree = *WidgetTree;
	TodoBody->ClearChildren();
	if (!Shown.IsValid() || Shown->Cards.Todo.Num() == 0 || bLeftShown)
	{
		TodoPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	AddV(*TodoBody, LethesUi::Text(Tree, LethesUi::Upper(LethesUi::LabelString(TEXT("lo_que_toca"))), EFont::Title, 13.0f, TEXT("ocre"), false, 120), 4.0f);
	for (const FGalSimTodo& Item : Shown->Cards.Todo)
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Row, LethesUi::Icon(Tree, LethesCardLayout::ChipIcon(Item.Icon), 20.0f, TEXT("texto")), 10.0f);
		AddH(*Row, LethesUi::Text(Tree, Item.Text, EFont::Body, 15.0f, TEXT("texto")), 8.0f, true);
		const int64 Card = Item.Card;
		if (Card != 0 && Shown->Cards.Find(Card) != nullptr)
		{
			ULethesButton* How = ULethesButton::Make(Tree, TEXT("boton_como"), [this, Card]()
			{
				ShowHow(Card);
			});
			How->SetLabel(Tree, LethesUi::LabelString(TEXT("como")), nullptr, 13.0f);
			AddH(*Row, Sized(Tree, How, 62.0f, 26.0f));
		}
		AddV(*TodoBody, Sized(Tree, Row, 0.0f, 34.0f));
	}
	TodoPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}
