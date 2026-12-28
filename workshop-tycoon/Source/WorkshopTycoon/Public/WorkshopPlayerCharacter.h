#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WorkshopPlayerCharacter.generated.h"

class UCameraComponent;
class UWorkshopInteractionComponent;
class UWorkshopEconomyComponent;
class UWorkshopHUDWidget;

/**
 * Minimal first-person controller for the Workshop Tycoon prototype.
 *
 * Project Settings > Input must define:
 *   Axis: MoveForward (W=+1, S=-1)
 *   Axis: MoveRight (D=+1, A=-1)
 *   Axis: Turn (Mouse X)
 *   Axis: LookUp (Mouse Y)
 *   Action: Interact (E)
 */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AWorkshopPlayerCharacter();

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Interact();
    void TogglePause();
    void ToggleUIInteractionMode();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Interaction")
    TObjectPtr<UWorkshopInteractionComponent> InteractionComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Economy")
    TObjectPtr<UWorkshopEconomyComponent> EconomyComponent;

    UPROPERTY(Transient)
    TObjectPtr<UWorkshopHUDWidget> HUDWidget;

    bool bUIInteractionMode = false;
};
