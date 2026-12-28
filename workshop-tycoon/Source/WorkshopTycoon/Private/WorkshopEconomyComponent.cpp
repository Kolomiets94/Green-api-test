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
    ActiveJobReward = 0;
    ToolQualityLevel = 0;
    WorkshopExpansionLevel = 0;
}

void UWorkshopEconomyComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!LoadProgress())
    {
        Balance = StartingBalance;
        bHasActiveJob = false;
        ActiveJobTitle = FText::GetEmpty();
        ActiveJobReward = 0;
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
    UWorkshopSaveGame* SaveObject = Cast<UWorkshopSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UWorkshopSaveGame::StaticClass()));
    if (!SaveObject)
    {
        return false;
    }

    SaveObject->Balance = Balance;
    SaveObject->bHasActiveJob = bHasActiveJob;
    SaveObject->ActiveJobTitle = ActiveJobTitle;
    SaveObject->ActiveJobReward = ActiveJobReward;
    SaveObject->ToolQualityLevel = ToolQualityLevel;
    SaveObject->WorkshopExpansionLevel = WorkshopExpansionLevel;

    return UGameplayStatics::SaveGameToSlot(SaveObject, SaveSlotName, SaveUserIndex);
}

bool UWorkshopEconomyComponent::LoadProgress()
{
    if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex))
    {
        return false;
    }

    USaveGame* LoadedObject = UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveUserIndex);
    const UWorkshopSaveGame* SaveObject = Cast<UWorkshopSaveGame>(LoadedObject);
    if (!SaveObject)
    {
        return false;
    }

    Balance = FMath::Max(0, SaveObject->Balance);
    bHasActiveJob = SaveObject->bHasActiveJob;
    ActiveJobTitle = SaveObject->ActiveJobTitle;
    ActiveJobReward = FMath::Max(0, SaveObject->ActiveJobReward);
    ToolQualityLevel = FMath::Clamp(SaveObject->ToolQualityLevel, 0, 3);
    WorkshopExpansionLevel = FMath::Clamp(SaveObject->WorkshopExpansionLevel, 0, 3);
    return true;
}

bool UWorkshopEconomyComponent::AcceptJob(const FText& JobTitle, int32 Reward)
{
    if (bHasActiveJob || JobTitle.IsEmpty() || Reward < 0)
    {
        return false;
    }

    ActiveJobTitle = JobTitle;
    ActiveJobReward = Reward;
    bHasActiveJob = true;
    SaveProgress();
    return true;
}

bool UWorkshopEconomyComponent::CompleteActiveJob(FText& CompletedJob, int32& EarnedAmount)
{
    if (!bHasActiveJob)
    {
        return false;
    }

    CompletedJob = ActiveJobTitle;
    const float QualityMultiplier = 1.0f + (0.15f * ToolQualityLevel);
    const int32 ExpansionBonus = 10 * WorkshopExpansionLevel;
    EarnedAmount = FMath::RoundToInt(ActiveJobReward * QualityMultiplier) + ExpansionBonus;
    Balance += EarnedAmount;

    bHasActiveJob = false;
    ActiveJobTitle = FText::GetEmpty();
    ActiveJobReward = 0;
    SaveProgress();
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

    if (*Level >= 3)
    {
        return false;
    }

    Balance -= Cost;
    ++(*Level);
    SaveProgress();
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
