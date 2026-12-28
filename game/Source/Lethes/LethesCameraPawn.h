// The camera of the gestor (demo-unreal.md 5.3, U1 criterion 6): WASD and the arrows move it, the wheel
// brings it closer, Q/E turn it round the point looked at, the middle button orbits, Shift goes fast.
// 5 to 400 m above the ground, pitch from -8 to -70 degrees, starting at -10 so that the horizon is in the
// first frame; never under the ground nor out of the 2 x 2 km of the fine relief. Space pauses and 1-4
// choose the speed (menus.md 12: x1, x2, x3 and until the next warning; UGalSimSubsystem::SetSpeedMode).
// Following a person (P1320): a double click on her (ALethesHud, U2 criterion 5) or "Seguir con la camara" of her
// sheet or her menu call FollowPerson; moving the camera lets her go. -LethesSeguir=<id> follows one from the
// start (tools/unreal/primera.ps1 -Seguir, for the measures of docs/tareas-pc.md 3.22).
//
// In Una vida (Embody, LethesCameraBody.cpp) it is not over the castro but in a person: her eyes, or over her shoulder.
//
// Enhanced Input, with no editor assets: the input actions and the mapping context are made in C++ when
// the pawn is possessed (MakeDefaultInput), unless the level gives its own in the properties below.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"

#include "LethesCameraPawn.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class ALethesPerson;
struct FMinimalViewInfo;
struct FInputActionValue;

UCLASS()
class LETHES_API ALethesCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ALethesCameraPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	// Into a person (Una vida, U4a): a flight down to her eyes and she is led with WASD and the mouse; 0, up again.
	void Embody(int32 PersonId);
	int32 GetEmbodiedId() const { return EmbodiedId; }
	// Turns her eyes to somebody who comes to talk; the mouse takes over.
	void LookTo(int32 PersonId);
	void ToggleShoulder(); // V: from her eyes to over her shoulder and back
	bool IsOverShoulder() const { return bShoulder; }
	// While the wheel is open the mouse is its cursor: she neither looks nor walks.
	void SetCursorFree(bool bFree);
	void TurnView(double DeltaYaw, double DeltaPitch);
	// Whom she looks at (P53), near and with nothing between; 0 nobody.
	int32 GetLookedAtId() const { return LookedAtId; }

	// P46: the field of view of the eyes (75 to 90 degrees) and the sway of the step, which can be taken away.
	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float EyesFov = 82.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float SwayCm = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float LookDegPerUnit = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float WalkCmPerSecond = 160.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float BackCmPerSecond = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float RunCmPerSecond = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float ShoulderBackCm = 340.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Person")
	float FlightSeconds = 2.5f;

	// Puts the camera over a point of the ground looking at it from Yaw (U2: a warning takes the camera
	// to its place). Keeps the height and the pitch.
	UFUNCTION(BlueprintCallable, Category = "Lethes|Camera")
	void LookAt(const FVector& GroundPoint);

	// The same from a height and a pitch (metres above the ground, degrees; the sites of the huts are seen from above).
	void LookFrom(const FVector& GroundPoint, double InHeightCm, double InPitchDeg);

	// Keeps a person in the middle of the view (P1320); 0 lets her go.
	UFUNCTION(BlueprintCallable, Category = "Lethes|Camera")
	void FollowPerson(int32 PersonId);

	UFUNCTION(BlueprintPure, Category = "Lethes|Camera")
	int32 GetFollowedPersonId() const { return FollowedId; }

	// If something stands between the camera and a point (a roof), turns round it to the nearest side from which it is
	// seen, at the same height and tilt; stays where it is when there is none (she is indoors).
	void TurnToSee(const FVector& Point);

	// For the tests of the PC (ALethesHud::Tour): the camera there, with no limits, until the end of the game.
	void SetTestView(const FVector& Location, const FRotator& Rotation);

	// Inside a hut the eye opens only so far (manifest "estados", "exposicion": the night never looks like the day):
	// the brightest and the darkest EV100 of the automatic exposure; off, the level's own.
	void SetInsideExposure(bool bInside, float MinEv, float MaxEv);

	// Outside, how dark it is (0 by day, 1 at night): the eye does not make up for all of it, so that the night is dark.
	// Burnt: how much of what is before it is black ground (ALethesMountain).
	void SetOutsideDarkness(float Darkness, bool bInside, float Burnt = 0.0f);

	// Limits (demo-unreal.md 5.3).
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MinHeightCm = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MaxHeightCm = 40000.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MinPitchDeg = -70.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MaxPitchDeg = -8.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float StartPitchDeg = -10.0f;

	// Where the camera looks when the game starts (the centre of the croa).
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	FVector LookAtOnStart = FVector(0.0, 0.0, 24260.0);

	// Ground speed at 100 m above the ground (it scales with the height), and with Shift.
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MoveSpeedAt100mCmPerSecond = 2500.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float FastMultiplier = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float TurnDegPerSecond = 70.0f;

	// Each notch of the wheel takes the camera this share closer to (or farther from) the point looked at.
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float ZoomStep = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float OrbitDegPerPixel = 0.2f;

	// The point looked at is found along the view up to this far; beyond it the camera turns round a
	// point this far ahead (with -8 degrees the view meets the ground kilometres away).
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float MaxPivotDistanceCm = 60000.0f;

	// Kept this far inside the crop of the fine relief.
	UPROPERTY(EditAnywhere, Category = "Lethes|Camera")
	float CropMarginCm = 2000.0f;

	// Optional assets; without them the pawn makes its own (MakeDefaultInput).
	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> MoveAction; // Axis2D: x right, y forward

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> ZoomAction; // Axis1D: the wheel

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> TurnAction; // Axis1D: E +1, Q -1

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> OrbitAction; // Bool: the middle button held

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> FastAction; // Bool: Shift held

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> PauseAction; // Bool: Space

	UPROPERTY(EditAnywhere, Category = "Lethes|Input")
	TObjectPtr<UInputAction> SpeedAction; // Axis1D: 1, 2, 3 and 4 give 1, 2, 3 and 4 (EGalSimSpeed)

private:
	void MakeDefaultInput();
	void ConfigurePlayer();
	void AddMappingContext();
	void OnMove(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void OnTurn(const FInputActionValue& Value);
	void OnOrbitStarted(const FInputActionValue& Value);
	void OnOrbitCompleted(const FInputActionValue& Value);
	void OnFastStarted(const FInputActionValue& Value);
	void OnFastCompleted(const FInputActionValue& Value);
	void OnPause(const FInputActionValue& Value);
	void OnSpeed(const FInputActionValue& Value);
	AActor* FindPerson(int32 PersonId) const;
	void PollKeys(); // without Enhanced Input (it should not happen): the keys are read each frame
	class UGalSimSubsystem* Sim() const;

	// The camera from its state: a point of the ground plan, the height above the ground under it, yaw
	// and pitch. Everything moves the state; ApplyState clamps it and puts the camera there.
	void ApplyState(float DeltaSeconds);
	FVector Forward() const;
	FVector CameraLocation() const;
	FVector Pivot() const;
	void SetFromLocation(const FVector& Location);
	void TurnAround(const FVector& Centre, float DeltaYawDeg);
	double GroundUnder(double X, double Y) const;

	UPROPERTY(VisibleAnywhere, Category = "Lethes|Camera")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Lethes|Camera")
	TObjectPtr<UCameraComponent> Camera;

	FVector2D PlanCm = FVector2D::ZeroVector;
	double HeightCm = 4000.0;
	double YawDeg = 45.0;
	double PitchDeg = -10.0;
	double SmoothGroundCm = 0.0;
	bool bHasGround = false;
	bool bTestView = false;

	FVector2D MoveInput = FVector2D::ZeroVector;
	float TurnInput = 0.0f;
	bool bOrbiting = false;
	bool bFast = false;
	bool bOrbitHasPivot = false;
	FVector OrbitPivot = FVector::ZeroVector;
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bHasLastMouse = false;
	bool bInputMade = false;
	bool bMappingAdded = false;
	bool bEnhancedInput = false;
	bool bPlayerConfigured = false;
	bool KeysDown[5] = {false, false, false, false, false}; // PollKeys: Space and 1-4 held last frame
	int32 FollowedId = 0;
	int32 FollowOnStart = 0; // -LethesSeguir: followed once she exists

	UPROPERTY()
	TObjectPtr<AActor> Followed;

	// In a person (LethesCameraBody.cpp).
	ALethesPerson* Led() const;
	void TickBody(float DeltaSeconds);
	void ApplyCursor();
	void StartBlend(double Seconds);
	void FaceSomething();
	void LookFor(const ALethesPerson& Her, const FVector& Eyes, const FVector& Way, float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<AActor> Embodied;

	int32 EmbodiedId = 0;
	bool bShoulder = false;
	bool bOverShoulder = false; // and there is room for it
	bool bLeftShoulder = false;
	bool bCursorFree = false;
	float BurntSeen = 0.0f;
	bool bInHerEyes = false;
	int32 SeenLedJumps = 0;
	double LedCm = 0.0;      // walked, for the sway
	double SwayShare = 0.0;
	double TaskShare = 0.0;  // how much her eyes follow her head at a task
	FVector TaskEyes = FVector::ZeroVector;
	double EyesZ = 0.0;
	bool bHasEyesZ = false;
	double EyesOver = 0.0;   // her eyes over her feet, lower while she goes under a lintel
	FTransform BlendFrom;
	float BlendFromFov = 90.0f;
	double BlendSeconds = 0.0;
	double BlendLeft = 0.0;
	int32 LookingAt = 0;
	int32 LookedAtId = 0;
	double LookingSeconds = 0.0;

	UPROPERTY()
	TObjectPtr<AActor> TurningTo;
};
