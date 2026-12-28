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
    PrimaryActorTick.bCanEverTick = true;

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
    FaultyPartHomeLocation = FaultyPartMesh->GetRelativeLocation();
    ReplacementPartHomeLocation = ReplacementPartMesh->GetRelativeLocation();
    UpdateVisualState();
}

void AWorkshopRepairableItem::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bIsPlayingReplacementAnimation)
    {
        TickReplacementAnimation(DeltaSeconds);
    }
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
        UpdateVisualState();
    }

    const int32 PreviousStage = Economy->GetRepairStep();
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

    if (PreviousStage == 1 && !bJobCompleted)
    {
        StartReplacementAnimation();
    }

    if (bJobCompleted)
    {
        bIsRepaired = true;
        bIsPlayingReplacementAnimation = false;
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

void AWorkshopRepairableItem::StartReplacementAnimation()
{
    ReplacementAnimationElapsed = 0.0f;
    bIsPlayingReplacementAnimation = true;

    if (FaultyPartMesh)
    {
        FaultyPartMesh->SetRelativeLocation(FaultyPartHomeLocation);
        FaultyPartMesh->SetVisibility(true);
    }
    if (ReplacementPartMesh)
    {
        ReplacementPartMesh->SetRelativeLocation(ReplacementPartHomeLocation + ReplacementPartStartOffset);
        ReplacementPartMesh->SetVisibility(false);
    }
}

void AWorkshopRepairableItem::TickReplacementAnimation(float DeltaSeconds)
{
    const float Duration = FMath::Max(0.1f, PartReplacementDuration);
    ReplacementAnimationElapsed += DeltaSeconds;
    const float Progress = FMath::Clamp(ReplacementAnimationElapsed / Duration, 0.0f, 1.0f);

    // First half: pull the faulty component out. Second half: slide the new part in.
    if (Progress < 0.5f)
    {
        const float Alpha = FMath::SmoothStep(0.0f, 1.0f, Progress * 2.0f);
        if (FaultyPartMesh)
        {
            FaultyPartMesh->SetRelativeLocation(FMath::Lerp(
                FaultyPartHomeLocation,
                FaultyPartHomeLocation + FaultyPartRemovalOffset,
                Alpha));
        }
    }
    else
    {
        if (FaultyPartMesh)
        {
            FaultyPartMesh->SetVisibility(false);
        }
        if (ReplacementPartMesh)
        {
            ReplacementPartMesh->SetVisibility(true);
            const float Alpha = FMath::SmoothStep(0.0f, 1.0f, (Progress - 0.5f) * 2.0f);
            ReplacementPartMesh->SetRelativeLocation(FMath::Lerp(
                ReplacementPartHomeLocation + ReplacementPartStartOffset,
                ReplacementPartHomeLocation,
                Alpha));
        }
    }

    if (Progress >= 1.0f)
    {
        bIsPlayingReplacementAnimation = false;
        if (FaultyPartMesh)
        {
            FaultyPartMesh->SetVisibility(false);
        }
        if (ReplacementPartMesh)
        {
            ReplacementPartMesh->SetRelativeLocation(ReplacementPartHomeLocation);
            ReplacementPartMesh->SetVisibility(true);
        }
    }
}

void AWorkshopRepairableItem::UpdateVisualState()
{
    const int32 Stage = CachedEconomy && CachedEconomy->HasActiveJob()
        ? CachedEconomy->GetRepairStep()
        : 0;

    if (!bIsPlayingReplacementAnimation)
    {
        if (FaultyPartMesh)
        {
            FaultyPartMesh->SetRelativeLocation(FaultyPartHomeLocation);
            FaultyPartMesh->SetVisibility(!bIsRepaired && Stage < 2);
        }
        if (ReplacementPartMesh)
        {
            ReplacementPartMesh->SetRelativeLocation(ReplacementPartHomeLocation);
            ReplacementPartMesh->SetVisibility(!bIsRepaired && Stage >= 2);
        }
    }
    if (RepairedPartMesh)
    {
        RepairedPartMesh->SetVisibility(bIsRepaired);
    }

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
