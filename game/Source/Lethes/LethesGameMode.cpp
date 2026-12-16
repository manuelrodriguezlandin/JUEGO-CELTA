// Game mode of the first scene (ADR 0045). See LethesGameMode.h.
#include "LethesGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"

#include "GalSimTestActor.h"

void ALethesGameMode::StartPlay()
{
	UWorld* World = GetWorld();
	if (World != nullptr)
	{
		TActorIterator<AGalSimTestActor> Existing(World);
		if (!Existing)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			World->SpawnActor<AGalSimTestActor>(AGalSimTestActor::StaticClass(), FTransform::Identity, Parameters);
		}
	}
	Super::StartPlay();
}
