// A living person of the castro. See LethesPerson.h.
#include "LethesPerson.h"

#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#include "LethesGround.h"
#include "LethesPlaces.h"

int32 ALethesPerson::RoutesByNavMesh = 0;
int32 ALethesPerson::RoutesByPaths = 0;
int32 ALethesPerson::RoutesStraight = 0;
int32 ALethesPerson::Jumps = 0;
FLethesRhythm ALethesPerson::Rhythm;
FLethesTripStats ALethesPerson::Stats;
const FName ALethesPerson::FadeParameter(TEXT("LethesFundido"));

namespace LethesWalkRules
{
	// DU3c: the fastest anyone may be seen walking (1.3 m/s x 1.3, P1321), and a centimetre of rounding.
	constexpr double MaxSeenCmPerSecond = 170.0;
	// The body counts as seen while any part of it is inside the frame.
	constexpr double BodyRadiusCm = 150.0;
	// How finely the landing of a shortened trip is looked for along the route.
	constexpr double LandingStepCm = 500.0;
	// A shortened trip ends this long before the middle of the slot.
	constexpr double MarginSeconds = 1.0;
	// Even past the middle she still comes walking in for this long (never appearing on her spot).
	constexpr double MinArrivalSeconds = 3.0;
}

bool ALethesPerson::InView(const FVector& Where, double& OutDistanceCm)
{
	OutDistanceCm = Rhythm.bCamera ? FVector::Dist(Where, Rhythm.CameraLocation) : 1.0e9;
	if (!Rhythm.bCamera)
	{
		return false;
	}
	// The middle of the body, against the frustum with the body's margin.
	const FVector To = Where + FVector(0.0, 0.0, 80.0) - Rhythm.CameraLocation;
	const double Ahead = FVector::DotProduct(To, Rhythm.CameraForward);
	if (Ahead <= -LethesWalkRules::BodyRadiusCm)
	{
		return false;
	}
	const double Side = FMath::Abs(FVector::DotProduct(To, Rhythm.CameraRight)) - LethesWalkRules::BodyRadiusCm;
	const double Up = FMath::Abs(FVector::DotProduct(To, Rhythm.CameraUp)) - LethesWalkRules::BodyRadiusCm;
	const double Depth = FMath::Max(Ahead, 1.0);
	return Side <= Depth * Rhythm.TanHalfX && Up <= Depth * Rhythm.TanHalfY;
}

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
	Mesh->bReceivesDecals = false; // the prints and the zones lie on the ground
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	// The provisional clothes (LethesPersonClothes.cpp): followers of the body, with no animation of their own.
	Under = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Under"));
	Over = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Over"));
	for (USkeletalMeshComponent* Part : {Under.Get(), Over.Get()})
	{
		Part->SetupAttachment(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->bReceivesDecals = false;
		Part->bUseBoundsFromLeaderPoseComponent = true; // PC: comprobar nombre (bUseBoundsFromMasterPoseComponent before UE 5.1)
		Part->SetVisibility(false);
	}
	SetActorEnableCollision(false);
}

void ALethesPerson::Setup(int32 InPersonId, bool bInMale, int32 AgeYears, const FLethesBody& Body)
{
	PersonId = InPersonId;
	bMale = bInMale;
	IdleAnim = Body.Idle;
	WalkAnim = Body.Walk;
	OwnWalk = Body.Walk;
	RunAnim = Body.Run;
	MeshHeightCm = FMath::Max(Body.MeshHeightCm, 50.0f);
	WalkAnimCmPerSecond = FMath::Max(Body.WalkAnimCmPerSecond, 50.0f);
	OwnWalkCmPerSecond = WalkAnimCmPerSecond;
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
	if (AgeYears != DressedAge)
	{
		DressedAge = AgeYears;
		Dress(AgeYears);
	}
	// The bible: 163 cm men and 155 cm women of mean (the cap of the first scene); children grow to it.
	const double Adult = bMale ? 163.0 : 155.0;
	const double Height = FMath::Clamp(75.0 + 6.0 * AgeYears, 60.0, Adult) * HeightJitter;
	Scale = static_cast<float>(Height / MeshHeightCm);
	Mesh->SetRelativeScale3D(FVector(Scale, Scale, Scale));
	WearKnife();
	PlaceTool();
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

void ALethesPerson::SetWalk(UAnimSequence* Walk, float CmPerSecond)
{
	WalkAnim = Walk != nullptr ? Walk : OwnWalk.Get();
	WalkAnimCmPerSecond = Walk != nullptr ? FMath::Max(CmPerSecond, 50.0f) : OwnWalkCmPerSecond;
}

namespace LethesToolRules
{
	const FName Hand(TEXT("hand_r"));
	const FName Index(TEXT("index_01_r"));
	const FName Middle(TEXT("middle_01_r"));
	const FName Little(TEXT("pinky_01_r"));
	const FName LeftHand(TEXT("hand_l"));
	const FName LeftMiddle(TEXT("middle_01_l"));
	const TCHAR* const Hoe = TEXT("SM_Herr_Azada");
	const TCHAR* const Axe = TEXT("SM_Herr_Hacha");
	// They hang upright from the hand, whatever it does: the spindle by its thread, turning, and the basket by its handle.
	const TCHAR* const Spindle = TEXT("SM_Herr_Huso");
	const TCHAR* const HandBasket = TEXT("SM_Herr_Cesto_Mano");
	const FName Thumb(TEXT("thumb_03_r"));
	const FName Pinch(TEXT("index_03_r"));
	constexpr double ThreadCm = 36.0;       // from the foot of the spindle to where the fingers hold the thread
	constexpr double BasketCm = 37.5;       // and from the foot of the basket to its handle
	constexpr double SpinDegPerSecond = 620.0;
	constexpr double StrandCm = 0.5;
	const TCHAR* const RawWool = TEXT("/Game/Castro/Herramientas/SM_Herr_Copo.SM_Herr_Copo"); // tools/unreal/copo_crear.py
	const FName GripSocket(TEXT("Agarre_D"));
	constexpr double HandleCm = 1.5;        // half a handle (2.5 to 3.6 cm thick)
	constexpr double PalmCm = 2.0;          // from the bones of the palm to its skin
	const TCHAR* const Basket = TEXT("SM_Cesto_Espalda"); // its straps are on its -X side
	// The loads on the back placed as the basket (their manifest: pivot at the foot, the carrier's side -X): the full
	// basket that goes from house to house (P1832) and the bundle of wood (0100, 69 a).
	const TCHAR* const FullBasket = TEXT("SM_Cesto_Espalda_Lleno");
	const TCHAR* const WoodBundle = TEXT("SM_Haz_Lena");
	inline bool OnTheBack(const FString& Piece)
	{
		return Piece == Basket || Piece == FullBasket || Piece == WoodBundle;
	}
	const FVector OnBack(-36.0, 0.0, 78.0); // the foot of the basket, behind someone of 163 cm
	const FVector BundleOnBack(-19.0, 0.0, 78.0); // it is thinner than the basket: against the back
	constexpr double BundleLean = 16.0;            // and leans with who carries it, not away
}

FTransform ALethesPerson::PalmGrip() const
{
	using namespace LethesToolRules;
	// The bones of the palm do not move among themselves, so any pose gives the same frame.
	const FTransform HandAt = Mesh->GetSocketTransform(Hand, RTS_Component);
	const auto At = [this, &HandAt](FName Bone)
	{
		return HandAt.InverseTransformPosition(Mesh->GetSocketTransform(Bone, RTS_Component).GetLocation());
	};
	const FVector Fingers = At(Middle).GetSafeNormal();
	const FVector ToIndex = (At(Index) - At(Little)).GetSafeNormal();
	const FVector OutOfPalm = FVector::CrossProduct(Fingers, ToIndex).GetSafeNormal();
	if (ToIndex.IsNearlyZero() || OutOfPalm.IsNearlyZero())
	{
		return FTransform::Identity;
	}
	return FTransform(FRotationMatrix::MakeFromXZ(ToIndex, -OutOfPalm).ToQuat(), At(Middle) * 0.85 + OutOfPalm * (PalmCm + HandleCm));
}

FVector ALethesPerson::HandAt() const
{
	return Mesh->GetSocketLocation(LethesToolRules::Hand);
}

void ALethesPerson::PlaceTool()
{
	using namespace LethesToolRules;
	if (Tool == nullptr || Tool->GetStaticMesh() == nullptr)
	{
		return;
	}
	if (OnTheBack(ToolName))
	{
		const double Share = Scale * MeshHeightCm / 163.0; // a young one carries a smaller one
		Tool->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepRelativeTransform);
		const bool bBundle = ToolName == WoodBundle;
		Tool->SetRelativeTransform(FTransform(FRotator(bBundle ? BundleLean : 0.0, 180.0, 0.0), (bBundle ? BundleOnBack : OnBack) * Share, FVector(Share)));
		Tool->SetForcedLodModel(bBundle ? 2 : 0); // its last LOD is a plain prism: a plank from near
		return;
	}
	// The grip of the tool on the grip of the palm; the tool keeps its own size whatever the size of the body.
	Tool->SetForcedLodModel(0);
	const UStaticMeshSocket* Socket = Tool->GetStaticMesh()->FindSocket(GripSocket);
	const FTransform Grip = Socket != nullptr ? FTransform(Socket->RelativeRotation, Socket->RelativeLocation / Scale) : FTransform::Identity;
	Tool->AttachToComponent(Mesh, FAttachmentTransformRules::KeepRelativeTransform, Hand);
	FTransform Held = Grip.Inverse() * PalmGrip();
	Held.SetScale3D(FVector(1.0 / Scale));
	Tool->SetRelativeTransform(Held);
}

void ALethesPerson::AimTool()
{
	// The hoe and the axe go through both palms while they work: the left hand behind, near the end of the handle
	// (+Z of the piece along it, +X its edge). At rest they hang from the right one.
	using namespace LethesToolRules;
	const bool bSpindle = ToolName == Spindle;
	if (Tool != nullptr && Tool->GetStaticMesh() != nullptr && (bSpindle || ToolName == HandBasket))
	{
		const FVector Held = bSpindle ? FMath::Lerp(Mesh->GetSocketLocation(Thumb), Mesh->GetSocketLocation(Pinch), 0.5)
			: FMath::Lerp(Mesh->GetSocketLocation(Hand), Mesh->GetSocketLocation(Middle), 0.85) - FVector(0.0, 0.0, PalmCm);
		const double Yaw = bSpindle && IsAtTask() ? FMath::Fmod(GetWorld()->GetTimeSeconds() * SpinDegPerSecond, 360.0) : GetActorRotation().Yaw;
		Tool->SetWorldLocationAndRotation(Held - FVector(0.0, 0.0, bSpindle ? ThreadCm : BasketCm), FRotator(0.0, Yaw, 0.0));
		if (bSpindle && Fleece != nullptr && Strand != nullptr)
		{
			// The raw wool in the left hand and the strand that the fingers draw from it.
			const FVector Palm = FMath::Lerp(Mesh->GetSocketLocation(LeftHand), Mesh->GetSocketLocation(LeftMiddle), 0.9);
			const FVector Drawn = Held - Palm;
			Fleece->SetWorldLocationAndRotation(Palm + FVector(0.0, 0.0, 1.0), FRotator(0.0, GetActorRotation().Yaw, 0.0));
			Strand->SetWorldLocationAndRotation(Palm + Drawn * 0.5, FRotationMatrix::MakeFromZ(Drawn.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)).ToQuat());
			Strand->SetWorldScale3D(FVector(StrandCm / 100.0, StrandCm / 100.0, Drawn.Size() / 100.0)); // the cylinder of the engine: 100 cm
		}
		return;
	}
	const bool bBoth = Tool != nullptr && Tool->GetStaticMesh() != nullptr && (ToolName == Hoe || ToolName == Axe) && IsAtTask();
	if (!bBoth)
	{
		if (bToolAimed)
		{
			bToolAimed = false;
			PlaceTool();
		}
		return;
	}
	const auto Palm = [this](FName HandBone, FName Finger)
	{
		return FMath::Lerp(Mesh->GetSocketLocation(HandBone), Mesh->GetSocketLocation(Finger), 0.85);
	};
	const FVector Rear = Palm(LeftHand, LeftMiddle);
	const FVector Along = (Palm(Hand, Middle) - Rear).GetSafeNormal();
	const FVector Ahead = GetActorForwardVector();
	const FVector Edge = Ahead * Along.Z - FVector::UpVector * (Along | Ahead); // upright, ahead; lying ahead, down
	if (Along.IsNearlyZero() || Edge.IsNearlyZero())
	{
		return;
	}
	bToolAimed = true;
	Tool->SetWorldLocationAndRotation(Rear, FRotationMatrix::MakeFromZX(Along, Edge).ToQuat());
}

void ALethesPerson::SetTool(const FString& Piece, const FString& OnTheWay)
{
	bLoaded = !OnTheWay.IsEmpty() && !IsInPlace();
	ToolThere = Piece;
	ShowTool(bLoaded ? OnTheWay : Piece);
}

void ALethesPerson::ShowTool(const FString& Piece)
{
	const bool bBasket = LethesToolRules::OnTheBack(Piece);
	const FString Wanted = bBasket || Piece.StartsWith(TEXT("SM_Herr_")) ? Piece : FString();
	if (Wanted == ToolName)
	{
		return;
	}
	ToolName = Wanted;
	ShowPieces();
	UStaticMesh* Shape = Wanted.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr,
		*FString::Printf(TEXT("/Game/Castro/%s/%s.%s"), bBasket ? TEXT("Objetos") : TEXT("Herramientas"), *Wanted, *Wanted), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Shape == nullptr && !Wanted.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s (tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.31)"), *Wanted);
	}
	if (Tool == nullptr && Shape != nullptr)
	{
		Tool = NewObject<UStaticMeshComponent>(this, TEXT("Tool"));
		Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Tool->SetCanEverAffectNavigation(false);
		Tool->SetupAttachment(Mesh);
		Tool->RegisterComponent();
	}
	const bool bSpins = Shape != nullptr && Wanted == LethesToolRules::Spindle;
	if (bSpins && Fleece == nullptr)
	{
		UStaticMesh* const Tuft = LoadObject<UStaticMesh>(nullptr, LethesToolRules::RawWool, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UStaticMesh* const Rod = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		if (Tuft != nullptr && Rod != nullptr)
		{
			const auto Make = [this](const TCHAR* Name, UStaticMesh* What)
			{
				UStaticMeshComponent* Hung = NewObject<UStaticMeshComponent>(this, FName(Name));
				Hung->SetStaticMesh(What);
				Hung->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Hung->SetCanEverAffectNavigation(false);
				Hung->bReceivesDecals = false;
				Hung->SetupAttachment(SceneRoot);
				Hung->RegisterComponent();
				return Hung;
			};
			Fleece = Make(TEXT("Fleece"), Tuft);
			Strand = Make(TEXT("Strand"), Rod);
			Strand->SetMaterial(0, Tuft->GetMaterial(0));
		}
	}
	for (UStaticMeshComponent* Wool : {Fleece.Get(), Strand.Get()})
	{
		if (Wool != nullptr)
		{
			Wool->SetVisibility(bSpins);
		}
	}
	if (Tool != nullptr)
	{
		Tool->SetStaticMesh(Shape);
		Tool->SetVisibility(Shape != nullptr);
		PlaceTool();
	}
}

TArray<FVector4> ALethesPerson::Floors;

void ALethesPerson::PlaceOnGround(const FVector& Where)
{
	double Z = LethesGround::Z(GetWorld(), Where.X, Where.Y, Where.Z, this);
	for (const FVector4& Floor : Floors)
	{
		if (FVector2D::Distance(FVector2D(Where.X, Where.Y), FVector2D(Floor.X, Floor.Y)) < Floor.W)
		{
			Z = FMath::Max(Z, Floor.Z);
			break;
		}
	}
	SetActorLocation(FVector(Where.X, Where.Y, Z));
}

void ALethesPerson::GoTo(const FVector& InDestination, FName Area, bool bJump, bool bFastFar, const FLethesPlaces& Places)
{
	if (bHasDestination && FVector::Dist2D(InDestination, Destination) < 50.0)
	{
		CurrentArea = Area;
		if (bLed && bJump && FVector::Dist2D(GetActorLocation(), Destination) > 300.0)
		{
			JumpLed(); // the player had walked away from it
		}
		return;
	}
	if (bLed && bHasDestination)
	{
		Destination = InDestination;
		CurrentArea = Area;
		JumpLed();
		return;
	}
	const FName FromArea = CurrentArea;
	Destination = InDestination;
	CurrentArea = Area;
	StopFades();
	TripSeconds = 0.0;
	bCountedLate = false;
	if (!bHasDestination || bJump)
	{
		if (Facing.IsSet())
		{
			FacingYaw = Facing.GetValue();
			SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
		}
		Jumps += bHasDestination ? 1 : 0; // the first placement is not a jump
		bHasDestination = true;
		Route.Reset();
		RouteIndex = 0;
		PlaceOnGround(Destination);
		return;
	}
	PlanRoute(GetActorLocation(), Destination, FromArea, Area, Places);
	if (bFastFar)
	{
		// x2-x3 (P1036): in her place at once, with the fade if anyone can see it; the one followed, by a
		// montage cut (P1320).
		if (Rhythm.FollowedId == PersonId)
		{
			Shorten(0.0);
			return;
		}
		double Distance = 0.0;
		const bool bSeen = SeenNow(Distance) || InView(Destination, Distance);
		if (bSeen)
		{
			Stage = EStage::FadeOut;
			StageSeconds = 0.0;
			PendingKeepCm = 0.0;
			++Stats.Fades;
		}
		else
		{
			CutTo(0.0, false);
		}
	}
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

FVector ALethesPerson::PointLeaving(double KeepCm) const
{
	double Left = RouteLeftCm();
	FVector At = GetActorLocation();
	for (int32 Index = RouteIndex; Index < Route.Num() && Left > KeepCm; ++Index)
	{
		const FVector Next(Route[Index].X, Route[Index].Y, At.Z);
		const double Leg = FVector::Dist2D(At, Next);
		if (Left - Leg >= KeepCm)
		{
			Left -= Leg;
			At = Route[Index];
			continue;
		}
		const double Share = Leg > 0.0 ? (Left - KeepCm) / Leg : 1.0;
		return FMath::Lerp(At, Route[Index], Share);
	}
	return At;
}

void ALethesPerson::CutTo(double KeepCm, bool bFaded)
{
	// Jump along the route to where only KeepCm are left.
	const FVector From = GetActorLocation();
	double Left = RouteLeftCm();
	FVector At = From;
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
	if (!bFaded && Rhythm.bClock && !Rhythm.bFast)
	{
		// DU3b: a dry jump seen near the camera, where it left or where it landed.
		double Before = 0.0;
		double After = 0.0;
		const bool bSeenBefore = InView(From, Before) && Before <= NearCm;
		const bool bSeenAfter = InView(At, After) && After <= NearCm;
		Stats.DryInView += bSeenBefore || bSeenAfter ? 1 : 0;
	}
	PlaceOnGround(At);
	++Jumps;
}

bool ALethesPerson::SeenNow(double& OutDistanceCm) const
{
	const bool bFrame = InView(GetActorLocation(), OutDistanceCm);
	// PC: comprobar firma (UPrimitiveComponent::WasRecentlyRendered(float Tolerance)).
	return bFrame || Mesh->WasRecentlyRendered(0.2f);
}

void ALethesPerson::Shorten(double KeepCm)
{
	const double Left = RouteLeftCm();
	if (Rhythm.FollowedId == PersonId)
	{
		// P1320: never cut in view; a fade to black and the camera picks her up arriving.
		const double Keep = FMath::Max(KeepCm, static_cast<double>(MontageKeepCm));
		if (Left > Keep + 100.0)
		{
			APlayerController* Player = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
			if (Player != nullptr && Player->PlayerCameraManager != nullptr)
			{
				// PC: comprobar firma (APlayerCameraManager::StartCameraFade(From, To, Duration, Color, bAudio, bHold)).
				Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, MontageSeconds * 0.5f, FLinearColor::Black, false, true);
			}
			Stage = EStage::MontageOut;
			StageSeconds = 0.0;
			PendingKeepCm = Keep;
		}
		return;
	}
	double Distance = 0.0;
	const bool bSeen = SeenNow(Distance);
	const double Near = bAwaited ? AwaitedNearCm : NearCm;
	if (bSeen && Distance <= Near)
	{
		// Near the camera never: she goes on, late (P1319).
		Stats.LateNear += bCountedLate ? 0 : 1;
		bCountedLate = true;
		return;
	}
	// Where she lands must not be seen near the camera either: keep more of the way until it is not.
	for (double Keep = KeepCm; Keep < Left - 100.0; Keep += LethesWalkRules::LandingStepCm)
	{
		double LandingDistance = 0.0;
		const bool bLandingSeen = InView(PointLeaving(Keep), LandingDistance);
		if (bLandingSeen && LandingDistance <= Near)
		{
			continue;
		}
		if (bSeen || bLandingSeen)
		{
			// In view but far: the short fade (P1036).
			Stage = EStage::FadeOut;
			StageSeconds = 0.0;
			PendingKeepCm = Keep;
			++Stats.Fades;
		}
		else
		{
			CutTo(Keep, false);
			++Stats.Cuts;
		}
		return;
	}
	Stats.LateNear += bCountedLate ? 0 : 1;
	bCountedLate = true;
}

void ALethesPerson::SetFade(float Opacity)
{
	// The material of the people fades with this parameter (Xoan); the mannequin's has none yet.
	static int32 HasParameter = -1;
	if (HasParameter < 0)
	{
		float Value = 1.0f;
		const UMaterialInterface* Material = Mesh->GetMaterial(0);
		// PC: comprobar firma (UMaterialInterface::GetScalarParameterValue(FHashedMaterialParameterInfo, float&)).
		HasParameter = Material != nullptr && Material->GetScalarParameterValue(FHashedMaterialParameterInfo(FadeParameter), Value) ? 1 : 0;
		if (HasParameter == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: el material de la gente no tiene el parametro %s: los fundidos lejanos saltan (docs/tareas-pc.md 3.23)"),
				*FadeParameter.ToString());
		}
	}
	if (HasParameter == 1)
	{
		// PC: comprobar firma (UPrimitiveComponent::SetScalarParameterValueOnMaterials).
		Mesh->SetScalarParameterValueOnMaterials(FadeParameter, FMath::Clamp(Opacity, 0.0f, 1.0f));
		for (USkeletalMeshComponent* Part : {Hairdo.Get(), Under.Get(), Over.Get()})
		{
			if (Part == nullptr || Part->GetSkeletalMeshAsset() == nullptr)
			{
				continue;
			}
			Part->SetScalarParameterValueOnMaterials(FadeParameter, FMath::Clamp(Opacity, 0.0f, 1.0f));
		}
	}
	else if (Opacity <= 0.0f)
	{
		++Stats.FadesWithoutMaterial;
	}
}

void ALethesPerson::StopFades()
{
	if (Stage == EStage::MontageOut)
	{
		APlayerController* Player = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
		if (Player != nullptr && Player->PlayerCameraManager != nullptr)
		{
			Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, MontageSeconds * 0.5f, FLinearColor::Black, false, false);
		}
	}
	if (Stage != EStage::Walk)
	{
		SetFade(1.0f);
	}
	Stage = EStage::Walk;
	StageSeconds = 0.0;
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
	const bool bGone = bAsleep && !bLed && IsInPlace();
	if (bGone != IsHidden())
	{
		SetActorHiddenInGame(bGone);
	}
	if (bLoaded && IsInPlace())
	{
		bLoaded = false;
		ShowTool(ToolThere);
	}
	if (!bGone)
	{
		AimTool();
	}
	if (bPaused || bLed || DeltaSeconds <= 0.0f)
	{
		return;
	}
	const FVector Before = GetActorLocation();
	bool bJumped = false;

	// The fades go on while she walks (or stands, once there).
	if (Stage != EStage::Walk)
	{
		StageSeconds += DeltaSeconds;
		if (Stage == EStage::FadeOut)
		{
			SetFade(static_cast<float>(1.0 - StageSeconds / FMath::Max(FadeSeconds, 0.01f)));
			if (StageSeconds >= FadeSeconds)
			{
				CutTo(PendingKeepCm, true);
				bJumped = true;
				Stage = EStage::FadeIn;
				StageSeconds = 0.0;
			}
		}
		else if (Stage == EStage::FadeIn)
		{
			SetFade(static_cast<float>(StageSeconds / FMath::Max(FadeSeconds, 0.01f)));
			if (StageSeconds >= FadeSeconds)
			{
				Stage = EStage::Walk;
				StageSeconds = 0.0;
			}
		}
		else if (Stage == EStage::MontageOut && StageSeconds >= MontageSeconds * 0.5f)
		{
			CutTo(PendingKeepCm, true);
			bJumped = true;
			++Stats.Montages;
			APlayerController* Player = GetWorld() != nullptr ? GetWorld()->GetFirstPlayerController() : nullptr;
			if (Player != nullptr && Player->PlayerCameraManager != nullptr)
			{
				Player->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, MontageSeconds * 0.5f, FLinearColor::Black, false, false);
			}
			Stage = EStage::Walk;
			StageSeconds = 0.0;
		}
	}

	if (RouteIndex >= Route.Num())
	{
		if (Facing.IsSet())
		{
			FacingYaw = FMath::FixedTurn(FacingYaw, Facing.GetValue(), 180.0f * DeltaSeconds);
			SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
		}
		Play(GestureAnim != nullptr ? GestureAnim.Get() : IdleAnim.Get(), 1.0f);
		return;
	}
	TripSeconds += DeltaSeconds;
	const double Walk = WalkCmPerSecond;
	const double ToMid = Rhythm.bClock ? Rhythm.SecondsToMid : 1.0e9;
	const double Left = RouteLeftCm();
	// Late: she would not be there a second before the middle of the slot at her normal pace.
	const double Aim = ToMid - LethesWalkRules::MarginSeconds;
	const bool bLate = Left > Walk * FMath::Max(Aim, 0.0);
	// P1319: late once the way out has been seen (or when no more time is left for it); she lands to walk the
	// way in (ArrivalSeconds, fewer in a short slot: the summer evening, the night, hurrying) and be there by Aim.
	const double Arrival = FMath::Max(FMath::Min(static_cast<double>(ArrivalSeconds), HurryFactor * FMath::Max(Aim, 0.0)),
		LethesWalkRules::MinArrivalSeconds);
	if (Stage == EStage::Walk && Rhythm.bClock && !Rhythm.bFast && bLate && (TripSeconds >= OutingSeconds || Aim <= Arrival))
	{
		const double Keep = Walk * FMath::Max(Arrival, Aim);
		if (Left > Keep + 100.0)
		{
			const int32 JumpsBefore = Jumps;
			Shorten(Keep);
			bJumped = bJumped || Jumps != JumpsBefore;
		}
	}
	const double Speed = bLate ? Walk * HurryFactor : Walk;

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

	// DU3c: how fast she is seen to move (jumps apart), at x1.
	double Distance = 0.0;
	if (!bJumped && Rhythm.bClock && !Rhythm.bFast && InView(At, Distance))
	{
		const double Seen = FVector::Dist2D(Before, At) / DeltaSeconds;
		Stats.MaxCmPerSecond = FMath::Max(Stats.MaxCmPerSecond, Seen);
		Stats.FastSeconds += Seen > LethesWalkRules::MaxSeenCmPerSecond + 1.0 ? DeltaSeconds : 0.0;
	}
}
