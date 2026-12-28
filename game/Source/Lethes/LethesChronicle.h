// The Cronica (decision 0102; Xoan's mock-up docs/capturas/maqueta/cronica-eco.png, made by
// tools/render/interfaz_kit/cronica.py, which has the measures): on top «Lo importante», what stays until it is looked
// at (the grave, and a theft as one story that unfolds in order); below «Dia a dia» with the line of time, the
// repeated joined and no test numbers; the filters (todo, mi casa, el castro, vecinos); a mark on what came of an
// order of yours; and «Ir alli», which takes the camera to the person, the house or the site.
//
// Every sentence is the text's: the news of each report with what galsim_news says of them (FGalSimReportLine:
// Words, When, Title, State, Steps; the flags are decided in the core, news_text.cpp). Here they are only kept from
// report to report (a story that goes on takes its new steps), filtered and given the kit's look. The labels are
// the rotulos «cronica_*» of game/Datos/interfaz.json.
#pragma once

#include "CoreMinimal.h"

#include "GalSimTypes.h"

class UVerticalBox;
class UWidget;
class UWidgetTree;

// The filters of the Cronica, in the order of their chips.
enum class ELethesChronicleFilter : uint8
{
	All,
	MyHouse,
	Castro,
	Neighbours,
};

struct FLethesChronicleEntry
{
	int32 Number = 0;        // made here, in the order they came (a story that goes on keeps its own)
	int32 Order = 0;         // the last time it came (a story that goes on comes up again)
	FGalSimReportLine Line;  // the text's line with what the Cronica reads of it
	bool bLooked = false;    // «Lo importante»: opened or gone to
	bool bOpen = false;      // a story unfolded
};

// What the panel needs from the gestor: the filter, «mi casa», and what its buttons do.
struct FLethesChronicleView
{
	ELethesChronicleFilter Filter = ELethesChronicleFilter::All;
	int32 MyHouse = 0;          // the house of the person led or followed; 0 none
	FString MyHouseOf;          // her name, for «mi casa: la de ...»
	TFunction<void(ELethesChronicleFilter)> Choose;
	TFunction<void(const FGalSimReportLine&)> GoThere;
	TFunction<void()> Rebuild;  // after folding or unfolding
};

class FLethesChronicle
{
public:
	void Reset();

	// The news of a new report: a line, an entry (newest first); a story already here takes the new steps and, if it
	// is important, is to be looked at again.
	void Take(const FGalSimReport& Report);

	// What the panel shows, as text: rebuilt only when it changes (a new report, a fold, the filter).
	uint32 Version() const { return Changes; }

	// Fills the body of the panel (UpdatePanel of the gestor).
	void Build(UWidgetTree& Tree, UVerticalBox& Body, const FLethesChronicleView& View);

	bool IsEmpty() const { return Entries.Num() == 0; }

	static bool Passes(const FGalSimReportLine& Line, ELethesChronicleFilter Filter, int32 MyHouse);
	// The kit's icon of a line by its event kind (event_kinds.hpp).
	static const TCHAR* IconOf(const FGalSimReportLine& Line);
	// «Ir alli» can take the camera somewhere.
	static bool HasPlace(const FGalSimReportLine& Line);

	// The tour of the PC (tareas-pc.md 3.41): the Index-th entry in view (what is on top first, then day by day), to
	// go there or to unfold it as a click would.
	const FGalSimReportLine* ShownForTest(int32 Index, const FLethesChronicleView& View, bool bOpen);

private:
	bool InTop(const FLethesChronicleEntry& Entry) const { return Entry.Line.bImportant && (!Entry.bLooked || Entry.bOpen); }
	FLethesChronicleEntry* Find(int32 Number);
	void Toggle(int32 Number);
	void Looked(int32 Number);
	UWidget* MakeImportant(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, const FLethesChronicleView& View);
	UWidget* MakeRow(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, const FString& DayLabel, bool bFirstOfDay,
		const FLethesChronicleView& View);
	UWidget* MakeGo(UWidgetTree& Tree, const FLethesChronicleEntry& Entry, bool bLabel, const FLethesChronicleView& View);
	UWidget* MakeSteps(UWidgetTree& Tree, const FGalSimReportLine& Line, float Indent);

	TArray<FLethesChronicleEntry> Entries;
	int32 Made = 0;
	int32 Came = 0;
	uint32 Changes = 0;
};
