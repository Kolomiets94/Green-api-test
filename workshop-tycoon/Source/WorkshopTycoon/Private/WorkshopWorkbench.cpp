#include "WorkshopWorkbench.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "WorkshopEconomyComponent.h"

AWorkshopWorkbench::AWorkshopWorkbench()
{
    PrimaryActorTick.bCanEverTick = false;

    WorkbenchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchMesh"));
    SetRootComponent(WorkbenchMesh);

    WorkbenchName = FText::FromString(TEXT("Workbench"));
    RewardAmount = 25;
}

FText AWorkshopWorkbench::GetInteractionPrompt_Implementation() const
{
    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "UseWorkbenchPrompt", "Work at {0}"),
        WorkbenchName
    );
}

void AWorkshopWorkbench::Interact_Implementation(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor))
    {
        return;
    }

    UWorkshopEconomyComponent* Economy = InteractingActor->FindComponentByClass<UWorkshopEconomyComponent>();
    if (!Economy)
    {
        UE_LOG(LogTemp, Warning, TEXT("Interacting actor has no WorkshopEconomyComponent."));
        return;
    }

    FText CompletedJob;
    int32 EarnedAmount = 0;
    if (!Economy->CompleteActiveJob(CompletedJob, EarnedAmount))
    {
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow,
                TEXT("No active job. Accept a job from the job board first."));
        }
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("Completed %s and earned %d. Balance: %d"),
        *CompletedJob.ToString(), EarnedAmount, Economy->GetBalance());

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
            FString::Printf(TEXT("%s complete: +$%d | Balance: $%d"),
                *CompletedJob.ToString(), EarnedAmount, Economy->GetBalance()));
    }
}