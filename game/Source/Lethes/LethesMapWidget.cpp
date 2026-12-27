// The map of the person of Una vida. See LethesMapWidget.h.
#include "LethesMapWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "LethesPlaces.h"
#include "LethesUi.h"

namespace LethesMapLayout
{
	// Design px (a canvas of 1600 x 900).
	constexpr float HideWidth = 1480.0f;
	constexpr float HideHeight = 860.0f;
	constexpr float DrawingSide = 780.0f;
	constexpr float DrawingLeft = 44.0f;
	constexpr float DrawingTop = 40.0f;
	constexpr float SideLeft = 870.0f;
	constexpr float SideWidth = 540.0f;
	constexpr float HerRadius = 11.0f;
	constexpr double HutRadiusCm = 260.0;

	FSlateBrush PictureBrush(UTexture2D* Texture, float Width, float Height)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(Width, Height);
		Brush.DrawAs = Texture != nullptr ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
		return Brush;
	}

	void Ring(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2D& Centre, double Radius, const FLinearColor& Ink, float Thick)
	{
		TArray<FVector2D> Points;
		for (int32 Step = 0; Step <= 24; ++Step)
		{
			const double Turn = UE_DOUBLE_TWO_PI * Step / 24.0;
			Points.Add(Centre + FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * Radius);
		}
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Ink, true, Thick);
	}
}

using LethesUi::EFont;
using namespace LethesMapLayout;

void ULethesMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree == nullptr)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LethesMapa"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	Hide = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(HideWidth);
	Size->SetHeightOverride(HideHeight);
	Size->SetContent(Hide);
	LethesUi::Place(*Root, Size, FVector2D(0.5, 0.5), FVector2D(0.5, 0.5), FVector2D::ZeroVector);

	const auto On = [this](UWidget* Widget, float Left, float Top, float Width, float Height)
	{
		UCanvasPanelSlot* PieceSlot = Hide->AddChildToCanvas(Widget);
		PieceSlot->SetPosition(FVector2D(Left, Top));
		PieceSlot->SetSize(FVector2D(Width, Height));
	};
	HideImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass()); // it takes the clicks: they do not reach the world
	On(HideImage, 0.0f, 0.0f, HideWidth, HideHeight);
	DrawingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	DrawingImage->SetVisibility(ESlateVisibility::HitTestInvisible);
	On(DrawingImage, DrawingLeft, DrawingTop, DrawingSide, DrawingSide);
	Names = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Names->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	On(Names, DrawingLeft, DrawingTop, DrawingSide, DrawingSide);
	Side = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	On(Side, SideLeft, 70.0f, SideWidth, HideHeight - 120.0f);
}

bool ULethesMapWidget::Load()
{
	if (bTried)
	{
		return Views.Num() > 0;
	}
	bTried = true;
	const FString Folder = FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Mapa"));
	FString Json;
	TSharedPtr<FJsonObject> Root;
	const TSharedPtr<FJsonObject>* Listed = nullptr;
	if (!FFileHelper::LoadFileToString(Json, *FPaths::Combine(Folder, TEXT("manifiesto.json"))) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid() || !Root->TryGetObjectField(TEXT("vistas"), Listed))
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no se lee el mapa de la persona (%s; tools/unreal/mapa_persona.py)"), *Folder);
		return false;
	}
	const auto Picture = [this, &Folder](const FString& File)
	{
		UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(FPaths::Combine(Folder, File));
		Drawings.Add(Texture);
		return Texture;
	};
	HideImage->SetBrush(PictureBrush(Picture(Root->GetStringField(TEXT("piel"))), HideWidth, HideHeight));
	for (const auto& Entry : (*Listed)->Values)
	{
		const TSharedPtr<FJsonObject> One = Entry.Value->AsObject();
		FView& Out = Views.AddDefaulted_GetRef();
		Out.Name = FName(*FString(*Entry.Key));
		Out.Drawing = Picture(One->GetStringField(TEXT("archivo")));
		Out.WestM = One->GetNumberField(TEXT("oeste_m"));
		Out.NorthM = One->GetNumberField(TEXT("norte_m"));
		Out.SideM = One->GetNumberField(TEXT("lado_m"));
	}
	return Views.Num() > 0;
}

const ULethesMapWidget::FView* ULethesMapWidget::View() const
{
	return Views.FindByPredicate([this](const FView& One) { return One.Name == Shown; });
}

bool ULethesMapWidget::OnDrawing(const FVector2D& AtCm, FVector2D& OutDesign) const
{
	const FView* Now = View();
	if (Now == nullptr)
	{
		return false;
	}
	// Unreal: X = east, Y = -north, in cm.
	OutDesign = FVector2D(AtCm.X / 100.0 - Now->WestM, Now->NorthM + AtCm.Y / 100.0) * (DrawingSide / Now->SideM);
	const double Edge = 14.0;
	return OutDesign.X > Edge && OutDesign.Y > Edge && OutDesign.X < DrawingSide - Edge && OutDesign.Y < DrawingSide - Edge;
}

void ULethesMapWidget::Open(const FGalSimSnapshotPtr& Snapshot, const FLethesPlaces& Land, const FString& Name)
{
	if (!Load() || !Snapshot.IsValid())
	{
		return;
	}
	Who = Name;
	Picked = NAME_None;
	Places.Reset();
	Huts.Reset();
	bHasHome = false;
	const FGalSimPerson* Her = Snapshot->People.FindByPredicate([&Snapshot](const FGalSimPerson& One) { return One.Id == Snapshot->Life.Person; });
	for (const FGalSimWork& Work : Snapshot->Works)
	{
		const bool bHers = Her != nullptr && Her->SleepsInWork != 0 && Work.Id == Her->SleepsInWork;
		if (bHers || Snapshot->People.ContainsByPredicate([&Work](const FGalSimPerson& One) { return One.SleepsInWork == Work.Id; }))
		{
			Huts.Add(Work.PositionCm);
			HomeCm = bHers ? Work.PositionCm : HomeCm;
			bHasHome = bHasHome || bHers;
		}
	}
	const FLethesPath* ToOld = Land.PathTo(TEXT("alto_do_castro"));
	const FVector2D Old = ToOld != nullptr && ToOld->PointsCm.Num() > 0 ? FVector2D(ToOld->PointsCm.Last().X, ToOld->PointsCm.Last().Y) : FVector2D::ZeroVector;
	// While her hut is not finished she sleeps in the old castro: her house is there.
	Places.Add({TEXT("casa"), TEXT("casa"), LethesUi::LabelString(TEXT("mapa_tu_casa")), bHasHome ? HomeCm : Old, true});
	Places.Add({TEXT("croa"), TEXT("croa"), LethesUi::LabelString(TEXT("mapa_croa")), FVector2D::ZeroVector, true});
	Places.Add({TEXT("castro_viejo"), TEXT("casa"), LethesUi::LabelString(TEXT("mapa_castro_viejo")), Old, !bHasHome});
	for (int32 Code = 0; Code < Snapshot->SiteLabels.Num() && Code < Snapshot->Zones.SiteNames.Num(); ++Code)
	{
		const FLethesArea* Area = Land.Site(Snapshot->SiteLabels[Code]);
		if (Area != nullptr && !Area->bOutsideCrop) // the high pastures are off the drawing
		{
			Places.Add({Area->Id, Area->Place, Snapshot->Zones.SiteNames[Code], FVector2D(Area->WorkPointCm.X, Area->WorkPointCm.Y), true});
		}
	}
	Rebuild();
}

void ULethesMapWidget::MoveHer(const FVector& PlaceCm, float YawDeg)
{
	HerCm = FVector2D(PlaceCm.X, PlaceCm.Y);
	HerYaw = YawDeg;
}

void ULethesMapWidget::ShowView(FName Name)
{
	Shown = Name;
	Rebuild();
}

void ULethesMapWidget::Pick(FName Id)
{
	Picked = Id;
	Rebuild();
}

void ULethesMapWidget::Rebuild()
{
	Names->ClearChildren();
	Side->ClearChildren();
	const FView* Now = View();
	DrawingImage->SetBrush(PictureBrush(Now != nullptr ? Now->Drawing : nullptr, DrawingSide, DrawingSide));

	const FPlace* Chosen = Places.FindByPredicate([this](const FPlace& One) { return One.Id == Picked; });
	const auto Plate = [](const TCHAR* Colour, float Alpha)
	{
		FSlateBrush Brush; // plain: the frames of the kit would cut words this small
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.OutlineSettings = FSlateBrushOutlineSettings(4.0f);
		Brush.TintColor = FSlateColor(LethesUi::Color(Colour).CopyWithNewOpacity(Alpha));
		return Brush;
	};
	for (const FPlace& One : Places)
	{
		FVector2D At;
		if (!OnDrawing(One.AtCm, At) || (One.Id == TEXT("casa") && !bHasHome))
		{
			continue; // her house in the old castro goes under its name
		}
		const bool bChosen = &One == Chosen;
		const FName Id = One.Id;
		ULethesButton* Name = ULethesButton::MakeWith(*WidgetTree, bChosen ? Plate(TEXT("tinta"), 0.95f) : Plate(TEXT("papel_claro"), 0.78f),
			bChosen ? Plate(TEXT("tinta"), 0.95f) : Plate(TEXT("papel_claro"), 1.0f), LethesUi::Color(bChosen ? TEXT("papel_claro") : One.Id == TEXT("casa") ? TEXT("almagre") : TEXT("tinta")),
			[this, Id]() { Pick(Id); });
		const FString Words = One.Id == TEXT("castro_viejo") && !bHasHome ? One.Words + FString(TEXT(" (")) + LethesUi::LabelString(TEXT("mapa_tu_casa")) + TEXT(")") : One.Words;
		Name->SetLabel(*WidgetTree, TEXT(" ") + Words + TEXT(" "), nullptr, 16.0f, EFont::Phrase);
		UCanvasPanelSlot* NameSlot = Names->AddChildToCanvas(Name);
		NameSlot->SetAutoSize(true);
		// Under its place (what is north of the croa, over it); at the sides, inwards.
		const bool bOver = One.AtCm.Y < -1000.0;
		NameSlot->SetAlignment(FVector2D(FMath::Clamp((At.X - 60.0) / (DrawingSide - 120.0), 0.0, 1.0) < 0.12 ? 0.0 : At.X > DrawingSide - 90.0 ? 1.0 : 0.5, bOver ? 1.0 : 0.0));
		NameSlot->SetPosition(At + FVector2D(0.0, bOver ? -10.0 : One.Id == TEXT("castro_viejo") ? 22.0 : 7.0));
	}

	LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("mapa_titulo")) + TEXT(" ") + Who, EFont::Title, 30.0f, TEXT("tinta_titulo"), true, 40), 16.0f);
	UHorizontalBox* Two = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (const TCHAR* Name : {TEXT("castro"), TEXT("alrededores")})
	{
		const FName Which(Name);
		ULethesButton* Button = ULethesButton::Make(*WidgetTree, Which == Shown ? TEXT("boton_cinta_principal") : TEXT("boton_cinta"), [this, Which]() { ShowView(Which); });
		Button->SetLabel(*WidgetTree, LethesUi::LabelString(*(FString(TEXT("mapa_vista_")) + Name)), nullptr, 16.0f);
		LethesUi::AddH(*Two, Button, 8.0f);
	}
	LethesUi::AddV(*Side, Two, 28.0f);
	if (Chosen != nullptr)
	{
		LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, Chosen->Words, EFont::Phrase, 26.0f, TEXT("tinta")), 10.0f);
		if (Chosen->bGo)
		{
			ULethesButton* There = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta_principal"), [this, Place = Chosen->Place, Site = Chosen->Place == Chosen->Id ? FName() : Chosen->Id]() { Go(Place, Site); });
			There->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("mapa_ir_alli")), nullptr, 18.0f);
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			LethesUi::AddH(*Row, There);
			LethesUi::AddV(*Side, Row, 8.0f);
			LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("mapa_que_pasa")), EFont::Body, 14.0f, TEXT("tinta2")), 20.0f);
		}
		else
		{
			LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("mapa_castro_viejo_no")), EFont::Body, 14.0f, TEXT("tinta2")), 20.0f);
		}
	}
	else
	{
		LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("mapa_elige")), EFont::Body, 16.0f, TEXT("tinta")), 20.0f);
	}
	ULethesButton* Shut = ULethesButton::Make(*WidgetTree, TEXT("boton_cinta"), [this]() { Close(); });
	Shut->SetLabel(*WidgetTree, LethesUi::LabelString(TEXT("mapa_cerrar")), nullptr, 15.0f);
	UHorizontalBox* Last = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LethesUi::AddH(*Last, Shut);
	LethesUi::AddV(*Side, Last, 40.0f);
	LethesUi::AddV(*Side, LethesUi::Text(*WidgetTree, LethesUi::LabelString(TEXT("mapa_codice")), EFont::Italic, 15.0f, TEXT("tinta2")));
}

int32 ULethesMapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, Geometry, Culling, Out, Layer, Style, bParentEnabled) + 1;
	const FView* Now = View();
	if (Now == nullptr)
	{
		return Top;
	}
	const FVector2D Corner = (FVector2D(Geometry.GetLocalSize()) - FVector2D(HideWidth, HideHeight)) * 0.5 + FVector2D(DrawingLeft, DrawingTop);
	FVector2D At;
	for (const FVector2D& Hut : Huts)
	{
		if (OnDrawing(Hut, At))
		{
			const bool bHers = bHasHome && Hut.Equals(HomeCm, 1.0);
			Ring(Out, Top, Geometry, Corner + At, FMath::Max(HutRadiusCm / 100.0 * DrawingSide / Now->SideM, 2.5), LethesUi::Color(bHers ? TEXT("almagre") : TEXT("tinta")), bHers ? 3.0f : 1.8f);
		}
	}
	for (const FPlace& One : Places)
	{
		if (One.Id != TEXT("casa") && One.Id != TEXT("croa") && OnDrawing(One.AtCm, At))
		{
			Ring(Out, Top, Geometry, Corner + At, 3.0, LethesUi::Color(TEXT("tinta")), 2.5f);
		}
	}
	// She, and which way she looks (Unreal's yaw: 0 to the east, 90 to the south, as on the drawing).
	if (OnDrawing(HerCm, At))
	{
		const FVector2D Her = Corner + At;
		const FLinearColor Red = LethesUi::Color(TEXT("almagre"));
		Ring(Out, Top + 1, Geometry, Her, HerRadius, LethesUi::Color(TEXT("papel_claro")), 6.0f);
		Ring(Out, Top + 2, Geometry, Her, HerRadius, Red, 3.0f);
		Ring(Out, Top + 2, Geometry, Her, 2.0, Red, 4.0f);
		const auto Out2 = [this](double Turn, double Far)
		{
			const double Way = FMath::DegreesToRadians(HerYaw + Turn);
			return FVector2D(FMath::Cos(Way), FMath::Sin(Way)) * Far;
		};
		const TArray<FVector2D> Point = {Her + Out2(-28.0, HerRadius + 3.0), Her + Out2(0.0, HerRadius + 15.0), Her + Out2(28.0, HerRadius + 3.0)};
		FSlateDrawElement::MakeLines(Out, Top + 2, Geometry.ToPaintGeometry(), Point, ESlateDrawEffect::None, Red, true, 3.5f);
	}
	return Top + 2;
}
