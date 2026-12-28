#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WorkshopGameMode.generated.h"

/** Default game mode for the first playable Workshop Tycoon project shell. */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AWorkshopGameMode();
};
