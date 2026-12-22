// The activity -> gesture table of the people (game/Datos/gestos.json; U2-U3, demo-unreal.md 3 U2 criterion
// 3). Plain C++, read once from the project folder and then only read (game thread). Each activity of
// data/actividades.json has its gesture (or "trabajar", the generic one), with overrides by slot ("reunirse"
// sits in the evening) and by building task (when the task crosses, U3); whoever is in bed sleeps. A gesture
// has an animation once Xoan makes it (/Game/Castro/Gestos/<animacion>); until then the person does the one of
// "trabajar" and, without that either, stands (ALethesPerson).
#pragma once

#include "CoreMinimal.h"

class LETHES_API FLethesGestures
{
public:
	static const FLethesGestures& Get();

	bool IsLoaded() const { return bLoaded; }

	// The gesture of an activity in a slot of the clock (0 morning, 1 afternoon, 2 evening); "dormir" in bed.
	FName GestureOf(FName Activity, int32 Slot, bool bInBed, FName Task = NAME_None) const;

	// The animation asset of a gesture, else that of "trabajar"; empty when neither has one yet.
	FString AnimationOf(FName Gesture) const;

	int32 ActivityCount() const { return ByActivity.Num(); }
	int32 GestureCount() const { return Animations.Num(); }
	int32 AnimatedCount() const;

private:
	bool Load(const FString& Path);

	struct FRow
	{
		FName Gesture;
		TMap<FName, FName> BySlot; // "velada" -> "sentarse_fuego"
		TMap<FName, FName> ByTask; // "mantear" -> "amasar_barro"
	};

	bool bLoaded = false;
	TMap<FName, FRow> ByActivity;
	TMap<FName, FString> Animations; // by gesture id ("" while it has none)
	FName InBed;
};
