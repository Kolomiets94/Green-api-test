#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WorkshopInteractable.generated.h"

UINTERFACE(BlueprintType)
class UWorkshopInteractable : public UInterface
{
    GENERATED_BODY()
};

/**
 * Implement this interface on actors the player can use.
 */
class WORKSHOPTYCOON_API IWorkshopInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Workshop|Interaction")
    FText GetInteractionPrompt() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Workshop|Interaction")
    void Interact(AActor* InteractingActor);
};
