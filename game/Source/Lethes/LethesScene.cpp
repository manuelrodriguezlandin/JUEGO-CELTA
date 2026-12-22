// The castro as the game shows it (U1-U2). See LethesScene.h.
#include "LethesScene.h"

#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Modules/ModuleManager.h"

#include "GalSimSubsystem.h"
#include "GalSimTestActor.h"
#include "LethesAnimal.h"
#include "LethesGestures.h"
#include "LethesHut.h"
#include "LethesPerson.h"
#include "LethesPlaces.h"

namespace LethesSceneRules
{
	const FName Croa(TEXT("croa"));
	const FName Home(TEXT("casa"));
	const FName AltoDoCastro(TEXT("alto_do_castro"));

	int64 AnimalKey(int32 House, int32 Species, int32 Number)
	{
		return (static_cast<int64>(House) << 24) | (static_cast<int64>(Species) << 16) | static_cast<int64>(Number);
	}

	// A person's seed for an area: the same corner every day she goes there.
	uint32 SeedOf(int32 Person, FName Area)
	{
		return FLethesPlaces::StableHash(FString::Printf(TEXT("persona/%d/%s"), Person, *Area.ToString()));
	}

	// A point round a centre at a stable angle, between two radii.
	FVector Around(const FVector2D& Centre, double Z, uint32 Seed, double Inner, double Outer)
	{
		const double Turn = FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 11)) * 2.0 * UE_DOUBLE_PI;
		const double Radius = Inner + (Outer - Inner) * FLethesPlaces::Unit(FLethesPlaces::Mix(Seed, 12));
		return FVector(Centre.X + FMath::Cos(Turn) * Radius, Centre.Y + FMath::Sin(Turn) * Radius, Z);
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
	// The cylinders and boxes of the first scene give way to the real pieces; the test actor keeps its
	// line of text, the sound beds and the founding.
	for (TActorIterator<AGalSimTestActor> It(GetWorld()); It; ++It)
	{
		It->bDrawStandIns = false;
	}
	const UGalSimSubsystem* Sim = GetSim();
	const FLethesPlaces& Places = FLethesPlaces::Get(Sim != nullptr ? Sim->GetDataDirectory() : FString());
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

UAnimSequence* ALethesScene::GestureAnimation(const FGalSimPerson& Person, int32 Slot)
{
	const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
	const FLethesGestures& Gestures = FLethesGestures::Get();
	const FName Gesture = Gestures.GestureOf(Now != nullptr ? Now->ActivityLabel : NAME_None, Slot, Person.bInBed);
	if (const TObjectPtr<UAnimSequence>* Cached = GestureAnims.Find(Gesture))
	{
		return Cached->Get();
	}
	// Xoan's gestures will live in /Game/Castro/Gestos (U2b); until then every gesture stands.
	UAnimSequence* Animation = nullptr;
	const FString Name = Gestures.AnimationOf(Gesture);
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

double ALethesScene::SlotRealSeconds(const FGalSimSnapshot& Snapshot, int32 Slot) const
{
	const UGalSimSubsystem* Sim = GetSim();
	if (Sim == nullptr || Sim->Speed <= 0.0f)
	{
		return 10.0;
	}
	const int32 Total = Snapshot.SlotMinutes[0] + Snapshot.SlotMinutes[1] + Snapshot.SlotMinutes[2];
	const double Share = Total > 0 && Slot >= 0 && Slot < 3 ? static_cast<double>(Snapshot.SlotMinutes[Slot]) / Total : 1.0 / 3.0;
	return Share * Sim->SecondsPerDay / Sim->Speed;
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
	const FLethesPlaces& Places = FLethesPlaces::Get(Sim->GetDataDirectory());
	const int32 Slot = Sim->GetCurrentSlot();
	const bool bNewSnapshot = Snapshot != Shown;
	const bool bNewDay = Snapshot->Date.DaysElapsed != ShownDay;
	const bool bNewSlot = Slot != ShownSlot;
	Shown = Snapshot;
	ShownDay = Snapshot->Date.DaysElapsed;
	ShownSlot = Slot;
	if (bNewSnapshot && bShowHuts)
	{
		SyncHuts(*Snapshot, Places);
	}
	if ((bNewSnapshot || bNewSlot) && bShowPeople && !bMannequinMissing)
	{
		SyncPeople(*Snapshot, Slot, bNewDay, Places);
	}
	if ((bNewSnapshot || bNewSlot) && bShowHerds)
	{
		SyncHerds(*Snapshot, Slot, Places);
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
		UE_LOG(LogTemp, Log, TEXT("Lethes: %d personas, %d animales, %d cabanas; caminos por NavMesh %d, por los caminos %d, rectos %d; saltos %d"),
			People.Num(), Animals.Num(), Huts.Num(), ALethesPerson::RoutesByNavMesh, ALethesPerson::RoutesByPaths,
			ALethesPerson::RoutesStraight, ALethesPerson::Jumps);
	}
}

void ALethesScene::SyncHuts(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places)
{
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
		Hut->ShowWork(Work, Places);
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

FVector ALethesScene::TargetOf(const FGalSimPerson& Person, int32 Slot, const FGalSimSnapshot& Snapshot,
	const FLethesPlaces& Places, FName& OutArea) const
{
	using namespace LethesSceneRules;
	const FGalSimSlot* Now = Person.Slots.IsValidIndex(Slot) ? &Person.Slots[Slot] : nullptr;
	OutArea = Croa;

	// Building: round the hut, outside its wall.
	if (Now != nullptr && Now->Work != 0)
	{
		FVector2D Centre;
		float Diameter = 0.0f;
		const FVector At = HomeOf(Now->Work, Snapshot, Centre, Diameter);
		return Around(Centre, At.Z, SeedOf(Person.Id, FName(*FString::Printf(TEXT("obra%d"), Now->Work))),
			Diameter * 0.5 + 80.0, Diameter * 0.5 + 220.0);
	}
	// At home: inside the dwelling where her house sleeps, or back in Alto do Castro.
	if (Now == nullptr || Now->PlaceLabel == Home)
	{
		if (Person.SleepsInWork != 0)
		{
			FVector2D Centre;
			float Diameter = 0.0f;
			const FVector At = HomeOf(Person.SleepsInWork, Snapshot, Centre, Diameter);
			return Around(Centre, At.Z, SeedOf(Person.Id, Home), 0.0, FMath::Max(Diameter * 0.3, 60.0));
		}
		if (Person.Housing == EGalSimHousing::OldCastro)
		{
			if (const FLethesPath* Path = Places.PathTo(AltoDoCastro))
			{
				OutArea = AltoDoCastro;
				const FVector& End = Path->PointsCm.Last();
				return Around(FVector2D(End.X, End.Y), End.Z, SeedOf(Person.Id, AltoDoCastro), 100.0, 1500.0);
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
			return Places.PointIn(*Area, SeedOf(Person.Id, Site), SiteSpreadCm);
		}
	}
	// A place of the agenda with its own point or outline (croa, fuera, or a place's nearest site).
	if (Now != nullptr)
	{
		if (const FLethesArea* Area = Places.Place(Now->PlaceLabel))
		{
			OutArea = Now->PlaceLabel;
			return Places.PointIn(*Area, SeedOf(Person.Id, Now->PlaceLabel), SiteSpreadCm);
		}
	}
	// Nothing known: somewhere on the croa.
	if (const FLethesArea* Area = Places.Place(Croa))
	{
		return Places.PointIn(*Area, SeedOf(Person.Id, Croa), 2000.0);
	}
	return FVector(0.0, 0.0, 24260.0);
}

void ALethesScene::SyncPeople(const FGalSimSnapshot& Snapshot, int32 Slot, bool bNewDay, const FLethesPlaces& Places)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	// Arrive in the first third of the slot at the latest (at least 4 s to walk what is in view).
	const double ArriveBy = Now + FMath::Max(4.0, SlotRealSeconds(Snapshot, Slot) / 3.0);
	const bool bJumpAll = FastForward();
	TSet<int32> Seen;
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
			Body.WalkAnimCmPerSecond = WalkAnimCmPerSecond;
			if (Body.Mesh != nullptr)
			{
				// PC: comprobar firma (USkeletalMesh::GetBounds, the imported bounds of the mesh).
				Body.MeshHeightCm = static_cast<float>(Body.Mesh->GetBounds().BoxExtent.Z * 2.0);
			}
			Actor->Setup(Person.Id, Person.bMale, Person.AgeYears, Body);
			People.Add(Person.Id, Actor);
		}
		else if (bNewDay)
		{
			Actor->SetAge(Person.AgeYears);
		}
		FName Area;
		const FVector Target = TargetOf(Person, Slot, Snapshot, Places, Area);
		// x2-x3: whoever goes far is put in her place (P1036); near, she walks.
		const bool bFar = FVector::Dist2D(Actor->GetActorLocation(), Target) > 3000.0;
		Actor->GoTo(Target, Area, ArriveBy, bJumpAll && bFar, Places);
		Actor->SetGesture(GestureAnimation(Person, Slot));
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

void ALethesScene::SyncHerds(const FGalSimSnapshot& Snapshot, int32 Slot, const FLethesPlaces& Places)
{
	using namespace LethesSceneRules;
	const bool bEvening = Slot == 2;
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
			for (const FGalSimPerson& Person : Snapshot.People)
			{
				if (Person.Household == House.House && Person.SleepsInWork != 0)
				{
					FVector2D Hut;
					float Diameter = 0.0f;
					const FVector At = HomeOf(Person.SleepsInWork, Snapshot, Hut, Diameter);
					// A few metres outside the hut, on its own side (the fold will come with the cercados).
					Centre = Around(Hut, At.Z, FLethesPlaces::Mix(static_cast<uint32>(House.House), 32), Diameter * 0.5 + 600.0,
						Diameter * 0.5 + 900.0);
					bFound = true;
					break;
				}
			}
		}
		if (!bFound)
		{
			if (const FLethesArea* CroaArea = Places.Place(Croa))
			{
				Centre = Places.PointIn(*CroaArea, FLethesPlaces::Mix(static_cast<uint32>(House.House), 33), 2500.0);
			}
		}
		for (int32 Species = 0; Species < ALethesAnimal::Species && Species < House.Heads.Num(); ++Species)
		{
			if (MissingSpecies.Contains(Species))
			{
				continue;
			}
			const int32 Count = FMath::Min(FMath::RoundToInt(House.Heads[Species]), MaxAnimalsPerHerd);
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
