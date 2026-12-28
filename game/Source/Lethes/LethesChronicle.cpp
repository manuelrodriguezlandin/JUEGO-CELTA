// The Cronica (decision 0102). See LethesChronicle.h.
#include "LethesChronicle.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#include "LethesUi.h"

using LethesUi::EFont;

namespace LethesChronicleLayout
{
	// Design px of cronica.py (the panel of 742 with 18 of padding: 706 inside).
	constexpr int32 KeptEntries = 300;      // entries kept (the old Chronicle kept 300 lines)
	constexpr float DayColumn = 84.0f;      // the day of «Dia a dia» and of a story's steps
	constexpr float LineColumn = 24.0f;     // the line of time and its dot (at x 96 of the mock-up)
	constexpr float Dot = 10.0f;
	constexpr float RowIcon = 18.0f;
	constexpr float RowText = 15.5f;
	constexpr float BigRing = 52.0f;        // aviso_aro_pide around the icon of what is open
	constexpr float SmallRing = 44.0f;      // aviso_aro around the icon of what is folded
	constexpr float GoSize = 26.0f;         // «Ir alli» and the round one of the rows (32 wide)
	constexpr float ChipHeight = 28.0f;

	FSlateBrush NoDraw()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		return None;
	}

	// A flat colour of the palette (the line of time, its dots), with its alpha.
	UImage* Flat(UWidgetTree& Tree, const TCHAR* ColorName, float Alpha, float Width, float Height)
	{
		UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		FLinearColor Color = LethesUi::Color(ColorName);
		Color.A = Alpha;
		FSlateBrush Brush = FSlateColorBrush(Color);
		Brush.ImageSize = FVector2D(Width, Height);
		Image->SetBrush(Brush);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Image;
	}

	UWidget* Sized(UWidgetTree& Tree, UWidget* Content, float Width, float Height = 0.0f)
	{
		USizeBox* Box = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.0f)
		{
			Box->SetWidthOverride(Width);
		}
		if (Height > 0.0f)
		{
			Box->SetHeightOverride(Height);
		}
		Box->SetContent(Content);
		return Box;
	}

	// The column of the line of time of a row: the line all down, the dot at the top if the day starts here.
	UWidget* TimeLine(UWidgetTree& Tree, bool bDot)
	{
		UOverlay* Layers = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UOverlaySlot* LineSlot = Layers->AddChildToOverlay(Flat(Tree, TEXT("ocre"), 0.35f, 2.0f, 2.0f));
		LineSlot->SetHorizontalAlignment(HAlign_Center);
		LineSlot->SetVerticalAlignment(VAlign_Fill);
		if (bDot)
		{
			UImage* DotImage = Tree.ConstructWidget<UImage>(UImage::StaticClass());
			DotImage->SetBrush(LethesUi::BrushSized(TEXT("mascara_circulo"), Dot, Dot, LethesUi::Color(TEXT("ocre"))));
			DotImage->SetVisibility(ESlateVisibility::HitTestInvisible);
			UOverlaySlot* DotSlot = Layers->AddChildToOverlay(DotImage);
			DotSlot->SetHorizontalAlignment(HAlign_Center);
			DotSlot->SetVerticalAlignment(VAlign_Top);
			DotSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
		}
		return Sized(Tree, Layers, LineColumn);
	}
}

using namespace LethesChronicleLayout;

void FLethesChronicle::Reset()
{
	Entries.Reset();
	Made = 0;
	Came = 0;
	++Changes;
}

void FLethesChronicle::Take(const FGalSimReport& Report)
{
	bool bAny = false;
	for (const FGalSimReportLine& Line : Report.News)
	{
		if (Line.Text.IsEmpty())
		{
			continue;
		}
		bAny = true;
		++Came;
		// A story already here (the same theft, the same heading: the claim «por los golpes» goes apart) goes on.
		FLethesChronicleEntry* Story = nullptr;
		if (Line.Story != 0)
		{
			Story = Entries.FindByPredicate([&Line](const FLethesChronicleEntry& Entry)
			{
				return Entry.Line.Story == Line.Story && Entry.Line.Title == Line.Title;
			});
		}
		if (Story == nullptr)
		{
			FLethesChronicleEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Number = ++Made;
			Entry.Order = Came;
			Entry.Line = Line;
			continue;
		}
		FGalSimReportLine& Kept = Story->Line;
		bool bNewStep = false;
		for (int32 Step = 0; Step < Line.Steps.Num(); ++Step)
		{
			const FString& When = Line.StepWhens.IsValidIndex(Step) ? Line.StepWhens[Step] : FString();
			bool bHave = false;
			for (int32 Old = 0; Old < Kept.Steps.Num() && !bHave; ++Old)
			{
				bHave = Kept.Steps[Old] == Line.Steps[Step] && Kept.StepWhens.IsValidIndex(Old) && Kept.StepWhens[Old] == When;
			}
			if (!bHave)
			{
				Kept.Steps.Add(Line.Steps[Step]);
				Kept.StepWhens.Add(When);
				bNewStep = true;
			}
		}
		for (const int32 House : Line.Houses)
		{
			Kept.Houses.AddUnique(House);
		}
		Kept.LastDay = FMath::Max(Kept.LastDay, Line.LastDay);
		Kept.FirstDay = FMath::Min(Kept.FirstDay, Line.FirstDay);
		Kept.When = Line.When.IsEmpty() ? Kept.When : Line.When; // the text's days of the last part; the first stay in the steps
		Kept.State = Line.State;
		Kept.bImportant = Kept.bImportant || Line.bImportant;
		Kept.bYours = Kept.bYours || Line.bYours;
		Kept.bCastro = Kept.bCastro || Line.bCastro;
		Kept.bOutside = Kept.bOutside || Line.bOutside;
		Kept.Block = FMath::Min(Kept.Block, Line.Block);
		if (Kept.Site < 0)
		{
			Kept.Site = Line.Site;
		}
		Kept.Text = Line.Text;
		Story->Order = Came;
		if (bNewStep && Kept.bImportant)
		{
			Story->bLooked = false;
		}
	}
	if (!bAny)
	{
		return;
	}
	// Newest first, and only so many.
	Entries.StableSort([](const FLethesChronicleEntry& A, const FLethesChronicleEntry& B) { return A.Order > B.Order; });
	if (Entries.Num() > KeptEntries)
	{
		Entries.SetNum(KeptEntries);
	}
	++Changes;
}

bool FLethesChronicle::Passes(const FGalSimReportLine& Line, ELethesChronicleFilter Filter, int32 MyHouse)
{
	switch (Filter)
	{
		case ELethesChronicleFilter::MyHouse:
			return MyHouse != 0 && Line.Houses.Contains(MyHouse);
		case ELethesChronicleFilter::Castro:
			return Line.bCastro;
		case ELethesChronicleFilter::Neighbours:
			return Line.bOutside;
		default:
			return true;
	}
}

bool FLethesChronicle::HasPlace(const FGalSimReportLine& Line)
{
	return Line.Site >= 0 || Line.Who != 0 || Line.Houses.Num() > 0;
}

const TCHAR* FLethesChronicle::IconOf(const FGalSimReportLine& Line)
{
	// event_kinds.hpp (numbers never change).
	const int32 Kind = Line.Kind;
	if (Line.Story != 0 || (Kind >= 62 && Kind <= 66) || (Kind >= 120 && Kind <= 139))
	{
		return TEXT("ic_defensa"); // a theft, a chase, the stance
	}
	if (Kind == 57)
	{
		return TEXT("ic_herida");
	}
	if (Kind == 1 || Kind == 2 || Kind == 3 || Kind == 5 || Kind == 26 || Kind == 27 || Kind == 28 || Kind == 150)
	{
		return TEXT("ic_gente");
	}
	if (Kind == 11)
	{
		return TEXT("ic_tiempo");
	}
	if ((Kind >= 12 && Kind <= 16) || (Kind >= 90 && Kind <= 109))
	{
		return TEXT("ic_comida"); // the harvest, the food, the loans, the trade, what goes out
	}
	if (Kind >= 18 && Kind <= 25)
	{
		return TEXT("ic_castro"); // the works and where the houses sleep
	}
	if (Kind == 43 || Kind == 44 || (Kind >= 6 && Kind <= 8))
	{
		return TEXT("ic_tarea"); // an errand, an order
	}
	if ((Kind >= 40 && Kind <= 42) || (Kind >= 80 && Kind <= 89))
	{
		return TEXT("ic_zona"); // the zones and the mountain
	}
	if (Kind == 45)
	{
		return TEXT("ic_lena");
	}
	if (Kind == 46 || Kind == 47)
	{
		return TEXT("ic_bellota");
	}
	if (Kind == 112)
	{
		return TEXT("ic_piedra");
	}
	if ((Kind >= 52 && Kind <= 61) || (Kind >= 67 && Kind <= 69) || Kind == 111)
	{
		return TEXT("ic_concordia");
	}
	if ((Kind >= 48 && Kind <= 51) || (Kind >= 70 && Kind <= 72) || Kind == 110)
	{
		return TEXT("ic_prestigio");
	}
	if (Kind >= 73 && Kind <= 79)
	{
		return TEXT("ob_oveja");
	}
	if (Kind >= 160 && Kind <= 169)
	{
		return TEXT("ic_parientes");
	}
	return TEXT("ic_cronica");
}

const FGalSimReportLine* FLethesChronicle::ShownForTest(int32 Index, const FLethesChronicleView& View, bool bOpen)
{
	TArray<FLethesChronicleEntry*> InView;
	for (FLethesChronicleEntry& Entry : Entries)
	{
		if (InTop(Entry) && Passes(Entry.Line, View.Filter, View.MyHouse))
		{
			InView.Add(&Entry);
		}
	}
	TArray<FLethesChronicleEntry*> Days;
	for (FLethesChronicleEntry& Entry : Entries)
	{
		if (!InTop(Entry) && Passes(Entry.Line, View.Filter, View.MyHouse))
		{
			Days.Add(&Entry);
		}
	}
	Days.StableSort([](const FLethesChronicleEntry& A, const FLethesChronicleEntry& B)
	{
		return A.Line.LastDay != B.Line.LastDay ? A.Line.LastDay > B.Line.LastDay : A.Order > B.Order;
	});
	InView.Append(Days);
	if (!InView.IsValidIndex(Index))
	{
		return nullptr;
	}
	FLethesChronicleEntry* Entry = InView[Index];
	if (bOpen)
	{
		Toggle(Entry->Number);
	}
	else
	{
		Looked(Entry->Number);
	}
	return &Entry->Line;
}

FLethesChronicleEntry* FLethesChronicle::Find(int32 Number)
{
	return Entries.FindByPredicate([Number](const FLethesChronicleEntry& Entry) { return Entry.Number == Number; });
}

void FLethesChronicle::Toggle(int32 Number)
{
	if (FLethesChronicleEntry* Entry = Find(Number))
	{
		Entry->bOpen = !Entry->bOpen;
		Entry->bLooked = true; // opened: looked at; it stays on top while it is open
		++Changes;
	}
}

void FLethesChronicle::Looked(int32 Number)
{
	if (FLethesChronicleEntry* Entry = Find(Number))
	{
		Entry->bLooked = true;
		++Changes;
	}
}

UWidget* FLethesChronicle::MakeGo(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, bool bLabel, const FLethesChronicleView& View)
{
	const int32 Number = Entry.Number;
	const FGalSimReportLine Line = Entry.Line;
	TFunction<void(const FGalSimReportLine&)> GoThere = View.GoThere;
	TFunction<void()> Rebuild = View.Rebuild;
	ULethesButton* Go = ULethesButton::MakeWith(Tree, LethesUi::Brush(TEXT("filtro_normal")), LethesUi::Brush(TEXT("filtro_encima")),
		LethesUi::Color(TEXT("texto")), [this, Number, Line, GoThere, Rebuild]()
		{
			Looked(Number);
			if (GoThere)
			{
				GoThere(Line);
			}
			if (Rebuild)
			{
				Rebuild();
			}
		});
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Row->SetVisibility(ESlateVisibility::HitTestInvisible);
	LethesUi::AddH(*Row, LethesUi::Icon(Tree, TEXT("ic_ir"), 18.0f, TEXT("ocre")), bLabel ? 5.0f : 0.0f);
	if (bLabel)
	{
		LethesUi::AddH(*Row, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_ir")), EFont::Body, 13.5f, TEXT("texto"), false));
	}
	UHorizontalBoxSlot* Inner = nullptr;
	UHorizontalBox* Padded = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Padded->SetVisibility(ESlateVisibility::HitTestInvisible);
	Inner = Padded->AddChildToHorizontalBox(Row);
	Inner->SetPadding(FMargin(bLabel ? 10.0f : 6.0f, 2.0f, bLabel ? 12.0f : 6.0f, 2.0f));
	Inner->SetVerticalAlignment(VAlign_Center);
	Go->SetContent(Padded);
	Go->SetOn(HasPlace(Line));
	return Sized(Tree, Go, bLabel ? 82.0f : 32.0f, GoSize);
}

UWidget* FLethesChronicle::MakeSteps(UWidgetTree& Tree, const FGalSimReportLine& Line, float Indent)
{
	// A story unfolded, in order: its day, a dot on the line, the step (the text's words, without its date).
	UVerticalBox* Steps = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	FString LastWhen;
	for (int32 Step = 0; Step < Line.Steps.Num(); ++Step)
	{
		const FString When = Line.StepWhens.IsValidIndex(Step) ? Line.StepWhens[Step] : FString();
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBoxSlot* Gap = Row->AddChildToHorizontalBox(Sized(Tree, Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass()), Indent));
		Gap->SetVerticalAlignment(VAlign_Fill);
		UHorizontalBoxSlot* LineSlot = Row->AddChildToHorizontalBox(TimeLine(Tree, true));
		LineSlot->SetVerticalAlignment(VAlign_Fill);
		LineSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
		UTextBlock* Day = LethesUi::Text(Tree, When == LastWhen ? FString() : When, EFont::Title, 12.5f, TEXT("ocre"), true, 40);
		UHorizontalBoxSlot* DaySlot = Row->AddChildToHorizontalBox(Sized(Tree, Day, DayColumn));
		DaySlot->SetVerticalAlignment(VAlign_Top);
		DaySlot->SetPadding(FMargin(0.0f, 2.0f, 8.0f, 0.0f));
		UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(LethesUi::Text(Tree, Line.Steps[Step], EFont::Body, RowText, TEXT("texto"), true));
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TextSlot->SetVerticalAlignment(VAlign_Top);
		LethesUi::AddV(*Steps, Row, 6.0f);
		LastWhen = When;
	}
	return Steps;
}

UWidget* FLethesChronicle::MakeImportant(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, const FLethesChronicleView& View)
{
	// A box of cristal: the ring with its icon, the title and below it its days and how it is, the fold and «Ir alli»;
	// open, the steps in order on the line of time.
	const FGalSimReportLine& Line = Entry.Line;
	const bool bOpen = Entry.bOpen;
	const bool bStory = Line.Steps.Num() > 1 || Line.Story != 0;
	UBorder* Box = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
	Box->SetBrush(LethesUi::Brush(TEXT("cristal_simple")));
	Box->SetPadding(FMargin(14.0f, 10.0f));
	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Box->SetContent(Column);

	UHorizontalBox* Head = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const float Ring = bOpen ? BigRing : SmallRing;
	UOverlay* Badge = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UOverlaySlot* RingSlot = Badge->AddChildToOverlay(LethesUi::Icon(Tree, bOpen ? TEXT("aviso_aro_pide") : TEXT("aviso_aro"), Ring, TEXT("texto")));
	RingSlot->SetHorizontalAlignment(HAlign_Center);
	RingSlot->SetVerticalAlignment(VAlign_Center);
	UOverlaySlot* IconSlot = Badge->AddChildToOverlay(LethesUi::Icon(Tree, IconOf(Line), bOpen ? 26.0f : 22.0f, bOpen ? TEXT("ambar") : TEXT("texto")));
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);
	LethesUi::AddH(*Head, Badge, 12.0f);

	UVerticalBox* Words = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LethesUi::AddV(*Words, LethesUi::Text(Tree, bStory ? Line.Title : Line.Words, EFont::Phrase, bOpen ? 20.0f : 18.0f, TEXT("crema"), true), 3.0f);
	FString Under = Line.When;
	if (!Line.State.IsEmpty())
	{
		Under += FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ") + Line.State;
	}
	LethesUi::AddV(*Words, LethesUi::Text(Tree, Under, EFont::Body, 13.5f, TEXT("texto_suave"), true));
	LethesUi::AddH(*Head, Words, 10.0f, true);
	LethesUi::AddH(*Head, MakeGo(Tree, Entry, true, View), 8.0f);
	const int32 Number = Entry.Number;
	TFunction<void()> Rebuild = View.Rebuild;
	ULethesButton* Fold = ULethesButton::MakeWith(Tree, NoDraw(), NoDraw(), LethesUi::Color(TEXT("ocre")), [this, Number, Rebuild]()
	{
		Toggle(Number);
		if (Rebuild)
		{
			Rebuild();
		}
	});
	Fold->SetLabel(Tree, FString(), bOpen ? TEXT("ic_abierto") : TEXT("ic_plegado"));
	LethesUi::AddH(*Head, Fold);
	LethesUi::AddV(*Column, Head, bOpen ? 8.0f : 0.0f);
	if (bOpen)
	{
		LethesUi::AddV(*Column, MakeSteps(Tree, Line, 8.0f));
	}
	return Box;
}

UWidget* FLethesChronicle::MakeRow(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, const FString& DayLabel, bool bFirstOfDay,
	const FLethesChronicleView& View)
{
	// The day (only the first of its day), the dot on the line, the icon, the words (ambar, with the mark, if it came
	// of an order of yours), and the round «Ir alli». A story folded here can be unfolded too.
	const FGalSimReportLine& Line = Entry.Line;
	const bool bStory = Line.Steps.Num() > 1 || Line.Story != 0;
	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* Day = LethesUi::Text(Tree, bFirstOfDay ? DayLabel : FString(), EFont::Title, 14.0f, TEXT("ocre"), true, 40);
	UHorizontalBoxSlot* DaySlot = Row->AddChildToHorizontalBox(Sized(Tree, Day, DayColumn));
	DaySlot->SetVerticalAlignment(VAlign_Top);
	DaySlot->SetPadding(FMargin(0.0f, 1.0f, 0.0f, 0.0f));
	UHorizontalBoxSlot* LineSlot = Row->AddChildToHorizontalBox(TimeLine(Tree, bFirstOfDay));
	LineSlot->SetVerticalAlignment(VAlign_Fill);
	LineSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(LethesUi::Icon(Tree, IconOf(Line), RowIcon, Line.bYours ? TEXT("ambar") : TEXT("texto_suave")));
	IconSlot->SetVerticalAlignment(VAlign_Top);
	IconSlot->SetPadding(FMargin(0.0f, 2.0f, 10.0f, 0.0f));
	UHorizontalBox* Said = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBoxSlot* WordsSlot = Said->AddChildToHorizontalBox(
		LethesUi::Text(Tree, bStory ? Line.Title : Line.Words, EFont::Body, RowText, Line.bYours ? TEXT("ambar") : TEXT("texto"), true));
	WordsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	WordsSlot->SetVerticalAlignment(VAlign_Top);
	if (Line.bYours)
	{
		UHorizontalBoxSlot* Mark = Said->AddChildToHorizontalBox(LethesUi::Icon(Tree, TEXT("ic_tarea"), 14.0f, TEXT("ambar")));
		Mark->SetVerticalAlignment(VAlign_Top);
		Mark->SetPadding(FMargin(6.0f, 3.0f, 0.0f, 0.0f));
	}
	UHorizontalBoxSlot* SaidSlot = Row->AddChildToHorizontalBox(Said);
	SaidSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SaidSlot->SetVerticalAlignment(VAlign_Top);
	SaidSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	if (bStory)
	{
		const int32 Number = Entry.Number;
		TFunction<void()> Rebuild = View.Rebuild;
		ULethesButton* Fold = ULethesButton::MakeWith(Tree, NoDraw(), NoDraw(), LethesUi::Color(TEXT("ocre")), [this, Number, Rebuild]()
		{
			Toggle(Number);
			if (Rebuild)
			{
				Rebuild();
			}
		});
		Fold->SetLabel(Tree, FString(), Entry.bOpen ? TEXT("ic_abierto") : TEXT("ic_plegado"));
		UHorizontalBoxSlot* FoldSlot = Row->AddChildToHorizontalBox(Fold);
		FoldSlot->SetVerticalAlignment(VAlign_Top);
		FoldSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	}
	UHorizontalBoxSlot* GoSlot = Row->AddChildToHorizontalBox(MakeGo(Tree, Entry, false, View));
	GoSlot->SetVerticalAlignment(VAlign_Top);
	LethesUi::AddV(*Column, Row, Entry.bOpen ? 4.0f : 0.0f);
	if (bStory && Entry.bOpen)
	{
		LethesUi::AddV(*Column, MakeSteps(Tree, Line, DayColumn + LineColumn + 6.0f));
	}
	return Column;
}

void FLethesChronicle::Build(UWidgetTree& Tree, UVerticalBox& Body, const FLethesChronicleView& View)
{
	// The filters: todo, mi casa, el castro, vecinos, each with how many; on the right, whose house is «mi casa».
	const TCHAR* const FilterKeys[] = {TEXT("cronica_todo"), TEXT("cronica_mi_casa"), TEXT("cronica_el_castro"), TEXT("cronica_vecinos")};
	const ELethesChronicleFilter Filters[] = {ELethesChronicleFilter::All, ELethesChronicleFilter::MyHouse, ELethesChronicleFilter::Castro,
		ELethesChronicleFilter::Neighbours};
	UHorizontalBox* Chips = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const ELethesChronicleFilter Filter = Filters[Index];
		int32 Count = 0;
		for (const FLethesChronicleEntry& Entry : Entries)
		{
			Count += Passes(Entry.Line, Filter, View.MyHouse) ? 1 : 0;
		}
		const bool bOn = Filter == View.Filter;
		TFunction<void(ELethesChronicleFilter)> Choose = View.Choose;
		ULethesButton* Chip = ULethesButton::MakeWith(Tree, LethesUi::Brush(bOn ? TEXT("filtro_activo") : TEXT("filtro_normal")),
			LethesUi::Brush(bOn ? TEXT("filtro_activo") : TEXT("filtro_encima")), LethesUi::Color(bOn ? TEXT("tinta_oscura") : TEXT("texto")),
			[Choose, Filter]()
			{
				if (Choose)
				{
					Choose(Filter);
				}
			});
		UHorizontalBox* Inside = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Inside->SetVisibility(ESlateVisibility::HitTestInvisible);
		UHorizontalBoxSlot* LabelSlot = Inside->AddChildToHorizontalBox(LethesUi::Text(Tree, LethesUi::LabelString(FilterKeys[Index]), EFont::BodyMedium,
			14.5f, bOn ? TEXT("tinta_oscura") : TEXT("texto"), false));
		LabelSlot->SetPadding(FMargin(12.0f, 3.0f, 10.0f, 3.0f));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* CountSlot = Inside->AddChildToHorizontalBox(LethesUi::Text(Tree, FString::FromInt(Count), EFont::Body, 12.5f,
			bOn ? TEXT("tinta_oscura2") : TEXT("texto_apagado"), false));
		CountSlot->SetPadding(FMargin(0.0f, 3.0f, 10.0f, 3.0f));
		CountSlot->SetVerticalAlignment(VAlign_Center);
		Chip->SetContent(Inside);
		Chip->SetOn(Filter != ELethesChronicleFilter::MyHouse || View.MyHouse != 0, Filter == ELethesChronicleFilter::MyHouse
			? LethesUi::LabelString(TEXT("cronica_sin_casa")) : FString());
		LethesUi::AddH(*Chips, Sized(Tree, Chip, 0.0f, ChipHeight), 8.0f);
	}
	const FString Whose = View.MyHouse != 0 ? LethesUi::LabelString(TEXT("cronica_casa_de")).Replace(TEXT("{0}"), *View.MyHouseOf)
		: LethesUi::LabelString(TEXT("cronica_sin_casa"));
	LethesUi::AddH(*Chips, LethesUi::Text(Tree, Whose, EFont::Italic, 12.5f, TEXT("texto_apagado"), true), 0.0f, true)
		->SetHorizontalAlignment(HAlign_Right);
	LethesUi::AddV(Body, Chips, 10.0f);
	LethesUi::AddV(Body, LethesUi::Band(Tree), 10.0f);

	if (Entries.Num() == 0)
	{
		LethesUi::AddV(Body, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_vacia")), EFont::Italic, 15.0f, TEXT("texto_suave"), true));
		return;
	}

	// «Lo importante»: what stays until it is looked at (the newest first).
	bool bTop = false;
	for (const FLethesChronicleEntry& Entry : Entries)
	{
		if (!InTop(Entry) || !Passes(Entry.Line, View.Filter, View.MyHouse))
		{
			continue;
		}
		if (!bTop)
		{
			LethesUi::AddV(Body, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_lo_importante")), EFont::Title, 12.5f,
				TEXT("ambar"), true, 120), 8.0f);
			bTop = true;
		}
		LethesUi::AddV(Body, MakeImportant(Tree, Entry, View), 8.0f);
	}
	// «Dia a dia»: the rest by the day it tells of (the newest first), the day said once.
	UHorizontalBox* Head = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LethesUi::AddH(*Head, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_dia_a_dia")), EFont::Title, 12.5f,
		TEXT("ocre"), false, 120), 0.0f, true);
	LethesUi::AddH(*Head, LethesUi::Icon(Tree, TEXT("ic_tarea"), 15.0f, TEXT("ambar")), 5.0f);
	LethesUi::AddH(*Head, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_tuyo")), EFont::Body, 13.0f, TEXT("ambar"), false));
	TArray<const FLethesChronicleEntry*> Days;
	for (const FLethesChronicleEntry& Entry : Entries)
	{
		if (!InTop(Entry) && Passes(Entry.Line, View.Filter, View.MyHouse))
		{
			Days.Add(&Entry);
		}
	}
	Days.StableSort([](const FLethesChronicleEntry& A, const FLethesChronicleEntry& B)
	{
		return A.Line.LastDay != B.Line.LastDay ? A.Line.LastDay > B.Line.LastDay : A.Order > B.Order;
	});
	if (Days.Num() > 0)
	{
		if (bTop)
		{
			LethesUi::AddV(Body, LethesUi::Band(Tree), 10.0f);
		}
		LethesUi::AddV(Body, Head, 8.0f);
	}
	FString LastDay;
	for (const FLethesChronicleEntry* Entry : Days)
	{
		const bool bFirst = Entry->Line.When != LastDay;
		if (bFirst && !LastDay.IsEmpty())
		{
			LethesUi::AddV(Body, Sized(Tree, Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass()), 1.0f, 4.0f));
		}
		LethesUi::AddV(Body, MakeRow(Tree, *Entry, Entry->Line.When, bFirst, View), 6.0f);
		LastDay = Entry->Line.When;
	}
	if (Days.Num() == 0 && !bTop)
	{
		LethesUi::AddV(Body, LethesUi::Text(Tree, LethesUi::LabelString(TEXT("cronica_vacia")), EFont::Italic, 15.0f, TEXT("texto_suave"), true));
	}
}
