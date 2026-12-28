#include "WorkshopWorkbench.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"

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
        NSLOCTEXT("WorkshopTycoon", "UseWorkbenchPrompt", "Use {0}"),
        WorkbenchName
    );
}

void AWorkshopWorkbench::Interact_Implementation(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor))
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("{0} interacted with {1}. Reward placeholder: {2}"),
        *GetNameSafe(InteractingActor),
        *WorkbenchName.ToString(),
        RewardAmount);

    // Phase 1 placeholder:
    // The job manager and currency system will own rewards in the next iteration.
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            2.0f,
            FColor::Green,
            FString::Printf(TEXT("%s: workbench interaction registered"), *WorkbenchName.ToString())
        );
    }
}
