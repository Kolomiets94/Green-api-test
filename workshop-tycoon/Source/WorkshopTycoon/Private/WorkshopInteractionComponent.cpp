#include "WorkshopInteractionComponent.h"

#include "WorkshopInteractable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UWorkshopInteractionComponent::UWorkshopInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    TraceDistance = 300.0f;
}

AActor* UWorkshopInteractionComponent::FindInteractable() const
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

    AActor* HitActor = Hit.GetActor();
    return IsValid(HitActor) && HitActor->GetClass()->ImplementsInterface(UWorkshopInteractable::StaticClass())
        ? HitActor
        : nullptr;
}

void UWorkshopInteractionComponent::Interact()
{
    AActor* Target = FindInteractable();
    AActor* Owner = GetOwner();

    if (IsValid(Target) && IsValid(Owner))
    {
        IWorkshopInteractable::Execute_Interact(Target, Owner);
    }
}

FText UWorkshopInteractionComponent::GetCurrentPrompt() const
{
    AActor* Target = FindInteractable();
    return IsValid(Target)
        ? IWorkshopInteractable::Execute_GetInteractionPrompt(Target)
        : FText::GetEmpty();
}
