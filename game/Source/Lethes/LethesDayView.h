// The day as it goes (docs/qa/unreal-sincronia.md 4.1): the core steps whole days, so the snapshot of a day has its
// agenda and also its end. The scene plays that day slot by slot: this gives it, from the snapshots of yesterday and of
// today, what is done so far. A hut grows while its people work on it, the wood and the stone of the day come with
// the evening, and who moves to a new hut sleeps in it that night. Pure: it only reads the two snapshots.
#pragma once

#include "CoreMinimal.h"

#include "GalSimTypes.h"

namespace LethesDayView
{
	constexpr int32 Evening = 2; // the slot when they come back with what they brought
	constexpr int32 StepsPerSlot = 4; // the works grow this many times in a slot (at x1)

	// Out starts as a copy of Now. Before: yesterday, or null when there is nothing to wait for (the first day, a jump of
	// days, Una vida): then it is Now. Phase: 0-2 the slot, 3 the night. Share: how far into it, 0 to 1.
	void Compose(const FGalSimSnapshot* Before, const FGalSimSnapshot& Now, int32 Phase, double Share, FGalSimSnapshot& Out);
}
