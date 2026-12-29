#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopJobBoard.generated.h"

class UStaticMeshComponent;
class UWorkshopEconomyComponent;

USTRUCT(BlueprintType)
struct FWorkshopJobOffer
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workshop|Jobs")
    FName RepairItemId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workshop|Jobs")
    FText JobTitle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workshop|Jobs", meta=(ClampMin="0"))
    int32 Reward = 0;
};

/** Sequential job board that offers the first repair item not yet completed. */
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

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Jobs")
    TArray<FWorkshopJobOffer> JobOffers;

private:
    const FWorkshopJobOffer* GetNextAvailableOffer(const UWorkshopEconomyComponent* Economy) const;
    bool HasAnyValidOffer() const;
};