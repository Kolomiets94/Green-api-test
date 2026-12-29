#include "WorkshopJobBoard.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopPlayerCharacter.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AWorkshopJobBoard::AWorkshopJobBoard()
{
    PrimaryActorTick.bCanEverTick = false;
    BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
    SetRootComponent(BoardMesh);

    JobTitle = FText::FromString(TEXT("Repair a customer toolbox"));
    JobReward = 40;

    FWorkshopJobOffer ToolboxOffer;
    ToolboxOffer.RepairItemId = FName(TEXT("Toolbox"));
    ToolboxOffer.JobTitle = FText::FromString(TEXT("Repair a customer toolbox"));
    ToolboxOffer.Reward = 40;
    JobOffers.Add(ToolboxOffer);

    FWorkshopJobOffer RadioOffer;
    RadioOffer.RepairItemId = FName(TEXT("Radio"));
    RadioOffer.JobTitle = FText::FromString(TEXT("Repair a vintage radio"));
    RadioOffer.Reward = 65;
    JobOffers.Add(RadioOffer);

    FWorkshopJobOffer LampOffer;
    LampOffer.RepairItemId = FName(TEXT("DeskLamp"));
    LampOffer.JobTitle = FText::FromString(TEXT("Repair a desk lamp"));
    LampOffer.Reward = 55;
    JobOffers.Add(LampOffer);

    FWorkshopJobOffer CoffeeMakerOffer;
    CoffeeMakerOffer.RepairItemId = FName(TEXT("CoffeeMaker"));
    CoffeeMakerOffer.JobTitle = FText::FromString(TEXT("Repair a customer coffee maker"));
    CoffeeMakerOffer.Reward = 85;
    JobOffers.Add(CoffeeMakerOffer);

    FWorkshopJobOffer ControllerOffer;
    ControllerOffer.RepairItemId = FName(TEXT("GameController"));
    ControllerOffer.JobTitle = FText::FromString(TEXT("Repair a game controller"));
    ControllerOffer.Reward = 75;
    JobOffers.Add(ControllerOffer);

    FWorkshopJobOffer FanOffer;
    FanOffer.RepairItemId = FName(TEXT("DeskFan"));
    FanOffer.JobTitle = FText::FromString(TEXT("Repair a desk fan"));
    FanOffer.Reward = 95;
    JobOffers.Add(FanOffer);
}

const FWorkshopJobOffer* AWorkshopJobBoard::GetNextAvailableOffer(const UWorkshopEconomyComponent* Economy) const
{
    TSet<FName> SeenRepairItemIds;
    for (const FWorkshopJobOffer& Offer : JobOffers)
    {
        if (Offer.RepairItemId.IsNone() || Offer.JobTitle.IsEmpty() || Offer.Reward < 0
            || SeenRepairItemIds.Contains(Offer.RepairItemId))
        {
            UE_LOG(LogTemp, Warning, TEXT("Skipping invalid or duplicate workshop job offer: %s"),
                *Offer.RepairItemId.ToString());
            continue;
        }

        SeenRepairItemIds.Add(Offer.RepairItemId);
        if (!Economy || !Economy->IsRepairItemIdCompleted(Offer.RepairItemId))
        {
            return &Offer;
        }
    }
    return nullptr;
}

bool AWorkshopJobBoard::HasAnyValidOffer() const
{
    TSet<FName> SeenRepairItemIds;
    for (const FWorkshopJobOffer& Offer : JobOffers)
    {
        if (Offer.RepairItemId.IsNone() || Offer.JobTitle.IsEmpty() || Offer.Reward < 0
            || SeenRepairItemIds.Contains(Offer.RepairItemId))
        {
            continue;
        }
        SeenRepairItemIds.Add(Offer.RepairItemId);
    }
    return !SeenRepairItemIds.IsEmpty();
}

FText AWorkshopJobBoard::GetInteractionPrompt_Implementation() const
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
    if (Economy && Economy->HasActiveJob())
    {
        return NSLOCTEXT("WorkshopTycoon", "JobAlreadyActive", "Finish your current order first");
    }
    const FWorkshopJobOffer* Offer = GetNextAvailableOffer(Economy);
    if (!Offer)
    {
        return HasAnyValidOffer()
            ? NSLOCTEXT("WorkshopTycoon", "AllJobsCompleted", "All orders completed — interact to start another round")
            : NSLOCTEXT("WorkshopTycoon", "NoValidJobs", "No valid workshop orders are configured");
    }
    return FText::Format(
        NSLOCTEXT("WorkshopTycoon", "AcceptJobPrompt", "Accept next job: {0} — reward: {1} credits"),
        Offer->JobTitle,
        FText::AsNumber(Offer->Reward));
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
    if (Economy->HasActiveJob())
    {
        const FText Message = NSLOCTEXT("WorkshopJobBoard", "AcceptJobFailed", "Finish the active order before accepting another.");
        if (Player) Player->ShowPlayerFeedback(Message, true);
        return;
    }
    const FWorkshopJobOffer* Offer = GetNextAvailableOffer(Economy);
    bool bStartedNewCycle = false;
    if (!Offer && HasAnyValidOffer())
    {
        if (!Economy->StartNextOrderCycle())
        {
            const FText Message = NSLOCTEXT("WorkshopJobBoard", "NextCycleSaveFailed", "All orders are complete, but the next round could not be saved.");
            if (Player) Player->ShowPlayerFeedback(Message, true);
            return;
        }
        bStartedNewCycle = true;
        Offer = GetNextAvailableOffer(Economy);
    }
    if (!Offer)
    {
        const FText Message = NSLOCTEXT("WorkshopJobBoard", "NoMoreJobs", "No valid workshop orders are configured.");
        if (Player) Player->ShowPlayerFeedback(Message, true);
        return;
    }
    if (!Economy->AcceptRepairJob(Offer->RepairItemId, Offer->JobTitle, Offer->Reward))
    {
        const FText Message = NSLOCTEXT("WorkshopJobBoard", "AcceptJobFailed", "Could not accept this order. Check save availability or item status.");
        if (Player) Player->ShowPlayerFeedback(Message, true);
        else if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow, Message.ToString());
        return;
    }

    const FText Message = FText::Format(
        bStartedNewCycle
            ? NSLOCTEXT("WorkshopJobBoard", "NextCycleStarted", "New order round started: {0} — reward: {1} credits")
            : NSLOCTEXT("WorkshopJobBoard", "AcceptJobSuccess", "Order accepted: {0} — reward: {1} credits"),
        Offer->JobTitle,
        FText::AsNumber(Offer->Reward));
    if (Player)
    {
        Player->ShowPlayerFeedback(Message);
    }
    else if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Cyan, Message.ToString());
    }
}