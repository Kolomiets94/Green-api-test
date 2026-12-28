#include "WorkshopRepairableItem.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopPlayerCharacter.h"

AWorkshopRepairableItem::AWorkshopRepairableItem()
{
    PrimaryActorTick.bCanEverTick = false;

    ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
    SetRootComponent(ItemMesh);

    FaultyPartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FaultyPartMesh"));
    FaultyPartMesh->SetupAttachment(ItemMesh);

    ReplacementPartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReplacementPartMesh"));
    ReplacementPartMesh->SetupAttachment(ItemMesh);
    ReplacementPartMesh->SetVisibility(false);

    RepairedPartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RepairedPartMesh"));
    RepairedPartMesh->SetupAttachment(ItemMesh);
    RepairedPartMesh->SetVisibility(false);

    StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RepairStatusText"));
    StatusText->SetupAttachment(ItemMesh);
    StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
    StatusText->SetHorizontalAlignment(EHTA_Center);
    StatusText->SetWorldSize(18.0f);

    ItemName = NSLOCTEXT("WorkshopRepair", "DefaultRepairableItem", "Customer Item");
}

void AWorkshopRepairableItem::BeginPlay()
{
    Super::BeginPlay();
    UpdateVisualState();
}

FText AWorkshopRepairableItem::GetInteractionPrompt_Implementation() const
{
    if (!CachedEconomy)
    {
        return FText::Format(
            NSLOCTEXT("WorkshopRepairableItem", "UseItem", "Repair {0}"),
            ItemName);
    }

    const UEnum* ToolEnum = StaticEnum<EWorkshopRepairTool>();
    const FText RequiredTool = ToolEnum
        ? ToolEnum->GetDisplayNameTextByValue(static_cast<int64>(CachedEconomy->GetRequiredRepairTool()))
        : FText::FromString(TEXT("required tool"));

    return FText::Format(
        NSLOCTEXT("WorkshopRepairableItem", "UseItemWithTool", "Repair {0} — {1} | Select: {2}"),
        ItemName,
        CachedEconomy->GetNextRepairStepDescription(),
        ToolEnum
            ? ToolEnum->GetDisplayNameTextByValue(static_cast<int64>(CachedEconomy->GetSelectedRepairTool()))
            : FText::FromString(TEXT("selected tool")));
}

void AWorkshopRepairableItem::Interact_Implementation(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor))
    {
        return;
    }

    UWorkshopEconomyComponent* Economy = InteractingActor->FindComponentByClass<UWorkshopEconomyComponent>();
    if (!Economy)
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "NoEconomy", "No workshop data found"));
        return;
    }
    CachedEconomy = Economy;

    if (!Economy->HasActiveJob())
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "NoActiveOrder", "Accept an order first"));
        return;
    }

    if (bIsRepaired)
    {
        bIsRepaired = false;
    }

    FText StepDescription;
    bool bJobCompleted = false;
    int32 EarnedAmount = 0;
    if (!Economy->PerformRepairStep(StepDescription, bJobCompleted, EarnedAmount))
    {
        SetStatus(StepDescription.IsEmpty()
            ? NSLOCTEXT("WorkshopRepairableItem", "RepairUnavailable", "Repair action unavailable")
            : StepDescription);
        return;
    }

    if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(InteractingActor))
    {
        Player->PlayRepairAnimation();
    }

    if (bJobCompleted)
    {
        bIsRepaired = true;
        SetStatus(FText::Format(
            NSLOCTEXT("WorkshopRepairableItem", "RepairedAndPaid", "REPAIRED  +{0}"),
            FText::AsNumber(EarnedAmount)));
    }
    else
    {
        SetStatus(StepDescription);
    }

    UpdateVisualState();
}

void AWorkshopRepairableItem::UpdateVisualState()
{
    const int32 Stage = CachedEconomy && CachedEconomy->HasActiveJob()
        ? CachedEconomy->GetRepairStep()
        : 0;

    FaultyPartMesh->SetVisibility(!bIsRepaired && Stage < 2);
    ReplacementPartMesh->SetVisibility(!bIsRepaired && Stage >= 2);
    RepairedPartMesh->SetVisibility(bIsRepaired);

    if (bIsRepaired)
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "StateRepaired", "REPAIRED"));
    }
    else if (Stage < 2)
    {
        SetStatus(Stage == 0
            ? NSLOCTEXT("WorkshopRepairableItem", "StateDamaged", "DAMAGED — INSPECT")
            : NSLOCTEXT("WorkshopRepairableItem", "StateInspected", "INSPECTED — REPLACE PART"));
    }
    else
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "StatePartReplaced", "PART REPLACED — TEST"));
    }
}

void AWorkshopRepairableItem::SetStatus(const FText& Status)
{
    if (StatusText)
    {
        StatusText->SetText(Status);
    }
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1, 2.0f, bIsRepaired ? FColor::Green : FColor::Cyan, Status.ToString());
    }
}
