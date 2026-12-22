// A living person of the castro. See LethesPerson.h.
#include "LethesPerson.h"

#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#include "LethesGround.h"
#include "LethesPlaces.h"

int32 ALethesPerson::RoutesByNavMesh = 0;
int32 ALethesPerson::RoutesByPaths = 0;
int32 ALethesPerson::RoutesStraight = 0;
int32 ALethesPerson::Jumps = 0;

ALethesPerson::ALethesPerson()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Mesh->SetupAttachment(SceneRoot);
	// The mannequin looks along +Y in its asset; the actor walks along +X.
	Mesh->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	SetActorEnableCollision(false);
}

void ALethesPerson::Setup(int32 InPersonId, bool bInMale, int32 AgeYears, const FLethesBody& Body)
{
	PersonId = InPersonId;
	bMale = bInMale;
	IdleAnim = Body.Idle;
	WalkAnim = Body.Walk;
	MeshHeightCm = FMath::Max(Body.MeshHeightCm, 50.0f);
	WalkAnimCmPerSecond = FMath::Max(Body.WalkAnimCmPerSecond, 50.0f);
	// +-4 % around the mean of her sex and age, the same every time for the same person.
	HeightJitter = static_cast<float>(0.96 + 0.08 * FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 7)));
	if (Body.Mesh != nullptr)
	{
		// PC: comprobar firma (SetSkeletalMeshAsset since UE 5.1; SetSkeletalMesh before).
		Mesh->SetSkeletalMeshAsset(Body.Mesh);
	}
	SetAge(AgeYears);
	Play(IdleAnim, 1.0f);
}

void ALethesPerson::SetAge(int32 AgeYears)
{
	// The bible: 163 cm men and 155 cm women of mean (the cap of the first scene); children grow to it.
	const double Adult = bMale ? 163.0 : 155.0;
	const double Height = FMath::Clamp(75.0 + 6.0 * AgeYears, 60.0, Adult) * HeightJitter;
	Scale = static_cast<float>(Height / MeshHeightCm);
	Mesh->SetRelativeScale3D(FVector(Scale, Scale, Scale));
}

void ALethesPerson::Play(UAnimSequence* Animation, float Rate)
{
	if (Animation == nullptr)
	{
		return;
	}
	if (Animation != Playing)
	{
		Mesh->PlayAnimation(Animation, true);
		Playing = Animation;
	}
	Mesh->SetPlayRate(Rate);
}

void ALethesPerson::SetGesture(UAnimSequence* Gesture)
{
	GestureAnim = Gesture;
}

void ALethesPerson::PlaceOnGround(const FVector& Where)
{
	const double Z = LethesGround::Z(GetWorld(), Where.X, Where.Y, Where.Z, this);
	SetActorLocation(FVector(Where.X, Where.Y, Z));
}

void ALethesPerson::GoTo(const FVector& InDestination, FName Area, double ArriveBy, bool bJump, const FLethesPlaces& Places)
{
	ArriveBySeconds = ArriveBy;
	if (bHasDestination && FVector::Dist2D(InDestination, Destination) < 50.0)
	{
		CurrentArea = Area;
		return;
	}
	const FName FromArea = CurrentArea;
	Destination = InDestination;
	CurrentArea = Area;
	if (!bHasDestination || bJump)
	{
		Jumps += bHasDestination ? 1 : 0; // the first placement is not a jump
		bHasDestination = true;
		Route.Reset();
		RouteIndex = 0;
		PlaceOnGround(Destination);
		return;
	}
	PlanRoute(GetActorLocation(), Destination, FromArea, Area, Places);
}

void ALethesPerson::PlanRoute(const FVector& From, const FVector& To, FName FromArea, FName ToArea, const FLethesPlaces& Places)
{
	Route.Reset();
	RouteIndex = 0;
	// 1. The navigation mesh, when the level has one that joins both ends (round the huts of the croa).
	if (UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), From, To, this))
	{
		if (Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num() >= 2)
		{
			for (int32 Index = 1; Index < Path->PathPoints.Num(); ++Index)
			{
				Route.Add(Path->PathPoints[Index]);
			}
			++RoutesByNavMesh;
			return;
		}
	}
	// 2. The paths of the data, through the croa; 3. straight over the relief.
	TArray<FVector> Points;
	Places.Route(FromArea, ToArea, Points);
	if (Points.Num() > 0)
	{
		Route = MoveTemp(Points);
		++RoutesByPaths;
	}
	else
	{
		++RoutesStraight;
	}
	Route.Add(To);
}

double ALethesPerson::RouteLeftCm() const
{
	double Left = 0.0;
	FVector At = GetActorLocation();
	for (int32 Index = RouteIndex; Index < Route.Num(); ++Index)
	{
		Left += FVector::Dist2D(At, Route[Index]);
		At = Route[Index];
	}
	return Left;
}

void ALethesPerson::CutShort(double KeepCm)
{
	// Out of sight: jump along the route to where only KeepCm are left (P1272, never in view).
	double Left = RouteLeftCm();
	FVector At = GetActorLocation();
	while (RouteIndex < Route.Num() && Left > KeepCm)
	{
		const double Leg = FVector::Dist2D(At, Route[RouteIndex]);
		if (Left - Leg >= KeepCm)
		{
			Left -= Leg;
			At = Route[RouteIndex];
			++RouteIndex;
			continue;
		}
		const double Share = Leg > 0.0 ? (Left - KeepCm) / Leg : 1.0;
		At = FMath::Lerp(At, Route[RouteIndex], Share);
		Left = KeepCm;
	}
	PlaceOnGround(At);
	++Jumps;
}

void ALethesPerson::SetPaused(bool bInPaused)
{
	bPaused = bInPaused;
	// PC: comprobar firma (USkinnedMeshComponent::bPauseAnims).
	Mesh->bPauseAnims = bInPaused;
}

void ALethesPerson::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPaused)
	{
		return;
	}
	if (RouteIndex >= Route.Num())
	{
		Play(GestureAnim != nullptr ? GestureAnim.Get() : IdleAnim.Get(), 1.0f);
		return;
	}
	const UWorld* World = GetWorld();
	const double Now = World != nullptr ? World->GetRealTimeSeconds() : 0.0;
	const double TimeLeft = ArriveBySeconds - Now;
	const double Left = RouteLeftCm();
	double Speed = WalkCmPerSecond;
	if (TimeLeft <= 0.0 || Left > Speed * TimeLeft)
	{
		Speed = WalkCmPerSecond * HurryFactor;
		// Still late at the most she hurries: cut the middle of the way short while nobody sees her.
		if (Left > Speed * FMath::Max(TimeLeft, 0.0) && !Mesh->WasRecentlyRendered(0.25f))
		{
			CutShort(Speed * FMath::Max(TimeLeft, 0.0));
		}
	}

	// Walk along the route, on the ground.
	double Step = Speed * DeltaSeconds;
	FVector At = GetActorLocation();
	FVector Heading = FVector::ZeroVector;
	while (Step > 0.0 && RouteIndex < Route.Num())
	{
		const FVector Target(Route[RouteIndex].X, Route[RouteIndex].Y, At.Z);
		const double Leg = FVector::Dist2D(At, Target);
		if (Leg <= Step)
		{
			Heading = Target - At;
			At = Target;
			Step -= Leg;
			++RouteIndex;
		}
		else
		{
			Heading = Target - At;
			At += Heading.GetSafeNormal2D() * Step;
			Step = 0.0;
		}
	}
	PlaceOnGround(At);
	if (!Heading.IsNearlyZero())
	{
		const float Wanted = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Heading.Y, Heading.X)));
		FacingYaw = FMath::FixedTurn(FacingYaw, Wanted, 360.0f * DeltaSeconds);
		SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
	}
	Play(WalkAnim, static_cast<float>(Speed / (WalkAnimCmPerSecond * Scale)));
}
