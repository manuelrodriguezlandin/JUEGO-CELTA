// The height of the relief under a point. See LethesGround.h.
#include "LethesGround.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool LethesGround::TraceZ(const UWorld* World, double X, double Y, double& OutZ, const AActor* Ignore)
{
	FVector Hit;
	const bool bHit = Trace(World, FVector(X, Y, 100000.0), FVector(X, Y, -10000.0), Hit, Ignore);
	OutZ = bHit ? Hit.Z : OutZ;
	return bHit;
}

bool LethesGround::Trace(const UWorld* World, const FVector& From, const FVector& To, FVector& Out, const AActor* Ignore)
{
	if (World == nullptr)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesGround), true, Ignore);
	// Every hit on the way: an actor hidden in the game (the preview huts that terreno_nivel.py leaves for the editor)
	// still stops a trace, and people ended up standing on roofs that nobody sees.
	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, From, To,
		FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	for (const FHitResult& Hit : Hits)
	{
		const AActor* Actor = Hit.GetActor();
		const UPrimitiveComponent* Piece = Hit.GetComponent();
		// Nor the roofs of Alto do Castro, which are pieces of the level.
		const UStaticMeshComponent* Shape = Cast<UStaticMeshComponent>(Piece);
		const bool bHouse = Shape != nullptr && Shape->GetStaticMesh() != nullptr && Shape->GetStaticMesh()->GetName().StartsWith(OldHousePrefix);
		if ((Actor == nullptr || !Actor->IsHidden()) && (Piece == nullptr || !Piece->bHiddenInGame) && !bHouse)
		{
			Out = Hit.ImpactPoint;
			return true;
		}
	}
	return false;
}

double LethesGround::Z(const UWorld* World, double X, double Y, double Fallback, const AActor* Ignore)
{
	double Ground = Fallback;
	TraceZ(World, X, Y, Ground, Ignore);
	return Ground;
}
