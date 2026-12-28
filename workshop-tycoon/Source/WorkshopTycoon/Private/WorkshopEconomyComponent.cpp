#include "WorkshopEconomyComponent.h"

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
    Balance = StartingBalance;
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

    // Keep progression bounded until a full upgrade tree is designed.
    if (*Level >= 3)
    {
        return false;
    }

    Balance -= Cost;
    ++(*Level);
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