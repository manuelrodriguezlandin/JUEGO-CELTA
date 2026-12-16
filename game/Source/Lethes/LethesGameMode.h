// Game mode of the first scene (ADR 0045): any level that is played spawns the
// test actor at the origin if the level has none, so that the first session
// only needs File > New Level > Basic and Play.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "LethesGameMode.generated.h"

UCLASS()
class LETHES_API ALethesGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
};
