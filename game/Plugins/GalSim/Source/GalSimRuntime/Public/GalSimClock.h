// The day of the clock in Unreal (P1318): the three slots of the agenda share the light part of the day by
// their minutes of the month (minutos_mes of data/actividades.json, FGalSimSnapshot::SlotMinutes) and the
// night closes it (15 s of the 120 s of a day at x1; the same share at x2 and x3). Plain C++ with no engine
// types, so that it can be checked outside Unreal; UGalSimSubsystem and ALethesScene use it.
#pragma once

namespace GalSimClock
{
	// Phases of the day: the slots 0 morning, 1 afternoon, 2 evening, and the night.
	constexpr int Night = 3;

	// Share of the day that is night: NightSeconds of a day of SecondsPerDay at x1 (at most half the day).
	inline double NightShare(double NightSeconds, double SecondsPerDay)
	{
		if (SecondsPerDay <= 0.0 || NightSeconds <= 0.0)
		{
			return 0.0;
		}
		const double Share = NightSeconds / SecondsPerDay;
		return Share > 0.5 ? 0.5 : Share;
	}

	// Start and end of a phase as fractions of the day (0..1). Without minutes the slots are three equal parts
	// of the light, like galsim_fe_slot_at.
	inline void PhaseWindow(const int Minutes[3], double Night_, int Phase, double& OutStart, double& OutEnd)
	{
		const double Light = 1.0 - Night_;
		if (Phase >= Night)
		{
			OutStart = Light;
			OutEnd = 1.0;
			return;
		}
		const int Slot = Phase < 0 ? 0 : Phase;
		int Total = 0;
		int Before = 0;
		for (int Index = 0; Index < 3; ++Index)
		{
			const int Own = Minutes[Index] > 0 ? Minutes[Index] : 0;
			Total += Own;
			Before += Index < Slot ? Own : 0;
		}
		if (Total <= 0)
		{
			OutStart = Light * Slot / 3.0;
			OutEnd = Light * (Slot + 1) / 3.0;
			return;
		}
		const int Own = Minutes[Slot] > 0 ? Minutes[Slot] : 0;
		OutStart = Light * Before / Total;
		OutEnd = Light * (Before + Own) / Total;
	}

	// The light part of the day turned into thousandths (what galsim_fe_slot_at takes), or -1 at night.
	inline int LightPermille(double DayFraction, double Night_)
	{
		const double Light = 1.0 - Night_;
		if (DayFraction >= Light)
		{
			return -1;
		}
		const double Share = Light > 0.0 ? DayFraction / Light : 0.0;
		const int Permille = static_cast<int>(Share * 1000.0);
		return Permille < 0 ? 0 : (Permille > 999 ? 999 : Permille);
	}

	// Where in the day a stop of the day holds the clock (ADR 0099; docs/qa/unreal-sincronia.md 4.2 and 4.10), as a share
	// of the day (0..1). What is decided goes for tomorrow (an order applies the next day), so a stop holds the clock at
	// the moment it is about, and the day plays until then:
	//  - the cards of tonight's theft (GALSIM_CARD_SOURCE_THEFT 12, THEFT_MET 13, THEFT_DROP 14): at the end of the day;
	//  - the cards of the huts (SITES 1, SITE_HOUSE 2, SITE_MOVE 6): when the group is on the croa, where they choose and
	//    where the camera looks (OnCroa: the start of the first slot with half of them there; 0 if none is);
	//  - the cards of the assembly (PROPOSAL 4, ASSEMBLY 5, STEP 7: what goes to tomorrow's; NOT_PASSED 8: what today's
	//    voted): at the start of the evening (Evening), when the day's work and the assembly are over;
	//  - any other card: at once (where the clock is when it comes).
	// The clock never goes back: a stop that comes later than its moment holds where the clock is.
	constexpr double HoldAtOnce = 0.0;
	constexpr double HoldAtNight = 1.0;

	inline double CardHold(int Source, double OnCroa, double Evening)
	{
		const auto Share = [](double Value) { return Value < 0.0 ? 0.0 : (Value > 1.0 ? 1.0 : Value); };
		if (Source >= 12 && Source <= 14)
		{
			return HoldAtNight;
		}
		if (Source == 1 || Source == 2 || Source == 6)
		{
			return Share(OnCroa);
		}
		if (Source == 4 || Source == 5 || Source == 7 || Source == 8)
		{
			return Share(Evening);
		}
		return HoldAtOnce;
	}

	// The warnings of the text that stop «dia» and «seguir» too, not only «seguir hasta aviso» (TextGame::war_warnings
	// and raid_stops; GALSIM_WARNING_THEFT 100, THEFT_CASE 101, FIGHT 102, RAID 104): without a card, they hold the
	// clock at the end of the day (the theft is at night) until the player goes on.
	inline bool WarningStops(int Cause)
	{
		return Cause == 100 || Cause == 101 || Cause == 102 || Cause == 104;
	}

	// The share of the day where the clock waits for a stop: Hold (a share; below 0, no stop: the whole day), never
	// behind Came, where the clock was when the stop came.
	inline double HeldAt(double Hold, double Came)
	{
		if (Hold < 0.0)
		{
			return 1.0;
		}
		return Hold > Came ? Hold : Came;
	}
}
