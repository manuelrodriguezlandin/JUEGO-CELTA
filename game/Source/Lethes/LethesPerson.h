// A living person of the castro (U1 criterion 5, the start of U2): Epic's mannequin (Manny for men, Quinn for
// women; the Third Person pack in /Game/Characters, tools/unreal/maniqui.ps1) with a walk and a stand,
// scaled to the heights of the bible. ALethesScene tells her where to go each slot (GoTo); she walks there:
// - along the navigation mesh when the level has one that reaches both ends (the croa, ADR 0045);
// - else along the paths of data/lugares_terreno.json, through the croa (FLethesPlaces::Route);
// - else straight; always on the relief (a vertical trace each frame).
// Far trips: at x1 she walks at a normal pace (1.3x when late) and, only out of the camera's sight, the middle
// of the way is cut short to arrive in time (P1271, P1272); at x2-x3 and "until the next warning" whoever
// goes far is put in her place at once (P1036; the short fade needs a dithered material, Xoan).
// No collision: the people never stop the camera's ground traces nor each other.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "LethesPerson.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
class FLethesPlaces;

// What the scene gives every person: the mannequin and its two animations (found once by name).
struct FLethesBody
{
	USkeletalMesh* Mesh = nullptr;
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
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
	// for the route along the paths. ArriveBy: world real time by which she should be there. bJump: put
	// her there at once (x2-x3 far away, until the next warning, or the first placement).
	void GoTo(const FVector& Destination, FName Area, double ArriveBy, bool bJump, const FLethesPlaces& Places);

	// The animation of her task once she is there (U2-U3, the gesture table); null: stand.
	void SetGesture(UAnimSequence* Gesture);

	// The pause of the clock: it stops where it is, and so do its animations.
	void SetPaused(bool bInPaused);

	int32 GetPersonId() const { return PersonId; }

	// Normal pace (P1271) and the most she hurries (P1272).
	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float WalkCmPerSecond = 130.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Walk")
	float HurryFactor = 1.3f;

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
	void CutShort(double KeepCm);

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> GestureAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Playing;

	int32 PersonId = 0;
	bool bMale = false;
	float MeshHeightCm = 180.0f;
	float WalkAnimCmPerSecond = 150.0f;
	float HeightJitter = 1.0f;
	float Scale = 1.0f;

	TArray<FVector> Route;     // points still to reach (ground height read on the way)
	int32 RouteIndex = 0;
	FVector Destination = FVector::ZeroVector;
	FName CurrentArea;
	double ArriveBySeconds = 0.0;
	bool bHasDestination = false;
	float FacingYaw = 0.0f;
	bool bPaused = false;
};
