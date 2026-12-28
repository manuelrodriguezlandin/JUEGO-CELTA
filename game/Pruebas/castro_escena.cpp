// The pure rules of what the scene shows of the life inside the castro (GalSimCastroShow.h: the assembly in a ring,
// P1830; what one house carries to another, P1832; the cold by the fire, P1833), checked without the engine: ctest
// unreal_castro_show (sim/CMakeLists.txt). Outside the modules of game/Source and game/Plugins, so UBT never builds it.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "GalSimCastroShow.h"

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
}

int main()
{
	using namespace GalSimCastroShow;
	// Beats: the meal, going, the door, back, the votes; the cold quarter of the morning.
	Check(Beat(Evening, 0.05) == 0 && Beat(Evening, 0.2) == 1 && Beat(Evening, 0.5) == 2 && Beat(Evening, 0.7) == 3 &&
			Beat(Evening, 0.9) == 4,
		"los tiempos de la velada");
	Check(Beat(Morning, 0.1) == 0 && Beat(Morning, 0.5) == 1 && Beat(1, 0.5) == -1 && Beat(3, 0.5) == -1, "la mañana y lo demás");
	// Carriers: a basket per 20 kg, 1 to 3; heads one each, 1 to 3.
	Check(Carriers(1, false) == 1 && Carriers(20, false) == 1 && Carriers(21, false) == 2 && Carriers(500, false) == 3, "los cestos");
	Check(Carriers(1, true) == 1 && Carriers(2, true) == 2 && Carriers(9, true) == 3 && Carriers(0, true) == 1, "las reses");
	// The ring: every spot at its radius, facing the middle, none on another.
	for (int Count : {1, 5, 12, 40, 90})
	{
		double LastX = 1e9, LastY = 1e9;
		bool bApart = true;
		bool bFacing = true;
		bool bOut = true;
		for (int Index = 0; Index < Count; ++Index)
		{
			double X = 0.0, Y = 0.0, Yaw = 0.0;
			RingSpot(Index, Count, Index % 3 == 0, X, Y, Yaw);
			const double R = std::sqrt(X * X + Y * Y);
			bOut = bOut && R >= HeadRingCm - 1e-6;
			const double Rad = Yaw * 3.14159265358979323846 / 180.0;
			// Facing the middle: one step along the yaw gets nearer to it.
			const double Nx = X + 10.0 * std::cos(Rad), Ny = Y + 10.0 * std::sin(Rad);
			bFacing = bFacing && std::sqrt(Nx * Nx + Ny * Ny) < R;
			bApart = bApart && (std::fabs(X - LastX) > 1.0 || std::fabs(Y - LastY) > 1.0);
			LastX = X;
			LastY = Y;
		}
		Check(bOut && bFacing && bApart, "el corro");
	}
	double Ax = 0, Ay = 0, Ayaw = 0, Bx = 0, By = 0, Byaw = 0;
	RingSpot(3, 6, true, Ax, Ay, Ayaw);
	RingSpot(3, 6, false, Bx, By, Byaw);
	Check(std::sqrt(Ax * Ax + Ay * Ay) < std::sqrt(Bx * Bx + By * By), "las cabezas delante");
	// The speaker: none at the meal nor at the votes; each head in turn.
	Check(Speaker(0.05, 4) == -1 && Speaker(0.85, 4) == -1 && Speaker(0.5, 0) == -1 && Speaker(0.3, 4) == -1, "nadie habla hasta estar todos ni al votar");
	Check(Speaker(0.46, 4) == 0 && Speaker(0.79, 4) == 3, "cada cabeza a su vez");
	Check(VoteTurnDeg(1) == 0.0 && VoteTurnDeg(2) > 0.0 && VoteTurnDeg(3) == 180.0, "el gesto del voto");
	Check(SkyShare(0.0) == 0.0 && SkyShare(0.85) < 0.5 && SkyShare(1.0) > 0.999 && SkyShare(0.95) > SkyShare(0.9), "la asamblea, con la última luz");
	// The cold.
	Check(ColdGesture(Morning, 0.1, 0, true, false, 0, false, false, false) == 1, "encogido tras la noche fría");
	Check(ColdGesture(Morning, 0.1, 0, true, false, 0, false, true, false) == 0, "en cama, nada");
	Check(ColdGesture(Morning, 0.5, 0, true, false, 0, false, false, false) == 0, "solo el primer cuarto de la mañana");
	Check(ColdGesture(Evening, 0.5, 0, false, false, 1, true, false, false) == 1, "la casa sin fuego entero, encogida");
	Check(ColdGesture(Evening, 0.5, 0, false, true, 0, true, false, false) == 2, "el mojado, las manos al fuego");
	Check(ColdGesture(Evening, 0.5, 6, false, true, 0, true, false, false) == 0, "en julio, nada");
	Check(ColdGesture(Evening, 0.05, 0, false, true, 0, true, false, false) == 0, "en la cena, nada");
	Check(ColdGesture(Evening, 0.5, 0, true, false, 0, false, false, false) == 0, "fuera de casa, nada");
	Check(ColdGesture(Evening, 0.5, 0, false, true, 0, true, false, true) == 0, "dentro de la cabaña, sentados al hogar");
	Check(FetchedByReceiver(1) && FetchedByReceiver(5) && !FetchedByReceiver(2) && !FetchedByReceiver(3) && !FetchedByReceiver(4), "quién va a buscarlo");
	if (Failures == 0)
	{
		std::printf("castro_escena: todo bien\n");
	}
	return Failures == 0 ? 0 : 1;
}
