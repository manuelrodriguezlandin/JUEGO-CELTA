// The camera in the person led in Una vida (U4a, demo-unreal.md 15.1; P46, P48, P52, P53): her own eyes by default, over
// her shoulder with V. WASD walks her, Shift runs, the mouse looks. See LethesCameraPawn.h.
#include "LethesCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#include "LethesPerson.h"

namespace LethesBodyView
{
	constexpr float GestorFov = 90.0f;
	constexpr double EyesAheadCm = 11.0;     // before the neck, or looking down would show its stump
	constexpr double EyesOverHeadBoneCm = 7.0;
	constexpr double TaskPitchDeg = -55.0;   // to her hands
	constexpr double EyesNearPlaneCm = 4.0;  // her own hands and chest are nearer than the 10 cm of the engine
	constexpr double ShoulderSideCm = 38.0;
	constexpr double ShoulderProbeCm = 14.0;
	constexpr double ShoulderNearCm = 65.0;  // nearer than this the view would be inside her own back
	constexpr double ShoulderAgainCm = 85.0;
	constexpr double LookReachCm = 900.0;    // how far a face is known at a glance
	constexpr double LookRadiusCm = 38.0;
	constexpr double LookSeconds = 0.25;     // "al mirar un momento" (P53)
	constexpr double StrideCm = 70.0;
	constexpr double SmoothZPerSecond = 12.0;

	// How far a view of the size of the probe gets behind her before something seen stops it.
	double Room(const UWorld* World, const FVector& From, const FVector& To, const AActor* Ignore)
	{
		FCollisionObjectQueryParams Solid(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesShoulder), true, Ignore);
		TArray<FHitResult> Hits;
		World->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, Solid, FCollisionShape::MakeSphere(ShoulderProbeCm), Params);
		double Far = FVector::Dist(From, To);
		for (const FHitResult& Hit : Hits)
		{
			const UPrimitiveComponent* Piece = Hit.GetComponent();
			if ((Hit.GetActor() == nullptr || !Hit.GetActor()->IsHidden()) && (Piece == nullptr || Piece->IsVisible()))
			{
				Far = FMath::Min(Far, static_cast<double>(Hit.Distance));
			}
		}
		return Far;
	}

	double Clearance(const UWorld* World, const FVector& From, const FVector& Way, double Far, const AActor* Ignore)
	{
		FCollisionObjectQueryParams Solid(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesBodyClear), true, Ignore);
		TArray<FHitResult> Hits;
		World->LineTraceMultiByObjectType(Hits, From, From + Way * Far, Solid, Params);
		for (const FHitResult& Hit : Hits)
		{
			const UPrimitiveComponent* Piece = Hit.GetComponent();
			if ((Hit.GetActor() == nullptr || !Hit.GetActor()->IsHidden()) && (Piece == nullptr || Piece->IsVisible()))
			{
				return Hit.Distance;
			}
		}
		return Far;
	}
}

ALethesPerson* ALethesCameraPawn::Led() const
{
	ALethesPerson* Her = Cast<ALethesPerson>(Embodied.Get());
	return IsValid(Her) ? Her : nullptr;
}

void ALethesCameraPawn::Embody(int32 PersonId)
{
	if (PersonId == EmbodiedId && (PersonId == 0 || Led() != nullptr))
	{
		return;
	}
	if (ALethesPerson* Before = Led())
	{
		Before->SetLed(false);
	}
	FollowPerson(0);
	bTestView = false;
	Embodied = PersonId != 0 ? FindPerson(PersonId) : nullptr;
	EmbodiedId = Embodied != nullptr ? PersonId : 0;
	LookedAtId = 0;
	LookingAt = 0;
	if (ALethesPerson* Her = Led())
	{
		Her->SetLed(true);
		SeenLedJumps = Her->GetLedJumps();
		FaceSomething();
		StartBlend(FlightSeconds);
	}
	else
	{
		// Up again, over where she was.
		Camera->SetFieldOfView(LethesBodyView::GestorFov);
		LookFrom(FVector(PlanCm.X, PlanCm.Y, GroundUnder(PlanCm.X, PlanCm.Y)), 3000.0, -40.0);
	}
	ApplyCursor();
	UE_LOG(LogTemp, Log, TEXT("Lethes: primera persona %s"), EmbodiedId != 0 ? *FString::Printf(TEXT("en %d"), EmbodiedId) : TEXT("suelta"));
}

void ALethesCameraPawn::ToggleShoulder()
{
	if (Led() != nullptr)
	{
		bShoulder = !bShoulder;
		StartBlend(0.35);
	}
}

void ALethesCameraPawn::SetCursorFree(bool bFree)
{
	if (bCursorFree != bFree)
	{
		bCursorFree = bFree;
		ApplyCursor();
	}
}

void ALethesCameraPawn::ApplyCursor()
{
	APlayerController* Player = Cast<APlayerController>(Controller);
	if (Player == nullptr)
	{
		return;
	}
	const bool bLook = EmbodiedId != 0 && !bCursorFree;
	Player->bShowMouseCursor = !bLook;
	if (bLook)
	{
		Player->SetInputMode(FInputModeGameOnly());
		return;
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Player->SetInputMode(Mode);
}

void ALethesCameraPawn::StartBlend(double Seconds)
{
	BlendFrom = GetActorTransform();
	BlendFromFov = Camera->FieldOfView;
	BlendSeconds = Seconds;
	BlendLeft = Seconds;
}

void ALethesCameraPawn::FaceSomething()
{
	// On a new spot she looks at whoever is with her, or else to the open side; never at a wall.
	const ALethesPerson* Her = Led();
	if (Her == nullptr)
	{
		return;
	}
	const FVector Eyes = Her->GetActorLocation() + FVector(0.0, 0.0, Her->EyesCm());
	PitchDeg = -6.0;
	double Best = 1200.0;
	bool bFound = false;
	for (TActorIterator<ALethesPerson> It(GetWorld()); It; ++It)
	{
		const FVector To = It->HeadAt() - Eyes;
		const double Distance = To.Size();
		if (*It == Her || It->IsHidden() || Distance < 40.0 || Distance >= Best ||
			LethesBodyView::Clearance(GetWorld(), Eyes, To / Distance, Distance, Her) < Distance - 20.0)
		{
			continue;
		}
		Best = Distance;
		bFound = true;
		YawDeg = To.Rotation().Yaw;
	}
	if (bFound)
	{
		return;
	}
	const double Facing = Her->GetActorRotation().Yaw;
	if (Her->HasTask())
	{
		YawDeg = Facing; // to what her hands do
		PitchDeg = LethesBodyView::TaskPitchDeg;
		return;
	}
	double Widest = -1.0;
	for (int32 Turn = 0; Turn < 12; ++Turn)
	{
		const double Yaw = Facing + Turn * 30.0;
		// A little better the way she already faces (the fire, her work).
		const double Clear = LethesBodyView::Clearance(GetWorld(), Eyes, FRotator(0.0, Yaw, 0.0).Vector(), 1500.0, Her) + (Turn == 0 ? 300.0 : 0.0);
		if (Clear > Widest)
		{
			Widest = Clear;
			YawDeg = Yaw;
		}
	}
}

void ALethesCameraPawn::LookTo(int32 PersonId)
{
	TurningTo = PersonId != 0 && PersonId != EmbodiedId ? FindPerson(PersonId) : nullptr;
}

void ALethesCameraPawn::TurnView(double DeltaYaw, double DeltaPitch)
{
	YawDeg = FRotator::NormalizeAxis(YawDeg + DeltaYaw);
	PitchDeg = FMath::Clamp(PitchDeg + DeltaPitch, bShoulder ? -65.0 : -80.0, bShoulder ? 35.0 : 75.0);
}

void ALethesCameraPawn::TickBody(float DeltaSeconds)
{
	using namespace LethesBodyView;
	ALethesPerson* Her = Led();
	if (Her == nullptr)
	{
		Embody(0);
		return;
	}
	const APlayerController* Player = Cast<APlayerController>(Controller);
	if (Her->GetLedJumps() != SeenLedJumps)
	{
		SeenLedJumps = Her->GetLedJumps();
		FaceSomething(); // and then to whoever comes to talk there (TurningTo)
		BlendLeft = 0.0;
		bHasEyesZ = false;
		TaskShare = 0.0;
	}
	FVector2D Input(FMath::Clamp(MoveInput.X, -1.0, 1.0), FMath::Clamp(MoveInput.Y, -1.0, 1.0));
	MoveInput = FVector2D::ZeroVector;
	TurnInput = 0.0f; // Q and E are the wheel and to talk
	if (Player != nullptr && !bCursorFree)
	{
		double MouseX = 0.0;
		double MouseY = 0.0;
		Player->GetInputMouseDelta(MouseX, MouseY);
		TurnView(MouseX * LookDegPerUnit, MouseY * LookDegPerUnit);
		if (!FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY) || !Input.IsNearlyZero())
		{
			TurningTo = nullptr;
		}
		// The flight down can be skipped (P48).
		if (BlendLeft > 0.4 && (Player->WasInputKeyJustPressed(EKeys::SpaceBar) || Player->WasInputKeyJustPressed(EKeys::LeftMouseButton) || !Input.IsNearlyZero()))
		{
			BlendLeft = 0.4;
			BlendSeconds = 0.4;
			BlendFrom = GetActorTransform();
		}
	}
	if (bCursorFree || BlendLeft > 0.4)
	{
		Input = FVector2D::ZeroVector;
	}

	if (const ALethesPerson* Other = Cast<ALethesPerson>(TurningTo.Get()); IsValid(Other))
	{
		const FRotator Wanted = (Other->HeadAt() + FVector(0.0, 0.0, EyesOverHeadBoneCm) - GetActorLocation()).Rotation();
		const FRotator Now = FMath::RInterpTo(FRotator(PitchDeg, YawDeg, 0.0), Wanted, DeltaSeconds, 5.0f);
		TurnView(FRotator::NormalizeAxis(Now.Yaw - YawDeg), Now.Pitch - PitchDeg);
		if (FMath::Abs(FRotator::NormalizeAxis(Wanted.Yaw - YawDeg)) + FMath::Abs(Wanted.Pitch - PitchDeg) < 1.0)
		{
			TurningTo = nullptr;
		}
	}

	// Her step: the way of the keys seen from the camera; backwards slower and never running.
	const bool bMoves = !Input.IsNearlyZero();
	const bool bBack = Input.Y < -0.1;
	const bool bRun = bFast && bMoves && !bBack;
	const double Turn = bMoves ? FMath::RadiansToDegrees(FMath::Atan2(Input.X, Input.Y)) : 0.0; // 0 ahead, 90 to the right
	const FVector Way = FRotator(0.0, YawDeg + Turn, 0.0).Vector();
	const double Speed = !bMoves ? 0.0 : (bRun ? RunCmPerSecond : bBack && !bOverShoulder ? BackCmPerSecond : WalkCmPerSecond) * FMath::Min(Input.Size(), 1.0);
	float BodyYaw = Her->GetActorRotation().Yaw;
	float Rate = 1.0f;
	if (bOverShoulder)
	{
		BodyYaw = bMoves ? static_cast<float>(YawDeg + Turn) : BodyYaw; // seen from behind she turns to where she goes
	}
	else if (bMoves)
	{
		// From her eyes the body stays under them: turned half way to the side, and stepping back without turning.
		const double Side = bBack ? FRotator::NormalizeAxis(Turn + 180.0) : Turn;
		BodyYaw = static_cast<float>(YawDeg + Side * 0.5);
		Rate = bBack ? -1.0f : 1.0f;
	}
	else if (!Her->IsAtTask() && FMath::Abs(FRotator::NormalizeAxis(YawDeg - BodyYaw)) > 50.0)
	{
		BodyYaw = static_cast<float>(YawDeg);
	}
	const FVector Before = Her->GetActorLocation();
	Her->StepLed(FVector2D(Way.X, Way.Y) * Speed * DeltaSeconds, BodyYaw, Rate, bRun, DeltaSeconds);
	const FVector Feet = Her->GetActorLocation();
	const double Walked = FVector::Dist2D(Before, Feet);
	LedCm += Walked;

	// The view: her eyes, their height smoothed over the ground, with a light sway of the step (Sway 0 takes it away).
	const FVector2D Coming = bMoves ? FVector2D(Way.X, Way.Y) * 45.0 : FVector2D::ZeroVector;
	const double Stooped = FMath::Min(Her->EyesUnder(FVector2D::ZeroVector), Her->EyesUnder(Coming));
	EyesOver = bHasEyesZ ? FMath::FInterpTo(EyesOver, Stooped, DeltaSeconds, 9.0) : Stooped;
	EyesZ = bHasEyesZ ? FMath::FInterpTo(EyesZ, Feet.Z, DeltaSeconds, SmoothZPerSecond) : Feet.Z;
	bHasEyesZ = true;
	const double Moving = DeltaSeconds > 0.0f ? FMath::Clamp(Walked / DeltaSeconds / WalkCmPerSecond, 0.0, 1.5) : 0.0;
	SwayShare = FMath::FInterpTo(SwayShare, Moving, DeltaSeconds, 6.0);
	const double Sway = FMath::Sin(LedCm / StrideCm * 2.0 * UE_DOUBLE_PI) * SwayCm * SwayShare;
	const FVector Neck(Feet.X, Feet.Y, EyesZ + EyesOver);
	const FRotator Look(PitchDeg, YawDeg, 0.0);
	const FVector Flat = FRotator(0.0, YawDeg, 0.0).Vector();
	// At her task her eyes go with her head: down to the quern, over the hoe.
	FVector Behind = Neck;
	bool bOver = false;
	if (bShoulder)
	{
		// Over the shoulder with more room; with a wall at her back, through her eyes until there is some.
		const FVector Side = FVector(-Flat.Y, Flat.X, 0.0) * ShoulderSideCm;
		double Most = -1.0;
		for (const double Hand : {bLeftShoulder ? -1.0 : 1.0, bLeftShoulder ? 1.0 : -1.0})
		{
			const FVector Back = Neck + Side * Hand - Look.Vector() * ShoulderBackCm;
			const double Far = Room(GetWorld(), Neck, Back, Her);
			if (Far > Most + 30.0) // the shoulder it is on, unless the other one is clearly better
			{
				Most = Far;
				Behind = Neck + (Back - Neck).GetSafeNormal() * Far;
				bLeftShoulder = Hand < 0.0;
			}
		}
		bOver = Most >= (bOverShoulder ? ShoulderNearCm : ShoulderAgainCm);
		if (bOver != bOverShoulder && BlendLeft <= 0.0)
		{
			StartBlend(0.3);
		}
	}
	bOverShoulder = bOver;
	const bool bTask = Her->IsAtTask() && !bOver;
	TaskShare = FMath::FInterpTo(TaskShare, bTask ? 1.0 : 0.0, DeltaSeconds, 4.0);
	const FVector HeadNow = Her->HeadAt() + FVector(0.0, 0.0, EyesOverHeadBoneCm);
	TaskEyes = TaskShare < 0.02 ? HeadNow : FMath::VInterpTo(TaskEyes, HeadNow, DeltaSeconds, 5.0f);
	FVector Where = FMath::Lerp(Neck, TaskEyes, TaskShare) + Flat * EyesAheadCm + FVector(0.0, 0.0, Sway);
	if (bOver)
	{
		Where = Behind;
	}
	FQuat Turned = Look.Quaternion();
	float Fov = bOver ? GestorFov : EyesFov;
	if (BlendLeft > 0.0)
	{
		BlendLeft = FMath::Max(BlendLeft - DeltaSeconds, 0.0);
		const double Share = FMath::SmoothStep(0.0, 1.0, 1.0 - BlendLeft / FMath::Max(BlendSeconds, 0.01));
		Where = FMath::Lerp(BlendFrom.GetLocation(), Where, Share);
		Turned = FQuat::Slerp(BlendFrom.GetRotation(), Turned, Share);
		Fov = FMath::Lerp(BlendFromFov, Fov, static_cast<float>(Share));
	}
	bInHerEyes = !bOver && BlendLeft < 0.12;
	Her->SetHeadHidden(bInHerEyes);
	Camera->SetFieldOfView(Fov);
	SetActorLocationAndRotation(Where, Turned);
	PlanCm = FVector2D(Feet.X, Feet.Y);
	LookFor(*Her, bOver ? Neck : Where, Look.Vector(), DeltaSeconds);
}

void ALethesCameraPawn::LookFor(const ALethesPerson& Her, const FVector& Eyes, const FVector& Way, float DeltaSeconds)
{
	using namespace LethesBodyView;
	int32 Seen = 0;
	double Nearest = LookReachCm;
	for (TActorIterator<ALethesPerson> It(GetWorld()); It; ++It)
	{
		if (*It == &Her || It->IsHidden() || FVector::Dist(It->GetActorLocation(), Eyes) > LookReachCm + 200.0)
		{
			continue;
		}
		const FVector Feet = It->GetActorLocation();
		FVector OnSight;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Eyes, Eyes + Way * LookReachCm, Feet + FVector(0.0, 0.0, 30.0), It->HeadAt() + FVector(0.0, 0.0, EyesOverHeadBoneCm), OnSight, OnBody);
		const double Distance = FVector::Dist(Eyes, OnBody);
		if (FVector::Dist(OnSight, OnBody) > LookRadiusCm || Distance >= Nearest ||
			Clearance(GetWorld(), Eyes, (OnBody - Eyes).GetSafeNormal(), Distance, &Her) < Distance - 25.0)
		{
			continue;
		}
		Nearest = Distance;
		Seen = It->GetPersonId();
	}
	LookingSeconds = Seen == LookingAt ? LookingSeconds + DeltaSeconds : 0.0;
	LookingAt = Seen;
	LookedAtId = Seen != 0 && (Seen == LookedAtId || LookingSeconds >= LookSeconds) ? Seen : 0;
}

void ALethesCameraPawn::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	if (EmbodiedId != 0 && bInHerEyes && !bTestView)
	{
		OutResult.PerspectiveNearClipPlane = LethesBodyView::EyesNearPlaneCm;
	}
}
