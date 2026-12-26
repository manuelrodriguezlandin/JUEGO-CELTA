// The height of the relief under a point. See LethesGround.h.
#include "LethesGround.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool LethesGround::TraceZ(const UWorld* World, double X, double Y, double& OutZ, const AActor* Ignore)
{
	if (World == nullptr)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesGround), true, Ignore);
	// Every hit from above: an actor hidden in the game (the preview huts that terreno_nivel.py leaves for the editor)
	// still stops a trace, and people ended up standing on roofs that nobody sees.
	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, FVector(X, Y, 100000.0), FVector(X, Y, -10000.0),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	for (const FHitResult& Hit : Hits)
	{
		const AActor* Actor = Hit.GetActor();
		const UPrimitiveComponent* Piece = Hit.GetComponent();
		if ((Actor == nullptr || !Actor->IsHidden()) && (Piece == nullptr || !Piece->bHiddenInGame))
		{
			OutZ = Hit.ImpactPoint.Z;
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
