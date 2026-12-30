#include "WorkshopRepairableItem.h"

#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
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

    // These meshes are visual overlays only: they must never block the player,
    // interaction traces, or physics while overlapping the root item.
    FaultyPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ReplacementPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RepairedPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    FastenerOne = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FastenerOne"));
    FastenerOne->SetupAttachment(ItemMesh);
    FastenerTwo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FastenerTwo"));
    FastenerTwo->SetupAttachment(ItemMesh);
    FastenerThree = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FastenerThree"));
    FastenerThree->SetupAttachment(ItemMesh);
    FastenerFour = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FastenerFour"));
    FastenerFour->SetupAttachment(ItemMesh);

    Fasteners = { FastenerOne, FastenerTwo, FastenerThree, FastenerFour };
    for (UStaticMeshComponent* Fastener : Fasteners)
    {
        if (Fastener)
        {
            // Fasteners must be independently targetable by the interaction visibility trace.
            Fastener->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Fastener->SetCollisionResponseToAllChannels(ECR_Ignore);
            Fastener->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        }
    }

    StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RepairStatusText"));
    StatusText->SetupAttachment(ItemMesh);
    StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
    StatusText->SetHorizontalAlignment(EHTA_Center);
    StatusText->SetWorldSize(18.0f);
    StatusText->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ItemName = NSLOCTEXT("WorkshopRepair", "DefaultRepairableItem", "Customer Toolbox");
    FaultDescription = NSLOCTEXT("WorkshopRepair", "DefaultFaultDescription", "Unknown component fault");
    RepairItemId = FName(TEXT("Toolbox"));
}

void AWorkshopRepairableItem::BeginPlay()
{
    Super::BeginPlay();

    FaultyPartHomeLocation = FaultyPartMesh->GetRelativeLocation();
    ReplacementPartHomeLocation = ReplacementPartMesh->GetRelativeLocation();
    FastenerHomeTransforms.Reset();
    for (UStaticMeshComponent* Fastener : Fasteners)
    {
        FastenerHomeTransforms.Add(Fastener ? Fastener->GetRelativeTransform() : FTransform::Identity);
        FastenerRemovalProgress.Add(0.0f);
        bFastenerRemoved.Add(false);
    }

    UpdateVisualState();
}

void AWorkshopRepairableItem::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // The player pawn may begin play after this actor; bind once it becomes available.
    if (!CachedEconomy)
    {
        if (UWorld* World = GetWorld())
        {
            if (APlayerController* PlayerController = World->GetFirstPlayerController())
            {
                if (APawn* PlayerPawn = PlayerController->GetPawn())
                {
                    CachedEconomy = PlayerPawn->FindComponentByClass<UWorkshopEconomyComponent>();
                }
            }
        }
    }

    // Refresh visuals only when persistent repair state changes. This keeps the
    // actor in sync when a new order is accepted, a stage advances, or a save loads,
    // without resetting an animation every frame.
    if (CachedEconomy)
    {
        const bool bHasActiveJob = CachedEconomy->HasActiveJobForItem(RepairItemId);
        const bool bRepairCompleted = CachedEconomy->IsRepairItemIdCompleted(RepairItemId);
        const int32 RepairStage = bHasActiveJob ? CachedEconomy->GetRepairStep() : 0;
        const int32 FastenerMask = bHasActiveJob && RepairStage == 1
            ? CachedEconomy->GetRemovedFastenerMask()
            : 0;
        if (!bHasVisualStateSnapshot
            || bLastVisualHasActiveJob != bHasActiveJob
            || bLastVisualRepairCompleted != bRepairCompleted
            || LastVisualRepairStep != RepairStage
            || LastVisualFastenerMask != FastenerMask)
        {
            UpdateVisualState();
        }
    }

    TickFastenerAnimations(DeltaSeconds);
    if (bIsPlayingReplacementAnimation)
    {
        TickReplacementAnimation(DeltaSeconds);
    }
}

FText AWorkshopRepairableItem::GetInteractionPrompt_Implementation() const
{
    // Resolve the player's economy component before the first interaction so the HUD
    // can show the current repair step and required tool immediately.
    const UWorkshopEconomyComponent* Economy = CachedEconomy;
    if (!Economy)
    {
        if (UWorld* World = GetWorld())
        {
            if (APlayerController* PlayerController = World->GetFirstPlayerController())
            {
                if (APawn* PlayerPawn = PlayerController->GetPawn())
                {
                    Economy = PlayerPawn->FindComponentByClass<UWorkshopEconomyComponent>();
                }
            }
        }
    }

    if (!Economy)
    {
        return FText::Format(
            NSLOCTEXT("WorkshopRepairableItem", "UseItem", "Repair {0}"),
            ItemName);
    }

    if (bIsPlayingReplacementAnimation)
    {
        return NSLOCTEXT(
            "WorkshopRepairableItem",
            "ReplacementInProgressPrompt",
            "Installing replacement component — please wait");
    }

    if (Economy->IsRepairItemIdCompleted(RepairItemId))
    {
        return NSLOCTEXT("WorkshopRepairableItem", "ItemAlreadyRepaired", "This item has already been repaired");
    }
    if (!Economy->HasActiveJobForItem(RepairItemId))
    {
        return NSLOCTEXT("WorkshopRepairableItem", "WaitingForMatchingOrder", "Accept the matching order at the job board");
    }

    const UEnum* ToolEnum = StaticEnum<EWorkshopRepairTool>();
    if (Economy->GetRepairStep() == 0)
    {
        return FText::Format(
            NSLOCTEXT("WorkshopRepairableItem", "InspectItemFault", "Inspect {0} — suspected fault: {1} | Select: {2}"),
            ItemName,
            FaultDescription,
            ToolEnum
                ? ToolEnum->GetDisplayNameTextByValue(static_cast<int64>(Economy->GetSelectedRepairTool()))
                : FText::FromString(TEXT("selected tool")));
    }
    return FText::Format(
        NSLOCTEXT("WorkshopRepairableItem", "UseItemWithTool", "Repair {0} — {1} | Select: {2}"),
        ItemName,
        Economy->GetNextRepairStepDescription(),
        ToolEnum
            ? ToolEnum->GetDisplayNameTextByValue(static_cast<int64>(Economy->GetSelectedRepairTool()))
            : FText::FromString(TEXT("selected tool")));
}

void AWorkshopRepairableItem::Interact_Implementation(AActor* InteractingActor)
{
    InteractWithComponent(InteractingActor, nullptr);
}

void AWorkshopRepairableItem::InteractWithComponent(AActor* InteractingActor, UPrimitiveComponent* HitComponent)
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

    if (!Economy->HasActiveJobForItem(RepairItemId))
    {
        SetStatus(Economy->IsRepairItemIdCompleted(RepairItemId)
            ? NSLOCTEXT("WorkshopRepairableItem", "ItemAlreadyCompleted", "This item is already repaired")
            : NSLOCTEXT("WorkshopRepairableItem", "WrongRepairTarget", "This is not the item in your active order"));
        return;
    }

    // Do not allow the test stage to complete before the replacement animation
    // has visibly finished installing the new component.
    if (bIsPlayingReplacementAnimation)
    {
        SetStatus(NSLOCTEXT(
            "WorkshopRepairableItem",
            "ReplacementInProgress",
            "Installing replacement component — please wait"));
        return;
    }

    if (Economy->HasActiveJob() && Economy->GetRepairStep() == 1)
    {
        RemoveTargetedFastener(InteractingActor, HitComponent);
        return;
    }

    if (!Economy->HasActiveJobForItem(RepairItemId))
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "NoActiveOrder", "Accept the matching order first"));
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

void AWorkshopRepairableItem::RemoveTargetedFastener(AActor* InteractingActor, UPrimitiveComponent* HitComponent)
{
    UWorkshopEconomyComponent* Economy = IsValid(InteractingActor)
        ? InteractingActor->FindComponentByClass<UWorkshopEconomyComponent>()
        : nullptr;
    if (!Economy || !Economy->HasActiveJobForItem(RepairItemId))
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "NoActiveOrderForBolt", "Accept the matching order first"));
        return;
    }
    CachedEconomy = Economy;
    const bool bHasActiveJob = Economy->HasActiveJobForItem(RepairItemId);
    const bool bRepairCompleted = Economy->IsRepairItemIdCompleted(RepairItemId);
    const int32 RepairStage = bHasActiveJob ? Economy->GetRepairStep() : 0;
    const int32 FastenerMask = bHasActiveJob && RepairStage == 1
        ? Economy->GetRemovedFastenerMask()
        : 0;
    // Refresh only for a genuine persisted-state transition. Calling this on
    // every bolt click would snap previously removed fasteners out of animation.
    if (!bHasVisualStateSnapshot
        || bLastVisualHasActiveJob != bHasActiveJob
        || bLastVisualRepairCompleted != bRepairCompleted
        || LastVisualRepairStep != RepairStage
        || LastVisualFastenerMask != FastenerMask)
    {
        UpdateVisualState();
    }

    if (Economy->GetSelectedRepairTool() != Economy->GetRequiredRepairTool())
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "NeedCorrectFastenerTool", "Select the required repair tool to remove fasteners"));
        return;
    }

    // Recover safely if the game was closed after saving the fourth bolt but before advancing the stage.
    if (AreAllFastenersRemoved())
    {
        FText StepDescription;
        bool bJobCompleted = false;
        int32 EarnedAmount = 0;
        if (Economy->PerformRepairStep(StepDescription, bJobCompleted, EarnedAmount))
        {
            StartReplacementAnimation();
            SetStatus(NSLOCTEXT("WorkshopRepairableItem", "AllFastenersRemoved", "FASTENERS REMOVED — REPLACING PART"));
        }
        else
        {
            SetStatus(StepDescription);
        }
        return;
    }

    int32 FastenerIndex = INDEX_NONE;
    for (int32 Index = 0; Index < Fasteners.Num(); ++Index)
    {
        if (Fasteners[Index] == HitComponent)
        {
            FastenerIndex = Index;
            break;
        }
    }
    if (FastenerIndex == INDEX_NONE || !Fasteners.IsValidIndex(FastenerIndex))
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "AimAtFastener", "Aim directly at one of the four fasteners"));
        return;
    }
    if (bFastenerRemoved.IsValidIndex(FastenerIndex) && bFastenerRemoved[FastenerIndex])
    {
        SetStatus(NSLOCTEXT("WorkshopRepairableItem", "FastenerAlreadyRemoved", "This fastener is already removed"));
        return;
    }

    if (bFastenerRemoved.IsValidIndex(FastenerIndex))
    {
        if (!Economy->MarkFastenerRemoved(FastenerIndex))
        {
            SetStatus(NSLOCTEXT(
                "WorkshopRepairableItem",
                "FastenerSaveFailed",
                "Could not save fastener progress. The fastener was not removed."));
            return;
        }
        bFastenerRemoved[FastenerIndex] = true;
        ++RemovedFastenerCount;

        // The local removal animation now owns this newly removed fastener.
        // Advance the snapshot immediately so the next Tick does not rebuild
        // the saved mask and snap its transform straight to the hidden state.
        bHasVisualStateSnapshot = true;
        bLastVisualHasActiveJob = Economy->HasActiveJob();
        bLastVisualRepairCompleted = Economy->IsRepairItemIdCompleted(RepairItemId);
        LastVisualRepairStep = Economy->GetRepairStep();
        LastVisualFastenerMask = Economy->GetRemovedFastenerMask();

        SetStatus(FText::Format(
            NSLOCTEXT("WorkshopRepairableItem", "FastenersProgress", "FASTENERS {0}/4 — keep removing"),
            FText::AsNumber(RemovedFastenerCount)));
    }

    if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(InteractingActor))
    {
        Player->PlayRepairAnimation();
    }

    if (AreAllFastenersRemoved())
    {
        FText StepDescription;
        bool bJobCompleted = false;
        int32 EarnedAmount = 0;
        if (Economy->PerformRepairStep(StepDescription, bJobCompleted, EarnedAmount))
        {
            StartReplacementAnimation();
            SetStatus(NSLOCTEXT("WorkshopRepairableItem", "AllFastenersRemoved", "FASTENERS REMOVED — REPLACING PART"));
        }
        else
        {
            SetStatus(StepDescription);
        }
    }
}

bool AWorkshopRepairableItem::AreAllFastenersRemoved() const
{
    return Fasteners.Num() > 0 && RemovedFastenerCount >= Fasteners.Num();
}

void AWorkshopRepairableItem::TickFastenerAnimations(float DeltaSeconds)
{
    for (int32 Index = 0; Index < Fasteners.Num(); ++Index)
    {
        if (!Fasteners[Index] || !bFastenerRemoved.IsValidIndex(Index) || !bFastenerRemoved[Index]
            || !FastenerRemovalProgress.IsValidIndex(Index) || !FastenerHomeTransforms.IsValidIndex(Index))
        {
            continue;
        }

        if (FastenerRemovalProgress[Index] >= 1.0f)
        {
            continue;
        }

        FastenerRemovalProgress[Index] = FMath::Min(1.0f, FastenerRemovalProgress[Index] + DeltaSeconds / 0.35f);
        const float Alpha = FMath::SmoothStep(0.0f, 1.0f, FastenerRemovalProgress[Index]);
        const FTransform& Home = FastenerHomeTransforms[Index];
        Fasteners[Index]->SetRelativeLocation(Home.GetLocation() + FastenerRemovalOffset * Alpha);
        Fasteners[Index]->SetRelativeRotation((Home.GetRotation() * (FastenerUnscrewRotation * Alpha).Quaternion()).Rotator());
        if (FastenerRemovalProgress[Index] >= 1.0f)
        {
            Fasteners[Index]->SetVisibility(false);
            Fasteners[Index]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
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

    if (Progress < 0.5f)
    {
        // Phase 1: lift the faulty component after the player has removed each fastener individually.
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
        // Phase 3: hide the removed hardware and slide the replacement into place.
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
    const bool bHasActiveJob = CachedEconomy && CachedEconomy->HasActiveJobForItem(RepairItemId);
    const int32 Stage = bHasActiveJob ? CachedEconomy->GetRepairStep() : 0;
    const bool bRepairCompleted = CachedEconomy && CachedEconomy->IsRepairItemIdCompleted(RepairItemId);
    const int32 FastenerMask = bHasActiveJob && Stage == 1
        ? CachedEconomy->GetRemovedFastenerMask()
        : 0;
    bHasVisualStateSnapshot = CachedEconomy != nullptr;
    bLastVisualHasActiveJob = bHasActiveJob;
    bLastVisualRepairCompleted = bRepairCompleted;
    LastVisualRepairStep = Stage;
    LastVisualFastenerMask = FastenerMask;
    bIsRepaired = bRepairCompleted;

    // During disassembly, let fastener components receive the visibility trace.
    if (ItemMesh)
    {
        ItemMesh->SetCollisionResponseToChannel(
            ECC_Visibility,
            bHasActiveJob && Stage == 1 && FastenerMask != 0x0F ? ECR_Ignore : ECR_Block);
    }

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
        RemovedFastenerCount = 0;
        const int32 SavedMask = CachedEconomy && CachedEconomy->HasActiveJobForItem(RepairItemId)
            && Stage == 1 ? CachedEconomy->GetRemovedFastenerMask() : 0;
        for (int32 Index = 0; Index < Fasteners.Num(); ++Index)
        {
            if (!Fasteners[Index] || !FastenerHomeTransforms.IsValidIndex(Index))
            {
                continue;
            }
            const bool bPersistedRemoved = (SavedMask & (1 << Index)) != 0;
            if (bFastenerRemoved.IsValidIndex(Index)) bFastenerRemoved[Index] = bPersistedRemoved;
            if (FastenerRemovalProgress.IsValidIndex(Index)) FastenerRemovalProgress[Index] = bPersistedRemoved ? 1.0f : 0.0f;
            if (bPersistedRemoved) ++RemovedFastenerCount;
            Fasteners[Index]->SetRelativeTransform(FastenerHomeTransforms[Index]);
            const bool bShouldBeVisible = !bIsRepaired && Stage < 2 && !bPersistedRemoved;
            Fasteners[Index]->SetVisibility(bShouldBeVisible);
            Fasteners[Index]->SetCollisionEnabled(bShouldBeVisible
                ? ECollisionEnabled::QueryOnly
                : ECollisionEnabled::NoCollision);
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
            ? FText::Format(
                NSLOCTEXT("WorkshopRepairableItem", "StateDamagedWithFault", "DAMAGED — {0}"),
                FaultDescription)
            : NSLOCTEXT("WorkshopRepairableItem", "StateInspected", "INSPECTED — REMOVE FASTENERS"));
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
