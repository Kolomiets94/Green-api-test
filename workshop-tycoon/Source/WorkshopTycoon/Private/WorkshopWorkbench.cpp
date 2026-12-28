#include "WorkshopWorkbench.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopPlayerCharacter.h"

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
    FText StepText = NSLOCTEXT("WorkshopTycoon", "NoRepairStep", "Accept an order first");
    if (const UWorld* World = GetWorld())
    {
        if (const APlayerController* PC = World->GetFirstPlayerController())
        {
            if (const APawn* Pawn = PC->GetPawn())
            {
                if (const UWorkshopEconomyComponent* Economy = Pawn->FindComponentByClass<UWorkshopEconomyComponent>())
                {
                    StepText = Economy->GetNextRepairStepDescription();
                }
            }
        }
    }

    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "UseWorkbenchPrompt", "Use {0}: {1}"),
        WorkbenchName,
        StepText);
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

    FText StepDescription;
    bool bCompleted = false;
    int32 EarnedAmount = 0;
    if (!Economy->PerformRepairStep(StepDescription, bCompleted, EarnedAmount))
    {
        if (GEngine)
        {
            const FString Message = StepDescription.IsEmpty()
                ? TEXT("Accept an order first, then complete each repair step.")
                : StepDescription.ToString();
            GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow, Message);
        }
        return;
    }

    if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(InteractingActor))
    {
        Player->PlayRepairAnimation();
    }

    if (GEngine)
    {
        const FString Message = bCompleted
            ? FString::Printf(TEXT("Repair complete! +$%d | Balance: $%d"), EarnedAmount, Economy->GetBalance())
            : FString::Printf(TEXT("%s. Continue at the workbench."), *StepDescription.ToString());
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, bCompleted ? FColor::Green : FColor::Cyan, Message);
    }
}
