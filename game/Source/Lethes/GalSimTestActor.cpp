// First scene without art (ADR 0045). See GalSimTestActor.h.
#include "GalSimTestActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"

#include "GalSimSubsystem.h"
#include "GalSimTypes.h"
#include "LethesAmbienceComponent.h"
#include "LethesCameraPawn.h"

namespace GalSimTestScene
{
	// Agenda code 0 is home (c_api.h, GALSIM_PLACE_HOME).
	constexpr int32 HomePlace = 0;
	// Deterministic spread of people around a point, by id.
	FVector Spread(int32 Id, double Radius)
	{
		const double Turn = FMath::Frac(static_cast<double>(Id) * 0.6180339887) * 2.0 * UE_DOUBLE_PI;
		const double Ring = Radius * (0.6 + 0.4 * FMath::Frac(static_cast<double>(Id) * 0.7548776662));
		return FVector(FMath::Cos(Turn) * Ring, FMath::Sin(Turn) * Ring, 0.0);
	}
	const TCHAR* SlotName(int32 Slot)
	{
		return Slot == 0 ? TEXT("manana") : (Slot == 1 ? TEXT("tarde") : TEXT("velada"));
	}
	const TCHAR* SpeedName(EGalSimSpeed Mode)
	{
		switch (Mode)
		{
		case EGalSimSpeed::Paused: return TEXT("pausa");
		case EGalSimSpeed::Fast: return TEXT("x2");
		case EGalSimSpeed::Faster: return TEXT("x3");
		case EGalSimSpeed::UntilWarning: return TEXT("hasta el proximo aviso");
		default: return TEXT("x1");
		}
	}
}

AGalSimTestActor::AGalSimTestActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	// The weather beds of U1a follow the core here until the scene has an actor of its own (sonido.md 17.4).
	Ambience = CreateDefaultSubobject<ULethesAmbienceComponent>(TEXT("Ambience"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	ShapeMaterial = BasicMaterial.Object;

	PeopleAtHome = MakeLayer(TEXT("PeopleAtHome"), CylinderMesh.Object);
	PeopleBuilding = MakeLayer(TEXT("PeopleBuilding"), CylinderMesh.Object);
	PeopleAway = MakeLayer(TEXT("PeopleAway"), CylinderMesh.Object);
	WorksBuilding = MakeLayer(TEXT("WorksBuilding"), CubeMesh.Object);
	WorksDwelling = MakeLayer(TEXT("WorksDwelling"), CubeMesh.Object);
}

UInstancedStaticMeshComponent* AGalSimTestActor::MakeLayer(const TCHAR* Name, UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* Layer = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Layer->SetupAttachment(SceneRoot);
	Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Mesh != nullptr)
	{
		Layer->SetStaticMesh(Mesh);
	}
	return Layer;
}

void AGalSimTestActor::ColorLayer(UInstancedStaticMeshComponent* Layer, const FLinearColor& Color)
{
	if (Layer == nullptr || ShapeMaterial == nullptr)
	{
		return;
	}
	// BasicShapeMaterial has a "Color" vector parameter [to verify in UE 5.8].
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(ShapeMaterial, this);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Layer->SetMaterial(0, Material);
}

UGalSimSubsystem* AGalSimTestActor::GetSim() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	return GameInstance != nullptr ? GameInstance->GetSubsystem<UGalSimSubsystem>() : nullptr;
}

void AGalSimTestActor::BeginPlay()
{
	Super::BeginPlay();
	ColorLayer(PeopleAtHome, FLinearColor(0.55f, 0.55f, 0.6f));
	ColorLayer(PeopleBuilding, FLinearColor(0.9f, 0.45f, 0.1f));
	ColorLayer(PeopleAway, FLinearColor(0.2f, 0.6f, 0.25f));
	ColorLayer(WorksBuilding, FLinearColor(0.45f, 0.3f, 0.15f));
	ColorLayer(WorksDwelling, FLinearColor(0.85f, 0.75f, 0.4f));

	FParse::Value(FCommandLine::Get(), TEXT("LethesCaptura="), CaptureAfterSeconds);
	FParse::Value(FCommandLine::Get(), TEXT("LethesCapturaCada="), CaptureEverySeconds);
	FParse::Value(FCommandLine::Get(), TEXT("LethesSalir="), QuitAfterSeconds);

	if (UGalSimSubsystem* Sim = GetSim())
	{
		Sim->SecondsPerDay = SecondsPerDay;
		if (Sim->SecondsPerDayBySpeed.IsValidIndex(0))
		{
			Sim->SecondsPerDayBySpeed[0] = SecondsPerDay;
		}
		if (bAutoStart && !Sim->IsRunning())
		{
			FParse::Value(FCommandLine::Get(), TEXT("LethesSemilla="), Seed); // primera.ps1 -Semilla
			// -LethesVida: the same founding in Una vida (block 5; tools/unreal/primera.ps1 -Vida, docs/tareas-pc.md 3.27).
			if (FParse::Param(FCommandLine::Get(), TEXT("LethesVida")))
			{
				Sim->StartLife(Seed);
			}
			else
			{
				Sim->StartFounding(Seed);
			}
		}
		FString Speed;
		if (FParse::Value(FCommandLine::Get(), TEXT("LethesVelocidad="), Speed))
		{
			const EGalSimSpeed Mode = Speed == TEXT("aviso") ? EGalSimSpeed::UntilWarning
				: Speed == TEXT("3") ? EGalSimSpeed::Faster
				: Speed == TEXT("2") ? EGalSimSpeed::Fast : EGalSimSpeed::Normal;
			Sim->SetSpeedMode(Mode);
		}
	}
}

void AGalSimTestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UGalSimSubsystem* Sim = GetSim();
	if (Sim == nullptr)
	{
		return;
	}
	const FGalSimSnapshotPtr Snapshot = Sim->GetSnapshot();
	if (!Snapshot.IsValid())
	{
		if (bShowOnScreenInfo && GEngine != nullptr)
		{
			const FString Error = Sim->GetLastError();
			GEngine->AddOnScreenDebugMessage(4501, 0.0f, Error.IsEmpty() ? FColor::White : FColor::Red,
				Error.IsEmpty() ? FString(TEXT("GalSim: creando la fundacion...")) : Error);
		}
		return;
	}
	if (!bDrawStandIns)
	{
		if (ShownDay != -2)
		{
			ShownDay = -2;
			PeopleAtHome->ClearInstances();
			PeopleBuilding->ClearInstances();
			PeopleAway->ClearInstances();
			WorksBuilding->ClearInstances();
			WorksDwelling->ClearInstances();
		}
	}
	else
	{
		if (Snapshot->Date.DaysElapsed != ShownDay)
		{
			ShownDay = Snapshot->Date.DaysElapsed;
			RebuildWorks();
		}
		UpdatePeople(DeltaSeconds);
	}

	if (bPlaceViewer && !bViewerPlaced)
	{
		APlayerController* Controller = GetWorld()->GetFirstPlayerController();
		APawn* Viewer = Controller != nullptr ? Controller->GetPawn() : nullptr;
		if (Viewer != nullptr && Viewer->IsA(ALethesCameraPawn::StaticClass()))
		{
			bViewerPlaced = true; // the camera of the gestor places itself (demo-unreal.md 5.3)
		}
		else if (Viewer != nullptr)
		{
			const FVector Centre = GetActorLocation();
			const FVector From = Centre + ViewerOffsetCm;
			Viewer->SetActorLocation(From);
			Controller->SetControlRotation((Centre - From).Rotation());
			bViewerPlaced = true;
		}
	}

	if (bShowOnScreenInfo && GEngine != nullptr)
	{
		const FGalSimDate& Date = Snapshot->Date;
		const int32 Slot = Sim->GetCurrentSlot();
		int32 OpenWorks = 0;
		for (const FGalSimWork& Work : Snapshot->Works)
		{
			OpenWorks += Work.Status != EGalSimWorkStatus::Closed ? 1 : 0;
		}
		const FString Note = ReliefNote.IsEmpty() ? FString() : FString::Printf(TEXT(" (%s)"), *ReliefNote);
		GEngine->AddOnScreenDebugMessage(4501, 0.0f, FColor::White,
			FString::Printf(TEXT("Castrolandin  %d %s%s, dia %d  |  %s  |  %s  |  %d personas, %d obras abiertas  |  "
			                     "nucleo %.2f ms/dia, lectura %.2f ms"),
				Date.DisplayYear, Date.bBCE ? TEXT("a. C.") : TEXT("d. C."), *Note, Date.DayOfYear + 1,
				GalSimTestScene::SlotName(Slot), GalSimTestScene::SpeedName(Sim->GetSpeedMode()), Snapshot->People.Num(),
				OpenWorks, Snapshot->StepMilliseconds, Snapshot->ReadMilliseconds));
		// The weather of the period shown and the bed that sounds (sonido.md 17.4), to check by ear.
		static const TCHAR* const RainNames[4] = {TEXT("seco"), TEXT("orballo"), TEXT("lluvia"), TEXT("temporal")};
		const FGalSimWeather& Weather = Snapshot->Weather;
		GEngine->AddOnScreenDebugMessage(4502, 0.0f, FColor::White,
			FString::Printf(TEXT("Tiempo: %s%s%s%s  |  lecho %s"),
				Weather.bValid ? RainNames[static_cast<int32>(Weather.RainOf(Slot)) & 3] : TEXT("sin dato"),
				Weather.bWind ? TEXT(", viento") : TEXT(""), Weather.bFrost ? TEXT(", helada al alba") : TEXT(""),
				Weather.bHeat ? TEXT(", calor por la tarde") : TEXT(""),
				Ambience != nullptr ? ULethesAmbienceComponent::BedName(Ambience->CurrentBed) : TEXT("-")));
	}
	CaptureAndQuit();
}

void AGalSimTestActor::CaptureAndQuit()
{
	if (CaptureAfterSeconds < 0.0f && QuitAfterSeconds < 0.0f)
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (FirstSnapshotSeconds < 0.0)
	{
		FirstSnapshotSeconds = Now;
	}
	const double Since = Now - FirstSnapshotSeconds;
	const double NextCapture = static_cast<double>(CaptureAfterSeconds) + CaptureCount * static_cast<double>(CaptureEverySeconds);
	if (!bCaptureRequested && CaptureAfterSeconds >= 0.0f && Since >= NextCapture)
	{
		++CaptureCount;
		bCaptureRequested = CaptureEverySeconds <= 0.0f;
		const FString Name = CaptureCount == 1 ? FString(TEXT("primera_juego.png")) :
			FString::Printf(TEXT("primera_juego_%02d.png"), CaptureCount);
		const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Capturas"), Name);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		UE_LOG(LogTemp, Display, TEXT("Lethes: captura pedida en %s"), *Path);
	}
	if (!bQuitRequested && QuitAfterSeconds >= 0.0f && Since >= QuitAfterSeconds)
	{
		bQuitRequested = true;
		UE_LOG(LogTemp, Display, TEXT("Lethes: salida pedida a los %.0f s"), Since);
		FPlatformMisc::RequestExit(false);
	}
}

void AGalSimTestActor::RebuildWorks()
{
	UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot =
		Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (!Snapshot.IsValid())
	{
		return;
	}
	WorksBuilding->ClearInstances();
	WorksDwelling->ClearInstances();
	for (const FGalSimWork& Work : Snapshot->Works)
	{
		if (Work.Status == EGalSimWorkStatus::Closed || Work.DiameterCm <= 0.0f)
		{
			continue; // closed works and repairs (they have no footprint of their own)
		}
		// The engine cube is 100 cm a side with its pivot in the centre.
		const double Height = 30.0 + 270.0 * static_cast<double>(Work.Progress);
		const double Side = static_cast<double>(Work.DiameterCm) / 100.0;
		const FTransform Box(FRotator(0.0, static_cast<double>(Work.DoorDegrees), 0.0),
			FVector(Work.PositionCm.X, Work.PositionCm.Y, GroundZ(FVector(Work.PositionCm.X, Work.PositionCm.Y, 0.0)) + Height * 0.5),
			FVector(Side, Side, Height / 100.0));
		const bool bDwelling = Work.Status == EGalSimWorkStatus::Habitable || Work.Status == EGalSimWorkStatus::Finished;
		(bDwelling ? WorksDwelling : WorksBuilding)->AddInstance(Box);
	}
}

double AGalSimTestActor::GroundZ(const FVector& Local) const
{
	const UWorld* World = GetWorld();
	if (!bSnapToGround || World == nullptr)
	{
		return 0.0;
	}
	const FTransform& Frame = GetActorTransform();
	const FVector Point = Frame.TransformPosition(FVector(Local.X, Local.Y, 0.0));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GalSimGround), true, this);
	FHitResult Hit;
	// From 200 m above to 400 m below the actor: the relief of Primera spans 151-451 m.
	if (World->LineTraceSingleByObjectType(Hit, Point + FVector(0.0, 0.0, 20000.0), Point - FVector(0.0, 0.0, 40000.0),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return Frame.InverseTransformPosition(Hit.ImpactPoint).Z;
	}
	return 0.0;
}

FVector AGalSimTestActor::TargetOf(const FGalSimPerson& Person, int32 Slot) const
{
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot =
		Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
	const auto WorkAt = [&Snapshot](int32 Id) -> const FGalSimWork*
	{
		return Snapshot.IsValid() && Snapshot->Works.IsValidIndex(Id - 1) ? &Snapshot->Works[Id - 1] : nullptr;
	};

	// Building: around the work.
	if (Now != nullptr && Now->Work != 0)
	{
		if (const FGalSimWork* Work = WorkAt(Now->Work))
		{
			return FVector(Work->PositionCm.X, Work->PositionCm.Y, 0.0) +
				GalSimTestScene::Spread(Person.Id, Work->DiameterCm * 0.5 + 120.0);
		}
	}
	// At work on a site (block 2): at the site's work point on the relief (data/lugares_terreno.json).
	if (Now != nullptr && Now->Place != GalSimTestScene::HomePlace && Snapshot.IsValid() && Person.Sites.IsValidIndex(Slot))
	{
		const int32 Site = Person.Sites[Slot];
		if (Snapshot->SiteHasWorkPoint.IsValidIndex(Site) && Snapshot->SiteHasWorkPoint[Site])
		{
			const FVector& Point = Snapshot->SiteWorkPointsCm[Site];
			return FVector(Point.X, Point.Y, 0.0) + GalSimTestScene::Spread(Person.Id, 400.0);
		}
	}
	// At home: in the dwelling where the house sleeps, or in Alto do Castro.
	if (Now == nullptr || Now->Place == GalSimTestScene::HomePlace)
	{
		if (const FGalSimWork* Work = WorkAt(Person.SleepsInWork))
		{
			return FVector(Work->PositionCm.X, Work->PositionCm.Y, 0.0) +
				GalSimTestScene::Spread(Person.Id, Work->DiameterCm * 0.3);
		}
		if (Person.Housing == EGalSimHousing::OldCastro)
		{
			return OldCastroOffsetCm + GalSimTestScene::Spread(Person.Id, 600.0);
		}
		return GalSimTestScene::Spread(Person.Household, 1500.0) + GalSimTestScene::Spread(Person.Id, 150.0);
	}
	// Elsewhere: each place of the agenda has its spot on a ring (golden angle).
	const double Angle = static_cast<double>(Now->Place) * 2.399963;
	const FVector Anchor(FMath::Cos(Angle) * PlaceRingRadiusCm, FMath::Sin(Angle) * PlaceRingRadiusCm, 0.0);
	return Anchor + GalSimTestScene::Spread(Person.Id, 500.0);
}

void AGalSimTestActor::UpdatePeople(float DeltaSeconds)
{
	UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot =
		Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (!Snapshot.IsValid())
	{
		return;
	}
	const int32 Slot = Sim->GetCurrentSlot();
	const float Step = WalkSpeedCmPerSecond * FMath::Max(Sim->Speed, 1.0f);

	PeopleAtHome->ClearInstances();
	PeopleBuilding->ClearInstances();
	PeopleAway->ClearInstances();
	TMap<int32, FVector> Seen;
	for (const FGalSimPerson& Person : Snapshot->People)
	{
		const FVector Target = TargetOf(Person, Slot);
		const FVector* Previous = Positions.Find(Person.Id);
		FVector Where = Target;
		if (Previous != nullptr && FVector::Dist(*Previous, Target) < 20000.0)
		{
			Where = FMath::VInterpConstantTo(*Previous, Target, DeltaSeconds, Step);
		}
		Seen.Add(Person.Id, Where);

		// The engine cylinder is 100 cm tall and 100 cm wide, pivot in the centre.
		const double Height = FMath::Clamp(75.0 + 6.0 * Person.AgeYears, 75.0, Person.bMale ? 163.0 : 155.0);
		const FTransform Body(FRotator::ZeroRotator, Where + FVector(0.0, 0.0, GroundZ(Where) + Height * 0.5),
			FVector(0.45, 0.45, Height / 100.0));
		const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
		UInstancedStaticMeshComponent* Layer = PeopleAway;
		if (Now != nullptr && Now->Work != 0)
		{
			Layer = PeopleBuilding;
		}
		else if (Now == nullptr || Now->Place == GalSimTestScene::HomePlace)
		{
			Layer = PeopleAtHome;
		}
		Layer->AddInstance(Body);
	}
	Positions = MoveTemp(Seen);
}
