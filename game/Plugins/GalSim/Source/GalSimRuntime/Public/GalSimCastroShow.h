// What the scene shows of the life inside the castro that the core computes but does not place (0100, 69 a;
// dominar-el-castro.md 2.1): the assembly gathered in a ring in the croa (P1830), what one house carries to another
// in the evening (P1832) and the cold by the fire (P1833). Only presentation: every fact comes from the snapshot
// (the agenda's evening in the croa, galsim_world_assembly_day, galsim_world_handovers, last night's cold and wet,
// the house's fire). Plain C++ with no engine types, like GalSimDayShow.h, checked outside Unreal (game/Pruebas,
// ctest unreal_castro_show); ALethesScene is the one place that applies it.
#pragma once

#include <cmath>

namespace GalSimCastroShow
{
	constexpr int Morning = 0;
	constexpr int Afternoon = 1;
	constexpr int Evening = 2;

	// The beats of a slot that change what people do within it (the scene redraws the people when the beat changes).
	// Morning: 0 its start (who slept cold is huddled at her door before she goes to work), 1 the rest. Evening: 0 the meal (first 10 %), 1 going
	// (the carriers walk to the other house; the assembly speaks), 2 at the door (the basket is put down), 3 back home,
	// 4 the votes (the last fifth: each head makes the gesture of its vote). Afternoon: 5 its last part, when whoever has a
	// meeting in the evening (the assembly, a dispute) leaves the work to be there in time. The rest: -1.
	constexpr int ComingBeat = 5;
	constexpr double ComingShare = 0.6;
	constexpr double ColdMorningShare = 0.2;
	constexpr double MealShare = 0.1;
	constexpr double ArriveShare = 0.45;
	constexpr double BackShare = 0.6;
	constexpr double VoteShare = 0.8;
	inline int Beat(int Phase, double SlotShare)
	{
		if (Phase == Morning)
		{
			return SlotShare < ColdMorningShare ? 0 : 1;
		}
		if (Phase == Afternoon && SlotShare >= ComingShare)
		{
			return ComingBeat;
		}
		if (Phase != Evening)
		{
			return -1;
		}
		return SlotShare < MealShare ? 0 : SlotShare < ArriveShare ? 1 : SlotShare < BackShare ? 2 : SlotShare < VoteShare ? 3 : 4;
	}

	// P1832: who carries. A loan and the seed lent are fetched by the house that asked (it goes to the giver's door and
	// comes back with the basket; Iria, demo-arte.md 2.15); what is paid back, traded or given in compensation is
	// brought by the house that gives. Kinds are GALSIM_HANDOVER_... (1 loan, 5 seed).
	inline bool FetchedByReceiver(int Kind)
	{
		return Kind == 1 || Kind == 5;
	}
	// The speaker of the ring steps this far into it, and back to her place when she is done.
	constexpr double SpeakerStepCm = 70.0;

	// P1832: how many carry food: one basket per 20 kg, at least one and at most three. Heads: one per beast, at most three.
	constexpr int KgPerBasket = 20;
	constexpr int MaxCarriers = 3;
	inline int Carriers(int Amount, bool bHeads)
	{
		const int Wanted = bHeads ? Amount : (Amount + KgPerBasket - 1) / KgPerBasket;
		return Wanted < 1 ? 1 : (Wanted > MaxCarriers ? MaxCarriers : Wanted);
	}

	// P1830: the ring of the assembly. The heads of the houses stand in the inner ring, the rest behind them in the outer
	// one; Index of Count around it (0 at the east, counter-clockwise). Out: the offset in cm from the middle of the ring
	// and the yaw in degrees that faces the middle.
	constexpr double HeadRingCm = 450.0;
	constexpr double CrowdRingCm = 650.0;
	constexpr double RowCm = 90.0;  // one person a step: a larger crowd opens more rings
	inline void RingSpot(int Index, int Count, bool bHead, double& OutX, double& OutY, double& OutYawDeg)
	{
		constexpr double Pi = 3.14159265358979323846;
		const int Total = Count < 1 ? 1 : Count;
		const int At = Index < 0 ? 0 : Index % Total;
		const double Base = bHead ? HeadRingCm : CrowdRingCm;
		// How many fit in one ring of that radius; the rest go further out.
		const int PerRing = static_cast<int>(2.0 * Pi * Base / RowCm) < 1 ? 1 : static_cast<int>(2.0 * Pi * Base / RowCm);
		const int Ring = At / PerRing;
		const int InRing = Total - Ring * PerRing < PerRing ? Total - Ring * PerRing : PerRing;
		const double Radius = Base + Ring * RowCm;
		const double Angle = 2.0 * Pi * static_cast<double>(At % PerRing) / static_cast<double>(InRing < 1 ? 1 : InRing) +
			(Ring % 2 == 1 ? Pi / static_cast<double>(InRing < 1 ? 1 : InRing) : 0.0);
		OutX = Radius * std::cos(Angle);
		OutY = Radius * std::sin(Angle);
		double Yaw = Angle * 180.0 / Pi + 180.0;  // to the middle
		while (Yaw >= 360.0)
		{
			Yaw -= 360.0;
		}
		OutYawDeg = Yaw;
	}

	// P1830: who speaks in the ring now: the heads take turns over the speaking part of the evening (once they are
	// gathered: everybody arrives before the middle of the slot; before the votes), in house order. -1 when nobody does.
	inline int Speaker(double SlotShare, int Heads)
	{
		if (Heads <= 0 || SlotShare < ArriveShare || SlotShare >= VoteShare)
		{
			return -1;
		}
		const double Into = (SlotShare - ArriveShare) / (VoteShare - ArriveShare);
		const int Turn = static_cast<int>(Into * Heads);
		return Turn >= Heads ? Heads - 1 : Turn;
	}

	// P1830 and P1832: the assembly meets, and what is lent is carried, with the last light: the twilight comes slowly, votes and all, and
	// the dark in the last tenth. The share of the evening for the sky (only the light: the clock is the same).
	constexpr double GatherEnds = 0.9;
	constexpr double GatherLight = 0.5;
	inline double SkyShare(double SlotShare)
	{
		return SlotShare < GatherEnds ? SlotShare / GatherEnds * GatherLight
			: GatherLight + (SlotShare - GatherEnds) / (1.0 - GatherEnds) * (1.0 - GatherLight);
	}

	// P1830: the turn of a head at the vote, in degrees added to the yaw that faces the middle: agreeing, it looks at the
	// middle; doubting, aside; refusing, it turns its back on the ring. Votes are GALSIM_VOTE_... (1, 2, 3).
	inline double VoteTurnDeg(int Vote)
	{
		return Vote == 3 ? 180.0 : Vote == 2 ? 50.0 : 0.0;
	}

	// ADR 0104 (P1840): the meeting of a dispute the player mediated or settled, in the evening before the door of who
	// mediates. Where each one stands, in cm from the threshold: OutForward away from the hut, OutSide to its right (the
	// house that complains on the left, the one pointed at on the right), and the yaw in degrees added to the way out of the
	// door. Role: 0 who mediates, 1 the house that complains, 2 the house pointed at. Index 0 is the head of the house, in
	// front; the others, behind it. bClose: the two heads agreed and have come near each other.
	enum EPleaRole { PleaHost = 0, PleaHouse = 1, PleaAccused = 2 };
	constexpr double PleaHostCm = 60.0;
	constexpr double PleaHeadsCm = 230.0; // the heads, this far from the door, and this far to each side
	constexpr double PleaSideCm = 110.0;
	constexpr double PleaCloseCm = 45.0;
	constexpr double PleaBehindCm = 105.0;
	inline void PleaSpot(int Role, int Index, bool bClose, double& OutForward, double& OutSide, double& OutYawDeg)
	{
		if (Role == PleaHost)
		{
			OutForward = PleaHostCm;
			OutSide = Index * 90.0;
			OutYawDeg = 0.0;
			return;
		}
		const double Hand = Role == PleaHouse ? -1.0 : 1.0;
		const int At = Index < 0 ? 0 : Index;
		const int Row = (At + 1) / 2; // 0 the head; then two by two
		OutForward = PleaHeadsCm + (At == 0 ? 0.0 : At % 2 == 1 ? 60.0 : -50.0);
		OutSide = Hand * (At == 0 ? (bClose ? PleaCloseCm : PleaSideCm) : PleaSideCm + PleaBehindCm * Row);
		OutYawDeg = -Hand * 90.0; // facing the other house
	}
	// What each house does when it is over (GALSIM_PLEA_...: 1 peace, 2 failed, 3 settled, 4 the house that complains refused,
	// 5 the one pointed at did), from the beat 2 of the evening on: they have been there since the end of the afternoon, and
	// what is paid must be seen before the night (in July the evening is some 16 s at x1).
	constexpr int PleaOverBeat = 2;
	inline bool PleaAgreed(int Result)
	{
		return Result == 1 || Result == 3;
	}
	// The house goes home first, its back to the others: the one that refused, or both when nothing came of it.
	inline bool PleaLeaves(int Role, int Result)
	{
		return Role != PleaHost && (Result == 2 || (Result == 4 && Role == PleaHouse) || (Result == 5 && Role == PleaAccused));
	}
	// Who speaks: first the house that complains, then who mediates. -1: nobody.
	inline int PleaSpeaker(int Beat)
	{
		return Beat == 0 ? PleaHouse : Beat == 1 ? PleaHost : -1;
	}

	// P1832, ES1: a beast that passes from one house to another is led on a rope. Where it is now: 0 still with the house that
	// gives, 1 on the rope, 2 with the one that receives. bAfterMeeting: it is paid once the meeting of the dispute is over
	// (the last beats of the evening), else from the first. bHurried: the clock runs too fast to see anybody walk.
	inline int BeastStage(int Phase, int Beat, bool bAfterMeeting, bool bHurried)
	{
		if (Phase < Evening)
		{
			return 0;
		}
		if (Phase > Evening)
		{
			return 2;
		}
		const int From = bAfterMeeting ? PleaOverBeat : 1;
		const int Until = bAfterMeeting ? 5 : 3; // the meeting's goes on until the night
		if (Beat < From)
		{
			return 0;
		}
		return Beat >= Until || bHurried ? 2 : 1;
	}
	// The pace of who leads a beast (cm/s): the small ones cannot keep up with a normal walk.
	constexpr double LeadCmPerSecond = 95.0;

	// P1833: the cold months of the scene (0 = January): November to March, as the cloak.
	inline bool ColdMonth(int Month)
	{
		return Month <= 2 || Month >= 10;
	}
	// What the cold does to someone's gesture: 0 nothing, 1 huddled ("encogido"), 2 hands to the fire ("manos_fuego").
	//  - the start of the morning after a night of cold, huddled at the door of her hut (if not in bed); she goes to
	//    work after it, with time to be there by the middle of the slot;
	//  - the evening at home in a cold month, out of a hut (the shelter, a house with no hut yet): the wet and who slept
	//    cold squat with their hands to the fire; in a house without a whole fire (Hearth 1 poor or 2 none), everybody
	//    huddles. Inside a hut they stay seated on the bench or the floor facing the hearth (Iria, demo-arte.md 2.15):
	//    the gesture of the evening, closer together when the fire is not whole (HuddleSpread).
	inline int ColdGesture(int Phase, double SlotShare, int Month, bool bColdLastNight, bool bWet, int Hearth, bool bAtHome,
		bool bInBed, bool bInsideHut)
	{
		if (bInBed)
		{
			return 0;
		}
		if (Phase == Morning && SlotShare < ColdMorningShare && bColdLastNight)
		{
			return 1;
		}
		if (Phase == Evening && bAtHome && !bInsideHut && SlotShare >= MealShare && ColdMonth(Month))
		{
			if (Hearth != 0)
			{
				return 1;
			}
			return bWet || bColdLastNight ? 2 : 0;
		}
		return 0;
	}
	// The house without a whole fire sits close: the spread of its people round the hearth, x this.
	constexpr double HuddleSpread = 0.6;
}
