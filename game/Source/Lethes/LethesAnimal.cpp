// An animal of a house's herd. See LethesAnimal.h.
#include "LethesAnimal.h"

#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

#include "LethesGround.h"
#include "LethesPerson.h"
#include "LethesPlaces.h"

namespace LethesAnimals
{
	// One row per mesh of game/Fuentes/Animales/manifiesto.json: the species of the core (0 cattle, 1 sheep,
	// 2 goats, 3 pigs), the mesh and its skeleton (the names of its animations A_<Skeleton>_<Name> and of its
	// coats MI_<Skeleton>_Capa<n>), "escala_juego", the number of coats, the velocidad_cm_s of A_<Skeleton>_Andar
	// and the animation of grazing. tools/validar_unreal.py reads this table: one row per line, this shape.
	struct FAnimalKind
	{
		int32 Species;
		const TCHAR* Mesh;
		const TCHAR* Skeleton;
		float SizeMin;
		float SizeMax;
		int32 Coats;
		float WalkCmPerSecond;
		const TCHAR* Graze;
	};

	const FAnimalKind AnimalKinds[] = {
		{0, TEXT("SK_Vaca"), TEXT("Vaca"), 0.95f, 1.05f, 6, 104.3f, TEXT("Pastar")},
		{1, TEXT("SK_Oveja"), TEXT("Oveja"), 0.92f, 1.08f, 6, 77.5f, TEXT("Pastar")},
		{1, TEXT("SK_Carnero"), TEXT("Oveja"), 1.04f, 1.1f, 6, 77.5f, TEXT("Pastar")},
		{2, TEXT("SK_Cabra"), TEXT("Cabra"), 0.94f, 1.05f, 4, 90.0f, TEXT("Pastar")},
		{3, TEXT("SK_Cerdo"), TEXT("Cerdo"), 0.92f, 1.06f, 4, 72.2f, TEXT("Hozar")},
	};

	// One sheep in this many is a ram (the same skeleton and animations).
	constexpr uint32 RamOneIn = 8;

	const TCHAR* const Folder = TEXT("/Game/Castro/Animales");

	// The rope of a beast that is led: a cord of some 2 m, slack when it walks near.
	constexpr int32 RopePieces = 8;
	constexpr double RopeCm = 210.0;
	constexpr double RopeThickCm = 2.0;
	constexpr double BehindCm = 150.0;     // how far behind her it walks
	constexpr double LeadLostCm = 1500.0;  // she was put somewhere else (a cut of her trip): it goes with her
	constexpr double CatchUp = 1.9;        // the most it hurries, times its walk
	const FName Neck(TEXT("neck_02"));

	const FAnimalKind* KindOf(int32 Species, bool bRam)
	{
		const FAnimalKind* First = nullptr;
		for (const FAnimalKind& Kind : AnimalKinds)
		{
			if (Kind.Species != Species)
			{
				continue;
			}
			const bool bIsRam = FCString::Strcmp(Kind.Mesh, TEXT("SK_Carnero")) == 0;
			if (bIsRam == bRam)
			{
				return &Kind;
			}
			First = First != nullptr ? First : &Kind;
		}
		return First;
	}

	template <class T>
	T* Load(const FString& Name)
	{
		const FString Path = FString::Printf(TEXT("%s/%s.%s"), Folder, *Name, *Name);
		return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

ALethesAnimal::ALethesAnimal()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->bReceivesDecals = false; // the prints and the zones lie on the ground
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	SetActorEnableCollision(false);
}

FString ALethesAnimal::MeshPath(int32 InSpecies, bool bRam)
{
	const LethesAnimals::FAnimalKind* Kind = LethesAnimals::KindOf(InSpecies, bRam);
	return Kind != nullptr ? FString::Printf(TEXT("%s/%s"), LethesAnimals::Folder, Kind->Mesh) : FString();
}

bool ALethesAnimal::Setup(int32 House, int32 InSpecies, int32 Number)
{
	HouseId = House;
	SpeciesIndex = InSpecies;
	Seed = FLethesPlaces::Mix(FLethesPlaces::Mix(static_cast<uint32>(House), static_cast<uint32>(InSpecies)), static_cast<uint32>(Number));
	const bool bRam = InSpecies == 1 && FLethesPlaces::Mix(Seed, 1) % LethesAnimals::RamOneIn == 0;
	const LethesAnimals::FAnimalKind* Kind = LethesAnimals::KindOf(InSpecies, bRam);
	if (Kind == nullptr)
	{
		return false;
	}
	USkeletalMesh* Body = LethesAnimals::Load<USkeletalMesh>(Kind->Mesh);
	if (Body == nullptr)
	{
		return false;
	}
	// PC: comprobar firma (SetSkeletalMeshAsset since UE 5.1).
	Mesh->SetSkeletalMeshAsset(Body);
	const FString Skeleton(Kind->Skeleton);
	StandAnim = LethesAnimals::Load<UAnimSequence>(TEXT("A_") + Skeleton + TEXT("_Estar"));
	WalkAnim = LethesAnimals::Load<UAnimSequence>(TEXT("A_") + Skeleton + TEXT("_Andar"));
	GrazeAnim = LethesAnimals::Load<UAnimSequence>(TEXT("A_") + Skeleton + TEXT("_") + FString(Kind->Graze));
	LyingAnim = LethesAnimals::Load<UAnimSequence>(TEXT("A_") + Skeleton + TEXT("_Tumbado"));

	// Its coat and its size for good (Xoan: one coat per animal, the size of "escala_juego").
	const int32 Coat = Kind->Coats > 0 ? static_cast<int32>(FLethesPlaces::Mix(Seed, 2) % static_cast<uint32>(Kind->Coats)) : 0;
	if (UMaterialInterface* Material = LethesAnimals::Load<UMaterialInterface>(FString::Printf(TEXT("MI_%s_Capa%d"), Kind->Skeleton, Coat)))
	{
		// The coat goes on the hair and the wool (cabanas_importar.py puts Capa0 there).
		// PC: comprobar firma (UMeshComponent::GetMaterialSlotNames and SetMaterialByName).
		for (const FName& Slot : Mesh->GetMaterialSlotNames())
		{
			const FString SlotName = Slot.ToString();
			if (SlotName.Contains(TEXT("pelo")) || SlotName.Contains(TEXT("lana")))
			{
				Mesh->SetMaterialByName(Slot, Material);
			}
		}
	}
	Size = static_cast<float>(Kind->SizeMin + (Kind->SizeMax - Kind->SizeMin) * FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 3)));
	Mesh->SetRelativeScale3D(FVector(Size, Size, Size));
	// The walk is in place: the actor moves at the speed of the animation times the size.
	WalkCmPerSecond = Kind->WalkCmPerSecond * Size;
	FacingYaw = static_cast<float>(FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 4)) * 360.0);
	SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
	return true;
}

void ALethesAnimal::Play(UAnimSequence* Animation, float Rate)
{
	if (Animation == nullptr)
	{
		Animation = StandAnim;
	}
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

TArray<FVector> ALethesAnimal::Obstacles;
TArray<FVector> ALethesAnimal::Piles;

namespace
{
	const FVector* Within(const TArray<FVector>& Circles, double X, double Y)
	{
		for (const FVector& One : Circles)
		{
			if (FMath::Square(X - One.X) + FMath::Square(Y - One.Y) < FMath::Square(One.Z))
			{
				return &One;
			}
		}
		return nullptr;
	}

	const FVector* ObstacleAt(double X, double Y)
	{
		return Within(ALethesAnimal::Obstacles, X, Y);
	}

	// Where it cannot rest: a hut or a pile.
	const FVector* NoRestAt(double X, double Y)
	{
		const FVector* const Hut = ObstacleAt(X, Y);
		return Hut != nullptr ? Hut : Within(ALethesAnimal::Piles, X, Y);
	}
}

void ALethesAnimal::SetHerd(const FVector& Centre, double RadiusCm, bool bEvening, bool bJump)
{
	const bool bMoved = FVector::Dist2D(Centre, HerdCentre) > 100.0;
	HerdCentre = Centre;
	HerdRadiusCm = RadiusCm;
	bLying = bEvening;
	if (!bPlaced || bJump)
	{
		bPlaced = true;
		PickNextSpot();
		SetActorLocation(FVector(Spot.X, Spot.Y, LethesGround::Z(GetWorld(), Spot.X, Spot.Y, Centre.Z, this)));
		bWalking = false;
		RestUntil = 0.0;
		return;
	}
	if (bMoved)
	{
		PickNextSpot();
		bWalking = true;
	}
}

void ALethesAnimal::PickNextSpot()
{
	const double Turn = FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 100 + 2 * Draws)) * 2.0 * UE_DOUBLE_PI;
	const double Radius = HerdRadiusCm * FMath::Sqrt(FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 101 + 2 * Draws)));
	++Draws;
	Spot = FVector(HerdCentre.X + FMath::Cos(Turn) * Radius, HerdCentre.Y + FMath::Sin(Turn) * Radius, HerdCentre.Z);
	// Out of the huts; a few passes, as the way out of one may lead into the next.
	for (int32 Pass = 0; Pass < 6; ++Pass)
	{
		const FVector* Hut = NoRestAt(Spot.X, Spot.Y);
		if (Hut == nullptr)
		{
			break;
		}
		FVector2D Out(Spot.X - Hut->X, Spot.Y - Hut->Y);
		Out = Out.IsNearlyZero() ? FVector2D(1.0, 0.0) : Out.GetSafeNormal();
		Spot.X = Hut->X + Out.X * (Hut->Z + 20.0);
		Spot.Y = Hut->Y + Out.Y * (Hut->Z + 20.0);
	}
}

void ALethesAnimal::Lead(ALethesPerson* Who)
{
	if (Leader.Get() == Who)
	{
		return;
	}
	Leader = Who;
	bWalking = false;
	RestUntil = 0.0;
	DrawRope(Who);
}

double ALethesAnimal::StepToSpot(double Step, float DeltaSeconds)
{
	const FVector At = GetActorLocation();
	FVector Flat(Spot.X - At.X, Spot.Y - At.Y, 0.0);
	const double Left = Flat.Size();
	FVector Next = Left <= Step ? FVector(Spot.X, Spot.Y, At.Z) : At + Flat.GetSafeNormal() * Step;
	if (Left > Step)
	{
		if (const FVector* Hut = ObstacleAt(At.X, At.Y) == nullptr ? ObstacleAt(Next.X, Next.Y) : nullptr)
		{
			// Round the hut, by the side nearer to the spot, along its edge.
			const FVector2D From(At.X - Hut->X, At.Y - Hut->Y);
			const double Side = From.X * Flat.Y - From.Y * Flat.X >= 0.0 ? 1.0 : -1.0;
			const double Angle = FMath::Atan2(From.Y, From.X) + Side * Step / FMath::Max(Hut->Z, 1.0);
			const double Edge = FMath::Max(From.Size(), Hut->Z + 1.0);
			Next = FVector(Hut->X + FMath::Cos(Angle) * Edge, Hut->Y + FMath::Sin(Angle) * Edge, At.Z);
			Flat = FVector(Next.X - At.X, Next.Y - At.Y, 0.0);
		}
	}
	Next.Z = LethesGround::Z(GetWorld(), Next.X, Next.Y, At.Z, this);
	SetActorLocation(Next);
	if (Left > 1.0)
	{
		const float Wanted = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Flat.Y, Flat.X)));
		FacingYaw = FMath::FixedTurn(FacingYaw, Wanted, 120.0f * DeltaSeconds);
		SetActorRotation(FRotator(0.0, FacingYaw, 0.0));
	}
	return Left;
}

void ALethesAnimal::Follow(const ALethesPerson& Who, float DeltaSeconds)
{
	using namespace LethesAnimals;
	const double Near = BehindCm - 20.0 + 40.0 * (Seed % 3); // two on the same rope do not walk on each other
	const FVector Her = Who.GetActorLocation();
	FVector Back = GetActorLocation() - Her;
	Back.Z = 0.0;
	const double Away = Back.Size();
	if (Away > LeadLostCm)
	{
		Spot = Her - Who.GetActorForwardVector().GetSafeNormal2D() * Near;
		SetActorLocation(FVector(Spot.X, Spot.Y, LethesGround::Z(GetWorld(), Spot.X, Spot.Y, Her.Z, this)));
		return;
	}
	// It is pulled: it goes straight to her until the rope is slack.
	if (Away <= Near)
	{
		Play(StandAnim, 1.0f);
		return;
	}
	Spot = Her + Back.GetSafeNormal() * (Near - 20.0);
	const double Pace = FMath::Clamp((Away - Near) / 60.0, 0.5, 1.0) * CatchUp;
	StepToSpot(WalkCmPerSecond * Pace * DeltaSeconds, DeltaSeconds);
	Play(WalkAnim, static_cast<float>(Pace));
}

void ALethesAnimal::DrawRope(const ALethesPerson* Who)
{
	using namespace LethesAnimals;
	const FVector From = Who != nullptr ? Who->HandAt() : FVector::ZeroVector;
	const FVector To = Mesh->DoesSocketExist(Neck) ? Mesh->GetSocketLocation(Neck) : GetActorLocation() + FVector(0.0, 0.0, 50.0);
	// Not across the yard while it is still coming to her.
	const bool bShown = Who != nullptr && !Who->IsHidden() && FVector::Dist(From, To) < RopeCm * 1.6;
	if (bShown && Rope.Num() == 0)
	{
		UStaticMesh* const Rod = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UMaterialInterface* const Cord = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Materiales/MI_cuerda.MI_cuerda"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		for (int32 Piece = 0; Piece < RopePieces && Rod != nullptr; ++Piece)
		{
			UStaticMeshComponent* const One = NewObject<UStaticMeshComponent>(this);
			One->SetStaticMesh(Rod);
			One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			One->SetCanEverAffectNavigation(false);
			One->bReceivesDecals = false;
			if (Cord != nullptr)
			{
				One->SetMaterial(0, Cord);
			}
			One->SetUsingAbsoluteLocation(true);
			One->SetUsingAbsoluteRotation(true);
			One->SetUsingAbsoluteScale(true);
			One->SetupAttachment(SceneRoot);
			One->RegisterComponent();
			Rope.Add(One);
		}
	}
	const double Sag = FMath::Max(RopeCm - FVector::Dist(From, To), 0.0) * 0.45;
	const auto On = [&From, &To, Sag](double Share)
	{
		return FMath::Lerp(From, To, Share) - FVector(0.0, 0.0, Sag * 4.0 * Share * (1.0 - Share));
	};
	for (int32 Piece = 0; Piece < Rope.Num(); ++Piece)
	{
		Rope[Piece]->SetVisibility(bShown);
		if (bShown)
		{
			const FVector A = On(static_cast<double>(Piece) / Rope.Num());
			const FVector B = On(static_cast<double>(Piece + 1) / Rope.Num());
			// The cylinder of the engine: 100 cm high and wide, round Z.
			Rope[Piece]->SetWorldLocationAndRotation((A + B) * 0.5, FRotationMatrix::MakeFromZ(B - A).ToQuat());
			Rope[Piece]->SetWorldScale3D(FVector(RopeThickCm / 100.0, RopeThickCm / 100.0, (FVector::Dist(A, B) + 0.5) / 100.0));
		}
	}
}

void ALethesAnimal::SetPaused(bool bInPaused)
{
	bPaused = bInPaused;
	// PC: comprobar firma (USkinnedMeshComponent::bPauseAnims).
	Mesh->bPauseAnims = bInPaused;
}

void ALethesAnimal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPaused)
	{
		return;
	}
	if (const ALethesPerson* Who = Leader.Get())
	{
		Follow(*Who, DeltaSeconds);
		DrawRope(Who);
		return;
	}
	if (Rope.Num() > 0 && Rope[0]->IsVisible())
	{
		DrawRope(nullptr); // who led it is gone
	}
	const UWorld* World = GetWorld();
	const double Now = World != nullptr ? World->GetRealTimeSeconds() : 0.0;
	if (!bWalking && NoRestAt(GetActorLocation().X, GetActorLocation().Y) != nullptr)
	{
		PickNextSpot(); // a hut was begun where it stood: it walks out
		bWalking = true;
	}
	if (!bWalking)
	{
		if (bLying)
		{
			Play(LyingAnim, 1.0f);
			return;
		}
		if (Now < RestUntil)
		{
			Play(RestAnim, 1.0f);
			return;
		}
		// Rest over: graze (7 times in 10) or stand a while, then walk to another spot of the herd.
		const uint32 Draw = FLethesPlaces::Mix(Seed, 1000 + Draws++);
		if (RestUntil > 0.0 && Draw % 3 != 0)
		{
			PickNextSpot();
			bWalking = true;
		}
		RestAnim = Draw % 10 < 7 ? GrazeAnim.Get() : StandAnim.Get();
		RestUntil = Now + 6.0 + 14.0 * FLethesPlaces::Unit(FLethesPlaces::Mix(Draw, 5));
		if (!bWalking)
		{
			Play(RestAnim, 1.0f);
			return;
		}
	}
	const double Step = WalkCmPerSecond * DeltaSeconds;
	if (StepToSpot(Step, DeltaSeconds) <= Step)
	{
		bWalking = false;
	}
	Play(WalkAnim, 1.0f);
}
