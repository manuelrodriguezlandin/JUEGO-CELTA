// The person the player leads in Una vida (U4a): she walks where she is taken, stopped by the walls. See LethesPerson.h.
#include "LethesPerson.h"

#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include "LethesGround.h"

namespace LethesLedRules
{
	const FName Head(TEXT("head"));
	constexpr double EyesShare = 0.935;      // of her height
	constexpr double BodyRadiusCm = 20.0;    // the door of a hut is some 70 cm wide
	constexpr double FeetCm = 38.0;          // what is lower she steps over
	constexpr double StoopCm = 120.0;        // as low as she stoops: the door of a hut is 157 cm high
	constexpr double WallTopCm = 100.0;      // what does not come down to here (lintels, the rafters at the eaves) stops nobody
	constexpr double ScalpCm = 13.0;         // from her eyes to the top of her head
	constexpr double WallNormalZ = 0.6;      // flatter than this is ground, not a wall
	constexpr double SteepestRise = 1.2;     // 50 degrees
	constexpr double LowStepCm = 20.0;       // a step this low is never too steep
	constexpr double TaskAfterSeconds = 1.2;
	constexpr double TaskNearCm = 120.0;
	constexpr float FadeBackSeconds = 0.8f;
}

bool ALethesPerson::IsAtTask() const
{
	return GestureAnim != nullptr && Playing == GestureAnim;
}

FVector ALethesPerson::HeadAt() const
{
	return Mesh->GetSocketLocation(LethesLedRules::Head);
}

double ALethesPerson::EyesCm() const
{
	return Scale * MeshHeightCm * LethesLedRules::EyesShare;
}

double ALethesPerson::EyesUnder(const FVector2D& Off) const
{
	using namespace LethesLedRules;
	const double Full = EyesCm();
	const double Low = FMath::Min(StoopCm - ScalpCm, Full);
	const FVector Feet = GetActorLocation() + FVector(Off.X, Off.Y, 0.0);
	FCollisionObjectQueryParams Solid(ECC_WorldDynamic);
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesStoop), true, this);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Feet + FVector(0.0, 0.0, Low - 20.0), Feet + FVector(0.0, 0.0, Full), FQuat::Identity, Solid,
		FCollisionShape::MakeSphere(static_cast<float>(ScalpCm)), Params);
	double Eyes = Full;
	for (const FHitResult& Hit : Hits)
	{
		const UPrimitiveComponent* Piece = Hit.GetComponent();
		if (!Hit.bStartPenetrating && (Hit.GetActor() == nullptr || !Hit.GetActor()->IsHidden()) && (Piece == nullptr || Piece->IsVisible()))
		{
			Eyes = FMath::Min(Eyes, Hit.Location.Z - Feet.Z);
		}
	}
	return FMath::Max(Eyes, Low);
}

void ALethesPerson::SetLed(bool bInLed)
{
	if (bLed == bInLed)
	{
		return;
	}
	bLed = bInLed;
	StopFades();
	Route.Reset();
	RouteIndex = 0;
	SetHeadHidden(false);
	SetActorHiddenInGame(false);
	if (bLed && bHasDestination && FVector::Dist2D(GetActorLocation(), Destination) > 300.0)
	{
		PlaceOnGround(Destination);
	}
}

void ALethesPerson::SetHeadHidden(bool bHide)
{
	if (Mesh->IsBoneHiddenByName(LethesLedRules::Head) == bHide)
	{
		return;
	}
	if (bHide)
	{
		Mesh->HideBoneByName(LethesLedRules::Head, EPhysBodyOp::PBO_None);
	}
	else
	{
		Mesh->UnHideBoneByName(LethesLedRules::Head);
	}
	ShowPieces();
}

void ALethesPerson::JumpLed()
{
	// Another slot, another place: a blink, and she is there.
	PlaceOnGround(Destination);
	if (Facing.IsSet())
	{
		FacingYaw = Facing.GetValue();
		SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
	}
	++LedJumps;
	LedStill = 10.0; // she is at it already
	APlayerController* Player = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Player != nullptr && Player->PlayerCameraManager != nullptr)
	{
		Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, LethesLedRules::FadeBackSeconds, FLinearColor::Black, false, false);
	}
}

bool ALethesPerson::Blocked(const FVector& From, const FVector& To, FVector& OutNormal) const
{
	using namespace LethesLedRules;
	const double Top = FMath::Clamp(EyesCm(), FeetCm + 2.0 * BodyRadiusCm + 10.0, WallTopCm);
	const FCollisionShape Body = FCollisionShape::MakeCapsule(static_cast<float>(BodyRadiusCm), static_cast<float>((Top - FeetCm) * 0.5));
	const FVector Middle(0.0, 0.0, (Top + FeetCm) * 0.5);
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesLed), true, this);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, From + Middle, To + Middle, FQuat::Identity, Solid, Body, Params);
	const FVector Way = (To - From).GetSafeNormal2D();
	for (const FHitResult& Hit : Hits)
	{
		const AActor* Actor = Hit.GetActor();
		const UPrimitiveComponent* Piece = Hit.GetComponent();
		if ((Actor != nullptr && Actor->IsHidden()) || (Piece != nullptr && (Piece->bHiddenInGame || !Piece->IsVisible())))
		{
			continue; // the preview huts of the editor and the pieces not given yet
		}
		const FVector Flat(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.0);
		if (Hit.ImpactNormal.Z > WallNormalZ || Flat.IsNearlyZero() || (Flat | Way) >= 0.0)
		{
			continue; // the ground, or a wall she is leaving (also when she was put against one)
		}
		OutNormal = Flat.GetSafeNormal();
		return true;
	}
	return false;
}

void ALethesPerson::StepLed(const FVector2D& Step, float BodyYaw, float Rate, bool bRun, float DeltaSeconds)
{
	using namespace LethesLedRules;
	FacingYaw = FMath::FixedTurn(FacingYaw, BodyYaw, 420.0f * DeltaSeconds);
	SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
	const FVector Before = GetActorLocation();
	FVector Left(Step.X, Step.Y, 0.0);
	// Along the wall when there is one; into a corner, nowhere.
	for (int32 Try = 0; Try < 2 && !Left.IsNearlyZero(0.01); ++Try)
	{
		FVector Wall;
		if (!Blocked(Before, Before + Left, Wall))
		{
			break;
		}
		Left -= Wall * (Left | Wall);
		if (Try == 1 || Blocked(Before, Before + Left, Wall))
		{
			Left = FVector::ZeroVector;
		}
	}
	if (!Left.IsNearlyZero(0.01))
	{
		PlaceOnGround(Before + Left);
		const double Rise = GetActorLocation().Z - Before.Z;
		if (Rise > LowStepCm && Rise > SteepestRise * Left.Size2D())
		{
			SetActorLocation(Before);
			Left = FVector::ZeroVector;
		}
	}
	const double Speed = DeltaSeconds > 0.0f ? Left.Size2D() / DeltaSeconds : 0.0;
	LedStill = Speed < 5.0 ? LedStill + DeltaSeconds : 0.0;
	if (Speed < 5.0)
	{
		// Back at her task once still on her spot; elsewhere she only stands.
		const bool bTask = GestureAnim != nullptr && LedStill > TaskAfterSeconds && FVector::Dist2D(GetActorLocation(), Destination) < TaskNearCm;
		Play(bTask ? GestureAnim.Get() : IdleAnim.Get(), 1.0f);
		return;
	}
	UAnimSequence* Moving = bRun && RunAnim != nullptr ? RunAnim.Get() : WalkAnim.Get();
	const double Pace = bRun && RunAnim != nullptr ? RunAnimCmPerSecond : WalkAnimCmPerSecond;
	Play(Moving, static_cast<float>(Speed / (Pace * Scale)) * Rate);
}

FVector ALethesPerson::PlaceBeside(double Yaw, double DistanceCm) const
{
	const FVector From = GetActorLocation();
	for (const double Turn : {0.0, 30.0, -30.0, 60.0, -60.0, 100.0, -100.0, 140.0, -140.0, 180.0})
	{
		const FVector To = From + FRotator(0.0, Yaw + Turn, 0.0).Vector() * DistanceCm;
		FVector Wall;
		if (!Blocked(From, To, Wall))
		{
			return To;
		}
	}
	return From + FRotator(0.0, Yaw, 0.0).Vector() * DistanceCm * 0.5;
}
