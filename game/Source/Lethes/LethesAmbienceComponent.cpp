// The weather beds of U1a (sonido.md 17.3-17.4). See LethesAmbienceComponent.h.
#include "LethesAmbienceComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/AmbientSound.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

#include "GalSimSubsystem.h"
#include "GalSimTypes.h"

namespace LethesAmbience
{
	// The four beds, as sonido_primera.py names their sounds (BEDS).
	const TCHAR* const BedNames[4] = {TEXT("lecho_calma"), TEXT("lecho_viento"), TEXT("lecho_orballo"), TEXT("lecho_lluvia")};
	// Gain of each bed (calma, viento, orballo, lluvia) per state (EGalSimBed). The same table as
	// BED_GAINS of tools/unreal/sonido_primera.py; tools/validar_unreal.py checks it, row by row.
	struct FBedRow { const TCHAR* State; float Gains[4]; };
	const FBedRow BedTable[7] = {
		{TEXT("calma"), {1.0f, 0.0f, 0.0f, 0.0f}},
		{TEXT("viento"), {0.0f, 1.0f, 0.0f, 0.0f}},
		{TEXT("orballo"), {0.0f, 0.0f, 1.0f, 0.0f}},
		{TEXT("orballo_viento"), {0.0f, 0.5f, 1.0f, 0.0f}},
		{TEXT("lluvia"), {0.0f, 0.0f, 0.0f, 1.0f}},
		{TEXT("lluvia_viento"), {0.0f, 0.5f, 0.0f, 1.0f}},
		{TEXT("temporal"), {0.0f, 1.0f, 0.0f, 1.0f}},
	};
	const TCHAR* const ShotPrefixes[3] = {TEXT("petirrojo"), TEXT("carabo"), TEXT("trueno")};
}

const TCHAR* ULethesAmbienceComponent::BedName(int32 Bed)
{
	return Bed >= 0 && Bed < 7 ? LethesAmbience::BedTable[Bed].State : TEXT("-");
}

ULethesAmbienceComponent::ULethesAmbienceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f; // a weather change waits a quarter of a second at most
}

void ULethesAmbienceComponent::BeginPlay()
{
	Super::BeginPlay();
	Beds.Init(nullptr, 4);
	for (TActorIterator<AAmbientSound> It(GetWorld()); It; ++It)
	{
		UAudioComponent* Audio = It->GetAudioComponent();
		const FString Sound = (Audio != nullptr && Audio->Sound != nullptr) ? Audio->Sound->GetName() : FString();
		for (int32 Bed = 0; Bed < 4; ++Bed)
		{
			if (Sound == LethesAmbience::BedNames[Bed])
			{
				Beds[Bed] = Audio;
			}
		}
	}
	for (int32 Kind = 0; Kind < ShotKinds; ++Kind)
	{
		for (int32 N = 1; N <= 8; ++N)
		{
			const FString Name = FString::Printf(TEXT("%s_%d"), LethesAmbience::ShotPrefixes[Kind], N);
			const FString Path = FString::Printf(TEXT("/Game/Sonido/U1a/%s.%s"), *Name, *Name);
			if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				ShotsOf(Kind).Add(Sound);
			}
		}
	}
	PanOnly = NewObject<USoundAttenuation>(this);
	PanOnly->Attenuation.bAttenuate = false;
	PanOnly->Attenuation.bSpatialize = true;
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("LethesTiempo="), Forced))
	{
		for (int32 Bed = 0; Bed < 7; ++Bed)
		{
			if (Forced == LethesAmbience::BedTable[Bed].State)
			{
				ForcedBed = Bed;
			}
		}
	}
	int32 Found = 0;
	for (const TObjectPtr<UAudioComponent>& Bed : Beds)
	{
		Found += Bed != nullptr ? 1 : 0;
	}
	UE_LOG(LogTemp, Display, TEXT("Lethes sound: %d of 4 beds, %d+%d+%d one-shots, forced bed %d"), Found,
		RobinShots.Num(), OwlShots.Num(), ThunderShots.Num(), ForcedBed);
}

int32 ULethesAmbienceComponent::ChooseBed(int32& OutSlot) const
{
	const UGameInstance* Game = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr;
	const UGalSimSubsystem* Sim = Game != nullptr ? Game->GetSubsystem<UGalSimSubsystem>() : nullptr;
	const FGalSimSnapshotPtr Day = Sim != nullptr ? Sim->GetSnapshot() : FGalSimSnapshotPtr();
	if (!Day.IsValid() || !Day->Weather.bValid)
	{
		return -1;
	}
	// The period shown (U1a-1): the three slots; the night of the clock (P1318) keeps the evening's weather.
	OutSlot = Sim->GetCurrentSlot();
	int32 Bed = static_cast<int32>(Day->Weather.BedOf(OutSlot));
	// The next period brings rain: change RainLeadSeconds before it (U1a-3).
	const bool bLast = OutSlot >= 2;
	const FGalSimWeather& Next = bLast ? Day->WeatherTomorrow : Day->Weather;
	const int32 NextSlot = bLast ? 0 : OutSlot + 1;
	int32 Phase = 0;
	double SecondsIn = 0.0;
	double SecondsLeft = 0.0;
	if (!Sim->GetPhaseWindow(Phase, SecondsIn, SecondsLeft))
	{
		SecondsLeft = RainLeadSeconds + 1.0; // paused or only the sun moves: the bed of now
	}
	else if (Phase == 2)
	{
		// From the evening, the next slot comes after the night.
		SecondsLeft += static_cast<double>(Sim->GetNightShare()) * Sim->SecondsPerDay / FMath::Max(Sim->Speed, 0.01f);
	}
	if (Next.bValid && Next.RainOf(NextSlot) != EGalSimRain::Dry && SecondsLeft <= RainLeadSeconds)
	{
		Bed = static_cast<int32>(Next.BedOf(NextSlot));
	}
	return Bed;
}

void ULethesAmbienceComponent::ApplyBed(int32 Bed, float Seconds)
{
	for (int32 Index = 0; Index < Beds.Num(); ++Index)
	{
		UAudioComponent* Audio = Beds[Index];
		if (Audio == nullptr)
		{
			continue;
		}
		if (CurrentBed < 0)
		{
			Audio->SetVolumeMultiplier(1.0f); // the level keeps the -Tiempo volumes; from now on, the fader
		}
		if (!Audio->IsPlaying())
		{
			Audio->Play();
		}
		// Equal power (U1a-3): the fader's sine curve.
		Audio->AdjustVolume(Seconds, LethesAmbience::BedTable[Bed].Gains[Index], EAudioFaderCurve::Sin);
	}
	CurrentBed = Bed;
}

void ULethesAmbienceComponent::UpdateShot(int32 Kind, bool bAllowed, float MinWait, float MaxWait, double Now)
{
	TArray<TObjectPtr<USoundBase>>& Sounds = ShotsOf(Kind);
	if (!bAllowed || Sounds.Num() == 0)
	{
		NextShotAt[Kind] = -1.0; // waits a whole interval when it is allowed again
		return;
	}
	if (NextShotAt[Kind] >= 0.0 && Now >= NextShotAt[Kind])
	{
		int32 Pick = FMath::RandRange(0, Sounds.Num() - 1);
		if (Kind == Thunder && Sounds.Num() > 1 && Pick == LastThunder)
		{
			Pick = (Pick + 1) % Sounds.Num(); // never the same thunder twice in a row
		}
		LastThunder = Kind == Thunder ? Pick : LastThunder;
		// A side between -0.7 and 0.7 and +-3 dB (U1a-4): a point 5 m from the camera at that angle.
		const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
		const float Side = FMath::FRandRange(-0.7f, 0.7f);
		const float Gain = FMath::Pow(10.0f, FMath::FRandRange(-3.0f, 3.0f) / 20.0f);
		FVector Where = FVector::ZeroVector;
		if (Camera != nullptr)
		{
			const FQuat View = Camera->GetCameraRotation().Quaternion();
			const FVector Dir = View.GetForwardVector() * FMath::Sqrt(1.0f - Side * Side) + View.GetRightVector() * Side;
			Where = Camera->GetCameraLocation() + Dir * 500.0;
		}
		UGameplayStatics::PlaySoundAtLocation(this, Sounds[Pick], Where, FRotator::ZeroRotator, Gain, 1.0f, 0.0f, PanOnly);
	}
	if (NextShotAt[Kind] < 0.0 || Now >= NextShotAt[Kind])
	{
		NextShotAt[Kind] = Now + FMath::FRandRange(MinWait, MaxWait);
	}
}

void ULethesAmbienceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	int32 Slot = 0;
	const int32 Chosen = ChooseBed(Slot);
	const int32 Bed = ForcedBed >= 0 ? ForcedBed : Chosen;
	if (Bed < 0)
	{
		return; // no day yet: the level's volumes stay
	}
	if (Bed != CurrentBed)
	{
		ApplyBed(Bed, CurrentBed < 0 ? 0.0f : FadeSeconds);
	}
	// U1a-4: robin by day, dry and calm (half as often in drizzle); tawny owl in the evening, calm;
	// thunder only with a storm (kStorm) in the period shown.
	const double Now = GetWorld()->GetRealTimeSeconds();
	const bool bDay = Slot <= 1;
	const bool bCalm = Bed == static_cast<int32>(EGalSimBed::Calm);
	const bool bDrizzle = Bed == static_cast<int32>(EGalSimBed::Drizzle);
	const float RobinFactor = bDrizzle ? 2.0f : 1.0f;
	UpdateShot(Robin, bOneShots && bDay && (bCalm || bDrizzle), 20.0f * RobinFactor, 60.0f * RobinFactor, Now);
	UpdateShot(Owl, bOneShots && !bDay && bCalm, 60.0f, 180.0f, Now);
	UpdateShot(Thunder, bOneShots && Bed == static_cast<int32>(EGalSimBed::Storm), 20.0f, 90.0f, Now);
}
