// Game mode of the first scene (ADR 0045): any level that is played spawns the
// test actor at the origin and the scene of the castro (ALethesScene) if the
// level has none, so that a level needs nothing placed by hand. The player is
// the camera of the gestor (ALethesCameraPawn, demo-unreal.md 5.3) and the interface is ALethesHud.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "LethesGameMode.generated.h"

UCLASS()
class LETHES_API ALethesGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALethesGameMode();
	virtual void StartPlay() override;
};
