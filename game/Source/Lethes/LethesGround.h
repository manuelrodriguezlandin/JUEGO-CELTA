// The height of the relief under a point (Unreal cm), shared by the camera, the huts, the people and the
// animals. A vertical trace against WorldStatic only: the pieces of the game (huts are WorldDynamic, people
// and animals have no collision) never count as ground, so nobody walks on a roof.
#pragma once

#include "CoreMinimal.h"

class UWorld;
class AActor;

namespace LethesGround
{
	// The houses of Alto do Castro (game/Fuentes/AltoDoCastro): of the level, so hit by the traces, but never ground.
	inline const TCHAR* const OldHousePrefix = TEXT("SM_Alto_Casa_");

	// The relief of Primera spans 151-451 m (and the far district a little more): trace from 1 000 m down to
	// -100 m. Returns false (and leaves OutZ) when nothing is hit, e.g. outside the relief.
	LETHES_API bool TraceZ(const UWorld* World, double X, double Y, double& OutZ, const AActor* Ignore = nullptr);

	// The ground on the way from a point to another (what is under the cursor); false when there is none.
	LETHES_API bool Trace(const UWorld* World, const FVector& From, const FVector& To, FVector& Out, const AActor* Ignore = nullptr);

	// TraceZ, or Fallback without a hit.
	LETHES_API double Z(const UWorld* World, double X, double Y, double Fallback, const AActor* Ignore = nullptr);
}
