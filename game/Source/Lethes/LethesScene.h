// The castro as the game shows it (U1-U2): the huts of the core's works, a person per living member of the
// castro and the livestock of each house, kept in step with the snapshot of the day (UGalSimSubsystem).
// Only reads the snapshot on the game thread; the core is never called from here (ADR 0041, 0045).
// ALethesGameMode spawns it when the level has none; it hides the stand-ins of AGalSimTestActor.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "GalSimTypes.h"
#include "LethesInterior.h"

#include "LethesScene.generated.h"

class ALethesAnimal;
class ALethesFields;
class ALethesHeaps;
class ALethesMountain;
class ALethesSmoke;
class ALethesTurf;
class ALethesHut;
class ALethesPerson;
class ALethesSky;
class ALethesTracks;
class FLethesDayShow;
class FLethesPlaces;
class UAnimSequence;
class UGalSimSubsystem;
class USkeletalMesh;

UCLASS()
class LETHES_API ALethesScene : public AActor
{
	GENERATED_BODY()

public:
	ALethesScene();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowHuts = true;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowPeople = true;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowHerds = true;

	UPROPERTY(EditAnywhere, Category = "Lethes")
	bool bShowFields = true;

	// How far from her site's work point a person may stand (her corner of the field or the wood).
	UPROPERTY(EditAnywhere, Category = "Lethes")
	float SiteSpreadCm = 2500.0f;

	// The animals drawn of one species of one house at most.
	UPROPERTY(EditAnywhere, Category = "Lethes")
	int32 MaxAnimalsPerHerd = 40;

	// The mannequin (Epic's Third Person pack, /Game/Characters/Mannequins; tools/unreal/maniqui.ps1),
	// found by name at BeginPlay unless given here.
	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<USkeletalMesh> MaleMesh;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<USkeletalMesh> FemaleMesh;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	TObjectPtr<UAnimSequence> RunAnim;

	// The pace of the walk animation at scale 1 (the mannequin's walk, about 1.5 m/s; to measure on the PC).
	UPROPERTY(EditAnywhere, Category = "Lethes|Mannequin")
	float WalkAnimCmPerSecond = 150.0f;

	// The darkest EV100 the eye gets used to inside a hut (to judge on the brother's PC, with Lumen).
	UPROPERTY(EditAnywhere, Category = "Lethes|Inside")
	float EveningEv = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Lethes|Inside")
	float NightEv = 2.0f;

	UGalSimSubsystem* GetSim() const;

	// A finished hut of that diameter (400 or 500 cm) on the croa with its inside in that light, for the tests
	// (primera.ps1 -Recorrido interior:4:noche); with the sun and the sky off but by day, as the level has no night yet.
	ALethesHut* ShowSample(float DiameterCm, ELethesInside State);

	ALethesSky* GetSky() const { return DayLight; }
	ALethesMountain* GetMountain() const { return Mountain; }

	// "Ir alli" of the map of the person (menus.md 20.3), with the text's «ir <place>»: once her slot is at that place of
	// the agenda, she is put at that site of it ("" where she would go by herself), with a blink, until the slot ends.
	void SendLed(FName Place, FName Site);

	// A hut where somebody sleeps today, or none yet.
	ALethesHut* AnyLivedIn() const;

	// The animation of a gesture (loaded once; null: stand). Seated gestures have another one on a bench.
	UAnimSequence* AnimationFor(FName Gesture, bool bBench = false);

	// The newest trail of a theft on the ground, or none (the tests look at it).
	ALethesTracks* NewestTracks() const;

	// Where the assembly gathers: the clearing of the croa, clear of every plot, of its edge and of the stone (P1830).
	FVector RingGround(const FLethesPlaces& Places);

	// ADR 0104, for the tests: before the door where a dispute is being talked over this evening (Out: its way out in
	// degrees), and who leads a beast to another house now.
	bool MeetingPlace(FVector& OutWhere, double& OutYaw) const;
	const ALethesPerson* LeadsBeast() const;

private:
	void FindMannequin();
	void SyncHuts(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places, const FLethesDayShow& Show);
	// The layers of the works as they stand at this moment of the day (FLethesDayShow), between two snapshots.
	void ShowWorks(const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places, const FLethesDayShow& Show);
	// Phase: 0-2 the slot, 3 the night (P1318: everyone home but the watch). SlotShare: how far into it.
	void SyncPeople(const FGalSimSnapshot& Snapshot, int32 Slot, bool bNight, float SlotShare, bool bNewDay, bool bNewPhase, const FLethesPlaces& Places);
	// The clock and the camera for every person this frame (ALethesPerson::Rhythm), and DU3a in the middle
	// of each slot at x1.
	void UpdateRhythm(UGalSimSubsystem& Sim, int32& OutPhase, float& OutShare);
	void SyncHerds(const FGalSimSnapshot& Snapshot, int32 Slot, const FLethesPlaces& Places, const FLethesDayShow& Show);
	// The threshold of the hut where that house sleeps, or of its house in Alto do Castro until it has one, looking out (X
	// away from the door); false if neither. OutArea: whose ground it is, for the route there.
	bool ThresholdOf(int32 House, const FGalSimSnapshot& Snapshot, FTransform& Out, FName* OutArea = nullptr) const;
	// Where the beast a house gives or receives today waits: by its fold, or beside its house in Alto do Castro.
	FVector PassingFold(int32 House, const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places) const;
	// A beast that passes today from one house to another (P1832, ES1): whose key it has (the core moves a compensation
	// the next morning, a trade the same day) and who leads it.
	struct FPassing
	{
		int64 Key = 0;
		int32 From = 0;
		int32 To = 0;
		int32 Species = 0;
		int32 Carrier = 0;
		bool bAfterMeeting = false;
		bool bMoved = false; // the core already counts it with the one that receives
		TOptional<FVector> Waits; // who will lead it is at the meeting: it waits there, a few steps behind (else, by its fold)
	};
	void PlanBeasts(const FGalSimSnapshot& Snapshot);
	TArray<FPassing> Passing;
	int32 PassingDay = -1;
	TMap<int32, FVector> BeastWaits; // by the index of the handover (SyncPeople)
	TMap<int32, int32> BeastCarrier; // by the index of the handover: who leads its beasts this evening (SyncPeople)
	// The footprints of the thefts of the last days (docs/tareas-pc.md 3.29).
	void SyncTracks(const FGalSimSnapshot& Snapshot, bool bNewDay, const FLethesPlaces& Places, const FLethesDayShow& Show);
	// Where the beasts of a house spend the night: by its dwelling, or a corner of the croa.
	TOptional<FVector> Clearing;
	FVector FoldOf(int32 House, const FGalSimSnapshot& Snapshot, const FLethesPlaces& Places) const;
	// Where a person is in a slot, and the site or place it belongs to (for the route).
	FVector TargetOf(const FGalSimPerson& Person, int32 Slot, bool bHome, const FGalSimSnapshot& Snapshot,
		const FLethesPlaces& Places, FName Gesture, FName& OutArea, TOptional<float>& OutYaw, bool& bOutBench, int32 Try) const;
	// Who speaks to the person led in this slot (an approach or a chat with answers); 0 nobody.
	static int32 SpeakerOf(const FGalSimLife& Life);
	void BringTalker(const FGalSimSnapshot& Snapshot, bool bNewSlot, const FLethesPlaces& Places);
	// At home in a hut of the croa: a spot of its inside, one for each of the house; by a shelter, outside its door.
	// The gesture chooses it (the quern, the loom, a bed for who is ill); bOutBench: she can sit on the bench there.
	FVector HomeSpot(const FGalSimPerson& Person, int32 Slot, const FGalSimSnapshot& Snapshot, bool bHome, FName Gesture, TOptional<float>& OutYaw, bool& bOutBench, int32 Try) const;
	FVector HomeOf(int32 Work, const FGalSimSnapshot& Snapshot, FVector2D& OutCentre, float& OutDiameter) const;
	bool FastForward() const;
	FName GestureFor(const FGalSimPerson& Person, int32 Slot, bool bNight, float SlotShare, bool bMinding,
		const FGalSimSnapshot& Snapshot, FString& OutObject) const;
	void SetPaused(bool bPaused);

	UPROPERTY(VisibleAnywhere, Category = "Lethes")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TMap<int32, TObjectPtr<ALethesHut>> Huts; // by work id

	int32 Talker = 0;     // in Una vida, who came to talk to her in this slot: in front of her
	FVector TalkerAt = FVector::ZeroVector;
	FName LedPlace;       // where the map sent the one led in this slot
	FName LedSite;
	bool bLedGoes = false; // not there yet
	TSet<int32> AsleepIn; // works where somebody sleeps now (SyncPeople)
	TSet<int32> LivedIn; // works where somebody sleeps (SyncHuts)
	TMap<int32, int32> LivedSince; // by work: the first day somebody slept there (the smoke of its hearth)

	UPROPERTY()
	TObjectPtr<ALethesHut> Sample; // ShowSample

	ELethesInside SampleState = ELethesInside::Day;

	UPROPERTY()
	TMap<int32, TObjectPtr<ALethesPerson>> People; // by person id

	UPROPERTY()
	TMap<int64, TObjectPtr<ALethesAnimal>> Animals; // by house, species and number (AnimalKey)

	UPROPERTY()
	TMap<int32, TObjectPtr<ALethesTracks>> Tracks; // by the number of the theft

	// The animation of each gesture of game/Datos/gestos.json, loaded once (null while it has none).
	UPROPERTY()
	TMap<FName, TObjectPtr<UAnimSequence>> GestureAnims;

	UPROPERTY()
	TObjectPtr<ALethesFields> FieldLand; // the parcels and their crops

	UPROPERTY()
	TObjectPtr<ALethesHeaps> Heaps; // the woodpiles and the stone

	UPROPERTY()
	TObjectPtr<ALethesMountain> Mountain; // the scrub that comes back, the burns and the black ground

	UPROPERTY()
	TObjectPtr<ALethesSky> DayLight;

	UPROPERTY()
	TObjectPtr<ALethesSmoke> Smoke; // of the hearths
	void SyncSmoke(const FGalSimSnapshot& Snapshot);

	UPROPERTY()
	TObjectPtr<ALethesTurf> Turf; // the grass at one's feet
	void SyncTurf();
	TArray<FVector> OldTops; // the tips of the roofs of Alto do Castro

	FGalSimSnapshotPtr Shown;
	TArray<FTransform> OldHouses; // of Alto do Castro, in the level
	bool bShownPaused = false;
	bool bLit = false; // the sky has been set once
	int32 ShownDay = -1;
	int32 ShownGame = 0;
	void ClearGame(); // a saved game was loaded: nothing of the one before stays
	int32 ShownPhase = -1;
	int32 ShownDayStep = -1;  // the step of the day last drawn (FLethesDayShow)
	uint32 ShownHeapKey = 0;
	uint32 ShownFieldKey = 0;
	bool bShownMeal = false;
	int32 ShownCastroBeat = -2; // GalSimCastroShow::Beat last drawn: the ring, the baskets and the cold (P1830-P1833)
	int32 MidPhase = -1;      // the phase whose middle is awaited (DU3a)
	bool bMidCounted = false;
	bool bMannequinMissing = false;
	TSet<int32> MissingSpecies; // species whose meshes are not imported: not tried again
	double NextLogSeconds = 0.0;
};
