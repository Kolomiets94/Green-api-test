#include "WorkshopEconomyComponent.h"
#include "WorkshopSaveGame.h"
#include "Kismet/GameplayStatics.h"

const TCHAR* UWorkshopEconomyComponent::SaveSlotName = TEXT("WorkshopTycoon_Save01");

UWorkshopEconomyComponent::UWorkshopEconomyComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    StartingBalance = 100;
    Balance = 0;
    bHasActiveJob = false;
    bRepairItemCompleted = false;
    ActiveJobItemId = NAME_None;
    CompletedRepairItemIds.Reset();
    ActiveJobReward = 0;
    RepairStep = 0;
    RemovedFastenerMask = 0;
    SelectedRepairTool = EWorkshopRepairTool::InspectionLight;
    ToolQualityLevel = 0;
    WorkshopExpansionLevel = 0;
    bSaveLoadBlocked = false;
}

void UWorkshopEconomyComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!LoadProgress() && !bSaveLoadBlocked)
    {
        Balance = StartingBalance;
        bHasActiveJob = false;
        bRepairItemCompleted = false;
        ActiveJobItemId = NAME_None;
        CompletedRepairItemIds.Reset();
        ActiveJobTitle = FText::GetEmpty();
        ActiveJobReward = 0;
        RepairStep = 0;
        RemovedFastenerMask = 0;
        SelectedRepairTool = EWorkshopRepairTool::InspectionLight;
        ToolQualityLevel = 0;
        WorkshopExpansionLevel = 0;
        SaveProgress();
    }
}

void UWorkshopEconomyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    SaveProgress();
    Super::EndPlay(EndPlayReason);
}

bool UWorkshopEconomyComponent::SaveProgress()
{
    // Never overwrite an existing save that could not be safely loaded.
    if (bSaveLoadBlocked)
    {
        return false;
    }

    // Do not silently drop a malformed live order while saving unrelated progression.
    if (bHasActiveJob && (ActiveJobItemId.IsNone() || ActiveJobTitle.IsEmpty() ||
        ActiveJobReward < 0 || CompletedRepairItemIds.Contains(ActiveJobItemId) ||
        RepairStep < 0 || RepairStep > 2 || RemovedFastenerMask < 0 ||
        (RemovedFastenerMask & ~0x0F) != 0 || (RepairStep != 1 && RemovedFastenerMask != 0)))
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot save workshop progress: the active order is inconsistent. Existing save data was not modified."));
        return false;
    }

    UWorkshopSaveGame* SaveObject = Cast<UWorkshopSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UWorkshopSaveGame::StaticClass()));
    if (!SaveObject)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot save workshop progress: failed to create the save-game object."));
        return false;
    }

    // Serialize only normalized progression values after validating the active order.
    const bool bPersistActiveJob = bHasActiveJob;
    SaveObject->SaveVersion = CurrentSaveVersion;
    SaveObject->Balance = FMath::Max(0, Balance);
    SaveObject->bHasActiveJob = bPersistActiveJob;
    SaveObject->bRepairItemCompleted = false; // New saves persist completion by item ID.
    SaveObject->ActiveJobItemId = bPersistActiveJob ? ActiveJobItemId : NAME_None;
    SaveObject->CompletedRepairItemIds.Reset();
    TSet<FName> UniqueCompletedItemIds;
    for (const FName& CompletedItemId : CompletedRepairItemIds)
    {
        if (!CompletedItemId.IsNone() && !UniqueCompletedItemIds.Contains(CompletedItemId))
        {
            UniqueCompletedItemIds.Add(CompletedItemId);
            SaveObject->CompletedRepairItemIds.Add(CompletedItemId);
        }
    }
    SaveObject->ActiveJobTitle = bPersistActiveJob ? ActiveJobTitle : FText::GetEmpty();
    SaveObject->ActiveJobReward = bPersistActiveJob ? FMath::Max(0, ActiveJobReward) : 0;
    SaveObject->RepairStep = bPersistActiveJob ? FMath::Clamp(RepairStep, 0, 2) : 0;
    SaveObject->RemovedFastenerMask = (bPersistActiveJob && SaveObject->RepairStep == 1) ? (RemovedFastenerMask & 0x0F) : 0;
    SaveObject->ToolQualityLevel = FMath::Clamp(ToolQualityLevel, 0, 3);
    SaveObject->WorkshopExpansionLevel = FMath::Clamp(WorkshopExpansionLevel, 0, 3);

    if (!UGameplayStatics::SaveGameToSlot(SaveObject, SaveSlotName, SaveUserIndex))
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to write workshop progress to save slot '%s'."), SaveSlotName);
        return false;
    }

    return true;
}

bool UWorkshopEconomyComponent::LoadProgress()
{
    if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex))
    {
        return false;
    }

    USaveGame* LoadedObject = UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveUserIndex);
    if (!LoadedObject)
    {
        bSaveLoadBlocked = true;
        UE_LOG(LogTemp, Error, TEXT("Workshop save exists but could not be loaded. Preserving the existing save without writing starter progress."));
        return false;
    }

    const UWorkshopSaveGame* SaveObject = Cast<UWorkshopSaveGame>(LoadedObject);
    if (!SaveObject)
    {
        bSaveLoadBlocked = true;
        UE_LOG(LogTemp, Error, TEXT("Workshop save has an unexpected save-game class. Preserving the existing save without overwriting it."));
        return false;
    }

    if (SaveObject->SaveVersion < 0 || SaveObject->SaveVersion > CurrentSaveVersion)
    {
        bSaveLoadBlocked = true;
        UE_LOG(LogTemp, Error, TEXT("Workshop save version %d is invalid or newer than supported version %d. Preserving the existing save without overwriting it."), SaveObject->SaveVersion, CurrentSaveVersion);
        return false;
    }

    Balance = FMath::Max(0, SaveObject->Balance);
    // Ignore incomplete active-job records rather than restoring an order with no title.
    bHasActiveJob = SaveObject->bHasActiveJob && !SaveObject->ActiveJobTitle.IsEmpty();
    // The legacy completion flag is meaningful only in version-0 single-target saves.
    bRepairItemCompleted = SaveObject->SaveVersion == 0 && SaveObject->bRepairItemCompleted;
    ActiveJobItemId = bHasActiveJob ? SaveObject->ActiveJobItemId : NAME_None;
    // Normalize persisted IDs so corrupt or older saves cannot create empty or duplicate targets.
    CompletedRepairItemIds.Reset();
    TSet<FName> UniqueCompletedItemIds;
    for (const FName& CompletedItemId : SaveObject->CompletedRepairItemIds)
    {
        if (!CompletedItemId.IsNone() && !UniqueCompletedItemIds.Contains(CompletedItemId))
        {
            UniqueCompletedItemIds.Add(CompletedItemId);
            CompletedRepairItemIds.Add(CompletedItemId);
        }
    }
    if (bHasActiveJob && ActiveJobItemId.IsNone())
    {
        if (SaveObject->SaveVersion == 0)
        {
            // Legacy single-target saves did not persist an item ID.
            ActiveJobItemId = FName(TEXT("Toolbox"));
        }
        else
        {
            // A current-format active order without an item ID is malformed, not legacy data.
            UE_LOG(LogTemp, Warning, TEXT("Discarding current-format workshop order with a missing repair item ID."));
            bHasActiveJob = false;
            ActiveJobItemId = NAME_None;
        }
    }
    if (bRepairItemCompleted && !CompletedRepairItemIds.Contains(FName(TEXT("Toolbox"))))
    {
        // Migrate old single-item saves to the stable Toolbox item ID.
        CompletedRepairItemIds.Add(FName(TEXT("Toolbox")));
    }
    if (bHasActiveJob && CompletedRepairItemIds.Contains(ActiveJobItemId))
    {
        // A completed target cannot also have an active repair order.
        bHasActiveJob = false;
        ActiveJobItemId = NAME_None;
    }
    if (bHasActiveJob && SaveObject->SaveVersion > 0 &&
        (SaveObject->RepairStep < 0 || SaveObject->RepairStep > 2))
    {
        // Current-format stages outside 0-2 are corrupt; clamping them could skip repair steps.
        UE_LOG(LogTemp, Warning, TEXT("Discarding current-format workshop order with an invalid repair stage."));
        bHasActiveJob = false;
        ActiveJobItemId = NAME_None;
    }
    if (bHasActiveJob && SaveObject->SaveVersion > 0 && SaveObject->ActiveJobReward < 0)
    {
        // Negative rewards are invalid in current-format saves; do not silently turn them into zero-value orders.
        UE_LOG(LogTemp, Warning, TEXT("Discarding current-format workshop order with a negative reward."));
        bHasActiveJob = false;
        ActiveJobItemId = NAME_None;
    }
    ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle : FText::GetEmpty();
    ActiveJobReward = bHasActiveJob ? FMath::Max(0, SaveObject->ActiveJobReward) : 0;
    // Stage 3 is transient during completion and must never be restored as an active job.
    RepairStep = bHasActiveJob ? FMath::Clamp(SaveObject->RepairStep, 0, 2) : 0;
    RemovedFastenerMask = 0;
    if (bHasActiveJob && RepairStep == 1)
    {
        const int32 SavedFastenerMask = SaveObject->RemovedFastenerMask;
        if (SavedFastenerMask < 0 || (SavedFastenerMask & ~0x0F) != 0)
        {
            // Never let a corrupt negative mask become 0x0F through bit masking.
            UE_LOG(LogTemp, Warning, TEXT("Discarding invalid saved fastener mask; all fasteners must be checked again."));
        }
        else
        {
            RemovedFastenerMask = SavedFastenerMask;
        }
    }
    SelectedRepairTool = EWorkshopRepairTool::InspectionLight;
    ToolQualityLevel = FMath::Clamp(SaveObject->ToolQualityLevel, 0, 3);
    WorkshopExpansionLevel = FMath::Clamp(SaveObject->WorkshopExpansionLevel, 0, 3);
    return true;
}

bool UWorkshopEconomyComponent::AcceptJob(const FText& JobTitle, int32 Reward)
{
    return AcceptRepairJob(FName(TEXT("Toolbox")), JobTitle, Reward);
}

bool UWorkshopEconomyComponent::AcceptRepairJob(FName RepairItemId, const FText& JobTitle, int32 Reward)
{
    if (bHasActiveJob || RepairItemId.IsNone() || CompletedRepairItemIds.Contains(RepairItemId) || JobTitle.IsEmpty() || Reward < 0)
    {
        return false;
    }

    const FText PreviousTitle = ActiveJobTitle;
    const int32 PreviousReward = ActiveJobReward;
    const int32 PreviousStep = RepairStep;
    const int32 PreviousMask = RemovedFastenerMask;
    const EWorkshopRepairTool PreviousTool = SelectedRepairTool;
    const bool bPreviousActiveJob = bHasActiveJob;
    const bool bPreviousRepairCompleted = bRepairItemCompleted;
    const FName PreviousItemId = ActiveJobItemId;

    ActiveJobItemId = RepairItemId;
    ActiveJobTitle = JobTitle;
    ActiveJobReward = Reward;
    RepairStep = 0;
    RemovedFastenerMask = 0;
    SelectedRepairTool = EWorkshopRepairTool::InspectionLight;
    bHasActiveJob = true;
    bRepairItemCompleted = false;
    if (!SaveProgress())
    {
        ActiveJobTitle = PreviousTitle;
        ActiveJobReward = PreviousReward;
        RepairStep = PreviousStep;
        RemovedFastenerMask = PreviousMask;
        SelectedRepairTool = PreviousTool;
        bHasActiveJob = bPreviousActiveJob;
        bRepairItemCompleted = bPreviousRepairCompleted;
        ActiveJobItemId = PreviousItemId;
        return false;
    }
    return true;
}

bool UWorkshopEconomyComponent::HasActiveJobForItem(FName RepairItemId) const
{
    return bHasActiveJob && !RepairItemId.IsNone() && ActiveJobItemId == RepairItemId;
}

bool UWorkshopEconomyComponent::StartNextOrderCycle()
{
    if (bSaveLoadBlocked || bHasActiveJob || CompletedRepairItemIds.IsEmpty())
    {
        return false;
    }

    const TArray<FName> PreviousCompletedItems = CompletedRepairItemIds;
    const bool bPreviousLegacyCompleted = bRepairItemCompleted;
    CompletedRepairItemIds.Reset();
    bRepairItemCompleted = false;

    if (!SaveProgress())
    {
        CompletedRepairItemIds = PreviousCompletedItems;
        bRepairItemCompleted = bPreviousLegacyCompleted;
        UE_LOG(LogTemp, Warning, TEXT("Could not start the next workshop order cycle because progress could not be saved."));
        return false;
    }

    return true;
}

bool UWorkshopEconomyComponent::MarkFastenerRemoved(int32 FastenerIndex)
{
    if (!bHasActiveJob || RepairStep != 1 || RemovedFastenerMask < 0 ||
        (RemovedFastenerMask & ~0x0F) != 0 || FastenerIndex < 0 || FastenerIndex >= 4)
    {
        UE_LOG(LogTemp, Warning, TEXT("Refusing fastener update because the repair state or fastener mask is invalid."));
        return false;
    }
    const int32 Bit = 1 << FastenerIndex;
    if ((RemovedFastenerMask & Bit) != 0)
    {
        return false;
    }
    const int32 PreviousMask = RemovedFastenerMask;
    RemovedFastenerMask |= Bit;
    if (!SaveProgress())
    {
        RemovedFastenerMask = PreviousMask;
        return false;
    }
    return true;
}

bool UWorkshopEconomyComponent::SelectRepairTool(EWorkshopRepairTool Tool)
{
    switch (Tool)
    {
    case EWorkshopRepairTool::InspectionLight:
    case EWorkshopRepairTool::SocketWrench:
    case EWorkshopRepairTool::Multimeter:
        SelectedRepairTool = Tool;
        return true;
    default:
        return false;
    }
}

EWorkshopRepairTool UWorkshopEconomyComponent::GetRequiredRepairTool() const
{
    switch (RepairStep)
    {
    case 0: return EWorkshopRepairTool::InspectionLight;
    case 1: return EWorkshopRepairTool::SocketWrench;
    case 2: return EWorkshopRepairTool::Multimeter;
    default: return EWorkshopRepairTool::InspectionLight;
    }
}

FText UWorkshopEconomyComponent::GetNextRepairStepDescription() const
{
    static const FText Steps[] = {
        NSLOCTEXT("WorkshopRepair", "Inspect", "1/3  Inspect the damaged item"),
        NSLOCTEXT("WorkshopRepair", "Replace", "2/3  Remove fasteners and replace the faulty component"),
        NSLOCTEXT("WorkshopRepair", "Test", "3/3  Test the repaired item")
    };
    if (!bHasActiveJob)
    {
        return NSLOCTEXT("WorkshopRepair", "NoOrder", "Accept an order before starting repairs");
    }
    return Steps[FMath::Clamp(RepairStep, 0, 2)];
}

bool UWorkshopEconomyComponent::PerformRepairStep(FText& StepDescription, bool& bJobCompleted, int32& EarnedAmount)
{
    bJobCompleted = false;
    EarnedAmount = 0;
    if (!bHasActiveJob || RepairStep < 0 || RepairStep > 2)
    {
        StepDescription = GetNextRepairStepDescription();
        UE_LOG(LogTemp, Warning, TEXT("Refusing repair progression because the active repair stage is invalid."));
        return false;
    }

    // The fastener mask is meaningful only during the replacement stage.
    // Reject corrupt masks rather than carrying stale bolt state into a later stage.
    if (RemovedFastenerMask < 0 || (RemovedFastenerMask & ~0x0F) != 0 ||
        (RepairStep != 1 && RemovedFastenerMask != 0))
    {
        StepDescription = NSLOCTEXT("WorkshopRepair", "InvalidFastenerState", "Repair progress is inconsistent. The order cannot advance.");
        UE_LOG(LogTemp, Warning, TEXT("Refusing repair progression because the fastener mask is invalid for the current stage."));
        return false;
    }

    if (RepairStep == 1 && RemovedFastenerMask != 0x0F)
    {
        StepDescription = NSLOCTEXT("WorkshopRepair", "RemoveAllFasteners", "Remove all four fasteners before replacing the part.");
        return false;
    }

    if (SelectedRepairTool != GetRequiredRepairTool())
    {
        const UEnum* ToolEnum = StaticEnum<EWorkshopRepairTool>();
        const FText RequiredToolName = ToolEnum
            ? ToolEnum->GetDisplayNameTextByValue(static_cast<int64>(GetRequiredRepairTool()))
            : FText::FromString(TEXT("the correct tool"));
        StepDescription = FText::Format(
            NSLOCTEXT("WorkshopRepair", "WrongTool", "Wrong tool. Select {0} for this stage."),
            RequiredToolName);
        return false;
    }

    const int32 PreviousStep = RepairStep;
    const int32 PreviousMask = RemovedFastenerMask;
    StepDescription = GetNextRepairStepDescription();
    ++RepairStep;
    if (RepairStep != 1)
    {
        RemovedFastenerMask = 0;
    }

    if (RepairStep == 3)
    {
        FText CompletedJob;
        if (!CompleteActiveJob(CompletedJob, EarnedAmount))
        {
            RepairStep = PreviousStep;
            RemovedFastenerMask = PreviousMask;
            EarnedAmount = 0;
            StepDescription = NSLOCTEXT("WorkshopRepair", "CompletionFailed", "Could not complete the order. Check the balance limit or save availability.");
            return false;
        }
        bJobCompleted = true;
        StepDescription = FText::Format(
            NSLOCTEXT("WorkshopRepair", "RepairComplete", "{0} — repair complete!"),
            CompletedJob);
    }
    else if (!SaveProgress())
    {
        RepairStep = PreviousStep;
        RemovedFastenerMask = PreviousMask;
        StepDescription = NSLOCTEXT("WorkshopRepair", "SaveFailed", "Could not save progress. Please try again.");
        return false;
    }
    return true;
}

bool UWorkshopEconomyComponent::CompleteActiveJob(FText& CompletedJob, int32& EarnedAmount)
{
    // Always initialize output parameters, including every rejected-call path.
    CompletedJob = FText::GetEmpty();
    EarnedAmount = 0;

    // Refuse to pay out malformed or already-completed orders, even if runtime state is corrupted.
    if (!bHasActiveJob || RepairStep != 3 || ActiveJobItemId.IsNone() || ActiveJobTitle.IsEmpty() ||
        ActiveJobReward < 0 || Balance < 0 || CompletedRepairItemIds.Contains(ActiveJobItemId))
    {
        UE_LOG(LogTemp, Warning, TEXT("Refusing to complete an invalid or already-completed workshop order."));
        return false;
    }

    const int32 PreviousBalance = Balance;
    const bool bPreviousActiveJob = bHasActiveJob;
    const bool bPreviousRepairCompleted = bRepairItemCompleted;
    const FName PreviousItemId = ActiveJobItemId;
    const TArray<FName> PreviousCompletedItems = CompletedRepairItemIds;
    const FText PreviousTitle = ActiveJobTitle;
    const int32 PreviousReward = ActiveJobReward;
    const int32 PreviousStep = RepairStep;
    const int32 PreviousMask = RemovedFastenerMask;
    const EWorkshopRepairTool PreviousTool = SelectedRepairTool;

    // Use 64-bit intermediates and reject payouts that exceed the supported balance.
    const int64 QualityPercent = 100 + (15 * FMath::Clamp(ToolQualityLevel, 0, 3));
    const int64 RewardWithQuality = (static_cast<int64>(ActiveJobReward) * QualityPercent + 50) / 100;
    const int64 ExpansionBonus = 10LL * FMath::Clamp(WorkshopExpansionLevel, 0, 3);
    const int64 TotalReward = RewardWithQuality + ExpansionBonus;
    if (TotalReward > static_cast<int64>(MAX_int32) - static_cast<int64>(Balance))
    {
        EarnedAmount = 0;
        CompletedJob = FText::GetEmpty();
        return false;
    }

    EarnedAmount = static_cast<int32>(TotalReward);
    CompletedJob = ActiveJobTitle;
    Balance += EarnedAmount;

    bHasActiveJob = false;
    bRepairItemCompleted = true;
    if (!ActiveJobItemId.IsNone() && !CompletedRepairItemIds.Contains(ActiveJobItemId))
    {
        CompletedRepairItemIds.Add(ActiveJobItemId);
    }
    ActiveJobItemId = NAME_None;
    ActiveJobTitle = FText::GetEmpty();
    ActiveJobReward = 0;
    RepairStep = 0;
    RemovedFastenerMask = 0;
    SelectedRepairTool = EWorkshopRepairTool::InspectionLight;
    if (!SaveProgress())
    {
        Balance = PreviousBalance;
        bHasActiveJob = bPreviousActiveJob;
        bRepairItemCompleted = bPreviousRepairCompleted;
        ActiveJobItemId = PreviousItemId;
        CompletedRepairItemIds = PreviousCompletedItems;
        ActiveJobTitle = PreviousTitle;
        ActiveJobReward = PreviousReward;
        RepairStep = PreviousStep;
        RemovedFastenerMask = PreviousMask;
        SelectedRepairTool = PreviousTool;
        EarnedAmount = 0;
        CompletedJob = FText::GetEmpty();
        return false;
    }
    return true;
}

bool UWorkshopEconomyComponent::PurchaseUpgrade(EWorkshopUpgradeType UpgradeType, int32 Cost)
{
    if (Cost <= 0 || Balance < Cost)
    {
        return false;
    }

    int32* Level = nullptr;
    switch (UpgradeType)
    {
    case EWorkshopUpgradeType::ToolQuality:
        Level = &ToolQualityLevel;
        break;
    case EWorkshopUpgradeType::WorkshopExpansion:
        Level = &WorkshopExpansionLevel;
        break;
    default:
        return false;
    }

    if (*Level < 0 || *Level >= 3)
    {
        UE_LOG(LogTemp, Warning, TEXT("Refusing upgrade purchase because the current upgrade level is invalid or already maxed."));
        return false;
    }

    const int32 PreviousBalance = Balance;
    const int32 PreviousLevel = *Level;
    Balance -= Cost;
    ++(*Level);
    if (!SaveProgress())
    {
        Balance = PreviousBalance;
        *Level = PreviousLevel;
        return false;
    }
    return true;
}

int32 UWorkshopEconomyComponent::GetUpgradeLevel(EWorkshopUpgradeType UpgradeType) const
{
    switch (UpgradeType)
    {
    case EWorkshopUpgradeType::ToolQuality:
        return ToolQualityLevel;
    case EWorkshopUpgradeType::WorkshopExpansion:
        return WorkshopExpansionLevel;
    default:
        return 0;
    }
}
