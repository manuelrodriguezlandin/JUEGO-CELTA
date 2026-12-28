// What the scene shows at each moment of the day (docs/qa/unreal-sincronia.md 4.1). The snapshot of a day carries the
// state of the END of that day (the core steps a whole day), but the clock plays that day from its dawn: shown as it
// comes, the woodpile grows and the hut gets its layer before anybody goes out. The worker keeps what the day began with
// (FGalSimSnapshot::Dawn, the end of the day before) and the scene shows, between the two, the share of the day's change
// that the work done so far accounts for. The core does not say how much of the change each slot did: the share is
// INTERPOLATED, slot by slot, by how many people the agenda has at that work in each slot (the agenda is the core's).
// Plain C++ with no engine types, like GalSimClock.h, so that it is checked outside Unreal (game/Pruebas, ctest
// unreal_reloj_dia); FLethesDayShow (game/Source/Lethes/LethesDayShow.h) is the one place that applies it.
#pragma once

namespace GalSimDayShow
{
	// The phases of the clock (GalSimClock::Night is 3).
	constexpr int Evening = 2;
	constexpr int NightPhase = 3;

	// The share (0..1) of the day's change seen now. Weights: the work of the day in the morning, the afternoon and the
	// evening (people at it); within each slot it grows with SlotShare (0..1 into the slot). At night all of it is seen.
	// With no weight at all (nobody at it, or a change nobody works for), all of it from the start of phase Idle (2,
	// when the work of the day is over; 3, the night) and nothing before.
	inline double Share(const double Weights[3], int Phase, double SlotShare, int Idle)
	{
		if (Phase >= NightPhase)
		{
			return 1.0;
		}
		const int Slot = Phase < 0 ? 0 : Phase;
		const double Into = SlotShare < 0.0 ? 0.0 : (SlotShare > 1.0 ? 1.0 : SlotShare);
		double Total = 0.0;
		double Done = 0.0;
		for (int Index = 0; Index < 3; ++Index)
		{
			const double Own = Weights[Index] > 0.0 ? Weights[Index] : 0.0;
			Total += Own;
			Done += Index < Slot ? Own : (Index == Slot ? Own * Into : 0.0);
		}
		if (Total <= 0.0)
		{
			return Slot >= Idle ? 1.0 : 0.0;
		}
		const double Seen = Done / Total;
		return Seen > 1.0 ? 1.0 : Seen;
	}

	// The share of a change somebody works for (the wood brought in, a layer of a hut, a field sown): by Weights; when
	// the agenda names nobody at that work, spread over the morning and the afternoon (the light of the day's work).
	inline double WorkShare(const double Weights[3], int Phase, double SlotShare)
	{
		const double Day[3] = {1.0, 1.0, 0.0};
		const bool bNamed = Weights[0] > 0.0 || Weights[1] > 0.0 || Weights[2] > 0.0;
		return Share(bNamed ? Weights : Day, Phase, SlotShare, NightPhase);
	}

	// The value seen between what the day began with and what it ends with.
	inline double Between(double Dawn, double End, double Seen)
	{
		return Dawn + (End - Dawn) * Seen;
	}

	// The same share quantised to Steps (so that the scene redraws a heap or a field only when it changes a step).
	inline int Step(double Seen, int Steps)
	{
		if (Steps <= 0)
		{
			return 0;
		}
		const int Done = static_cast<int>(Seen * Steps + 1e-9);
		return Done < 0 ? 0 : (Done > Steps ? Steps : Done);
	}

	// Something of the night of day Day (a theft: its footprints, the beasts gone): seen from the night of that day on.
	// The core writes it into the snapshot of that same day, which the clock plays from its dawn.
	inline bool AfterNight(int Today, int Day, int Phase)
	{
		return Today > Day || (Today == Day && Phase >= NightPhase);
	}
}
