// The interface of the gestor (U2-U3). See LethesHudWidget.h.
#include "LethesHudWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Misc/App.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"

#include "GalSimSubsystem.h"
#include "LethesHud.h"
#include "LethesUi.h"

using LethesUi::EFont;

namespace LethesHudLayout
{
	// Design px of the 1600 x 900 canvas (Xoan's plate kit-gestor.jpg).
	constexpr float BarHeight = 66.0f;
	constexpr float Margin = 24.0f;
	constexpr float LeftWidth = 720.0f;
	constexpr float SheetWidth = 470.0f;
	constexpr float PanelMaxHeight = 640.0f;
	constexpr int32 WarningsShown = 5;     // menus.md 4.1: at most five in view, the newest on top
	constexpr int32 NewsPerReport = 3;     // the news of a day that also come as warnings
	constexpr double AnswerSeconds = 15.0; // the answer of a command stays this long at the bottom
	constexpr int32 TheftAskAge = 14;       // whom the buttons of a theft offer to send; the text has the last word

	// The causes that ask for something stay until clicked (the assembly's eve, a theft to answer).
	bool Asks(int32 Cause)
	{
		return Cause == 9 || Cause == 100 || Cause == 103; // GALSIM_WARNING_ASSEMBLY_EVE, GALSIM_WARNING_THEFT, GALSIM_WARNING_SITE
	}

	// The icon of a warning by its cause (GALSIM_WARNING_...); the news, the chronicle's.
	const TCHAR* IconOf(int32 Cause)
	{
		switch (Cause)
		{
			case 7: return TEXT("ic_gente");     // a death
			case 8: return TEXT("ic_animo");     // a mal de pecho
			case 9: return TEXT("ic_asamblea");  // tomorrow the assembly
			case 10: return TEXT("ic_comida");   // a house short of food
			case 13: return TEXT("ic_lena");     // the fire escaped
			case 14: return TEXT("ic_lena");     // the eve of a burn
			case 100:                            // a theft, what is known of it, a fight, a party to their castro
			case 101:
			case 102:
			case 104: return TEXT("ic_defensa");
			case 103: return TEXT("ic_castro");  // where does a house raise its hut
			case 105: return TEXT("ic_hablar");  // a dispute between houses
			default: return TEXT("ic_cronica");
		}
	}
}

using namespace LethesHudLayout;
using LethesUi::AddH;
using LethesUi::AddV;
using LethesUi::Band;
using LethesUi::Icon;
using LethesUi::Place;

void ULethesHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// PC: comprobar firma (UUserWidget::Initialize makes the WidgetTree of a native class before NativeOnInitialized).
	if (WidgetTree == nullptr)
	{
		return;
	}
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesGestor"));
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible); // the empty screen is the game's
	WidgetTree->RootWidget = RootCanvas;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	BuildTopBar(*RootCanvas);
	BuildBottom(*RootCanvas);

	WarningsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WarningsBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UVerticalBox* LowerLeft = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LowerLeft->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Place(*RootCanvas, LowerLeft, FVector2D(0.0, 1.0), FVector2D(0.0, 1.0), FVector2D(Margin, -96.0));

	// The answer of the last command (the text's words), over the warnings: in the middle it covered them.
	{
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("cristal_simple")));
		Border->SetPadding(FMargin(16.0f, 10.0f));
		AnswerText = LethesUi::Text(*WidgetTree, FString(), EFont::Body, 15.0f, TEXT("texto"));
		// Wrapped at a width of its own: with the automatic one, in a box that takes the size of its text, it came out in
		// a column of two words.
		AnswerText->SetAutoWrapText(false);
		AnswerText->SetWrapTextAt(620.0f);
		Border->SetContent(AnswerText);
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetMaxDesiredWidth(900.0f);
		Size->SetContent(Border);
		Size->SetVisibility(ESlateVisibility::Collapsed);
		AddV(*LowerLeft, Size, 10.0f)->SetHorizontalAlignment(HAlign_Left);
		AnswerPanel = Size;
	}
	AddV(*LowerLeft, WarningsBox)->SetHorizontalAlignment(HAlign_Left);

	UVerticalBox* Header = nullptr;
	UVerticalBox* Body = nullptr;
	UVerticalBox* Footer = nullptr;
	LeftPanel = MakePanel(*RootCanvas, false, LeftWidth, PanelMaxHeight, Header, Body, Footer);
	LeftHeader = Header;
	LeftBody = Body;
	LeftFooter = Footer;
	SheetPanel = MakePanel(*RootCanvas, true, SheetWidth, PanelMaxHeight + 60.0f, Header, Body, Footer);
	SheetHeader = Header;
	SheetBody = Body;
	SheetFooter = Footer;

	// The line for any order of the text (zones panel): «zona caza collado», «encargo 59 recoger monte 2»...
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		CommandBox = LethesUi::CommandInput(*WidgetTree);
		CommandBox->OnTextCommitted.AddDynamic(this, &ULethesHudWidget::OnCommandCommitted);
		AddH(*Row, CommandBox, 8.0f, true);
		ULethesButton* SendButton = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta_principal"), [this]()
		{
			if (CommandBox != nullptr)
			{
				OnCommandCommitted(CommandBox->GetText(), ETextCommit::OnEnter);
			}
		});
		SendButton->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("enviar")));
		AddH(*Row, SendButton);
		CommandRow = Row;
		AddV(*LeftFooter, Row, 6.0f);
		Row->SetVisibility(ESlateVisibility::Collapsed);
	}

	// The short menu of the right button.
	{
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("cristal_simple")));
		Border->SetPadding(FMargin(10.0f));
		MenuBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(MenuBody);
		Border->SetVisibility(ESlateVisibility::Collapsed);
		MenuSlot = Place(*RootCanvas, Border, FVector2D(0.0, 0.0), FVector2D(0.0, 0.0), FVector2D(0.0, 0.0));
		MenuSlot->SetZOrder(10);
		MenuPanel = Border;
	}
}

UWidget* ULethesHudWidget::MakePanel(UCanvasPanel& Root, bool bRight, float Width, float MaxHeight, UVerticalBox*& OutHeader,
	UVerticalBox*& OutBody, UVerticalBox*& OutFooter)
{
	// The cristal of the manifest: "sombra" 8 (the texture goes 8 px beyond the visible edge), "relleno" 18; the
	// blur behind it only inside the visible edge (tareas-pc 3.26: BackgroundBlur 8-12).
	const LethesUi::FPiece* Cristal = LethesUi::FindPiece(TEXT("panel_cristal"));
	const float Shadow = 8.0f;
	const float InnerPadding = 18.0f + Shadow;
	(void)Cristal;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Width + 2.0f * Shadow);
	Size->SetMaxDesiredHeight(MaxHeight);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Size->SetContent(Layers);
	UBackgroundBlur* Blur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass());
	Blur->SetBlurStrength(10.0f);
	UOverlaySlot* BlurSlot = Layers->AddChildToOverlay(Blur);
	BlurSlot->SetPadding(FMargin(Shadow));
	BlurSlot->SetHorizontalAlignment(HAlign_Fill);
	BlurSlot->SetVerticalAlignment(VAlign_Fill);
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Border->SetBrush(LethesUi::Brush(TEXT("panel_cristal")));
	Border->SetPadding(FMargin(InnerPadding));
	UOverlaySlot* BorderSlot = Layers->AddChildToOverlay(Border);
	BorderSlot->SetHorizontalAlignment(HAlign_Fill);
	BorderSlot->SetVerticalAlignment(VAlign_Fill);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Border->SetContent(Column);
	OutHeader = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddV(*Column, OutHeader, 6.0f);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	UVerticalBoxSlot* ScrollSlot = AddV(*Column, Scroll, 6.0f);
	ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	OutBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(OutBody);
	OutFooter = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddV(*Column, OutFooter);

	Size->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, Size, FVector2D(bRight ? 1.0 : 0.0, 0.0), FVector2D(bRight ? 1.0 : 0.0, 0.0),
		FVector2D(bRight ? -(Margin - Shadow) : Margin - Shadow, BarHeight + 12.0f));
	return Size;
}

void ULethesHudWidget::BuildTopBar(UCanvasPanel& Root)
{
	// The granite lintel of the manifest: its left end (the petroglyph), a stretch tiled across and its right end,
	// so that it holds in any proportion; the two joints where the groups meet (x 300 and 932 of 1600).
	UOverlay* Bar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UCanvasPanelSlot* BarSlot = Root.AddChildToCanvas(Bar);
	BarSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
	BarSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, BarHeight));
	UHorizontalBox* Stone = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Stone->SetVisibility(ESlateVisibility::HitTestInvisible);
	UOverlaySlot* StoneSlot = Bar->AddChildToOverlay(Stone);
	StoneSlot->SetHorizontalAlignment(HAlign_Fill);
	StoneSlot->SetVerticalAlignment(VAlign_Fill);
	for (const TCHAR* Piece : {TEXT("barra_arriba_izq"), TEXT("barra_arriba_tramo"), TEXT("barra_arriba_der")})
	{
		UImage* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Image->SetBrush(LethesUi::Brush(Piece));
		UHorizontalBoxSlot* PieceSlot = Stone->AddChildToHorizontalBox(Image);
		PieceSlot->SetVerticalAlignment(VAlign_Fill);
		if (FCString::Strcmp(Piece, TEXT("barra_arriba_tramo")) == 0)
		{
			PieceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}
	UCanvasPanel* Groups = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Groups->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UOverlaySlot* GroupsSlot = Bar->AddChildToOverlay(Groups);
	GroupsSlot->SetHorizontalAlignment(HAlign_Fill);
	GroupsSlot->SetVerticalAlignment(VAlign_Fill);
	for (const float JointX : {300.0f, 932.0f})
	{
		UImage* Joint = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Joint->SetBrush(LethesUi::Brush(TEXT("barra_arriba_junta")));
		Joint->SetVisibility(ESlateVisibility::HitTestInvisible);
		Place(*Groups, Joint, FVector2D(0.0, 0.0), FVector2D(0.0, 0.0), FVector2D(JointX, 0.0));
	}
	const auto Group = [this, Groups](float X, bool bRight) -> UHorizontalBox*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Place(*Groups, Row, FVector2D(bRight ? 1.0 : 0.0, 0.5), FVector2D(bRight ? 1.0 : 0.0, 0.5), FVector2D(X, 0.0));
		return Row;
	};
	const auto Stack = [this](UWidget* Top, UWidget* Below) -> UVerticalBox*
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Column->SetVisibility(ESlateVisibility::HitTestInvisible);
		AddV(*Column, Top);
		AddV(*Column, Below);
		return Column;
	};

	// 1) the season, the date and the weather of the day.
	UHorizontalBox* Season = Group(112.0f, false);
	AddH(*Season, Icon(*WidgetTree, TEXT("ic_estacion"), 30.0f, TEXT("ocre")), 12.0f);
	SeasonText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 26.0f, TEXT("texto"), false, 40);
	DateText = LethesUi::Text(*WidgetTree, FString(), EFont::Body, 13.0f, TEXT("texto_suave"), false);
	AddH(*Season, Stack(SeasonText, DateText));

	// 2) the larder (its words and the light of the worst house) and the people of the castro.
	UHorizontalBox* Larder = Group(338.0f, false);
	AddH(*Larder, Icon(*WidgetTree, TEXT("ic_comida"), 28.0f, TEXT("ocre")), 10.0f);
	UHorizontalBox* LarderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LarderLight = Icon(*WidgetTree, TEXT("semaforo_verde_16"), 16.0f, TEXT("texto"));
	AddH(*LarderRow, LarderLight, 8.0f);
	LarderText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 21.0f, TEXT("texto"), false, 40);
	// Long words ("Comida para un año malo") shrink to what is left before the trust ring instead of pushing the
	// people under it.
	UScaleBox* LarderFit = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	LarderFit->SetStretch(EStretch::ScaleToFit);
	LarderFit->SetStretchDirection(EStretchDirection::DownOnly);
	LarderFit->AddChild(LarderText);
	USizeBox* LarderWidth = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LarderWidth->SetMaxDesiredWidth(186.0f);
	LarderWidth->AddChild(LarderFit);
	AddH(*LarderRow, LarderWidth);
	AddH(*Larder, Stack(LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("despensa")), EFont::Title, 12.0f, TEXT("texto_apagado"), false, 160),
		LarderRow), 26.0f);
	AddH(*Larder, Icon(*WidgetTree, TEXT("ic_gente"), 28.0f, TEXT("ocre")), 8.0f);
	PeopleText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 30.0f, TEXT("texto"), false);
	AddH(*Larder, PeopleText);

	// 3) how much they listen: the mean trust in its ring, the rank and what the next one needs.
	UHorizontalBox* Trust = Group(706.0f, false);
	UOverlay* Ring = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UImage* RingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	RingImage->SetBrush(LethesUi::Brush(TEXT("ficha_cara_aro")));
	Ring->AddChildToOverlay(RingImage);
	TrustText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 18.0f, TEXT("ocre"), false);
	UOverlaySlot* TrustSlot = Ring->AddChildToOverlay(TrustText);
	TrustSlot->SetHorizontalAlignment(HAlign_Center);
	TrustSlot->SetVerticalAlignment(VAlign_Center);
	Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
	AddH(*Trust, Ring, 12.0f);
	RankText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 22.0f, TEXT("texto"), false, 40);
	NextRankText = LethesUi::Text(*WidgetTree, FString(), EFont::Body, 13.0f, TEXT("texto_suave"), false);
	AddH(*Trust, Stack(RankText, NextRankText));

	// 4) the next assembly and the prestige left today.
	UHorizontalBox* Assembly = Group(978.0f, false);
	AddH(*Assembly, Icon(*WidgetTree, TEXT("ic_asamblea"), 28.0f, TEXT("ocre")), 10.0f);
	AssemblyText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 21.0f, TEXT("texto"), false, 40);
	AddH(*Assembly, Stack(LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("asamblea")), EFont::Title, 12.0f, TEXT("texto_apagado"), false, 160),
		AssemblyText), 30.0f);
	AddH(*Assembly, Icon(*WidgetTree, TEXT("ic_prestigio"), 28.0f, TEXT("ocre")), 8.0f);
	PrestigeText = LethesUi::Text(*WidgetTree, FString(), EFont::Title, 28.0f, TEXT("texto"), false);
	AddH(*Assembly, Stack(PrestigeText, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("prestigio")), EFont::Italic, 13.0f,
		TEXT("texto_suave"), false)));

	// 5) the speeds (menus.md 4.4): pause, x1, x2, x3 and until the next warning.
	UHorizontalBox* Speeds = Group(-64.0f, true);
	static const TCHAR* const SpeedIcons[5] = {TEXT("ic_pausa_24"), TEXT("ic_v1_24"), TEXT("ic_v2_24"), TEXT("ic_v3_24"), TEXT("ic_v4_24")};
	static const TCHAR* const SpeedLabels[5] = {TEXT("pausa"), TEXT("v1"), TEXT("v2"), TEXT("v3"), TEXT("v4")};
	for (int32 Index = 0; Index < 5; ++Index)
	{
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_velocidad"), [this, Index]()
		{
			if (Sim != nullptr)
			{
				Sim->SetSpeedMode(static_cast<EGalSimSpeed>(Index));
			}
		});
		Button->SetLabel(*WidgetTree, FString(), SpeedIcons[Index]);
		Button->SetToolTipText(LethesUi::Label(SpeedLabels[Index]));
		AddH(*Speeds, Button, 6.0f);
		SpeedButtons.Add(Button);
	}
}

void ULethesHudWidget::BuildBottom(UCanvasPanel& Root)
{
	// The wooden pieces of the bottom row (menus.md 4.2, demo-unreal.md 5.4): those of the demo on, the rest off
	// with their reason; Capas and Menu at the right end (game/Datos/interfaz.json "botones").
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UCanvasPanelSlot* RowSlot = Root.AddChildToCanvas(Row);
	RowSlot->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
	RowSlot->SetAlignment(FVector2D(0.0, 1.0));
	RowSlot->SetOffsets(FMargin(Margin, -8.0f, Margin, 60.0f));
	bool bRightEnd = false;
	for (const LethesUi::FBottomButton& Entry : LethesUi::BottomButtons())
	{
		if (!bRightEnd && (Entry.Id == FName(TEXT("capas")) || Entry.Id == FName(TEXT("menu"))))
		{
			bRightEnd = true;
			USpacer* Gap = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
			Gap->SetVisibility(ESlateVisibility::HitTestInvisible); // the world goes on being clickable between the buttons
			AddH(*Row, Gap, 0.0f, true);
		}
		const FName Id = Entry.Id;
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_abajo"), [this, Id]()
		{
			if (Id == FName(TEXT("llevar")))
			{
				if (Hud != nullptr)
				{
					Hud->LeadChosen();
				}
				return;
			}
			TogglePanel(Id);
		});
		Button->SetLabel(*WidgetTree, Entry.Text, *Entry.Icon, 17.0f);
		Button->SetToolTipText(FText::FromString(Entry.Key));
		Button->SetOn(Entry.bOn, Entry.Why);
		AddH(*Row, Button, 4.0f);
		BottomRow.Add(Button);
	}
}

void ULethesHudWidget::Refresh(UGalSimSubsystem& InSim, const FGalSimSnapshotPtr& Snapshot, double Now)
{
	Sim = &InSim;
	UpdateSpeeds(InSim);
	if (AnswerPanel != nullptr && AnswerUntil > 0.0 && Now > AnswerUntil)
	{
		AnswerUntil = 0.0;
		AnswerPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (!Snapshot.IsValid())
	{
		return;
	}
	const bool bNew = Snapshot != Shown;
	Shown = Snapshot;
	if (bNew)
	{
		UpdateTopBar(InSim, *Snapshot);
		TakeWarnings(*Snapshot);
		TakeAnswers(*Snapshot, Now);
		UpdatePanel(*Snapshot);
	}
	UpdateWarnings(Snapshot->Date.DaysElapsed);
	UpdateSheet(*Snapshot, Now);
}

void ULethesHudWidget::UpdateSpeeds(UGalSimSubsystem& InSim)
{
	const EGalSimSpeed Mode = InSim.GetSpeedMode();
	const bool bHeld = InSim.IsHeld();
	if (bSpeedsShown && Mode == ShownSpeed && bHeld == bShownHeld)
	{
		return;
	}
	bSpeedsShown = true;
	ShownSpeed = Mode;
	bShownHeld = bHeld;
	for (int32 Index = 0; Index < SpeedButtons.Num(); ++Index)
	{
		// While a card holds the clock, its speed stays lit and the pause too: the time waits, it has not hung.
		SpeedButtons[Index]->SetActive(static_cast<int32>(Mode) == Index || (bHeld && Index == static_cast<int32>(EGalSimSpeed::Paused)));
		SpeedButtons[Index]->SetOn(!InSim.IsLife(), LethesUi::LabelString(TEXT("sin_velocidades")));
	}
}

void ULethesHudWidget::UpdateTopBar(UGalSimSubsystem& InSim, const FGalSimSnapshot& Snapshot)
{
	const FGalSimReport& Report = Snapshot.Report;
	// The header of the report: "== <date> · <season> · dia N de la partida ==".
	if (Report.Header.Num() > 0)
	{
		const TArray<FString> Head = LethesUi::Parts(LethesUi::Unframe(Report.Header[0].Text));
		FString Date = Head.Num() > 0 ? Head[0] : FString();
		SeasonText->SetText(FText::FromString(Head.Num() > 1 ? LethesUi::Upper(Head[1]) : FString()));
		for (const FGalSimReportLine& Line : Report.Bar)
		{
			// "Tiempo de hoy: Seco. Manana viene viento." -> its first sentence, beside the date.
			const FString Weather = LethesUi::After(Line.Text, TEXT("Tiempo de hoy:"));
			if (!Weather.IsEmpty())
			{
				FString First = Weather;
				int32 Stop = INDEX_NONE;
				if (First.FindChar(TEXT('.'), Stop))
				{
					First = First.Left(Stop);
				}
				// A long one ("Llueve fuerte por la manana, por la tarde, en la velada y de noche") is cut with an
				// ellipsis, what falls without its hours if that is enough, so the line ends before the larder; the whole
				// sentence is the tooltip of the date.
				constexpr int32 LineChars = 40;
				const int32 Room = FMath::Max(LineChars - Date.Len() - 3, 8);
				DateText->SetToolTipText(FText::FromString(Weather));
				if (First.Len() > Room)
				{
					const int32 Hours = First.Find(TEXT(" por "));
					const int32 Space = Hours > 0 && Hours <= Room ? Hours : First.Left(Room).Find(TEXT(" "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
					First = First.Left(Space > 0 ? Space : Room).TrimEnd() + FString::Chr(static_cast<TCHAR>(0x2026));
				}
				Date += FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ") + First;
			}
		}
		DateText->SetText(FText::FromString(Date));
	}
	// "Despensa: 6 casas en ambar · juntandolo todo, ..." -> its first part, with the light of its colour word
	// (or, if it has none, of the worst food light of the houses).
	FString LarderWords;
	for (const FGalSimReportLine& Line : Report.Bar)
	{
		const FString Words = LethesUi::After(Line.Text, TEXT("Despensa:"));
		if (!Words.IsEmpty())
		{
			const TArray<FString> Pieces = LethesUi::Parts(Words);
			LarderWords = Pieces.Num() > 0 ? Pieces[0] : Words;
		}
	}
	if (Report.bValid)
	{
		FString Rest;
		int32 Light = LethesUi::LightOf(LarderWords, Rest);
		if (Light < 0)
		{
			Light = 2;
			for (const FGalSimLarderHouse& House : Snapshot.Larder)
			{
				if (House.Lights.Num() > 0 && House.Lights[0] < Light)
				{
					Light = House.Lights[0];
				}
			}
		}
		LarderText->SetText(FText::FromString(LarderWords));
		LarderLight->SetBrush(LethesUi::BrushSized(LethesUi::LightPiece(Light, false), 16.0f, 16.0f));
	}
	PeopleText->SetText(FText::AsNumber(Snapshot.People.Num()));

	// The command: rank in the text's words, the mean trust and, from the bar of the report, what the next rank
	// needs ("Prestigio: 30 · Te escuchan (confianza 54; «Te siguen» en 65)").
	if (Snapshot.Command.bValid)
	{
		RankText->SetText(FText::FromString(Snapshot.Command.RankLabel));
		TrustText->SetText(FText::AsNumber(Snapshot.Command.MeanTrust));
		PrestigeText->SetText(FText::AsNumber(Snapshot.Command.Prestige));
		FString Next;
		for (const FGalSimReportLine& Line : Report.Bar)
		{
			const FString Words = LethesUi::After(Line.Text, TEXT("Prestigio:"));
			int32 Semicolon = INDEX_NONE;
			if (!Words.IsEmpty() && Words.FindChar(TEXT(';'), Semicolon))
			{
				Next = Words.Mid(Semicolon + 1).TrimStartAndEnd();
				if (Next.EndsWith(TEXT(")")))
				{
					Next.LeftChopInline(1);
				}
			}
		}
		NextRankText->SetText(FText::FromString(Next));
	}

	// The next assembly, from the text's «asamblea»: "La proxima asamblea es el 21 de junio de 300 a. C. ..." -> "21 de
	// junio" (the year is that of the bar); else its first sentence.
	// On its eve, the line of the eve itself: "ASAMBLEA DE PRIMAVERA (manana) · puedes llevar ..." -> its first part.
	if (const FGalSimSheet* AssemblyPanel = FindSheet(Snapshot, EGalSimSheet::Assembly, 0))
	{
		const FString Line = AssemblyPanel->Lines.Num() > 0 ? AssemblyPanel->Lines[0] : FString();
		FString Day;
		const int32 Is = Line.Find(TEXT("es el "));
		const int32 Era = Line.Find(TEXT(" a. C."));
		if (Is != INDEX_NONE && Era > Is)
		{
			Day = Line.Mid(Is + 6, Era - Is - 6);
			const int32 Of = Day.Find(TEXT(" de "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (Of != INDEX_NONE)
			{
				Day = Day.Left(Of);
			}
		}
		FString Said = Line;
		TArray<FString> Eve = AssemblyPanel->Lines;
		for (const FGalSimReportLine& EveLine : Report.Eve)
		{
			Eve.Add(EveLine.Text);
		}
		for (const FString& Candidate : Eve)
		{
			if (Day.IsEmpty() && Candidate.TrimStart().StartsWith(TEXT("ASAMBLEA DE ")))
			{
				const TArray<FString> Pieces = LethesUi::Parts(Candidate);
				Day = Pieces.Num() > 0 ? Pieces[0].Mid(12) : FString();
				Said = Candidate.TrimStartAndEnd();
			}
		}
		AssemblyText->SetText(FText::FromString(Day));
		AssemblyText->SetToolTipText(FText::FromString(Said));
	}
}

// «... hasta la siega: «prestar Camalus Medamus»»: the order to type is a button of its card (ADR 0099).
static FString WithoutOrder(const FString& Words)
{
	const FString Quote = FString::Chr(static_cast<TCHAR>(0x00AB));
	for (const TCHAR* Verb : {TEXT("prestar "), TEXT("abrir-reserva "), TEXT("zona "), TEXT("encargo ")})
	{
		const int32 At = Words.Find(TEXT(": ") + Quote + Verb);
		if (At != INDEX_NONE)
		{
			return Words.Left(At) + TEXT(".");
		}
	}
	return Words;
}

void ULethesHudWidget::TakeWarnings(const FGalSimSnapshot& Snapshot)
{
	const FGalSimReport& Report = Snapshot.Report;
	if (Snapshot.GameNumber != ShownGame)
	{
		ShownGame = Snapshot.GameNumber; // another game: its chronicle starts again
		Chronicle.Reset();
		Warnings.Reset();
		ShownReport = -1;
	}
	if (!Report.bValid || Report.Number == ShownReport)
	{
		return;
	}
	ShownReport = Report.Number;
	const TArray<FString> Head = Report.Header.Num() > 0 ? LethesUi::Parts(LethesUi::Unframe(Report.Header[0].Text)) : TArray<FString>();
	const FString ReportDate = Head.Num() > 0 ? Head[0] : FString();
	TArray<FShownWarning> Asked;
	for (const FGalSimWarning& Warning : Snapshot.Warnings)
	{
		FShownWarning& Out = Asked.AddDefaulted_GetRef();
		Out.Date = ReportDate;
		Out.Text = WithoutOrder(Warning.Text);
		Out.Day = Warning.Day;
		Out.Cause = Warning.Cause;
		Out.Who = Warning.Who;
		Out.bAsks = Asks(Warning.Cause);
	}
	// The news of the day: "  - 22 de marzo de 300 a. C.: A la casa de ..." -> its date and its words. All go to
	// the chronicle (newest first); the last few that are not a warning already also come as warnings.
	TArray<FString> News;
	for (const FGalSimReportLine& Line : Report.News)
	{
		// The core gives each one without its dash; a story (a theft and what came of it) has its steps in lines below.
		const FString Trimmed = WithoutOrder(Line.Text.TrimStartAndEnd());
		News.Add(Trimmed.StartsWith(TEXT("- ")) ? Trimmed.Mid(2) : Trimmed);
		if (!News.Last().IsEmpty())
		{
			int32 Break = INDEX_NONE;
			if (News.Last().FindChar(TEXT('\n'), Break))
			{
				// As a warning, what it is about and its last step.
				TArray<FString> Steps;
				News.Last().ParseIntoArrayLines(Steps);
				News.Last() = Steps[0] + TEXT(" ") + Steps.Last().TrimStart();
			}
		}
	}
	TArray<FShownWarning> Fresh;
	for (int32 Index = News.Num() - 1; Index >= 0 && Fresh.Num() < NewsPerReport; --Index)
	{
		const FString& Line = News[Index];
		if (Line.IsEmpty() || !Report.News[Index].bShown)
		{
			continue;
		}
		FString Date = ReportDate;
		FString Words = Line;
		const int32 Era = Line.Find(TEXT("C.: "));
		if (Era != INDEX_NONE)
		{
			Date = Line.Left(Era + 2);
			Words = Line.Mid(Era + 4);
		}
		Words = WithoutOrder(Words);
		bool bTwice = false;
		for (const FShownWarning& Warning : Asked)
		{
			bTwice = bTwice || (!Warning.Text.IsEmpty() && (Words.Contains(Warning.Text) || Warning.Text.Contains(Words)));
		}
		if (bTwice)
		{
			continue;
		}
		FShownWarning Out;
		Out.Date = Date;
		Out.Text = Words;
		Out.Day = Report.News[Index].Day;
		Fresh.Insert(Out, 0); // in the order of the text
	}
	Fresh.Append(Asked); // the warnings of the text on top of the news (the list is shown from its end)
	Chronicle.Take(Report); // decision 0102: the Cronica keeps the news with what the core says of them
	for (FShownWarning& Warning : Fresh)
	{
		Warning.Number = ++WarningsMade;
		Warnings.Add(Warning);
	}
	WarningsDay = -1; // rebuild
}

void ULethesHudWidget::UpdateWarnings(int32 Today)
{
	// Out after a day of play, but those that ask for something (menus.md 4.1); then rebuilt only on change.
	const int32 Before = Warnings.Num();
	Warnings.RemoveAll([Today](const FShownWarning& Warning)
	{
		return Today > Warning.Day + (Warning.bAsks ? 3 : 1);
	});
	if (Before == Warnings.Num() && WarningsDay == Today)
	{
		return;
	}
	WarningsDay = Today;
	WarningsBox->ClearChildren();
	int32 Count = 0;
	for (int32 Index = Warnings.Num() - 1; Index >= 0 && Count < WarningsShown; --Index, ++Count)
	{
		const FShownWarning Warning = Warnings[Index];
		const int32 Number = Warning.Number;
		ULethesButton* Button = ULethesButton::MakeWith(*WidgetTree, LethesUi::BrushSized(TEXT("aviso_fondo"), 660.0f, Warning.bAsks ? 96.0f : 72.0f),
			LethesUi::BrushSized(TEXT("aviso_fondo"), 660.0f, Warning.bAsks ? 96.0f : 72.0f, FLinearColor(1.25f, 1.2f, 1.1f, 1.0f)),
			LethesUi::Color(TEXT("texto")), [this, Number]()
		{
			for (int32 Find = 0; Find < Warnings.Num(); ++Find)
			{
				if (Warnings[Find].Number == Number)
				{
					const FShownWarning Clicked = Warnings[Find];
					Warnings.RemoveAt(Find);
					WarningsDay = -1;
					if (Hud != nullptr)
					{
						Hud->OnWarning(Clicked.Cause, Clicked.Who);
					}
					return;
				}
			}
		});
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (Warning.bAsks)
		{
			UImage* Edge = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Edge->SetBrush(LethesUi::Brush(TEXT("aviso_filo_pide")));
			UHorizontalBoxSlot* EdgeSlot = Row->AddChildToHorizontalBox(Edge);
			EdgeSlot->SetVerticalAlignment(VAlign_Fill);
			EdgeSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}
		const float RingSize = Warning.bAsks ? 80.0f : 56.0f;
		UOverlay* Ring = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UImage* RingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		RingImage->SetBrush(LethesUi::BrushSized(Warning.bAsks ? TEXT("aviso_aro_pide") : TEXT("aviso_aro"), RingSize, RingSize));
		Ring->AddChildToOverlay(RingImage);
		UOverlaySlot* IconSlot = Ring->AddChildToOverlay(Icon(*WidgetTree, IconOf(Warning.Cause), RingSize * 0.5f, TEXT("texto")));
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
		AddH(*Row, Ring, 14.0f);
		UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		AddV(*Words, LethesUi::Text(*WidgetTree, LethesUi::Upper(Warning.Date), EFont::Title, 11.0f, TEXT("texto_suave"), false, 160), 2.0f);
		AddV(*Words, LethesUi::Text(*WidgetTree, Warning.Text, EFont::Phrase, Warning.bAsks ? 24.0f : 18.0f, TEXT("texto")));
		USizeBox* Width = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Width->SetWidthOverride(Warning.bAsks ? 560.0f : 590.0f);
		Width->SetContent(Words);
		AddH(*Row, Width);
		Button->SetContent(Row);
		AddV(*WarningsBox, Button, 6.0f);
	}
}

void ULethesHudWidget::Say(const FString& Words)
{
	AnswerText->SetText(FText::FromString(Words));
	AnswerPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	AnswerUntil = FApp::GetCurrentTime() + AnswerSeconds;
}

void ULethesHudWidget::TakeAnswers(const FGalSimSnapshot& Snapshot, double Now)
{
	for (const FGalSimAnswer& Answer : Snapshot.Answers)
	{
		if (Answer.Number <= AnswerSeen)
		{
			continue;
		}
		AnswerSeen = Answer.Number;
		LastAnswer = Answer;
		if (Answer.Command.StartsWith(TEXT("encargo")) && Snapshot.Cards.Cards.ContainsByPredicate([](const FGalSimCard& One) { return One.Source == EGalSimCardSource::ErrandAsk; }))
		{
			continue; // «¿A quién se lo pides?»: its card says it
		}
		if (Answer.Text.TrimStartAndEnd().IsEmpty())
		{
			continue; // refused by the layer (a word that moves the time): the log says it
		}
		TArray<FString> Lines;
		Answer.Text.TrimEnd().ParseIntoArrayLines(Lines, false);
		Lines.RemoveAll([](const FString& Line) { return LethesUi::IsTyped(Line); }); // what to type has its button here
		if (Lines.Num() == 0)
		{
			continue;
		}
		if (Panel == FName(TEXT("asamblea")) || Panel == FName(TEXT("zonas")))
		{
			AnswerPanel->SetVisibility(ESlateVisibility::Collapsed);
			continue; // these panels show it themselves (AddAnswer)
		}
		AnswerText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
		AnswerPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		AnswerUntil = Now + AnswerSeconds;
	}
}

const FGalSimSheet* ULethesHudWidget::FindSheet(const FGalSimSnapshot& Snapshot, EGalSimSheet Kind, int32 Id) const
{
	for (const FGalSimSheet& Sheet : Snapshot.Sheets)
	{
		if (Sheet.Key.Kind == Kind && Sheet.Key.Id == Id && Sheet.bValid)
		{
			return &Sheet;
		}
	}
	return nullptr;
}

FString ULethesHudWidget::PersonName(int32 Id) const
{
	if (Shown.IsValid())
	{
		for (const FGalSimPerson& Person : Shown->People)
		{
			if (Person.Id == Id)
			{
				return Person.Name;
			}
		}
	}
	return FString();
}

int32 ULethesHudWidget::ChronicleMyPerson() const
{
	// Xoan asked what «mi casa» is in El comun: the house of the person led; leading nobody, of the one followed.
	if (Shown.IsValid() && Sim != nullptr && Sim->IsLife() && Shown->Life.Person != 0)
	{
		return Shown->Life.Person;
	}
	return Hud != nullptr ? Hud->FollowedPerson() : 0;
}

void ULethesHudWidget::ChronicleForTest(FName What, int32 Index)
{
	if (What == FName(TEXT("filtro")))
	{
		ChronicleFilter = static_cast<ELethesChronicleFilter>(FMath::Clamp(Index, 0, 3));
	}
	else
	{
		const FLethesChronicleView View = ChronicleView();
		const FGalSimReportLine* Line = Chronicle.ShownForTest(Index, View, What == FName(TEXT("abrir")));
		UE_LOG(LogTemp, Display, TEXT("Lethes CRONICA: %s %d: %s"), *What.ToString(), Index, Line != nullptr ? *Line->Words : TEXT("(ninguna)"));
		if (Line != nullptr && What == FName(TEXT("ir")) && View.GoThere)
		{
			View.GoThere(*Line);
		}
	}
	PanelShownLines.Reset();
	if (Shown.IsValid())
	{
		UpdatePanel(*Shown);
	}
}

FLethesChronicleView ULethesHudWidget::ChronicleView()
{
	FLethesChronicleView View;
	View.Filter = ChronicleFilter;
	const int32 Person = ChronicleMyPerson();
	View.MyHouse = HouseOfPerson(Person);
	View.MyHouseOf = PersonName(Person);
	View.Choose = [this](ELethesChronicleFilter Filter)
	{
		ChronicleFilter = Filter;
		PanelShownLines.Reset();
		if (Shown.IsValid())
		{
			UpdatePanel(*Shown);
		}
	};
	View.GoThere = [this](const FGalSimReportLine& Line)
	{
		if (Hud != nullptr)
		{
			Hud->GoThere(Line.Who, Line.bWhoIsHouse, Line.Site, Line.Houses.Num() > 0 ? Line.Houses[0] : 0);
		}
	};
	View.Rebuild = [this]()
	{
		PanelShownLines.Reset();
		if (Shown.IsValid())
		{
			UpdatePanel(*Shown);
		}
	};
	return View;
}

int32 ULethesHudWidget::HouseOfPerson(int32 Id) const
{
	if (Shown.IsValid())
	{
		for (const FGalSimPerson& Person : Shown->People)
		{
			if (Person.Id == Id)
			{
				return Person.Household;
			}
		}
	}
	return 0;
}

TArray<FGalSimSheetKey> ULethesHudWidget::WatchedSheets() const
{
	TArray<FGalSimSheetKey> Keys;
	const auto Watch = [&Keys](EGalSimSheet Kind, int32 Id)
	{
		FGalSimSheetKey Key;
		Key.Kind = Kind;
		Key.Id = Id;
		Keys.Add(Key);
	};
	Watch(EGalSimSheet::Assembly, 0); // the date of the bar
	switch (SheetKind)
	{
		case ESheetShown::Person: Watch(EGalSimSheet::Person, SheetId); break;
		case ESheetShown::House: Watch(EGalSimSheet::House, SheetId); break;
		case ESheetShown::Herd: Watch(EGalSimSheet::Herd, SheetId); break;
		case ESheetShown::Work:
		{
			Watch(EGalSimSheet::Work, SheetId);
			// The hut's sheet also shows its house (Xoan's plate): the house of its owner.
			if (Shown.IsValid() && Shown->Works.IsValidIndex(SheetId - 1) && Shown->Works[SheetId - 1].OwnerPerson != 0)
			{
				const int32 House = HouseOfPerson(Shown->Works[SheetId - 1].OwnerPerson);
				if (House != 0)
				{
					Watch(EGalSimSheet::House, House);
				}
			}
			break;
		}
		default: break;
	}
	if (Panel == FName(TEXT("castro")))
	{
		const FName Shown_ = Tab.IsNone() ? FName(TEXT("casas")) : Tab;
		Watch(Shown_ == FName(TEXT("despensa")) ? EGalSimSheet::LarderPanel
			: Shown_ == FName(TEXT("ganado")) ? EGalSimSheet::HerdPanel
			: Shown_ == FName(TEXT("oficios")) ? EGalSimSheet::Skills
			: Shown_ == FName(TEXT("obras")) ? EGalSimSheet::Works : EGalSimSheet::PeoplePanel, 0);
	}
	else if (Panel == FName(TEXT("asamblea")))
	{
		Watch(EGalSimSheet::Orders, 0);
	}
	else if (Panel == FName(TEXT("zonas")))
	{
		const FName Shown_ = Tab.IsNone() ? FName(TEXT("zonas")) : Tab;
		Watch(Shown_ == FName(TEXT("monte")) ? EGalSimSheet::Mountain : Shown_ == FName(TEXT("plan")) ? EGalSimSheet::Plan
			: Shown_ == FName(TEXT("robos")) ? EGalSimSheet::Thefts : EGalSimSheet::Zones, 0);
	}
	return Keys;
}

void ULethesHudWidget::ShowSheet(EGalSimSheet Kind, int32 Id)
{
	switch (Kind)
	{
		case EGalSimSheet::Person: SheetKind = ESheetShown::Person; break;
		case EGalSimSheet::House: SheetKind = ESheetShown::House; break;
		case EGalSimSheet::Work: SheetKind = ESheetShown::Work; break;
		case EGalSimSheet::Herd: SheetKind = ESheetShown::Herd; break;
		default: CloseSheet(); return;
	}
	SheetId = Id;
	bAskingErrand = false;
	bGivingRole = false;
	SheetShownLines.Reset();
	SheetHeader->ClearChildren();
	SheetBody->ClearChildren();
	SheetFooter->ClearChildren();
	SheetPanel->SetVisibility(ESlateVisibility::Visible);
	HideMenu();
}

void ULethesHudWidget::CloseSheet()
{
	SheetKind = ESheetShown::None;
	SheetId = 0;
	SheetShownLines.Reset();
	SheetPanel->SetVisibility(ESlateVisibility::Collapsed);
	AskedAt = -1.0;
}

void ULethesHudWidget::AddLines(UVerticalBox& Box, const TArray<FString>& Lines, int32 From, bool bOnPaper)
{
	LethesUi::AddLines(*WidgetTree, Box, Lines, From, bOnPaper, [this, &Box](const FString& Line)
	{
		FString Question;
		FString Note;
		TArray<LethesUi::FTheftChoice> Choices;
		if (!LethesUi::TheftChoices(Line, Question, Choices, Note))
		{
			return false;
		}
		LethesUi::AddTheftChoices(*WidgetTree, Box, Line, TheftSaid, [this](const FString& Command)
		{
			LethesUi::SayTheft(TheftSaid, Command);
			Send(Command);
		});
		return true;
	});
}
void ULethesHudWidget::AddLarderTable(UVerticalBox& Box, const TArray<FString>& Lines)
{
	// «despensa» as the plate draws it: each house in a row, each figure with the light of the colour word the
	// text writes after it (each colour with its shape), the common stores above and the castro below. The
	// columns are those of the text's own header line; without it, the lines as they are.
	int32 HeaderLine = INDEX_NONE;
	for (int32 Index = 0; Index < Lines.Num() && HeaderLine == INDEX_NONE; ++Index)
	{
		const FString Trimmed = Lines[Index].TrimStart();
		if (Trimmed.StartsWith(TEXT("Casa ")) && Lines[Index].Contains(TEXT("Comida")) && Lines[Index].Contains(TEXT("Simiente")))
		{
			HeaderLine = Index;
		}
	}
	if (HeaderLine == INDEX_NONE)
	{
		AddLines(Box, Lines, 0);
		return;
	}
	const FString& Head = Lines[HeaderLine];
	TArray<int32> Starts;
	int32 From = 0;
	for (const TCHAR* Column : {TEXT("Casa"), TEXT("Comida"), TEXT("Ganado"), TEXT("Bellota"), TEXT("Simiente")})
	{
		const int32 At = Head.Find(Column, ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
		if (At == INDEX_NONE)
		{
			AddLines(Box, Lines, 0);
			return;
		}
		Starts.Add(At);
		From = At + 1;
	}
	static const float Widths[5] = {130.0f, 150.0f, 130.0f, 120.0f, 0.0f};
	const auto Cell = [this](const FString& Value, float Width, bool bLights) -> UWidget*
	{
		UVerticalBox* Pieces = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		TArray<FString> Parts;
		if (bLights)
		{
			Value.ParseIntoArray(Parts, TEXT("; "), true);
		}
		else
		{
			Parts.Add(Value);
		}
		for (const FString& Part : Parts)
		{
			FString Rest;
			const int32 Light = bLights ? LethesUi::LightOf(Part, Rest) : -1;
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (Light >= 0)
			{
				AddH(*Row, Icon(*WidgetTree, LethesUi::LightPiece(Light, false), 16.0f, TEXT("texto")), 8.0f);
			}
			AddH(*Row, LethesUi::Text(*WidgetTree, Light >= 0 ? Rest : Part.TrimStartAndEnd(), EFont::Body, 14.0f, TEXT("texto")), 0.0f, true);
			AddV(*Pieces, Row, 1.0f);
		}
		if (Width <= 0.0f)
		{
			return Pieces;
		}
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(Width);
		Size->SetContent(Pieces);
		return Size;
	};
	for (int32 Index = 0; Index < HeaderLine; ++Index)
	{
		// The title (with the harvest on the right) and «Comunes:» with the woodpile and the pile.
		const TArray<FString> Pieces = LethesUi::Runs(Lines[Index].TrimStart(), 3);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 Piece = 0; Piece < Pieces.Num(); ++Piece)
		{
			const bool bTitle = Index == 0 && Piece == 0;
			FString Rest;
			const int32 Light = LethesUi::LightOf(Pieces[Piece], Rest);
			if (Light >= 0)
			{
				AddH(*Row, Icon(*WidgetTree, LethesUi::LightPiece(Light, false), 16.0f, TEXT("texto")), 6.0f);
			}
			AddH(*Row, LethesUi::Text(*WidgetTree, Light >= 0 ? Rest : Pieces[Piece], bTitle ? EFont::Title : EFont::Body, bTitle ? 15.0f : 14.0f,
				bTitle ? TEXT("ocre") : TEXT("texto"), false, bTitle ? 120 : 0), 22.0f, Piece + 1 == Pieces.Num() && Index == 0);
		}
		AddV(Box, Row, 6.0f);
		if (Index == 0)
		{
			AddV(Box, Band(*WidgetTree), 6.0f);
		}
	}
	UHorizontalBox* Titles = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 Column = 0; Column < Starts.Num(); ++Column)
	{
		const int32 End = Column + 1 < Starts.Num() ? Starts[Column + 1] : Head.Len();
		AddH(*Titles, Cell(Head.Mid(Starts[Column], End - Starts[Column]).TrimStartAndEnd(), Widths[Column], false), 6.0f, Column == 4);
	}
	AddV(Box, Titles, 4.0f);
	for (int32 Index = HeaderLine + 1; Index < Lines.Num(); ++Index)
	{
		const FString& Line = Lines[Index];
		if (Line.TrimStart().StartsWith(TEXT("Castro")) || Line.Len() < Starts.Last())
		{
			AddV(Box, Band(*WidgetTree), 4.0f);
			AddLines(Box, {Line.TrimStart()}, 0);
			continue;
		}
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 Column = 0; Column < Starts.Num(); ++Column)
		{
			const int32 End = Column + 1 < Starts.Num() ? Starts[Column + 1] : Line.Len();
			AddH(*Row, Cell(Line.Mid(Starts[Column], End - Starts[Column]).TrimStartAndEnd(), Widths[Column], Column > 0), 6.0f, Column == 4);
		}
		AddV(Box, Row, 5.0f);
	}
	// The key of the lights, each colour with its shape (manifest "significa"; interfaz.json).
	UHorizontalBox* Key = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	static const TCHAR* const Meanings[3] = {TEXT("bajo_lo_justo"), TEXT("hasta_el_margen"), TEXT("por_encima")};
	for (int32 Light = 0; Light < 3; ++Light)
	{
		AddH(*Key, Icon(*WidgetTree, LethesUi::LightPiece(Light, false), 16.0f, TEXT("texto")), 6.0f);
		AddH(*Key, LethesUi::Text(*WidgetTree, LethesUi::LabelString(Meanings[Light]), EFont::Body, 13.0f, TEXT("texto_suave"), false), 22.0f);
	}
	AddV(Box, Band(*WidgetTree), 4.0f);
	AddV(Box, Key);
}

void ULethesHudWidget::UpdateSheet(const FGalSimSnapshot& Snapshot, double Now)
{
	if (SheetKind == ESheetShown::None)
	{
		return;
	}
	const EGalSimSheet Kind = SheetKind == ESheetShown::Person ? EGalSimSheet::Person
		: SheetKind == ESheetShown::House ? EGalSimSheet::House
		: SheetKind == ESheetShown::Work ? EGalSimSheet::Work : EGalSimSheet::Herd;
	const FGalSimSheet* Sheet = FindSheet(Snapshot, Kind, SheetId);
	if (Sheet == nullptr)
	{
		return; // not come yet (the worker publishes it at once) or gone (a death): what was shown stays
	}
	TArray<FString> Lines = Sheet->Lines;
	int32 HouseLinesFrom = INDEX_NONE;
	if (SheetKind == ESheetShown::Work && Snapshot.Works.IsValidIndex(SheetId - 1))
	{
		const int32 House = HouseOfPerson(Snapshot.Works[SheetId - 1].OwnerPerson);
		if (const FGalSimSheet* Owner = House != 0 ? FindSheet(Snapshot, EGalSimSheet::House, House) : nullptr)
		{
			HouseLinesFrom = Lines.Num();
			Lines.Append(Owner->Lines);
		}
	}
	if (Lines == SheetShownLines && !bFooterChanged)
	{
		return;
	}
	bFooterChanged = false;
	SheetShownLines = Lines;
	if (AskedAt > 0.0)
	{
		// U2 criterion 5: from the click to the sheet on screen (the next frame draws it).
		const double Ms = (Now - AskedAt) * 1000.0;
		SheetWorstMs = FMath::Max(SheetWorstMs, Ms);
		++SheetsMeasured;
		UE_LOG(LogTemp, Log, TEXT("Lethes U2-5: ficha en %.0f ms (la peor %.0f ms de %d; objetivo <= 200)"), Ms, SheetWorstMs, SheetsMeasured);
		AskedAt = -1.0;
	}
	SheetHeader->ClearChildren();
	SheetBody->ClearChildren();
	SheetFooter->ClearChildren();

	// The head: the ring of the portrait (with the icon of what it is, until there are portraits), the small
	// eyebrow, the title and what follows it, all cut from the first line of the text.
	FString Eyebrow;
	FString Title;
	FString Under;
	int32 BodyFrom = 1;
	const FString First = Lines.Num() > 0 ? Lines[0].TrimStartAndEnd() : FString();
	if (SheetKind == ESheetShown::Work)
	{
		// "Cabana de postes y barro · obra 5 · casa de Boutius [59] · empezada antes de la salida"
		const TArray<FString> Parts = LethesUi::Parts(First);
		Title = Parts.Num() > 0 ? Parts[0] : First;
		Eyebrow = Parts.Num() > 1 ? Parts[1] : FString();
		for (int32 Index = 2; Index < Parts.Num(); ++Index)
		{
			Under += (Under.IsEmpty() ? FString() : FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ")) + Parts[Index];
		}
	}
	else if (SheetKind == ESheetShown::Herd)
	{
		// "EL GANADO · Castrolandin (...)" and, last, "  Casa de Boutius [59]: 2 vacas, ..."
		const TArray<FString> Parts = LethesUi::Parts(First);
		Eyebrow = Parts.Num() > 0 ? Parts[0] : First;
		const FString Last = Lines.Num() > 1 ? Lines.Last().TrimStartAndEnd() : FString();
		int32 Colon = INDEX_NONE;
		Title = Last.FindChar(TEXT(':'), Colon) ? Last.Left(Colon) : Last;
		Under = Colon != INDEX_NONE ? Last.Mid(Colon + 1).TrimStartAndEnd() : FString();
		Lines.Pop();
		if (Lines.Num() > 0 && Lines.Last().TrimStartAndEnd().EndsWith(TEXT(":")))
		{
			Lines.Pop(); // "Casas:"
		}
	}
	else
	{
		// "Boutius [59], hombre de 30; pareja de ..." / "Casa de Boutius [59] (vota ...) · ganado: ..."
		int32 Cut = First.Find(SheetKind == ESheetShown::House ? TEXT(" (") : TEXT(", "));
		if (Cut == INDEX_NONE)
		{
			Cut = First.Len();
		}
		Title = First.Left(Cut);
		Under = First.Mid(Cut).TrimStartAndEnd();
		if (Under.StartsWith(TEXT(",")))
		{
			Under = Under.Mid(1).TrimStart();
		}
	}
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UOverlay* Ring = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UImage* RingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	RingImage->SetBrush(LethesUi::BrushSized(TEXT("ficha_retrato_aro"), 96.0f, 96.0f));
	Ring->AddChildToOverlay(RingImage);
	const TCHAR* What = SheetKind == ESheetShown::Person ? TEXT("ic_gente") : SheetKind == ESheetShown::Herd ? TEXT("ob_oveja") : TEXT("ic_castro");
	UOverlaySlot* WhatSlot = Ring->AddChildToOverlay(Icon(*WidgetTree, What, 44.0f, TEXT("texto_suave")));
	WhatSlot->SetHorizontalAlignment(HAlign_Center);
	WhatSlot->SetVerticalAlignment(VAlign_Center);
	const FGalSimPerson* Sitter = SheetKind == ESheetShown::Person ? Snapshot.People.FindByPredicate([this](const FGalSimPerson& One) { return One.Id == SheetId; }) : nullptr;
	AddH(*Head, Sitter != nullptr ? LethesUi::Portrait(*WidgetTree, Sitter->Id, Sitter->bMale, Sitter->AgeYears, 96.0f) : static_cast<UWidget*>(Ring), 14.0f);
	UVerticalBox* Names = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (!Eyebrow.IsEmpty())
	{
		AddV(*Names, LethesUi::Text(*WidgetTree, Eyebrow, EFont::Title, 12.0f, TEXT("ocre"), false, 160), 2.0f);
	}
	AddV(*Names, LethesUi::Text(*WidgetTree, Title, EFont::Title, 24.0f, TEXT("texto"), true, 40), 2.0f);
	if (!Under.IsEmpty())
	{
		AddV(*Names, LethesUi::Text(*WidgetTree, Under, EFont::Body, 13.0f, TEXT("texto_suave")));
	}
	AddH(*Head, Names, 0.0f, true);
	AddV(*SheetHeader, Head, 6.0f);

	// The body: the rest of the text; in a work, the bar of its progress from the data (the "Avance" and "para
	// entrar a vivir" of its line) and then the people of its house.
	TArray<FString> Together; // written at once: a table is of several lines
	const auto Flush = [this, &Together]()
	{
		AddLines(*SheetBody, Together, 0);
		Together.Reset();
	};
	for (int32 Index = BodyFrom; Index < Lines.Num(); ++Index)
	{
		if (Index == HouseLinesFrom)
		{
			Flush();
			AddV(*SheetBody, Band(*WidgetTree), 6.0f);
		}
		Together.Add(Lines[Index]);
		if (SheetKind == ESheetShown::Work && Lines[Index].TrimStart().StartsWith(TEXT("Estado:")) && Snapshot.Works.IsValidIndex(SheetId - 1))
		{
			Flush();
			const FGalSimWork& Work = Snapshot.Works[SheetId - 1];
			const float Width = SheetWidth - 60.0f;
			UCanvasPanel* Meter = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
			UImage* Back = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Back->SetBrush(LethesUi::BrushSized(TEXT("medidor_fondo"), Width, 12.0f));
			UCanvasPanelSlot* BackSlot = Meter->AddChildToCanvas(Back);
			BackSlot->SetPosition(FVector2D(0.0, 5.0));
			BackSlot->SetSize(FVector2D(Width, 12.0));
			UImage* Fill = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			const float Done = FMath::Clamp(Work.Progress, 0.0f, 1.0f) * Width;
			Fill->SetBrush(LethesUi::BrushSized(TEXT("medidor_relleno"), FMath::Max(Done, 12.0f), 12.0f));
			UCanvasPanelSlot* FillSlot = Meter->AddChildToCanvas(Fill);
			FillSlot->SetPosition(FVector2D(0.0, 5.0));
			FillSlot->SetSize(FVector2D(FMath::Max(Done, 12.0f), 12.0));
			UImage* Mark = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Mark->SetBrush(LethesUi::Brush(TEXT("medidor_marca")));
			UCanvasPanelSlot* MarkSlot = Meter->AddChildToCanvas(Mark);
			MarkSlot->SetPosition(FVector2D(FMath::Clamp(Work.HabitableProgress, 0.0f, 1.0f) * Width - 3.0f, 0.0));
			MarkSlot->SetSize(FVector2D(6.0, 22.0));
			USizeBox* MeterSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			MeterSize->SetHeightOverride(24.0f);
			MeterSize->SetContent(Meter);
			AddV(*SheetBody, MeterSize, 8.0f);
		}
	}
	Flush();

	UWrapBox* Buttons = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass()); // what does not fit goes below
	AddSheetButtons(*Buttons, Snapshot);
	AddV(*SheetFooter, Band(*WidgetTree), 6.0f);
	AddV(*SheetFooter, Buttons);
}

void ULethesHudWidget::AddSheetButtons(UWrapBox& Row, const FGalSimSnapshot& Snapshot)
{
	const int32 Id = SheetId;
	if (SheetKind == ESheetShown::Person && bAskingErrand)
	{
		AddErrands(Row, Snapshot);
		return;
	}
	if (SheetKind == ESheetShown::Person && bGivingRole)
	{
		AddRoles(Row);
		return;
	}
	const auto Button = [this, &Row](const TCHAR* Family, const TCHAR* LabelKey, TFunction<void()> Do, bool bOn = true, const TCHAR* Why = nullptr)
	{
		ULethesButton* Made = ULethesButton::Make(*WidgetTree, Family, MoveTemp(Do));
		Made->SetLabel(*WidgetTree, LethesUi::LabelString(LabelKey), nullptr, 14.0f);
		Made->SetOn(bOn, Why != nullptr ? LethesUi::LabelString(Why) : FString());
		if (UWrapBoxSlot* PieceSlot = Row.AddChildToWrapBox(Made))
		{
			PieceSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 4.0f));
		}
	};
	// The house that owns a work, and the dwelling of a house (its open work of the "house" class).
	int32 OwnerHouse = 0;
	if (SheetKind == ESheetShown::Work && Snapshot.Works.IsValidIndex(Id - 1))
	{
		OwnerHouse = HouseOfPerson(Snapshot.Works[Id - 1].OwnerPerson);
	}
	int32 Dwelling = 0;
	if (SheetKind == ESheetShown::House || SheetKind == ESheetShown::Herd)
	{
		for (const FGalSimWork& Work : Snapshot.Works)
		{
			if (Work.Status != EGalSimWorkStatus::Closed && Work.WorkClass == 0 && Work.OwnerPerson != 0 && HouseOfPerson(Work.OwnerPerson) == Id)
			{
				Dwelling = Work.Id;
			}
		}
	}
	switch (SheetKind)
	{
		case ESheetShown::Person:
		{
			const int32 House = HouseOfPerson(Id);
			Button(TEXT("boton_principal"), TEXT("seguir_camara"), [this, Id]() { if (Hud != nullptr) { Hud->Follow(Id); } });
			Button(TEXT("boton_secundario"), TEXT("su_casa"), [this, House]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::House, House); } }, House != 0);
			Button(TEXT("boton_secundario"), TEXT("encargar"), [this]() { bAskingErrand = true; bFooterChanged = true; });
			Button(TEXT("boton_secundario"), TEXT("papel"), [this]() { bGivingRole = true; bFooterChanged = true; });
			// The work of her house that is going on: she can be the one who leads it.
			const FGalSimWork* Work = House == 0 ? nullptr : Snapshot.Works.FindByPredicate([this, House](const FGalSimWork& One)
			{
				return One.Status != EGalSimWorkStatus::Closed && One.Status != EGalSimWorkStatus::Finished && One.OwnerPerson != 0 && HouseOfPerson(One.OwnerPerson) == House;
			});
			if (Work != nullptr)
			{
				const int32 WorkId = Work->Id;
				Button(TEXT("boton_secundario"), TEXT("dirigir_obra"), [this, Id, WorkId]() { Send(FString::Printf(TEXT("dirige %d %d"), WorkId, Id)); });
			}
			Button(TEXT("boton_secundario"), TEXT("llevar"), [this, Id]() { if (Hud != nullptr) { Hud->Lead(Id); } });
			break;
		}
		case ESheetShown::House:
			Button(TEXT("boton_principal"), TEXT("mirar"), [this, Id]() { if (Hud != nullptr) { Hud->FocusOn(EGalSimSheet::House, Id); } });
			Button(TEXT("boton_secundario"), TEXT("su_rebano"), [this, Id]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::Herd, Id); } });
			Button(TEXT("boton_secundario"), TEXT("su_cabana"), [this, Dwelling]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::Work, Dwelling); } },
				Dwelling != 0);
			break;
		case ESheetShown::Work:
			Button(TEXT("boton_principal"), TEXT("mirar"), [this, Id]() { if (Hud != nullptr) { Hud->FocusOn(EGalSimSheet::Work, Id); } });
			Button(TEXT("boton_secundario"), TEXT("su_casa"), [this, OwnerHouse]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::House, OwnerHouse); } },
				OwnerHouse != 0);
			if (Snapshot.Works.IsValidIndex(Id - 1) && Snapshot.Works[Id - 1].Status != EGalSimWorkStatus::Closed && Snapshot.Works[Id - 1].Status != EGalSimWorkStatus::Finished)
			{
				const bool bStopped = Snapshot.Works[Id - 1].bPaused;
				Button(TEXT("boton_secundario"), TEXT("obra_prisa"), [this, Id]() { Send(FString::Printf(TEXT("prioridad %d urgente"), Id)); });
				Button(TEXT("boton_secundario"), TEXT("obra_calma"), [this, Id]() { Send(FString::Printf(TEXT("prioridad %d calma"), Id)); });
				Button(TEXT("boton_secundario"), bStopped ? TEXT("obra_seguir") : TEXT("obra_parar"),
					[this, Id, bStopped]() { Send(FString::Printf(TEXT("%s %d"), bStopped ? TEXT("seguir-obra") : TEXT("pausar"), Id)); });
			}
			break;
		case ESheetShown::Herd:
			Button(TEXT("boton_principal"), TEXT("mirar"), [this, Id]() { if (Hud != nullptr) { Hud->FocusOn(EGalSimSheet::House, Id); } });
			Button(TEXT("boton_secundario"), TEXT("su_casa"), [this, Id]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::House, Id); } });
			break;
		default:
			break;
	}
	Button(TEXT("boton_secundario"), TEXT("que_se_sabe"), []() {}, false, TEXT("sin_codice"));
	Button(TEXT("boton_secundario"), TEXT("cerrar"), [this]() { CloseSheet(); });
}

// Her part if they come to steal (order 801): only those that do something today; the text answers whether she takes it.
void ULethesHudWidget::AddRoles(UWrapBox& Row)
{
	const auto Add = [this, &Row](const TCHAR* Family, const TCHAR* LabelKey, TFunction<void()> Do)
	{
		ULethesButton* Made = ULethesButton::Make(*WidgetTree, Family, MoveTemp(Do));
		Made->SetLabel(*WidgetTree, LethesUi::LabelString(LabelKey), nullptr, 14.0f);
		if (UWrapBoxSlot* PieceSlot = Row.AddChildToWrapBox(Made))
		{
			PieceSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 4.0f));
		}
	};
	const int32 Id = SheetId;
	const auto Role = [this, &Add, Id](const TCHAR* LabelKey, const TCHAR* Word)
	{
		const FString Command = FString::Printf(TEXT("papel %d %s"), Id, Word);
		Add(TEXT("boton_secundario"), LabelKey, [this, Command]() { Send(Command); bGivingRole = false; bFooterChanged = true; });
	};
	Role(TEXT("papel_encabeza"), TEXT("encabeza"));
	Role(TEXT("papel_salen"), TEXT("salen"));
	Role(TEXT("papel_vigia"), TEXT("vigia"));
	Role(TEXT("papel_cura"), TEXT("cura"));
	Role(TEXT("papel_avisa"), TEXT("avisa"));
	Role(TEXT("papel_defecto"), TEXT("defecto"));
	Add(TEXT("boton_cinta"), TEXT("volver"), [this]() { bGivingRole = false; bFooterChanged = true; });
}

// What can be asked of her, each errand with its place: grey what she would surely refuse, with her own words.
void ULethesHudWidget::AddErrands(UWrapBox& Row, const FGalSimSnapshot& Snapshot)
{
	const int32 Id = SheetId;
	const FGalSimSheet* Sheet = FindSheet(Snapshot, EGalSimSheet::Person, Id);
	const auto Add = [&Row](UWidget* Made)
	{
		if (UWrapBoxSlot* PieceSlot = Row.AddChildToWrapBox(Made))
		{
			PieceSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 4.0f));
		}
		return Cast<UWrapBoxSlot>(Made->Slot);
	};
	if (UWrapBoxSlot* Whole = Add(LethesUi::DaysRow(*WidgetTree, ErrandDays, [this](int32 Days) { ErrandDays = Days; bFooterChanged = true; })))
	{
		Whole->SetFillEmptySpace(true);
		Whole->SetNewLine(true);
	}
	for (int32 Index = 0; Index < Snapshot.Zones.Errands.Num(); ++Index)
	{
		const FGalSimErrand& Errand = Snapshot.Zones.Errands[Index];
		const FString No = Sheet != nullptr && Sheet->ErrandNo.IsValidIndex(Index) ? Sheet->ErrandNo[Index] : FString();
		const FString Asked = Errand.Command;
		ULethesButton* Made = ULethesButton::Make(*WidgetTree, TEXT("boton_secundario"), [this, Id, Asked]()
		{
			Send(FString::Printf(TEXT("encargo %d %s %d"), Id, *Asked, ErrandDays));
			bAskingErrand = false;
			bFooterChanged = true;
		});
		Made->SetLabel(*WidgetTree, Errand.Name, nullptr, 14.0f);
		Made->SetOn(No.IsEmpty(), No);
		Add(Made);
	}
	ULethesButton* Back = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this]() { bAskingErrand = false; bFooterChanged = true; });
	Back->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("volver")), nullptr, 14.0f);
	Add(Back);
}

void ULethesHudWidget::TogglePanel(FName InPanel)
{
	if (InPanel == FName(TEXT("menu")))
	{
		ShowGameMenu();
		return;
	}
	if (InPanel.IsNone() || InPanel == Panel)
	{
		ClosePanels();
		return;
	}
	bool bKnown = false;
	for (const LethesUi::FBottomButton& Entry : LethesUi::BottomButtons())
	{
		bKnown = bKnown || (Entry.Id == InPanel && Entry.bOn);
	}
	if (!bKnown)
	{
		return;
	}
	Panel = InPanel;
	Tab = NAME_None;
	PanelShownLines.Reset();
	PanelShownDay = -1;
	BuildPanelHeader();
	LeftPanel->SetVisibility(ESlateVisibility::Visible);
	CommandRow->SetVisibility(Panel == FName(TEXT("zonas")) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	const TArray<LethesUi::FBottomButton>& Entries = LethesUi::BottomButtons();
	for (int32 Index = 0; Index < BottomRow.Num() && Index < Entries.Num(); ++Index)
	{
		BottomRow[Index]->SetActive(Entries[Index].Id == Panel);
	}
	if (Shown.IsValid())
	{
		UpdatePanel(*Shown);
	}
}

void ULethesHudWidget::OpenAt(FName InPanel, FName InTab)
{
	if (Panel != InPanel)
	{
		TogglePanel(InPanel);
	}
	ShowTab(InTab);
}

bool ULethesHudWidget::IsOverPanel() const
{
	return !Panel.IsNone() && LeftPanel != nullptr && LeftPanel->IsHovered();
}

void ULethesHudWidget::ClosePanels()
{
	Panel = NAME_None;
	Tab = NAME_None;
	LeftPanel->SetVisibility(ESlateVisibility::Collapsed);
	for (ULethesButton* Button : BottomRow)
	{
		Button->SetActive(false);
	}
}

void ULethesHudWidget::BuildPanelHeader()
{
	LeftHeader->ClearChildren();
	// Its title (the label of its button) and, for the castro and the zones, its tabs (Xoan's plate).
	FString Title;
	FString IconName = TEXT("ic_castro");
	for (const LethesUi::FBottomButton& Entry : LethesUi::BottomButtons())
	{
		if (Entry.Id == Panel)
		{
			Title = Entry.Text;
			IconName = Entry.Icon;
		}
	}
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddH(*Head, Icon(*WidgetTree, *IconName, 22.0f, TEXT("ocre")), 10.0f);
	AddH(*Head, LethesUi::Text(*WidgetTree, Title, EFont::Title, 16.0f, TEXT("ocre"), false, 120), 0.0f, true);
	ULethesButton* Close = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this]() { ClosePanels(); });
	Close->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("cerrar")), nullptr, 13.0f);
	AddH(*Head, Close);
	AddV(*LeftHeader, Head, 6.0f);
	if (Panel == FName(TEXT("castro")))
	{
		AddTabs(*LeftHeader, {FName(TEXT("casas")), FName(TEXT("despensa")), FName(TEXT("ganado")), FName(TEXT("oficios")), FName(TEXT("obras"))});
	}
	else if (Panel == FName(TEXT("zonas")))
	{
		AddTabs(*LeftHeader, {FName(TEXT("zonas")), FName(TEXT("monte")), FName(TEXT("plan")), FName(TEXT("robos"))});
	}
	AddV(*LeftHeader, Band(*WidgetTree), 4.0f);
}

void ULethesHudWidget::ShowTab(FName Name)
{
	Tab = Name;
	PanelShownLines.Reset();
	BuildPanelHeader();
	if (Shown.IsValid())
	{
		UpdatePanel(*Shown);
	}
}

void ULethesHudWidget::AddTabs(UVerticalBox& Box, const TArray<FName>& Tabs)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const FName Current = Tab.IsNone() && Tabs.Num() > 0 ? Tabs[0] : Tab;
	for (const FName& Name : Tabs)
	{
		const bool bOn = Name == Current;
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		ULethesButton* Button = ULethesButton::MakeWith(*WidgetTree, None, None, LethesUi::Color(bOn ? TEXT("texto") : TEXT("texto_suave")), [this, Name]() { ShowTab(Name); });
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Column->SetVisibility(ESlateVisibility::HitTestInvisible);
		AddV(*Column, LethesUi::Text(*WidgetTree, LethesUi::LabelString(*Name.ToString()), EFont::Body, 17.0f, bOn ? TEXT("texto") : TEXT("texto_suave"), false), 3.0f);
		UImage* Under = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Under->SetBrush(LethesUi::Brush(TEXT("pestana_activa"), LethesUi::Color(TEXT("ocre"))));
		Under->SetVisibility(bOn ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		AddV(*Column, Under);
		Button->SetContent(Column);
		AddH(*Row, Button, 26.0f);
	}
	AddV(Box, Row, 4.0f);
}

void ULethesHudWidget::AddAssembly(UVerticalBox& Box, const TArray<FString>& Lines, const FGalSimSnapshot& Snapshot)
{
	const FString Dot = FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ");
	// ADR 0099: with the card of the goal on the queue its lines are only read here, and one button opens the card (the
	// core composes «meta <n>»); without it, a button for each goal as before.
	const bool bGoalCard = Snapshot.Cards.Cards.ContainsByPredicate([](const FGalSimCard& One) { return One.Source == EGalSimCardSource::Goal; });
	bool bGoalButton = false;
	bool bGoals = false;     // under "META DEL ANO ...": "      1) techo para todas las casas ..."
	bool bProposal = false;  // under "  techo . ?Techo o campo primero?": its options
	TArray<FString> Plain;   // together, so that the tables keep their columns
	for (const FString& Line : Lines)
	{
		const FString Trimmed = Line.TrimStart();
		const int32 Indent = Line.Len() - Trimmed.Len();
		if (LethesUi::IsTyped(Line))
		{
			bGoals = false;
			bProposal = false;
			continue;
		}
		if (Indent <= 2)
		{
			bGoals = Trimmed.StartsWith(TEXT("META DEL A"), ESearchCase::CaseSensitive);
			bProposal = Snapshot.Proposals.ContainsByPredicate([&Trimmed, &Dot](const FGalSimProposal& One) { return Trimmed.StartsWith(One.Key + Dot, ESearchCase::CaseSensitive); });
		}
		if (bProposal)
		{
			continue;
		}
		if (bGoals && bGoalCard && Indent <= 2 && !bGoalButton) // its heading, then the button
		{
			bGoalButton = true;
			Plain.Add(Line);
			AddLines(Box, Plain, 0);
			Plain.Reset();
			ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta_principal"), [this]() { if (Hud != nullptr) { Hud->OpenCard(EGalSimCardSource::Goal); } });
			Button->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("decidir")), TEXT("ic_concordia"), 13.0f);
			AddV(Box, Button, 4.0f)->SetHorizontalAlignment(HAlign_Left);
			continue;
		}
		int32 Close = INDEX_NONE;
		if (!bGoals || bGoalCard || Indent <= 2 || !Trimmed.FindChar(TEXT(')'), Close) || Close > 8)
		{
			Plain.Add(Line);
			continue;
		}
		AddLines(Box, Plain, 0);
		Plain.Reset();
		const FString Command = TEXT("meta ") + Trimmed.Left(Close);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Row, LethesUi::Text(*WidgetTree, Trimmed.Mid(Close + 1).TrimStart(), EFont::Body, 14.0f, TEXT("texto")), 8.0f, true);
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Command]() { Send(Command); });
		Button->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("elegir_meta")), nullptr, 13.0f);
		AddH(*Row, Button, 4.0f);
		AddV(Box, Row, 3.0f)->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 3.0f));
	}
	AddLines(Box, Plain, 0);
}

void ULethesHudWidget::AddProposals(UVerticalBox& Box, const FGalSimSnapshot& Snapshot)
{
	// The catalogue of the next assembly (asamblea.json, block 4): each proposal in season with its options as the
	// text names them («·» the one of always), and the three commands of the text (menus.md 4.3): probe (read
	// only), propose, insist.
	for (const FGalSimProposal& Proposal : Snapshot.Proposals)
	{
		if (!Proposal.bInSeason)
		{
			continue;
		}
		AddV(Box, LethesUi::Text(*WidgetTree, Proposal.Name, EFont::Title, 15.0f, TEXT("ocre"), true, 60), 4.0f);
		// ADR 0099: a proposal whose card is on the queue is proposed from the card (the core composes «proponer <clave>
		// <letra>»), with its probe and «Insistir» there too (P1804); before they are opened, from tomorrow's assembly.
		// Without a card (not the eve, or already decided today) it is proposed here as before.
		const int32 Kind = Proposal.Kind;
		const bool bCard = Snapshot.Cards.Cards.ContainsByPredicate([Kind](const FGalSimCard& One)
		{
			return ((One.Source == EGalSimCardSource::Proposal || One.Source == EGalSimCardSource::Step) && One.Subject == Kind) || One.Source == EGalSimCardSource::Assembly;
		});
		if (bCard)
		{
			ULethesButton* Open = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta_principal"), [this, Kind]() { if (Hud != nullptr) { Hud->OpenCard(EGalSimCardSource::Proposal, Kind); } });
			Open->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("decidir")), TEXT("ic_asamblea"), 13.0f);
			AddV(Box, Open, 4.0f)->SetHorizontalAlignment(HAlign_Left);
		}
		for (int32 Option = 0; Option < Proposal.Letters.Num() && Option < Proposal.OptionTexts.Num(); ++Option)
		{
			const FString Words = Proposal.Key + TEXT(" ") + Proposal.Letters[Option];
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			const FString Marker = Option == Proposal.DefaultOption ? FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ") : FString(TEXT("  "));
			AddH(*Row, LethesUi::Text(*WidgetTree, Marker + Proposal.Letters[Option] + TEXT(") ") + Proposal.OptionTexts[Option], EFont::Body, 14.0f,
				TEXT("texto")), 8.0f, true);
			for (const TCHAR* Verb : {TEXT("sondear"), TEXT("proponer"), TEXT("insistir")})
			{
				const bool bInsist = FCString::Strcmp(Verb, TEXT("insistir")) == 0;
				if (bCard)
				{
					break; // the card does the three (one button above, for the whole proposal)
				}
				const FString Command = bInsist ? TEXT("proponer ") + Words + TEXT(" insistir") : FString(Verb) + TEXT(" ") + Words;
				ULethesButton* Button = ULethesButton::Make(*WidgetTree, FCString::Strcmp(Verb, TEXT("proponer")) == 0 ? TEXT("boton_cinta_principal")
					: TEXT("boton_cinta"), [this, Command]() { Send(Command); });
				Button->SetLabel(*WidgetTree, LethesUi::LabelString(Verb), nullptr, 13.0f);
				AddH(*Row, Button, 4.0f);
			}
			AddV(Box, Row, 3.0f);
		}
		AddV(Box, WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass()), 8.0f);
	}
}

void ULethesHudWidget::PickTheft(const FString& Theft, FName Verb, const FString& Neighbour)
{
	PickedTheft = Theft;
	PickedVerb = Verb;
	PickedNeighbour = Neighbour;
	PanelShownLines.Reset();
	if (Shown.IsValid())
	{
		UpdatePanel(*Shown);
	}
}

void ULethesHudWidget::AddThefts(UVerticalBox& Box, const TArray<FString>& Lines, const FGalSimSnapshot& Snapshot)
{
	LethesUi::FTheftDesk Desk;
	Desk.Pick = {PickedTheft, PickedVerb, PickedNeighbour};
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.AgeYears >= TheftAskAge) // the text says no to the others who cannot go, and why
		{
			Desk.Goers.Emplace(Person.Id, Person.Name);
		}
	}
	Desk.Choose = [this](const LethesUi::FTheftPick& Pick) { PickTheft(Pick.Theft, Pick.Verb, Pick.Neighbour); };
	Desk.Send = [this](const FString& Command) { Send(Command); };
	Desk.AddLines = [this, &Box](const TArray<FString>& Plain) { AddLines(Box, Plain, 0); };
	LethesUi::AddThefts(*WidgetTree, Box, Lines, Desk);
}

void ULethesHudWidget::AddAnswer(UVerticalBox& Box)
{
	if (LastAnswer.Number == 0 || LastAnswer.Text.TrimStartAndEnd().IsEmpty())
	{
		return;
	}
	AddV(Box, Band(*WidgetTree), 4.0f);
	AddV(Box, LethesUi::Text(*WidgetTree, TEXT("> ") + LastAnswer.Command, EFont::Mono, 12.0f, TEXT("texto_suave"), true), 4.0f);
	TArray<FString> Lines;
	LastAnswer.Text.ParseIntoArrayLines(Lines, false);
	AddLines(Box, Lines, 0);
}

void ULethesHudWidget::UpdatePanel(const FGalSimSnapshot& Snapshot)
{
	if (Panel.IsNone())
	{
		return;
	}
	if (TheftSaidDay != Snapshot.Date.DaysElapsed)
	{
		TheftSaidDay = Snapshot.Date.DaysElapsed;
		TheftSaid.Reset();
	}
	// What the panel shows now, as text: rebuilt only when it changes (the text's lines, the answer, the day).
	TArray<FString> Now;
	const FGalSimReport& Report = Snapshot.Report;
	const auto Take = [&Snapshot, &Now, this](EGalSimSheet Kind)
	{
		if (const FGalSimSheet* Sheet = FindSheet(Snapshot, Kind, 0))
		{
			Now.Append(Sheet->Lines);
		}
	};
	const auto Lines = [](const TArray<FGalSimReportLine>& Part)
	{
		TArray<FString> Out;
		for (const FGalSimReportLine& Line : Part)
		{
			Out.Add(Line.Text);
		}
		return Out;
	};
	const FName Current = Tab;
	if (Panel == FName(TEXT("castro")))
	{
		const FName Which = Current.IsNone() ? FName(TEXT("casas")) : Current;
		Take(Which == FName(TEXT("despensa")) ? EGalSimSheet::LarderPanel : Which == FName(TEXT("ganado")) ? EGalSimSheet::HerdPanel
			: Which == FName(TEXT("oficios")) ? EGalSimSheet::Skills : Which == FName(TEXT("obras")) ? EGalSimSheet::Works : EGalSimSheet::PeoplePanel);
	}
	else if (Panel == FName(TEXT("asamblea")))
	{
		Now.Append(Lines(Report.Eve));
		Now.Append(Lines(Report.Assembly));
		Take(EGalSimSheet::Assembly);
		Take(EGalSimSheet::Orders);
		for (const FGalSimProposal& Proposal : Snapshot.Proposals)
		{
			Now.Add(Proposal.bInSeason ? Proposal.Key : FString());
		}
	}
	else if (Panel == FName(TEXT("zonas")))
	{
		// The stop of the day (a theft, the sites of the huts) comes first in Zonas; in Monte and Plan it can fill
		// the whole panel, so there it goes below what the tab is for.
		const FName Which = Current.IsNone() ? FName(TEXT("zonas")) : Current;
		const bool bStopFirst = Which == FName(TEXT("zonas"));
		if (bStopFirst)
		{
			Now.Append(Lines(Report.Theft));
		}
		Take(Which == FName(TEXT("monte")) ? EGalSimSheet::Mountain : Which == FName(TEXT("plan")) ? EGalSimSheet::Plan
			: Which == FName(TEXT("robos")) ? EGalSimSheet::Thefts : EGalSimSheet::Zones);
		if (!bStopFirst && !Report.Theft.IsEmpty())
		{
			Now.Add(FString());
			Now.Append(Lines(Report.Theft));
		}
	}
	else if (Panel == FName(TEXT("cronica")))
	{
		// Built from the entries, not from lines: what changes it is a new report, a fold, the filter or «mi casa».
		const int32 Person = ChronicleMyPerson();
		Now.Add(FString::Printf(TEXT("cronica %u %d %d %d"), Chronicle.Version(), static_cast<int32>(ChronicleFilter), Person,
			HouseOfPerson(Person)));
	}
	if (Now == PanelShownLines && PanelShownAnswer == LastAnswer.Number && !Now.IsEmpty())
	{
		return;
	}
	PanelShownLines = Now;
	PanelShownAnswer = LastAnswer.Number;
	LeftBody->ClearChildren();
	if (Panel == FName(TEXT("cronica")))
	{
		Chronicle.Build(*WidgetTree, *LeftBody, ChronicleView());
	}
	else if (Panel == FName(TEXT("castro")))
	{
		const bool bLarder = Current == FName(TEXT("despensa"));
		if (bLarder)
		{
			AddLarderTable(*LeftBody, Now);
		}
		else
		{
			AddLines(*LeftBody, Now, 0);
		}
	}
	else if (Panel == FName(TEXT("asamblea")))
	{
		// «asamblea» already has the eve's words, with what was decided after the report; without it, the report's.
		AddLines(*LeftBody, Lines(Report.Assembly), 0);
		const FGalSimSheet* Sheet_ = FindSheet(Snapshot, EGalSimSheet::Assembly, 0);
		TArray<FString> Said = Sheet_ != nullptr ? Sheet_->Lines : Lines(Report.Eve);
		// On the eve, what is to be decided comes first and who votes (the table of the houses) after the proposals.
		const int32 Eve = Said.IndexOfByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("ASAMBLEA DE "), ESearchCase::CaseSensitive); });
		TArray<FString> Voters;
		if (Eve > 0)
		{
			Voters.Append(Said.GetData(), Eve);
			Said.RemoveAt(0, Eve);
		}
		AddAssembly(*LeftBody, Said, Snapshot);
		AddV(*LeftBody, Band(*WidgetTree), 6.0f);
		AddProposals(*LeftBody, Snapshot);
		AddLines(*LeftBody, Voters, 0);
		if (const FGalSimSheet* Sheet = FindSheet(Snapshot, EGalSimSheet::Orders, 0))
		{
			AddV(*LeftBody, Band(*WidgetTree), 6.0f);
			AddLines(*LeftBody, Sheet->Lines, 0);
		}
		AddAnswer(*LeftBody);
	}
	else if (Panel == FName(TEXT("zonas")) && Current == FName(TEXT("robos")))
	{
		AddThefts(*LeftBody, Now, Snapshot);
		AddAnswer(*LeftBody);
	}
	else if (Panel == FName(TEXT("zonas")))
	{
		AddLines(*LeftBody, Now, 0); // the panel of the tab and the stop of the day, if there is one
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (Current == FName(TEXT("plan")))
		{
			// How watchful the castro is (order 800), before a theft and not only after it.
			for (const TCHAR* Key : {TEXT("tranquilos"), TEXT("atentos"), TEXT("peligro")})
			{
				const FString Command = FString(TEXT("postura ")) + Key;
				ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Command]() { Send(Command); });
				Button->SetLabel(*WidgetTree, LethesUi::LabelString(Key), nullptr, 13.0f);
				AddH(*Row, Button, 6.0f);
			}
		}
		for (const TCHAR* Key : {TEXT("sugerir"), TEXT("sitios")})
		{
			const FString Command = FCString::Strcmp(Key, TEXT("sugerir")) == 0 ? FString(TEXT("zona sugerir")) : FString(TEXT("zona"));
			ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Command]() { Send(Command); });
			Button->SetLabel(*WidgetTree, LethesUi::LabelString(Key), nullptr, 13.0f);
			AddH(*Row, Button, 6.0f);
		}
		if (Hud != nullptr)
		{
			ULethesButton* Above = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this]() { Hud->LookAtZones(); });
			Above->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("zonas_desde_arriba")), nullptr, 13.0f);
			AddH(*Row, Above, 6.0f);
		}
		if (Hud != nullptr && Hud->HasSites())
		{
			// ADR 0099: the card of the huts when the core has it (nothing to compose here); the old screen otherwise.
			ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta_principal"), [this]()
			{
				if (!Hud->OpenCard(EGalSimCardSource::Sites))
				{
					Hud->OpenSites(true);
				}
			});
			Button->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("elegir_sitios")), nullptr, 13.0f);
			AddH(*Row, Button, 6.0f);
		}
		AddV(*LeftBody, Band(*WidgetTree), 6.0f);
		AddV(*LeftBody, Row, 6.0f);
		AddAnswer(*LeftBody);
	}
	else
	{
		AddLines(*LeftBody, Now, 0);
	}
}

void ULethesHudWidget::Send(const FString& Command)
{
	if (Sim != nullptr && !Command.TrimStartAndEnd().IsEmpty())
	{
		Sim->SendCommand(Command.TrimStartAndEnd());
	}
}

void ULethesHudWidget::OnCommandCommitted(const FText& Text, ETextCommit::Type How)
{
	if (How != ETextCommit::OnEnter)
	{
		return;
	}
	Send(Text.ToString());
	if (CommandBox != nullptr)
	{
		CommandBox->SetText(FText::GetEmpty());
	}
}

void ULethesHudWidget::BeginCommand(const FString& Begun)
{
	if (Panel != FName(TEXT("zonas")))
	{
		TogglePanel(FName(TEXT("zonas")));
	}
	if (CommandBox != nullptr)
	{
		CommandBox->SetText(FText::FromString(Begun));
		CommandBox->SetKeyboardFocus();
	}
}

bool ULethesHudWidget::IsTyping() const
{
	return CommandBox != nullptr && CommandBox->HasKeyboardFocus();
}

void ULethesHudWidget::ShowPersonMenu(int32 PersonId)
{
	MenuPerson = PersonId;
	MenuBody->ClearChildren();
	const auto Item = [this](const TCHAR* LabelKey, TFunction<void()> Do, bool bOn = true, const TCHAR* Why = nullptr)
	{
		ULethesButton* Made = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Do]()
		{
			HideMenu();
			Do();
		});
		Made->SetLabel(*WidgetTree, LethesUi::LabelString(LabelKey), nullptr, 14.0f);
		Made->SetOn(bOn, Why != nullptr ? LethesUi::LabelString(Why) : FString());
		AddV(*MenuBody, Made, 4.0f);
	};
	AddV(*MenuBody, LethesUi::Text(*WidgetTree, PersonName(PersonId), EFont::Title, 15.0f, TEXT("ocre"), false, 60), 6.0f);
	Item(TEXT("llevar"), [this, PersonId]() { if (Hud != nullptr) { Hud->Lead(PersonId); } });
	Item(TEXT("ficha"), [this, PersonId]() { if (Hud != nullptr) { Hud->Select(EGalSimSheet::Person, PersonId); } });
	Item(TEXT("seguir_camara"), [this, PersonId]() { if (Hud != nullptr) { Hud->Follow(PersonId); } });
	Item(TEXT("que_se_sabe"), []() {}, false, TEXT("sin_codice"));
	if (MenuSlot != nullptr)
	{
		// PC: comprobar firma (UWidgetLayoutLibrary::GetMousePositionOnViewport gives DPI-scaled units).
		MenuSlot->SetPosition(UWidgetLayoutLibrary::GetMousePositionOnViewport(this) + FVector2D(8.0, 8.0));
	}
	MenuPanel->SetVisibility(ESlateVisibility::Visible);
}

void ULethesHudWidget::ShowGameMenu()
{
	if (MenuPerson == GameMenu)
	{
		HideMenu();
		return;
	}
	MenuPerson = GameMenu;
	MenuBody->ClearChildren();
	for (const TCHAR* Order : {TEXT("guardar"), TEXT("cargar")})
	{
		ULethesButton* Made = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Order]()
		{
			HideMenu();
			Send(Order);
		});
		Made->SetLabel(*WidgetTree, LethesUi::LabelString(Order), nullptr, 14.0f);
		AddV(*MenuBody, Made, 4.0f);
	}
	if (MenuSlot != nullptr)
	{
		MenuSlot->SetPosition(UWidgetLayoutLibrary::GetMousePositionOnViewport(this) + FVector2D(-190.0, -120.0));
	}
	MenuPanel->SetVisibility(ESlateVisibility::Visible);
}

void ULethesHudWidget::HideMenu()
{
	MenuPerson = 0;
	if (MenuPanel != nullptr)
	{
		MenuPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool ULethesHudWidget::HasMenu() const
{
	return MenuPerson != 0;
}
