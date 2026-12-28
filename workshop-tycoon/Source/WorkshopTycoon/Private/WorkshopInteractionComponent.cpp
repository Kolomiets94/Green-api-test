#include "WorkshopInteractionComponent.h"

#include "WorkshopInteractable.h"
#include "WorkshopRepairableItem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UWorkshopInteractionComponent::UWorkshopInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    TraceDistance = 300.0f;
}

AActor* UWorkshopInteractionComponent::FindInteractable(UPrimitiveComponent** OutHitComponent) const
{
    const AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return nullptr;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    Owner->GetActorEyesViewPoint(ViewLocation, ViewRotation);

    const FVector End = ViewLocation + (ViewRotation.Vector() * TraceDistance);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WorkshopInteraction), false, Owner);

    UWorld* World = GetWorld();
    if (!World || !World->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Params))
    {
        return nullptr;
    }

    if (OutHitComponent)
    {
        *OutHitComponent = Hit.GetComponent();
    }

    AActor* HitActor = Hit.GetActor();
    return IsValid(HitActor) && HitActor->GetClass()->ImplementsInterface(UWorkshopInteractable::StaticClass())
        ? HitActor
        : nullptr;
}

void UWorkshopInteractionComponent::Interact()
{
    UPrimitiveComponent* HitComponent = nullptr;
    AActor* Target = FindInteractable(&HitComponent);
    AActor* Owner = GetOwner();

    if (IsValid(Target) && IsValid(Owner))
    {
        if (AWorkshopRepairableItem* Repairable = Cast<AWorkshopRepairableItem>(Target))
        {
            Repairable->InteractWithComponent(Owner, HitComponent);
        }
        else
        {
            IWorkshopInteractable::Execute_Interact(Target, Owner);
        }
    }
}

FText UWorkshopInteractionComponent::GetCurrentPrompt() const
{
    AActor* Target = FindInteractable();
    return IsValid(Target)
        ? IWorkshopInteractable::Execute_GetInteractionPrompt(Target)
        : FText::GetEmpty();
}
