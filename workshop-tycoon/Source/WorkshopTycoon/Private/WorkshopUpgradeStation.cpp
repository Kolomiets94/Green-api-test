#include "WorkshopUpgradeStation.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "WorkshopPlayerCharacter.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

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
    const UWorkshopEconomyComponent* Economy = nullptr;
    if (UWorld* World = GetWorld())
    {
        if (APlayerController* PC = World->GetFirstPlayerController())
        {
            if (APawn* Pawn = PC->GetPawn())
            {
                Economy = Pawn->FindComponentByClass<UWorkshopEconomyComponent>();
            }
        }
    }

    if (UpgradeCost <= 0)
    {
        return NSLOCTEXT("WorkshopTycoon", "UpgradeInvalidCostPrompt", "Upgrade unavailable — invalid configured price");
    }

    if (Economy && Economy->GetUpgradeLevel(UpgradeType) >= 3)
    {
        return FText::Format(
            NSLOCTEXT("WorkshopTycoon", "UpgradeAlreadyMaxedPrompt", "{0} — maximum level reached"),
            UpgradeName);
    }

    if (Economy && Economy->GetBalance() < UpgradeCost)
    {
        const int64 Shortfall = static_cast<int64>(UpgradeCost) - static_cast<int64>(Economy->GetBalance());
        return FText::Format(
            NSLOCTEXT("WorkshopTycoon", "UpgradeUnaffordablePrompt", "{0} — need ${1} more"),
            UpgradeName,
            FText::AsNumber(Shortfall));
    }

    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "BuyUpgradePrompt", "Buy {0} for ${1}"),
        UpgradeName,
        FText::AsNumber(UpgradeCost));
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

    AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(InteractingActor);
    if (UpgradeCost <= 0)
    {
        const FText Message = NSLOCTEXT("WorkshopUpgrade", "UpgradeInvalidCost", "This upgrade is unavailable because its configured price is invalid.");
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

    if (!Economy->PurchaseUpgrade(UpgradeType, UpgradeCost))
    {
        const bool bMaxed = Economy->GetUpgradeLevel(UpgradeType) >= 3;
        const FText Message = bMaxed
            ? NSLOCTEXT("WorkshopUpgrade", "UpgradeMaxed", "This upgrade is already at maximum level.")
            : NSLOCTEXT("WorkshopUpgrade", "UpgradePurchaseFailed", "Not enough money, or the upgrade could not be saved.");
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
        NSLOCTEXT("WorkshopUpgrade", "UpgradePurchased", "{0} purchased — level {1}, balance {2}"),
        UpgradeName,
        FText::AsNumber(Economy->GetUpgradeLevel(UpgradeType)),
        FText::AsNumber(Economy->GetBalance()));
    if (Player)
    {
        Player->ShowPlayerFeedback(Message);
    }
    else if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, Message.ToString());
    }
}