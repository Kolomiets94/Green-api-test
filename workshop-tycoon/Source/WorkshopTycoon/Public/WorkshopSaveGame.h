#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WorkshopSaveGame.generated.h"

/** Persistent player progression for Workshop Tycoon. */
UCLASS()
class WORKSHOPTYCOON_API UWorkshopSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 Balance = 100;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    bool bHasActiveJob = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    FText ActiveJobTitle;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 ActiveJobReward = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 RepairStep = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 ToolQualityLevel = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 WorkshopExpansionLevel = 0;
};
