// A hut of the core (U1, criterion 4). See LethesHut.h.
#include "LethesHut.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "LethesGround.h"
#include "LethesPlaces.h"

namespace LethesHuts
{
	// The pieces of game/Fuentes/Cabanas/manifiesto.json by work type of data/construccion.json. A row shows
	// once its Task has begun and hides once its UntilTask is done (the abrigo's branches on the ground go
	// up into its frame; a pile goes when what it feeds is built). tools/validar_unreal.py reads this table:
	// keep one row per line and this exact shape.
	struct FHutPiece
	{
		const TCHAR* WorkType;  // "obra" of the piece
		int32 DiameterDm;       // interior diameter of the mesh (dwellings: D4 or D5); 0: at its own size
		const TCHAR* Mesh;      // asset in /Game/Castro/Cabanas
		const TCHAR* Task;      // shown once this task has begun
		const TCHAR* UntilTask; // hidden once this task is done (nullptr: never)
		bool bAdvance;          // grows with its task (material parameter "Avance", UV_Avance)
		bool bRoof;             // hidden when the core says the dwelling is roofless
		float PileTurnDeg;      // a pile: where beside the hut, turned from the door (0: not a pile)
	};

	const FHutPiece HutPieces[] = {
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Postes"), TEXT("levantar_armazon"), nullptr, false, false, 0.0f},
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Entramado"), TEXT("tejer_paredes"), nullptr, true, false, 0.0f},
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Barro"), TEXT("mantear"), nullptr, true, false, 0.0f},
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Cubierta"), TEXT("atar_cubierta"), nullptr, false, true, 0.0f},
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Puerta"), TEXT("puerta"), nullptr, false, false, 0.0f},
		{TEXT("cabana_perecedera"), 40, TEXT("SM_Vivienda_D4_Hogar"), TEXT("suelo_hogar"), nullptr, false, false, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Postes"), TEXT("levantar_armazon"), nullptr, false, false, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Entramado"), TEXT("tejer_paredes"), nullptr, true, false, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Barro"), TEXT("mantear"), nullptr, true, false, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Cubierta"), TEXT("atar_cubierta"), nullptr, false, true, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Puerta"), TEXT("puerta"), nullptr, false, false, 0.0f},
		{TEXT("cabana_perecedera"), 50, TEXT("SM_Vivienda_D5_Hogar"), TEXT("suelo_hogar"), nullptr, false, false, 0.0f},
		{TEXT("abrigo"), 0, TEXT("SM_Abrigo_Ramas"), TEXT("abrigo_ramas"), TEXT("abrigo_armar"), false, false, 0.0f},
		{TEXT("abrigo"), 0, TEXT("SM_Abrigo_Armazon"), TEXT("abrigo_armar"), nullptr, false, false, 0.0f},
		{TEXT("abrigo"), 0, TEXT("SM_Abrigo_Cubierta"), TEXT("abrigo_cubrir"), nullptr, false, true, 0.0f},
		{TEXT("cabana_perecedera"), 0, TEXT("SM_Pila_Troncos"), TEXT("cortar_postes"), TEXT("levantar_armazon"), false, false, 60.0f},
		{TEXT("cabana_perecedera"), 0, TEXT("SM_Monton_Piedra"), TEXT("agujeros_zanja"), TEXT("levantar_armazon"), false, false, 130.0f},
		{TEXT("cabana_perecedera"), 0, TEXT("SM_Monton_Tierra"), TEXT("sacar_barro"), TEXT("mantear"), false, false, -60.0f},
		{TEXT("cabana_perecedera"), 0, TEXT("SM_Monton_Brezo"), TEXT("recoger_cubierta"), TEXT("atar_cubierta"), false, false, -130.0f},
	};
	constexpr int32 PieceCount = UE_ARRAY_COUNT(HutPieces);

	// Dwellings below this interior diameter take the D4 pieces, the rest the D5 ones.
	constexpr float SmallDwellingBelowCm = 450.0f;

	// The core's condition of a dwelling (GALSIM_CONDITION_ROOFLESS).
	constexpr int32 ConditionRoofless = 2;
}

ALethesHut::ALethesHut()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

bool ALethesHut::IsDrawn(const FGalSimWork& Work)
{
	if (Work.Status == EGalSimWorkStatus::Closed || Work.DiameterCm <= 0.0f)
	{
		return false; // closed works and repairs (they have no plot of their own)
	}
	for (const LethesHuts::FHutPiece& Piece : LethesHuts::HutPieces)
	{
		if (Work.TypeLabel == FName(Piece.WorkType))
		{
			return true;
		}
	}
	return false;
}

UStaticMeshComponent* ALethesHut::LayerComponent(int32 Index, const TCHAR* MeshName)
{
	if (Layers.Num() < LethesHuts::PieceCount)
	{
		Layers.SetNum(LethesHuts::PieceCount);
	}
	if (Layers[Index] != nullptr)
	{
		return Layers[Index];
	}
	const FString Path = FString::Printf(TEXT("/Game/Castro/Cabanas/%s.%s"), MeshName, MeshName);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Mesh == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s (tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.13)"), *Path);
		return nullptr;
	}
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, FName(MeshName));
	Component->SetStaticMesh(Mesh);
	Component->SetupAttachment(SceneRoot);
	// WorldDynamic: the ground traces (WorldStatic) never stand anybody on a roof; the navigation mesh
	// still goes round the walls.
	Component->SetCollisionObjectType(ECC_WorldDynamic);
	Component->SetMobility(EComponentMobility::Movable);
	Component->RegisterComponent();
	Layers[Index] = Component;
	return Component;
}

void ALethesHut::SetAdvance(UStaticMeshComponent* Component, float Advance)
{
	// One dynamic instance per slot of the piece, made the first time (MI_<slot> has "Avance", 3.13).
	for (int32 Slot = 0; Slot < Component->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Material = Component->GetMaterial(Slot);
		UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Material);
		if (Dynamic == nullptr && Material != nullptr)
		{
			Dynamic = Component->CreateDynamicMaterialInstance(Slot, Material);
		}
		if (Dynamic != nullptr)
		{
			Dynamic->SetScalarParameterValue(TEXT("Avance"), Advance);
		}
	}
}

void ALethesHut::ShowWork(const FGalSimWork& Work, const FLethesPlaces& Places)
{
	WorkId = Work.Id;
	WorkType = Work.TypeLabel;
	Status = Work.Status;
	const auto TaskProgress = [&Work](const TCHAR* Task) -> float
	{
		if (Task == nullptr)
		{
			return -1.0f;
		}
		const int32 Position = Work.TaskLabels.IndexOfByKey(FName(Task));
		return Position != INDEX_NONE && Work.TaskProgress.IsValidIndex(Position) ? Work.TaskProgress[Position] : -1.0f;
	};

	// The hut stands on its plot with the plot's own small turn and shift (the preview huts of the editor
	// have the same ones, terreno_horneado.py). Door: 0 is "none given" (every work the core opens itself),
	// to the east as in the pieces; otherwise the bearing of order 400, clockwise from the north.
	if (!bPlaced)
	{
		const FLethesPlot* Plot = Places.PlotNear(Work.PositionCm, 100.0);
		FVector2D Centre = Work.PositionCm;
		float Turn = 0.0f;
		if (Plot != nullptr)
		{
			Centre = FVector2D(Plot->PointCm.X, Plot->PointCm.Y) + Plot->ShiftCm;
			Turn = Plot->TurnDeg;
		}
		const float DoorYaw = Work.DoorDegrees != 0.0f ? Work.DoorDegrees - 90.0f : 0.0f;
		const double Fallback = Plot != nullptr ? Plot->PointCm.Z : GetActorLocation().Z;
		const FVector Where(Centre.X, Centre.Y, LethesGround::Z(GetWorld(), Centre.X, Centre.Y, Fallback, this));
		SetActorLocationAndRotation(Where, FRotator(0.0, DoorYaw + Turn, 0.0));
		bPlaced = true;
	}

	const bool bSmall = Work.DiameterCm < LethesHuts::SmallDwellingBelowCm;
	if (ShownAdvance.Num() != LethesHuts::PieceCount)
	{
		ShownAdvance.Init(-1.0f, LethesHuts::PieceCount);
	}
	for (int32 Index = 0; Index < LethesHuts::PieceCount; ++Index)
	{
		const LethesHuts::FHutPiece& Piece = LethesHuts::HutPieces[Index];
		if (Work.TypeLabel != FName(Piece.WorkType) ||
			(Piece.DiameterDm > 0 && (Piece.DiameterDm == 40) != bSmall))
		{
			continue;
		}
		const float Begun = TaskProgress(Piece.Task);
		const float Until = TaskProgress(Piece.UntilTask);
		bool bShow = Begun > 0.0f && !(Until >= 1.0f);
		if (Piece.bRoof && Work.Condition == LethesHuts::ConditionRoofless)
		{
			bShow = false;
		}
		const float Advance = bShow ? (Piece.bAdvance ? Begun : 1.0f) : -1.0f;
		if (FMath::IsNearlyEqual(Advance, ShownAdvance[Index], 0.001f))
		{
			continue;
		}
		ShownAdvance[Index] = Advance;
		UStaticMeshComponent* Component = bShow ? LayerComponent(Index, Piece.Mesh)
		                                        : (Layers.IsValidIndex(Index) ? Layers[Index].Get() : nullptr);
		if (Component == nullptr)
		{
			continue;
		}
		Component->SetVisibility(bShow);
		Component->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (!bShow)
		{
			continue;
		}
		if (Piece.PileTurnDeg != 0.0f)
		{
			// Beside the hut, a metre outside its wall, on the ground there.
			const double Radius = Work.DiameterCm * 0.5 + 150.0;
			const double Turn = FMath::DegreesToRadians(static_cast<double>(Piece.PileTurnDeg));
			const FVector Local(FMath::Cos(Turn) * Radius, FMath::Sin(Turn) * Radius, 0.0);
			const FVector OnGround = GetActorTransform().TransformPosition(Local);
			const double Ground = LethesGround::Z(GetWorld(), OnGround.X, OnGround.Y, GetActorLocation().Z, this);
			Component->SetRelativeLocation(FVector(Local.X, Local.Y, Ground - GetActorLocation().Z));
		}
		else if (Piece.DiameterDm > 0)
		{
			// A dwelling a little wider or narrower than the piece: the plan scales, the height does not.
			const double Scale = Work.DiameterCm / (Piece.DiameterDm * 10.0);
			Component->SetRelativeScale3D(FVector(Scale, Scale, 1.0));
		}
		if (Piece.bAdvance)
		{
			SetAdvance(Component, Advance);
		}
	}
}
