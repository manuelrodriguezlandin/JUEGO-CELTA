// The light of the day. See LethesSky.h.
#include "LethesSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "EngineUtils.h"

#include "GalSimTypes.h"

namespace LethesSkyRules
{
	constexpr double LatitudeDeg = 42.637; // the croa (data/lugares_terreno.json "marco")
	constexpr double TiltDeg = 23.7;       // of the axis, about 300 BC
	constexpr double EquinoxDay = 80.0;    // of the calendar of the core, whose seasons are those of today
	constexpr double MoonDays = 29.530588;
	constexpr double EveningBefore = 0.7;  // hours before sunset the evening begins...
	constexpr double EveningAfter = 0.8;   // ...and after it ends, still with some light: there is much to see in it
	constexpr double MidMorning = 10.0;
	constexpr double MaxHoursPerSecond = 6.0;

	double SunLongitude(int32 DayOfYear)
	{
		return (DayOfYear - EquinoxDay) * 360.0 / 365.0;
	}

	double Declination(double LongitudeDeg)
	{
		return FMath::Asin(FMath::Sin(FMath::DegreesToRadians(TiltDeg)) * FMath::Sin(FMath::DegreesToRadians(LongitudeDeg)));
	}
}

ALethesSky::ALethesSky()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(RootComponent);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetIntensity(0.0f);
	Moon->SetLightColor(FLinearColor(0.62f, 0.74f, 1.0f));
	Moon->SetAtmosphereSunLight(true);
	Moon->SetAtmosphereSunLightIndex(1);
}

void ALethesSky::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It && Sun == nullptr; ++It)
	{
		Sun = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		SunLux = Sun != nullptr ? Sun->Intensity : SunLux;
	}
	if (Sun != nullptr)
	{
		Sun->ForwardShadingPriority = 1; // over the moon, for what can have only one light (translucent things)
		Sun->MarkRenderStateDirty();
	}
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It && Fog == nullptr; ++It)
	{
		Fog = It->GetComponent();
	}
	if (Fog != nullptr)
	{
		FogDensity = Fog->FogDensity;
		FogColour = Fog->FogInscatteringLuminance;
		FogSunColour = Fog->DirectionalInscatteringLuminance;
	}
	MakeWeather();
	UE_LOG(LogTemp, Log, TEXT("Lethes: cielo, sol %s y niebla %s"), Sun != nullptr ? TEXT("si") : TEXT("NO"), Fog != nullptr ? TEXT("si") : TEXT("NO"));
}

double ALethesSky::SunsetHour(int32 DayOfYear)
{
	using namespace LethesSkyRules;
	const double Turn = -FMath::Tan(FMath::DegreesToRadians(LatitudeDeg)) * FMath::Tan(Declination(SunLongitude(DayOfYear)));
	return 12.0 + FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Turn, -1.0, 1.0))) / 15.0;
}

FVector ALethesSky::Towards(int32 DayOfYear, double Hour, double AheadDeg)
{
	using namespace LethesSkyRules;
	const double Latitude = FMath::DegreesToRadians(LatitudeDeg);
	const double High = Declination(SunLongitude(DayOfYear) + AheadDeg);
	const double Turn = FMath::DegreesToRadians((Hour - 12.0) * 15.0 - AheadDeg); // hour angle, west positive
	const double East = -FMath::Cos(High) * FMath::Sin(Turn);
	const double North = FMath::Cos(Latitude) * FMath::Sin(High) - FMath::Sin(Latitude) * FMath::Cos(High) * FMath::Cos(Turn);
	const double Up = FMath::Sin(Latitude) * FMath::Sin(High) + FMath::Cos(Latitude) * FMath::Cos(High) * FMath::Cos(Turn);
	return FVector(East, -North, Up).GetSafeNormal();
}

void ALethesSky::KeepSeason(int32 DayOfYear)
{
	if (LeafDay == static_cast<float>(DayOfYear) || GetWorld() == nullptr)
	{
		return;
	}
	LeafDay = static_cast<float>(DayOfYear);
	// Not there with the trees of Fab, or before cabanas.ps1 -Solo Arboles.
	const TCHAR* Path = TEXT("/Game/Castro/Arboles/MPC_Estacion.MPC_Estacion");
	if (UMaterialParameterCollection* Season = LoadObject<UMaterialParameterCollection>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		if (UMaterialParameterCollectionInstance* Mine = GetWorld()->GetParameterCollectionInstance(Season))
		{
			Mine->SetScalarParameterValue(TEXT("DiaDelAno"), LeafDay);
		}
	}
}

void ALethesSky::Follow(const FGalSimSnapshot& Snapshot, int32 Phase, double Share, bool bFlashes, float DeltaSeconds)
{
	using namespace LethesSkyRules;
	const int32 Day = Snapshot.Date.DayOfYear;
	KeepSeason(TestDay > 0 ? TestDay : Day);
	const double Sunset = SunsetHour(Day);
	const double Sunrise = 24.0 - Sunset;
	const double Evening = Sunset - EveningBefore;
	const double Dark = Sunset + EveningAfter;
	double Hour = MidMorning;
	if (TestHour >= 0.0)
	{
		Hour = TestHour;
	}
	else if (!bFlashes)
	{
		Hour = Phase <= 0 ? FMath::Lerp(Sunrise, 12.0, Share) : Phase == 1 ? FMath::Lerp(12.0, Evening, Share)
			: Phase == 2 ? FMath::Lerp(Evening, Dark, Share) : FMath::Fmod(FMath::Lerp(Dark, 24.0 + Sunrise, Share), 24.0);
	}
	if (ShownHour < 0.0 || TestHour >= 0.0)
	{
		ShownHour = Hour;
	}
	else
	{
		// A change of speed or of phase is a quick turn of the sky, not a cut.
		double Way = FMath::Fmod(Hour - ShownHour + 36.0, 24.0) - 12.0;
		Way = FMath::Clamp(Way, -MaxHoursPerSecond * DeltaSeconds, MaxHoursPerSecond * DeltaSeconds);
		ShownHour = FMath::Fmod(ShownHour + Way + 24.0, 24.0);
	}
	const EGalSimRain Falls[4] = {Snapshot.Weather.RainMorning, Snapshot.Weather.RainAfternoon, Snapshot.Weather.RainEvening, Snapshot.Weather.RainNight};
	const int32 Rain = TestRain >= 0 ? TestRain : Snapshot.Weather.bValid ? static_cast<int32>(Falls[FMath::Clamp(Phase, 0, 3)]) : 0;
	const double Wanted = Rain == 0 ? 0.0 : Rain == 1 ? 0.55 : 1.0;
	WantedFalling = Rain == 0 ? 0.0 : Rain == 1 ? 0.35 : 1.0;
	// A dry day has its own clouds, the same all day (the core only knows the rain): more after days of rain.
	const double Own = FMath::Frac(FMath::Sin(Snapshot.Date.DaysElapsed * 12.9898) * 4375.8545);
	WantedCover = Rain == 0 ? FMath::Clamp(0.2 + 0.4 * FMath::Abs(Own) + (Snapshot.Weather.RainStreak > 0 ? 0.2 : 0.0), 0.2, 0.8) : 1.0;
	bWindy = Snapshot.Weather.bValid && Snapshot.Weather.bWind;
	Grey = FMath::FInterpTo(Grey, Wanted, static_cast<double>(DeltaSeconds), 0.7);

	const FVector ToSun = Towards(Day, ShownHour, 0.0);
	SunWay = ToSun;
	const double SunUp = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(ToSun.Z, -1.0, 1.0)));
	Darkness = static_cast<float>(1.0 - FMath::SmoothStep(-9.0, 3.0, SunUp));
	if (Sun != nullptr)
	{
		Sun->SetWorldRotation((-ToSun).Rotation());
		Sun->SetIntensity(static_cast<float>(SunLux * (1.0 - 0.8 * Grey)));
	}
	const double Age = FMath::Fmod(static_cast<double>(Snapshot.Date.DaysElapsed), MoonDays) / MoonDays * 360.0;
	const FVector ToMoon = Towards(Day, ShownHour, Age);
	const double Lit = (1.0 - FMath::Cos(FMath::DegreesToRadians(Age))) * 0.5 * FMath::SmoothStep(0.0, 0.2, ToMoon.Z) * (1.0 - 0.8 * Grey);
	const bool bMoon = Lit > 0.1;
	// Without a moon, the light of the stars from overhead, with no shadow of its own.
	Moon->SetWorldRotation((bMoon ? -ToMoon : FVector(0.2, 0.1, -1.0)).Rotation());
	Moon->SetIntensity(static_cast<float>(SunLux * (Starlight + FullMoon * Lit) * Darkness));
	Moon->SetCastShadows(bMoon);
	if (Fog != nullptr)
	{
		const double Day_ = 1.0 - Darkness;
		const float Seen = static_cast<float>(FMath::Lerp(0.004, 1.0, Day_ * Day_));
		Fog->SetFogDensity(static_cast<float>(FogDensity * (1.0 + 2.0 * Grey)));
		Fog->SetFogInscatteringColor(FogColour * Seen);
		Fog->SetDirectionalInscatteringColor(FogSunColour * static_cast<float>(Seen * (1.0 - Grey)));
	}
}
