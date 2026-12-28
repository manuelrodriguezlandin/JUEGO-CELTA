// The activity -> gesture table of the people. See LethesGestures.h.
#include "LethesGestures.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace LethesGestureRules
{
	// The slots of the clock by their code (data/actividades.json "franja"; tools/validar_unreal.py checks it).
	const TCHAR* const SlotIds[3] = {TEXT("manana"), TEXT("tarde"), TEXT("velada")};
	const FName Generic(TEXT("trabajar"));
	const FName Stand(TEXT("estar"));

	int32 SlotOf(const FString& Id)
	{
		for (int32 Slot = 0; Slot < 3; ++Slot)
		{
			if (Id == SlotIds[Slot])
			{
				return Slot;
			}
		}
		return -1;
	}

	void ReadMap(const TSharedPtr<FJsonObject>& Record, const TCHAR* Field, TMap<FName, FName>& Out)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (!Record->TryGetObjectField(Field, Object) || Object == nullptr || !Object->IsValid())
		{
			return;
		}
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*Object)->Values)
		{
			FString Value;
			if (Pair.Value.IsValid() && Pair.Value->TryGetString(Value))
			{
				Out.Add(FName(*Pair.Key), FName(*Value));
			}
		}
	}
}

const FLethesGestures& FLethesGestures::Get()
{
	static FLethesGestures Table;
	static bool bTried = false;
	if (!bTried)
	{
		bTried = true;
		Table.bLoaded = Table.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Datos"), TEXT("gestos.json")));
	}
	return Table;
}

bool FLethesGestures::Load(const FString& Path)
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) ||
		!Root.IsValid())
	{
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>* Gestures = nullptr;
	if (Root->TryGetArrayField(TEXT("gestos"), Gestures) && Gestures != nullptr)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Gestures)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Id;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("id"), Id))
			{
				continue;
			}
			FString Animation; // null in the file: stays empty
			Record->TryGetStringField(TEXT("animacion"), Animation);
			Animations.Add(FName(*Id), Animation);
			FString Object;
			Record->TryGetStringField(TEXT("objeto"), Object);
			Objects.Add(FName(*Id), Object);
			double Pace = 0.0;
			if (Record->TryGetNumberField(TEXT("cm_por_segundo"), Pace) && Pace > 0.0)
			{
				Paces.Add(FName(*Id), static_cast<float>(Pace));
			}
			int32 MinYears = 0;
			FString Younger;
			if (Record->TryGetNumberField(TEXT("edad_minima"), MinYears) && Record->TryGetStringField(TEXT("menor"), Younger))
			{
				FAge Age;
				Age.MinYears = MinYears;
				Age.Younger = FName(*Younger);
				Ages.Add(FName(*Id), Age);
			}
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Activities = nullptr;
	if (Root->TryGetArrayField(TEXT("actividades"), Activities) && Activities != nullptr)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Activities)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Activity;
			FString Gesture;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("actividad"), Activity) ||
				!Record->TryGetStringField(TEXT("gesto"), Gesture))
			{
				continue;
			}
			FRow Row;
			Row.Gesture = FName(*Gesture);
			Record->TryGetStringField(TEXT("objeto"), Row.Object);
			FString Walk;
			if (Record->TryGetStringField(TEXT("camino"), Walk))
			{
				Row.Walk = FName(*Walk);
			}
			LethesGestureRules::ReadMap(Record, TEXT("por_franja"), Row.BySlot);
			LethesGestureRules::ReadMap(Record, TEXT("por_tarea"), Row.ByTask);
			LethesGestureRules::ReadMap(Record, TEXT("por_sitio"), Row.BySite);
			ByActivity.Add(FName(*Activity), Row);
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Cases = nullptr;
	if (Root->TryGetArrayField(TEXT("casos"), Cases) && Cases != nullptr)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Cases)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Case;
			FString Gesture;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("caso"), Case) || !Record->TryGetStringField(TEXT("gesto"), Gesture))
			{
				continue;
			}
			if (Case == TEXT("en_cama"))
			{
				InBed = FName(*Gesture);
			}
			else if (Case == TEXT("noche"))
			{
				AtNight = FName(*Gesture);
				const TArray<TSharedPtr<FJsonValue>>* Except = nullptr;
				if (Record->TryGetArrayField(TEXT("excepto"), Except) && Except != nullptr)
				{
					for (const TSharedPtr<FJsonValue>& Activity : *Except)
					{
						FString Name;
						if (Activity.IsValid() && Activity->TryGetString(Name))
						{
							AwakeAtNight.Add(FName(*Name));
						}
					}
				}
			}
			else if (Case == TEXT("cuidar_sin_criatura"))
			{
				FString Activity;
				Record->TryGetStringField(TEXT("actividad"), Activity);
				CareActivity = FName(*Activity);
				CareWithoutChild = FName(*Gesture);
			}
			else if (Case == TEXT("comer"))
			{
				FString Slot;
				FString Place;
				double Share = 0.0;
				Record->TryGetStringField(TEXT("franja"), Slot);
				Record->TryGetStringField(TEXT("lugar"), Place);
				Record->TryGetNumberField(TEXT("parte_inicial"), Share);
				Meal = FName(*Gesture);
				MealSlot = LethesGestureRules::SlotOf(Slot);
				MealPlace = FName(*Place);
				MealShare = static_cast<float>(Share);
			}
		}
	}
	return ByActivity.Num() > 0;
}

bool FLethesGestures::AwakeAtNightFor(FName Activity) const
{
	return AwakeAtNight.Contains(Activity);
}

FName FLethesGestures::GestureOf(const FQuery& Query) const
{
	if (Query.bInBed && !InBed.IsNone())
	{
		return InBed;
	}
	if (Query.bNight && !AtNight.IsNone() && !AwakeAtNight.Contains(Query.Activity))
	{
		return AtNight;
	}
	FName Gesture = LethesGestureRules::Generic;
	if (const FRow* Row = ByActivity.Find(Query.Activity))
	{
		Gesture = Row->Gesture;
		const FName* ByTask = Query.Task.IsNone() ? nullptr : Row->ByTask.Find(Query.Task);
		const FName* BySite = Query.Site.IsNone() ? nullptr : Row->BySite.Find(Query.Site);
		BySite = BySite != nullptr || Query.Place.IsNone() ? BySite : Row->BySite.Find(Query.Place);
		const FName* BySlot =
			Query.Slot >= 0 && Query.Slot < 3 ? Row->BySlot.Find(FName(LethesGestureRules::SlotIds[Query.Slot])) : nullptr;
		Gesture = ByTask != nullptr ? *ByTask : BySite != nullptr ? *BySite : BySlot != nullptr ? *BySlot : Gesture;
	}
	if (Query.Activity == CareActivity && !Query.bMinding && !CareWithoutChild.IsNone())
	{
		Gesture = CareWithoutChild;
	}
	if (!Meal.IsNone() && Query.Slot == MealSlot && Query.Place == MealPlace && Query.SlotShare < MealShare)
	{
		Gesture = Meal;
	}
	if (const FAge* Age = Ages.Find(Gesture))
	{
		if (Query.AgeYears < Age->MinYears && !Age->Younger.IsNone())
		{
			Gesture = Age->Younger;
		}
	}
	return Gesture;
}

FString FLethesGestures::ObjectOf(FName Gesture, FName Activity) const
{
	const FRow* Row = ByActivity.Find(Activity);
	// The activity's own only while its gesture is hers (not asleep, nor eating).
	if (Row != nullptr && !Row->Object.IsEmpty() && Row->Gesture == Gesture)
	{
		return Row->Object;
	}
	const FString* Object = Objects.Find(Gesture);
	return Object != nullptr ? *Object : FString();
}

FName FLethesGestures::WalkOf(FName Activity, float& OutCmPerSecond) const
{
	const FRow* Row = ByActivity.Find(Activity);
	const float* Pace = Row != nullptr ? Paces.Find(Row->Walk) : nullptr;
	if (Pace == nullptr)
	{
		return NAME_None;
	}
	OutCmPerSecond = *Pace;
	return Row->Walk;
}

FString FLethesGestures::AnimationOf(FName Gesture) const
{
	const FString* Own = Animations.Find(Gesture);
	if (Own != nullptr && !Own->IsEmpty())
	{
		return *Own;
	}
	// Standing is the mannequin's own idle; anything else falls back to the generic gesture.
	if (Gesture == LethesGestureRules::Stand)
	{
		return FString();
	}
	const FString* Generic = Animations.Find(LethesGestureRules::Generic);
	return Generic != nullptr ? *Generic : FString();
}

int32 FLethesGestures::AnimatedCount() const
{
	int32 Count = 0;
	for (const TPair<FName, FString>& Pair : Animations)
	{
		Count += Pair.Value.IsEmpty() ? 0 : 1;
	}
	return Count;
}
