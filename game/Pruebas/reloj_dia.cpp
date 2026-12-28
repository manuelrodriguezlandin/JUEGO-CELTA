// The pure logic of the clock and of what is seen at each moment of the day in Unreal (GalSimClock.h, GalSimDayShow.h),
// checked without the engine: ctest unreal_reloj_dia (sim/CMakeLists.txt). Outside the modules of game/Source and
// game/Plugins, so that UBT never builds it.
#include <cmath>
#include <cstdio>

#include "GalSimClock.h"
#include "GalSimDayShow.h"

namespace
{
	int Failures = 0;

	void Check(bool bOk, const char* What)
	{
		if (!bOk)
		{
			++Failures;
			std::printf("FALLA: %s\n", What);
		}
	}

	bool Near(double A, double B)
	{
		return std::fabs(A - B) < 1e-9;
	}
}

int main()
{
	using namespace GalSimDayShow;

	// Nothing is seen at dawn of what the day's work brings; all of it at night.
	const double Morning[3] = {4.0, 0.0, 0.0};
	Check(Near(Share(Morning, 0, 0.0, NightPhase), 0.0), "al alba no se ve nada del trabajo del dia");
	Check(Near(Share(Morning, 0, 0.5, NightPhase), 0.5), "a media manana, la mitad de lo de la manana");
	Check(Near(Share(Morning, 1, 0.0, NightPhase), 1.0), "acabada la manana, todo lo de la manana");
	Check(Near(Share(Morning, 3, 0.0, NightPhase), 1.0), "de noche, todo");

	// By the people at it in each slot: 1 in the morning, 3 in the afternoon.
	const double Both[3] = {1.0, 3.0, 0.0};
	Check(Near(Share(Both, 1, 0.0, NightPhase), 0.25), "la manana pesa lo que su gente");
	Check(Near(Share(Both, 1, 0.5, NightPhase), 0.625), "la tarde crece con la suya");
	Check(Near(Share(Both, 2, 0.0, NightPhase), 1.0), "en la velada, todo");
	Check(Share(Both, 0, 0.3, NightPhase) <= Share(Both, 0, 0.6, NightPhase), "nunca baja dentro de una franja");

	// With nobody at it: all at once from the phase given, nothing before.
	const double None[3] = {0.0, 0.0, 0.0};
	Check(Near(Share(None, 1, 0.9, Evening), 0.0), "sin nadie, nada antes de la velada");
	Check(Near(Share(None, 2, 0.0, Evening), 1.0), "sin nadie, todo desde la velada");
	Check(Near(Share(None, 2, 0.9, NightPhase), 0.0), "lo de la noche no se ve en la velada");

	// A change nobody named is spread over the morning and the afternoon.
	Check(Near(WorkShare(None, 0, 0.0), 0.0), "lo que nadie nombra tampoco se ve al alba");
	Check(Near(WorkShare(None, 1, 0.0), 0.5), "lo que nadie nombra: la mitad al acabar la manana");
	Check(Near(WorkShare(None, 2, 0.0), 1.0), "lo que nadie nombra: todo en la velada");
	Check(Near(WorkShare(Morning, 1, 0.0), 1.0), "con gente nombrada manda su peso");

	// Between, Step and the night of a theft.
	Check(Near(Between(10.0, 14.0, 0.25), 11.0), "entre el alba y el final del dia");
	Check(Near(Between(10.0, 6.0, 0.5), 8.0), "tambien lo que baja");
	Check(Step(0.0, 16) == 0 && Step(0.5, 16) == 8 && Step(1.0, 16) == 16 && Step(2.0, 16) == 16, "pasos");
	Check(!AfterNight(100, 100, 0) && !AfterNight(100, 100, 2), "las huellas de esta noche no se ven de dia");
	Check(AfterNight(100, 100, 3) && AfterNight(101, 100, 0), "desde la noche del robo, si");

	// Where a stop holds the clock (GalSimClock).
	using namespace GalSimClock;
	Check(Near(CardHold(12, 0.4, 0.8), HoldAtNight) && Near(CardHold(13, 0.4, 0.8), HoldAtNight) && Near(CardHold(14, 0.4, 0.8), HoldAtNight),
		"las tarjetas del robo de esta noche esperan al final del dia");
	Check(Near(CardHold(1, 0.4, 0.8), 0.4) && Near(CardHold(2, 0.4, 0.8), 0.4) && Near(CardHold(6, 0.4, 0.8), 0.4),
		"las de las cabanas, cuando la gente esta en la croa");
	Check(Near(CardHold(1, -1.0, 0.8), 0.0), "sin nadie en la croa, al momento");
	Check(Near(CardHold(4, 0.4, 0.8), 0.8) && Near(CardHold(8, 0.4, 0.8), 0.8), "las de la asamblea, en la velada");
	Check(Near(CardHold(9, 0.4, 0.8), HoldAtOnce) && Near(CardHold(0, 0.4, 0.8), HoldAtOnce), "las demas, al momento");
	Check(WarningStops(100) && WarningStops(101) && WarningStops(102) && WarningStops(104), "los avisos del robo paran «dia»");
	Check(!WarningStops(7) && !WarningStops(9) && !WarningStops(103), "los demas solo «hasta aviso»");
	Check(Near(HeldAt(0.4, 0.1), 0.4) && Near(HeldAt(0.4, 0.7), 0.7) && Near(HeldAt(-1.0, 0.3), 1.0), "el reloj nunca vuelve atras");

	// The windows of the clock (P1318): the slots by their minutes, the night at the end.
	const int Minutes[3] = {300, 300, 150};
	double Start = 0.0;
	double End = 0.0;
	PhaseWindow(Minutes, NightShare(15.0, 120.0), 2, Start, End);
	Check(Near(Start, 0.875 * 600.0 / 750.0) && Near(End, 0.875), "la velada tras la manana y la tarde");
	Check(LightPermille(0.95, NightShare(15.0, 120.0)) == -1, "de noche no hay franja");

	if (Failures == 0)
	{
		std::printf("reloj_dia: todo bien\n");
	}
	return Failures == 0 ? 0 : 1;
}
