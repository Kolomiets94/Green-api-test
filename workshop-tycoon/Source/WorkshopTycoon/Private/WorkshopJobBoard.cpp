#include "WorkshopJobBoard.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "WorkshopEconomyComponent.h"

AWorkshopJobBoard::AWorkshopJobBoard()
{
    PrimaryActorTick.bCanEverTick = false;
    BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
    SetRootComponent(BoardMesh);

    JobTitle = FText::FromString(TEXT("Repair a customer toolbox"));
    JobReward = 40;
}

FText AWorkshopJobBoard::GetInteractionPrompt_Implementation() const
{
    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "AcceptJobPrompt", "Accept job: {0}"),
        JobTitle
    );
}

void AWorkshopJobBoard::Interact_Implementation(AActor* InteractingActor)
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

    if (!Economy->AcceptJob(JobTitle, JobReward))
    {
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow,
                TEXT("Finish your current job before accepting another."));
        }
        return;
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Cyan,
            FString::Printf(TEXT("Job accepted: %s | Reward: $%d"),
                *JobTitle.ToString(), JobReward));
    }
}