// A hut of the core (U1, criterion 4). See LethesHut.h.
#include "LethesHut.h"

#include "Components/PointLightComponent.h"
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

	// The roof and the daub come in MeshVariants seeds (manifest "variante_de"): the piece itself and
	// <piece>_V1, <piece>_V2. A hut takes one by its work id, so neighbours are not stamped from one mould;
	// a piece with no variants falls back to itself. tools/validar_unreal.py checks the count.
	constexpr int32 MeshVariants = 3;

	// The pieces that have variants (the "variante_de" of the manifest; tools/validar_unreal.py checks the list):
	// only these look for <piece>_V<n>, so that the posts, the door, the hearth and the piles do not try to load
	// a mesh that does not exist each time a hut shows a layer.
	constexpr const TCHAR* VariedPieces[] = {
		TEXT("SM_Vivienda_D4_Barro"),
		TEXT("SM_Vivienda_D4_Cubierta"),
		TEXT("SM_Vivienda_D5_Barro"),
		TEXT("SM_Vivienda_D5_Cubierta"),
	};

	bool HasVariants(const TCHAR* MeshName)
	{
		for (const TCHAR* Name : VariedPieces)
		{
			if (FCString::Strcmp(Name, MeshName) == 0)
			{
				return true;
			}
		}
		return false;
	}

	// The door with no bearing of its own (Iria, 22-12; reconstruction: shelter from the western storms,
	// construccion.md): south-east +-20 deg, or down the slope when the plot falls east to south, never between
	// south-west and north-west. The same rule and numbers as door_yaw of tools/unreal/terreno_horneado.py, so
	// that the preview huts agree. Bearings clockwise from the north; returns the Unreal yaw (0 = +X east).
	double DoorYaw(double TurnDraw, double SlopeEast, double SlopeNorth)
	{
		double Bearing = 135.0 + (TurnDraw * 2.0 - 1.0) * FLethesPlaces::PlotTurnDeg;
		if (FMath::Sqrt(SlopeEast * SlopeEast + SlopeNorth * SlopeNorth) >= 0.03)
		{
			const double Down = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(-SlopeEast, -SlopeNorth)) + 360.0, 360.0);
			if (Down >= 90.0 && Down <= 180.0)
			{
				Bearing = Down;
			}
		}
		if (Bearing >= 225.0 && Bearing <= 315.0)
		{
			Bearing = Bearing < 270.0 ? 225.0 : 315.0;
		}
		return FMath::RoundToDouble((Bearing - 90.0) * 10.0) / 10.0;
	}

	// The core's condition of a dwelling (GALSIM_CONDITION_ROOFLESS).
	constexpr int32 ConditionRoofless = 2;

	// The inside shows with the camera inside or this near the wall, and goes a little farther away (3.32: about 8 m).
	constexpr double InsideNearCm = 800.0;
	constexpr double InsideFarCm = 1000.0;

	// The floor goes up this much at most (the door is 157 cm high); a steeper plot needs the relief dug.
	constexpr double MaxFloorCm = 35.0;

	// How much the embers glow ("brasas", 3.32): about 2 by day and in the evening, 1.6 at night.
	constexpr float EmberGlow[3] = {2.0f, 2.0f, 1.6f};

	bool IsDoor(const FHutPiece& Piece)
	{
		return Piece.DiameterDm > 0 && FCString::Strcmp(Piece.Task, TEXT("puerta")) == 0;
	}

	bool IsHearth(const FHutPiece& Piece)
	{
		return Piece.DiameterDm > 0 && FCString::Strcmp(Piece.Task, TEXT("suelo_hogar")) == 0;
	}
}

float ALethesHut::SunShare = 1.0f;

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
	if (PieceMeshes.Num() < LethesHuts::PieceCount)
	{
		PieceMeshes.SetNum(LethesHuts::PieceCount);
	}
	if (PieceMeshes[Index] != nullptr)
	{
		return PieceMeshes[Index];
	}
	const FString Path = FString::Printf(TEXT("/Game/Castro/Cabanas/%s.%s"), MeshName, MeshName);
	UStaticMesh* Mesh = nullptr;
	const int32 Variant = LethesHuts::HasVariants(MeshName) ? FMath::Abs(WorkId) % LethesHuts::MeshVariants : 0;
	if (Variant > 0)
	{
		const FString Name = FString::Printf(TEXT("%s_V%d"), MeshName, Variant);
		const FString VariantPath = FString::Printf(TEXT("/Game/Castro/Cabanas/%s.%s"), *Name, *Name);
		Mesh = LoadObject<UStaticMesh>(nullptr, *VariantPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		static bool bToldMissingVariant = false;
		if (Mesh == nullptr && !bToldMissingVariant)
		{
			// The piece itself stands in; said once, so that a failed import of the variants is seen (3.25).
			bToldMissingVariant = true;
			UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s; va la pieza de siempre (tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.25)"), *VariantPath);
		}
	}
	if (Mesh == nullptr)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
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
	PieceMeshes[Index] = Component;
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

bool ALethesHut::IsSmall(float InDiameterCm)
{
	return InDiameterCm < LethesHuts::SmallDwellingBelowCm;
}

FTransform ALethesHut::PlotPose(const UWorld* World, const FLethesPlaces& Places, const FVector2D& PositionCm, float DoorDegrees,
	double FallbackZ, const AActor* Ignore)
{
	const FLethesPlot* Plot = Places.PlotNear(PositionCm, 100.0);
	FVector2D Centre = PositionCm;
	double Yaw = 45.0; // south-east, for a work off every plot
	if (Plot != nullptr)
	{
		Centre = FVector2D(Plot->PointCm.X, Plot->PointCm.Y) + Plot->ShiftCm;
		// The slope under the plot from four ground traces at its radius (Y = -north).
		const double Radius = FMath::Max(static_cast<double>(Plot->DiameterCm) * 0.5, 100.0);
		const FVector& P = Plot->PointCm;
		double East = 0.0, West = 0.0, North = 0.0, South = 0.0;
		const bool bSlope = LethesGround::TraceZ(World, P.X + Radius, P.Y, East, Ignore) &&
			LethesGround::TraceZ(World, P.X - Radius, P.Y, West, Ignore) &&
			LethesGround::TraceZ(World, P.X, P.Y - Radius, North, Ignore) &&
			LethesGround::TraceZ(World, P.X, P.Y + Radius, South, Ignore);
		Yaw = bSlope ? LethesHuts::DoorYaw(Plot->TurnDraw, (East - West) / (2.0 * Radius), (North - South) / (2.0 * Radius))
		             : LethesHuts::DoorYaw(Plot->TurnDraw, 0.0, 0.0);
	}
	if (DoorDegrees != 0.0f)
	{
		Yaw = DoorDegrees - 90.0;
	}
	const double Fallback = Plot != nullptr ? Plot->PointCm.Z : FallbackZ;
	const FVector Where(Centre.X, Centre.Y, LethesGround::Z(World, Centre.X, Centre.Y, Fallback, Ignore));
	return FTransform(FRotator(0.0, Yaw, 0.0), Where);
}

void ALethesHut::ShowWork(const FGalSimWork& Work, const FLethesPlaces& Places)
{
	WorkId = Work.Id;
	DiameterCm = Work.DiameterCm;
	WorkType = Work.TypeLabel;
	Status = Work.Status;
	bRoofless = Work.Condition == LethesHuts::ConditionRoofless;
	const auto TaskProgress = [&Work](const TCHAR* Task) -> float
	{
		if (Task == nullptr)
		{
			return -1.0f;
		}
		const int32 Position = Work.TaskLabels.IndexOfByKey(FName(Task));
		return Position != INDEX_NONE && Work.TaskProgress.IsValidIndex(Position) ? Work.TaskProgress[Position] : -1.0f;
	};

	// The hut stands on its plot with the plot's own small shift and door (the preview huts of the editor
	// have the same ones, terreno_horneado.py). Door: 0 is "none given" (every work the core opens itself):
	// LethesHuts::DoorYaw; otherwise the bearing of order 400, clockwise from the north.
	if (!bPlaced || !PlacedCm.Equals(Work.PositionCm, 1.0))
	{
		PlacedCm = Work.PositionCm; // order 404 moves a hut just begun to another plot
		const FTransform Pose = PlotPose(GetWorld(), Places, Work.PositionCm, Work.DoorDegrees, GetActorLocation().Z, this);
		const FVector Where = Pose.GetLocation();
		SetActorLocationAndRotation(Where, Pose.GetRotation());
		// The floor over the highest ground inside the walls (the core's task "allanar el sitio"; the relief is not dug).
		double Top = Where.Z;
		for (const double Share : {0.5, 0.95})
		{
			for (int32 Turn = 0; Turn < 12; ++Turn)
			{
				const double Angle = Turn * UE_DOUBLE_PI / 6.0;
				const double Reach = Work.DiameterCm * 0.5 * Share;
				Top = FMath::Max(Top, LethesGround::Z(GetWorld(), Where.X + FMath::Cos(Angle) * Reach, Where.Y + FMath::Sin(Angle) * Reach, Where.Z, this));
			}
		}
		FloorCm = static_cast<float>(FMath::Min(Top - Where.Z, LethesHuts::MaxFloorCm));
		bPlaced = true;
	}

	const bool bSmall = IsSmall(Work.DiameterCm);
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
		                                        : (PieceMeshes.IsValidIndex(Index) ? PieceMeshes[Index].Get() : nullptr);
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
	ShowOuterPieces();
}

void ALethesHut::AddPiles(TArray<FVector>& Out) const
{
	for (int32 Index = 0; Index < PieceMeshes.Num() && Index < ShownAdvance.Num(); ++Index)
	{
		if (PieceMeshes[Index] != nullptr && ShownAdvance[Index] >= 0.0f && LethesHuts::HutPieces[Index].PileTurnDeg != 0.0f)
		{
			const FBoxSphereBounds Size = PieceMeshes[Index]->Bounds;
			Out.Add(FVector(Size.Origin.X, Size.Origin.Y, FMath::Max(Size.BoxExtent.X, Size.BoxExtent.Y) + 90.0)); // half a cow lying
		}
	}
}

bool ALethesHut::Contains(const FVector& Point) const
{
	const FVector At = GetActorLocation();
	return bPlaced && FVector::Dist2D(Point, At) < DiameterCm * 0.5 && Point.Z > At.Z - 50.0 && Point.Z < At.Z + 350.0;
}

void ALethesHut::ShowOuterPieces()
{
	for (int32 Index = 0; Index < PieceMeshes.Num() && Index < ShownAdvance.Num(); ++Index)
	{
		const LethesHuts::FHutPiece& Piece = LethesHuts::HutPieces[Index];
		const bool bDoor = LethesHuts::IsDoor(Piece);
		if (PieceMeshes[Index] != nullptr && (bDoor || LethesHuts::IsHearth(Piece)))
		{
			PieceMeshes[Index]->SetVisibility(ShownAdvance[Index] >= 0.0f && !(bDoor ? bInsideDoor : bInsideHearth));
		}
	}
}

UStaticMeshComponent* ALethesHut::InsideComponent(int32 Index, const FLethesInsideRow& Row)
{
	if (InsideMeshes[Index] != nullptr || InsideMissing.Contains(Index))
	{
		return InsideMeshes[Index];
	}
	const FString Path = FString::Printf(TEXT("/Game/Castro/%s/%s.%s"), *Row.Folder, *Row.Mesh, *Row.Mesh);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Mesh == nullptr)
	{
		InsideMissing.Add(Index);
		UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s (tools/unreal/cabanas.ps1, docs/tareas-pc.md 3.32)"), *Path);
		return nullptr;
	}
	// The layout is for a hut of 4 or 5 m: the plan scales as that of its walls does, the objects keep their size.
	const double Scale = DiameterCm / (IsSmall(DiameterCm) ? 400.0 : 500.0);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, FName(*FString::Printf(TEXT("Inside%d_%s"), Index, *Row.Mesh)));
	Component->SetStaticMesh(Mesh);
	Component->SetupAttachment(SceneRoot);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetRelativeLocationAndRotation(FVector(Row.PlaceCm.X * Scale, Row.PlaceCm.Y * Scale, Row.PlaceCm.Z + (Row.bDoor || Row.bUnderRoof ? 0.0f : FloorCm)),
		FRotator(0.0, Row.YawDeg, 0.0));
	if (Row.bOfHut)
	{
		Component->SetRelativeScale3D(FVector(Scale, Scale, 1.0));
	}
	// Like the walls, never ground for the traces; and the routes of the people do not change when the camera comes.
	Component->SetCollisionObjectType(ECC_WorldDynamic);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->RegisterComponent();
	InsideMeshes[Index] = Component;
	return Component;
}

void ALethesHut::ShowInsideRow(int32 Index, const FLethesInsideRow& Row, bool bShow)
{
	UStaticMeshComponent* Component = bShow ? InsideComponent(Index, Row) : InsideMeshes[Index].Get();
	if (Component != nullptr)
	{
		Component->SetVisibility(bShow);
		Component->SetCollisionEnabled(bShow && Row.bCollides ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
}

void ALethesHut::ShowInside(ELethesInside State, bool bLivedIn, bool bAsleep, const FVector& Camera, double Seconds)
{
	const FLethesInterior& Table = FLethesInterior::Get();
	if (!Table.IsLoaded() || !bPlaced || ShownAdvance.Num() != LethesHuts::PieceCount || WorkType != FName(TEXT("cabana_perecedera")))
	{
		return;
	}
	const double Distance = FVector::Dist(Camera, GetActorLocation()) - DiameterCm * 0.5;
	bInsideNear = bLivedIn && Distance < (bInsideNear ? LethesHuts::InsideFarCm : LethesHuts::InsideNearCm);

	// The closed door and the lit hearth only take the place of pieces that the core has already given.
	const bool bSmall = IsSmall(DiameterCm);
	bool bHasDoor = false;
	bool bHasHearth = false;
	for (int32 Index = 0; Index < LethesHuts::PieceCount; ++Index)
	{
		bHasDoor = bHasDoor || (ShownAdvance[Index] >= 0.0f && LethesHuts::IsDoor(LethesHuts::HutPieces[Index]));
		bHasHearth = bHasHearth || (ShownAdvance[Index] >= 0.0f && LethesHuts::IsHearth(LethesHuts::HutPieces[Index]));
	}
	const bool bOld = SmokeAge >= 1.0f;
	const int32 Key = static_cast<int32>(State) | (bInsideNear ? 4 : 0) | (bLivedIn ? 8 : 0) | (bRoofless ? 16 : 0) | (bHasDoor ? 32 : 0) |
		(bHasHearth ? 64 : 0) | (bOld ? 128 : 0) | (bAsleep ? 1 << 20 : 0) | (bInsideNear ? FMath::RoundToInt(SmokeAge * 100.0f) << 8 : 0);
	if (Key != InsideKey)
	{
		InsideKey = Key;
		const double Begun = FPlatformTime::Seconds();
		const TArray<FLethesInsideRow>& Rows = Table.Rows(bSmall);
		InsideMeshes.SetNum(Rows.Num());
		const uint8 Bit = static_cast<uint8>(1 << static_cast<int32>(State));
		bInsideDoor = false;
		bInsideHearth = false;
		int32 Count = 0;
		for (int32 Index = 0; Index < Rows.Num(); ++Index)
		{
			const FLethesInsideRow& Row = Rows[Index];
			const bool bShow = bLivedIn && (Row.States & Bit) != 0 && (bInsideNear || Row.bDoor) && (!Row.bOld || bOld) &&
				!(Row.bSleepers && !bAsleep) && !(Row.bEmptyBeds && bAsleep && State == ELethesInside::Night) && !(Row.bUnderRoof && bRoofless) && (!Row.bDoor || bHasDoor) && (!Row.bHearth || bHasHearth);
			ShowInsideRow(Index, Row, bShow);
			const bool bDrawn = bShow && InsideMeshes[Index] != nullptr;
			Count += bDrawn ? 1 : 0;
			bInsideDoor = bInsideDoor || (bDrawn && Row.bDoor);
			bInsideHearth = bInsideHearth || (bDrawn && Row.bHearth);
			if (!bDrawn)
			{
				continue;
			}
			for (int32 Material = 0; Material < InsideMeshes[Index]->GetNumMaterials(); ++Material)
			{
				UMaterialInstanceDynamic* Dynamic = InsideMeshes[Index]->CreateDynamicMaterialInstance(Material);
				if (Dynamic != nullptr)
				{
					Dynamic->SetScalarParameterValue(TEXT("Edad"), SmokeAge);
					Dynamic->SetScalarParameterValue(TEXT("Brillo"), LethesHuts::EmberGlow[static_cast<int32>(State)]);
				}
			}
		}
		ShowOuterPieces();

		// The embers: no other light inside (nunca de relleno).
		const TArray<FLethesInsideLight>& Lamps = Table.Lights(State);
		const int32 Lit = bInsideNear && bInsideHearth ? Lamps.Num() : 0;
		LampLumens.SetNum(Lit);
		for (int32 Index = 0; Index < FMath::Max(Lit, InsideLights.Num()); ++Index)
		{
			if (Index >= InsideLights.Num())
			{
				UPointLightComponent* Made = NewObject<UPointLightComponent>(this, FName(*FString::Printf(TEXT("Ember%d"), Index)));
				Made->SetupAttachment(SceneRoot);
				Made->SetMobility(EComponentMobility::Movable);
				Made->SetIntensityUnits(ELightUnits::Lumens);
				Made->SetUseTemperature(true);
				Made->RegisterComponent();
				InsideLights.Add(Made);
			}
			UPointLightComponent* Lamp = InsideLights[Index];
			Lamp->SetVisibility(Index < Lit);
			if (Index < Lit)
			{
				Lamp->SetRelativeLocation(Lamps[Index].PlaceCm + FVector(0.0, 0.0, FloorCm));
				Lamp->SetTemperature(Lamps[Index].Kelvin);
				Lamp->SetSourceRadius(Lamps[Index].SourceRadiusCm);
				Lamp->SetAttenuationRadius(Lamps[Index].ReachCm);
				Lamp->SetCastShadows(Lamps[Index].bShadows);
				LampLumens[Index] = Lamps[Index].Lumens;
			}
		}
		if (bInsideNear)
		{
			UE_LOG(LogTemp, Log, TEXT("Lethes: interior de la obra %d (%s, %s): %d piezas, %d luces, suelo +%.0f cm, %.1f ms"), WorkId,
				bSmall ? TEXT("D4") : TEXT("D5"), FLethesInterior::NameOf(State), Count, Lit, FloorCm, (FPlatformTime::Seconds() - Begun) * 1000.0);
		}
	}
	const float Share = State == ELethesInside::Day ? SunShare : 1.0f;
	for (int32 Index = 0; Index < LampLumens.Num(); ++Index)
	{
		InsideLights[Index]->SetIntensity(LampLumens[Index] * Share * FLethesInterior::Flicker(State, Seconds, Index + WorkId * 3));
	}
}
