// The map of the person of Una vida (M, or "Ir a..." of the wheel; menus.md 20.3, P347): what she knows of the valley,
// drawn on a hide by tools/unreal/mapa_persona.py (game/Fuentes/Mapa), with the names in the text's words, where she is and
// which way she looks, and the huts of the castro with hers marked. A click on a place she knows, and "Ir alli": the
// text's «ir <lugar>» and the scene puts her there (ALethesScene::SendLed). No other people on it, and no figures.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "GalSimTypes.h"

#include "LethesMapWidget.generated.h"

class FLethesPlaces;
class UCanvasPanel;
class UImage;
class UTexture2D;
class UVerticalBox;

UCLASS()
class LETHES_API ULethesMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// She goes to a place of the agenda and, there, to a site ("" the one of her own).
	TFunction<void(FName Place, FName Site)> Go;
	TFunction<void()> Close;

	void Open(const FGalSimSnapshotPtr& Snapshot, const FLethesPlaces& Places, const FString& Name);
	void MoveHer(const FVector& PlaceCm, float YawDeg); // every frame while it is open
	void ShowView(FName Name); // "castro", "alrededores"
	void Pick(FName Id);       // a site, "casa" or "croa"

protected:
	virtual void NativeOnInitialized() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
		int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	struct FView
	{
		FName Name;
		UTexture2D* Drawing = nullptr; // kept by Drawings
		double WestM = 0.0;
		double NorthM = 0.0;
		double SideM = 1.0;
	};
	struct FPlace
	{
		FName Id;
		FName Place;
		FString Words;
		FVector2D AtCm = FVector2D::ZeroVector;
		bool bGo = true;
	};
	bool Load();
	void Rebuild();
	const FView* View() const;
	bool OnDrawing(const FVector2D& AtCm, FVector2D& OutDesign) const; // from the corner of the drawing, design px

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> Drawings;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> Hide;   // the skin with everything on it

	UPROPERTY()
	TObjectPtr<UImage> HideImage;

	UPROPERTY()
	TObjectPtr<UImage> DrawingImage;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> Names;  // over the drawing

	UPROPERTY()
	TObjectPtr<UVerticalBox> Side;   // the title, the two views, the place chosen

	TArray<FView> Views;
	TArray<FPlace> Places;
	TArray<FVector2D> Huts;
	FString Who;
	FName Shown = TEXT("alrededores");
	FName Picked;
	FVector2D HerCm = FVector2D::ZeroVector;
	FVector2D HomeCm = FVector2D::ZeroVector;
	bool bHasHome = false;
	float HerYaw = 0.0f;
	bool bTried = false;
};
