// What the scene shows of the day's change at this moment of the clock (docs/qa/unreal-sincronia.md 4.1, GalSimDayShow.h):
// the one place that says it, for the heaps, the layers of the works, the sowing and the reaping, the footprints of a
// theft and the beasts it took. Built from the snapshot shown (the end of its day), what it began with
// (FGalSimSnapshot::Dawn) and the phase of the clock; it only reads.
//
// What is interpolated (the core gives the day whole, not slot by slot):
//  - the wood and the stone brought in grow through the slots by the people with a site of an open wood or stone zone
//    in each (FGalSimPerson::Sites); the stone taken by the works goes down with the builders; wood that goes down
//    (tonight's fire is set aside at the end of the day) goes down at night;
//  - each task of a work grows by the people building on it in each slot (FGalSimSlot::Work);
//  - today's sowing is laid tile by tile by the people sowing (sembrar_escardar) and today's reaping shows when the
//    reapers (segar_trillar) are done: the core sows and reaps on the day of the calendar (FGalSimCrop);
//  - with nobody named at it, the morning and the afternoon (GalSimDayShow::WorkShare).
// Not interpolated, with its reason: the herd. The core books in the morning what happened overnight (the beasts taken
// by a theft, those a party brought back the evening before: FoodSystem::on_day reads the thefts and the conflicts of the
// day before), so the end of the day is already right from its dawn; only the beasts taken tonight are taken away here,
// from the night of the theft on (HeadsGone), as the footprints are laid then (TheftSeen).
#pragma once

#include "CoreMinimal.h"

#include "GalSimTypes.h"

class LETHES_API FLethesDayShow
{
public:
	// Phase: 0-2 the slot, 3 the night; SlotShare: how far into it (ALethesScene::UpdateRhythm).
	FLethesDayShow(const FGalSimSnapshot& Snapshot, int32 Phase, float SlotShare);

	// The castro's wood and stone now, in loads.
	double WoodLoads() const { return Wood; }
	double StoneLoads() const { return Stone; }

	// A work of the snapshot as it stands now: its tasks between the dawn and the end of the day.
	FGalSimWork Work(const FGalSimWork& End) const;

	// Today's sowing laid so far (0..1; 1 the other days) and whether today's reaping is over (true the other days).
	double SownShare() const { return Sown; }
	bool ReapingDone() const { return bReaped; }

	// A theft seen now: from its night on.
	bool TheftSeen(const FGalSimTheft& Theft) const;

	// Beasts of a house and species taken tonight and still in the end of the day (the core takes them tomorrow).
	int32 HeadsGone(int32 House, int32 Species) const;

	// Changes when the heaps or the fields should be drawn again (quantised to steps).
	uint32 HeapKey() const;
	uint32 FieldKey() const;

private:
	const FGalSimSnapshot& Shot;
	int32 Phase = 0;
	float Into = 0.5f;
	double Wood = 0.0;
	double Stone = 0.0;
	double Sown = 1.0;
	bool bReaped = true;
	TMap<int32, TArray<double>> Builders; // by work id: people building on it in each slot
	TMap<int64, int32> Taken;             // house << 8 | species: heads taken tonight
};
