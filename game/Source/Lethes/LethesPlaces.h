// Places on the relief (data/lugares_terreno.json, Xoan and Roi; P1035, demo-unreal.md 14): the crop of the
// 2 x 2 km relief, the building plots, the area and work point of each site and place of the agenda, and the
// paths from the croa. Plain C++, read once per data folder and then only read (game thread). Every position
// is in Unreal centimetres from the centre of the croa: X = east, Y = -north, Z = the year-1 height.
//
// The small disorder of the game (a hut turned and shifted a little in its plot, a person somewhere in the
// area of her site) comes from StableUnit: FNV-1a of a name, the same function as stable_unit of
// tools/unreal/terreno_horneado.py, so that the preview huts of the editor and the huts of the game agree.
#pragma once

#include "CoreMinimal.h"

struct FLethesPlot
{
	FName Id;
	FVector PointCm = FVector::ZeroVector;
	float DiameterCm = 0.0f;
	// The disorder of the plot (Iria, tareas-pc 3.13: not a grid): the draw of the door's turn and a shift.
	float TurnDraw = 0.5f; // stable_unit(id + "/giro"), for ALethesHut's door rule
	FVector2D ShiftCm = FVector2D::ZeroVector;
};

// A site of data/zonas.json, or a place of the agenda with a point of its own (croa, fuera).
struct FLethesArea
{
	FName Id;    // the site ("regato") or the place ("croa")
	FName Place; // the place of the agenda it belongs to ("rio_fuente")
	FVector WorkPointCm = FVector::ZeroVector;
	TArray<FVector2D> PolygonCm; // outline (empty: only the point)
	TArray<TArray<FVector2D>> HolesCm; // what of the outline is not the site ("huecos")
	bool bOutsideCrop = false;   // beyond the 2 x 2 km (brana_alta, collado): reached off camera
};

struct FLethesPath
{
	FName From; // always "croa" today
	FName To;   // a site, or alto_do_castro
	TArray<FVector> PointsCm;
};

class LETHES_API FLethesPlaces
{
public:
	// The places of a data folder (UGalSimSubsystem::GetDataDirectory), read the first time they are asked
	// for. Never null; IsLoaded() false when the file is missing or broken (an old data folder).
	static const FLethesPlaces& Get(const FString& DataDirectory);

	bool IsLoaded() const { return bLoaded; }

	// The 2 x 2 km of the fine relief ("marco" recorte_m), in Unreal cm (Min.Y is the northern edge: Y = -north).
	FBox2D CropCm() const { return Crop; }

	const TArray<FLethesPlot>& Plots() const { return PlotList; }
	// The plot whose centre is nearest to a point within MaxDistanceCm (the core puts each hut on one).
	const FLethesPlot* PlotNear(const FVector2D& PointCm, double MaxDistanceCm) const;

	// A site of zonas.json, or a place of the agenda with its own point ("croa", "fuera"); null if unknown.
	const FLethesArea* Site(FName Id) const;
	const FLethesArea* Place(FName Id) const;

	// A point of an area chosen by a seed: the same point for the same seed (a person keeps her corner of the
	// field). Inside the outline when there is one (at most MaxRadiusCm from the work point, so that people do
	// not scatter over a whole forest); otherwise the work point with a small spread.
	FVector PointIn(const FLethesArea& Area, uint32 Seed, double MaxRadiusCm) const;

	static bool Inside(const TArray<FVector2D>& Polygon, const FVector2D& Point);

	// The path from the croa to a site or to alto_do_castro (null if none).
	const FLethesPath* PathTo(FName Id) const { return PathsTo.Find(Id); }
	const TMap<FName, FLethesPath>& Paths() const { return PathsTo; }

	// The path between two sites or places along the paths of the data, through the croa ("croa" is the hub;
	// the shared stretch near the croa is walked once). Empty when either end has no path: walk straight.
	void Route(FName From, FName To, TArray<FVector>& OutPointsCm) const;

	// FNV-1a 32 of the UTF-8 bytes, and that hash as a number in [0, 1) (terreno_horneado.py stable_unit).
	static uint32 StableHash(const FString& Text);
	static double StableUnit(const FString& Text);
	// A second, cheap mix for sequences of draws from one seed.
	static uint32 Mix(uint32 Seed, uint32 Salt);
	static double Unit(uint32 Hash) { return static_cast<double>(Hash) / 4294967296.0; }

	// The disorder of plots of terreno_horneado.py (PLOT_TURN_DEG, PLOT_SHIFT_CM).
	static constexpr double PlotTurnDeg = 20.0;
	static constexpr double PlotShiftCm = 40.0;

private:
	bool Load(const FString& Path);

	bool bLoaded = false;
	FBox2D Crop = FBox2D(FVector2D(-92100.0, -60100.0), FVector2D(109500.0, 141500.0));
	TArray<FLethesPlot> PlotList;
	TMap<FName, FLethesArea> Sites;
	TMap<FName, FLethesArea> Places;
	TMap<FName, FLethesPath> PathsTo; // by destination
};
