#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopUpgradeStation.generated.h"

class UStaticMeshComponent;

/** Interactable purchase point for permanent session upgrades. */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopUpgradeStation : public AActor, public IWorkshopInteractable
{
    GENERATED_BODY()

public:
    AWorkshopUpgradeStation();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop")
    TObjectPtr<UStaticMeshComponent> StationMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Upgrade")
    EWorkshopUpgradeType UpgradeType;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Upgrade")
    FText UpgradeName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Upgrade", meta=(ClampMin="1"))
    int32 UpgradeCost;
};