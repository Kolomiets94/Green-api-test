#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorkshopInteractable.h"
#include "WorkshopRepairableItem.generated.h"

class UStaticMeshComponent;
class UPrimitiveComponent;
class UTextRenderComponent;
class UWorkshopEconomyComponent;

/** Placeable repair target with optional meshes and a simple animated part replacement. */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopRepairableItem : public AActor, public IWorkshopInteractable
{
    GENERATED_BODY()

public:
    AWorkshopRepairableItem();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;
    void InteractWithComponent(AActor* InteractingActor, UPrimitiveComponent* HitComponent);
    virtual void Tick(float DeltaSeconds) override;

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Fasteners")
    TObjectPtr<UStaticMeshComponent> FastenerOne;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Fasteners")
    TObjectPtr<UStaticMeshComponent> FastenerTwo;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Fasteners")
    TObjectPtr<UStaticMeshComponent> FastenerThree;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Fasteners")
    TObjectPtr<UStaticMeshComponent> FastenerFour;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UTextRenderComponent> StatusText;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    FText ItemName;

    /** Item-specific suspected fault shown before the player starts the repair. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair")
    FText FaultDescription;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair", meta=(DisplayName="Repair Item ID"))
    FName RepairItemId = FName(TEXT("Toolbox"));

    /** Local-space direction/distance that the faulty part moves when removed. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Animation")
    FVector FaultyPartRemovalOffset = FVector(0.0f, 0.0f, 24.0f);

    /** Starting local-space offset for the replacement part before it slides into place. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Animation")
    FVector ReplacementPartStartOffset = FVector(0.0f, 0.0f, -32.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Animation")
    FVector FastenerRemovalOffset = FVector(0.0f, 0.0f, 18.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Animation")
    FRotator FastenerUnscrewRotation = FRotator(0.0f, 0.0f, 720.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workshop|Repair|Animation", meta = (ClampMin = "0.1"))
    float PartReplacementDuration = 1.2f;

private:
    UPROPERTY(Transient)
    TObjectPtr<UWorkshopEconomyComponent> CachedEconomy;

    FVector FaultyPartHomeLocation = FVector::ZeroVector;
    FVector ReplacementPartHomeLocation = FVector::ZeroVector;
    TArray<TObjectPtr<UStaticMeshComponent>> Fasteners;
    TArray<FTransform> FastenerHomeTransforms;
    TArray<float> FastenerRemovalProgress;
    TArray<bool> bFastenerRemoved;
    int32 RemovedFastenerCount = 0;
    float ReplacementAnimationElapsed = 0.0f;
    bool bIsPlayingReplacementAnimation = false;
    bool bIsRepaired = false;
    bool bHasVisualStateSnapshot = false;
    bool bLastVisualHasActiveJob = false;
    bool bLastVisualRepairCompleted = false;
    int32 LastVisualRepairStep = INDEX_NONE;
    int32 LastVisualFastenerMask = INDEX_NONE;

    void UpdateVisualState();
    void StartReplacementAnimation();
    void RemoveTargetedFastener(AActor* InteractingActor, UPrimitiveComponent* HitComponent);
    void TickFastenerAnimations(float DeltaSeconds);
    bool AreAllFastenersRemoved() const;
    void TickReplacementAnimation(float DeltaSeconds);
    void SetStatus(const FText& Status);
};
