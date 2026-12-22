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
			LethesGestureRules::ReadMap(Record, TEXT("por_franja"), Row.BySlot);
			LethesGestureRules::ReadMap(Record, TEXT("por_tarea"), Row.ByTask);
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
			if (Record.IsValid() && Record->TryGetStringField(TEXT("caso"), Case) && Record->TryGetStringField(TEXT("gesto"), Gesture) &&
				Case == TEXT("en_cama"))
			{
				InBed = FName(*Gesture);
			}
		}
	}
	return ByActivity.Num() > 0;
}

FName FLethesGestures::GestureOf(FName Activity, int32 Slot, bool bInBed, FName Task) const
{
	if (bInBed && !InBed.IsNone())
	{
		return InBed;
	}
	const FRow* Row = ByActivity.Find(Activity);
	if (Row == nullptr)
	{
		return LethesGestureRules::Generic;
	}
	if (!Task.IsNone())
	{
		if (const FName* ByTask = Row->ByTask.Find(Task))
		{
			return *ByTask;
		}
	}
	if (Slot >= 0 && Slot < 3)
	{
		if (const FName* BySlot = Row->BySlot.Find(FName(LethesGestureRules::SlotIds[Slot])))
		{
			return *BySlot;
		}
	}
	return Row->Gesture;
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
