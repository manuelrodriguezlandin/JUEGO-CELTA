// The activity -> gesture table of the people (game/Datos/gestos.json; U2-U3, demo-unreal.md 3 U2 criterion
// 3). Plain C++, read once from the project folder and then only read (game thread). Each activity of
// data/actividades.json has its gesture (or "trabajar", the generic one), with overrides by building task (when
// the task crosses, U3), by site or place ("acarrear" in a wood cuts wood, P1322) and by slot ("reunirse" sits
// in the evening); whoever is in bed sleeps, and so does everyone at night but the watch (P1318). Then the
// cases of P1323: "cuidar" with no child in her care that slot works by the hearth, and the first 10 % of the
// evening whoever is at home eats; last, the age: a gesture with "edad_minima" is "menor" below it. A gesture
// has an animation once Xoan makes it (/Game/Castro/Gestos/<animacion>); until then the person does the one of
// "trabajar" and, without that either, stands (ALethesPerson).
#pragma once

#include "CoreMinimal.h"

class LETHES_API FLethesGestures
{
public:
	static const FLethesGestures& Get();

	bool IsLoaded() const { return bLoaded; }

	// What decides a gesture (ALethesScene fills it from the snapshot and the clock).
	struct FQuery
	{
		FName Activity;
		int32 Slot = 0;           // 0 morning, 1 afternoon, 2 evening
		bool bInBed = false;
		bool bNight = false;      // the night of the clock (P1318)
		FName Task;               // building task (U3; none yet)
		FName Site;               // site of the slot (data/zonas.json), none if not on a site
		FName Place;              // place of the agenda (data/actividades.json)
		int32 AgeYears = 30;
		bool bMinding = false;    // some small child has her as minder this slot (Minders)
		float SlotShare = 0.5f;   // how far into the slot, 0..1 (the meal at the start of the evening)
	};

	FName GestureOf(const FQuery& Query) const;

	// The evening activities that stay out at night (the watch, the chase: "casos" "noche" "excepto").
	bool AwakeAtNightFor(FName Activity) const;

	// The animation asset of a gesture, else that of "trabajar"; empty when neither has one yet.
	FString AnimationOf(FName Gesture) const;

	// What she carries for it ("objeto" of the activity, or of its gesture): a piece of game/Fuentes, or empty.
	FString ObjectOf(FName Gesture, FName Activity) const;

	// How she walks to and at an activity ("camino": a gesture that is a walk, with its "cm_por_segundo"); empty: the plain walk.
	FName WalkOf(FName Activity, float& OutCmPerSecond) const;

	int32 ActivityCount() const { return ByActivity.Num(); }
	int32 GestureCount() const { return Animations.Num(); }
	int32 AnimatedCount() const;

private:
	bool Load(const FString& Path);

	struct FRow
	{
		FName Gesture;
		FString Object;
		FName Walk;
		TMap<FName, FName> BySlot; // "velada" -> "sentarse_fuego"
		TMap<FName, FName> ByTask; // "mantear" -> "amasar_barro"
		TMap<FName, FName> BySite; // "robledal_valle" -> "cortar_lena", or a place: "croa" -> "trabajar"
	};

	struct FAge
	{
		int32 MinYears = 0;
		FName Younger;
	};

	bool bLoaded = false;
	TMap<FName, FRow> ByActivity;
	TMap<FName, FString> Animations; // by gesture id ("" while it has none)
	TMap<FName, FString> Objects;    // by gesture id: what she carries
	TMap<FName, float> Paces;        // by gesture id, only the walks: cm per second at scale 1
	TMap<FName, FAge> Ages; // by gesture id, only those with "edad_minima"
	FName InBed;
	FName AtNight;
	TSet<FName> AwakeAtNight; // activities of the evening that stay out at night (the watch, the chase)
	FName CareActivity;       // "cuidar" ...
	FName CareWithoutChild;   // ... with no child in her care
	FName Meal;
	FName MealPlace;
	int32 MealSlot = -1;
	float MealShare = 0.0f;
};
