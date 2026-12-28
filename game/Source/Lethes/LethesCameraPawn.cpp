// The camera of the gestor (demo-unreal.md 5.3). See LethesCameraPawn.h.
#include "LethesCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "GalSimSubsystem.h"
#include "LethesGround.h"
#include "LethesPerson.h"
#include "LethesPlaces.h"

ALethesCameraPawn::ALethesCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SceneRoot);
	Camera->bUsePawnControlRotation = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	SetActorEnableCollision(false);
}

void ALethesCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	// Start where the level puts the pawn (the PlayerStart of primera_nivel.py, north-west of the croa),
	// looking at the croa with -10 degrees.
	const FVector Start = GetActorLocation();
	const FVector ToCroa = LookAtOnStart - Start;
	YawDeg = FMath::RadiansToDegrees(FMath::Atan2(ToCroa.Y, ToCroa.X));
	PitchDeg = StartPitchDeg;
	SetFromLocation(Start);
	ApplyState(0.0f);
	// Close views for the tests (tools/unreal/primera.ps1 -Altura, -Angulo, -Rumbo and -Mirar): metres above the ground,
	// degrees below the horizon and the point looked at, metres east and north of the croa.
	float StartHeightM = 0.0f;
	float DownDeg = 0.0f;
	float East = 0.0f;
	float North = 0.0f;
	if (FParse::Value(FCommandLine::Get(), TEXT("LethesAngulo="), DownDeg))
	{
		PitchDeg = -static_cast<double>(DownDeg);
	}
	float Bearing = 0.0f; // compass degrees: 0 north, 90 east
	if (FParse::Value(FCommandLine::Get(), TEXT("LethesRumbo="), Bearing))
	{
		YawDeg = static_cast<double>(Bearing) - 90.0;
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("LethesAltura="), StartHeightM))
	{
		FParse::Value(FCommandLine::Get(), TEXT("LethesEste="), East);
		FParse::Value(FCommandLine::Get(), TEXT("LethesNorte="), North);
		HeightCm = static_cast<double>(StartHeightM) * 100.0;
		LookAt(FVector(LookAtOnStart.X + East * 100.0, LookAtOnStart.Y - North * 100.0, LookAtOnStart.Z));
	}
	ConfigurePlayer();
	FParse::Value(FCommandLine::Get(), TEXT("LethesSeguir="), FollowOnStart);
}

void ALethesCameraPawn::ConfigurePlayer()
{
	// Spawned by the game mode before it is possessed: this runs again from PawnClientRestart.
	APlayerController* Player = Cast<APlayerController>(Controller);
	if (Player == nullptr || bPlayerConfigured)
	{
		return;
	}
	bPlayerConfigured = true;
	// The cursor stays: the selection of U2 needs it, and the orbit reads its movement.
	Player->bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Player->SetInputMode(Mode);
	AddMappingContext();
}

void ALethesCameraPawn::MakeDefaultInput()
{
	if (bInputMade)
	{
		return;
	}
	bInputMade = true;
	const auto MakeAction = [this](UInputAction*& Action, const TCHAR* Name, EInputActionValueType Type) -> bool
	{
		if (Action != nullptr)
		{
			return false; // the level gave its own
		}
		Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = Type;
		return true;
	};
	UInputAction* Move = MoveAction;
	UInputAction* Zoom = ZoomAction;
	UInputAction* Turn = TurnAction;
	UInputAction* Orbit = OrbitAction;
	UInputAction* Fast = FastAction;
	UInputAction* Pause = PauseAction;
	UInputAction* Speeds = SpeedAction;
	MakeAction(Move, TEXT("IA_Gestor_Mover"), EInputActionValueType::Axis2D);
	MakeAction(Zoom, TEXT("IA_Gestor_Acercar"), EInputActionValueType::Axis1D);
	MakeAction(Turn, TEXT("IA_Gestor_Girar"), EInputActionValueType::Axis1D);
	MakeAction(Orbit, TEXT("IA_Gestor_Orbitar"), EInputActionValueType::Boolean);
	MakeAction(Fast, TEXT("IA_Gestor_Rapido"), EInputActionValueType::Boolean);
	MakeAction(Pause, TEXT("IA_Gestor_Pausa"), EInputActionValueType::Boolean);
	MakeAction(Speeds, TEXT("IA_Gestor_Velocidad"), EInputActionValueType::Axis1D);
	MoveAction = Move;
	ZoomAction = Zoom;
	TurnAction = Turn;
	OrbitAction = Orbit;
	FastAction = Fast;
	PauseAction = Pause;
	SpeedAction = Speeds;
	if (MappingContext != nullptr)
	{
		return; // the level's context maps its own keys
	}
	MappingContext = NewObject<UInputMappingContext>(this, FName(TEXT("IMC_Gestor")));
	// PC: comprobar firma (UInputMappingContext::MapKey returns FEnhancedActionKeyMapping& in UE 5.x).
	const auto Map = [this](UInputAction* Action, const FKey& Key, bool bSwizzle, bool bNegate, float Times = 1.0f)
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
		if (Times != 1.0f)
		{
			// One action for the four speed keys: the key 3 gives 3.
			UInputModifierScalar* Scalar = NewObject<UInputModifierScalar>(this);
			Scalar->Scalar = FVector(Times, Times, Times);
			Mapping.Modifiers.Add(Scalar);
		}
		if (bSwizzle)
		{
			// A key gives X; forward and back go to Y of the Axis2D.
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(this);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(this));
		}
	};
	Map(MoveAction, EKeys::W, true, false);
	Map(MoveAction, EKeys::Up, true, false);
	Map(MoveAction, EKeys::S, true, true);
	Map(MoveAction, EKeys::Down, true, true);
	Map(MoveAction, EKeys::D, false, false);
	Map(MoveAction, EKeys::Right, false, false);
	Map(MoveAction, EKeys::A, false, true);
	Map(MoveAction, EKeys::Left, false, true);
	Map(ZoomAction, EKeys::MouseWheelAxis, false, false);
	Map(TurnAction, EKeys::E, false, false);
	Map(TurnAction, EKeys::Q, false, true);
	Map(OrbitAction, EKeys::MiddleMouseButton, false, false);
	Map(FastAction, EKeys::LeftShift, false, false);
	Map(FastAction, EKeys::RightShift, false, false);
	Map(PauseAction, EKeys::SpaceBar, false, false);
	Map(SpeedAction, EKeys::One, false, false, 1.0f);
	Map(SpeedAction, EKeys::Two, false, false, 2.0f);
	Map(SpeedAction, EKeys::Three, false, false, 3.0f);
	Map(SpeedAction, EKeys::Four, false, false, 4.0f);
}

void ALethesCameraPawn::AddMappingContext()
{
	if (bMappingAdded || MappingContext == nullptr)
	{
		return;
	}
	const APlayerController* Player = Cast<APlayerController>(Controller);
	ULocalPlayer* Local = Player != nullptr ? Player->GetLocalPlayer() : nullptr;
	// PC: comprobar firma (ULocalPlayer::GetSubsystem<T>(ULocalPlayer*) is the form of the UE 5 templates).
	UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Local);
	if (Input != nullptr)
	{
		Input->AddMappingContext(MappingContext, 0);
		bMappingAdded = true;
		UE_LOG(LogTemp, Log, TEXT("Lethes: camara del gestor con Enhanced Input (%s)"), *MappingContext->GetName());
	}
}

void ALethesCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	MakeDefaultInput();
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	bEnhancedInput = Input != nullptr;
	if (Input == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: sin Enhanced Input (Config/DefaultInput.ini): la camara lee las teclas a mano"));
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALethesCameraPawn::OnMove);
	Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ALethesCameraPawn::OnZoom);
	Input->BindAction(TurnAction, ETriggerEvent::Triggered, this, &ALethesCameraPawn::OnTurn);
	Input->BindAction(OrbitAction, ETriggerEvent::Started, this, &ALethesCameraPawn::OnOrbitStarted);
	Input->BindAction(OrbitAction, ETriggerEvent::Completed, this, &ALethesCameraPawn::OnOrbitCompleted);
	Input->BindAction(FastAction, ETriggerEvent::Started, this, &ALethesCameraPawn::OnFastStarted);
	Input->BindAction(FastAction, ETriggerEvent::Completed, this, &ALethesCameraPawn::OnFastCompleted);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ALethesCameraPawn::OnPause);
	Input->BindAction(SpeedAction, ETriggerEvent::Started, this, &ALethesCameraPawn::OnSpeed);
}

UGalSimSubsystem* ALethesCameraPawn::Sim() const
{
	const UGameInstance* Game = GetGameInstance();
	return Game != nullptr ? Game->GetSubsystem<UGalSimSubsystem>() : nullptr;
}

void ALethesCameraPawn::OnPause(const FInputActionValue& Value)
{
	if (UGalSimSubsystem* Clock = Sim())
	{
		Clock->TogglePause();
	}
}

void ALethesCameraPawn::OnSpeed(const FInputActionValue& Value)
{
	// 1 x1, 2 x2, 3 x3, 4 until the next warning (EGalSimSpeed 1-4).
	const int32 Key = FMath::RoundToInt(Value.Get<float>());
	UGalSimSubsystem* Clock = Sim();
	if (Clock != nullptr && Key >= 1 && Key <= 4)
	{
		Clock->SetSpeedMode(static_cast<EGalSimSpeed>(Key));
	}
}

AActor* ALethesCameraPawn::FindPerson(int32 PersonId) const
{
	for (TActorIterator<ALethesPerson> It(GetWorld()); It; ++It)
	{
		if (It->GetPersonId() == PersonId)
		{
			return *It;
		}
	}
	return nullptr;
}

void ALethesCameraPawn::FollowPerson(int32 PersonId)
{
	Followed = PersonId != 0 ? FindPerson(PersonId) : nullptr;
	FollowedId = Followed != nullptr ? PersonId : 0;
	UE_LOG(LogTemp, Log, TEXT("Lethes: camara %s"), FollowedId != 0 ? *FString::Printf(TEXT("sigue a %d"), FollowedId) : TEXT("suelta"));
}

void ALethesCameraPawn::PawnClientRestart()
{
	Super::PawnClientRestart();
	ConfigurePlayer();
	AddMappingContext();
}

void ALethesCameraPawn::OnMove(const FInputActionValue& Value)
{
	MoveInput += Value.Get<FVector2D>(); // used and cleared each frame (Triggered fires every frame held)
}

void ALethesCameraPawn::OnZoom(const FInputActionValue& Value)
{
	const float Notches = Value.Get<float>();
	if (Notches == 0.0f || EmbodiedId != 0)
	{
		return;
	}
	// Towards the point looked at (wheel forward) or away from it; the pitch stays.
	const FVector Centre = Pivot();
	const double Factor = FMath::Pow(1.0 - static_cast<double>(ZoomStep), static_cast<double>(Notches));
	SetFromLocation(Centre + (CameraLocation() - Centre) * Factor);
}

void ALethesCameraPawn::OnTurn(const FInputActionValue& Value)
{
	TurnInput += Value.Get<float>();
}

void ALethesCameraPawn::OnOrbitStarted(const FInputActionValue& Value)
{
	if (EmbodiedId != 0)
	{
		return;
	}
	bOrbiting = true;
	bHasLastMouse = false;
	OrbitPivot = Pivot();
}

void ALethesCameraPawn::OnOrbitCompleted(const FInputActionValue& Value)
{
	bOrbiting = false;
}

void ALethesCameraPawn::OnFastStarted(const FInputActionValue& Value)
{
	bFast = true;
}

void ALethesCameraPawn::OnFastCompleted(const FInputActionValue& Value)
{
	bFast = false;
}

void ALethesCameraPawn::PollKeys()
{
	const APlayerController* Player = Cast<APlayerController>(Controller);
	if (Player == nullptr)
	{
		return;
	}
	const auto Down = [Player](const FKey& Key) { return Player->IsInputKeyDown(Key) ? 1.0 : 0.0; };
	MoveInput += FVector2D(Down(EKeys::D) + Down(EKeys::Right) - Down(EKeys::A) - Down(EKeys::Left),
		Down(EKeys::W) + Down(EKeys::Up) - Down(EKeys::S) - Down(EKeys::Down));
	TurnInput += static_cast<float>(Down(EKeys::E) - Down(EKeys::Q));
	bFast = Down(EKeys::LeftShift) + Down(EKeys::RightShift) > 0.0;
	const bool bMiddle = Down(EKeys::MiddleMouseButton) > 0.0;
	if (bMiddle && !bOrbiting)
	{
		bHasLastMouse = false;
		OrbitPivot = Pivot();
	}
	bOrbiting = bMiddle;
	// Space and 1-4, once per press.
	const FKey Keys[5] = {EKeys::SpaceBar, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const bool bDown = Down(Keys[Index]) > 0.0;
		if (bDown && !KeysDown[Index])
		{
			if (Index == 0)
			{
				OnPause(FInputActionValue());
			}
			else if (UGalSimSubsystem* Clock = Sim())
			{
				Clock->SetSpeedMode(static_cast<EGalSimSpeed>(Index));
			}
		}
		KeysDown[Index] = bDown;
	}
}

void ALethesCameraPawn::LookFrom(const FVector& GroundPoint, double InHeightCm, double InPitchDeg)
{
	HeightCm = InHeightCm;
	PitchDeg = FMath::Clamp(InPitchDeg, static_cast<double>(MinPitchDeg), static_cast<double>(MaxPitchDeg));
	LookAt(GroundPoint);
}

void ALethesCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bTestView)
	{
		return;
	}
	if (!bEnhancedInput)
	{
		PollKeys();
	}
	else if (!bMappingAdded)
	{
		AddMappingContext();
	}
	if (EmbodiedId != 0)
	{
		TickBody(DeltaSeconds);
		return;
	}

	// Move on the plan, faster the higher it is.
	const double Speed = MoveSpeedAt100mCmPerSecond * FMath::Clamp(HeightCm / 10000.0, 0.15, 4.0) * (bFast ? FastMultiplier : 1.0);
	const double Yaw = FMath::DegreesToRadians(YawDeg);
	const FVector2D Ahead(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2D Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
	const FVector2D Input(FMath::Clamp(MoveInput.X, -1.0, 1.0), FMath::Clamp(MoveInput.Y, -1.0, 1.0));
	PlanCm += (Ahead * Input.Y + Right * Input.X) * Speed * DeltaSeconds;
	MoveInput = FVector2D::ZeroVector;

	// Following (P1320): moving lets her go; else she stays in the middle (also after her montage cut).
	if (FollowOnStart != 0 && FollowedId == 0)
	{
		if (FindPerson(FollowOnStart) != nullptr)
		{
			FollowPerson(FollowOnStart);
			FollowOnStart = 0;
		}
	}
	if (FollowedId != 0 && (!Input.IsNearlyZero() || Followed == nullptr || Followed->IsActorBeingDestroyed()))
	{
		FollowPerson(0);
	}
	if (Followed != nullptr)
	{
		const double Down = FMath::Max(FMath::Tan(FMath::DegreesToRadians(-PitchDeg)), 0.05);
		const double Back = FMath::Min(HeightCm / Down, static_cast<double>(MaxPivotDistanceCm));
		const double Toward = FMath::DegreesToRadians(YawDeg);
		const FVector Her = Followed->GetActorLocation();
		PlanCm = FVector2D(Her.X - FMath::Cos(Toward) * Back, Her.Y - FMath::Sin(Toward) * Back);
	}

	// Q/E: round the point looked at.
	if (TurnInput != 0.0f)
	{
		TurnAround(Pivot(), FMath::Clamp(TurnInput, -1.0f, 1.0f) * TurnDegPerSecond * DeltaSeconds);
		TurnInput = 0.0f;
	}

	// The middle button: round the point it was pressed on, with the movement of the cursor.
	if (bOrbiting)
	{
		const APlayerController* Player = Cast<APlayerController>(Controller);
		float MouseX = 0.0f;
		float MouseY = 0.0f;
		if (Player != nullptr && Player->GetMousePosition(MouseX, MouseY))
		{
			const FVector2D Mouse(MouseX, MouseY);
			if (bHasLastMouse)
			{
				const FVector2D Delta = Mouse - LastMouse;
				const double Distance = FVector::Dist(CameraLocation(), OrbitPivot);
				YawDeg += Delta.X * OrbitDegPerPixel;
				PitchDeg = FMath::Clamp(PitchDeg - Delta.Y * OrbitDegPerPixel, static_cast<double>(MinPitchDeg),
					static_cast<double>(MaxPitchDeg));
				SetFromLocation(OrbitPivot - Forward() * Distance);
			}
			LastMouse = Mouse;
			bHasLastMouse = true;
		}
	}
	ApplyState(DeltaSeconds);
}

void ALethesCameraPawn::SetInsideExposure(bool bInside, float MinEv, float MaxEv)
{
	FPostProcessSettings& Eye = Camera->PostProcessSettings;
	Eye.bOverride_AutoExposureMinBrightness = bInside;
	Eye.bOverride_AutoExposureMaxBrightness = bInside;
	Eye.AutoExposureMinBrightness = MinEv;
	Eye.AutoExposureMaxBrightness = MaxEv;
}

void ALethesCameraPawn::SetOutsideDarkness(float Darkness, bool bInside, float Burnt)
{
	constexpr float DayBias = 0.35f;  // the engine's own, 1, washes the colours of the ground and the wool
	constexpr float NightBias = -2.0f;
	FPostProcessSettings& Eye = Camera->PostProcessSettings;
	Eye.bOverride_AutoExposureBias = !bInside; // inside, that of SetInsideExposure and the engine's
	// From her eyes, with only dark ground before them, the engine opens the iris until her own hands go white.
	constexpr float DownBias = -1.1f;
	// So it does over burnt ground, that then looks like dry earth.
	constexpr float BurntBias = -1.7f;
	BurntSeen = FMath::FInterpTo(BurntSeen, Burnt, GetWorld()->GetDeltaSeconds(), 1.5f);
	const float Down = bInHerEyes ? static_cast<float>(FMath::SmoothStep(10.0, 55.0, -Camera->GetComponentRotation().Pitch)) : 0.0f;
	Eye.AutoExposureBias = FMath::Lerp(DayBias + FMath::Min(DownBias * Down, BurntBias * BurntSeen), NightBias, Darkness);
	// By moonlight the eye hardly sees colours, and what it sees looks blue.
	Eye.bOverride_ColorSaturation = Darkness > 0.0f;
	Eye.ColorSaturation = FVector4(1.0, 1.0, 1.0, FMath::Lerp(1.0, 0.4, static_cast<double>(Darkness)));
	Eye.bOverride_ColorGain = Darkness > 0.0f;
	Eye.ColorGain = FMath::Lerp(FVector4(1.0, 1.0, 1.0, 1.0), FVector4(0.78, 0.92, 1.3, 1.0), static_cast<double>(Darkness));
}

void ALethesCameraPawn::TurnToSee(const FVector& Point)
{
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesTurnToSee), true, this);
	const FVector Offset = GetActorLocation() - Point;
	for (const double Turn : {0.0, 45.0, -45.0, 90.0, -90.0, 135.0, -135.0, 180.0})
	{
		if (!GetWorld()->LineTraceTestByObjectType(Point, Point + Offset.RotateAngleAxis(Turn, FVector::UpVector), Solid, Params))
		{
			if (Turn != 0.0)
			{
				YawDeg = FRotator::NormalizeAxis(YawDeg + Turn);
				LookAt(FVector(Point.X, Point.Y, Point.Z));
			}
			return;
		}
	}
}

void ALethesCameraPawn::SetTestView(const FVector& Location, const FRotator& Rotation)
{
	bTestView = true;
	SetActorLocationAndRotation(Location, Rotation);
}

FVector ALethesCameraPawn::Forward() const
{
	return FRotator(PitchDeg, YawDeg, 0.0).Vector();
}

FVector ALethesCameraPawn::CameraLocation() const
{
	return GetActorLocation();
}

double ALethesCameraPawn::GroundUnder(double X, double Y) const
{
	return LethesGround::Z(GetWorld(), X, Y, bHasGround ? SmoothGroundCm : LookAtOnStart.Z, this);
}

FVector ALethesCameraPawn::Pivot() const
{
	// Where the view meets the ground; past MaxPivotDistanceCm, a point that far ahead on the ground.
	const FVector From = CameraLocation();
	const FVector Ahead = Forward();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesCameraPivot), true, this);
	FHitResult Hit;
	if (GetWorld() != nullptr &&
		GetWorld()->LineTraceSingleByObjectType(Hit, From, From + Ahead * MaxPivotDistanceCm,
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return Hit.ImpactPoint;
	}
	const FVector2D Flat = FVector2D(Ahead.X, Ahead.Y).GetSafeNormal();
	const double X = From.X + Flat.X * MaxPivotDistanceCm;
	const double Y = From.Y + Flat.Y * MaxPivotDistanceCm;
	return FVector(X, Y, GroundUnder(X, Y));
}

void ALethesCameraPawn::SetFromLocation(const FVector& Location)
{
	PlanCm = FVector2D(Location.X, Location.Y);
	HeightCm = Location.Z - GroundUnder(Location.X, Location.Y);
}

void ALethesCameraPawn::TurnAround(const FVector& Centre, float DeltaYawDeg)
{
	const FVector2D C(Centre.X, Centre.Y);
	const double Turn = FMath::DegreesToRadians(static_cast<double>(DeltaYawDeg));
	const FVector2D Offset = PlanCm - C;
	PlanCm = C + FVector2D(Offset.X * FMath::Cos(Turn) - Offset.Y * FMath::Sin(Turn),
		Offset.X * FMath::Sin(Turn) + Offset.Y * FMath::Cos(Turn));
	YawDeg += DeltaYawDeg;
}

void ALethesCameraPawn::LookAt(const FVector& GroundPoint)
{
	const double Down = FMath::Max(FMath::Tan(FMath::DegreesToRadians(-PitchDeg)), 0.05);
	const double Back = FMath::Min(HeightCm / Down, static_cast<double>(MaxPivotDistanceCm));
	const double Yaw = FMath::DegreesToRadians(YawDeg);
	PlanCm = FVector2D(GroundPoint.X - FMath::Cos(Yaw) * Back, GroundPoint.Y - FMath::Sin(Yaw) * Back);
	ApplyState(0.0f);
}

void ALethesCameraPawn::ApplyState(float DeltaSeconds)
{
	// Inside the crop of the fine relief (data/lugares_terreno.json "marco").
	const UGameInstance* Game = GetGameInstance();
	const UGalSimSubsystem* Sim = Game != nullptr ? Game->GetSubsystem<UGalSimSubsystem>() : nullptr;
	const FBox2D Crop = FLethesPlaces::Get(Sim != nullptr ? Sim->GetDataDirectory() : FString()).CropCm();
	PlanCm.X = FMath::Clamp(PlanCm.X, Crop.Min.X + CropMarginCm, Crop.Max.X - CropMarginCm);
	PlanCm.Y = FMath::Clamp(PlanCm.Y, Crop.Min.Y + CropMarginCm, Crop.Max.Y - CropMarginCm);

	// The height follows the ground smoothly, but never below MinHeightCm over the ground right under it.
	const double Ground = GroundUnder(PlanCm.X, PlanCm.Y);
	SmoothGroundCm = bHasGround && DeltaSeconds > 0.0f ? FMath::FInterpTo(SmoothGroundCm, Ground, DeltaSeconds, 4.0) : Ground;
	bHasGround = true;
	HeightCm = FMath::Clamp(HeightCm, static_cast<double>(MinHeightCm), static_cast<double>(MaxHeightCm));
	PitchDeg = FMath::Clamp(PitchDeg, static_cast<double>(MinPitchDeg), static_cast<double>(MaxPitchDeg));
	YawDeg = FMath::UnwindDegrees(YawDeg);
	const double Z = FMath::Max(SmoothGroundCm + HeightCm, Ground + MinHeightCm);
	SetActorLocationAndRotation(FVector(PlanCm.X, PlanCm.Y, Z), FRotator(PitchDeg, YawDeg, 0.0));
}
