// The smoke of the hearths. See LethesSmoke.h.
#include "LethesSmoke.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace LethesSmokeRules
{
	constexpr int32 PuffsEach = 14;
	constexpr double LifeSeconds = 24.0;
	constexpr double RiseCmPerSecond = 62.0;
	constexpr double CalmCmPerSecond = 28.0;
	constexpr double WindyCmPerSecond = 190.0;
	constexpr double FirstCm = 110.0;   // across, at the thatch
	constexpr double LastCm = 620.0;
	constexpr double Thickest = 0.34;   // opacity of a card
	constexpr double CardCm = 100.0;    // the engine's plane
	const FVector WindWay(0.82, -0.57, 0.0); // from the south west (X east, Y south)

	// A number from 0 to 1 of its own for each puff of each turn.
	double Own(int32 A, int32 B, int32 C)
	{
		return static_cast<double>(HashCombineFast(HashCombineFast(::GetTypeHash(A * 7919 + 13), ::GetTypeHash(B * 104729 + 7)), ::GetTypeHash(C)) % 10007u) / 10007.0;
	}
}

ALethesSmoke::ALethesSmoke()
{
	PrimaryActorTick.bCanEverTick = false;
	Cards = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Cards"));
	RootComponent = Cards;
	Cards->SetMobility(EComponentMobility::Movable);
	Cards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cards->SetCanEverAffectNavigation(false);
	Cards->SetCastShadow(false);
	Cards->bAffectDistanceFieldLighting = false;
	Cards->SetNumCustomDataFloats(2); // opacity, seed
}

void ALethesSmoke::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cielo/M_Lethes_Humo.M_Lethes_Humo"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Material == nullptr || Plane == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Cielo/M_Lethes_Humo (tools/unreal/cabanas.ps1 -Solo Cielo, docs/tareas-pc.md 3.35)"));
		return;
	}
	Cards->SetStaticMesh(Plane);
	Paint = UMaterialInstanceDynamic::Create(Material, this);
	Cards->SetMaterial(0, Paint);
}

void ALethesSmoke::Drift(const FVector& Eyes, double Fire, bool bWindy, const FLinearColor& Light, float DeltaSeconds)
{
	using namespace LethesSmokeRules;
	if (Paint == nullptr)
	{
		return;
	}
	Age += DeltaSeconds;
	Lit = Lit < 0.0 ? Fire : FMath::FInterpTo(Lit, Fire, static_cast<double>(DeltaSeconds), 0.4);
	WindCmPerSecond = FMath::FInterpTo(WindCmPerSecond, bWindy ? WindyCmPerSecond : CalmCmPerSecond, static_cast<double>(DeltaSeconds), 0.3);
	Paint->SetVectorParameterValue(TEXT("Color"), Light);

	const int32 Wanted = Hearths.Num() * PuffsEach;
	if (Cards->GetInstanceCount() != Wanted)
	{
		Cards->ClearInstances();
		TArray<FTransform> None;
		None.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Wanted);
		Cards->AddInstances(None, false, true);
	}
	if (Wanted == 0)
	{
		return;
	}
	// The far ones first: the cards of one component are painted in their order.
	TArray<int32> Order;
	for (int32 Index = 0; Index < Hearths.Num(); ++Index)
	{
		Order.Add(Index);
	}
	Order.Sort([this, &Eyes](int32 A, int32 B) { return FVector::DistSquared(Hearths[A].Top, Eyes) > FVector::DistSquared(Hearths[B].Top, Eyes); });
	TArray<FTransform> Where;
	Where.Reserve(Wanted);
	int32 Card = 0;
	for (const int32 House : Order)
	{
		const FHearth& Hearth = Hearths[House];
		for (int32 Puff = 0; Puff < PuffsEach; ++Puff)
		{
			const double Turns = Age / (LifeSeconds * Hearth.LifeTimes) + (Puff + 0.6 * Own(House, Puff, 0)) / PuffsEach;
			const int32 Turn = static_cast<int32>(FMath::Fmod(FMath::FloorToDouble(Turns), 4096.0));
			const double Share = Turns - FMath::FloorToDouble(Turns);
			const double Seconds = Share * LifeSeconds;
			const double Way = Own(House, Puff, Turn + 1) * 2.0 * UE_DOUBLE_PI;
			const double Slow = 1.0 - FMath::Exp(-Seconds * 0.11); // it cools and rises less and less
			FVector At = Hearth.Top + FVector(FMath::Cos(Way), FMath::Sin(Way), 0.0) * Hearth.RingCm * Own(House, Puff, Turn + 2);
			At.Z += -55.0 * Own(House, Puff, Turn + 3) + Hearth.Rise * RiseCmPerSecond / 0.11 * Slow * (0.8 + 0.4 * Own(House, Puff, Turn + 4));
			// The air moves more the higher it is, and in gusts.
			const double Gust = 1.0 + 0.25 * FMath::Sin(Age * 0.21 + House * 1.7);
			At += WindWay * Hearth.Lean * WindCmPerSecond * Gust * Seconds * FMath::Lerp(0.35, 1.0, Share);
			At += FVector(FMath::Sin(Seconds * 0.5 + Way), FMath::Cos(Seconds * 0.43 + Way), 0.0) * 22.0 * Hearth.Size * Share;
			const double Size = Hearth.Size * FMath::Lerp(FirstCm, LastCm, FMath::Pow(Share, 0.8)) * (0.8 + 0.4 * Own(House, Puff, Turn + 5));
			const FVector ToEyes = (Eyes - At).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			const FQuat Facing = FQuat(ToEyes, Way + Seconds * 0.04) * FQuat::FindBetweenNormals(FVector::UpVector, ToEyes);
			Where.Emplace(Facing, At, FVector(Size / CardCm));
			// In a moment, and then thinner as it spreads; from inside a card nothing is seen.
			const double Near = FMath::SmoothStep(150.0 * Hearth.Size, 600.0 * Hearth.Size, FVector::Dist(Eyes, At));
			const double Opacity = Thickest * Hearth.Flow * Lit * FMath::SmoothStep(0.0, 0.1, Share) * FMath::Pow(1.0 - Share, 1.5) * Near;
			Cards->SetCustomDataValue(Card, 0, static_cast<float>(Opacity), false);
			Cards->SetCustomDataValue(Card, 1, static_cast<float>(Own(House, Puff, Turn + 6)), false);
			++Card;
		}
	}
	Cards->BatchUpdateInstancesTransforms(0, Where, true, true, true);
}
