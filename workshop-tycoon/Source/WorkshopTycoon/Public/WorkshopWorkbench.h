#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopWorkbench.generated.h"

class UStaticMeshComponent;

/**
 * Minimal workbench interaction target for the first playable.
 * Assign a mesh in the Blueprint child/defaults in the editor.
 */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopWorkbench : public AActor, public IWorkshopInteractable
{
    GENERATED_BODY()

public:
    AWorkshopWorkbench();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop")
    TObjectPtr<UStaticMeshComponent> WorkbenchMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Job")
    FText WorkbenchName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Job", meta = (ClampMin = "0"))
    int32 RewardAmount;
};
