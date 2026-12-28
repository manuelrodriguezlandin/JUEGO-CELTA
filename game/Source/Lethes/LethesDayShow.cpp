// What the scene shows of the day's change at this moment. See LethesDayShow.h.
#include "LethesDayShow.h"

#include "GalSimDayShow.h"

namespace LethesDayShowRules
{
	// GALSIM_ZONE_WOOD and GALSIM_ZONE_STONE of c_game.h (FGalSimZone::Kind).
	constexpr int32 WoodZone = 2;
	constexpr int32 StoneZone = 6;

	// Steps of the fields: they are drawn again when today's sowing changes one.
	constexpr int32 FieldSteps = 16;

	const FName Sowing(TEXT("sembrar_escardar"));
	const FName Reaping(TEXT("segar_trillar"));

	int64 HerdKey(int32 House, int32 Species)
	{
		return (static_cast<int64>(House) << 8) | static_cast<int64>(Species);
	}
}

FLethesDayShow::FLethesDayShow(const FGalSimSnapshot& Snapshot, int32 InPhase, float SlotShare)
	: Shot(Snapshot), Phase(InPhase), Into(SlotShare)
{
	using namespace LethesDayShowRules;
	// The sites of the wood and stone zones open today (Id 0: marked for tomorrow).
	TSet<int32> WoodSites;
	TSet<int32> StoneSites;
	for (const FGalSimZone& Zone : Snapshot.Zones.Zones)
	{
		if (Zone.Id != 0 && Zone.Kind == WoodZone)
		{
			WoodSites.Add(Zone.Site);
		}
		if (Zone.Id != 0 && Zone.Kind == StoneZone)
		{
			StoneSites.Add(Zone.Site);
		}
	}
	// Who is at each work in each slot, by the agenda of the day.
	double ToWood[3] = {0.0, 0.0, 0.0};
	double ToStone[3] = {0.0, 0.0, 0.0};
	double Building[3] = {0.0, 0.0, 0.0};
	double Sowers[3] = {0.0, 0.0, 0.0};
	double Reapers[3] = {0.0, 0.0, 0.0};
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		for (int32 Slot = 0; Slot < 3 && Slot < Person.Slots.Num(); ++Slot)
		{
			const FGalSimSlot& Now = Person.Slots[Slot];
			if (Person.Sites.IsValidIndex(Slot))
			{
				ToWood[Slot] += WoodSites.Contains(Person.Sites[Slot]) ? 1.0 : 0.0;
				ToStone[Slot] += StoneSites.Contains(Person.Sites[Slot]) ? 1.0 : 0.0;
			}
			if (Now.Work != 0)
			{
				Building[Slot] += 1.0;
				TArray<double>& Own = Builders.FindOrAdd(Now.Work);
				Own.SetNumZeroed(3);
				Own[Slot] += 1.0;
			}
			Sowers[Slot] += Now.ActivityLabel == Sowing ? 1.0 : 0.0;
			Reapers[Slot] += Now.ActivityLabel == Reaping ? 1.0 : 0.0;
		}
	}

	// The heaps: what was brought grows with the work; the stone the works took goes down with the builders; the wood
	// that goes down (tonight's fire, set aside at the end of the day) goes down at night.
	const FGalSimDawn& Dawn = Snapshot.Dawn;
	const bool bDawn = Dawn.bValid && Dawn.Day == Snapshot.Date.DaysElapsed - 1;
	Wood = Snapshot.Castro.WoodLoads;
	Stone = Snapshot.Castro.StoneLoads;
	if (bDawn)
	{
		const double None[3] = {0.0, 0.0, 0.0};
		const double WoodSeen = Wood >= Dawn.WoodLoads ? GalSimDayShow::WorkShare(ToWood, Phase, Into)
			: GalSimDayShow::Share(None, Phase, Into, GalSimDayShow::NightPhase);
		const double StoneSeen = GalSimDayShow::WorkShare(Stone >= Dawn.StoneLoads ? ToStone : Building, Phase, Into);
		Wood = GalSimDayShow::Between(Dawn.WoodLoads, Wood, WoodSeen);
		Stone = GalSimDayShow::Between(Dawn.StoneLoads, Stone, StoneSeen);
	}

	// The fields: the core sows and reaps each crop on its day of the calendar (FGalSimCrop, FoodSystem::crop_days).
	for (const FGalSimCrop& Crop : Snapshot.Crops)
	{
		if (Crop.SowDay == Snapshot.Date.DayOfYear)
		{
			Sown = GalSimDayShow::WorkShare(Sowers, Phase, Into);
		}
		if (Crop.HarvestDay == Snapshot.Date.DayOfYear)
		{
			bReaped = GalSimDayShow::WorkShare(Reapers, Phase, Into) >= 1.0;
		}
	}

	// The beasts taken tonight (the night of the snapshot's day), from the night on.
	for (const FGalSimTheft& Theft : Snapshot.Thefts)
	{
		if (Theft.Day != Snapshot.Date.DaysElapsed || !TheftSeen(Theft))
		{
			continue;
		}
		int32 House = 0;
		for (const FGalSimPerson& Person : Snapshot.People)
		{
			House = Person.Id == Theft.HouseMember ? Person.Household : House;
		}
		for (int32 Species = 0; Species < Theft.Heads.Num(); ++Species)
		{
			Taken.FindOrAdd(HerdKey(House, Species)) += Theft.Heads[Species];
		}
	}
}

FGalSimWork FLethesDayShow::Work(const FGalSimWork& End) const
{
	const FGalSimDawn& Dawn = Shot.Dawn;
	if (!Dawn.bValid || Dawn.Day != Shot.Date.DaysElapsed - 1)
	{
		return End;
	}
	const FGalSimWork* Before = Dawn.Works.IsValidIndex(End.Id - 1) ? &Dawn.Works[End.Id - 1] : nullptr;
	FGalSimWork Now = End;
	const double None[3] = {0.0, 0.0, 0.0};
	const TArray<double>* Own = Builders.Find(End.Id);
	const double Seen = GalSimDayShow::WorkShare(Own != nullptr ? Own->GetData() : None, Phase, Into);
	// A work opened today (no dawn, or opened since): from nothing, the stakes first.
	const bool bNew = Before == nullptr || Before->Id != End.Id || Before->Status == EGalSimWorkStatus::Closed;
	for (int32 Task = 0; Task < Now.TaskProgress.Num(); ++Task)
	{
		const float From = bNew ? 0.0f : (Before->TaskProgress.IsValidIndex(Task) ? Before->TaskProgress[Task] : 0.0f);
		// Only what grows by work: a task that goes back (a roof that burns, wear) is the core's of the morning.
		if (From < Now.TaskProgress[Task])
		{
			Now.TaskProgress[Task] = static_cast<float>(GalSimDayShow::Between(From, Now.TaskProgress[Task], Seen));
		}
	}
	if (!bNew && Seen < 1.0)
	{
		Now.Progress = static_cast<float>(GalSimDayShow::Between(Before->Progress, End.Progress, Seen));
		Now.HabitableProgress = static_cast<float>(GalSimDayShow::Between(Before->HabitableProgress, End.HabitableProgress, Seen));
		Now.Status = Before->Status == EGalSimWorkStatus::Closed ? End.Status : Before->Status;
	}
	return Now;
}

bool FLethesDayShow::TheftSeen(const FGalSimTheft& Theft) const
{
	return GalSimDayShow::AfterNight(Shot.Date.DaysElapsed, Theft.Day, Phase);
}

int32 FLethesDayShow::HeadsGone(int32 House, int32 Species) const
{
	const int32* Found = Taken.Find(LethesDayShowRules::HerdKey(House, Species));
	return Found != nullptr ? *Found : 0;
}

uint32 FLethesDayShow::HeapKey() const
{
	// A quarter of a load is less than any step of the pieces (escalones of game/Fuentes/Montones).
	return HashCombine(GetTypeHash(FMath::RoundToInt32(Wood * 4.0)), GetTypeHash(FMath::RoundToInt32(Stone * 4.0)));
}

uint32 FLethesDayShow::FieldKey() const
{
	using namespace LethesDayShowRules;
	return HashCombine(GetTypeHash(GalSimDayShow::Step(Sown, FieldSteps)), GetTypeHash(bReaped));
}
