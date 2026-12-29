#include "WorkshopJobBoard.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopPlayerCharacter.h"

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

    AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(InteractingActor);
    if (!Economy->AcceptJob(JobTitle, JobReward))
    {
        const FText Message = NSLOCTEXT(
            "WorkshopJobBoard", "AcceptJobFailed",
            "Cannot accept this order. Finish the active order first or check save availability.");
        if (Player)
        {
            Player->ShowPlayerFeedback(Message, true);
        }
        else if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow, Message.ToString());
        }
        return;
    }

    const FText Message = FText::Format(
        NSLOCTEXT("WorkshopJobBoard", "AcceptJobSuccess", "Order accepted: {0} — reward 1"),
        JobTitle,
        FText::AsNumber(JobReward));
    if (Player)
    {
        Player->ShowPlayerFeedback(Message);
    }
    else if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Cyan, Message.ToString());
    }
}