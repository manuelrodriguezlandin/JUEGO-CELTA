// The grass at one's feet. See LethesTurf.h.
#include "LethesTurf.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

#include "Dom/JsonObject.h"

#include "LethesFields.h"
#include "LethesGround.h"
#include "LethesPlaces.h"

namespace LethesTurfRules
{
	constexpr double SquareCm = 900.0;
	constexpr int32 GroundSteps = 4;       // the ground is read at (4 + 1)^2 points of each square
	constexpr double FineCm = 1500.0;      // nearer, the tufts with all their blades
	constexpr double GoneCm = 6000.0;      // over the ground: the camera of the gestor sees none
	constexpr int32 SquaresPerFrame = 2;
	const TCHAR* const Names[4] = {TEXT("SM_Suelo_Hierba"), TEXT("SM_Suelo_Hojas"), TEXT("SM_Suelo_Brezo"), TEXT("SM_Suelo_Piedras")};
	constexpr double HeightCm[4] = {30.0, 6.0, 26.0, 4.0}; // of the meshes at scale 1 (HEIGHTS of suelo_crear.py)
	// The croa is trodden and grazed every day: short grass, that grows again towards its edge.
	constexpr double TroddenCm = 5500.0;
	constexpr double TroddenEdgeCm = 9000.0;
	constexpr double TroddenShare = 0.55;

	double Own(int32 A, int32 B, int32 C)
	{
		return static_cast<double>(HashCombineFast(HashCombineFast(::GetTypeHash(A * 7919 + 13), ::GetTypeHash(B * 104729 + 7)), ::GetTypeHash(C * 31 + 5)) % 10007u) / 10007.0;
	}
}

ALethesTurf::ALethesTurf()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

void ALethesTurf::BeginPlay()
{
	Super::BeginPlay();
	for (const TCHAR* Name : LethesTurfRules::Names)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Suelo/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Mesh == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Suelo/%s (tools/unreal/cabanas.ps1 -Solo Suelo)"), Name);
			return;
		}
		Tufts.Add(Mesh);
		Paints.Add(UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0), this));
	}
	static const IConsoleVariable* Quality = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.FoliageQuality"));
	Reach = ReachCm + ReachPerLevelCm * FMath::Clamp(Quality != nullptr ? Quality->GetInt() : 0, 0, 4);
	for (UMaterialInstanceDynamic* Paint : Paints)
	{
		Paint->SetScalarParameterValue(TEXT("Alcance"), static_cast<float>(Reach));
	}
	ReadLayers();
	UE_LOG(LogTemp, Log, TEXT("Lethes: hierba a los pies: %s, hasta %.0f m"), bReady ? TEXT("si") : TEXT("NO (capas del suelo)"), Reach / 100.0);
}

void ALethesTurf::ReadLayers()
{
	const FString Folder = FPaths::ProjectDir() / TEXT("Fuentes/Terreno");
	const TSharedPtr<FJsonObject> Bake = LethesFieldLand::ReadJson(Folder / TEXT("terreno.json"));
	const TSharedPtr<FJsonObject>* Grid = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!Bake.IsValid() || !Bake->TryGetObjectField(TEXT("rejilla"), Grid) || !Bake->TryGetArrayField(TEXT("capas"), Rows))
	{
		return;
	}
	Side = static_cast<int32>((*Grid)->GetNumberField(TEXT("celdas")));
	StepCm = (*Grid)->GetNumberField(TEXT("paso_m")) * 100.0;
	CornerCm = FVector2D((*Grid)->GetNumberField(TEXT("x0_m")) * 100.0, -(*Grid)->GetNumberField(TEXT("y_norte_m")) * 100.0);
	TMap<FString, FImage> Images;
	for (const TCHAR* Name : {TEXT("capas_a"), TEXT("capas_b")})
	{
		FImage Image;
		if (!FImageUtils::LoadImage(*(Folder / FString(Name) + TEXT(".png")), Image))
		{
			return;
		}
		Image.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::Linear);
		if (Image.SizeX != Side || Image.SizeY != Side)
		{
			return;
		}
		Images.Add(Name, MoveTemp(Image));
	}
	Shares.SetNumZeroed(Side * Side * Kinds);
	// What each layer grows, and how thick; the pebbles, on bare earth, are few.
	struct FGrows
	{
		const TCHAR* Layer;
		int32 Kind;
		double Share;
	};
	const FGrows Growing[] = {{TEXT("hierba"), 0, 1.0}, {TEXT("hojarasca"), 1, 1.0}, {TEXT("brezal"), 2, 1.0},
		{TEXT("roca"), 3, 0.5}, {TEXT("tierra_pisada"), 3, 0.14}, {TEXT("barro"), 3, 0.08}, {TEXT("tierra_pisada"), 0, 0.1}};
	for (int32 Cell = 0; Cell < Side * Side; ++Cell)
	{
		double All = 0.0;
		double Mine[Kinds] = {};
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TSharedPtr<FJsonObject>& Layer = Value->AsObject();
			const FColor Colour = Images[Layer->GetStringField(TEXT("textura"))].AsBGRA8()[Cell];
			const FString Channel = Layer->GetStringField(TEXT("canal"));
			const double Weight = FMath::Square((Channel == TEXT("R") ? Colour.R : Channel == TEXT("G") ? Colour.G : Channel == TEXT("B") ? Colour.B : Colour.A) / 255.0);
			All += Weight;
			const FString Label = Layer->GetStringField(TEXT("capa"));
			for (const FGrows& One : Growing)
			{
				Mine[One.Kind] += Label == One.Layer ? Weight * One.Share : 0.0;
			}
		}
		for (int32 Kind = 0; Kind < Kinds; ++Kind)
		{
			Shares[Cell * Kinds + Kind] = static_cast<uint8>(FMath::RoundToInt(255.0 * Mine[Kind] / FMath::Max(All, 1.0e-6)));
		}
	}
	bReady = true;
}

void ALethesTurf::SharesAt(double X, double Y, double (&Out)[Kinds]) const
{
	const int32 Column = FMath::FloorToInt32((X - CornerCm.X) / StepCm);
	const int32 Row = FMath::FloorToInt32((Y - CornerCm.Y) / StepCm);
	const bool bInside = Column >= 0 && Row >= 0 && Column < Side && Row < Side;
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		Out[Kind] = bInside ? Shares[(Row * Side + Column) * Kinds + Kind] / 255.0 : 0.0;
	}
}

void ALethesTurf::SetBare(const TArray<FVector>& InBare)
{
	if (InBare == Bare)
	{
		return;
	}
	Bare = InBare;
	Renew();
}

void ALethesTurf::SetBurnt(TFunction<double(double, double)> InBurnt, int32 InVersion)
{
	Burnt = MoveTemp(InBurnt);
	if (InVersion != BurntVersion)
	{
		BurntVersion = InVersion;
		Renew();
	}
}

void ALethesTurf::Renew()
{
	for (FSquare& Square : Squares)
	{
		FreeParts.Add(Square.Parts);
		Square.Parts = INDEX_NONE;
	}
	Squares.Reset(); // they come back in a second
}

int32 ALethesTurf::TakeParts()
{
	if (FreeParts.Num() > 0)
	{
		return FreeParts.Pop();
	}
	const int32 Parts = Pool.Num() / Kinds;
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		UInstancedStaticMeshComponent* One = NewObject<UInstancedStaticMeshComponent>(this);
		One->SetupAttachment(RootComponent);
		One->SetMobility(EComponentMobility::Movable);
		One->SetStaticMesh(Tufts[Kind]);
		One->SetMaterial(0, Paints[Kind]);
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCanEverAffectNavigation(false);
		One->SetCastShadow(false);
		One->bAffectDistanceFieldLighting = false;
		One->bReceivesDecals = true; // a print or the veil of a zone lies on it too
		One->SetNumCustomDataFloats(1); // its height, for the material to lay it down far away
		One->RegisterComponent();
		Pool.Add(One);
	}
	return Parts;
}

void ALethesTurf::Fill(FSquare& Square)
{
	using namespace LethesTurfRules;
	Square.Parts = TakeParts();
	Square.Lod = -1;
	const FVector2D Corner(Square.At.X * SquareCm, Square.At.Y * SquareCm);
	const double Step = SquareCm / GroundSteps;
	double Heights[GroundSteps + 1][GroundSteps + 1] = {};
	double Known = 0.0;
	for (int32 Row = 0; Row <= GroundSteps; ++Row)
	{
		for (int32 Column = 0; Column <= GroundSteps; ++Column)
		{
			Known = LethesGround::Z(GetWorld(), Corner.X + Column * Step, Corner.Y + Row * Step, Known, this);
			Heights[Row][Column] = Known;
		}
	}
	TArray<FVector> Near;
	for (const FVector& Spot : Bare)
	{
		if (FMath::Abs(Spot.X - Corner.X - SquareCm * 0.5) < SquareCm * 0.5 + Spot.Z && FMath::Abs(Spot.Y - Corner.Y - SquareCm * 0.5) < SquareCm * 0.5 + Spot.Z)
		{
			Near.Add(Spot);
		}
	}
	TArray<FTransform> Where[Kinds];
	TArray<float> Tall[Kinds];
	const int32 Rows = FMath::Max(FMath::RoundToInt32(FMath::Sqrt(static_cast<double>(TuftsPerM2)) * SquareCm / 100.0), 1);
	for (int32 Index = 0; Index < Rows * Rows; ++Index)
	{
		const auto Draw = [&Square, Index](int32 Salt) { return Own(Square.At.X, Square.At.Y, Index * 8 + Salt); };
		const double X = Corner.X + (Index % Rows + Draw(0)) * SquareCm / Rows;
		const double Y = Corner.Y + (Index / Rows + Draw(1)) * SquareCm / Rows;
		// The edge of a square of the bake (4 m) is not a line: each tuft reads a little aside, like the colour.
		double Share[Kinds];
		SharesAt(X + (Draw(2) - 0.5) * 420.0, Y + (Draw(3) - 0.5) * 420.0, Share);
		double Chance = Draw(4);
		int32 Kind = 0;
		while (Kind < Kinds && Chance >= Share[Kind])
		{
			Chance -= Share[Kind];
			++Kind;
		}
		if (Kind == Kinds || Near.ContainsByPredicate([X, Y](const FVector& Spot) { return FMath::Square(X - Spot.X) + FMath::Square(Y - Spot.Y) < FMath::Square(Spot.Z); }))
		{
			continue;
		}
		if (Kind < 3 && Burnt && Burnt(X, Y) > Draw(7) * 0.9)
		{
			continue;
		}
		const double Along = FMath::Clamp((X - Corner.X) / Step, 0.0, GroundSteps - 0.001);
		const double Down = FMath::Clamp((Y - Corner.Y) / Step, 0.0, GroundSteps - 0.001);
		const int32 Column = static_cast<int32>(Along);
		const int32 Row = static_cast<int32>(Down);
		const double U = Along - Column;
		const double V = Down - Row;
		const double Z = FMath::Lerp(FMath::Lerp(Heights[Row][Column], Heights[Row][Column + 1], U), FMath::Lerp(Heights[Row + 1][Column], Heights[Row + 1][Column + 1], U), V);
		const FVector Normal = FVector(Heights[Row][Column] - Heights[Row][Column + 1], Heights[Row][Column] - Heights[Row + 1][Column], Step).GetSafeNormal();
		// Taller and shorter in patches of some metres, not only tuft by tuft.
		const double Patch = 0.5 + 0.5 * FMath::Sin(X * 0.0061 + 1.7 * FMath::Sin(Y * 0.0043)) * FMath::Cos(Y * 0.0057);
		double Size = FMath::Lerp(0.6, 1.25, 0.6 * Patch + 0.4 * Draw(5));
		if (Kind == 0)
		{
			Size *= FMath::Lerp(TroddenShare, 1.0, FMath::SmoothStep(TroddenCm, TroddenEdgeCm, FMath::Sqrt(X * X + Y * Y)));
		}
		const FQuat Turn = FQuat::FindBetweenNormals(FVector::UpVector, Normal) * FQuat(FVector::UpVector, Draw(6) * 2.0 * UE_DOUBLE_PI);
		// The trodden grass is short, not sparse: the width of the tuft stays.
		const double Wide = Kind == 0 ? FMath::Max(Size, 0.85) : Size;
		Where[Kind].Emplace(Turn, FVector(X, Y, Z), FVector(Wide, Wide, Size));
		Tall[Kind].Add(static_cast<float>(HeightCm[Kind] * Size));
	}
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		UInstancedStaticMeshComponent* Part = Pool[Square.Parts * Kinds + Kind];
		Part->ClearInstances();
		if (Where[Kind].Num() > 0)
		{
			Part->AddInstances(Where[Kind], false, true);
			for (int32 Index = 0; Index < Tall[Kind].Num(); ++Index)
			{
				Part->SetCustomDataValue(Index, 0, Tall[Kind][Index], false);
			}
			Part->MarkRenderStateDirty();
		}
		Part->SetVisibility(Where[Kind].Num() > 0);
	}
}

void ALethesTurf::Attend(const FVector& Eyes, bool bWindy)
{
	using namespace LethesTurfRules;
	if (!bReady)
	{
		return;
	}
	const double Blowing = bWindy ? 1.0 : 0.3;
	if (Wind != Blowing)
	{
		Wind = Blowing;
		for (UMaterialInstanceDynamic* Paint : Paints)
		{
			Paint->SetScalarParameterValue(TEXT("Viento"), static_cast<float>(Wind));
		}
	}
	const double High = Eyes.Z - LethesGround::Z(GetWorld(), Eyes.X, Eyes.Y, Eyes.Z, this);
	const double Wanted = High > GoneCm ? 0.0 : Reach;
	const auto DistanceTo = [&Eyes](const FIntPoint& At)
	{
		const double X = FMath::Max(FMath::Abs((At.X + 0.5) * SquareCm - Eyes.X) - SquareCm * 0.5, 0.0);
		const double Y = FMath::Max(FMath::Abs((At.Y + 0.5) * SquareCm - Eyes.Y) - SquareCm * 0.5, 0.0);
		return FMath::Sqrt(X * X + Y * Y);
	};
	TSet<FIntPoint> Have;
	for (int32 Index = Squares.Num() - 1; Index >= 0; --Index)
	{
		FSquare& Square = Squares[Index];
		const double Distance = DistanceTo(Square.At);
		if (Distance > Wanted + SquareCm * 0.5 || Wanted <= 0.0)
		{
			for (int32 Kind = 0; Kind < Kinds; ++Kind)
			{
				Pool[Square.Parts * Kinds + Kind]->SetVisibility(false);
			}
			FreeParts.Add(Square.Parts);
			Squares.RemoveAtSwap(Index);
			continue;
		}
		Have.Add(Square.At);
		const int32 Lod = Distance < FineCm ? 1 : 2;
		if (Lod != Square.Lod)
		{
			Square.Lod = Lod;
			for (int32 Kind = 0; Kind < Kinds; ++Kind)
			{
				Pool[Square.Parts * Kinds + Kind]->SetForcedLodModel(Lod);
			}
		}
	}
	if (Wanted <= 0.0)
	{
		return;
	}
	// The nearest first, a few in each frame; all the near ones at once after a jump of the camera.
	TArray<TPair<double, FIntPoint>> Missing;
	const int32 Around = FMath::CeilToInt32(Wanted / SquareCm);
	const FIntPoint Middle(FMath::FloorToInt32(Eyes.X / SquareCm), FMath::FloorToInt32(Eyes.Y / SquareCm));
	for (int32 Row = -Around; Row <= Around; ++Row)
	{
		for (int32 Column = -Around; Column <= Around; ++Column)
		{
			const FIntPoint At = Middle + FIntPoint(Column, Row);
			const double Distance = DistanceTo(At);
			if (Distance < Wanted && !Have.Contains(At))
			{
				Missing.Emplace(Distance, At);
			}
		}
	}
	Missing.Sort([](const TPair<double, FIntPoint>& A, const TPair<double, FIntPoint>& B) { return A.Key < B.Key; });
	for (int32 Index = 0; Index < Missing.Num() && (Index < SquaresPerFrame || Missing[Index].Key < SquareCm * 0.5); ++Index)
	{
		FSquare& Square = Squares.AddDefaulted_GetRef();
		Square.At = Missing[Index].Value;
		Fill(Square);
	}
}
