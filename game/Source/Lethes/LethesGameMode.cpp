// Game mode of the first scene (ADR 0045). See LethesGameMode.h.
#include "LethesGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"

#include "GalSimTestActor.h"
#include "LethesCameraPawn.h"
#include "LethesHud.h"
#include "LethesScene.h"

ALethesGameMode::ALethesGameMode()
{
	DefaultPawnClass = ALethesCameraPawn::StaticClass();
	HUDClass = ALethesHud::StaticClass(); // the interface of the gestor and of Una vida (U2-U3)
}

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
		TActorIterator<ALethesScene> Scene(World);
		if (!Scene)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			World->SpawnActor<ALethesScene>(ALethesScene::StaticClass(), FTransform::Identity, Parameters);
		}
	}
	Super::StartPlay();
}
