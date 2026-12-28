#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopRepairableItem.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UWorkshopEconomyComponent;

/**
 * Placeable repair target with optional meshes for its faulty, replacement, and repaired states.
 * Assign matching meshes in the editor; the text label works as a fallback visual indicator.
 */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopRepairableItem : public AActor, public IWorkshopInteractable
{
    GENERATED_BODY()

public:
    AWorkshopRepairableItem();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UStaticMeshComponent> ItemMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UStaticMeshComponent> FaultyPartMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UStaticMeshComponent> ReplacementPartMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UStaticMeshComponent> RepairedPartMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UTextRenderComponent> StatusText;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    FText ItemName;

private:
    UPROPERTY(Transient)
    TObjectPtr<UWorkshopEconomyComponent> CachedEconomy;

    bool bIsRepaired = false;

    void UpdateVisualState();
    void SetStatus(const FText& Status);
};
