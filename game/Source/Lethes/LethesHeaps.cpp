// The stores of the castro. See LethesHeaps.h.
#include "LethesHeaps.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/Paths.h"

#include "GalSimTypes.h"
#include "LethesFields.h"
#include "LethesGround.h"
#include "LethesPlaces.h"

namespace LethesHeapRules
{
	constexpr int32 MaxPieces = 6;           // of one heap
	constexpr double FromWallCm = 150.0;     // the woodpile, against the back of the hut and under its eaves
	constexpr double YardStepCm = 320.0;     // between the pieces of the stone
	constexpr double YardEdgeCm = 400.0;     // from the edge of the croa
}

ALethesHeaps::ALethesHeaps()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

bool ALethesHeaps::Load(const TCHAR* Material, TArray<FStep>& Out) const
{
	static const TSharedPtr<FJsonObject> Root = LethesFieldLand::ReadJson(FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Montones"), TEXT("manifiesto.json")));
	const TSharedPtr<FJsonObject>* Steps = nullptr;
	const TSharedPtr<FJsonObject>* One = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Root.IsValid() || !Root->TryGetObjectField(TEXT("escalones"), Steps) || !(*Steps)->TryGetObjectField(Material, One) ||
		!(*One)->TryGetArrayField(TEXT("piezas"), List) || List == nullptr)
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& Value : *List)
	{
		const TSharedPtr<FJsonObject> Record = Value.IsValid() ? Value->AsObject() : TSharedPtr<FJsonObject>();
		FStep Step;
		if (Record.IsValid() && Record->TryGetStringField(TEXT("pieza"), Step.Piece) && Record->TryGetNumberField(TEXT("desde"), Step.From) &&
			Record->TryGetNumberField(TEXT("cargas"), Step.Loads) && Step.Loads > 0.0)
		{
			Out.Add(Step);
		}
	}
	Out.Sort([](const FStep& A, const FStep& B) { return A.From < B.From; });
	return Out.Num() > 0;
}

TArray<FString> ALethesHeaps::PiecesFor(const TArray<FStep>& Steps, double Loads) const
{
	TArray<FString> Out;
	while (Steps.Num() > 0 && Out.Num() < LethesHeapRules::MaxPieces && Loads >= Steps[0].From)
	{
		int32 Best = 0;
		for (int32 Index = 1; Index < Steps.Num(); ++Index)
		{
			Best = Loads >= Steps[Index].From ? Index : Best;
		}
		Out.Add(Steps[Best].Piece);
		Loads -= Steps[Best].Loads;
	}
	return Out;
}

void ALethesHeaps::Put(int32& Next, const FString& Piece, const FTransform& Where, bool bStone)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Montones/%s.%s"), *Piece, *Piece), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Mesh == nullptr)
	{
		static bool bTold = false;
		if (!bTold)
		{
			bTold = true;
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Montones/%s (tools/unreal/cabanas.ps1 -Solo Montones, docs/tareas-pc.md 3.24)"), *Piece);
		}
		return;
	}
	if (!Pieces.IsValidIndex(Next))
	{
		UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(this);
		Made->SetupAttachment(RootComponent);
		Made->SetMobility(EComponentMobility::Movable);
		// Never ground for the traces; people walk round what they see through the paths, not through these.
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->SetCanEverAffectNavigation(false);
		Made->RegisterComponent();
		Pieces.Add(Made);
	}
	UStaticMeshComponent* Component = Pieces[Next++];
	Component->SetStaticMesh(Mesh);
	Component->SetVisibility(true);
	const FVector At = Where.GetLocation();
	Component->SetWorldLocationAndRotation(FVector(At.X, At.Y, LethesGround::Z(GetWorld(), At.X, At.Y, At.Z, this)), Where.GetRotation());
	Heaps.Add({Component->GetComponentLocation(), bStone});
}

void ALethesHeaps::Sync(bool bValid, double WoodLoads, double StoneLoads, const TArray<TPair<FTransform, double>>& Homes, const FLethesPlaces& Places)
{
	using namespace LethesHeapRules;
	if (!bTried)
	{
		bTried = true;
		Load(TEXT("lena"), Wood);
		Load(TEXT("piedra"), Stone);
		// The yard: the point of the croa farthest from every plot and not on its edge.
		double Best = -1.0;
		if (const FLethesArea* Croa = Places.Place(FName(TEXT("croa"))))
		{
			Yard = Croa->WorkPointCm;
			LethesFieldLand::Cells(Croa->PolygonCm, FVector2D::ZeroVector, [this, &Best, Croa, &Places](int32 Column, int32 Row)
			{
				const FVector2D At((Column + 0.5) * LethesFieldLand::CellCm, (Row + 0.5) * LethesFieldLand::CellCm);
				double Free = 1.0e9;
				for (const FLethesPlot& Plot : Places.Plots())
				{
					Free = FMath::Min(Free, FVector2D::Distance(At, FVector2D(Plot.PointCm.X, Plot.PointCm.Y)) - Plot.DiameterCm * 0.5);
				}
				for (const FVector2D& Side : {FVector2D(YardEdgeCm, 0.0), FVector2D(-YardEdgeCm, 0.0), FVector2D(0.0, YardEdgeCm), FVector2D(0.0, -YardEdgeCm)})
				{
					Free = FLethesPlaces::Inside(Croa->PolygonCm, At + Side) ? Free : -1.0;
				}
				if (Free > Best)
				{
					Best = Free;
					Yard = FVector(At.X, At.Y, Croa->WorkPointCm.Z);
				}
			});
		}
		UE_LOG(LogTemp, Log, TEXT("Lethes: montones, %d escalones de lena y %d de piedra; la piedra a %.0f, %.0f m, a %.1f m del solar mas cercano"), Wood.Num(),
			Stone.Num(), Yard.X / 100.0, -Yard.Y / 100.0, Best / 100.0);
	}
	int32 Next = 0;
	Heaps.Reset();
	if (bValid)
	{
		// The wood: an equal part behind each hut with people; until there is one, all of it beside the stone.
		const double Loads = WoodLoads;
		for (const TPair<FTransform, double>& Home : Homes)
		{
			const TArray<FString> Names = PiecesFor(Wood, Loads / Homes.Num());
			for (int32 Index = 0; Index < Names.Num(); ++Index)
			{
				// One behind the other along the wall, away from the door (yaw 0 of the hut is its door).
				const double Turn = 180.0 + (Index % 2 == 0 ? 1.0 : -1.0) * 38.0 * ((Index + 1) / 2);
				const FVector Out = Home.Key.GetRotation().RotateVector(FRotator(0.0, Turn, 0.0).Vector());
				Put(Next, Names[Index], FTransform(FRotator(0.0, Out.Rotation().Yaw + 90.0, 0.0), Home.Key.GetLocation() + Out * (Home.Value + FromWallCm)));
			}
		}
		const auto InYard = [this, &Next](const TArray<FString>& Names, double Side, bool bStone)
		{
			for (int32 Index = 0; Index < Names.Num(); ++Index)
			{
				Put(Next, Names[Index], FTransform(FRotator(0.0, 25.0 * Index, 0.0), Yard + FVector(YardStepCm * (Index % 3 - 1), Side + YardStepCm * (Index / 3), 0.0)), bStone);
			}
		};
		InYard(PiecesFor(Stone, StoneLoads), 0.0, true);
		if (Homes.Num() == 0)
		{
			InYard(PiecesFor(Wood, Loads), -YardStepCm, false);
		}
	}
	for (int32 Index = Next; Index < Pieces.Num(); ++Index)
	{
		Pieces[Index]->SetVisibility(false);
	}
}
