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
    return NSLOCTEXT(
        "WorkshopTycoon",
        "WorkbenchPrompt",
        "Use the workbench to access the repair area");
}

void AWorkshopWorkbench::Interact_Implementation(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor))
    {
        return;
    }

    const UWorkshopEconomyComponent* Economy =
        InteractingActor->FindComponentByClass<UWorkshopEconomyComponent>();
    if (!Economy)
    {
        UE_LOG(LogTemp, Warning, TEXT("Interacting actor has no WorkshopEconomyComponent."));
        return;
    }

    const FString Message = Economy->HasActiveJob()
        ? TEXT("Repair at the workbench: aim at the damaged item and its fasteners, then press E.")
        : TEXT("No active order. Accept a job at the job board first.");

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Cyan, Message);
    }
}
