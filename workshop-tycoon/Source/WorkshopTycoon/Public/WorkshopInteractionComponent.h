#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WorkshopInteractionComponent.generated.h"

/**
 * Performs a short visibility trace from the owning actor's view.
 * The player character binds Interact() through the legacy InputComponent action mapping.
 */
UCLASS(ClassGroup=(Workshop), meta=(BlueprintSpawnableComponent))
class WORKSHOPTYCOON_API UWorkshopInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWorkshopInteractionComponent();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Interaction")
    void Interact();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Interaction")
    FText GetCurrentPrompt() const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workshop|Interaction", meta=(ClampMin="50.0"))
    float TraceDistance;

protected:
    AActor* FindInteractable(UPrimitiveComponent** OutHitComponent = nullptr) const;
};
