// The day as it goes. See LethesDayView.h.
#include "LethesDayView.h"

namespace
{
	// How much of the day's work on a work is done: by the people of each slot (0 to 1).
	double DoneOf(int32 Work, const FGalSimSnapshot& Now, int32 Phase, double Share)
	{
		double Done = 0.0;
		double All = 0.0;
		for (const FGalSimPerson& Person : Now.People)
		{
			for (int32 Slot = 0; Slot < Person.Slots.Num(); ++Slot)
			{
				if (Person.Slots[Slot].Work == Work)
				{
					All += 1.0;
					Done += Slot < Phase ? 1.0 : Slot == Phase ? Share : 0.0;
				}
			}
		}
		return All > 0.0 ? Done / All : Phase >= LethesDayView::Evening ? 1.0 : 0.0;
	}

	void GrowWork(const FGalSimWork& Was, double Done, bool bEvening, FGalSimWork& Work)
	{
		if (Was.Id != Work.Id || !Was.PositionCm.Equals(Work.PositionCm, 1.0))
		{
			return; // another plot since this morning: it stands there already
		}
		if (Work.Status == EGalSimWorkStatus::Closed && Was.Status != EGalSimWorkStatus::Closed && !bEvening)
		{
			Work = Was; // taken down today
			return;
		}
		if (Was.Condition > Work.Condition && !bEvening)
		{
			Work.Condition = Was.Condition; // mended today
		}
		if (Was.TaskProgress.Num() != Work.TaskProgress.Num())
		{
			return;
		}
		// The tasks in their order: what was done of the day's work goes first to the first ones.
		double Today = 0.0;
		for (int32 Task = 0; Task < Work.TaskProgress.Num(); ++Task)
		{
			Today += FMath::Max(Work.TaskProgress[Task] - Was.TaskProgress[Task], 0.0f);
		}
		double Left = Today * Done;
		for (int32 Task = 0; Task < Work.TaskProgress.Num(); ++Task)
		{
			const double Gain = Work.TaskProgress[Task] - Was.TaskProgress[Task];
			if (Gain > 0.0)
			{
				const double Take = FMath::Min(Gain, Left);
				Left -= Take;
				Work.TaskProgress[Task] = Take >= Gain ? Work.TaskProgress[Task] : static_cast<float>(Was.TaskProgress[Task] + Take);
			}
		}
		Work.Progress = static_cast<float>(FMath::Lerp(static_cast<double>(Was.Progress), static_cast<double>(Work.Progress), Done));
		Work.HabitableProgress = static_cast<float>(FMath::Lerp(static_cast<double>(Was.HabitableProgress), static_cast<double>(Work.HabitableProgress), Done));
	}
}

void LethesDayView::Compose(const FGalSimSnapshot* Before, const FGalSimSnapshot& Now, int32 Phase, double Share, FGalSimSnapshot& Out)
{
	const bool bEvening = Phase >= Evening;
	Out.Works = Now.Works;
	Out.Castro = Now.Castro;
	for (int32 Index = 0; Index < Out.People.Num() && Index < Now.People.Num(); ++Index)
	{
		Out.People[Index].SleepsInWork = Now.People[Index].SleepsInWork;
		Out.People[Index].Housing = Now.People[Index].Housing;
	}
	if (Before == nullptr || Phase > Evening)
	{
		return;
	}
	for (FGalSimWork& Work : Out.Works)
	{
		// The works are by id from 1, and none is ever taken from the list.
		if (Before->Works.IsValidIndex(Work.Id - 1))
		{
			GrowWork(Before->Works[Work.Id - 1], DoneOf(Work.Id, Now, Phase, Share), bEvening, Work);
		}
	}
	if (bEvening)
	{
		return;
	}
	Out.Castro.WoodLoads = Before->Castro.WoodLoads;
	Out.Castro.StoneLoads = Before->Castro.StoneLoads;
	TMap<int32, const FGalSimPerson*> Yesterday;
	for (const FGalSimPerson& Person : Before->People)
	{
		Yesterday.Add(Person.Id, &Person);
	}
	for (FGalSimPerson& Person : Out.People)
	{
		if (const FGalSimPerson* const* Was = Yesterday.Find(Person.Id))
		{
			Person.SleepsInWork = (*Was)->SleepsInWork;
			Person.Housing = (*Was)->Housing;
		}
	}
}
