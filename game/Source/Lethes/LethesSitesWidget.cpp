// Choosing the site of each hut. See LethesSitesWidget.h.
#include "LethesSitesWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"

#include "LethesHud.h"
#include "LethesSites.h"
#include "LethesUi.h"

using LethesUi::AddH;
using LethesUi::AddV;
using LethesUi::EFont;

namespace LethesSitesLayout
{
	constexpr float CardWidth = 560.0f;
	constexpr float SheetWidth = 430.0f;
	constexpr float MaxHeight = 720.0f;
	constexpr float Top = 78.0f; // under the bar
	constexpr double WordsWithinCm = 15000.0; // farther than this the words of the sites fall one on another

	// The icon of the main reason (GALSIM_SITE_FLAT, SHELTER, WATER, STONE); none: "lo que queda", with no icon.
	const TCHAR* const Reasons[4] = {TEXT("ic_ayuda_llano"), TEXT("ic_ayuda_abrigo"), TEXT("ic_ayuda_agua"), TEXT("ic_ayuda_piedra")};

	// What the player would type in the text («sitios <casa>» ...): here it is a click.
	bool IsTyped(const FString& Line)
	{
		return Line.TrimStart().StartsWith(FString::Chr(static_cast<TCHAR>(0x00AB)));
	}

	bool IsHouse(const FString& Line)
	{
		return Line.TrimStart().StartsWith(TEXT("Casa de "), ESearchCase::CaseSensitive);
	}
}

using namespace LethesSitesLayout;

void ULethesSitesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree == nullptr)
	{
		return;
	}
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesSitios"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	WordsLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WordsLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* LayerSlot = Root->AddChildToCanvas(WordsLayer);
	LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	LayerSlot->SetOffsets(FMargin(0.0f));

	UVerticalBox* Body = nullptr;
	UVerticalBox* Footer = nullptr;
	MakePanel(false, CardWidth, Body, Footer);
	CardBody = Body;
	// Always in sight, whatever the length of the card.
	AddV(*Footer, LethesUi::Band(*WidgetTree), 6.0f);
	ULethesButton* Ready = ULethesButton::Make(*WidgetTree, TEXT("boton_principal"), [this]()
	{
		if (Hud != nullptr)
		{
			Hud->CloseSites(true);
		}
	});
	Ready->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("sitios_listo")), nullptr, 15.0f);
	AddV(*Footer, Ready);
	SheetPanel = MakePanel(true, SheetWidth, Body, Footer);
	SheetPanel->SetVisibility(ESlateVisibility::Collapsed);
	SheetBody = Body;
}

UWidget* ULethesSitesWidget::MakePanel(bool bRight, float Width, UVerticalBox*& OutBody, UVerticalBox*& OutFooter)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Width);
	Size->SetMaxDesiredHeight(MaxHeight);
	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Size->SetContent(Layers);
	UBackgroundBlur* Blur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass());
	Blur->SetBlurStrength(10.0f);
	UOverlaySlot* BlurSlot = Layers->AddChildToOverlay(Blur);
	BlurSlot->SetPadding(FMargin(8.0f));
	BlurSlot->SetHorizontalAlignment(HAlign_Fill);
	BlurSlot->SetVerticalAlignment(VAlign_Fill);
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Border->SetBrush(LethesUi::Brush(TEXT("panel_cristal")));
	Border->SetPadding(FMargin(26.0f, 22.0f));
	UOverlaySlot* BorderSlot = Layers->AddChildToOverlay(Border);
	BorderSlot->SetHorizontalAlignment(HAlign_Fill);
	BorderSlot->SetVerticalAlignment(VAlign_Fill);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Border->SetContent(Column);
	AddV(*Column, Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	OutFooter = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddV(*Column, OutFooter);
	OutBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(OutBody);
	LethesUi::Place(*Root, Size, FVector2D(bRight ? 1.0 : 0.0, 0.0), FVector2D(bRight ? 1.0 : 0.0, 0.0), FVector2D(bRight ? -16.0 : 16.0, Top));
	return Size;
}

void ULethesSitesWidget::BuildCard(const FGalSimSnapshot& Snapshot, int32 House)
{
	CardBody->ClearChildren();
	Names.Reset();
	// The card as the orders of today leave it («sitios»); until the worker brings it, the one of the report.
	TArray<FString> Said_;
	if (const FGalSimSheet* Card = Snapshot.Sheets.FindByPredicate([](const FGalSimSheet& Sheet) { return Sheet.Key.Kind == EGalSimSheet::Sites && Sheet.bValid; }))
	{
		Said_ = Card->Lines;
	}
	else
	{
		for (const FGalSimReportLine& Line : Snapshot.Report.Theft)
		{
			Said_.Add(Line.Text);
		}
	}
	// The text breaks its long sentences by hand: joined again, for the width of the panel to break them. What hangs
	// from a house (the hut already begun on the site it wants) goes with it.
	TArray<FString> Lines;
	int32 HouseLines = 0;
	for (const FString& Line : Said_)
	{
		const FString Trimmed = Line.TrimStartAndEnd();
		const FString Before = Lines.Num() > 0 ? Lines.Last() : FString();
		const bool bHangs = Lines.Num() > 0 && IsHouse(Before) && Line.StartsWith(TEXT("    "));
		const bool bGoesOn = Lines.Num() > 1 && !IsHouse(Before) && !IsHouse(Line) && !IsTyped(Line) && !Before.IsEmpty() && !Trimmed.IsEmpty() &&
			!Before.EndsWith(TEXT("."));
		if (bHangs)
		{
			Lines.Last() += TEXT("\n") + Trimmed;
		}
		else if (bGoesOn)
		{
			Lines.Last() += TEXT(" ") + Trimmed;
		}
		else
		{
			Lines.Add(Trimmed);
			HouseLines += IsHouse(Trimmed) ? 1 : 0;
		}
	}
	const TArray<int32>& Houses = Snapshot.Sites.Houses;
	if (HouseLines != Houses.Num())
	{
		// The short card of one house has no line per house: its lines, and the houses by the head of their sheets.
		HouseLines = 0;
		for (const int32 Id : Houses)
		{
			const FGalSimSitePlot* Plot = Snapshot.Sites.Plots.FindByPredicate([Id](const FGalSimSitePlot& One) { return One.House == Id && !One.Sheet.IsEmpty(); });
			TArray<FString> Sheet;
			if (Plot != nullptr)
			{
				Plot->Sheet.ParseIntoArrayLines(Sheet);
			}
			const TArray<FString> Head = Sheet.Num() > 0 ? LethesUi::Parts(Sheet[0]) : TArray<FString>();
			Names.Add(Id, Head.Num() > 0 ? LethesUi::After(Head[0], TEXT("SITIO PARA LA ")) : FString());
		}
	}
	const auto AddHouse = [this, House](int32 Id, const FString& Name, const FString& Wants, const FString& Has)
	{
		const bool bOpen = Id == House;
		ULethesButton* Row = ULethesButton::MakeWith(*WidgetTree, LethesUi::Brush(TEXT("cristal_simple"), bOpen ? FLinearColor(1.5f, 1.35f, 1.1f, 1.0f) : FLinearColor::White),
			LethesUi::Brush(TEXT("cristal_simple"), FLinearColor(1.35f, 1.25f, 1.1f, 1.0f)), LethesUi::Color(TEXT("texto")), [this, Id]()
		{
			if (Hud != nullptr)
			{
				Hud->ChooseSiteFor(Id);
			}
		});
		UBorder* Inner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		Inner->SetBrush(None);
		Inner->SetPadding(FMargin(12.0f, 7.0f));
		Inner->SetVisibility(ESlateVisibility::HitTestInvisible);
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Inner->SetContent(Column);
		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		AddH(*Head, LethesUi::Text(*WidgetTree, Name, EFont::Title, 16.0f, bOpen ? TEXT("ocre") : TEXT("texto"), false, 40), 10.0f, true);
		if (!Has.IsEmpty())
		{
			AddH(*Head, LethesUi::Text(*WidgetTree, Has, EFont::BodyMedium, 15.0f, TEXT("ocre"), false));
		}
		AddV(*Column, Head);
		if (!Wants.IsEmpty())
		{
			AddV(*Column, LethesUi::Text(*WidgetTree, Wants, EFont::Body, 13.0f, TEXT("texto_suave")));
		}
		Row->SetContent(Inner);
		if (UButtonSlot* InnerSlot = Cast<UButtonSlot>(Inner->Slot))
		{
			InnerSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		AddV(*CardBody, Row, 4.0f);
	};
	int32 Next = 0;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FString& Line = Lines[Index];
		if (Line.TrimStartAndEnd().IsEmpty() || IsTyped(Line))
		{
			continue;
		}
		if (HouseLines == 0 || !IsHouse(Line))
		{
			const bool bTitle = Index == 0;
			AddV(*CardBody, LethesUi::Text(*WidgetTree, Line.TrimStartAndEnd(), bTitle ? EFont::Title : EFont::Body, bTitle ? 17.0f : 14.0f,
				bTitle ? TEXT("ocre") : TEXT("texto"), true, bTitle ? 80 : 0), bTitle ? 6.0f : 3.0f);
			if (bTitle)
			{
				AddV(*CardBody, LethesUi::Band(*WidgetTree), 6.0f);
			}
			continue;
		}
		// "Casa de Vecius . cuatro en casa, una criatura . prefiere el llano (11); si no, ... -> sin elegir"
		FString Said = Line;
		FString Hanging;
		Line.Split(TEXT("\n"), &Said, &Hanging);
		FString Has;
		const FString Arrow = FString::Chr(static_cast<TCHAR>(0x2192));
		const int32 At = Said.Find(Arrow);
		if (At != INDEX_NONE)
		{
			Has = Said.Mid(At + 1).TrimStartAndEnd();
			Said = Said.Left(At).TrimEnd();
		}
		const TArray<FString> Parts = LethesUi::Parts(Said);
		FString Wants;
		for (int32 Part = 1; Part < Parts.Num(); ++Part)
		{
			Wants += (Part > 1 ? FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ") : FString()) + Parts[Part];
		}
		if (!Hanging.IsEmpty())
		{
			Wants += TEXT("\n") + Hanging;
		}
		const int32 Id = Houses[Next++];
		Names.Add(Id, Parts.Num() > 0 ? Parts[0] : FString());
		AddHouse(Id, Names[Id], Wants, Has);
	}
	if (HouseLines == 0)
	{
		for (const int32 Id : Houses)
		{
			AddHouse(Id, Names[Id], FString(), FString());
		}
	}
}

void ULethesSitesWidget::AddSheetLine(const FString& Line, bool bHead)
{
	// "[abrigo] Al abrigo ...": the icon of the reason in the place of its word.
	static const TCHAR* const Marks[4] = {TEXT("[llano] "), TEXT("[abrigo] "), TEXT("[agua] "), TEXT("[piedra] ")};
	FString Words_ = Line;
	const TCHAR* Mark = nullptr;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Words_.StartsWith(Marks[Index]))
		{
			Words_ = Words_.Mid(FCString::Strlen(Marks[Index]));
			Mark = Reasons[Index];
		}
	}
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (Mark != nullptr)
	{
		AddH(*Row, LethesUi::Icon(*WidgetTree, Mark, 26.0f, TEXT("ocre")), 9.0f);
	}
	AddH(*Row, LethesUi::Text(*WidgetTree, Words_, bHead ? EFont::Title : EFont::Body, bHead ? 16.0f : 15.0f, bHead ? TEXT("ocre") : TEXT("texto"), true,
		bHead ? 60 : 0), 0.0f, true);
	AddV(*SheetBody, Row, 6.0f);
}

void ULethesSitesWidget::BuildWords(const FGalSimSnapshot& Snapshot, int32 House)
{
	WordsLayer->ClearChildren();
	Words.Reset();
	for (const FGalSimSitePlot& Plot : Snapshot.Sites.Plots)
	{
		if (Plot.House != House)
		{
			continue;
		}
		// The marked ones, with their number (the card names them by it), one icon and one word; the one already given to
		// a house, with whose it is; the other stakes say nothing until the cursor is over them.
		const bool bGiven = Plot.ChosenBy != 0;
		if (!bGiven && Plot.Rank == 0)
		{
			continue;
		}
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(TEXT("cristal_simple")));
		Border->SetPadding(FMargin(10.0f, 5.0f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Border->SetContent(Row);
		if (!bGiven && Plot.Reason >= 0 && Plot.Reason < 4)
		{
			AddH(*Row, LethesUi::Icon(*WidgetTree, Reasons[Plot.Reason], 26.0f, TEXT("ocre")), 8.0f);
		}
		const FString* Owner = bGiven ? Names.Find(Plot.ChosenBy) : nullptr;
		AddH(*Row, LethesUi::Text(*WidgetTree, FString::FromInt(Plot.Site), EFont::Title, 14.0f, TEXT("texto_suave"), false), 7.0f);
		AddH(*Row, LethesUi::Text(*WidgetTree, Owner != nullptr ? *Owner : Plot.Word, EFont::BodyMedium, 17.0f, TEXT("texto"), false));
		FWord& Word = Words.AddDefaulted_GetRef();
		Word.Site = Plot.Site;
		Word.Widget = Border;
		Word.Where = LethesUi::Place(*WordsLayer, Border, FVector2D(0.0, 0.0), FVector2D(0.5, 1.0), FVector2D(-1000.0, -1000.0));
	}
}

void ULethesSitesWidget::Refresh(const FGalSimSnapshotPtr& Snapshot, int32 House, int32 HoverSite, const ALethesSites& Sites)
{
	if (!Snapshot.IsValid())
	{
		return;
	}
	if (Snapshot != Shown || House != ShownHouse)
	{
		Shown = Snapshot;
		ShownHouse = House;
		ShownSheet = -1;
		BuildCard(*Snapshot, House);
		BuildWords(*Snapshot, House);
	}
	const APlayerController* Player = GetOwningPlayer();
	const FVector Eyes = Player != nullptr && Player->PlayerCameraManager != nullptr ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const float Dpi = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f);
	for (const FWord& Word : Words)
	{
		FVector Head;
		FVector2D Pixel;
		const bool bSeen = Player != nullptr && Sites.TopOf(Word.Site, Head) && FVector::Dist(Eyes, Head) < WordsWithinCm && Player->ProjectWorldLocationToScreen(Head + FVector(0.0, 0.0, 25.0), Pixel, true);
		Word.Widget->SetVisibility(bSeen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bSeen)
		{
			Word.Where->SetPosition(Pixel / Dpi);
			Word.Where->SetZOrder(Word.Site == HoverSite ? 2 : 1);
		}
	}
	if (HoverSite != ShownSheet)
	{
		ShownSheet = HoverSite;
		SheetBody->ClearChildren();
		const FGalSimSitePlot* Plot = Snapshot->Sites.Plots.FindByPredicate([House, HoverSite](const FGalSimSitePlot& One)
		{
			return One.House == House && One.Site == HoverSite;
		});
		TArray<FString> Lines;
		if (Plot != nullptr)
		{
			Plot->Sheet.ParseIntoArrayLines(Lines);
		}
		SheetPanel->SetVisibility(Lines.Num() > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			AddSheetLine(Lines[Index].TrimStartAndEnd(), Index == 0);
		}
	}
}
