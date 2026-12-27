// The clouds and the rain of the day (docs/tareas-pc.md 3.35). See LethesSky.h.
#include "LethesSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "LethesGround.h"

namespace LethesWeatherRules
{
	constexpr double DomeCm = 12000000.0; // beyond the farthest hill (the far relief ends at some 30 km)
	constexpr double ShapeRadiusCm = 50.0; // of the engine's sphere and cylinder
	constexpr double RainRadiiCm[3] = {230.0, 750.0, 2400.0};
	constexpr double RainColumns[3] = {150.0, 260.0, 420.0};
	constexpr double RainLengthCm[3] = {55.0, 120.0, 260.0};
	constexpr double RainShare[3] = {0.32, 0.26, 0.2};
	constexpr double FallCmPerSecond = 750.0;
	constexpr double RainFadesFromCm = 4000.0; // over the ground, from the camera of the gestor
	constexpr double DriftPerSecond = 0.0035;
}

void ALethesSky::MakeWeather()
{
	using namespace LethesWeatherRules;
	for (TActorIterator<ASkyLight> It(GetWorld()); It && SkyLight == nullptr; ++It)
	{
		SkyLight = It->GetLightComponent();
	}
	const TCHAR* const Paints[2] = {TEXT("/Game/Cielo/M_Lethes_Nubes.M_Lethes_Nubes"), TEXT("/Game/Cielo/M_Lethes_Lluvia.M_Lethes_Lluvia")};
	const TCHAR* const Shapes[2] = {TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder")};
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const int32 Kind = Index == 0 ? 0 : 1;
		UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, Paints[Kind], nullptr, LOAD_NoWarn | LOAD_Quiet);
		UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, Shapes[Kind], nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Paint == nullptr || Shape == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s (tools/unreal/cabanas.ps1 -Solo Cielo, docs/tareas-pc.md 3.35)"), Paints[Kind]);
			Curtains.Reset();
			CurtainPaints.Reset();
			return;
		}
		UStaticMeshComponent* Curtain = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("Curtain%d"), Index)));
		Curtain->SetStaticMesh(Shape);
		Curtain->SetupAttachment(RootComponent);
		Curtain->SetMobility(EComponentMobility::Movable);
		Curtain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Curtain->SetCanEverAffectNavigation(false);
		Curtain->SetCastShadow(false);
		Curtain->bAffectDistanceFieldLighting = false;
		Curtain->SetTranslucentSortPriority(Index == 0 ? -100 : 10 - Index); // the clouds behind all, the near rain last
		const double Radius = Index == 0 ? DomeCm : RainRadiiCm[Index - 1];
		const double Wide = Radius / ShapeRadiusCm;
		Curtain->SetRelativeScale3D(FVector(Wide, Wide, Index == 0 ? Wide : Wide * 3.0));
		Curtain->RegisterComponent();
		Curtain->SetVisibility(Index == 0);
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Paint, this);
		Curtain->SetMaterial(0, Own);
		if (Index > 0)
		{
			Own->SetScalarParameterValue(TEXT("Columnas"), static_cast<float>(RainColumns[Index - 1]));
			Own->SetScalarParameterValue(TEXT("Largo"), static_cast<float>(RainLengthCm[Index - 1]));
		}
		Curtains.Add(Curtain);
		CurtainPaints.Add(Own);
	}
}

void ALethesSky::Attend(const FVector& Eyes, bool bIndoors, float DeltaSeconds)
{
	using namespace LethesWeatherRules;
	if (Curtains.Num() == 0)
	{
		return;
	}
	// The first time as it is; then the sky takes its time to cover and to clear.
	const float Rate = bWeatherSet ? 0.7f : 0.0f;
	Cover = FMath::FInterpTo(Cover, WantedCover, static_cast<double>(DeltaSeconds), static_cast<double>(Rate));
	Falling = FMath::FInterpTo(Falling, WantedFalling, static_cast<double>(DeltaSeconds), static_cast<double>(Rate));
	bWeatherSet = true;
	const double Wind = bWindy ? 2.5 : 1.0;
	Drift += DeltaSeconds * DriftPerSecond * Wind;
	Fall = FMath::Fmod(Fall + DeltaSeconds, 3600.0);

	// How bright they are beside the sun of the level: white at noon, warm at sunset, with the moon hardly there.
	const double Low = FMath::SmoothStep(-0.02, 0.35, SunWay.Z);
	const double Day = FMath::Max(1.0 - Darkness, 0.0);
	const double Bright = SunLux * FMath::Lerp(0.0012, 0.1, Day * FMath::Lerp(0.35, 1.0, Low));
	const FLinearColor Warm = FMath::Lerp(FLinearColor(1.0f, 0.62f, 0.4f), FLinearColor(1.0f, 0.98f, 0.95f), static_cast<float>(FMath::Max(Low, Darkness * 1.0)));
	const FLinearColor Dull(0.86f, 0.9f, 0.95f);
	const float Close = static_cast<float>(FMath::Clamp(Cover * 5.0 - 4.0, 0.0, 1.0));
	const float Heavy = static_cast<float>(FMath::Clamp(Falling, 0.0, 1.0));
	const FLinearColor White = FMath::Lerp(Warm, Dull, Close) * static_cast<float>(Bright * FMath::Lerp(1.0, FMath::Lerp(0.6, 0.42, static_cast<double>(Heavy)), static_cast<double>(Close)));
	AirColour = White * FLinearColor(0.72f, 0.77f, 0.84f);
	UMaterialInstanceDynamic* Clouds = CurtainPaints[0];
	Clouds->SetScalarParameterValue(TEXT("Cubierto"), static_cast<float>(Cover));
	Clouds->SetVectorParameterValue(TEXT("Deriva"), FLinearColor(static_cast<float>(FMath::Fmod(Drift, 289.0)), static_cast<float>(FMath::Fmod(Drift * 0.4, 289.0)), 0.0f));
	Clouds->SetVectorParameterValue(TEXT("HaciaSol"), FLinearColor(static_cast<float>(SunWay.X), static_cast<float>(SunWay.Y), static_cast<float>(SunWay.Z)));
	Clouds->SetVectorParameterValue(TEXT("Color"), White);
	Clouds->SetVectorParameterValue(TEXT("ColorBajo"), White * FMath::Lerp(0.55f, 0.72f, Close) * FLinearColor(0.94f, 0.97f, 1.0f));
	Clouds->SetVectorParameterValue(TEXT("ColorSol"), Warm * static_cast<float>(Bright * 1.2 * Day * (1.0 - Close)));
	Curtains[0]->SetWorldLocation(Eyes);

	// The rain near the ground: from far above it is only the grey of the air.
	const double High = FMath::Max(Eyes.Z - LethesGround::Z(GetWorld(), Eyes.X, Eyes.Y, Eyes.Z, this), 0.0);
	const double Seen = 1.0 - FMath::SmoothStep(RainFadesFromCm, RainFadesFromCm * 3.0, High);
	for (int32 Index = 1; Index < Curtains.Num(); ++Index)
	{
		// Under a roof the near curtain would fall inside; the walls hide the others, and the door shows them.
		const bool bShow = Falling > 0.03 && Seen > 0.02 && !(bIndoors && Index == 1);
		Curtains[Index]->SetVisibility(bShow);
		if (!bShow)
		{
			continue;
		}
		Curtains[Index]->SetWorldLocation(Eyes);
		UMaterialInstanceDynamic* Rain = CurtainPaints[Index];
		Rain->SetScalarParameterValue(TEXT("Caida"), static_cast<float>(Fall * FallCmPerSecond * FMath::Lerp(0.55, 1.0, Falling) / RainLengthCm[Index - 1]));
		Rain->SetScalarParameterValue(TEXT("Densidad"), static_cast<float>(FMath::Lerp(0.25, 0.7, Falling)));
		Rain->SetScalarParameterValue(TEXT("Opacidad"), static_cast<float>(RainShare[Index - 1] * FMath::Lerp(0.6, 1.0, Falling) * Seen));
		Rain->SetScalarParameterValue(TEXT("Inclina"), static_cast<float>(Wind * 0.0006 * RainColumns[Index - 1] / RainRadiiCm[Index - 1] * 40.0));
		Rain->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(White, FLinearColor::White * static_cast<float>(Bright), 0.35f));
	}
	if (Sun != nullptr)
	{
		Sun->SetAtmosphereSunDiskColorScale(FLinearColor::White * (1.0f - Close)); // so bright that it came through any cloud
	}
	if (SkyLight != nullptr)
	{
		// The light of the sky is captured without the clouds: under a closed sky it is no longer blue.
		SkyLight->SetLightColor(FMath::Lerp(FLinearColor::White, FLinearColor(1.0f, 0.88f, 0.74f), Close));
		// Without Lumen nothing gives back the light of the ground and whatever has the sun behind is black: its light goes
		// in the lower half of the sky light. In steps: each change makes the draw commands again.
		static const IConsoleVariable* Method = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicGlobalIlluminationMethod"));
		const bool bLumen = Method != nullptr && Method->GetInt() != 0;
		const double Ground = bLumen ? 0.0 : (SunLux * (1.0 - 0.8 * Grey) * FMath::Max(SunWay.Z, 0.0) + SunLux * 0.15 * Day) / UE_DOUBLE_PI *
			(bIndoors ? 0.2 : 1.0); // the walls are between
		if (Bounce < 0.0f || FMath::Abs(Ground - Bounce) > SunLux * 0.01)
		{
			Bounce = static_cast<float>(Ground);
			SkyLight->SetLowerHemisphereColor(FLinearColor(0.34f, 0.29f, 0.2f) * Bounce);
		}
	}
}
