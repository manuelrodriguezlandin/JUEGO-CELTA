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
	SetActorEnableCollision(false);
}

void ALethesPerson::Setup(int32 InPersonId, bool bInMale, int32 AgeYears, const FLethesBody& Body)
{
	PersonId = InPersonId;
	bMale = bInMale;
	IdleAnim = Body.Idle;
	WalkAnim = Body.Walk;
	RunAnim = Body.Run;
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

namespace LethesClothes
{
	// Natural wool from black brown to raw, the dyed wool of the women as it is worn at work, and the hair (sRGB; the
	// palette of tools/render/paleta.py). Blue and green are not here: rare and of prestige.
	constexpr uint32 Wool[] = {0x2b2420, 0x4a3628, 0x6b4f37, 0x736e66, 0xb3a68c};
	constexpr uint32 Dyed[] = {0x7e4230, 0x977064, 0x6c3d28, 0x86784f};
	constexpr uint32 HairDark[] = {0x1c1511, 0x2e2018, 0x3a281c};
	constexpr uint32 HairLight = 0x6b4a2e;
	constexpr uint32 HairRed = 0x6e3520;
	constexpr uint32 HairGrey = 0x8a857c;
	// The slots of the clothes (SLOTS of tools/unreal/ropa_crear.py).
	enum ESlot : int32
	{
		Tunic,
		Belt,
		Cloak,
		HairCap,
		Braid,
		Tail,
		Band,
		Beard,
		Brooch,
		Count,
	};
	// In the sun and the wind all the year: taken darker in Dress, the grown more than the children.
	constexpr uint32 Skin[] = {0xb98a68, 0xa87856, 0xc49a78};
	// Brown eyes above all, then hazel, grey and blue (the studio's shares, with no source).
	constexpr uint32 Eyes[] = {0x3a2416, 0x4c3220, 0x66553a, 0x6b7478, 0x5f7f93};
	constexpr double EyeShares[] = {0.38, 0.68, 0.82, 0.92, 1.0};
	constexpr int32 AdultAge = 14;
	constexpr int32 BeardAge = 19;

	FLinearColor Of(uint32 Rgb)
	{
		return FLinearColor(FColor(static_cast<uint8>(Rgb >> 16), static_cast<uint8>((Rgb >> 8) & 0xFF), static_cast<uint8>(Rgb & 0xFF)));
	}
}

void ALethesPerson::Dress(int32 AgeYears)
{
	using namespace LethesClothes;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Castro/Gente/M_Lethes_Gente.M_Lethes_Gente"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Base == nullptr)
	{
		return;
	}
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 200 + Salt)); };
	const bool bChild = AgeYears < LethesClothes::AdultAge;
	// Men: three in four in the three darkest; children, undyed and light; women, six in ten a worn dyed dress.
	const double Tone = Draw(1);
	FLinearColor Body = Of(bChild ? Wool[Tone < 0.5 ? 4 : 3] : Tone < 0.75 ? Wool[FMath::Min(static_cast<int32>(Tone / 0.25), 2)] : Wool[Tone < 0.9 ? 3 : 4]);
	if (!bChild && !bMale && Draw(2) < 0.6)
	{
		// The ochre, the least sure, half as often as the others. Worn: lighter and greyer.
		const double Dye = Draw(3) * 3.5;
		Body = FMath::Lerp(Of(Dyed[FMath::Min(static_cast<int32>(Dye), 3)]), Of(0xa39a8c), 0.3f);
	}
	const FLinearColor Over = bMale ? Of(Wool[Draw(4) < 0.6 ? 0 : 1]) : Of(Wool[1 + FMath::Min(static_cast<int32>(Draw(4) * 3.0), 2)]);
	const double Shade = Draw(5);
	FLinearColor Hair = Of(Shade < 0.85 ? HairDark[FMath::Min(static_cast<int32>(Shade / 0.2834), 2)] : Shade < 0.97 ? HairLight : HairRed);
	Hair = FMath::Lerp(Hair, Of(HairGrey), static_cast<float>(FMath::Clamp((AgeYears - 33.0) / 28.0, 0.0, 0.9)));
	// The face: every feature somewhere between two ends, always the same one for the same person; the children, larger
	// eyes, thin brows and a small nose; the lines, from some thirty years (outdoors they come early).
	const auto Between = [&Draw](uint32 Salt, double From, double To) { return static_cast<float>(FMath::Lerp(From, To, Draw(Salt))); };
	const float Grown = FMath::Clamp(static_cast<float>(AgeYears) / 18.0f, 0.0f, 1.0f);
	const FLinearColor EyeShape(Between(12, 0.93, 1.09), Between(13, 0.90, 1.08) * FMath::Lerp(1.18f, 1.0f, Grown), Between(14, 0.74, 1.12));
	const FLinearColor BrowShape((bMale ? Between(15, 1.0, 1.65) : Between(15, 0.65, 1.1)) * FMath::Lerp(0.6f, 1.0f, Grown), Between(16, -0.45, 0.45), Between(17, 0.02, 0.13));
	const FLinearColor MouthShape(Between(18, 0.82, 1.16) * FMath::Lerp(0.82f, 1.0f, Grown), Between(19, -0.35, 0.35), Between(20, 0.65, 1.25));
	const FLinearColor NoseShape(Between(21, 0.75, 1.35) * FMath::Lerp(0.75f, 1.0f, Grown), Between(22, -0.4, 0.5) - 0.5f * (1.0f - Grown), Between(23, 0.4, 1.5));
	bBeard = bMale && AgeYears >= BeardAge && Draw(11) < 0.65;
	const FLinearColor Shaved(bMale && AgeYears >= 17 && !bBeard ? Between(24, 0.15, 0.45) : 0.0f, bBeard ? 1.0f : 0.0f, 0.0f); // never a moustache on shaved cheeks, that is of the Gauls (Iria)
	const float Lines = static_cast<float>(FMath::Clamp((AgeYears - 26.0) / 34.0, 0.0, 1.0));
	int32 EyeColour = 0;
	for (const double Sort = Draw(26); EyeColour + 1 < static_cast<int32>(UE_ARRAY_COUNT(Eyes)) && Sort >= EyeShares[EyeColour];)
	{
		++EyeColour;
	}
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (Paint == nullptr)
		{
			Paint = UMaterialInstanceDynamic::Create(Base, this);
			Mesh->SetMaterial(Slot, Paint);
		}
		Paint->SetVectorParameterValue(TEXT("Piel"), Of(Skin[FMath::Min(static_cast<int32>(Draw(6) * 3.0), 2)]) * (bChild ? 0.82f : 0.70f));
		Paint->SetVectorParameterValue(TEXT("Pelo"), Hair);
		Paint->SetVectorParameterValue(TEXT("Ojos"), EyeShape);
		Paint->SetVectorParameterValue(TEXT("Cejas"), BrowShape);
		Paint->SetVectorParameterValue(TEXT("Boca"), MouthShape);
		Paint->SetVectorParameterValue(TEXT("Nariz"), NoseShape);
		Paint->SetVectorParameterValue(TEXT("Barba"), Shaved);
		Paint->SetVectorParameterValue(TEXT("Iris3"), Of(Eyes[EyeColour]));
		Paint->SetScalarParameterValue(TEXT("Vejez"), Lines);
		Paint->SetVectorParameterValue(TEXT("Lana"), Body);
		Paint->SetVectorParameterValue(TEXT("LanaEncima"), Over);
		Paint->SetScalarParameterValue(TEXT("Bajo"), bMale || bChild ? 74.0f : 50.0f); // painted on the legs, a tunic any longer looks like breeches
		Paint->SetScalarParameterValue(TEXT("Manto"), bChild ? 0.0f : 1.0f);
		Paint->SetScalarParameterValue(TEXT("Talla"), MeshHeightCm / 180.0f);
	}
	// A border in the hem of one dress in five, of one of the natural wools: few patterns, never a tartan.
	PutOn(AgeYears, Body, Over, Hair, Of(Wool[Draw(7) < 0.5 ? 0 : 4]), !bMale && !bChild && Draw(8) < 0.2);
}

void ALethesPerson::PutOn(int32 AgeYears, const FLinearColor& Wool, const FLinearColor& Over, const FLinearColor& Hair, const FLinearColor& Border, bool bBorder)
{
	const bool bChild = AgeYears < LethesClothes::AdultAge;
	const TCHAR* const Kind = bMale ? TEXT("Hombre") : bChild ? TEXT("Nina") : TEXT("Mujer");
	USkeletalMesh* Cut = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Ropa/SK_Ropa_%s.SK_Ropa_%s"), Kind, Kind), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Cut == nullptr)
	{
		return; // only the painted mannequin
	}
	if (Clothes == nullptr)
	{
		Clothes = NewObject<USkeletalMeshComponent>(this, TEXT("Clothes"));
		Clothes->SetupAttachment(Mesh);
		Clothes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Clothes->SetCanEverAffectNavigation(false);
		Clothes->bReceivesDecals = false;
		Clothes->RegisterComponent();
	}
	if (Clothes->GetSkeletalMeshAsset() != Cut)
	{
		Clothes->SetSkeletalMeshAsset(Cut);
		Clothes->SetLeaderPoseComponent(Mesh, true);
		for (int32 Slot = 0; Slot < Clothes->GetNumMaterials(); ++Slot)
		{
			Clothes->SetMaterial(Slot, UMaterialInstanceDynamic::Create(Cut->GetMaterials()[Slot].MaterialInterface, this));
		}
	}
	const FLinearColor Leather = FLinearColor(FColor(0x4b, 0x32, 0x21));
	const FLinearColor Colours[] = {Wool, Leather, Over, Hair, Hair, Hair, Leather, Hair, FLinearColor(FColor(0x6e, 0x4e, 0x2c))};
	for (int32 Slot = 0; Slot < FMath::Min<int32>(Clothes->GetNumMaterials(), LethesClothes::Count); ++Slot)
	{
		if (UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Clothes->GetMaterial(Slot)))
		{
			Paint->SetVectorParameterValue(TEXT("Color"), Colours[Slot]);
			Paint->SetVectorParameterValue(TEXT("Cenefa"), Border);
			Paint->SetScalarParameterValue(TEXT("Orla"), Slot == LethesClothes::Tunic && bBorder ? 1.0f : 0.0f);
			Paint->SetScalarParameterValue(TEXT("Trama"), Slot == LethesClothes::Tunic || Slot == LethesClothes::Cloak ? 1.0f : 0.0f);
			Paint->SetScalarParameterValue(TEXT("Hebra"), Slot >= LethesClothes::HairCap && Slot != LethesClothes::Band && Slot != LethesClothes::Brooch ? 1.0f : 0.0f);
		}
	}
	const auto Draw = [this](uint32 Salt) { return FLethesPlaces::Unit(FLethesPlaces::Mix(static_cast<uint32>(PersonId), 200 + Salt)); };
	bCloak = !bChild;
	bTail = Draw(9) < 0.4;
	bBand = !bChild && Draw(10) < 0.35;
	// Few things of metal, and cared for: the knife of the common man, less often on a woman (Iria, decoracion 2.7; the
	// shares are the studio's). Never the dagger, one in the castro and for the feast.
	bKnife = !bChild && Draw(27) < (bMale ? 0.7 : 0.35);
	ShowPieces();
}

namespace LethesBelt
{
	// The skin of the belt at 140 degrees (her right, forward), in the mannequin at rest: "ropa: ..., cinto a 140 grados"
	// in the log of tools/unreal/ropa_crear.py.
	const FVector OnMan(-15.0, 10.9, 106.3);
	const FVector OnWoman(-16.0, 11.9, 107.9);
	const FName Bone(TEXT("spine_01"));
	// The loop of the sheath (its socket Cinto) and where the knife goes in (its socket Cuchillo).
	const FVector Loop(0.2, 1.29, -1.4);
	const FVector Mouth(0.0, 0.0, 4.0);
}

void ALethesPerson::WearKnife()
{
	const USkeletalMesh* Body = Mesh->GetSkeletalMeshAsset();
	if (bKnife && Sheath == nullptr && Body != nullptr && Body->GetRefSkeleton().FindBoneIndex(LethesBelt::Bone) != INDEX_NONE)
	{
		const auto Make = [this](const TCHAR* Name, USceneComponent* Parent) -> UStaticMeshComponent*
		{
			UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Herramientas/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Shape == nullptr)
			{
				return nullptr;
			}
			UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this, FName(Name));
			Piece->SetStaticMesh(Shape);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetCanEverAffectNavigation(false);
			Piece->bReceivesDecals = false;
			Piece->SetupAttachment(Parent, Parent == Mesh ? LethesBelt::Bone : NAME_None);
			Piece->RegisterComponent();
			return Piece;
		};
		Sheath = Make(TEXT("SM_Herr_Cuchillo_Vaina"), Mesh);
		Knife = Sheath != nullptr ? Make(TEXT("SM_Herr_Cuchillo"), Sheath) : nullptr;
		if (Knife != nullptr)
		{
			Knife->SetRelativeTransform(FTransform(FRotator(0.0, 0.0, 180.0), LethesBelt::Mouth));
		}
	}
	if (Sheath != nullptr && Body != nullptr)
	{
		// Its back (+Y) to the body, hanging down; its own size whatever the size of who wears it.
		const FVector At = bMale ? LethesBelt::OnMan : LethesBelt::OnWoman;
		const FVector Out = FVector(At.X, At.Y, 0.0).GetSafeNormal();
		const FQuat Turn = FRotationMatrix::MakeFromZY(FVector::UpVector, -Out).ToQuat();
		const FTransform Hung(Turn, At - Turn.RotateVector(LethesBelt::Loop) / Scale, FVector(1.0 / Scale));
		const FTransform Rest(Body->GetComposedRefPoseMatrix(LethesBelt::Bone));
		Sheath->SetRelativeTransform(Hung.GetRelativeTransform(Rest));
		Sheath->SetVisibility(bKnife, true);
	}
}

void ALethesPerson::ShowPieces()
{
	if (Clothes == nullptr || Clothes->GetSkeletalMeshAsset() == nullptr)
	{
		return;
	}
	// Off for the basket on the back, and before her own eyes, where it would be a wall.
	const bool bShow = bCloak && ToolName != TEXT("SM_Cesto_Espalda") && !Mesh->IsBoneHiddenByName(TEXT("head"));
	const TPair<int32, bool> Pieces[] = {{LethesClothes::Cloak, bShow}, {LethesClothes::Brooch, bShow}, {LethesClothes::Braid, !bTail}, {LethesClothes::Tail, bTail},
		{LethesClothes::Band, bBand}, {LethesClothes::Beard, bBeard}};
	for (int32 Lod = 0; Lod < Clothes->GetNumLODs(); ++Lod)
	{
		for (const TPair<int32, bool>& Piece : Pieces)
		{
			Clothes->ShowMaterialSection(Piece.Key, Piece.Key, Piece.Value, Lod);
		}
	}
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
	const FName GripSocket(TEXT("Agarre_D"));
	constexpr double HandleCm = 1.5;        // half a handle (2.5 to 3.6 cm thick)
	constexpr double PalmCm = 2.0;          // from the bones of the palm to its skin
	const TCHAR* const Basket = TEXT("SM_Cesto_Espalda"); // its straps are on its -X side
	const FVector OnBack(-36.0, 0.0, 78.0); // the foot of the basket, behind someone of 163 cm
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

void ALethesPerson::PlaceTool()
{
	using namespace LethesToolRules;
	if (Tool == nullptr || Tool->GetStaticMesh() == nullptr)
	{
		return;
	}
	if (ToolName == Basket)
	{
		const double Share = Scale * MeshHeightCm / 163.0; // a young one carries a smaller one
		Tool->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepRelativeTransform);
		Tool->SetRelativeTransform(FTransform(FRotator(0.0, 180.0, 0.0), OnBack * Share, FVector(Share)));
		return;
	}
	// The grip of the tool on the grip of the palm; the tool keeps its own size whatever the size of the body.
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

void ALethesPerson::SetTool(const FString& Piece)
{
	const bool bBasket = Piece == LethesToolRules::Basket;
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
	if (bSeen && Distance <= NearCm)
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
		if (bLandingSeen && LandingDistance <= NearCm)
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
		if (Clothes != nullptr)
		{
			Clothes->SetScalarParameterValueOnMaterials(FadeParameter, FMath::Clamp(Opacity, 0.0f, 1.0f));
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
