// A living person of the castro (U1 criterion 5, the start of U2): Epic's mannequin (Manny for men, Quinn for
// women; the Third Person pack in /Game/Characters, tools/unreal/maniqui.ps1) with a walk and a stand,
// scaled to the heights of the bible. ALethesScene tells her where to go each slot (GoTo); she walks there:
// - along the navigation mesh when the level has one that reaches both ends (the croa, ADR 0045);
// - else along the paths of data/lugares_terreno.json, through the croa (FLethesPlaces::Route);
// - else straight; always on the relief (a vertical trace each frame).
// The clock and the walk go apart (P1319, like Manor Lords): she walks at a normal pace, 1.3x when late. Each
// trip has its way out in view (up to OutingSeconds), the middle and the way in (the last ArrivalSeconds, along
// the path, never appearing on the spot). If she would not be on her site by the middle of the slot the middle
// is shortened: a dry cut out of the camera's view, a short fade (P1036) in view beyond NearCm; near the
// camera never: she arrives late. The one followed by the camera is never cut in view: a montage cut instead
// (a 0.5 s fade to black and the camera picks her up MontageKeepCm before her spot, P1320). At x2-x3 whoever
// goes far is put in her place, with the fade if in view (P1036). "In view" is the camera's frustum (FLethesRhythm)
// or a recent render of the mesh, whichever says yes (WasRecentlyRendered alone lags and misses the frustum).
// No collision: the people never stop the camera's ground traces nor each other.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesPerson.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class FLethesPlaces;

// What the scene tells every person each frame (ALethesScene::Tick): the clock and the camera.
struct FLethesRhythm
{
	bool bClock = false;          // the clock runs at x1-x3 (not paused, not "until the next warning")
	bool bFast = false;           // x2 or x3
	double SecondsToMid = 0.0;    // real seconds to the middle of the phase shown (negative once past it)
	bool bCamera = false;
	FVector CameraLocation = FVector::ZeroVector;
	FVector CameraForward = FVector(1.0, 0.0, 0.0);
	FVector CameraRight = FVector(0.0, 1.0, 0.0);
	FVector CameraUp = FVector(0.0, 0.0, 1.0);
	double TanHalfX = 1.0;        // tangent of half the horizontal and vertical field of view
	double TanHalfY = 0.6;
	int32 FollowedId = 0;         // the person the camera follows (0 nobody)
};

// DU3 (P1321): what the trips did, for the log of the PC session (ALethesScene writes it).
struct FLethesTripStats
{
	int32 Checked = 0;            // DU3a: people looked at in the middle of a slot at x1 ...
	int32 InPlace = 0;            // ... and those on their spot
	int32 DryInView = 0;          // DU3b: dry jumps (no fade) seen within NearCm of the camera at x1
	double FastSeconds = 0.0;     // DU3c: seconds of people seen moving faster than 1.7 m/s
	double MaxCmPerSecond = 0.0;  // DU3c: the fastest seen
	int32 Cuts = 0;               // dry cuts out of view
	int32 Fades = 0;              // fades in view far away (P1036)
	int32 FadesWithoutMaterial = 0; // of them, on a mesh without the fade parameter (a pop far away)
	int32 Montages = 0;           // fades to black of the one followed (P1320)
	int32 LateNear = 0;           // trips that went on late because the camera was near
};

// What the scene gives every person: the mannequin and its two animations (found once by name).
struct FLethesBody
{
	USkeletalMesh* Mesh = nullptr;
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
	UAnimSequence* Run = nullptr; // only the one led runs
	float MeshHeightCm = 180.0f;  // of the mesh at scale 1
	float WalkAnimCmPerSecond = 150.0f; // the pace of the walk animation at scale 1
};

UCLASS()
class LETHES_API ALethesPerson : public AActor
{
	GENERATED_BODY()

public:
	ALethesPerson();

	virtual void Tick(float DeltaSeconds) override;

	// Once, after spawning: who she is and her body (height from age and sex, with a stable spread by id).
	void Setup(int32 InPersonId, bool bInMale, int32 AgeYears, const FLethesBody& Body);

	// Grows the children as the years pass.
	void SetAge(int32 AgeYears);

	// Where to be now. Area: the site or place of the destination ("regato", "croa"; "alto_do_castro"),
	// for the route along the paths. bJump: put her there at once (the first placement, "until the next
	// warning"); bFastFar: x2-x3 and far, put there with the fade if in view (P1036).
	void GoTo(const FVector& Destination, FName Area, bool bJump, bool bFastFar, const FLethesPlaces& Places);

	// On her spot (the route walked).
	bool IsInPlace() const { return bHasDestination && RouteIndex >= Route.Num(); }

	// The animation of her task once she is there (U2-U3, the gesture table); null: stand.
	void SetGesture(UAnimSequence* Gesture);

	// Another walk for her way (the hurried one of the chase) and its pace at scale 1; null: the body's own.
	void SetWalk(UAnimSequence* Walk, float CmPerSecond);

	// What she carries (a piece of game/Fuentes, docs/tareas-pc.md 3.31): a hand tool by its grip socket in the right
	// hand, the carrying basket on her back; the other objects stay on the ground (not shown here) and empty, nothing.
	// OnTheWay: what she carries until she gets there instead (the bundle of wood brought home); empty, Piece all along.
	void SetTool(const FString& Piece, const FString& OnTheWay = FString());
	const FString& GetTool() const { return ToolName; }

	// Where she looks once on her spot (a seat by the hearth); unset, as she came.
	void SetFacing(const TOptional<float>& Yaw) { Facing = Yaw; }

	// Asleep under a roof: once there she is not drawn (the beds of the hut have their sleepers, 3.33).
	void SetAsleep(bool bInAsleep) { bAsleep = bInAsleep; }

	// The one the player leads in Una vida (U4a, LethesPersonLed.cpp): ALethesCameraPawn moves her with StepLed, walls
	// stop her, and a new spot of hers puts her there with a blink (LedJumps counts them).
	void SetLed(bool bInLed);
	bool IsLed() const { return bLed; }
	int32 GetLedJumps() const { return LedJumps; }
	// A place on the ground a step or two from her with nothing between, the nearest to that bearing.
	FVector PlaceBeside(double Yaw, double DistanceCm) const;
	// How high her eyes can be there (a step off, on the plan): EyesCm, or less under a lintel or a beam, where she stoops.
	double EyesUnder(const FVector2D& Off) const;
	// At her task (its animation playing), and where her head is then: she may be kneeling or bent.
	bool HasTask() const { return GestureAnim != nullptr; }
	FString GetGestureName() const { return GestureAnim != nullptr ? GestureAnim->GetName() : FString(); } // tests
	bool IsAtTask() const;
	FVector HeadAt() const;
	double EyesCm() const; // over her feet
	void SetHeadHidden(bool bHide); // seen from her own eyes
	// A step on the plan (cm of this frame) with the body turning to BodyYaw; Rate -1 plays the walk backwards.
	void StepLed(const FVector2D& Step, float BodyYaw, float Rate, bool bRun, float DeltaSeconds);

	// Others wait for her (a meeting, a beast she leads): she is not late for it because the camera is over the castro; her
	// way is shortened too from AwaitedNearCm on, with the fade if in view (P1319 keeps the rest at NearCm).
	void SetAwaited(bool bInAwaited) { bAwaited = bInAwaited; }

	// The pause of the clock: it stops where it is, and so do its animations.
	void SetPaused(bool bInPaused);

	int32 GetPersonId() const { return PersonId; }

	// Set by the scene each frame; read by every person.
	static FLethesRhythm Rhythm;
	static FLethesTripStats Stats;

	// The floors of the dwellings where somebody sleeps (X, Y, Z of the floor, inner radius), written by the scene.
	static TArray<FVector4> Floors;

	// In the camera's view and how far from it (the frustum of Rhythm, with a margin for the body).
	static bool InView(const FVector& Where, double& OutDistanceCm);

	// The scalar parameter of the people's material that fades them, 1 seen and 0 gone (P1036; Xoan makes the
	// dithered material, docs/tareas-pc.md 3.23). Fixed name: the material must use it.
	static const FName FadeParameter;

	// The colours of her skin, hair and wool (docs/arte/biblia-visual.md 2.1 and 2.2), the same every time for the same
	// person, on M_Lethes_Gente; without it (cabanas.ps1 -Solo Gente), the mannequin as it comes.
	// Over it, moved by its bones, her clothes (cabanas.ps1 -Solo Ropa, docs/tareas-pc.md 3.37) and her hair (-Solo Pelo):
	// LethesPersonClothes.cpp.
	void Dress(int32 AgeYears);

	// Her house (FGalSimPerson::Household; 0 not known): the women of a house weave the same pattern. Dresses her again
	// when it changes.
	void SetHousehold(int32 InHousehold);

	// Her right hand in the world (the rope of a beast she leads).
	FVector HandAt() const;

	UAnimSequence* GetWalk() const { return WalkAnim; }
	FString GetPlayingName() const { return GetNameSafe(Playing); }

	// Whether the cloak is wanted now (the weather and what she does; the scene says).
	void SetCloak(bool bWanted);

	// Shod or barefoot now: the share of people who wear shoes for this season and errand; always the same ones first.
	void SetShod(double Share);

	// Normal pace (P1271) and the most she hurries (P1272).
	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float WalkCmPerSecond = 130.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float HurryFactor = 1.3f;

	// P1319: the way out seen (at most), the way in seen, and how near the camera nothing is shortened.
	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float OutingSeconds = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float ArrivalSeconds = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float NearCm = 12000.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float AwaitedNearCm = 2500.0f;

	// The fade far away (each way) and the montage cut of the one followed (all of it), P1036 and P1320.
	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float FadeSeconds = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float MontageSeconds = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float MontageKeepCm = 3000.0f;

	// How the trips went (for the log of the PC session).
	static int32 RoutesByNavMesh;
	static int32 RoutesByPaths;
	static int32 RoutesStraight;
	static int32 Jumps;

private:
	void PlanRoute(const FVector& From, const FVector& To, FName FromArea, FName ToArea, const FLethesPlaces& Places);
	void PlaceOnGround(const FVector& Where);
	void Play(UAnimSequence* Animation, float Rate);
	double RouteLeftCm() const;
	// The point of the route with KeepCm still left to walk (KeepCm >= what is left: where she is).
	FVector PointLeaving(double KeepCm) const;
	// Jumps along the route to where KeepCm are left; bFaded: under a fade or a fade to black (not DU3b).
	void CutTo(double KeepCm, bool bFaded);
	// Late for the middle of the slot: shorten the middle by the rules of P1319-P1320 (or walk on).
	void Shorten(double KeepCm);
	bool SeenNow(double& OutDistanceCm) const;
	void SetFade(float Opacity);
	void StopFades();
	void JumpLed();
	bool Blocked(const FVector& From, const FVector& To, FVector& OutNormal) const;

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Hairdo; // the hair, the beard and the band

	void PutOn(int32 AgeYears, const FLinearColor& Hair); // the hair
	void WearKnife(); // in its sheath, on the belt
	void ShowPieces(); // the cloak, the tail or the braid, the band and the beard
	bool bGarments = false; // Under and Over are on
	bool bCloak = false;
	bool bCloakWanted = true;
	bool bShod = false;
	bool bTail = false;
	bool bBand = false;
	bool bKnife = false;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Sheath;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Knife;
	bool bBeard = false;
	// The provisional clothes, followers of Mesh: the tunic or the dress, and the sayo or the mantle (none on children).
	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USkeletalMeshComponent> Under;

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USkeletalMeshComponent> Over;

	// Puts on the garments of her sex, age and house; false if they are not imported (then the body is painted). Gives
	// the colour of the garment underneath and its hem (cm of the mannequin at rest), for the paint of the body.
	bool PutOnClothes(int32 AgeYears, FLinearColor& OutUnder, float& OutHemCm);

	// Where a handle lies in her right palm, in the space of the hand bone: X along it towards the index finger, Z from
	// it into the palm ("agarres_convenio" of the manifest of the tools).
	FTransform PalmGrip() const;
	void ShowTool(const FString& Piece);
	void PlaceTool();
	void AimTool();
	FString ToolThere; // what replaces the load of the way once she is there
	bool bLoaded = false;
	bool bToolAimed = false;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Tool;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Fleece; // spinning: the raw wool in the left hand, and the strand drawn from it

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Strand;

	FString ToolName;

	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> OwnWalk; // the walk of her body (WalkAnim is the one in use)

	UPROPERTY()
	TObjectPtr<UAnimSequence> RunAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> GestureAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Playing;

	int32 DressedAge = -1;
	int32 Household = 0;
	int32 PersonId = 0;
	bool bMale = false;
	float MeshHeightCm = 180.0f;
	float WalkAnimCmPerSecond = 150.0f;
	float OwnWalkCmPerSecond = 150.0f;
	float RunAnimCmPerSecond = 375.0f; // the jog of the pack at scale 1 (by eye)
	float HeightJitter = 1.0f;
	float Scale = 1.0f;

	TArray<FVector> Route;     // points still to reach (ground height read on the way)
	int32 RouteIndex = 0;
	FVector Destination = FVector::ZeroVector;
	FName CurrentArea;
	bool bHasDestination = false;

	enum class EStage : uint8
	{
		Walk,
		FadeOut,     // fading before the jump (P1036)
		FadeIn,      // fading back after it
		MontageOut,  // the screen going black before the jump of the one followed (P1320)
	};
	EStage Stage = EStage::Walk;
	double StageSeconds = 0.0;
	double PendingKeepCm = 0.0;
	double TripSeconds = 0.0;    // walked of this trip (the clock's pause does not count)
	bool bCountedLate = false;
	float FacingYaw = 0.0f;
	bool bPaused = false;
	bool bAsleep = false;
	bool bAwaited = false;
	bool bLed = false;
	int32 LedJumps = 0;
	double LedStill = 0.0; // seconds without moving
	TOptional<float> Facing;
};
