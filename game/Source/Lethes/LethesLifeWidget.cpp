// The interface of Una vida. See LethesLifeWidget.h.
#include "LethesLifeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

#include "GalSimSubsystem.h"

namespace LethesLifeLayout
{
	// Design px (the manifest's wheel: 520 across, the hub 70, the sectors from 76 to 243; icon at 168, text at 205).
	constexpr float WheelSize = 520.0f;
	constexpr float RingInner = 76.0f;
	constexpr float RingOuter = 243.0f;
	constexpr float IconRadius = 168.0f;
	constexpr float TextRadius = 205.0f;
	constexpr double AnswerSeconds = 12.0;
	constexpr int32 MaxAnswerLines = 6;
	constexpr int32 ApproachFood = 4; // GALSIM_APPROACH_FOOD
	constexpr float TheftsHeight = 430.0f; // the card of the thefts scrolls from here on

	const FGalSimSheet* TheftSheet(const FGalSimSnapshot& Snapshot)
	{
		return Snapshot.Sheets.FindByPredicate([](const FGalSimSheet& Sheet) { return Sheet.Key.Kind == EGalSimSheet::Thefts && Sheet.bValid; });
	}

	UWidget* Panel(UWidgetTree& Tree, const TCHAR* Piece, const FMargin& Padding, UWidget* Content)
	{
		UBorder* Border = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(LethesUi::Brush(Piece));
		Border->SetPadding(Padding);
		Border->SetContent(Content);
		return Border;
	}
}

using LethesUi::EFont;
using namespace LethesLifeLayout;

void ULethesLifeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree == nullptr)
	{
		return;
	}
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesVida"));
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// The line of the slot, at the top in the middle.
	TopBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* TopSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	TopSize->SetMinDesiredWidth(820.0f);
	TopSize->SetContent(Panel(*WidgetTree, TEXT("cristal_simple"), FMargin(22.0f, 10.0f), TopBox));
	LethesUi::Place(*RootCanvas, TopSize, FVector2D(0.5, 0.0), FVector2D(0.5, 0.0), FVector2D(0.0, 18.0));

	// What she sees and how she is (the scene, the dawn, the state of the text's view), small, at the left.
	SceneBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* SceneSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SceneSize->SetWidthOverride(460.0f);
	SceneSize->SetContent(Panel(*WidgetTree, TEXT("cristal_simple"), FMargin(16.0f, 10.0f), SceneBox));
	LethesUi::Place(*RootCanvas, SceneSize, FVector2D(0.0, 0.0), FVector2D(0.0, 0.0), FVector2D(24.0, 120.0));

	// The band at the bottom: the subtitle of a chat with its answers, the night, "Quien eres".
	BandBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* BandSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BandSize->SetWidthOverride(1080.0f);
	BandSize->SetContent(Panel(*WidgetTree, TEXT("cristal_simple"), FMargin(22.0f, 14.0f), BandBox));
	LethesUi::Place(*RootCanvas, BandSize, FVector2D(0.5, 1.0), FVector2D(0.5, 1.0), FVector2D(0.0, -24.0));
	BandPanel = BandSize;

	// The answer of the last command (the text's words: «Le dices: ...», what they answer).
	AnswerText = LethesUi::Text(*WidgetTree, FString(), EFont::Phrase, 17.0f, TEXT("texto"), false);
	AnswerText->SetWrapTextAt(860.0f); // by itself it would wrap to the width of the last answer
	USizeBox* AnswerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	AnswerSize->SetMaxDesiredWidth(900.0f);
	AnswerSize->SetContent(Panel(*WidgetTree, TEXT("cristal_simple"), FMargin(16.0f, 8.0f), AnswerText));
	AnswerSize->SetVisibility(ESlateVisibility::Collapsed);
	LethesUi::Place(*RootCanvas, AnswerSize, FVector2D(0.5, 1.0), FVector2D(0.5, 1.0), FVector2D(0.0, -250.0));
	AnswerPanel = AnswerSize;

	// The point and the name of whom she looks at, on the picture itself (P52: nothing else on screen).
	PointText = LethesUi::Text(*WidgetTree, FString::Chr(static_cast<TCHAR>(0x00B7)), EFont::Body, 26.0f, TEXT("texto"), false);
	LookedText = LethesUi::Text(*WidgetTree, FString(), EFont::Phrase, 19.0f, TEXT("texto"), false);
	LookedKeyText = LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("e_hablar")), EFont::Body, 14.0f, TEXT("texto_suave"), false);
	LethesUi::Place(*RootCanvas, PointText, FVector2D(0.5, 0.5), FVector2D(0.5, 0.5), FVector2D(0.0, 0.0));
	LethesUi::Place(*RootCanvas, LookedText, FVector2D(0.5, 0.5), FVector2D(0.5, 0.0), FVector2D(0.0, 22.0));
	LethesUi::Place(*RootCanvas, LookedKeyText, FVector2D(0.5, 0.5), FVector2D(0.5, 0.0), FVector2D(0.0, 48.0));
	for (UTextBlock* Words : {PointText.Get(), LookedText.Get(), LookedKeyText.Get()})
	{
		Words->SetShadowOffset(FVector2D(1.0, 1.0));
		Words->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
		Words->SetVisibility(ESlateVisibility::Collapsed);
	}

	BuildWheel();

	PickerBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UWidget* Picker = Panel(*WidgetTree, TEXT("panel_cristal"), FMargin(26.0f), PickerBox);
	Picker->SetVisibility(ESlateVisibility::Collapsed);
	LethesUi::Place(*RootCanvas, Picker, FVector2D(0.5, 0.5), FVector2D(0.0, 0.5), FVector2D(WheelSize * 0.5 + 24.0, 0.0));
	PickerPanel = Picker;

	// Any other order of the text (Enter).
	CommandBox = LethesUi::CommandInput(*WidgetTree);
	CommandBox->SetHintText(LethesUi::Label(TEXT("orden_vida")));
	CommandBox->OnTextCommitted.AddDynamic(this, &ULethesLifeWidget::OnCommandCommitted);
	USizeBox* CommandSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	CommandSize->SetWidthOverride(760.0f);
	CommandSize->SetContent(CommandBox);
	CommandSize->SetVisibility(ESlateVisibility::Collapsed);
	LethesUi::Place(*RootCanvas, CommandSize, FVector2D(0.5, 1.0), FVector2D(0.5, 1.0), FVector2D(0.0, -190.0));
	CommandPanel = CommandSize;

	UVerticalBox* Body = nullptr;
	UVerticalBox* Footer = nullptr;
	YouPanel = LethesUi::GlassPanel(*WidgetTree, *RootCanvas, true, 520.0f, 640.0f, 100.0f, Body, Footer);
	YouBody = Body;
	YouFooter = Footer;
	YouPanel->SetVisibility(ESlateVisibility::Collapsed);
}

UWidget* ULethesLifeWidget::FaceOf(int32 PersonId, float Size) const
{
	const FGalSimPerson* Person = Shown.IsValid() ? Shown->People.FindByPredicate([PersonId](const FGalSimPerson& One) { return One.Id == PersonId; }) : nullptr;
	return Person != nullptr ? LethesUi::Portrait(*WidgetTree, Person->Id, Person->bMale, Person->AgeYears, Size) : nullptr;
}

void ULethesLifeWidget::ToggleTyping()
{
	if (!bTyping && (!Shown.IsValid() || Shown->Life.bChoosing || Shown->Life.Person == 0))
	{
		return;
	}
	bTyping = !bTyping;
	CommandPanel->SetVisibility(bTyping ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	CommandBox->SetText(FText::GetEmpty());
	if (bTyping)
	{
		CommandBox->SetKeyboardFocus();
	}
}

void ULethesLifeWidget::OnCommandCommitted(const FText& Text, ETextCommit::Type How)
{
	if (bTyping && How == ETextCommit::OnEnter)
	{
		const FString Command = Text.ToString().TrimStartAndEnd();
		ToggleTyping();
		if (!Command.IsEmpty())
		{
			Send(Command);
		}
	}
}

void ULethesLifeWidget::ToggleYou()
{
	if (!bYouOpen && (!Shown.IsValid() || Shown->Life.bChoosing || Shown->Life.Person == 0))
	{
		return;
	}
	bYouOpen = !bYouOpen;
	if (bWheelOpen)
	{
		ToggleWheel();
	}
	YouPanel->SetVisibility(bYouOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bYouOpen)
	{
		RebuildYou(*Shown);
	}
}

void ULethesLifeWidget::ShowYou(EGalSimSheet Tab)
{
	YouTab = Tab;
	if (Shown.IsValid())
	{
		RebuildYou(*Shown);
	}
}

void ULethesLifeWidget::RebuildYou(const FGalSimSnapshot& Snapshot)
{
	const FGalSimSheet* Sheet = Snapshot.Sheets.FindByPredicate([this](const FGalSimSheet& One) { return One.Key.Kind == YouTab && One.bValid; });
	YouLines = Sheet != nullptr ? Sheet->Lines : TArray<FString>(); // the worker reads it once it is watched
	YouBody->ClearChildren();
	YouFooter->ClearChildren();
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UWidget* Face = FaceOf(Snapshot.Life.Person, 96.0f))
	{
		LethesUi::AddH(*Head, Face, 14.0f);
	}
	LethesUi::AddH(*Head, LethesUi::Text(*WidgetTree, PersonName(Snapshot.Life.Person), EFont::Title, 26.0f, TEXT("texto"), true, 40), 0.0f, true)->SetVerticalAlignment(VAlign_Center);
	LethesUi::AddV(*YouBody, Head, 8.0f);
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	const TPair<EGalSimSheet, const TCHAR*> Each[] = {{EGalSimSheet::Me, TEXT("tu_yo")}, {EGalSimSheet::Known, TEXT("tu_sabes")}, {EGalSimSheet::Home, TEXT("tu_casa")}};
	for (const TPair<EGalSimSheet, const TCHAR*>& One : Each)
	{
		const EGalSimSheet Tab = One.Key;
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, Tab == YouTab ? TEXT("boton_cinta_principal") : TEXT("boton_cinta"), [this, Tab]() { ShowYou(Tab); });
		Button->SetLabel(*WidgetTree, LethesUi::LabelString(One.Value), nullptr, 15.0f);
		LethesUi::AddH(*Tabs, Button, 6.0f);
	}
	LethesUi::AddV(*YouBody, Tabs, 6.0f);
	LethesUi::AddV(*YouBody, LethesUi::Band(*WidgetTree), 6.0f);
	LethesUi::AddLines(*WidgetTree, *YouBody, YouLines);
	ULethesButton* Close = ULethesButton::Make(*WidgetTree, TEXT("boton_secundario"), [this]() { ToggleYou(); });
	Close->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("cerrar_i")), nullptr, 14.0f);
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LethesUi::AddH(*Row, Close);
	LethesUi::AddV(*YouFooter, Row);
}

void ULethesLifeWidget::BuildWheel()
{
	// One sector drawn at the top, turned k x 360/7 degrees round the middle (manifest "rueda"); the icons and the
	// words at their radius, unturned. The hub says what is under the cursor.
	UCanvasPanel* Wheel = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(WheelSize);
	Size->SetHeightOverride(WheelSize);
	Size->SetContent(Wheel);
	UImage* Back = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	Back->SetBrush(LethesUi::Brush(TEXT("rueda_fondo")));
	UCanvasPanelSlot* BackSlot = Wheel->AddChildToCanvas(Back);
	BackSlot->SetSize(FVector2D(WheelSize, WheelSize));
	const TArray<LethesUi::FWheelSector>& Sectors = LethesUi::Wheel();
	for (int32 Index = 0; Index < Sectors.Num(); ++Index)
	{
		const float Degrees = 360.0f * static_cast<float>(Index) / static_cast<float>(FMath::Max(Sectors.Num(), 1));
		UImage* Sector = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Sector->SetBrush(LethesUi::Brush(TEXT("rueda_sector_normal")));
		Sector->SetRenderTransformPivot(FVector2D(0.5, 0.5));
		Sector->SetRenderTransformAngle(Degrees);
		UCanvasPanelSlot* SectorSlot = Wheel->AddChildToCanvas(Sector);
		SectorSlot->SetSize(FVector2D(WheelSize, WheelSize));
		SectorImages.Add(Sector);
		const double Radians = FMath::DegreesToRadians(static_cast<double>(Degrees));
		const FVector2D Centre(WheelSize * 0.5, WheelSize * 0.5);
		const FVector2D Out(FMath::Sin(Radians), -FMath::Cos(Radians));
		UImage* Icon = LethesUi::Icon(*WidgetTree, *Sectors[Index].Icon, 40.0f, TEXT("texto"));
		UCanvasPanelSlot* IconSlot = Wheel->AddChildToCanvas(Icon);
		IconSlot->SetAlignment(FVector2D(0.5, 0.5));
		IconSlot->SetPosition(Centre + Out * (IconRadius - 18.0));
		IconSlot->SetSize(FVector2D(40.0, 40.0));
		const FString Words = Sectors[Index].Key.IsEmpty() ? Sectors[Index].Text : Sectors[Index].Text + TEXT(" (") + Sectors[Index].Key + TEXT(")");
		UTextBlock* Text = LethesUi::Text(*WidgetTree, Words, EFont::Body, 15.0f, TEXT("texto"), false);
		Text->SetJustification(ETextJustify::Center);
		UCanvasPanelSlot* TextSlot = Wheel->AddChildToCanvas(Text);
		TextSlot->SetAlignment(FVector2D(0.5, 0.5));
		// At the sides the words would run over the icon: under it instead.
		const bool bSide = FMath::Abs(Out.Y) < 0.35;
		TextSlot->SetPosition(bSide ? Centre + Out * (IconRadius - 18.0) + FVector2D(0.0, 34.0) : Centre + Out * (TextRadius - 6.0));
		TextSlot->SetAutoSize(true);
	}
	HubText = LethesUi::Text(*WidgetTree, FString(), EFont::Body, 14.0f, TEXT("ocre"), true);
	HubText->SetJustification(ETextJustify::Center);
	USizeBox* Hub = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Hub->SetWidthOverride(140.0f);
	Hub->SetContent(HubText);
	UCanvasPanelSlot* HubSlot = Wheel->AddChildToCanvas(Hub);
	HubSlot->SetAlignment(FVector2D(0.5, 0.5));
	HubSlot->SetPosition(FVector2D(WheelSize * 0.5, WheelSize * 0.5));
	HubSlot->SetAutoSize(true);
	Size->SetVisibility(ESlateVisibility::Collapsed);
	LethesUi::Place(*RootCanvas, Size, FVector2D(0.5, 0.5), FVector2D(0.5, 0.5), FVector2D(0.0, 0.0));
	WheelPanel = Size;
}

void ULethesLifeWidget::Refresh(UGalSimSubsystem& InSim, const FGalSimSnapshotPtr& Snapshot, double Now)
{
	Sim = &InSim;
	if (AnswerUntil > 0.0 && Now > AnswerUntil)
	{
		AnswerUntil = 0.0;
		AnswerPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (!Snapshot.IsValid() || Snapshot == Shown)
	{
		return;
	}
	Shown = Snapshot;
	for (const FGalSimAnswer& Answer : Snapshot->Answers)
	{
		if (Answer.Number > ShownAnswer)
		{
			ShownAnswer = Answer.Number;
			// What the text answers before the new view: the view itself is already on screen part by part, and so is why
			// the time was cut; the menu of words to type has its buttons.
			TArray<FString> Lines;
			Answer.Text.ParseIntoArrayLines(Lines);
			FString Said;
			for (const FString& Line : Lines)
			{
				if (Line.StartsWith(FString::Chr(static_cast<TCHAR>(0x2014))))
				{
					break;
				}
				// Nor what the band says with its answers (the chat of the evening, at night).
				const bool bInBand = Snapshot->Life.Talks.ContainsByPredicate([&Line](const FGalSimTalk& Talk)
				{
					return Talk.Answered == 0 && Talk.AnswerNumbers.Num() > 0 && !Talk.Said.IsEmpty() && Line.Contains(Talk.Said);
				});
				if (!bInBand && !LethesUi::IsTyped(Line) && !Line.Contains(TEXT("(responder ")) && !Line.StartsWith(TEXT("(Se corta el tiempo")))
				{
					const FString Help = FString(TEXT(" (escribe ")) + FString::Chr(static_cast<TCHAR>(0x00AB)) + TEXT("ayuda") + FString::Chr(static_cast<TCHAR>(0x00BB)) + TEXT(")");
					Said += (Said.IsEmpty() ? FString() : FString(TEXT("\n"))) + Line.Replace(*Help, TEXT(""));
				}
			}
			// Only the end of a long one (the days of «dias»).
			TArray<FString> Kept;
			Said.ParseIntoArrayLines(Kept);
			if (Kept.Num() > MaxAnswerLines)
			{
				Kept.RemoveAt(0, Kept.Num() - MaxAnswerLines);
				Said = FString::Join(Kept, TEXT("\n"));
			}
			if (Said.TrimStartAndEnd().IsEmpty())
			{
				AnswerUntil = 0.0;
				AnswerPanel->SetVisibility(ESlateVisibility::Collapsed);
			}
			else
			{
				AnswerText->SetText(FText::FromString(Said.TrimEnd()));
				AnswerPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
				AnswerUntil = Now + AnswerSeconds;
			}
		}
	}
	const FGalSimLife& Life = Snapshot->Life;
	const int32 View = Life.bChoosing ? -2 - static_cast<int32>(Life.Cards.Num()) : Life.ViewNumber;
	int32 Answered = 0;
	for (const FGalSimTalk& Talk : Life.Talks)
	{
		Answered += Talk.Answered != 0 ? 1 : 0;
	}
	const FGalSimSheet* Sheet = bTheftsOpen ? TheftSheet(*Snapshot) : nullptr;
	const FGalSimSheet* You = bYouOpen ? Snapshot->Sheets.FindByPredicate([this](const FGalSimSheet& One) { return One.Key.Kind == YouTab && One.bValid; }) : nullptr;
	if (bYouOpen && (Life.bChoosing || Life.Person == 0))
	{
		ToggleYou();
	}
	else if (You != nullptr && You->Lines != YouLines)
	{
		RebuildYou(*Snapshot);
	}
	const bool bTheftsRead = Sheet != nullptr && Sheet->Lines != TheftLines;
	if (View != ShownView || Answered != ShownAnswered || Life.bChoosing || bTheftsRead)
	{
		ShownView = View;
		ShownAnswered = Answered;
		Rebuild(*Snapshot);
	}
}

FString ULethesLifeWidget::PersonName(int32 Id) const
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

void ULethesLifeWidget::Rebuild(const FGalSimSnapshot& Snapshot)
{
	const FGalSimLife& Life = Snapshot.Life;
	TopBox->ClearChildren();
	SceneBox->ClearChildren();
	BandBox->ClearChildren();
	AnswerCommands.Reset();
	bStopOpen = false;
	const auto Part = [&Life](int32 Index) -> TArray<FString>
	{
		return Life.ViewParts.IsValidIndex(Index) ? Life.ViewParts[Index].Lines : TArray<FString>();
	};

	if (Life.bChoosing)
	{
		// "Quien eres": the cards of the text, each one a button («elegir n»).
		LethesUi::AddV(*TopBox, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("quien_eres")), EFont::Title, 20.0f, TEXT("ocre"), false, 120));
		for (int32 Index = 0; Index < Life.Cards.Num(); ++Index)
		{
			const FString Command = FString::Printf(TEXT("elegir %d"), Index + 1);
			ULethesButton* Card = ULethesButton::Make(*WidgetTree, TEXT("boton_secundario"), [this, Command]() { Send(Command); });
			Card->SetLabel(*WidgetTree, Life.Cards[Index].Text, nullptr, 15.0f);
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UWidget* Face = FaceOf(Life.Cards[Index].Person, 64.0f))
			{
				LethesUi::AddH(*Row, Face, 12.0f);
			}
			LethesUi::AddH(*Row, Card, 0.0f, true)->SetVerticalAlignment(VAlign_Center);
			LethesUi::AddV(*BandBox, Row, 8.0f);
		}
		SceneBox->GetParent()->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SceneBox->GetParent()->SetVisibility(ESlateVisibility::HitTestInvisible);

	// The top: "-- Tarde · 22 de marzo de 300 a. C. · Comea (33 anos), de la casa de Burnus --", what is expected
	// of her, and why the time stopped.
	const TArray<FString> Header = Part(0);
	if (Header.Num() > 0)
	{
		const TArray<FString> Pieces = LethesUi::Parts(LethesUi::Unframe(Header[0]));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		FString Rest;
		for (int32 Index = 1; Index < Pieces.Num(); ++Index)
		{
			Rest += FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ") + Pieces[Index];
		}
		LethesUi::AddH(*Row, LethesUi::Text(*WidgetTree, Pieces.Num() > 0 ? Pieces[0] : FString(), EFont::Title, 18.0f, TEXT("ocre"), false, 80));
		LethesUi::AddH(*Row, LethesUi::Text(*WidgetTree, Rest, EFont::Body, 17.0f, TEXT("texto"), false));
		LethesUi::AddV(*TopBox, Row, 2.0f);
	}
	for (const FString& Line : Part(2))
	{
		LethesUi::AddV(*TopBox, LethesUi::Text(*WidgetTree, Line.TrimStartAndEnd(), EFont::Body, 14.0f, TEXT("texto_suave")));
	}
	if (Life.bCut && !Life.CutWords.IsEmpty())
	{
		LethesUi::AddV(*TopBox, LethesUi::Text(*WidgetTree, Life.CutWords, EFont::Italic, 14.0f, TEXT("ambar")));
	}
	// The stop of a theft whose party she leads: its title and the indented lines under it, on the band with
	// its buttons (at dawn the scene of the morning comes after them in the same part).
	TArray<FString> Stop;
	for (const int32 Index : {1, 3, 4, 5})
	{
		bool bInStop = false;
		for (const FString& Line : Part(Index))
		{
			if (Life.bLeadStop && Line.StartsWith(TEXT("ROBO DE "), ESearchCase::CaseSensitive))
			{
				bInStop = true;
			}
			else if (!Line.StartsWith(TEXT(" ")))
			{
				bInStop = false;
			}
			if (bInStop)
			{
				Stop.Add(Line);
				continue;
			}
			if (Index == 5)
			{
				continue; // who comes up: on the band
			}
			LethesUi::AddV(*SceneBox, LethesUi::Text(*WidgetTree, Line.TrimStartAndEnd(), EFont::Body, 14.0f, TEXT("texto")), 3.0f);
		}
	}

	const auto AddChoice = [this](UHorizontalBox& Row, int32 Number, const FString& Words, const FString& Command, bool bMain)
	{
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, bMain ? TEXT("boton_principal") : TEXT("boton_secundario"), [this, Command]() { Send(Command); });
		Button->SetLabel(*WidgetTree, Number > 0 ? FString::Printf(TEXT("%d "), Number) + Words : Words, nullptr, 15.0f);
		LethesUi::AddH(Row, Button, 10.0f);
	};
	// Who speaks: her face, her name and what she says (menus.md 20.6).
	const auto AddSaid = [this](int32 Speaker, const FString& Said)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UWidget* Face = FaceOf(Speaker, 84.0f))
		{
			LethesUi::AddH(*Row, Face, 16.0f);
		}
		UVerticalBox* Words = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		LethesUi::AddV(*Words, LethesUi::Text(*WidgetTree, PersonName(Speaker), EFont::Title, 15.0f, TEXT("ocre"), false, 120), 2.0f);
		LethesUi::AddV(*Words, LethesUi::Text(*WidgetTree, Said, EFont::Phrase, 22.0f, TEXT("texto")));
		LethesUi::AddH(*Row, Words, 0.0f, true)->SetVerticalAlignment(VAlign_Center);
		LethesUi::AddV(*BandBox, Row, 10.0f);
	};
	// The choices of the night and of a visit, with their number: from her eyes there is no cursor to press them.
	const auto AddKeyed = [this, &AddChoice](UHorizontalBox& Row, const TCHAR* Label, const TCHAR* Command, bool bMain)
	{
		AnswerCommands.Add(Command);
		AddChoice(Row, AnswerCommands.Num(), LethesUi::LabelString(Label), Command, bMain);
	};
	UHorizontalBox* Choices = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	bStopOpen = Stop.Num() > 0 && StopView != Life.ViewNumber;
	// The answers of the text above the band, or above the card.
	CastChecked<UCanvasPanelSlot>(AnswerPanel->Slot)->SetPosition(FVector2D(0.0, bStopOpen ? -480.0 : -250.0));
	if (bStopOpen)
	{
		if (StopSaidView != Life.ViewNumber)
		{
			StopSaidView = Life.ViewNumber;
			StopSaid.Reset();
		}
		for (const FString& Line : Stop)
		{
			FString Question;
			FString Note;
			TArray<LethesUi::FTheftChoice> Answers;
			if (LethesUi::TheftChoices(Line, Question, Answers, Note))
			{
				LethesUi::AddTheftChoices(*WidgetTree, *BandBox, Line, StopSaid, [this](const FString& Command) { SayStop(Command); });
				continue;
			}
			const bool bTitle = &Line == &Stop[0];
			LethesUi::AddV(*BandBox, LethesUi::Text(*WidgetTree, Line.TrimStartAndEnd(), bTitle ? EFont::Title : EFont::Body, 14.0f, bTitle ? TEXT("ocre") : TEXT("texto")), 3.0f);
		}
		// Put away, she can look and walk again; what was said stays.
		ULethesButton* Done = ULethesButton::Make(*WidgetTree, TEXT("boton_principal"), [this]()
		{
			StopView = Shown.IsValid() ? Shown->Life.ViewNumber : -1;
			if (Shown.IsValid())
			{
				Rebuild(*Shown);
			}
		});
		Done->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("robo_listo")), nullptr, 15.0f);
		LethesUi::AddH(*Choices, Done);
		LethesUi::AddV(*BandBox, Choices);
		CastChecked<USizeBox>(BandPanel)->SetWidthOverride(1080.0f);
		return;
	}
	bTheftsOpen = bTheftsOpen && Life.Thefts.Num() > 0;
	if (bTheftsOpen)
	{
		AddThefts(Snapshot);
		return;
	}

	// Who came up in this slot with something to answer (the subtitle, menus.md 20.6): the newest; or a chat of
	// this slot still unanswered. Its answers are the text's wheel (responder <chat> <n>, responder comida <n>).
	const FGalSimApproach* Asking = nullptr;
	for (const FGalSimApproach& Approach : Life.Approaches)
	{
		if (Life.Talks.ContainsByPredicate([&Approach](const FGalSimTalk& Talk) { return Talk.Number + 1 == Approach.Talk && Talk.Answered != 0; }))
		{
			continue; // said and answered
		}
		if (Approach.AnswerNumbers.Num() > 0 || (Approach.bCuts && !Approach.Line.IsEmpty()))
		{
			Asking = &Approach;
		}
	}
	if (Asking != nullptr)
	{
		const FString Name = PersonName(Asking->Who);
		// Without the line of the answers to type («1 ... 2 ... (responder 1 <1-3>)»): they are the buttons below.
		TArray<FString> Lines;
		Asking->Line.ParseIntoArrayLines(Lines);
		if (Asking->AnswerNumbers.Num() > 0)
		{
			Lines.RemoveAll([](const FString& Line) { return Line.Contains(TEXT("(responder ")); });
		}
		FString Said = FString::Join(Lines, TEXT("\n")).TrimStartAndEnd();
		if (!Name.IsEmpty() && Said.StartsWith(Name + TEXT(":")))
		{
			Said = Said.Mid(Name.Len() + 1).TrimStart(); // the name goes above, in small capitals
		}
		AddSaid(Asking->Who, Said);
		for (int32 Index = 0; Index < Asking->AnswerNumbers.Num() && Index < Asking->AnswerTexts.Num(); ++Index)
		{
			const int32 Number = Asking->AnswerNumbers[Index];
			const FString Command = Asking->Talk > 0 ? FString::Printf(TEXT("responder %d %d"), Asking->Talk, Number)
				: FString(Asking->Motive == ApproachFood ? TEXT("responder comida ") : TEXT("responder ")) + FString::FromInt(Number); // a loan, a trade
			while (AnswerCommands.Num() < Number)
			{
				AnswerCommands.Add(FString());
			}
			AnswerCommands[Number - 1] = Command;
			AddChoice(*Choices, Number, Asking->AnswerTexts[Index], Command, Index == 0);
		}
	}
	else
	{
		for (const FGalSimTalk& Talk : Life.Talks)
		{
			// What was said in the evening can still be answered at night («antes de dormir»).
			if ((Talk.Slot != Life.Slot && !(Life.Slot == 3 && Talk.Slot == 2)) || Talk.Answered != 0 || Talk.AnswerNumbers.Num() == 0)
			{
				continue;
			}
			BandBox->ClearChildren();
			Choices->ClearChildren();
			AnswerCommands.Reset();
			AddSaid(Talk.Who, Talk.Said);
			for (int32 Index = 0; Index < Talk.AnswerNumbers.Num() && Index < Talk.AnswerTexts.Num(); ++Index)
			{
				const int32 Number = Talk.AnswerNumbers[Index];
				const FString Command = FString::Printf(TEXT("responder %d %d"), Talk.Number + 1, Number);
				while (AnswerCommands.Num() < Number)
				{
					AnswerCommands.Add(FString());
				}
				AnswerCommands[Number - 1] = Command;
				AddChoice(*Choices, Number, Talk.AnswerTexts[Index], Command, Index == 0);
			}
		}
	}

	// The night closes the day (dormir, dormir-aqui, velar); the stop before a visit (go or stay, P1166).
	if (Life.Slot == 3 && !Life.bDead)
	{
		AddKeyed(*Choices, TEXT("dormir"), TEXT("dormir"), true);
		AddKeyed(*Choices, TEXT("dormir_aqui"), TEXT("dormir-aqui"), false);
		AddKeyed(*Choices, TEXT("velar"), TEXT("velar"), false);
	}
	else if (Life.bLeaving)
	{
		AddKeyed(*Choices, TEXT("ir_a_la_visita"), TEXT("seguir"), true);
		AddKeyed(*Choices, TEXT("quedarse"), TEXT("hacer cuidar"), false);
	}
	else if (AnswerCommands.Num() == 0)
	{
		AddChoice(*Choices, 0, LethesUi::LabelString(TEXT("seguir")), TEXT("seguir"), true);
		ULethesButton* WheelButton = ULethesButton::Make(*WidgetTree, TEXT("boton_secundario"), [this]() { ToggleWheel(); });
		WheelButton->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("rueda")), TEXT("ic_tarea_24"), 15.0f);
		LethesUi::AddH(*Choices, WheelButton, 10.0f);
	}
	if (Life.Thefts.Num() > 0)
	{
		ULethesButton* Theft = ULethesButton::Make(*WidgetTree, TEXT("boton_secundario"), [this]() { ToggleThefts(); });
		Theft->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("robo_tuyo")), nullptr, 15.0f);
		LethesUi::AddH(*Choices, Theft, 10.0f);
	}
	LethesUi::AddV(*BandBox, Choices);
	// Wide only with something said: from her eyes the ground is under it.
	USizeBox* Band = CastChecked<USizeBox>(BandPanel);
	if (BandBox->GetChildrenCount() > 1)
	{
		Band->SetWidthOverride(1080.0f);
	}
	else
	{
		Band->ClearWidthOverride();
	}
	// The keys, the first day of the life only.
	FirstDay = FirstDay < 0 ? Life.Day : FirstDay;
	if (Life.Day == FirstDay)
	{
		LethesUi::AddV(*BandBox, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("teclas_vida")), EFont::Body, 13.0f, TEXT("texto_suave"), false));
	}
	if (Life.Day == FirstDay && CanGoUp())
	{
		LethesUi::AddV(*BandBox, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("tecla_subir")), EFont::Body, 13.0f, TEXT("texto_suave"), false));
	}
}

void ULethesLifeWidget::AddThefts(const FGalSimSnapshot& Snapshot)
{
	const FGalSimSheet* Sheet = TheftSheet(Snapshot);
	TheftLines = Sheet != nullptr ? Sheet->Lines : TArray<FString>(); // the worker reads it once it is watched
	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LethesUi::FTheftDesk Desk;
	Desk.Pick = TheftPick;
	Desk.bSheGoes = true;
	Desk.Hers = Snapshot.Life.Thefts;
	Desk.Choose = [this](const LethesUi::FTheftPick& Pick) { PickTheft(Pick); };
	Desk.Send = [this](const FString& Command)
	{
		Send(Command); // what the text answers (what it costs, when) shows over the band
		if (bTheftsOpen)
		{
			ToggleThefts();
		}
	};
	Desk.AddLines = [this, List](const TArray<FString>& Lines) { LethesUi::AddLines(*WidgetTree, *List, Lines); };
	LethesUi::AddThefts(*WidgetTree, *List, TheftLines, Desk);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	Scroll->AddChild(List);
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetMaxDesiredHeight(TheftsHeight);
	Size->SetContent(Scroll);
	LethesUi::AddV(*BandBox, Size, 8.0f);
	ULethesButton* Close = ULethesButton::Make(*WidgetTree, TEXT("boton_principal"), [this]() { ToggleThefts(); });
	Close->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("cerrar_r")), nullptr, 15.0f);
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LethesUi::AddH(*Row, Close);
	LethesUi::AddV(*BandBox, Row);
	CastChecked<USizeBox>(BandPanel)->SetWidthOverride(1080.0f);
}

void ULethesLifeWidget::ToggleThefts()
{
	if (!Shown.IsValid() || (!bTheftsOpen && (Shown->Life.Thefts.Num() == 0 || bStopOpen)))
	{
		return;
	}
	bTheftsOpen = !bTheftsOpen;
	TheftPick = LethesUi::FTheftPick();
	if (bWheelOpen)
	{
		ToggleWheel();
	}
	Rebuild(*Shown);
}

void ULethesLifeWidget::PickTheft(const LethesUi::FTheftPick& Pick)
{
	TheftPick = Pick;
	if (Shown.IsValid())
	{
		Rebuild(*Shown);
	}
}

void ULethesLifeWidget::Send(const FString& Command)
{
	if (Sim != nullptr)
	{
		Sim->SendCommand(Command);
	}
	if (bWheelOpen)
	{
		ToggleWheel();
	}
}

void ULethesLifeWidget::Follow()
{
	Send(TEXT("seguir"));
}

void ULethesLifeWidget::Answer(int32 Number)
{
	if (AnswerCommands.IsValidIndex(Number - 1) && !AnswerCommands[Number - 1].IsEmpty())
	{
		Send(AnswerCommands[Number - 1]);
	}
}

void ULethesLifeWidget::ToggleWheel()
{
	if (!bWheelOpen && ShownView < 0)
	{
		return; // nobody to act with yet ("Quien eres")
	}
	bWheelOpen = !bWheelOpen;
	WheelPanel->SetVisibility(bWheelOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	PickerPanel->SetVisibility(ESlateVisibility::Collapsed);
	ShowWheelHover(-1);
}

int32 ULethesLifeWidget::SectorAt(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) const
{
	if (!bWheelOpen)
	{
		return -1;
	}
	// The wheel is in the middle of this widget (the whole screen): the angle from the top, clockwise.
	const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D Offset = Local - InGeometry.GetLocalSize() * 0.5;
	const double Distance = Offset.Size();
	if (Distance < RingInner || Distance > RingOuter)
	{
		return -1;
	}
	const int32 Count = FMath::Max(LethesUi::Wheel().Num(), 1);
	double Degrees = FMath::RadiansToDegrees(FMath::Atan2(Offset.X, -Offset.Y));
	Degrees = FMath::Fmod(Degrees + 360.0 + 180.0 / Count, 360.0);
	return FMath::Clamp(static_cast<int32>(Degrees / (360.0 / Count)), 0, Count - 1);
}

void ULethesLifeWidget::ShowWheelHover(int32 Sector)
{
	HoverSector = Sector;
	const TArray<LethesUi::FWheelSector>& Sectors = LethesUi::Wheel();
	for (int32 Index = 0; Index < SectorImages.Num(); ++Index)
	{
		const bool bOff = Sectors.IsValidIndex(Index) && ((Sectors[Index].Action == FName(TEXT("subir")) && !CanGoUp()));
		SectorImages[Index]->SetBrush(LethesUi::Brush(bOff ? TEXT("rueda_sector_apagado") : Index == Sector ? TEXT("rueda_sector_encima")
			: TEXT("rueda_sector_normal")));
	}
	// The hub: the sector under the cursor and, under it, what she is doing now (the agenda's name).
	FString Hub;
	if (Sectors.IsValidIndex(Sector))
	{
		const FName Action = Sectors[Sector].Action;
		Hub = Sectors[Sector].Text;
		if (Action == FName(TEXT("subir")) && !CanGoUp())
		{
			Hub = LethesUi::LabelString(TEXT("sin_organizador"));
		}
		else if (Action == FName(TEXT("llevas")))
		{
			Hub = LethesUi::LabelString(TEXT("tu_que"));
		}
	}
	if (Shown.IsValid() && Shown->ActivityNames.IsValidIndex(Shown->Life.Activity) && (Sector < 0 || Sectors[Sector].Action == FName(TEXT("seguir"))))
	{
		Hub += (Hub.IsEmpty() ? FString() : FString(TEXT("\n"))) + Shown->ActivityNames[Shown->Life.Activity];
	}
	HubText->SetText(FText::FromString(Hub));
}

FReply ULethesLifeWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const int32 Sector = SectorAt(InGeometry, InMouseEvent);
	if (Sector != HoverSector)
	{
		ShowWheelHover(Sector);
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply ULethesLifeWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const int32 Sector = SectorAt(InGeometry, InMouseEvent);
	if (Sector >= 0 && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		DoSector(Sector);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void ULethesLifeWidget::DoSector(int32 Sector)
{
	const TArray<LethesUi::FWheelSector>& Sectors = LethesUi::Wheel();
	if (!Sectors.IsValidIndex(Sector) || !Shown.IsValid())
	{
		return;
	}
	const FName Action = Sectors[Sector].Action;
	const FGalSimLife& Life = Shown->Life;
	if (Action == FName(TEXT("seguir")))
	{
		Send(TEXT("seguir"));
	}
	else if (Action == FName(TEXT("dormir")))
	{
		// At night or in the evening, close the day; by day, rest this slot (the text's «descansar»).
		Send(Life.Slot >= 2 ? TEXT("dormir") : TEXT("descansar"));
	}
	else if (Action == FName(TEXT("hablar")) || Action == FName(TEXT("otra")))
	{
		ShowPicker(Action);
	}
	else if (Action == FName(TEXT("ir")))
	{
		OpenMap();
	}
	else if (Action == FName(TEXT("subir")) && CanGoUp())
	{
		Send(TEXT("soltar"));
	}
	else if (Action == FName(TEXT("llevas")))
	{
		ToggleYou(); // what she carries comes with the inventory (objetos-e-inventario.md)
	}
	// "subir" in Una vida (no gestor there) is off.
}

bool ULethesLifeWidget::CanGoUp() const
{
	return Sim != nullptr && Sim->IsLedInCommon();
}

void ULethesLifeWidget::SayStop(const FString& Command)
{
	LethesUi::SayTheft(StopSaid, Command);
	Send(Command);
	if (Shown.IsValid())
	{
		Rebuild(*Shown);
	}
}

void ULethesLifeWidget::Leave()
{
	if (bWheelOpen)
	{
		ToggleWheel();
	}
	AnswerUntil = 0.0;
	AnswerPanel->SetVisibility(ESlateVisibility::Collapsed);
	bStopOpen = false;
	bTheftsOpen = false;
	if (bYouOpen)
	{
		ToggleYou();
	}
	FirstDay = -1; // the next one led shows the keys again
	Shown.Reset();
}

void ULethesLifeWidget::ShowPicker(FName What)
{
	if (!Shown.IsValid())
	{
		return;
	}
	PickerBox->ClearChildren();
	const FGalSimSnapshot& Snapshot = *Shown;
	const FGalSimLife& Life = Snapshot.Life;
	const auto Item = [this](const FString& Words, const FString& Command)
	{
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Command]() { Send(Command); });
		Button->SetLabel(*WidgetTree, Words, nullptr, 14.0f);
		LethesUi::AddV(*PickerBox, Button, 4.0f);
	};
	if (What == FName(TEXT("hablar")))
	{
		// Who is with her this slot (the copy of the day lived: same place and site), and the three topics of the text.
		for (const FGalSimPerson& Person : Snapshot.People)
		{
			if (Person.Id == Life.Person || !Person.Slots.IsValidIndex(Life.Slot) || Person.Slots[Life.Slot].Place != Life.Place)
			{
				continue;
			}
			if (Life.Site >= 0 && Life.Slot < 2 && Person.Sites.IsValidIndex(Life.Slot) && Person.Sites[Life.Slot] != Life.Site)
			{
				continue;
			}
			AddTalkTopics(Person.Id, Person.Name);
		}
	}
	else if (What == FName(TEXT("otra")))
	{
		// «hacer <tarea>»: the activities of the agenda in the text's words (it says no to what cannot be done).
		for (int32 Code = 0; Code < Snapshot.ActivityNames.Num() && Code < Snapshot.ActivityIds.Num(); ++Code)
		{
			Item(Snapshot.ActivityNames[Code], TEXT("hacer ") + Snapshot.ActivityIds[Code].ToString());
		}
		// And what is not a task: her meal, her wet clothes, letting the time go.
		LethesUi::AddV(*PickerBox, LethesUi::Band(*WidgetTree), 6.0f);
		for (const TCHAR* Order : {TEXT("comer-poco"), TEXT("no-comer"), TEXT("secarse"), TEXT("aguantar"), TEXT("hasta-que-acabe")})
		{
			if (FCString::Strcmp(Order, TEXT("hasta-que-acabe")) != 0 || !CanGoUp()) // led in El comun it is not an order
			{
				Item(LethesUi::LabelString(Order), Order);
			}
		}
	}
	PickerPanel->SetVisibility(ESlateVisibility::Visible);
}

void ULethesLifeWidget::AddTalkTopics(int32 PersonId, const FString& Name)
{
	LethesUi::AddV(*PickerBox, LethesUi::Text(*WidgetTree, Name, EFont::Title, 14.0f, TEXT("ocre"), false, 80), 2.0f);
	UHorizontalBox* Topics = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (const TCHAR* Topic : {TEXT("como-esta"), TEXT("ayuda"), TEXT("cuidame")})
	{
		const FString Command = FString::Printf(TEXT("hablar %d %s"), PersonId, Topic);
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this, Command]() { Send(Command); });
		Button->SetLabel(*WidgetTree, LethesUi::LabelString(Topic), nullptr, 13.0f);
		LethesUi::AddH(*Topics, Button, 4.0f);
	}
	LethesUi::AddV(*PickerBox, Topics, 8.0f);
}

void ULethesLifeWidget::TalkTo(int32 PersonId)
{
	if (bWheelOpen)
	{
		return;
	}
	ToggleWheel();
	if (bWheelOpen)
	{
		PickerBox->ClearChildren();
		AddTalkTopics(PersonId, PersonName(PersonId));
		PickerPanel->SetVisibility(ESlateVisibility::Visible);
	}
}

void ULethesLifeWidget::ShowLookedAt(bool bPoint, const FString& Words)
{
	if (bPoint == bPointShown && Words == LookedShown)
	{
		return;
	}
	bPointShown = bPoint;
	LookedShown = Words;
	const ESlateVisibility Named = bPoint && !Words.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	PointText->SetVisibility(bPoint ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	LookedText->SetText(FText::FromString(Words));
	LookedText->SetVisibility(Named);
	LookedKeyText->SetVisibility(Named);
}
