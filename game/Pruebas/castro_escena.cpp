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
	Check(Beat(Afternoon, 0.59) == -1 && Beat(Afternoon, 0.7) == ComingBeat, "quien tiene reunión deja antes la faena");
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
	Check(ColdGesture(Morning, 0.5, 0, true, false, 0, false, false, false) == 0, "solo al empezar la mañana");
	Check(ColdGesture(Evening, 0.5, 0, false, false, 1, true, false, false) == 1, "la casa sin fuego entero, encogida");
	Check(ColdGesture(Evening, 0.5, 0, false, true, 0, true, false, false) == 2, "el mojado, las manos al fuego");
	Check(ColdGesture(Evening, 0.5, 6, false, true, 0, true, false, false) == 0, "en julio, nada");
	Check(ColdGesture(Evening, 0.05, 0, false, true, 0, true, false, false) == 0, "en la cena, nada");
	Check(ColdGesture(Evening, 0.5, 0, true, false, 0, false, false, false) == 0, "fuera de casa, nada");
	Check(ColdGesture(Evening, 0.5, 0, false, true, 0, true, false, true) == 0, "dentro de la cabaña, sentados al hogar");
	Check(FetchedByReceiver(1) && FetchedByReceiver(5) && !FetchedByReceiver(2) && !FetchedByReceiver(3) && !FetchedByReceiver(4), "quién va a buscarlo");
	// ADR 0104: the meeting before the door: nobody on another, the houses on their sides, the heads facing each other.
	{
		double X[9] = {}, Y[9] = {}, Yaw[9] = {};
		int Count = 0;
		PleaSpot(PleaHost, 0, false, X[Count], Y[Count], Yaw[Count]);
		++Count;
		for (int Role : {PleaHouse, PleaAccused})
		{
			for (int Index = 0; Index < 4; ++Index, ++Count)
			{
				PleaSpot(Role, Index, false, X[Count], Y[Count], Yaw[Count]);
				Check(Role == PleaHouse ? Y[Count] < 0.0 && Yaw[Count] == 90.0 : Y[Count] > 0.0 && Yaw[Count] == -90.0, "cada casa a su lado, cara a la otra");
			}
		}
		bool bApart = true;
		for (int A = 0; A < Count; ++A)
		{
			for (int B = A + 1; B < Count; ++B)
			{
				bApart = bApart && std::hypot(X[A] - X[B], Y[A] - Y[B]) >= 90.0;
			}
		}
		Check(bApart, "la reunión del pleito, sin pisarse");
		double Fx = 0, Fy = 0, Fyaw = 0;
		PleaSpot(PleaHouse, 0, true, Fx, Fy, Fyaw);
		Check(Fy > Y[1] && Fy < 0.0, "con acuerdo, las cabezas se acercan");
	}
	Check(PleaAgreed(1) && PleaAgreed(3) && !PleaAgreed(0) && !PleaAgreed(2) && !PleaAgreed(4), "cuándo hay acuerdo");
	Check(PleaLeaves(PleaHouse, 4) && !PleaLeaves(PleaAccused, 4) && PleaLeaves(PleaAccused, 5) && PleaLeaves(PleaHouse, 2) && PleaLeaves(PleaAccused, 2) &&
			!PleaLeaves(PleaHost, 2) && !PleaLeaves(PleaHouse, 3),
		"quién se va primero");
	Check(PleaSpeaker(0) == PleaHouse && PleaSpeaker(1) == PleaHost && PleaSpeaker(PleaOverBeat) == -1 && PleaSpeaker(ComingBeat) == -1, "quién habla en el pleito");
	// The beast on the rope: after the meeting when there is one, and always with its new house by the night.
	Check(BeastStage(0, 0, false, false) == 0 && BeastStage(1, -1, true, false) == 0 && BeastStage(Evening, 0, false, false) == 0, "de día, en su casa");
	Check(BeastStage(Evening, 1, false, false) == 1 && BeastStage(Evening, 3, false, false) == 2, "la res de un trueque, al empezar la velada");
	Check(BeastStage(Evening, 1, true, false) == 0 && BeastStage(Evening, PleaOverBeat, true, false) == 1 && BeastStage(Evening, 4, true, false) == 1, "la res de un pleito, tras la reunión");
	Check(BeastStage(3, -1, true, false) == 2 && BeastStage(Evening, 3, true, true) == 2, "de noche o con prisa, ya entregada");
	if (Failures == 0)
	{
		std::printf("castro_escena: todo bien\n");
	}
	return Failures == 0 ? 0 : 1;
}
