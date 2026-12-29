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
    /** Increment when the persisted save layout or interpretation changes. */
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 SaveVersion = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 Balance = 100;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    bool bHasActiveJob = false;

    /** Legacy completion flag migrated to the default Toolbox item on load. */
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    bool bRepairItemCompleted = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    FName ActiveJobItemId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    TArray<FName> CompletedRepairItemIds;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    FText ActiveJobTitle;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 ActiveJobReward = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 RepairStep = 0;

    /** Bit 0-3 persist the four individually removed fasteners for the active job. */
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 RemovedFastenerMask = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 ToolQualityLevel = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Workshop|Save")
    int32 WorkshopExpansionLevel = 0;
};
