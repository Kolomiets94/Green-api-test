#include "WorkshopEconomyComponent.h"

UWorkshopEconomyComponent::UWorkshopEconomyComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    StartingBalance = 100;
    Balance = 0;
    bHasActiveJob = false;
    ActiveJobReward = 0;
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
    EarnedAmount = ActiveJobReward;
    Balance += ActiveJobReward;

    bHasActiveJob = false;
    ActiveJobTitle = FText::GetEmpty();
    ActiveJobReward = 0;
    return true;
}