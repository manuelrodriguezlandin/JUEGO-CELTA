// The interface kit in C++ (U2-U3; ADR 0045 "La interfaz del gestor"): Xoan's pieces (game/Fuentes/Interfaz,
// imported by tools/unreal/interfaz.ps1 to /Game/Interfaz/Texturas/T_<piece>) made into Slate brushes with the
// sizes and 9-slice margins of the manifest, its palette, its three fonts and the labels of the buttons
// (game/Datos/interfaz.json). Every widget of the gestor and of Una vida is built in C++ from these, with no
// Blueprint and no asset made by hand in the editor: the brushes are built here from the textures, so the
// SB_<piece> assets of interfaz.ps1 are not needed (if the brush factory is closed to Python, nothing is lost).
//
// The tables (Pieces, Palette, Fonts in LethesUi.cpp) are checked by tools/validar_unreal.py against the
// manifest: one row per line with a fixed form. Without the kit imported, every brush is a flat panel of the
// palette's colour and the fonts are the engine's: the interface still works, plainer (said once in the log).
//
// Sizes are design px of Xoan's 1600 x 900 canvas: with the DPI curve of Config/DefaultEngine.ini (900 -> 1.0,
// 1800 -> 2.0, shortest side) a piece measures in UMG what "tamano" says. Font sizes are given in design px
// (the manifest's) and turned into Slate points (x 0.75: Slate draws a point as 96/72 px).
//
// The phrases never come from here: every sentence on screen is a line of the text (galsim_game_*, through the
// snapshot of the day). Here there are only the labels of buttons, tabs and keys (menus.md 4.2, 20.2).
#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

#include "LethesUi.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UHorizontalBox;
class UHorizontalBoxSlot;
class UImage;
class UTextBlock;
class UVerticalBox;
class UVerticalBoxSlot;
class UEditableTextBox;
class UWidget;
class UWidgetTree;

namespace LethesUi
{
	// How a piece is drawn ("dibujo" of the manifest): imagen, caja (9-slice box), borde (only the frame),
	// mosaico (tiled both ways for the paper, across for the bands).
	enum class EDraw : uint8
	{
		Image,
		Box,
		Border,
		TileBoth,
		TileX,
	};

	struct FPiece
	{
		const TCHAR* Name;
		int32 Width;  // "tamano", design px
		int32 Height;
		EDraw Draw;
		int32 Left;   // "margen", design px (9-slice pieces)
		int32 Top;
		int32 Right;
		int32 Bottom;
	};

	const FPiece* FindPiece(const TCHAR* Name);

	// The brush of a piece, from /Game/Interfaz/Texturas/T_<piece> with its size and margins; tinted (the white
	// icons and the masks take the colour of the palette). Without the texture, a flat panel of the tint.
	FSlateBrush Brush(const TCHAR* Name, const FLinearColor& Tint = FLinearColor::White);

	// The same brush at another size (an icon of 48 drawn at 32, a bar stretched to its widget).
	FSlateBrush BrushSized(const TCHAR* Name, float Width, float Height, const FLinearColor& Tint = FLinearColor::White);

	// A colour of the manifest's palette ("texto", "ocre", "sem_verde"...); magenta for an unknown name.
	FLinearColor Color(const TCHAR* Name);

	// The fonts of the manifest: titles and small caps (Marcellus SC), the interface (Alegreya Sans, regular,
	// medium and italic) and the people's phrases (Alegreya).
	enum class EFont : uint8
	{
		Title,
		Body,
		BodyMedium,
		Italic,
		Phrase,
		Mono, // the engine's monospaced face: the text's tables, whose columns are aligned with spaces
	};

	// DesignPx: the size in design px of the manifest ("barra 24-30", "cuerpo 14-16"...); LetterSpacing in
	// thousandths of an em (the small-caps labels: 120).
	FSlateFontInfo Font(EFont Face, float DesignPx, int32 LetterSpacing = 0);

	// A label of game/Datos/interfaz.json ("rotulos"); the key itself if it is missing (and the log says so once).
	FText Label(const TCHAR* Key);
	FString LabelString(const TCHAR* Key);

	// The seven sectors of the wheel of Una vida, clockwise from the top (manifest "rueda"; interfaz.json "rueda").
	struct FWheelSector
	{
		FString Text;
		FString Key;  // the key shown beside it ("F", "Tab"...), empty if none
		FString Icon; // a piece of the kit
		FName Action; // what it does (ULethesLifeWidget)
	};
	const TArray<FWheelSector>& Wheel();

	// The buttons of the gestor's bottom row (interfaz.json "botones"): label, key, icon and whether the demo has it.
	struct FBottomButton
	{
		FName Id;
		FString Text;
		FString Key;
		FString Icon;
		bool bOn = false;
		FString Why; // the label shown on a button that is off (why it is not there yet)
	};
	const TArray<FBottomButton>& BottomButtons();

	// Pieces of the text's lines (never new phrases): what follows a prefix ("Despensa: ..."), the parts of a
	// line split by " · ", a line without its frame ("== ... ==", "-- ... --").
	FString After(const FString& Line, const TCHAR* Prefix);
	TArray<FString> Parts(const FString& Line);
	FString Unframe(const FString& Line);
	// The pieces of a line split by runs of MinSpaces spaces or more (the columns of the text's tables).
	TArray<FString> Runs(const FString& Line, int32 MinSpaces = 3);
	// A line that only says what to type («Escribe «meta <n.º>»...», the menu «> seguir · hacer...»): on screen there
	// are buttons for it.
	bool IsTyped(const FString& Line);

	// A line of the stop of a theft that lists what can be answered («perseguir ya | perseguir juntar <n> (...) |
	// perseguir dejar», «encuentro pelear | hablar | asustar | dejar (...)»; with two thefts the number goes first,
	// «perseguir 3 ya»): the order of each choice with its label, the label of the question and the text's own note.
	struct FTheftChoice
	{
		FString Label;
		FString Command;
	};
	bool TheftChoices(const FString& Line, FString& OutQuestion, TArray<FTheftChoice>& OutChoices, FString& OutNote);
	// Those as a question, a row of buttons (the ones said, marked) and the note. SayTheft keeps the last said of a line.
	void AddTheftChoices(UWidgetTree& Tree, UVerticalBox& Box, const FString& Line, const TArray<FString>& Said, TFunction<void(const FString&)> Send);
	void SayTheft(TArray<FString>& Said, const FString& Command);
	// The panel «robos» with buttons: under each theft not known yet, what to do («acusar», «ver-ganado», «preguntar»,
	// «dejarlo»), then with which neighbour and, for asking around, who goes; «ir-a-por» on the known ones. The words
	// and the numbers are the text's. bSheGoes: Una vida, where she goes herself and decides only on the thefts in Hers.
	struct FTheftPick
	{
		FString Theft;     // its number; empty: nothing being chosen
		FName Verb;
		FString Neighbour; // its number in the text's list
	};
	struct FTheftDesk
	{
		FTheftPick Pick;
		TArray<TPair<int32, FString>> Goers;
		bool bSheGoes = false;
		TArray<int32> Hers;
		TFunction<void(const FTheftPick&)> Choose; // rebuilds the panel with it
		TFunction<void(const FString&)> Send;
		TFunction<void(const TArray<FString>&)> AddLines; // writes the text's lines in the box
	};
	void AddThefts(UWidgetTree& Tree, UVerticalBox& Box, const TArray<FString>& Lines, const FTheftDesk& Desk);
	// A line whose columns are aligned with spaces (three or more together after its indent).
	bool IsTabular(const FString& Line);

	// The light words the text writes after a figure of the larder ("verde", "ámbar", "ROJO", "no cuenta"):
	// 0 red, 1 amber, 2 green, 3 none (GALSIM_LIGHT_...), -1 if the cell ends in none of them. OutRest: the cell
	// without the word.
	int32 LightOf(const FString& Cell, FString& OutRest);

	// The semaphore piece of a light at 16 or 28 px (each colour with its shape: full, half, empty, square).
	const TCHAR* LightPiece(int32 Light, bool bLarge);

	// Small builders on a widget tree (every widget of the interface is made with them).
	// In capitals, also the letters with an accent (FString::ToUpper leaves them small: DoNDE).
	inline FString Upper(const FString& Words) { return FText::FromString(Words).ToUpper().ToString(); }
	UTextBlock* Text(UWidgetTree& Tree, const FString& Value, EFont Face, float DesignPx, const TCHAR* ColorName,
		bool bWrap = true, int32 LetterSpacing = 0);
	// A kit piece as an image of Size x Size, tinted with a colour of the palette.
	UImage* Icon(UWidgetTree& Tree, const TCHAR* Piece, float Size, const TCHAR* Tint);
	// A widget on a canvas at a position from an anchor, sized by its content.
	UCanvasPanelSlot* Place(UCanvasPanel& Canvas, UWidget* Widget, const FVector2D& Anchor, const FVector2D& Alignment,
		const FVector2D& Position);
	UHorizontalBoxSlot* AddH(UHorizontalBox& Box, UWidget* Widget, float Right = 0.0f, bool bFill = false);
	UVerticalBoxSlot* AddV(UVerticalBox& Box, UWidget* Widget, float Bottom = 0.0f);
	// The text as it is in a box: its indent kept, its tables in columns, its headings in the titles' face. Own takes a line
	// to draw it its own way (true).
	void AddLines(UWidgetTree& Tree, UVerticalBox& Box, const TArray<FString>& Lines, int32 From = 0, bool bOnPaper = false,
		TFunction<bool(const FString&)> Own = nullptr);
	// The face of a person in the ring of the cards (the provisional portraits; the icon of people without them).
	FString PortraitName(int32 Person, bool bMale, int32 AgeYears);
	UWidget* Portrait(UWidgetTree& Tree, int32 Person, bool bMale, int32 AgeYears, float Size);
	// A panel of cristal at a side of the screen, under the bar: its body scrolls and its footer is always in sight.
	UWidget* GlassPanel(UWidgetTree& Tree, UCanvasPanel& Canvas, bool bRight, float Width, float MaxHeight, float Top,
		UVerticalBox*& OutBody, UVerticalBox*& OutFooter);
	// The sogueado band between the parts of a panel (manifest "motivos").
	UWidget* Band(UWidgetTree& Tree);

	// How many days an errand lasts: 1, 3 or 7, the chosen one lit.
	UWidget* DaysRow(UWidgetTree& Tree, int32 Chosen, TFunction<void(int32)> Choose);

	// The dark box where an order of the text is typed.
	UEditableTextBox* CommandInput(UWidgetTree& Tree);
}

// A button of the kit that calls a C++ function when clicked (UButton's click is a dynamic delegate; this one
// forwards it, so that rows made at run time, one per proposal or answer, need no UFUNCTION each).
UCLASS()
class LETHES_API ULethesButton : public UButton
{
	GENERATED_BODY()

public:
	// Makes a button of a kit family ("boton_principal", "boton_secundario", "boton_cinta", "boton_cinta_principal",
	// "boton_abajo", "boton_velocidad"): its four (or five) states, padding and text colour from the manifest.
	static ULethesButton* Make(UWidgetTree& Tree, const TCHAR* Family, TFunction<void()> InAction);

	// A button drawn with two brushes of its own (a warning's background, a tab with no frame).
	static ULethesButton* MakeWith(UWidgetTree& Tree, const FSlateBrush& InNormal, const FSlateBrush& InHovered,
		const FLinearColor& InText, TFunction<void()> InAction);

	// The content: an optional icon (a kit piece, tinted with the text colour) and a label.
	void SetLabel(UWidgetTree& Tree, const FString& Label, const TCHAR* Icon = nullptr, float TextPx = 15.0f,
		LethesUi::EFont Face = LethesUi::EFont::Body);

	// The active look of the speeds (boton_velocidad_activo) and of an open panel (pulsado), on or off.
	void SetActive(bool bActive);

	// On or off ("apagado": greyed, with the text colour of the manifest) and why, as a tooltip.
	void SetOn(bool bOn, const FString& Why = FString());

	TFunction<void()> Action;

private:
	UFUNCTION()
	void HandleClicked();

	FButtonStyle Normal;
	FButtonStyle Active;
	FLinearColor TextOn = FLinearColor::White;
	FLinearColor TextOff = FLinearColor::Gray;
	UPROPERTY()
	TObjectPtr<UTextBlock> LabelText;
	UPROPERTY()
	TObjectPtr<class UImage> IconImage;
	bool bIsActive = false;
};
