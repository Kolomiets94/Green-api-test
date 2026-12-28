#include "WorkshopUpgradeStation.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"

AWorkshopUpgradeStation::AWorkshopUpgradeStation()
{
    PrimaryActorTick.bCanEverTick = false;
    StationMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StationMesh"));
    SetRootComponent(StationMesh);

    UpgradeType = EWorkshopUpgradeType::ToolQuality;
    UpgradeName = FText::FromString(TEXT("Precision Tool Kit"));
    UpgradeCost = 150;
}

FText AWorkshopUpgradeStation::GetInteractionPrompt_Implementation() const
{
    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "BuyUpgradePrompt", "Buy {0} for ${1}"),
        UpgradeName,
        FText::AsNumber(UpgradeCost)
    );
}

void AWorkshopUpgradeStation::Interact_Implementation(AActor* InteractingActor)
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

    if (!Economy->PurchaseUpgrade(UpgradeType, UpgradeCost))
    {
        const bool bMaxed = Economy->GetUpgradeLevel(UpgradeType) >= 3;
        const FString Message = bMaxed
            ? TEXT("This upgrade is already at maximum level.")
            : TEXT("Not enough money for this upgrade.");

        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow, Message);
        }
        return;
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green,
            FString::Printf(TEXT("Purchased %s | Level %d | Balance: $%d"),
                *UpgradeName.ToString(),
                Economy->GetUpgradeLevel(UpgradeType),
                Economy->GetBalance()));
    }
}