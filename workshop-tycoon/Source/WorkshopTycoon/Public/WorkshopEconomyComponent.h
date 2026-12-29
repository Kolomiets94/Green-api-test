#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WorkshopEconomyComponent.generated.h"

UENUM(BlueprintType)
enum class EWorkshopUpgradeType : uint8
{
    ToolQuality UMETA(DisplayName = "Precision Tool Kit"),
    WorkshopExpansion UMETA(DisplayName = "Workshop Expansion")
};

UENUM(BlueprintType)
enum class EWorkshopRepairTool : uint8
{
    InspectionLight UMETA(DisplayName = "Inspection Light"),
    SocketWrench UMETA(DisplayName = "Socket Wrench"),
    Multimeter UMETA(DisplayName = "Multimeter")
};

/** Owns prototype cash, one active job, repair tool selection, upgrades, and save data. */
UCLASS(ClassGroup=(Workshop), meta=(BlueprintSpawnableComponent))
class WORKSHOPTYCOON_API UWorkshopEconomyComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWorkshopEconomyComponent();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Economy")
    bool AcceptJob(const FText& JobTitle, int32 Reward);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Jobs")
    bool AcceptRepairJob(FName RepairItemId, const FText& JobTitle, int32 Reward);

    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    bool HasActiveJobForItem(FName RepairItemId) const;

    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    FName GetActiveJobItemId() const { return ActiveJobItemId; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    bool IsRepairItemIdCompleted(FName RepairItemId) const { return CompletedRepairItemIds.Contains(RepairItemId); }

    /** Clears the completed target list so the configured order board can start another cycle. */
    UFUNCTION(BlueprintCallable, Category = "Workshop|Jobs")
    bool StartNextOrderCycle();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Repair")
    bool SelectRepairTool(EWorkshopRepairTool Tool);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Repair")
    bool PerformRepairStep(FText& StepDescription, bool& bJobCompleted, int32& EarnedAmount);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Repair")
    bool MarkFastenerRemoved(int32 FastenerIndex);

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    int32 GetRemovedFastenerMask() const { return RemovedFastenerMask; }

    UFUNCTION(BlueprintCallable, Category = "Workshop|Economy")
    bool CompleteActiveJob(FText& CompletedJob, int32& EarnedAmount);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Economy")
    bool PurchaseUpgrade(EWorkshopUpgradeType UpgradeType, int32 Cost);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Save")
    bool SaveProgress();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Save")
    bool LoadProgress();

    UFUNCTION(BlueprintPure, Category = "Workshop|Economy")
    int32 GetBalance() const { return Balance; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    bool HasActiveJob() const { return bHasActiveJob; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    bool IsRepairItemCompleted() const { return bRepairItemCompleted; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    FText GetActiveJobTitle() const { return ActiveJobTitle; }
    UFUNCTION(BlueprintPure, Category = "Workshop|Jobs")
    int32 GetActiveJobReward() const { return ActiveJobReward; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    int32 GetRepairStep() const { return RepairStep; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    int32 GetRequiredRepairSteps() const { return 3; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    FText GetNextRepairStepDescription() const;

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    EWorkshopRepairTool GetRequiredRepairTool() const;

    UFUNCTION(BlueprintPure, Category = "Workshop|Repair")
    EWorkshopRepairTool GetSelectedRepairTool() const { return SelectedRepairTool; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Upgrades")
    int32 GetUpgradeLevel(EWorkshopUpgradeType UpgradeType) const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Economy", meta=(ClampMin="0"))
    int32 StartingBalance;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Economy")
    int32 Balance;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    bool bHasActiveJob;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    bool bRepairItemCompleted; // Legacy save migration flag.

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    FName ActiveJobItemId;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    TArray<FName> CompletedRepairItemIds;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    FText ActiveJobTitle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    int32 ActiveJobReward;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    int32 RepairStep;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    int32 RemovedFastenerMask;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    EWorkshopRepairTool SelectedRepairTool;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Upgrades")
    int32 ToolQualityLevel;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Upgrades")
    int32 WorkshopExpansionLevel;

private:
    /** Blocks writes when an existing save cannot be safely loaded or interpreted. */
    bool bSaveLoadBlocked = false;
    static constexpr int32 CurrentSaveVersion = 1;
    static const TCHAR* SaveSlotName;
    static constexpr int32 SaveUserIndex = 0;
};
