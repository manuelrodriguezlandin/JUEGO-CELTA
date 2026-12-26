// The sites of the huts on the ground. See LethesSites.h.
#include "LethesSites.h"

#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "GalSimTypes.h"
#include "LethesGround.h"
#include "LethesHut.h"
#include "LethesPlaces.h"

namespace LethesSiteRules
{
	// "estados_solar" of game/Fuentes/Solares/manifiesto.json by GALSIM_SITE_GOOD, FAIR and BAD: the finial of the
	// central stake and the colour of the cord. tools/validar_unreal.py checks it: one row per line, this shape.
	struct FSiteLook
	{
		const TCHAR* Finial;
		uint32 Cord; // sRGB
	};
	const FSiteLook Looks[] = {
		{TEXT("SM_Solar_Remate_Bueno"), 0xe8dbbb},
		{TEXT("SM_Solar_Remate_Sirve"), 0xe6b46e},
		{TEXT("SM_Solar_Remate_Malo"), 0x7a2c0e},
	};

	constexpr int32 FreeSite = 0;     // GALSIM_SITE_FREE
	constexpr int32 TooSmall = 1;     // GALSIM_SITE_TOO_SMALL
	constexpr double StakeCm = 78.0;  // the head of the central stake
	constexpr double FurrowDepthCm = 30.0;
}

ALethesSites::ALethesSites()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
}

UStaticMeshComponent* ALethesSites::Piece(const FString& Name, const FTransform& Where)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Castro/Solares/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Mesh == nullptr)
	{
		static bool bTold = false;
		if (!bTold)
		{
			bTold = true;
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no /Game/Castro/Solares/%s (tools/unreal/cabanas.ps1 -Solo Solares, docs/tareas-pc.md 3.30)"), *Name);
		}
		return nullptr;
	}
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
	Component->SetStaticMesh(Mesh);
	Component->SetupAttachment(RootComponent);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->SetWorldTransform(Where);
	Component->RegisterComponent();
	return Component;
}

void ALethesSites::Clear()
{
	for (UStaticMeshComponent* Component : Pieces)
	{
		Component->DestroyComponent();
	}
	for (UDecalComponent* Component : Furrows)
	{
		Component->DestroyComponent();
	}
	if (Ghost != nullptr)
	{
		Ghost->DestroyComponent();
	}
	Ghost = nullptr;
	Pieces.Reset();
	Furrows.Reset();
	Upright.Reset();
	Tops.Reset();
	Impossible.Reset();
	Hover = 0;
}

void ALethesSites::ShowHouse(const FGalSimSnapshot& Snapshot, int32 House, const FLethesPlaces& Places)
{
	using namespace LethesSiteRules;
	Clear();
	if (House == 0)
	{
		return;
	}
	// The size of its hut: the one the core has open for someone of the house.
	bSmall = true;
	for (const FGalSimWork& Work : Snapshot.Works)
	{
		const bool bHers = Work.Status != EGalSimWorkStatus::Closed && Work.TypeLabel == FName(TEXT("cabana_perecedera")) &&
			Snapshot.People.ContainsByPredicate([&Work, House](const FGalSimPerson& Person)
		{
			return Person.Id == Work.OwnerPerson && Person.Household == House;
		});
		if (bHers)
		{
			bSmall = ALethesHut::IsSmall(Work.DiameterCm);
		}
	}
	const TCHAR* Size = bSmall ? TEXT("D4") : TEXT("D5");
	for (const FGalSimSitePlot& Plot : Snapshot.Sites.Plots)
	{
		if (Plot.House != House || (Plot.Free != FreeSite && Plot.Free != TooSmall && Plot.ChosenBy == 0))
		{
			continue;
		}
		const FVector2D Plan(Plot.PositionCm.X, Plot.PositionCm.Y);
		const FTransform Stand = ALethesHut::PlotPose(GetWorld(), Places, Plan, 0.0f, GetActorLocation().Z, this);
		Upright.Add(Plot.Site, Stand);
		if (Plot.Free == TooSmall)
		{
			Impossible.Add(Plot.Site);
		}
		// The stakes follow the slope under them, as if each were driven in where it stands.
		const FVector At = Stand.GetLocation();
		const double Radius = GetRadiusCm();
		const double SlopeX = (LethesGround::Z(GetWorld(), At.X + Radius, At.Y, At.Z, this) - LethesGround::Z(GetWorld(), At.X - Radius, At.Y, At.Z, this)) / (2.0 * Radius);
		const double SlopeY = (LethesGround::Z(GetWorld(), At.X, At.Y + Radius, At.Z, this) - LethesGround::Z(GetWorld(), At.X, At.Y - Radius, At.Z, this)) / (2.0 * Radius);
		const FVector Up = FVector(-SlopeX, -SlopeY, 1.0).GetSafeNormal();
		const FTransform OnSlope(FRotationMatrix::MakeFromZX(Up, Stand.GetRotation().GetForwardVector()).ToQuat(), At);
		Tops.Add(Plot.Site, At + Up * StakeCm);

		const bool bMarked = Plot.Rank > 0 || Plot.ChosenBy == House;
		TArray<UStaticMeshComponent*> Made = {Piece(FString::Printf(TEXT("SM_Solar_%s_Estacas"), Size), OnSlope)};
		if (bMarked)
		{
			const FSiteLook& Look = Looks[FMath::Clamp(Plot.State, 0, 2)];
			const FLinearColor Cord(FColor(static_cast<uint8>(Look.Cord >> 16), static_cast<uint8>((Look.Cord >> 8) & 0xFF), static_cast<uint8>(Look.Cord & 0xFF)));
			for (const FString& Name : {FString::Printf(TEXT("SM_Solar_%s_Cordel"), Size), FString(Look.Finial)})
			{
				UStaticMeshComponent* Component = Piece(Name, OnSlope);
				Made.Add(Component);
				const int32 Slot = Component != nullptr ? Component->GetMaterialIndex(TEXT("cordel")) : INDEX_NONE;
				if (UMaterialInstanceDynamic* Dynamic = Slot != INDEX_NONE ? Component->CreateDynamicMaterialInstance(Slot) : nullptr)
				{
					Dynamic->SetVectorParameterValue(TEXT("Color"), Cord);
				}
			}
			const FString Name = FString::Printf(TEXT("MI_Solar_%s_Surco"), Size);
			if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Castro/Solares/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				UDecalComponent* Furrow = NewObject<UDecalComponent>(this);
				Furrow->SetupAttachment(RootComponent);
				const double Half = bSmall ? 224.0 : 274.0; // "calco_cm" 448 and 548
				Furrow->DecalSize = FVector(FurrowDepthCm, Half, Half);
				Furrow->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromXZ(-Up, Stand.GetRotation().GetForwardVector()).Rotator());
				Furrow->SetDecalMaterial(Material);
				Furrow->RegisterComponent();
				Furrows.Add(Furrow);
			}
		}
		for (UStaticMeshComponent* Component : Made)
		{
			if (Component != nullptr)
			{
				Pieces.Add(Component);
			}
		}
	}
}

void ALethesSites::SetHover(int32 Site)
{
	if (Site == Hover)
	{
		return;
	}
	Hover = Site;
	const FTransform* Stand = Upright.Find(Site);
	if (Ghost != nullptr)
	{
		Ghost->SetVisibility(Stand != nullptr);
	}
	if (Stand == nullptr)
	{
		return;
	}
	if (Ghost == nullptr)
	{
		Ghost = Piece(bSmall ? TEXT("SM_Fantasma_D4") : TEXT("SM_Fantasma_D5"), *Stand);
		if (Ghost == nullptr)
		{
			return;
		}
		Ghost->SetCastShadow(false);
	}
	Ghost->SetWorldTransform(*Stand);
	const TCHAR* Name = Impossible.Contains(Site) ? TEXT("/Game/Castro/Materiales/MI_Fantasma_NoSePuede.MI_Fantasma_NoSePuede")
		: TEXT("/Game/Castro/Materiales/MI_Fantasma_SePuede.MI_Fantasma_SePuede");
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Name, nullptr, LOAD_NoWarn | LOAD_Quiet);
	for (int32 Index = 0; Material != nullptr && Index < Ghost->GetNumMaterials(); ++Index)
	{
		Ghost->SetMaterial(Index, Material);
	}
}

bool ALethesSites::TopOf(int32 Site, FVector& Out) const
{
	const FVector* Top = Tops.Find(Site);
	Out = Top != nullptr ? *Top : FVector::ZeroVector;
	return Top != nullptr;
}
