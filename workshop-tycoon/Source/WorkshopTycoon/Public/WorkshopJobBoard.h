#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopJobBoard.generated.h"

class UStaticMeshComponent;

/** A simple board that assigns one repeatable starter repair job. */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopJobBoard : public AActor, public IWorkshopInteractable
{
    GENERATED_BODY()

public:
    AWorkshopJobBoard();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop")
    TObjectPtr<UStaticMeshComponent> BoardMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Jobs")
    FText JobTitle;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Jobs", meta=(ClampMin="0"))
    int32 JobReward;
};