// The inside of a dwelling: the manifest's layout. See LethesInterior.h.
#include "LethesInterior.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace LethesInteriorRules
{
	// "estado" and the keys of "estados" in the manifest, by ELethesInside.
	const TCHAR* const StateIds[3] = {TEXT("dia"), TEXT("velada"), TEXT("noche")};

	bool ReadVector(const TArray<TSharedPtr<FJsonValue>>& Values, FVector& Out)
	{
		if (Values.Num() != 3)
		{
			return false;
		}
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			double Number = 0.0;
			if (!Values[Axis].IsValid() || !Values[Axis]->TryGetNumber(Number))
			{
				return false;
			}
			Out[Axis] = Number;
		}
		return true;
	}

	uint8 StatesOf(const FString& Text)
	{
		if (Text == TEXT("ambos"))
		{
			return 7;
		}
		uint8 Out = 0;
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT("+"));
		for (int32 State = 0; State < 3; ++State)
		{
			Out |= Parts.Contains(StateIds[State]) ? static_cast<uint8>(1 << State) : 0;
		}
		return Out;
	}
}

const FLethesInterior& FLethesInterior::Get()
{
	static FLethesInterior Table;
	static bool bTried = false;
	if (!bTried)
	{
		bTried = true;
		Table.bLoaded = Table.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Interiores"), TEXT("manifiesto.json")));
		UE_LOG(LogTemp, Log, TEXT("Lethes: interiores %s: %d piezas en la de 4 m, %d en la de 5 m, luces %d, %d y %d"),
			Table.bLoaded ? TEXT("leidos") : TEXT("SIN LEER (game/Fuentes/Interiores/manifiesto.json)"), Table.Small.Num(), Table.Large.Num(),
			Table.ByState[0].Num(), Table.ByState[1].Num(), Table.ByState[2].Num());
	}
	return Table;
}

bool FLethesInterior::Load(const FString& Path)
{
	using namespace LethesInteriorRules;
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) ||
		!Root.IsValid())
	{
		return false;
	}
	TSet<FString> Colliding;
	TSet<FString> OldOnly;
	const TArray<TSharedPtr<FJsonValue>>* Pieces = nullptr;
	if (Root->TryGetArrayField(TEXT("piezas"), Pieces) && Pieces != nullptr)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Pieces)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			FString Name;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("nombre"), Name))
			{
				continue;
			}
			bool bCollides = false;
			int32 Age = 0;
			if (Record->TryGetBoolField(TEXT("colision"), bCollides) && bCollides)
			{
				Colliding.Add(Name);
			}
			if (Record->TryGetNumberField(TEXT("edad_minima"), Age) && Age > 0)
			{
				OldOnly.Add(Name);
			}
		}
	}
	const TSharedPtr<FJsonObject>* Layout = nullptr;
	if (!Root->TryGetObjectField(TEXT("distribucion"), Layout) || Layout == nullptr)
	{
		return false;
	}
	for (const bool bSmall : {true, false})
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!(*Layout)->TryGetArrayField(bSmall ? TEXT("D4") : TEXT("D5"), List) || List == nullptr)
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			const TSharedPtr<FJsonObject>* Placed = nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Place = nullptr;
			FLethesInsideRow Row;
			FString States;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("pieza"), Row.Mesh) || !Record->TryGetStringField(TEXT("set"), Row.Folder) ||
				!Record->TryGetStringField(TEXT("estado"), States) || !Record->TryGetObjectField(TEXT("unreal"), Placed) || Placed == nullptr ||
				!(*Placed)->TryGetArrayField(TEXT("ubicacion_cm"), Place) || Place == nullptr || !ReadVector(*Place, Row.PlaceCm))
			{
				return false;
			}
			double Yaw = 0.0;
			(*Placed)->TryGetNumberField(TEXT("yaw"), Yaw);
			Row.YawDeg = static_cast<float>(Yaw);
			Row.States = StatesOf(States);
			Row.bOfHut = Row.Mesh.StartsWith(TEXT("SM_Int_D"));
			Row.bCollides = Colliding.Contains(Row.Mesh);
			Row.bOld = OldOnly.Contains(Row.Mesh);
			Row.bUnderRoof = Row.Mesh.Contains(TEXT("_Hollin")) || Row.Mesh.Contains(TEXT("_Colgadero"));
			Row.bDoor = Row.Mesh.Contains(TEXT("_Puerta"));
			Row.bHearth = Row.Mesh.Contains(TEXT("_Lar_"));
			// The beds and their cover give way at night to the beds with their sleepers (3.33).
			const bool bBeds = Row.Mesh.EndsWith(TEXT("_Yacijas"));
			Row.bEmptyBeds = bBeds || Row.Mesh == TEXT("SM_Piel_Lecho");
			(bSmall ? Small : Large).Add(Row);
			if (bBeds)
			{
				Row.Mesh += TEXT("_Durmiendo");
				Row.States = static_cast<uint8>(1 << static_cast<int32>(ELethesInside::Night));
				Row.bEmptyBeds = false;
				Row.bSleepers = true;
				(bSmall ? Small : Large).Add(Row);
			}
		}
		const TSharedPtr<FJsonObject>* Places = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Seats = nullptr;
		if (!Root->TryGetObjectField(TEXT("sitios"), Places) || !(*Places)->TryGetArrayField(bSmall ? TEXT("D4") : TEXT("D5"), Seats))
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Seats)
		{
			const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			const TSharedPtr<FJsonObject>* Placed = nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Place = nullptr;
			FLethesInsideSpot Spot;
			FString Gesture;
			double Yaw = 0.0;
			if (!Record.IsValid() || !Record->TryGetStringField(TEXT("gesto"), Gesture) || !Record->TryGetObjectField(TEXT("unreal"), Placed) ||
				!(*Placed)->TryGetArrayField(TEXT("ubicacion_cm"), Place) || !ReadVector(*Place, Spot.PlaceCm) || !(*Placed)->TryGetNumberField(TEXT("yaw"), Yaw))
			{
				return false;
			}
			Spot.Gesture = FName(*Gesture);
			Spot.YawDeg = static_cast<float>(Yaw);
			(bSmall ? SmallSpots : LargeSpots).Add(Spot);
		}
	}
	const TSharedPtr<FJsonObject>* States = nullptr;
	if (!Root->TryGetObjectField(TEXT("estados"), States) || States == nullptr)
	{
		return false;
	}
	for (int32 State = 0; State < 3; ++State)
	{
		const TSharedPtr<FJsonObject>* Record = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!(*States)->TryGetObjectField(StateIds[State], Record) || Record == nullptr || !(*Record)->TryGetArrayField(TEXT("luces"), List) ||
			List == nullptr)
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Lamp = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
			const TArray<TSharedPtr<FJsonValue>>* Where = nullptr;
			if (!Lamp.IsValid() || !Lamp->TryGetArrayField(TEXT("donde_cm"), Where) || Where == nullptr)
			{
				continue; // the sky light is the level's
			}
			FLethesInsideLight Light;
			double Number = 0.0;
			Light.Kelvin = Lamp->TryGetNumberField(TEXT("color_k"), Number) ? static_cast<float>(Number) : Light.Kelvin;
			Light.Lumens = Lamp->TryGetNumberField(TEXT("intensidad_lm"), Number) ? static_cast<float>(Number) : Light.Lumens;
			Light.SourceRadiusCm = Lamp->TryGetNumberField(TEXT("radio_fuente_cm"), Number) ? static_cast<float>(Number) : Light.SourceRadiusCm;
			Light.ReachCm = Lamp->TryGetNumberField(TEXT("atenuacion_cm"), Number) ? static_cast<float>(Number) : Light.ReachCm;
			Lamp->TryGetBoolField(TEXT("sombras"), Light.bShadows);
			// One point, or a list of them. These are the plan's (Blender's): Unreal turns the Y over.
			FVector At;
			if (ReadVector(*Where, At))
			{
				Light.PlaceCm = FVector(At.X, -At.Y, At.Z);
				ByState[State].Add(Light);
				continue;
			}
			for (const TSharedPtr<FJsonValue>& Point : *Where)
			{
				const TArray<TSharedPtr<FJsonValue>>* Numbers = nullptr;
				if (Point.IsValid() && Point->TryGetArray(Numbers) && Numbers != nullptr && ReadVector(*Numbers, At))
				{
					Light.PlaceCm = FVector(At.X, -At.Y, At.Z);
					ByState[State].Add(Light);
				}
			}
		}
	}
	return true;
}

float FLethesInterior::Flicker(ELethesInside State, double Seconds, int32 Index)
{
	// "estados" of the manifest, in its words: by day +-8 % at 0.3-1.5 Hz, in the evening +-12 % at 0.5-3 Hz, at
	// night +-5 %, very slow, each light on its own.
	static const double Share[3] = {0.08, 0.12, 0.05};
	static const double Slow[3] = {0.3, 0.5, 0.11};
	static const double Quick[3] = {1.5, 3.0, 0.31};
	const int32 S = static_cast<int32>(State);
	const double Turn = Seconds * 2.0 * UE_DOUBLE_PI;
	const double Wave = 0.5 * FMath::Sin(Turn * Slow[S] + Index * 2.1) + 0.3 * FMath::Sin(Turn * (Slow[S] + Quick[S]) * 0.47 + Index * 4.7) +
		0.2 * FMath::Sin(Turn * Quick[S] + Index * 1.3);
	return static_cast<float>(1.0 + Share[S] * Wave);
}

const TCHAR* FLethesInterior::NameOf(ELethesInside State)
{
	return LethesInteriorRules::StateIds[static_cast<int32>(State)];
}

bool FLethesInterior::StateOf(const FString& Name, ELethesInside& Out)
{
	for (int32 State = 0; State < 3; ++State)
	{
		if (Name == LethesInteriorRules::StateIds[State])
		{
			Out = static_cast<ELethesInside>(State);
			return true;
		}
	}
	return false;
}
