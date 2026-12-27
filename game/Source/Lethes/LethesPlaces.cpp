// Places on the relief (data/lugares_terreno.json). See LethesPlaces.h.
#include "LethesPlaces.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace LethesPlacesJson
{
	// [x, y, z] in local metres (x east, y north) -> Unreal cm (Y = -north).
	bool ReadPoint(const TSharedPtr<FJsonObject>& Record, const TCHAR* Field, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Point = nullptr;
		if (!Record->TryGetArrayField(Field, Point) || Point == nullptr || Point->Num() < 2)
		{
			return false;
		}
		const double Z = Point->Num() >= 3 ? (*Point)[2]->AsNumber() : 0.0;
		Out = FVector((*Point)[0]->AsNumber() * 100.0, -(*Point)[1]->AsNumber() * 100.0, Z * 100.0);
		return true;
	}

	void ReadRing(const TArray<TSharedPtr<FJsonValue>>& Ring, TArray<FVector2D>& Out)
	{
		for (const TSharedPtr<FJsonValue>& Corner : Ring)
		{
			const TArray<TSharedPtr<FJsonValue>>* XY = nullptr;
			if (Corner.IsValid() && Corner->TryGetArray(XY) && XY != nullptr && XY->Num() >= 2)
			{
				Out.Add(FVector2D((*XY)[0]->AsNumber() * 100.0, -(*XY)[1]->AsNumber() * 100.0));
			}
		}
	}

	void ReadPolygon(const TSharedPtr<FJsonObject>& Record, FLethesArea& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rings = nullptr;
		if (Record->TryGetArrayField(TEXT("area"), Rings) && Rings != nullptr)
		{
			ReadRing(*Rings, Out.PolygonCm);
		}
		if (Record->TryGetArrayField(TEXT("huecos"), Rings) && Rings != nullptr)
		{
			for (const TSharedPtr<FJsonValue>& Hole : *Rings)
			{
				const TArray<TSharedPtr<FJsonValue>>* Ring = nullptr;
				if (Hole.IsValid() && Hole->TryGetArray(Ring) && Ring != nullptr)
				{
					ReadRing(*Ring, Out.HolesCm.AddDefaulted_GetRef());
				}
			}
		}
	}
}

const FLethesPlaces& FLethesPlaces::Get(const FString& DataDirectory)
{
	// Game thread only (actors and the pawn); one table per data folder, kept for the whole run.
	static TMap<FString, TSharedPtr<FLethesPlaces>> Cache;
	if (const TSharedPtr<FLethesPlaces>* Found = Cache.Find(DataDirectory))
	{
		return **Found;
	}
	TSharedPtr<FLethesPlaces> Places = MakeShared<FLethesPlaces>();
	Places->bLoaded = !DataDirectory.IsEmpty() && Places->Load(FPaths::Combine(DataDirectory, TEXT("lugares_terreno.json")));
	Cache.Add(DataDirectory, Places);
	return *Places;
}

bool FLethesPlaces::Load(const FString& Path)
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) ||
		!Root.IsValid())
	{
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>* Records = nullptr;
	if (!Root->TryGetArrayField(TEXT("registros"), Records) || Records == nullptr)
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& Value : *Records)
	{
		const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
		FString Kind;
		if (!Record.IsValid() || !Record->TryGetStringField(TEXT("tipo"), Kind))
		{
			continue;
		}
		if (Kind == TEXT("marco"))
		{
			const TArray<TSharedPtr<FJsonValue>>* Box = nullptr;
			if (Record->TryGetArrayField(TEXT("recorte_m"), Box) && Box != nullptr && Box->Num() == 4)
			{
				// [x min, y min, x max, y max] in metres, y to the north.
				const double X0 = (*Box)[0]->AsNumber() * 100.0;
				const double Y0 = (*Box)[1]->AsNumber() * 100.0;
				const double X1 = (*Box)[2]->AsNumber() * 100.0;
				const double Y1 = (*Box)[3]->AsNumber() * 100.0;
				Crop = FBox2D(FVector2D(X0, -Y1), FVector2D(X1, -Y0));
			}
		}
		else if (Kind == TEXT("solar"))
		{
			FLethesPlot& Plot = PlotList.AddDefaulted_GetRef();
			FString Id;
			Record->TryGetStringField(TEXT("solar"), Id);
			Plot.Id = FName(*Id);
			LethesPlacesJson::ReadPoint(Record, TEXT("punto"), Plot.PointCm);
			double Diameter = 0.0;
			Record->TryGetNumberField(TEXT("diametro_dm"), Diameter);
			Plot.DiameterCm = static_cast<float>(Diameter * 10.0);
			// As terreno_horneado.py rounds the shift: to the centimetre.
			Plot.TurnDraw = static_cast<float>(StableUnit(Id + TEXT("/giro")));
			Plot.ShiftCm = FVector2D(FMath::RoundToDouble((StableUnit(Id + TEXT("/x")) * 2.0 - 1.0) * PlotShiftCm),
				FMath::RoundToDouble((StableUnit(Id + TEXT("/y")) * 2.0 - 1.0) * PlotShiftCm));
		}
		else if (Kind == TEXT("sitio") || Kind == TEXT("lugar"))
		{
			const bool bSite = Kind == TEXT("sitio");
			FLethesArea Area;
			FString Id;
			FString Place;
			Record->TryGetStringField(bSite ? TEXT("sitio") : TEXT("lugar"), Id);
			Record->TryGetStringField(TEXT("lugar"), Place);
			Area.Id = FName(*Id);
			Area.Place = FName(*Place);
			if (!LethesPlacesJson::ReadPoint(Record, bSite ? TEXT("punto_trabajo") : TEXT("punto"), Area.WorkPointCm))
			{
				continue; // a place without a point of its own (casa, or one only through its sites)
			}
			LethesPlacesJson::ReadPolygon(Record, Area);
			bool bOutside = false;
			Record->TryGetBoolField(TEXT("fuera_del_recorte"), bOutside);
			Area.bOutsideCrop = bOutside;
			(bSite ? Sites : Places).Add(Area.Id, Area);
		}
		else if (Kind == TEXT("camino"))
		{
			FLethesPath Walk;
			FString From;
			FString To;
			Record->TryGetStringField(TEXT("desde"), From);
			Record->TryGetStringField(TEXT("hasta"), To);
			Walk.From = FName(*From);
			Walk.To = FName(*To);
			const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
			if (Record->TryGetArrayField(TEXT("puntos"), Points) && Points != nullptr)
			{
				for (const TSharedPtr<FJsonValue>& Point : *Points)
				{
					const TArray<TSharedPtr<FJsonValue>>* XYZ = nullptr;
					if (Point.IsValid() && Point->TryGetArray(XYZ) && XYZ != nullptr && XYZ->Num() >= 3)
					{
						Walk.PointsCm.Add(FVector((*XYZ)[0]->AsNumber() * 100.0, -(*XYZ)[1]->AsNumber() * 100.0,
							(*XYZ)[2]->AsNumber() * 100.0));
					}
				}
			}
			if (Walk.PointsCm.Num() >= 2)
			{
				PathsTo.Add(Walk.To, Walk);
			}
		}
	}
	return PlotList.Num() > 0 || Sites.Num() > 0;
}

const FLethesPlot* FLethesPlaces::PlotNear(const FVector2D& PointCm, double MaxDistanceCm) const
{
	const FLethesPlot* Best = nullptr;
	double BestDistance = MaxDistanceCm;
	for (const FLethesPlot& Plot : PlotList)
	{
		const double Distance = FVector2D::Distance(FVector2D(Plot.PointCm.X, Plot.PointCm.Y), PointCm);
		if (Distance <= BestDistance)
		{
			BestDistance = Distance;
			Best = &Plot;
		}
	}
	return Best;
}

const FLethesArea* FLethesPlaces::Site(FName Id) const
{
	return Sites.Find(Id);
}

const FLethesArea* FLethesPlaces::Place(FName Id) const
{
	return Places.Find(Id);
}

bool FLethesPlaces::Inside(const TArray<FVector2D>& Polygon, const FVector2D& Point)
{
	// Even-odd rule.
	bool bInside = false;
	for (int32 I = 0, J = Polygon.Num() - 1; I < Polygon.Num(); J = I++)
	{
		const FVector2D& A = Polygon[I];
		const FVector2D& B = Polygon[J];
		if ((A.Y > Point.Y) != (B.Y > Point.Y) && Point.X < (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y) + A.X)
		{
			bInside = !bInside;
		}
	}
	return bInside;
}

FVector FLethesPlaces::PointIn(const FLethesArea& Area, uint32 Seed, double MaxRadiusCm) const
{
	const FVector& Centre = Area.WorkPointCm;
	if (Area.PolygonCm.Num() >= 3)
	{
		for (uint32 Try = 0; Try < 24; ++Try)
		{
			const double U = Unit(Mix(Seed, 2 * Try)) * 2.0 - 1.0;
			const double V = Unit(Mix(Seed, 2 * Try + 1)) * 2.0 - 1.0;
			const FVector2D Candidate(Centre.X + U * MaxRadiusCm, Centre.Y + V * MaxRadiusCm);
			if (Inside(Area.PolygonCm, Candidate))
			{
				return FVector(Candidate.X, Candidate.Y, Centre.Z);
			}
		}
	}
	// A narrow outline or none: around the work point.
	const double Radius = FMath::Min(MaxRadiusCm, 400.0) * FMath::Sqrt(Unit(Mix(Seed, 101)));
	const double Turn = Unit(Mix(Seed, 102)) * 2.0 * UE_DOUBLE_PI;
	return FVector(Centre.X + FMath::Cos(Turn) * Radius, Centre.Y + FMath::Sin(Turn) * Radius, Centre.Z);
}

void FLethesPlaces::Route(FName From, FName To, TArray<FVector>& OutPointsCm) const
{
	OutPointsCm.Reset();
	static const FName Croa(TEXT("croa"));
	if (From == To)
	{
		return;
	}
	// From the croa to a site or place: its path, or the stretch of a path that passes by a place with a
	// point but no path of its own ("fuera", half way to Alto do Castro).
	const auto Toward = [this](FName Id, TArray<FVector>& Out) -> bool
	{
		if (const FLethesPath* Path = PathsTo.Find(Id))
		{
			Out = Path->PointsCm;
			return true;
		}
		const FLethesArea* Area = Places.Find(Id);
		if (Area == nullptr)
		{
			return false;
		}
		for (const TPair<FName, FLethesPath>& Pair : PathsTo)
		{
			const TArray<FVector>& Points = Pair.Value.PointsCm;
			for (int32 Index = 0; Index < Points.Num(); ++Index)
			{
				if (FVector2D::Distance(FVector2D(Points[Index].X, Points[Index].Y), FVector2D(Area->WorkPointCm.X, Area->WorkPointCm.Y)) < 3000.0)
				{
					Out.Reset();
					for (int32 Kept = 0; Kept <= Index; ++Kept)
					{
						Out.Add(Points[Kept]);
					}
					return true;
				}
			}
		}
		return false;
	};
	TArray<FVector> A;
	TArray<FVector> B;
	const bool bFromCroa = From == Croa;
	const bool bToCroa = To == Croa;
	if ((!bFromCroa && !Toward(From, A)) || (!bToCroa && !Toward(To, B)))
	{
		return;
	}
	// The stretch both paths share from the croa is not walked there and back.
	int32 Shared = 0;
	while (Shared < A.Num() && Shared < B.Num() && FVector::Dist(A[Shared], B[Shared]) < 1.0)
	{
		++Shared;
	}
	const int32 Branch = FMath::Max(Shared - 1, 0);
	for (int32 Index = A.Num() - 1; Index >= Branch; --Index)
	{
		OutPointsCm.Add(A[Index]);
	}
	for (int32 Index = A.Num() > 0 ? Shared : 0; Index < B.Num(); ++Index)
	{
		OutPointsCm.Add(B[Index]);
	}
}

uint32 FLethesPlaces::StableHash(const FString& Text)
{
	const FTCHARToUTF8 Utf8(*Text);
	uint32 Hash = 2166136261u;
	for (int32 Index = 0; Index < Utf8.Length(); ++Index)
	{
		Hash = (Hash ^ static_cast<uint8>(Utf8.Get()[Index])) * 16777619u;
	}
	return Hash;
}

double FLethesPlaces::StableUnit(const FString& Text)
{
	return Unit(StableHash(Text));
}

uint32 FLethesPlaces::Mix(uint32 Seed, uint32 Salt)
{
	// lowbias32 (Wellons) of the seed and the salt: well spread, cheap, the same on every platform.
	uint32 X = Seed ^ (Salt * 0x9E3779B9u);
	X ^= X >> 16;
	X *= 0x7FEB352Du;
	X ^= X >> 15;
	X *= 0x846CA68Bu;
	X ^= X >> 16;
	return X;
}
