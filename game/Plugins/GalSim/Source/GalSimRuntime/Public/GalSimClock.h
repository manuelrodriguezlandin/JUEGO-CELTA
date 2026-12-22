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
}
