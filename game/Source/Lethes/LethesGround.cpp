// The height of the relief under a point. See LethesGround.h.
#include "LethesGround.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

bool LethesGround::TraceZ(const UWorld* World, double X, double Y, double& OutZ, const AActor* Ignore)
{
	if (World == nullptr)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LethesGround), true, Ignore);
	FHitResult Hit;
	if (World->LineTraceSingleByObjectType(Hit, FVector(X, Y, 100000.0), FVector(X, Y, -10000.0),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	return false;
}

double LethesGround::Z(const UWorld* World, double X, double Y, double Fallback, const AActor* Ignore)
{
	double Ground = Fallback;
	TraceZ(World, X, Y, Ground, Ignore);
	return Ground;
}
