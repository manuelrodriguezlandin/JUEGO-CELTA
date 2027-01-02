// The castro as the game shows it (U1-U2). See LethesScene.h.
#include "LethesScene.h"

#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Light.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Modules/ModuleManager.h"

#include "GalSimClock.h"
#include "GalSimDayShow.h"
#include "GalSimSubsystem.h"
#include "GalSimTestActor.h"
#include "LethesAnimal.h"
#include "LethesCameraPawn.h"
#include "GalSimCastroShow.h"
#include "LethesDayShow.h"
#include "LethesFields.h"
#include "LethesGround.h"
#include "LethesHeaps.h"
#include "LethesGestures.h"
#include "LethesHut.h"
#include "LethesPerson.h"
#include "LethesPlaces.h"
#include "LethesSky.h"
#include "LethesMountain.h"
#include "LethesSmoke.h"
#include "LethesTurf.h"
#include "LethesTracks.h"

namespace LethesSceneRules
{
	const FName Croa(TEXT("croa"));
	const FName Home(TEXT("casa"));
	const FName AltoDoCastro(TEXT("alto_do_castro"));

	// The inside of a hut goes from new (0) to blackened (1) in two winters of hearth (3.32, "Edad" of the manifest), in
	// a few steps: each change makes its materials again.
	constexpr double SmokeDays = 640.0;
	constexpr double SmokeSteps = 8.0;

	// How many days the footprints of a theft stay (each day of rain also takes them a step down).
	constexpr int32 TrackDays = 5;

	int64 AnimalKey(int32 House, int32 Species, int32 Number)
	{
		return (static_cast<int64>(House) << 24) | (static_cast<int64>(Species) << 16) | static_cast<int64>(Number);
	}

	// How near two people may be put, and how many other corners are tried for the second.
	constexpr double ElbowCm = 120.0;
	constexpr int32 SpotTries = 8;

	// A person's seed for an area: the same corner every day she goes there (Try: another one, if somebody has it).
	uint32 SeedOf(int32 Person, FName Area, int32 Try)
	{
		const uint32 Seed = FLethesPlaces::StableHash(FString::Printf(TEXT("persona/%d/%s"), Person, *Area.ToString()));
		return Try == 0 ? Seed : FLethesPlaces::Mix(Seed, 100 + static_cast<uint32>(Try));
	}

	// A point round a centre at a stable angle, between two radii.
	FVector Around(const FVector2D& Centre, double Z, uint32 Seed, double Inner, double Outer)
	{
		const double Turn = FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 11)) * 2.0 * UE_DOUBLE_PI;
		const double Radius = Inner + (Outer - Inner) * FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 12));
		return FVector(Centre.X + FMath::Cos(Turn) * Radius, Centre.Y + FMath::Sin(Turn) * Radius, Z);
	}

	// How far the nearest of those already placed is.
	double RoomAt(const TArray<FVector2D>& Taken, const FVector& At)
	{
		double Nearest = ElbowCm;
		for (const FVector2D& One : Taken)
		{
			Nearest = FMath::Min(Nearest, FVector2D::Distance(One, FVector2D(At.X, At.Y)));
		}
		return Nearest;
	}

	// The first asset of the registry under a path whose name is one of the wanted ones, in that order.
	template <class T>
	T* FindByName(const TArray<FAssetData>& Assets, const TArray<const TCHAR*>& Names)
	{
		for (const TCHAR* Name : Names)
		{
			for (const FAssetData& Asset : Assets)
			{
				if (Asset.AssetName == FName(Name))
				{
					if (T* Found = Cast<T>(Asset.GetAsset()))
					{
						return Found;
					}
				}
			}
		}
		return nullptr;
	}

	// The first asset whose name contains all the parts (e.g. "Walk" and "Fwd"), for packs that rename them.
	template <class T>
	T* FindByParts(const TArray<FAssetData>& Assets, const TArray<const TCHAR*>& Parts)
	{
		for (const FAssetData& Asset : Assets)
		{
			const FString Name = Asset.AssetName.ToString();
			bool bAll = true;
			for (const TCHAR* Part : Parts)
			{
				bAll = bAll && Name.Contains(Part);
			}
			if (bAll)
			{
				if (T* Found = Cast<T>(Asset.GetAsset()))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}
}

ALethesScene::ALethesScene()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

UGalSimSubsystem* ALethesScene::GetSim() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	return GameInstance != nullptr ? GameInstance->GetSubsystem<UGalSimSubsystem>() : nullptr;
}

void ALethesScene::BeginPlay()
{
	Super::BeginPlay();
	ALethesPerson::Rhythm = FLethesRhythm();
	ALethesPerson::Stats = FLethesTripStats();
	// The cylinders and boxes of the first scene give way to the real pieces; the test actor keeps its
	// line of text, the sound beds and the founding.
	for (TActorIterator<AGalSimTestActor> It(GetWorld()); It; ++It)
	{
		It->bDrawStandIns = false;
	}
	const UGalSimSubsystem* Sim = GetSim();
	const FLethesPlaces& Places = FLethesPlaces::Get(Sim != nullptr ? Sim->GetDataDirectory() : FString());
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMesh* Shape = It->GetStaticMeshComponent()->GetStaticMesh();
		if (Shape != nullptr && Shape->GetName().StartsWith(LethesGround::OldHousePrefix))
		{
			OldHouses.Add(It->GetActorTransform());
			const FBox Bounds = It->GetComponentsBoundingBox(true);
			OldTops.Add(FVector(It->GetActorLocation().X, It->GetActorLocation().Y, Bounds.Max.Z));
		}
	}
	OldHouses.Sort([](const FTransform& A, const FTransform& B)
	{
		const FVector P = A.GetLocation();
		const FVector Q = B.GetLocation();
		return P.X != Q.X ? P.X < Q.X : P.Y < Q.Y;
	});
	ALethesHut::SunShare = 1.0f;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		ALethesHut::SunShare = FMath::Clamp(It->GetLightComponent()->Intensity / 100000.0f, 0.0f, 1.0f);
	}
	UE_LOG(LogTemp, Log, TEXT("Lethes: el sol del nivel es %.5f del de verdad"), ALethesHut::SunShare);
	UE_LOG(LogTemp, Log, TEXT("Lethes: escena con %d solares (%s)"), Places.Plots().Num(),
		Places.IsLoaded() ? TEXT("lugares_terreno.json") : TEXT("sin lugares_terreno.json"));
	if (bShowPeople)
	{
		FindMannequin();
		const FLethesGestures& Gestures = FLethesGestures::Get();
		UE_LOG(LogTemp, Log, TEXT("Lethes: tabla de gestos %s: %d actividades, %d gestos, %d con animacion"),
			Gestures.IsLoaded() ? TEXT("leida") : TEXT("SIN LEER (game/Datos/gestos.json)"), Gestures.ActivityCount(),
			Gestures.GestureCount(), Gestures.AnimatedCount());
	}
}

// Laid in bed in this slot. The state is that of the end of the day (in Una vida, of a day still being lived), so whoever
// falls ill tonight was up all day: the plan of the slot says it too, that sends to rest at home who wakes up in bed.
static bool LethesInBed(const FGalSimPerson& Person, FName Activity)
{
	static const FName Rest(TEXT("descansar"));
	return Person.bInBed && Activity == Rest;
}

FName ALethesScene::GestureFor(const FGalSimPerson& Person, int32 Slot, bool bNight, float SlotShare,
	bool bMinding, const FGalSimSnapshot& Snapshot, FString& OutObject) const
{
	const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
	const FLethesGestures& Gestures = FLethesGestures::Get();
	FLethesGestures::FQuery Query;
	Query.Activity = Now != nullptr ? Now->ActivityLabel : NAME_None;
	Query.Slot = Slot;
	Query.bInBed = LethesInBed(Person, Query.Activity);
	Query.bNight = bNight;
	Query.Place = Now != nullptr ? Now->PlaceLabel : NAME_None;
	if (Person.Sites.IsValidIndex(Slot) && Snapshot.SiteLabels.IsValidIndex(Person.Sites[Slot]))
	{
		Query.Site = Snapshot.SiteLabels[Person.Sites[Slot]];
	}
	// Building: the first task of the work not done yet.
	if (Now != nullptr && Snapshot.Works.IsValidIndex(Now->Work - 1))
	{
		const FGalSimWork& Work = Snapshot.Works[Now->Work - 1];
		for (int32 Task = 0; Task < Work.TaskProgress.Num() && Query.Task.IsNone(); ++Task)
		{
			if (Work.TaskProgress[Task] < 1.0f && Work.TaskLabels.IsValidIndex(Task))
			{
				Query.Task = Work.TaskLabels[Task];
			}
		}
	}
	Query.AgeYears = Person.AgeYears;
	Query.bMinding = bMinding;
	Query.SlotShare = SlotShare;
	const FName Gesture = Gestures.GestureOf(Query);
	OutObject = Gestures.ObjectOf(Gesture, Query.Activity);
	return Gesture;
}

UAnimSequence* ALethesScene::AnimationFor(FName Wanted, bool bBench)
{
	static const FName Fire(TEXT("sentarse_fuego"));
	static const FName Meal(TEXT("comer"));
	static const FName Bench(TEXT("sentarse_banco"));
	const FName Gesture = bBench && (Wanted == Fire || Wanted == Meal) ? Bench : Wanted;
	const FLethesGestures& Gestures = FLethesGestures::Get();
	if (const TObjectPtr<UAnimSequence>* Cached = GestureAnims.Find(Gesture))
	{
		return Cached->Get();
	}
	// By script until Xoan's come (tools/unreal/gestos_crear.py, docs/tareas-pc.md 3.36).
	UAnimSequence* Animation = nullptr;
	const FString Name = Gesture == Bench ? FString(TEXT("A_Gesto_sentarse_banco")) : Gestures.AnimationOf(Gesture);
	if (!Name.IsEmpty())
	{
		const FString Path = FString::Printf(TEXT("/Game/Castro/Gestos/%s.%s"), *Name, *Name);
		Animation = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Animation == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: el gesto %s no tiene %s"), *Gesture.ToString(), *Path);
		}
	}
	GestureAnims.Add(Gesture, Animation);
	return Animation;
}

void ALethesScene::SetPaused(bool bPaused)
{
	for (const TPair<int32, TObjectPtr<ALethesPerson>>& Pair : People)
	{
		if (ALethesPerson* Actor = Pair.Value.Get())
		{
			Actor->SetPaused(bPaused);
		}
	}
	for (const TPair<int64, TObjectPtr<ALethesAnimal>>& Pair : Animals)
	{
		if (ALethesAnimal* Animal = Pair.Value.Get())
		{
			Animal->SetPaused(bPaused);
		}
	}
}

void ALethesScene::FindMannequin()
{
	if (MaleMesh != nullptr && FemaleMesh != nullptr && IdleAnim != nullptr && WalkAnim != nullptr)
	{
		return;
	}
	// The Third Person pack keeps the mannequin under /Game/Characters (UE 5.0-5.3: Mannequins/Animations;
	// 5.4 and later: Mannequins/Anims/Unarmed). Scanned at once: a game started from the editor has not
	// finished its own scan yet. PC: comprobar firma (ScanPathsSynchronous, GetAssetsByPath).
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FString> Paths;
	Paths.Add(TEXT("/Game/Characters"));
	Registry.ScanPathsSynchronous(Paths, false);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByPath(FName(TEXT("/Game/Characters")), Assets, true);
	using namespace LethesSceneRules;
	if (MaleMesh == nullptr)
	{
		MaleMesh = FindByName<USkeletalMesh>(Assets, {TEXT("SKM_Manny"), TEXT("SKM_Manny_Simple"), TEXT("SK_Mannequin")});
	}
	if (FemaleMesh == nullptr)
	{
		FemaleMesh = FindByName<USkeletalMesh>(Assets, {TEXT("SKM_Quinn"), TEXT("SKM_Quinn_Simple")});
	}
	if (IdleAnim == nullptr)
	{
		IdleAnim = FindByName<UAnimSequence>(Assets, {TEXT("MM_Idle"), TEXT("MF_Idle"), TEXT("MF_Unarmed_Idle")});
		IdleAnim = IdleAnim != nullptr ? IdleAnim.Get() : FindByParts<UAnimSequence>(Assets, {TEXT("Idle")});
	}
	if (WalkAnim == nullptr)
	{
		WalkAnim = FindByName<UAnimSequence>(Assets, {TEXT("MM_Walk_Fwd"), TEXT("MF_Unarmed_Walk_Fwd"), TEXT("MM_Unarmed_Walk_Fwd")});
		WalkAnim = WalkAnim != nullptr ? WalkAnim.Get() : FindByParts<UAnimSequence>(Assets, {TEXT("Walk"), TEXT("Fwd")});
	}
	if (RunAnim == nullptr)
	{
		RunAnim = FindByName<UAnimSequence>(Assets, {TEXT("MF_Unarmed_Jog_Fwd"), TEXT("MM_Run_Fwd")});
	}
	if (FemaleMesh == nullptr)
	{
		FemaleMesh = MaleMesh;
	}
	bMannequinMissing = MaleMesh == nullptr;
	UE_LOG(LogTemp, Log, TEXT("Lethes: maniqui %s / %s, estar %s, andar %s (%d recursos en /Game/Characters)"),
		MaleMesh != nullptr ? *MaleMesh->GetName() : TEXT("-"), FemaleMesh != nullptr ? *FemaleMesh->GetName() : TEXT("-"),
		IdleAnim != nullptr ? *IdleAnim->GetName() : TEXT("-"), WalkAnim != nullptr ? *WalkAnim->GetName() : TEXT("-"), Assets.Num());
	if (bMannequinMissing)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: sin maniqui en /Game/Characters (tools/unreal/maniqui.ps1, docs/tareas-pc.md 3.22)"));
	}
}

bool ALethesScene::FastForward() const
{
	// x2, x3 and until the next warning (P1036): whoever goes far is put in her place.
	const UGalSimSubsystem* Sim = GetSim();
	return Sim != nullptr && Sim->GetSpeedMode() >= EGalSimSpeed::Fast;
}

void ALethesScene::UpdateRhythm(UGalSimSubsystem& Sim, int32& OutPhase, float& OutShare)
{
	FLethesRhythm& Rhythm = ALethesPerson::Rhythm;
	double SecondsIn = 0.0;
	double SecondsLeft = 0.0;
	int32 Phase = 0;
	Rhythm.bClock = Sim.GetPhaseWindow(Phase, SecondsIn, SecondsLeft);
	Rhythm.bFast = Sim.GetSpeedMode() == EGalSimSpeed::Fast || Sim.GetSpeedMode() == EGalSimSpeed::Faster;
	Rhythm.SecondsToMid = (SecondsLeft - SecondsIn) * 0.5;
	OutPhase = Sim.IsNight() ? GalSimClock::Night : Sim.GetCurrentSlot();
	OutShare = Rhythm.bClock && SecondsIn + SecondsLeft > 0.0 ? static_cast<float>(SecondsIn / (SecondsIn + SecondsLeft)) : 0.5f;

	// The camera: its frustum, from the player's camera manager (P1319: not only WasRecentlyRendered).
	Rhythm.bCamera = false;
	Rhythm.FollowedId = 0;
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player != nullptr && Player->PlayerCameraManager != nullptr)
	{
		const APlayerCameraManager* Camera = Player->PlayerCameraManager;
		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const FRotator Rotation = Camera->GetCameraRotation();
		const FRotationMatrix Axes(Rotation);
		Rhythm.CameraLocation = Camera->GetCameraLocation();
		Rhythm.CameraForward = Axes.GetScaledAxis(EAxis::X);
		Rhythm.CameraRight = Axes.GetScaledAxis(EAxis::Y);
		Rhythm.CameraUp = Axes.GetScaledAxis(EAxis::Z);
		Rhythm.TanHalfX = FMath::Tan(FMath::DegreesToRadians(static_cast<double>(Camera->GetFOVAngle()) * 0.5));
		Rhythm.TanHalfY = Width > 0 ? Rhythm.TanHalfX * Height / Width : Rhythm.TanHalfX * 9.0 / 16.0;
		Rhythm.bCamera = true;
		if (const ALethesCameraPawn* Pawn = Cast<ALethesCameraPawn>(Player->GetPawn()))
		{
			Rhythm.FollowedId = Pawn->GetFollowedPersonId();
		}
	}

	// DU3a (P1321): at x1, in the middle of each slot, who is on her spot.
	if (Phase != MidPhase || !Rhythm.bClock)
	{
		MidPhase = Rhythm.bClock ? Phase : -1;
		bMidCounted = !Rhythm.bClock || Rhythm.SecondsToMid <= 0.0; // joined past the middle: not this one
	}
	if (!bMidCounted && Rhythm.SecondsToMid <= 0.0)
	{
		bMidCounted = true;
		if (Phase < GalSimClock::Night && Sim.GetSpeedMode() == EGalSimSpeed::Normal)
		{
			for (const TPair<int32, TObjectPtr<ALethesPerson>>& Pair : People)
			{
				if (const ALethesPerson* Actor = Pair.Value.Get())
				{
					++ALethesPerson::Stats.Checked;
					ALethesPerson::Stats.InPlace += Actor->IsInPlace() ? 1 : 0;
				}
			}
		}
	}
}

void ALethesScene::ClearGame()
{
	const auto Empty = [](auto& Actors)
	{
		for (auto& Pair : Actors)
		{
			if (Pair.Value != nullptr)
			{
				Pair.Value->Destroy();
			}
		}
		Actors.Reset();
	};
	Empty(Huts);
	Empty(People);
	Empty(Animals);
	Empty(Tracks);
	LivedSince.Reset();
	Shown.Reset();
	ShownDay = -1;
	ShownPhase = -1;
	ShownDayStep = -1;
	Talker = 0;
	if (Mountain != nullptr)
	{
		Mountain->Forget();
	}
}

void ALethesScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (!Snapshot.IsValid())
	{
		return;
	}
	if (Snapshot->GameNumber != ShownGame)
	{
		ShownGame = Snapshot->GameNumber;
		ClearGame();
	}
	const FLethesPlaces& Places = FLethesPlaces::Get(Sim->GetDataDirectory());
	const int32 Slot = Sim->GetCurrentSlot();
	int32 Phase = 0;
	float SlotShare = 0.5f;
	UpdateRhythm(*Sim, Phase, SlotShare);
	const bool bNight = Phase == GalSimClock::Night;
	const bool bNewSnapshot = Snapshot != Shown;
	const bool bNewDay = Snapshot->Date.DaysElapsed != ShownDay;
	const bool bNewPhase = Phase != ShownPhase;
	// The meal at the start of the evening (P1323) changes the gestures within the slot.
	const bool bMeal = Phase == 2 && SlotShare < 0.1f;
	const bool bMealChanged = bMeal != bShownMeal;
	// The beats of the morning and the evening (GalSimCastroShow.h): the cold, the ring of the assembly, the baskets.
	const int32 CastroBeat = GalSimCastroShow::Beat(Phase, SlotShare);
	const bool bCastroBeatChanged = CastroBeat != ShownCastroBeat;
	ShownCastroBeat = CastroBeat;
	Shown = Snapshot;
	ShownDay = Snapshot->Date.DaysElapsed;
	ShownPhase = Phase;
	bShownMeal = bMeal;
	// The light follows the clock and waits with it; the test of an inside (ShowSample) has its own.
	if (DayLight == nullptr)
	{
		DayLight = GetWorld()->SpawnActor<ALethesSky>();
	}
	const bool bWaits = Sim->bPaused || Sim->GetSpeedMode() == EGalSimSpeed::Paused;
	if (Sample == nullptr && (!bWaits || !bLit || Sim->IsLife() || Sim->IsHeld())) // a theft stops it at night
	{
		bLit = true;
		// A theft waits at nightfall, not in the dead of the night: a night with no moon would leave nothing to see.
		const bool bDusk = bNight && Sim->IsHeld();
		const float SkyShare = (Snapshot->bAssemblyDay || Snapshot->Handovers.Num() > 0 || Snapshot->Pleas.Num() > 0) && Phase == GalSimCastroShow::Evening ? static_cast<float>(GalSimCastroShow::SkyShare(SlotShare)) : SlotShare;
		DayLight->Follow(*Snapshot, bDusk ? 2 : Phase, bDusk ? 0.85f : SkyShare, !Sim->IsLife() && Sim->GetSpeedMode() != EGalSimSpeed::Normal && !bWaits && !Sim->IsHeld(), DeltaSeconds);
	}
	else if (DayLight->IsTesting())
	{
		DayLight->Follow(*Snapshot, Phase, SlotShare, false, DeltaSeconds);
	}
	// What of the day's change is seen now (docs/qa/unreal-sincronia.md 4.1): the snapshot is the end of the day, the
	// clock plays it from its dawn. Redrawn on a new snapshot and at each step of the slot.
	// The share into the phase from the clock itself (also in the pause or held by a card: nothing jumps when it stops).
	const float PhaseShare = Sim->GetPhaseShare();
	const FLethesDayShow Show(*Snapshot, Phase, PhaseShare);
	const int32 DayStep = Phase * 64 + GalSimDayShow::Step(PhaseShare, 32);
	const bool bNewStep = DayStep != ShownDayStep;
	ShownDayStep = DayStep;
	if (bNewPhase || bNewDay)
	{
		// tareas-pc.md 3.39: what is seen at the start of each phase, beside what the day began and ends with.
		UE_LOG(LogTemp, Log, TEXT("Lethes DIA: dia %d fase %d: lena %.1f (alba %.1f, final %.1f), piedra %.1f (alba %.1f, final %.1f), siembra de hoy %.2f, siega acabada %d"),
			Snapshot->Date.DaysElapsed, Phase, Show.WoodLoads(), Snapshot->Dawn.bValid ? Snapshot->Dawn.WoodLoads : -1.0f, Snapshot->Castro.WoodLoads,
			Show.StoneLoads(), Snapshot->Dawn.bValid ? Snapshot->Dawn.StoneLoads : -1.0f, Snapshot->Castro.StoneLoads, Show.SownShare(),
			Show.ReapingDone() ? 1 : 0);
	}
	if (bNewSnapshot && bShowHuts)
	{
		SyncHuts(*Snapshot, Places, Show);
		SyncSmoke(*Snapshot);
		SyncTurf();
	}
	else if (bNewStep && bShowHuts)
	{
		ShowWorks(*Snapshot, Places, Show);
	}
	if (bShowFields && (bNewDay || Show.FieldKey() != ShownFieldKey))
	{
		if (FieldLand == nullptr)
		{
			FieldLand = GetWorld()->SpawnActor<ALethesFields>();
		}
		ShownFieldKey = Show.FieldKey();
		FieldLand->Sync(*Snapshot, Show.SownShare(), Show.ReapingDone());
	}
	if (Mountain == nullptr)
	{
		Mountain = GetWorld()->SpawnActor<ALethesMountain>();
	}
	Mountain->Sync(*Snapshot, Places);
	if (bShowHuts && (bNewDay || Show.HeapKey() != ShownHeapKey))
	{
		ShownHeapKey = Show.HeapKey();
		if (Heaps == nullptr)
		{
			Heaps = GetWorld()->SpawnActor<ALethesHeaps>();
		}
		TArray<int32> Ids = LivedIn.Array();
		Ids.Sort();
		TArray<TPair<FTransform, double>> Homes;
		for (const int32 Id : Ids)
		{
			const TObjectPtr<ALethesHut>* Hut = Huts.Find(Id);
			if (Hut != nullptr && Hut->Get() != nullptr)
			{
				Homes.Emplace(Hut->Get()->GetActorTransform(), Hut->Get()->GetDiameterCm() * 0.5);
			}
		}
		Heaps->Sync(Snapshot->Castro.bValid, Show.WoodLoads(), Show.StoneLoads(), Homes, Places);
	}
	if ((bNewSnapshot || bNewPhase || bMealChanged || bCastroBeatChanged) && bShowPeople && !bMannequinMissing)
	{
		SyncPeople(*Snapshot, Slot, bNight, SlotShare, bNewDay, bNewPhase, Places);
	}
	if ((bNewSnapshot || bNewPhase || (bCastroBeatChanged && Passing.Num() > 0)) && bShowHerds)
	{
		SyncHerds(*Snapshot, Slot, Places, Show);
	}
	if (bNewSnapshot || bNewPhase)
	{
		SyncTracks(*Snapshot, bNewDay, Places, Show);
	}
	for (const TPair<int32, TObjectPtr<ALethesTracks>>& Pair : Tracks)
	{
		if (Pair.Value != nullptr && ALethesPerson::Rhythm.bCamera)
		{
			Pair.Value->Watch(ALethesPerson::Rhythm.CameraLocation);
		}
	}
	// The insides follow the camera and the light, not the day of the core.
	if (bShowHuts && ALethesPerson::Rhythm.bCamera)
	{
		const ELethesInside Inside = bNight ? ELethesInside::Night : Phase == 2 ? ELethesInside::Evening : ELethesInside::Day;
		const double Seconds = GetWorld()->GetTimeSeconds();
		const FVector& Eyes = ALethesPerson::Rhythm.CameraLocation;
		ELethesInside EyesIn = ELethesInside::Day; // by day the eye is free: the sun of the level is not yet in real lux
		for (const TPair<int32, TObjectPtr<ALethesHut>>& Pair : Huts)
		{
			if (ALethesHut* Hut = Pair.Value.Get())
			{
				Hut->ShowInside(Inside, LivedIn.Contains(Pair.Key), AsleepIn.Contains(Pair.Key), Eyes, Seconds);
				EyesIn = Hut->Contains(Eyes) ? Inside : EyesIn;
			}
		}
		if (Sample != nullptr)
		{
			Sample->ShowInside(SampleState, true, true, Eyes, Seconds);
			EyesIn = Sample->Contains(Eyes) ? SampleState : EyesIn;
		}
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (ALethesCameraPawn* Pawn = Player != nullptr ? Cast<ALethesCameraPawn>(Player->GetPawn()) : nullptr)
		{
			Pawn->SetOutsideDarkness(EyesIn == ELethesInside::Day && Sample == nullptr ? DayLight->GetDarkness() : 0.0f, EyesIn != ELethesInside::Day || Sample != nullptr,
				static_cast<float>(Mountain->BurntBefore(Eyes, Player->GetControlRotation())));
			const bool bNightEye = EyesIn == ELethesInside::Night;
			Pawn->SetInsideExposure(EyesIn != ELethesInside::Day, bNightEye ? NightEv : EveningEv, bNightEye ? NightEv + 2.0f : EveningEv + 2.0f);
		}
	}
	if (DayLight != nullptr && ALethesPerson::Rhythm.bCamera)
	{
		const FVector& Eyes = ALethesPerson::Rhythm.CameraLocation;
		const auto Holds = [&Eyes](const ALethesHut* Hut) { return Hut != nullptr && Hut->Contains(Eyes); };
		bool bIndoors = Holds(Sample);
		for (const TPair<int32, TObjectPtr<ALethesHut>>& Pair : Huts)
		{
			bIndoors = bIndoors || Holds(Pair.Value);
		}
		for (const FTransform& Old : OldHouses)
		{
			bIndoors = bIndoors || (FVector::Dist2D(Old.GetLocation(), Eyes) < 260.0 && FMath::Abs(Eyes.Z - Old.GetLocation().Z) < 350.0);
		}
		DayLight->Attend(Eyes, bIndoors, DeltaSeconds);
		if (Smoke == nullptr)
		{
			Smoke = GetWorld()->SpawnActor<ALethesSmoke>();
			SyncSmoke(*Snapshot);
		}
		// The embers covered at night, the broth in the morning, little in the middle of the day and the big fire of the
		// evening, with everybody at home. In the pause it stays in the air.
		const double Fire = bNight ? 0.4 : Phase == 0 ? 0.8 : Phase == 1 ? 0.5 : 1.0;
		Smoke->Drift(Eyes, Fire, DayLight->IsWindy(), DayLight->GetAirColour(), Sim->bPaused ? 0.0f : DeltaSeconds);
		if (Turf == nullptr)
		{
			Turf = GetWorld()->SpawnActor<ALethesTurf>();
			SyncTurf();
		}
		Mountain->Burn(Phase, PhaseShare, Eyes, DayLight->IsWindy(), DayLight->GetAirColour(), Sim->bPaused ? 0.0f : DeltaSeconds);
		Turf->SetBurnt([this](double X, double Y) { return Mountain->BurntAt(X, Y); }, Mountain->BurntVersion());
		Turf->Attend(Eyes, DayLight->IsWindy());
	}
	// In the pause nobody walks and the animations stop (the world waits with the clock).
	const bool bPausedNow = Sim->bPaused || Sim->GetSpeedMode() == EGalSimSpeed::Paused;
	if (bPausedNow != bShownPaused || bNewSnapshot)
	{
		bShownPaused = bPausedNow;
		SetPaused(bPausedNow);
	}

	// A line a minute for the PC session: how the trips went (DU3 will measure it properly).
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now >= NextLogSeconds)
	{
		NextLogSeconds = Now + 60.0;
		int32 InHuts = 0; // animals whose centre is inside a hut or a shelter (0 expected; one just begun over them counts)
		for (const TPair<int64, TObjectPtr<ALethesAnimal>>& Pair : Animals)
		{
			const FVector At = Pair.Value != nullptr ? Pair.Value->GetActorLocation() : FVector::ZeroVector;
			InHuts += ALethesAnimal::Obstacles.ContainsByPredicate([&At](const FVector& Hut)
			{
				return FVector2D::Distance(FVector2D(At.X, At.Y), FVector2D(Hut.X, Hut.Y)) < Hut.Z - 130.0;
			}) ? 1 : 0;
		}
		UE_LOG(LogTemp, Log, TEXT("Lethes: ganado dentro de cabanas: %d de %d"), InHuts, Animals.Num());
		UE_LOG(LogTemp, Log, TEXT("Lethes: %d personas, %d animales, %d cabanas; caminos por NavMesh %d, por los caminos %d, rectos %d; saltos %d"),
			People.Num(), Animals.Num(), Huts.Num(), ALethesPerson::RoutesByNavMesh, ALethesPerson::RoutesByPaths,
			ALethesPerson::RoutesStraight, ALethesPerson::Jumps);
		const FLethesTripStats& Stats = ALethesPerson::Stats;
		UE_LOG(LogTemp, Log,
			TEXT("Lethes DU3: a %d de %d en su sitio a mitad de franja (%.1f %%, >= 95); b %d apariciones secas a la vista a < 120 m (0); "
			     "c %.1f s por encima de 1,7 m/s, maxima %.2f m/s; cortes %d, fundidos %d (%d sin material), montajes %d, tarde cerca %d"),
			Stats.InPlace, Stats.Checked, Stats.Checked > 0 ? 100.0 * Stats.InPlace / Stats.Checked : 100.0, Stats.DryInView,
			Stats.FastSeconds, Stats.MaxCmPerSecond / 100.0, Stats.Cuts, Stats.Fades, Stats.FadesWithoutMaterial, Stats.Montages,
			Stats.LateNear);
	}
}

void ALethesScene::ShowWorks(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places, const FLethesDayShow& Show)
{
	for (const FGalSimWork& Work : Snapshot.Works)
	{
		const TObjectPtr<ALethesHut>* Hut = Huts.Find(Work.Id);
		if (Hut != nullptr && Hut->Get() != nullptr)
		{
			Hut->Get()->ShowWork(Show.Work(Work), Places);
		}
	}
}

void ALethesScene::SyncHuts(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places, const FLethesDayShow& Show)
{
	LivedIn.Reset();
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.SleepsInWork != 0)
		{
			LivedIn.Add(Person.SleepsInWork);
		}
	}
	TSet<int32> Seen;
	for (const FGalSimWork& Work : Snapshot.Works)
	{
		if (!ALethesHut::IsDrawn(Work))
		{
			continue;
		}
		Seen.Add(Work.Id);
		TObjectPtr<ALethesHut>* Found = Huts.Find(Work.Id);
		ALethesHut* Hut = Found != nullptr ? Found->Get() : nullptr;
		if (Hut == nullptr)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Parameters.Owner = this;
			Hut = GetWorld()->SpawnActor<ALethesHut>(ALethesHut::StaticClass(), FTransform::Identity, Parameters);
			if (Hut == nullptr)
			{
				continue;
			}
			Huts.Add(Work.Id, Hut);
		}
		Hut->ShowWork(Show.Work(Work), Places);
		if (LivedIn.Contains(Work.Id))
		{
			const int32 Since = LivedSince.FindOrAdd(Work.Id, Snapshot.Date.DaysElapsed);
			const double Smoked = FMath::Clamp((Snapshot.Date.DaysElapsed - Since) / LethesSceneRules::SmokeDays, 0.0, 1.0);
			Hut->SmokeAge = static_cast<float>(FMath::FloorToDouble(Smoked * LethesSceneRules::SmokeSteps) / LethesSceneRules::SmokeSteps);
		}
	}
	ALethesAnimal::Obstacles.Reset();
	ALethesAnimal::Piles.Reset();
	for (const FGalSimWork& Work : Snapshot.Works)
	{
		const TObjectPtr<ALethesHut>* Hut = Seen.Contains(Work.Id) ? Huts.Find(Work.Id) : nullptr;
		if (Hut != nullptr && Hut->Get() != nullptr)
		{
			const FVector At = Hut->Get()->GetActorLocation();
			ALethesAnimal::Obstacles.Add(FVector(At.X, At.Y, Hut->Get()->GetDiameterCm() * 0.5 + 130.0)); // half a cow
			Hut->Get()->AddPiles(ALethesAnimal::Piles);
		}
	}
	// Inside a dwelling people stand on its floor, not on the relief under it.
	ALethesPerson::Floors.Reset();
	for (const int32 Id : LivedIn)
	{
		const TObjectPtr<ALethesHut>* Hut = Huts.Find(Id);
		if (Hut != nullptr && Hut->Get() != nullptr && Hut->Get()->WorkType == FName(TEXT("cabana_perecedera")))
		{
			const FVector At = Hut->Get()->GetActorLocation();
			ALethesPerson::Floors.Add(FVector4(At.X, At.Y, At.Z + Hut->Get()->GetFloorCm(), Hut->Get()->GetDiameterCm() * 0.5));
		}
	}
	for (const FTransform& Old : OldHouses)
	{
		const FVector At = Old.GetLocation();
		ALethesPerson::Floors.Add(FVector4(At.X, At.Y, At.Z, 220.0)); // under the thatch, not on it
	}
	// A closed work (a shelter that rotted, a hut given up) goes.
	TArray<int32> Gone;
	for (const TPair<int32, TObjectPtr<ALethesHut>>& Pair : Huts)
	{
		if (!Seen.Contains(Pair.Key))
		{
			Gone.Add(Pair.Key);
		}
	}
	for (const int32 Id : Gone)
	{
		if (ALethesHut* Hut = Huts[Id].Get())
		{
			Hut->Destroy();
		}
		Huts.Remove(Id);
	}
}

void ALethesScene::SyncSmoke(const FGalSimSnapshot& Snapshot)
{
	if (Smoke == nullptr)
	{
		return;
	}
	// A house with no fire tonight (FGalSimHouse::Hearth, the core's: no wood set aside) has no smoke. The old castro
	// smokes as it always does: its people are not in the snapshot (docs/qa/unreal-sincronia.md 4.7).
	TSet<int32> Cold;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		const FGalSimHouse* House = Snapshot.Houses.FindByPredicate([&Person](const FGalSimHouse& One) { return One.House == Person.Household; });
		if (Person.SleepsInWork != 0 && House != nullptr && House->Hearth == EGalSimHearth::None)
		{
			Cold.Add(Person.SleepsInWork);
		}
	}
	TArray<ALethesSmoke::FHearth> Hearths;
	for (int32 Index = 0; Index < OldTops.Num(); ++Index)
	{
		ALethesSmoke::FHearth& One = Hearths.AddDefaulted_GetRef();
		One.Top = OldTops[Index];
		One.Flow = 0.6 + 0.4 * ((Index * 5) % 9) / 8.0; // not all alike ("caudal" of the manifest, 0.5 to 1)
	}
	TArray<int32> Ids = LivedIn.Array();
	Ids.Sort();
	for (const int32 Id : Ids)
	{
		const TObjectPtr<ALethesHut>* Hut = Huts.Find(Id);
		if (Hut == nullptr || Hut->Get() == nullptr || Hut->Get()->WorkType != FName(TEXT("cabana_perecedera")) || Cold.Contains(Id))
		{
			continue; // a shelter has its fire outside; a cold hearth, none
		}
		ALethesSmoke::FHearth& One = Hearths.AddDefaulted_GetRef();
		const FVector At = Hut->Get()->GetActorLocation();
		One.Top = FVector(At.X, At.Y, Hut->Get()->GetComponentsBoundingBox(true).Max.Z);
	}
	Smoke->SetHearths(Hearths);
}

void ALethesScene::SyncTurf()
{
	if (Turf == nullptr)
	{
		return;
	}
	TArray<FVector> Bare;
	TArray<int32> Ids;
	Huts.GetKeys(Ids);
	Ids.Sort();
	for (const int32 Id : Ids)
	{
		if (const ALethesHut* Hut = Huts[Id].Get())
		{
			const FVector At = Hut->GetActorLocation();
			Bare.Add(FVector(At.X, At.Y, Hut->GetDiameterCm() * 0.5 + 40.0)); // and the strip where the eaves drip
		}
	}
	for (const FTransform& Old : OldHouses)
	{
		Bare.Add(FVector(Old.GetLocation().X, Old.GetLocation().Y, 330.0));
	}
	Turf->SetBare(Bare);
}

ALethesHut* ALethesScene::AnyLivedIn() const
{
	for (const TPair<int32, TObjectPtr<ALethesHut>>& Pair : Huts)
	{
		if (LivedIn.Contains(Pair.Key) && Pair.Value != nullptr && Pair.Value->WorkType == FName(TEXT("cabana_perecedera")))
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}

ALethesHut* ALethesScene::ShowSample(float DiameterCm, ELethesInside State)
{
	const UGalSimSubsystem* Sim = GetSim();
	const FGalSimSnapshotPtr Snapshot = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	const FGalSimWork* Model = Snapshot.IsValid() ? Snapshot->Works.FindByPredicate([](const FGalSimWork& Work)
	{
		return Work.TypeLabel == FName(TEXT("cabana_perecedera"));
	}) : nullptr;
	if (Model == nullptr)
	{
		return nullptr;
	}
	if (Sample != nullptr)
	{
		Sample->Destroy();
	}
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.Owner = this;
	Sample = GetWorld()->SpawnActor<ALethesHut>(ALethesHut::StaticClass(), FTransform::Identity, Parameters);
	if (Sample == nullptr)
	{
		return nullptr;
	}
	// One of the core's works, as if every task were done, in the middle of the croa.
	FGalSimWork Work = *Model;
	Work.Id = 0;
	Work.Status = EGalSimWorkStatus::Finished;
	Work.Condition = 0;
	Work.DiameterCm = DiameterCm;
	// On a plot with nothing near.
	const FLethesPlaces& Places = FLethesPlaces::Get(Sim->GetDataDirectory());
	Work.PositionCm = FVector2D::ZeroVector;
	for (const FLethesPlot& Plot : Places.Plots())
	{
		const FVector2D At(Plot.PointCm.X, Plot.PointCm.Y);
		if (!Snapshot->Works.ContainsByPredicate([&At](const FGalSimWork& Other) { return FVector2D::Distance(Other.PositionCm, At) < 900.0; }))
		{
			Work.PositionCm = At;
			break;
		}
	}
	for (float& Done : Work.TaskProgress)
	{
		Done = 1.0f;
	}
	Sample->ShowWork(Work, Places);
	SampleState = State;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->IsA<ALight>() || It->IsA<ASkyLight>())
		{
			TArray<ULightComponentBase*> Lamps;
			It->GetComponents(Lamps);
			for (ULightComponentBase* Lamp : Lamps)
			{
				Lamp->SetVisibility(State == ELethesInside::Day);
			}
		}
	}
	return Sample;
}

FVector ALethesScene::HomeOf(int32 Work, const FGalSimSnapshot& Snapshot, FVector2D& OutCentre, float& OutDiameter) const
{
	// The hut as it stands (with its plot's shift), or the core's plan of the work.
	const FGalSimWork* Found = Snapshot.Works.IsValidIndex(Work - 1) ? &Snapshot.Works[Work - 1] : nullptr;
	OutDiameter = Found != nullptr ? Found->DiameterCm : 0.0f;
	if (const TObjectPtr<ALethesHut>* Hut = Huts.Find(Work))
	{
		if (Hut->Get() != nullptr)
		{
			const FVector At = Hut->Get()->GetActorLocation();
			OutCentre = FVector2D(At.X, At.Y);
			return At;
		}
	}
	OutCentre = Found != nullptr ? Found->PositionCm : FVector2D::ZeroVector;
	return FVector(OutCentre.X, OutCentre.Y, 24260.0);
}

FVector ALethesScene::HomeSpot(const FGalSimPerson& Person, int32 Slot, const FGalSimSnapshot& Snapshot, bool bHome, FName Gesture,
	TOptional<float>& OutYaw, bool& bOutBench, int32 Try) const
{
	using namespace LethesSceneRules;
	FVector2D Centre;
	float Diameter = 0.0f;
	const FVector At = HomeOf(Person.SleepsInWork, Snapshot, Centre, Diameter);
	const TObjectPtr<ALethesHut>* Found = Huts.Find(Person.SleepsInWork);
	const ALethesHut* Hut = Found != nullptr ? Found->Get() : nullptr;
	if (Hut == nullptr)
	{
		return Around(Centre, At.Z, SeedOf(Person.Id, Home, Try), 95.0, FMath::Max(Diameter * 0.3, 110.0));
	}
	const FTransform& Plan = Hut->GetActorTransform();
	if (Hut->WorkType != FName(TEXT("cabana_perecedera")))
	{
		// Nobody stands under the branches of a shelter: asleep in it, or by its mouth.
		if (bHome)
		{
			return At;
		}
		const FVector Mouth = Plan.TransformPosition(FVector(Diameter * 0.5 + 180.0, 0.0, 0.0));
		return Around(FVector2D(Mouth.X, Mouth.Y), Mouth.Z, SeedOf(Person.Id, Home, Try), 0.0, 130.0);
	}
	// Who grinds, at the quern; who weaves, at the loom; who is ill, on a bed; the others by the fire and on the bench,
	// each at her own, by turns among those of the house at home.
	static const FName Bed(TEXT("dormir"));
	static const FName Bench(TEXT("sentarse_banco"));
	static const FName Fire(TEXT("sentarse_fuego"));
	static const FName Loom(TEXT("tejer"));
	static const FName Quern(TEXT("moler"));
	static const FName Weaving(TEXT("hilar_tejer"));
	const auto WantedOf = [Slot, bHome](const FGalSimPerson& One, FName Her) -> FName
	{
		const FName Activity = One.Slots.IsValidIndex(Slot) ? One.Slots[Slot].ActivityLabel : NAME_None;
		return LethesInBed(One, Activity) ? Bed : bHome ? NAME_None : Activity == Quern ? Quern : Activity == Weaving && Slot != 2 ? Loom : Her;
	};
	const FName Wanted = WantedOf(Person, NAME_None);
	int32 Turn = 0;
	for (const FGalSimPerson& Other : Snapshot.People)
	{
		Turn += Other.SleepsInWork == Person.SleepsInWork && Other.Id < Person.Id && WantedOf(Other, NAME_None) == Wanted ? 1 : 0;
	}
	const bool bSmall = ALethesHut::IsSmall(Diameter);
	TArray<const FLethesInsideSpot*> Order;
	for (const int32 Pass : {0, 1, 2})
	{
		for (const FLethesInsideSpot& Spot : FLethesInterior::Get().Spots(bSmall))
		{
			const bool bOwn = !Wanted.IsNone() && Spot.Gesture == Wanted;
			const bool bShared = Wanted != Bed && (Spot.Gesture == Fire || Spot.Gesture == Bench);
			if (Pass == 0 ? bOwn : bShared && Spot.Gesture == (Pass == 1 ? Fire : Bench))
			{
				Order.Add(&Spot);
			}
		}
	}
	if (Order.Num() == 0)
	{
		return Around(Centre, At.Z, SeedOf(Person.Id, Home, Try), 95.0, FMath::Max(Diameter * 0.3, 110.0));
	}
	const FLethesInsideSpot& Spot = *Order[Turn % Order.Num()];
	const double Scale = Diameter / (bSmall ? 400.0 : 500.0);
	FVector Place(Spot.PlaceCm.X * Scale, Spot.PlaceCm.Y * Scale, 0.0);
	bOutBench = Spot.Gesture == Bench;
	static const FName Meal(TEXT("comer"));
	if (bOutBench && Gesture != Fire && Gesture != Meal)
	{
		// Something done standing: a step before it.
		bOutBench = false;
		Place += FRotator(0.0, Spot.YawDeg, 0.0).Vector() * 50.0;
	}
	OutYaw = static_cast<float>(Plan.Rotator().Yaw + Spot.YawDeg);
	return Plan.TransformPosition(Place);
}

FVector ALethesScene::TargetOf(const FGalSimPerson& Person, int32 Slot, bool bHome, const FGalSimSnapshot& Snapshot,
	const FLethesPlaces& Places, FName Gesture, FName& OutArea, TOptional<float>& OutYaw, bool& bOutBench, int32 Try) const
{
	using namespace LethesSceneRules;
	const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
	OutArea = Croa;

	// Building: round the hut, outside its wall.
	if (!bHome && Now != nullptr && Now->Work != 0)
	{
		FVector2D Centre;
		float Diameter = 0.0f;
		const FVector At = HomeOf(Now->Work, Snapshot, Centre, Diameter);
		const FVector Post = Around(Centre, At.Z, SeedOf(Person.Id, FName(*FString::Printf(TEXT("obra%d"), Now->Work)), Try),
			Diameter * 0.5 + 80.0, Diameter * 0.5 + 220.0);
		OutYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Centre.Y - Post.Y, Centre.X - Post.X))); // to the wall
		return Post;
	}
	// At home: inside the dwelling where her house sleeps, or back in Alto do Castro.
	if (bHome || Now == nullptr || Now->PlaceLabel == Home)
	{
		// Calidad 0082: at home in another house (who stays with a mother at a birth): inside that one.
		if (!bHome && Now != nullptr && Now->AtHouse != 0 && Now->AtHouse != Person.Household)
		{
			for (const FGalSimPerson& Other : Snapshot.People)
			{
				if (Other.Household == Now->AtHouse && Other.SleepsInWork != 0)
				{
					FVector2D Centre;
					float Diameter = 0.0f;
					const FVector At = HomeOf(Other.SleepsInWork, Snapshot, Centre, Diameter);
					return Around(Centre, At.Z, SeedOf(Person.Id, Home, Try), 95.0, FMath::Max(Diameter * 0.3, 110.0)); // not on the hearth
				}
			}
		}
		if (Person.SleepsInWork != 0)
		{
			return HomeSpot(Person, Slot, Snapshot, bHome, Gesture, OutYaw, bOutBench, Try);
		}
		if (Person.Housing == EGalSimHousing::OldCastro)
		{
			if (const FLethesPath* Path = Places.PathTo(AltoDoCastro))
			{
				OutArea = AltoDoCastro;
				if (OldHouses.Num() > 0)
				{
					// Each family in one of its houses (which one, the core does not say).
					// Inside at night, and in the evening too but in Una vida (where the camera must see them); by day, at the
					// light of its door (+X of the piece).
					const FTransform& Old = OldHouses[Person.Household % OldHouses.Num()];
					const UGalSimSubsystem* Sim = GetSim();
					const bool bIn = bHome || (Slot == GalSimCastroShow::Evening && Sim != nullptr && !Sim->IsLife());
					const FVector Middle = bIn ? Old.GetLocation() : Old.TransformPosition(FVector(520.0, 0.0, 0.0));
					return Around(FVector2D(Middle.X, Middle.Y), Middle.Z, SeedOf(Person.Id, AltoDoCastro, Try), bIn ? 0.0 : 60.0, bIn ? 170.0 : 300.0);
				}
				const FVector& End = Path->PointsCm.Last();
				return Around(FVector2D(End.X, End.Y), End.Z, SeedOf(Person.Id, AltoDoCastro, Try), 100.0, 1500.0);
			}
		}
	}
	// At work on a site (block 2): her corner of it.
	if (Now != nullptr && Person.Sites.IsValidIndex(Slot) && Snapshot.SiteLabels.IsValidIndex(Person.Sites[Slot]))
	{
		const FName Site = Snapshot.SiteLabels[Person.Sites[Slot]];
		if (const FLethesArea* Area = Places.Site(Site))
		{
			OutArea = Site;
			FVector Own;
			if (FieldLand != nullptr && FieldLand->WorkPoint(Site, Person.Household, SeedOf(Person.Id, Site, Try), Snapshot.Date.DaysElapsed, Own))
			{
				return Own;
			}
			return Places.PointIn(*Area, SeedOf(Person.Id, Site, Try), SiteSpreadCm);
		}
	}
	// A place of the agenda with its own point or outline (croa, fuera, or a place's nearest site).
	if (Now != nullptr)
	{
		if (const FLethesArea* Area = Places.Place(Now->PlaceLabel))
		{
			OutArea = Now->PlaceLabel;
			return Places.PointIn(*Area, SeedOf(Person.Id, Now->PlaceLabel, Try), SiteSpreadCm);
		}
	}
	// Nothing known: somewhere on the croa.
	if (const FLethesArea* Area = Places.Place(Croa))
	{
		return Places.PointIn(*Area, SeedOf(Person.Id, Croa, Try), 2000.0);
	}
	return FVector(0.0, 0.0, 24260.0);
}

int32 ALethesScene::SpeakerOf(const FGalSimLife& Life)
{
	int32 Who = 0;
	if (!Life.bActive || Life.bChoosing)
	{
		return 0;
	}
	for (const FGalSimApproach& Approach : Life.Approaches)
	{
		Who = Approach.AnswerNumbers.Num() > 0 || Approach.bCuts ? Approach.Who : Who;
	}
	for (const FGalSimTalk& Talk : Life.Talks)
	{
		Who = Who == 0 && Talk.Slot == Life.Slot && Talk.AnswerNumbers.Num() > 0 ? Talk.Who : Who;
	}
	return Who;
}

void ALethesScene::SendLed(FName Place, FName Site)
{
	LedPlace = Place;
	LedSite = Site;
	bLedGoes = true;
}

void ALethesScene::BringTalker(const FGalSimSnapshot& Snapshot, bool bNewSlot, const FLethesPlaces& Places)
{
	const int32 Who = SpeakerOf(Snapshot.Life);
	const int32 Before = bNewSlot ? 0 : Talker;
	Talker = Who != 0 ? Who : Before; // once answered she stays until the slot ends
	const TObjectPtr<ALethesPerson>* Her = People.Find(Snapshot.Life.Person);
	const TObjectPtr<ALethesPerson>* Other = Talker != 0 ? People.Find(Talker) : nullptr;
	if (Talker == Before || Her == nullptr || Her->Get() == nullptr || Other == nullptr || Other->Get() == nullptr || Talker == Snapshot.Life.Person)
	{
		return;
	}
	const double Yaw = ALethesPerson::Rhythm.CameraForward.Rotation().Yaw;
	TalkerAt = Her->Get()->PlaceBeside(Yaw, 170.0);
	Other->Get()->SetAsleep(false);
	Other->Get()->SetGesture(nullptr);
	Other->Get()->SetFacing(static_cast<float>((Her->Get()->GetActorLocation() - TalkerAt).Rotation().Yaw));
	Other->Get()->GoTo(TalkerAt, LethesSceneRules::Croa, true, false, Places);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (ALethesCameraPawn* Pawn = Player != nullptr ? Cast<ALethesCameraPawn>(Player->GetPawn()) : nullptr)
	{
		Pawn->LookTo(Talker);
	}
}

void ALethesScene::SyncPeople(const FGalSimSnapshot& Snapshot, int32 Slot, bool bNight, float SlotShare, bool bNewDay,
	bool bNewPhase, const FLethesPlaces& Places)
{
	using namespace LethesSceneRules;
	const bool bFast = FastForward();
	// "Until the next warning": only the sun moves (P1036); everyone is put in her place.
	const UGalSimSubsystem* Sim = GetSim();
	const bool bUntilWarning = Sim != nullptr && Sim->GetSpeedMode() == EGalSimSpeed::UntilWarning;
	// In Una vida each step of the time is hours (there is no clock for the trips): whoever has far to go is there already.
	const bool bLife = Sim != nullptr && Sim->IsLife();
	const FLethesGestures& Gestures = FLethesGestures::Get();
	// Who minds a small child this slot (P1323: the gesture of caring needs a child).
	TSet<int32> Minding;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.Minders.IsValidIndex(Slot) && Person.Minders[Slot] != 0)
		{
			Minding.Add(Person.Minders[Slot]);
		}
	}
	// ---- The life inside the castro that the core computes (0100, 69 a; GalSimCastroShow.h). Only in the evening
	// and the first quarter of the morning, never at night nor in Una vida's talk.
	static const FName Gather(TEXT("reunirse"));
	static const FName Rest(TEXT("descansar"));
	static const FName Haul(TEXT("acarrear"));
	static const FName CutsWood(TEXT("cortar_lena"));
	const bool bEvening = Slot == GalSimCastroShow::Evening && !bNight;
	const int32 Step = GalSimCastroShow::Beat(bNight ? 3 : Slot, SlotShare);
	// At the end of the afternoon whoever has a meeting this evening is already on her way (it can be a long one).
	const bool bComing = !bNight && Step == GalSimCastroShow::ComingBeat;
	// P1830: the ring of the assembly, the evening of its day: the heads that voted first, in house order, then the rest.
	TMap<int32, int32> RingIndex;
	TMap<int32, EGalSimVote> HeadVote;
	int32 RingHeads = 0;
	int32 RingCount = 0;
	FVector RingMiddle = FVector::ZeroVector;
	if ((bEvening || bComing) && Snapshot.bAssemblyDay)
	{
		RingMiddle = RingGround(Places);
		TArray<int32> Crowd;
		for (const FGalSimPerson& Person : Snapshot.People)
		{
			constexpr int32 Evenings = GalSimCastroShow::Evening;
			if (Person.Slots.IsValidIndex(Evenings) && Person.Slots[Evenings].ActivityLabel == Gather && Person.Slots[Evenings].PlaceLabel == Croa)
			{
				Crowd.Add(Person.Id);
			}
		}
		for (const FGalSimHeadVote& Vote : Snapshot.HeadVotes)
		{
			if (Crowd.Remove(Vote.Head) > 0)
			{
				RingIndex.Add(Vote.Head, RingHeads++);
				HeadVote.Add(Vote.Head, Vote.Vote);
				if (Step == 4)
				{
					UE_LOG(LogTemp, Display, TEXT("Lethes: voto en el corro, persona %d: %d (1 de acuerdo, 2 duda, 3 en contra)"), Vote.Head, static_cast<int32>(Vote.Vote));
				}
			}
		}
		Crowd.Sort();
		RingCount = Crowd.Num();
		for (int32 Index = 0; Index < Crowd.Num(); ++Index)
		{
			RingIndex.Add(Crowd[Index], RingHeads + Index);
		}
	}
	// P1832: who carries what to which house this evening: grown people free at home in the evening of the house that
	// fetches it (a loan, the seed lent) or brings it (the rest; FetchedByReceiver), one basket per 20 kg (or a beast
	// each), three at most; without one, its eldest grown person.
	struct FCarry
	{
		int32 DoorHousehold = 0; // the house whose door she goes to
		bool bHeads = false;
		bool bAfterMeeting = false; // what a dispute's meeting decided: paid once it is over (ADR 0104)
		int32 FromHousehold = 0;
		bool bFetch = false;     // she goes empty and comes back loaded (a loan, the seed lent)
	};
	TMap<int32, FCarry> Carrying;
	TMap<int32, int32> HouseholdOf;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		HouseholdOf.Add(Person.Id, Person.Household);
	}
	// ADR 0104 (P1840): the disputes talked over this evening: who is there (the agenda's, at the house of who mediates, or
	// in the croa) and where each one stands (GalSimCastroShow::PleaSpot).
	struct FAtPlea
	{
		const FGalSimPleaMeeting* Meeting = nullptr;
		int32 Part = 0;
		int32 Index = 0;
		FTransform Door;
		FName Area;
	};
	TMap<int32, FAtPlea> AtPlea;
	TSet<int64> PleaHouses; // the pairs of houses that meet
	const auto PairOf = [](int32 A, int32 B) { return (static_cast<int64>(FMath::Min(A, B)) << 32) | static_cast<int64>(FMath::Max(A, B)); };
	for (const FGalSimPleaMeeting& Meeting : Snapshot.Pleas)
	{
		const int32* House = HouseholdOf.Find(Meeting.HouseMember);
		const int32* Accused = HouseholdOf.Find(Meeting.AccusedMember);
		const int32* Host = HouseholdOf.Find(Meeting.Host);
		if (!(bEvening || bComing) || House == nullptr || Accused == nullptr)
		{
			continue;
		}
		FTransform Door(FRotator::ZeroRotator, RingGround(Places) - FVector(GalSimCastroShow::PleaHeadsCm, 0.0, 0.0));
		FName Ground = Croa;
		if (Host != nullptr && !ThresholdOf(*Host, Snapshot, Door, &Ground))
		{
			continue;
		}
		// The herd gets out of their way, for the evening (the next snapshot writes the obstacles again).
		const FVector Middle = Door.TransformPosition(FVector(GalSimCastroShow::PleaHeadsCm, 0.0, 0.0));
		if (!ALethesAnimal::Obstacles.ContainsByPredicate([&Middle](const FVector& One) { return FVector2D::Distance(FVector2D(One.X, One.Y), FVector2D(Middle.X, Middle.Y)) < 1.0; }))
		{
			ALethesAnimal::Obstacles.Add(FVector(Middle.X, Middle.Y, 400.0));
		}
		for (const int32 Part : {GalSimCastroShow::PleaHost, GalSimCastroShow::PleaHouse, GalSimCastroShow::PleaAccused})
		{
			TArray<const FGalSimPerson*> There;
			const int32 Whose = Part == GalSimCastroShow::PleaHouse ? *House : Part == GalSimCastroShow::PleaAccused ? *Accused : 0;
			const int32 First = Part == GalSimCastroShow::PleaHouse ? Meeting.HouseMember : Part == GalSimCastroShow::PleaAccused ? Meeting.AccusedMember : Meeting.Host;
			for (const FGalSimPerson& Person : Snapshot.People)
			{
				const FGalSimSlot* Now = Person.Slots.IsValidIndex(GalSimCastroShow::Evening) ? &Person.Slots[GalSimCastroShow::Evening] : nullptr;
				const bool bThere = Now != nullptr && (Host != nullptr ? Now->PlaceLabel == Home && Now->AtHouse == *Host : Now->PlaceLabel == Croa && Now->ActivityLabel == Gather);
				if (bThere && !AtPlea.Contains(Person.Id) && (Part == GalSimCastroShow::PleaHost ? Person.Id == Meeting.Host : Person.Household == Whose))
				{
					There.Add(&Person);
				}
			}
			There.Sort([First](const FGalSimPerson& A, const FGalSimPerson& B)
			{
				return (A.Id == First) != (B.Id == First) ? A.Id == First : A.AgeYears != B.AgeYears ? A.AgeYears > B.AgeYears : A.Id < B.Id;
			});
			for (int32 Index = 0; Index < There.Num(); ++Index)
			{
				AtPlea.Add(There[Index]->Id, {&Meeting, Part, Index, Door, Ground});
			}
			if (Step == 1)
			{
				UE_LOG(LogTemp, Display, TEXT("Lethes: pleito %d, %s: %d personas, delante %d; resultado %d"), Meeting.Conflict,
					Part == GalSimCastroShow::PleaHost ? TEXT("quien media") : Part == GalSimCastroShow::PleaHouse ? TEXT("la casa que se queja") : TEXT("la casa senalada"),
					There.Num(), There.Num() > 0 ? There[0]->Id : 0, static_cast<int32>(Meeting.Result));
			}
		}
		PleaHouses.Add(PairOf(*House, *Accused));
	}
	BeastCarrier.Reset();
	BeastWaits.Reset();
	if (bEvening && Step >= 1)
	{
		for (int32 MoveIndex = 0; MoveIndex < Snapshot.Handovers.Num(); ++MoveIndex)
		{
			const FGalSimHandover& Move = Snapshot.Handovers[MoveIndex];
			const int32* From = HouseholdOf.Find(Move.FromMember);
			const int32* To = HouseholdOf.Find(Move.ToMember);
			if (From == nullptr || To == nullptr || *From == *To)
			{
				continue;
			}
			const bool bHeads = Move.Good >= 6 && Move.Good <= 9;
			const bool bFetch = GalSimCastroShow::FetchedByReceiver(static_cast<int>(Move.Kind));
			const bool bAfterMeeting = Move.Kind == EGalSimHandover::Compensation && PleaHouses.Contains(PairOf(*From, *To));
			if (Step == 4 && !bAfterMeeting)
			{
				continue; // done by now
			}
			const int32 Goes = bFetch ? *To : *From;
			const int32 Door = bFetch ? *From : *To;
			int32 Wanted = GalSimCastroShow::Carriers(Move.Amount, bHeads);
			const FGalSimPerson* Eldest = nullptr;
			for (const FGalSimPerson& Person : Snapshot.People)
			{
				if (Person.Household != Goes || Person.AgeYears < 16 || Carrying.Contains(Person.Id) || Person.bInBed)
				{
					continue;
				}
				Eldest = Eldest == nullptr || Person.AgeYears > Eldest->AgeYears ? &Person : Eldest;
				const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
				if (Wanted > 0 && Now != nullptr && Now->ActivityLabel == Rest && Now->PlaceLabel == Home)
				{
					Carrying.Add(Person.Id, {Door, bHeads, bAfterMeeting, *From, bFetch});
					BeastCarrier.Add(MoveIndex, Person.Id);
					--Wanted;
				}
			}
			if (Wanted == GalSimCastroShow::Carriers(Move.Amount, bHeads) && Eldest != nullptr)
			{
				// Everybody of the house is at the meeting: one of those behind, and only then the head.
				for (const TPair<int32, FAtPlea>& One : AtPlea)
				{
					const FGalSimPerson* Behind = One.Value.Index > 0 ? Snapshot.People.FindByPredicate([&One](const FGalSimPerson& Person) { return Person.Id == One.Key; }) : nullptr;
					if (Behind != nullptr && Behind->Household == Goes && Behind->AgeYears >= 16 && !Carrying.Contains(Behind->Id))
					{
						Eldest = Behind;
						break;
					}
				}
				Carrying.Add(Eldest->Id, {Door, bHeads, bAfterMeeting, *From, bFetch});
				BeastCarrier.Add(MoveIndex, Eldest->Id);
				if (const FAtPlea* There = bHeads ? AtPlea.Find(Eldest->Id) : nullptr)
				{
					const double Hand = There->Part == GalSimCastroShow::PleaHouse ? -1.0 : 1.0;
					BeastWaits.Add(MoveIndex, There->Door.TransformPosition(FVector(GalSimCastroShow::PleaHeadsCm, Hand * 480.0, 0.0)));
				}
			}
		}
	}
	// The door of each house (outside its wall, towards the croa) and its fire tonight (P1833).
	TMap<int32, int32> HutOf;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.SleepsInWork != 0)
		{
			HutOf.Add(Person.Household, Person.SleepsInWork);
		}
	}
	TMap<int32, int32> FireOf;
	for (const FGalSimHouse& House : Snapshot.Houses)
	{
		FireOf.Add(House.House, static_cast<int32>(House.Hearth));
	}
	const auto DoorOf = [this, &Snapshot, &HutOf](int32 Household, uint32 Seed) -> TOptional<FVector>
	{
		const int32* Hut = HutOf.Find(Household);
		if (Hut == nullptr)
		{
			FTransform Old;
			if (!ThresholdOf(Household, Snapshot, Old))
			{
				return TOptional<FVector>();
			}
			return Old.TransformPosition(FVector(80.0 + FLethesPlaces::Mix(Seed, 7) % 140, FLethesPlaces::Mix(Seed, 8) % 140 - 70.0, 0.0));
		}
		FVector2D Centre;
		float Diameter = 0.0f;
		const FVector At = HomeOf(*Hut, Snapshot, Centre, Diameter);
		const FVector2D Out = (-Centre).GetSafeNormal(); // the croa is the origin of the scene
		const FVector2D Door = Centre + Out * (Diameter * 0.5 + 120.0) + FVector2D(FLethesPlaces::Mix(Seed, 7) % 140, FLethesPlaces::Mix(Seed, 8) % 140) - FVector2D(70.0, 70.0);
		return FVector(Door.X, Door.Y, At.Z);
	};
	const auto AreaOf = [&HutOf](int32 Household) { return HutOf.Contains(Household) ? Home : AltoDoCastro; };
	if (Step == 1)
	{
		for (const TPair<int32, FCarry>& One : Carrying)
		{
			UE_LOG(LogTemp, Display, TEXT("Lethes: de casa a casa, la persona %d a la puerta de la casa %d (%s%s)"), One.Key, One.Value.DoorHousehold,
				One.Value.bHeads ? TEXT("ganado") : One.Value.bFetch ? TEXT("va a buscarlo") : TEXT("lo lleva"), HutOf.Contains(One.Value.DoorHousehold) ? TEXT("") : TEXT("; esa casa no duerme en el cerro"));
		}
	}

	TSet<int32> Seen;
	AsleepIn.Reset();
	TArray<FVector2D> Taken;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		Seen.Add(Person.Id);
		TObjectPtr<ALethesPerson>* Found = People.Find(Person.Id);
		ALethesPerson* Actor = Found != nullptr ? Found->Get() : nullptr;
		if (Actor == nullptr)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Parameters.Owner = this;
			Actor = GetWorld()->SpawnActor<ALethesPerson>(ALethesPerson::StaticClass(), FTransform::Identity, Parameters);
			if (Actor == nullptr)
			{
				continue;
			}
			FLethesBody Body;
			Body.Mesh = Person.bMale ? MaleMesh.Get() : FemaleMesh.Get();
			Body.Idle = IdleAnim;
			Body.Walk = WalkAnim;
			Body.Run = RunAnim;
			Body.WalkAnimCmPerSecond = WalkAnimCmPerSecond;
			if (Body.Mesh != nullptr)
			{
				// PC: comprobar firma (USkeletalMesh::GetBounds, the imported bounds of the mesh).
				Body.MeshHeightCm = static_cast<float>(Body.Mesh->GetBounds().BoxExtent.Z * 2.0);
			}
			Actor->Setup(Person.Id, Person.bMale, Person.AgeYears, Body);
			Actor->SetHousehold(Person.Household);
			People.Add(Person.Id, Actor);
		}
		else if (bNewDay)
		{
			Actor->SetAge(Person.AgeYears);
			Actor->SetHousehold(Person.Household);
		}
		// At night everyone goes in, but the watch and the chase (P1318).
		const FGalSimSlot* Evening = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
		const bool bHome = bNight && !(Evening != nullptr && Gestures.AwakeAtNightFor(Evening->ActivityLabel));
		FName Area;
		TOptional<float> Yaw;
		if (bLife && Person.Id == Talker && !bNewPhase && !bNewDay)
		{
			continue; // in front of the one led, talking
		}
		const bool bAsleep = bHome && (Person.SleepsInWork != 0 || Person.Housing == EGalSimHousing::OldCastro) && !Actor->IsLed();
		Actor->SetAsleep(bAsleep);
		if (bAsleep && Person.SleepsInWork != 0)
		{
			AsleepIn.Add(Person.SleepsInWork);
		}
		FString Object;
		FName Gesture = GestureFor(Person, Slot, bNight, SlotShare, Minding.Contains(Person.Id), Snapshot, Object);
		// P1833: the cold, from last night's cold and wet of the person and the fire of her house tonight.
		const FGalSimSlot* NowSlot = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
		const int32* Fire = FireOf.Find(Person.Household);
		const bool bAtHome = NowSlot != nullptr && NowSlot->PlaceLabel == Home && NowSlot->ActivityLabel == Rest;
		const bool bSleptCold = Snapshot.Dawn.bValid && Snapshot.Dawn.Day == Snapshot.Date.DaysElapsed - 1 && Snapshot.Dawn.SleptCold.Contains(Person.Id);
		const int32 Cold = bNight ? 0 : GalSimCastroShow::ColdGesture(Slot, SlotShare, Snapshot.Date.Month, bSleptCold,
			Person.Wet != EGalSimWet::Dry, Fire != nullptr ? *Fire : 0, bAtHome, Person.bInBed, Person.SleepsInWork != 0);
		if (Cold != 0)
		{
			Gesture = Cold == 1 ? FName(TEXT("encogido")) : FName(TEXT("manos_fuego"));
			Object.Reset();
		}
		bool bBench = false;
		FVector Target = TargetOf(Person, Slot, bHome, Snapshot, Places, Gesture, Area, Yaw, bBench, 0);
		const int32* Ring = RingIndex.Find(Person.Id);
		const FCarry* Carry = Carrying.Find(Person.Id);
		bool bPlaced = false; // the ring and the door are spots of their own: nobody else is looked for there
		if (Cold == 1 && Slot == GalSimCastroShow::Morning && !Actor->IsLed())
		{
			// On the way to work nobody sees the gesture: she stands huddled at her door first.
			if (const TOptional<FVector> Door = DoorOf(Person.Household, static_cast<uint32>(Person.Id)))
			{
				Target = Door.GetValue();
				Area = AreaOf(Person.Household);
				bBench = false;
				Yaw.Reset();
				bPlaced = true;
			}
		}
		const FAtPlea* Plea = AtPlea.Find(Person.Id);
		const bool bPays = Carry != nullptr && Carry->bAfterMeeting && Step >= GalSimCastroShow::PleaOverBeat; // and no longer at the meeting
		if (!bHome && bPays)
		{
			// ADR 0104 (ES1): what was agreed is paid at once: the beast on its rope, or the full basket, to the other house.
			if (const TOptional<FVector> Door = DoorOf(Carry->DoorHousehold, static_cast<uint32>(Person.Id)))
			{
				Target = Door.GetValue();
				Area = AreaOf(Carry->DoorHousehold);
				bBench = false;
				Gesture = FName(TEXT("estar"));
				Object = Carry->bHeads ? FString() : FString(TEXT("SM_Cesto_Espalda_Lleno"));
				Yaw.Reset();
				bPlaced = true;
			}
		}
		else if (!bHome && Plea != nullptr) // from the start of the evening: they have to come from the fields
		{
			// ADR 0104 (P1840): before the door of who mediates, each house on its side, the heads face to face. When it is
			// over the heads that agreed come near; the house that did not accept goes home, its back to the others.
			const int32 Result = static_cast<int32>(Plea->Meeting->Result);
			const bool bOver = bEvening && Step >= GalSimCastroShow::PleaOverBeat;
			bBench = false;
			Object.Reset();
			Area = Plea->Area;
			bPlaced = true;
			TOptional<FVector> Leaves;
			if (bOver && GalSimCastroShow::PleaLeaves(Plea->Part, Result))
			{
				Leaves = DoorOf(Person.Household, static_cast<uint32>(Person.Id));
			}
			if (Leaves.IsSet())
			{
				Target = Leaves.GetValue();
				Area = AreaOf(Person.Household);
				Yaw.Reset();
				Gesture = FName(TEXT("estar"));
			}
			else
			{
				double Forward = 0.0, Side = 0.0, Turn = 0.0;
				GalSimCastroShow::PleaSpot(Plea->Part, Plea->Index, bOver && GalSimCastroShow::PleaAgreed(Result), Forward, Side, Turn);
				Target = Plea->Door.TransformPosition(FVector(Forward, Side, 0.0));
				Yaw = static_cast<float>(Plea->Door.Rotator().Yaw + Turn);
				Gesture = Plea->Index == 0 && GalSimCastroShow::PleaSpeaker(Step) == Plea->Part ? FName(TEXT("hablar_manos")) : FName(TEXT("escuchar"));
			}
		}
		else if (!bHome && Carry != nullptr && Carry->bAfterMeeting)
		{
			// Who will lead the beast waits by it.
			if (Carry->bHeads)
			{
				Target = PassingFold(Carry->FromHousehold, Snapshot, Places) + FVector(150.0, 0.0, 0.0);
				Area = AreaOf(Carry->FromHousehold);
				bBench = false;
				Gesture = FName(TEXT("estar"));
				Object.Reset();
				Yaw = 180.0f;
				bPlaced = true;
			}
		}
		else if (!bHome && Ring != nullptr)
		{
			// P1830: in the ring, facing the middle; one head speaks at a time; at the end each head makes its vote.
			const bool bHead = *Ring < RingHeads;
			const int32 InRing = bHead ? *Ring : *Ring - RingHeads;
			double X = 0.0, Y = 0.0, RingYaw = 0.0;
			GalSimCastroShow::RingSpot(InRing, bHead ? RingHeads : RingCount, bHead, X, Y, RingYaw);
			Target = FVector(RingMiddle.X + X, RingMiddle.Y + Y, RingMiddle.Z);
			Area = Croa;
			bBench = false;
			Object.Reset();
			const EGalSimVote* Vote = HeadVote.Find(Person.Id);
			if (bHead && Step == 4 && Vote != nullptr)
			{
				RingYaw += GalSimCastroShow::VoteTurnDeg(static_cast<int>(*Vote));
				Gesture = *Vote == EGalSimVote::Refuse ? FName(TEXT("estar")) : FName(TEXT("escuchar"));
			}
			else if (Step >= 1)
			{
				// Who speaks steps into the ring and goes back to her place (Iria, demo-arte.md 2.15).
				const bool bSpeaks = bEvening && bHead && GalSimCastroShow::Speaker(SlotShare, RingHeads) == *Ring;
				Gesture = bSpeaks ? FName(TEXT("hablar_manos")) : FName(TEXT("escuchar"));
				if (bSpeaks)
				{
					const FVector Inward = (RingMiddle - Target).GetSafeNormal2D();
					Target += Inward * GalSimCastroShow::SpeakerStepCm;
				}
			}
			Yaw = static_cast<float>(RingYaw);
			bPlaced = true;
		}
		else if (!bHome && Carry != nullptr && Step <= 2)
		{
			// P1832: to the door of the other house, with the full basket (or, fetching, the empty one; a beast: the rope,
			// later); at the door, put down.
			if (const TOptional<FVector> Door = DoorOf(Carry->DoorHousehold, static_cast<uint32>(Person.Id)))
			{
				Target = Door.GetValue();
				Area = AreaOf(Carry->DoorHousehold);
				bBench = false;
				Gesture = Step == 1 ? FName(TEXT("acarrear")) : FName(TEXT("estar"));
				Object = Step != 1 || Carry->bHeads ? FString() : Carry->bFetch ? FString(TEXT("SM_Cesto_Espalda")) : FString(TEXT("SM_Cesto_Espalda_Lleno"));
				Yaw.Reset();
				bPlaced = true;
			}
		}
		else if (!bHome && Carry != nullptr && Step == 3 && !Carry->bHeads)
		{
			// Back home: with the basket full if she fetched it, empty if she brought it.
			Gesture = FName(TEXT("acarrear"));
			Object = Carry->bFetch ? TEXT("SM_Cesto_Espalda_Lleno") : TEXT("SM_Cesto_Espalda");
		}
		else if (!bHome && bEvening && bAtHome && Fire != nullptr && *Fire != 0 && Person.SleepsInWork != 0)
		{
			// P1833: the house without a whole fire sits close round its hearth.
			FVector2D Centre;
			float Diameter = 0.0f;
			HomeOf(Person.SleepsInWork, Snapshot, Centre, Diameter);
			const FVector2D Pulled = Centre + (FVector2D(Target.X, Target.Y) - Centre) * GalSimCastroShow::HuddleSpread;
			Target = FVector(Pulled.X, Pulled.Y, Target.Z);
		}
		TOptional<float> Turned = Yaw;
		double Room = bPlaced ? ElbowCm : RoomAt(Taken, Target);
		for (int32 Try = 1; Try <= SpotTries && Room < ElbowCm; ++Try)
		{
			// Somebody is there: another corner of the same place (at the fire and on the bed there is only hers).
			const FVector Other = TargetOf(Person, Slot, bHome, Snapshot, Places, Gesture, Area, Yaw, bBench, Try);
			const double OtherRoom = RoomAt(Taken, Other);
			if (OtherRoom > Room)
			{
				Target = Other;
				Room = OtherRoom;
				Turned = Yaw;
			}
		}
		Yaw = Turned;
		bool bSent = false;
		if (bLife && Actor->IsLed() && !LedPlace.IsNone())
		{
			if (bNewPhase || bNewDay)
			{
				LedPlace = NAME_None;
				bLedGoes = false;
			}
			else if (Evening != nullptr && Evening->PlaceLabel == LedPlace)
			{
				if (const FLethesArea* Sent = Places.Site(LedSite))
				{
					Target = Places.PointIn(*Sent, static_cast<uint32>(Person.Id), 800.0);
				}
				bSent = bLedGoes;
				bLedGoes = false;
			}
		}
		Taken.Add(FVector2D(Target.X, Target.Y));
		Actor->SetAwaited(!bHome && (Plea != nullptr || Ring != nullptr || Carry != nullptr));
		Actor->SetFacing(Yaw);
		Actor->SetGesture(AnimationFor(Gesture, bBench));
		float WalkPace = 0.0f;
		const FName Way = NowSlot != nullptr && Cold == 0 && !Actor->IsLed() ? FLethesGestures::Get().WalkOf(NowSlot->ActivityLabel, WalkPace) : FName();
		Actor->SetWalk(Way.IsNone() ? nullptr : AnimationFor(Way), WalkPace);
		// With a beast on the rope, at its pace.
		const bool bLeads = Carry != nullptr && Carry->bHeads && GalSimCastroShow::BeastStage(bNight ? 3 : Slot, Step, Carry->bAfterMeeting, bFast) == 1;
		Actor->WalkCmPerSecond = bLeads ? static_cast<float>(GalSimCastroShow::LeadCmPerSecond) : GetDefault<ALethesPerson>()->WalkCmPerSecond;
		// x2-x3: whoever goes far is put in her place (P1036); near, she walks.
		const bool bFar = FVector::Dist2D(Actor->GetActorLocation(), Target) > 3000.0;
		Actor->GoTo(Target, Area, bUntilWarning || (bLife && (Actor->IsLed() ? bNewPhase || bNewDay || bSent : bFar)), bFast && bFar, Places);
		// Back in the castro from cutting wood, the bundle on her back until she is there (0100, 69 a).
		FString Load;
		const int32 Before = bNight ? Slot : Slot - 1;
		if (Carry == nullptr && NowSlot != nullptr && Person.Slots.IsValidIndex(Before) && Person.Slots[Before].ActivityLabel == Haul &&
			(bHome || NowSlot->Work != 0 || NowSlot->PlaceLabel == Home || NowSlot->PlaceLabel == Croa))
		{
			FString Unused;
			if (GestureFor(Person, Before, false, 1.0f, false, Snapshot, Unused) == CutsWood)
			{
				Load = TEXT("SM_Haz_Lena");
			}
		}
		Actor->SetTool(Object, Load);
		// The cloak: over the shoulders in the cold months (November to March; 0 = January), in the evening, at night and on the way; in the rain always;
		// off to work (Iria, docs/arte/demo-arte.md 2.12; provisional, docs/tareas-pc.md).
		const int32 Period = bNight ? 3 : Slot;
		const bool bCold = Snapshot.Date.Month <= 2 || Snapshot.Date.Month >= 10 || Period >= 2;
		const bool bAtRest = Gesture == TEXT("estar") || Gesture == TEXT("sentarse_fuego") || Gesture == TEXT("cuidar_ganado") || Gesture == TEXT("comer");
		// Shoes: two grown people in three from October to March, one in three in the summer when out at night, few by day;
		// the children nearly always barefoot (Iria, indumentaria-y-aspecto.md 2.6; provisional).
		const bool bWinterHalf = Snapshot.Date.Month <= 2 || Snapshot.Date.Month >= 9;
		Actor->SetShod(Person.AgeYears < 14 ? (bWinterHalf ? 0.15 : 0.0) : bWinterHalf ? 0.67 : Period == 3 ? 0.33 : 0.1);
		Actor->SetCloak(Snapshot.Weather.RainOf(Period) != EGalSimRain::Dry || (bCold && bAtRest) || Cold != 0);
	}
	if (bLife)
	{
		BringTalker(Snapshot, bNewPhase || bNewDay, Places);
	}
	// The dead and those who left go (the core keeps them; the scene draws the living of the castro).
	TArray<int32> Gone;
	for (const TPair<int32, TObjectPtr<ALethesPerson>>& Pair : People)
	{
		if (!Seen.Contains(Pair.Key))
		{
			Gone.Add(Pair.Key);
		}
	}
	for (const int32 Id : Gone)
	{
		if (ALethesPerson* Actor = People[Id].Get())
		{
			Actor->Destroy();
		}
		People.Remove(Id);
	}
}

FVector ALethesScene::RingGround(const FLethesPlaces& Places)
{
	const FLethesArea* Area = Places.Place(LethesSceneRules::Croa);
	if (Clearing.IsSet() || Area == nullptr)
	{
		return Clearing.Get(FVector(0.0, 0.0, 24260.0));
	}
	// The whole crowd and a step: beyond it, a freer spot is no better than one nearer the huts.
	constexpr double Enough = GalSimCastroShow::CrowdRingCm + 2.0 * GalSimCastroShow::RowCm;
	double Best = -1.0e9;
	FVector Found = Area->WorkPointCm;
	LethesFieldLand::Cells(Area->PolygonCm, FVector2D::ZeroVector, [&](int32 Column, int32 Row)
	{
		const FVector2D At((Column + 0.5) * LethesFieldLand::CellCm, (Row + 0.5) * LethesFieldLand::CellCm);
		double Free = 1.0e9;
		for (const FLethesPlot& Plot : Places.Plots())
		{
			Free = FMath::Min(Free, FVector2D::Distance(At, FVector2D(Plot.PointCm.X, Plot.PointCm.Y)) - Plot.DiameterCm * 0.5);
		}
		if (Heaps != nullptr && !Heaps->GetStoneYard().IsZero())
		{
			Free = FMath::Min(Free, FVector2D::Distance(At, FVector2D(Heaps->GetStoneYard().X, Heaps->GetStoneYard().Y)) - 300.0);
		}
		for (int32 Index = 0, Last = Area->PolygonCm.Num() - 1; Index < Area->PolygonCm.Num(); Last = Index++)
		{
			Free = FMath::Min(Free, FVector2D::Distance(At, FMath::ClosestPointOnSegment2D(At, Area->PolygonCm[Last], Area->PolygonCm[Index])));
		}
		const double Worth = FMath::Min(Free, Enough) - 0.001 * At.Size();
		if (Worth > Best)
		{
			Best = Worth;
			Found = FVector(At.X, At.Y, Area->WorkPointCm.Z);
		}
	});
	Clearing = Found;
	UE_LOG(LogTemp, Display, TEXT("Lethes: el corro de la asamblea a %.0f, %.0f m, con %.1f m libres"), Found.X / 100.0, -Found.Y / 100.0, Best / 100.0);
	return Found;
}

bool ALethesScene::ThresholdOf(int32 House, const FGalSimSnapshot& Snapshot, FTransform& Out, FName* OutArea) const
{
	if (OutArea != nullptr)
	{
		*OutArea = LethesSceneRules::Home;
	}
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		const TObjectPtr<ALethesHut>* Hut = Person.Household == House && Person.SleepsInWork != 0 ? Huts.Find(Person.SleepsInWork) : nullptr;
		if (Hut != nullptr && Hut->Get() != nullptr)
		{
			const FTransform& Plan = Hut->Get()->GetActorTransform();
			Out = FTransform(FRotator(0.0, Plan.Rotator().Yaw, 0.0), Plan.TransformPosition(FVector(Hut->Get()->GetDiameterCm() * 0.5 + 60.0, 0.0, 0.0)));
			return true;
		}
	}
	// Each family in one of the houses of Alto do Castro, the same as at night (TargetOf).
	if (OldHouses.Num() > 0 && Snapshot.People.ContainsByPredicate([House](const FGalSimPerson& One) { return One.Household == House && One.Housing == EGalSimHousing::OldCastro; }))
	{
		const FTransform& Old = OldHouses[House % OldHouses.Num()];
		Out = FTransform(FRotator(0.0, Old.Rotator().Yaw, 0.0), Old.TransformPosition(FVector(330.0, 0.0, 0.0)));
		if (OutArea != nullptr)
		{
			*OutArea = LethesSceneRules::AltoDoCastro;
		}
		return true;
	}
	return false;
}

FVector ALethesScene::PassingFold(int32 House, const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places) const
{
	FTransform Door;
	FName Ground;
	if (ThresholdOf(House, Snapshot, Door, &Ground) && Ground == LethesSceneRules::AltoDoCastro)
	{
		return Door.TransformPosition(FVector(350.0, 420.0, 0.0));
	}
	return FoldOf(House, Snapshot, Places);
}

bool ALethesScene::MeetingPlace(FVector& OutWhere, double& OutYaw) const
{
	if (!Shown.IsValid())
	{
		return false;
	}
	for (const FGalSimPleaMeeting& Meeting : Shown->Pleas)
	{
		const FGalSimPerson* Host = Shown->People.FindByPredicate([&Meeting](const FGalSimPerson& One) { return One.Id == Meeting.Host; });
		FTransform Door;
		if (Host != nullptr && ThresholdOf(Host->Household, *Shown, Door))
		{
			OutWhere = Door.TransformPosition(FVector(GalSimCastroShow::PleaHeadsCm, 0.0, 0.0));
			OutYaw = Door.Rotator().Yaw;
			return true;
		}
	}
	return false;
}

const ALethesPerson* ALethesScene::LeadsBeast() const
{
	for (const TPair<int64, TObjectPtr<ALethesAnimal>>& Pair : Animals)
	{
		for (const FPassing& One : Passing)
		{
			const TObjectPtr<ALethesPerson>* Who = One.Key == Pair.Key ? People.Find(One.Carrier) : nullptr;
			if (Who != nullptr && Pair.Value != nullptr && Pair.Value->IsLedBy(Who->Get()))
			{
				return Who->Get();
			}
		}
	}
	return nullptr;
}

void ALethesScene::PlanBeasts(const FGalSimSnapshot& Snapshot)
{
	using namespace LethesSceneRules;
	const auto HeadsOf = [&Snapshot](int32 House, int32 Species)
	{
		const FGalSimHouse* Found = Snapshot.Houses.FindByPredicate([House](const FGalSimHouse& One) { return One.House == House; });
		return Found != nullptr && Found->Heads.IsValidIndex(Species) ? FMath::RoundToInt(Found->Heads[Species]) : 0;
	};
	if (Snapshot.Date.DaysElapsed != PassingDay)
	{
		// This morning the core counts yesterday's compensations with their new house: the same animal goes on there.
		for (const FPassing& One : Passing)
		{
			const TObjectPtr<ALethesAnimal>* Beast = Animals.Find(One.Key);
			const int64 Key = AnimalKey(One.To, One.Species, HeadsOf(One.To, One.Species) - 1);
			const bool bGone = static_cast<int32>(One.Key & 0xffff) >= HeadsOf(One.From, One.Species);
			if (!One.bMoved && bGone && Beast != nullptr && Beast->Get() != nullptr && (Key & 0xffff) != 0xffff && !Animals.Contains(Key))
			{
				ALethesAnimal* const Same = Beast->Get();
				Same->GiveTo(One.To);
				Animals.Remove(One.Key);
				Animals.Add(Key, Same);
			}
		}
		Passing.Reset();
		PassingDay = Snapshot.Date.DaysElapsed;
	}
	TMap<int32, int32> HouseholdOf;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		HouseholdOf.Add(Person.Id, Person.Household);
	}
	Passing.Reset();
	TMap<int64, int32> Taken; // beasts of a house and species already passing
	for (int32 Index = 0; Index < Snapshot.Handovers.Num(); ++Index)
	{
		const FGalSimHandover& Move = Snapshot.Handovers[Index];
		const int32* From = HouseholdOf.Find(Move.FromMember);
		const int32* To = HouseholdOf.Find(Move.ToMember);
		if (Move.Good < 6 || Move.Good > 9 || From == nullptr || To == nullptr || *From == *To)
		{
			continue;
		}
		const int32 Species = Move.Good - 6;
		const bool bMoved = Move.Kind == EGalSimHandover::Trade;
		const int32 Holder = bMoved ? *To : *From;
		const int32 Heads = FMath::Min(HeadsOf(Holder, Species), MaxAnimalsPerHerd);
		const bool bMeets = !bMoved && Snapshot.Pleas.ContainsByPredicate([&HouseholdOf, From, To](const FGalSimPleaMeeting& One)
		{
			const int32* A = HouseholdOf.Find(One.HouseMember);
			const int32* B = HouseholdOf.Find(One.AccusedMember);
			return A != nullptr && B != nullptr && ((*A == *From && *B == *To) || (*A == *To && *B == *From));
		});
		const int32* Carrier = BeastCarrier.Find(Index);
		int32& Used = Taken.FindOrAdd(AnimalKey(Holder, Species, 0));
		for (int32 One = 0; One < Move.Amount && Used < Heads; ++One, ++Used)
		{
			FPassing& Made = Passing.Add_GetRef({AnimalKey(Holder, Species, Heads - 1 - Used), *From, *To, Species, Carrier != nullptr ? *Carrier : 0, bMeets, bMoved});
			if (const FVector* Waits = BeastWaits.Find(Index))
			{
				Made.Waits = *Waits;
			}
		}
	}
}

FVector ALethesScene::FoldOf(int32 House, const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places) const
{
	using namespace LethesSceneRules;
	for (const FGalSimPerson& Person : Snapshot.People)
	{
		if (Person.Household == House && Person.SleepsInWork != 0)
		{
			FVector2D Hut;
			float Diameter = 0.0f;
			const FVector At = HomeOf(Person.SleepsInWork, Snapshot, Hut, Diameter);
			// A few metres outside the hut, on its own side (the fold will come with the cercados).
			return Around(Hut, At.Z, FLethesPlaces::Mix(static_cast<uint32>(House), 32), Diameter * 0.5 + 600.0, Diameter * 0.5 + 900.0);
		}
	}
	if (const FLethesArea* CroaArea = Places.Place(Croa))
	{
		return Places.PointIn(*CroaArea, FLethesPlaces::Mix(static_cast<uint32>(House), 33), 2500.0);
	}
	return FVector(0.0, 0.0, 24260.0);
}

ALethesTracks* ALethesScene::NewestTracks() const
{
	int32 Newest = 0;
	for (const TPair<int32, TObjectPtr<ALethesTracks>>& Pair : Tracks)
	{
		Newest = FMath::Max(Newest, Pair.Key);
	}
	return Newest != 0 ? Tracks[Newest].Get() : nullptr;
}

void ALethesScene::SyncTracks(const FGalSimSnapshot& Snapshot, bool bNewDay, const FLethesPlaces& Places, const FLethesDayShow& Show)
{
	using namespace LethesSceneRules;
	const int32 Today = Snapshot.Date.DaysElapsed;
	const FGalSimWeather& Sky = Snapshot.Weather;
	const bool bRainToday = Sky.RainMorning != EGalSimRain::Dry || Sky.RainAfternoon != EGalSimRain::Dry || Sky.RainEvening != EGalSimRain::Dry ||
		Sky.RainNight != EGalSimRain::Dry;
	TSet<int32> Seen;
	for (const FGalSimTheft& Theft : Snapshot.Thefts)
	{
		int32 Heads = 0;
		for (const int32 Count : Theft.Heads)
		{
			Heads += Count;
		}
		// From the night of the theft on (the snapshot of that day is played from its dawn: FLethesDayShow).
		if (Heads == 0 || !Show.TheftSeen(Theft) || Today - Theft.Day > TrackDays)
		{
			continue;
		}
		Seen.Add(Theft.Number);
		if (const TObjectPtr<ALethesTracks>* Found = Tracks.Find(Theft.Number))
		{
			// The rain of the night and of the morning after is already in the core's word; the later days, here.
			if (bNewDay && bRainToday && Today > Theft.Day + 1)
			{
				Found->Get()->SetWear(Found->Get()->GetWear() + 1);
			}
			continue;
		}
		int32 House = Theft.HouseMember;
		for (const FGalSimPerson& Person : Snapshot.People)
		{
			House = Person.Id == Theft.HouseMember ? Person.Household : House;
		}
		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Parameters.Owner = this;
		if (ALethesTracks* Trail = GetWorld()->SpawnActor<ALethesTracks>(ALethesTracks::StaticClass(), FTransform::Identity, Parameters))
		{
			const bool bWinter = Snapshot.Date.Month >= 9 || Snapshot.Date.Month <= 2; // October to March (0 = January)
			Trail->Lay(Theft, FoldOf(House, Snapshot, Places), bWinter, Places);
			Tracks.Add(Theft.Number, Trail);
		}
	}
	for (auto It = Tracks.CreateIterator(); It; ++It)
	{
		if (!Seen.Contains(It.Key()))
		{
			if (It.Value() != nullptr)
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
}

void ALethesScene::SyncHerds(const FGalSimSnapshot& Snapshot, int32 Slot, const FLethesPlaces& Places, const FLethesDayShow& Show)
{
	using namespace LethesSceneRules;
	const bool bEvening = Slot == 2;
	PlanBeasts(Snapshot);
	TSet<int64> Seen;
	for (const FGalSimHouse& House : Snapshot.Houses)
	{
		// Where the herd is: the site where it grazed today, or by the house's dwelling.
		FVector Centre(0.0, 0.0, 24260.0);
		double Radius = 600.0;
		bool bFound = false;
		if (Snapshot.SiteLabels.IsValidIndex(House.PastureSite))
		{
			const FName Site = Snapshot.SiteLabels[House.PastureSite];
			if (const FLethesArea* Area = Places.Site(Site))
			{
				Centre = Places.PointIn(*Area, FLethesPlaces::Mix(static_cast<uint32>(House.House), 31), 3000.0);
				Radius = 1200.0;
				bFound = true;
			}
		}
		if (!bFound)
		{
			Centre = FoldOf(House.House, Snapshot, Places);
			// The clearing of the croa is for the people (P1830): no herd rests in it.
			const FVector Meeting = RingGround(Places);
			const double Clear = GalSimCastroShow::CrowdRingCm + 2.0 * GalSimCastroShow::RowCm + Radius;
			const FVector2D Off(Centre.X - Meeting.X, Centre.Y - Meeting.Y);
			if (Off.Size() < Clear)
			{
				const FVector2D Way = Off.IsNearlyZero() ? FVector2D(1.0, 0.0) : Off.GetSafeNormal();
				Centre = FVector(Meeting.X + Way.X * Clear, Meeting.Y + Way.Y * Clear, Centre.Z);
			}
		}
		for (int32 Species = 0; Species < ALethesAnimal::Species && Species < House.Heads.Num(); ++Species)
		{
			if (MissingSpecies.Contains(Species))
			{
				continue;
			}
			// Tonight's theft takes its beasts from the night on (FLethesDayShow::HeadsGone); the rest is the core's.
			const int32 Count = FMath::Clamp(FMath::RoundToInt(House.Heads[Species]) - Show.HeadsGone(House.House, Species), 0, MaxAnimalsPerHerd);
			for (int32 Number = 0; Number < Count; ++Number)
			{
				const int64 Key = AnimalKey(House.House, Species, Number);
				Seen.Add(Key);
				TObjectPtr<ALethesAnimal>* Found = Animals.Find(Key);
				ALethesAnimal* Animal = Found != nullptr ? Found->Get() : nullptr;
				bool bJump = false;
				if (Animal == nullptr)
				{
					FActorSpawnParameters Parameters;
					Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					Parameters.Owner = this;
					Animal = GetWorld()->SpawnActor<ALethesAnimal>(ALethesAnimal::StaticClass(), FTransform::Identity, Parameters);
					if (Animal == nullptr)
					{
						continue;
					}
					if (!Animal->Setup(House.House, Species, Number))
					{
						UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s (tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.20)"),
							*ALethesAnimal::MeshPath(Species, false));
						Animal->Destroy();
						MissingSpecies.Add(Species);
						break;
					}
					Animals.Add(Key, Animal);
					bJump = true;
				}
				// A herd that moved far (to another pasture) is put there; near, the animals walk.
				// One that passes to another house today stays by its fold until it is led there on a rope (P1832, ES1).
				const FPassing* Pass = Passing.FindByPredicate([Key](const FPassing& One) { return One.Key == Key; });
				if (Pass != nullptr)
				{
					const bool bNight = ShownPhase == GalSimClock::Night;
					const int32 Stage = GalSimCastroShow::BeastStage(bNight ? 3 : Slot, ShownCastroBeat, Pass->bAfterMeeting, FastForward());
					const TObjectPtr<ALethesPerson>* Who = Stage == 1 ? People.Find(Pass->Carrier) : nullptr;
					ALethesPerson* const Leads = Who != nullptr ? Who->Get() : nullptr;
					if (Leads != nullptr && !Animal->IsLedBy(Leads))
					{
						UE_LOG(LogTemp, Display, TEXT("Lethes: de la cuerda, la persona %d lleva una res (%d) de la casa %d a la %d"), Pass->Carrier, Species, Pass->From, Pass->To);
					}
					const bool bWaits = Stage != 2 && Pass->Waits.IsSet();
					const FVector Fold = bWaits ? Pass->Waits.GetValue() : PassingFold(Stage == 0 || (Stage == 1 && Leads == nullptr) ? Pass->From : Pass->To, Snapshot, Places);
					double Unused = 0.0;
					bJump = bJump || (bWaits && Leads == nullptr && FVector::Dist2D(Animal->GetActorLocation(), Fold) > 800.0 &&
						!ALethesPerson::InView(Animal->GetActorLocation(), Unused) && !ALethesPerson::InView(Fold, Unused));
					Animal->SetHerd(Fold, Stage == 2 ? 300.0 : 60.0, Stage == 2, bJump || (Leads == nullptr && (FastForward() || FVector::Dist2D(Animal->GetActorLocation(), Fold) > 5000.0)));
					Animal->Lead(Leads);
					continue;
				}
				Animal->Lead(nullptr);
				bJump = bJump || FastForward() || FVector::Dist2D(Animal->GetActorLocation(), Centre) > 5000.0;
				Animal->SetHerd(Centre, Radius, bEvening, bJump);
			}
		}
	}
	TArray<int64> Gone;
	for (const TPair<int64, TObjectPtr<ALethesAnimal>>& Pair : Animals)
	{
		if (!Seen.Contains(Pair.Key))
		{
			Gone.Add(Pair.Key);
		}
	}
	for (const int64 Key : Gone)
	{
		if (ALethesAnimal* Animal = Animals[Key].Get())
		{
			Animal->Destroy();
		}
		Animals.Remove(Key);
	}
}
