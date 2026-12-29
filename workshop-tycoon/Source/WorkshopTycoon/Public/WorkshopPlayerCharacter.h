#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WorkshopPlayerCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UStaticMesh;
class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimMontage;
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
 *   Tool selection: Inspection Light (1), Socket Wrench (2), Multimeter (3)
 */
UCLASS()
class WORKSHOPTYCOON_API AWorkshopPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AWorkshopPlayerCharacter();

    /** Refreshes the visible first-person tool after the selected tool changes. */
    UFUNCTION(BlueprintCallable, Category = "Workshop|Tools")
    void RefreshHeldToolVisual();

    /** Plays the optional repair montage when one has been assigned in the editor. */
    UFUNCTION(BlueprintCallable, Category = "Workshop|Repair")
    void PlayRepairAnimation();

    /** Displays gameplay feedback in the native HUD when it is available. */
    UFUNCTION(BlueprintCallable, Category = "Workshop|UI")
    void ShowPlayerFeedback(const FText& Message, bool bIsError = false);

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    bool IsCursorInteractionActive() const;
    void Interact();
    void SelectInspectionLight();
    void SelectSocketWrench();
    void SelectMultimeter();
    void TogglePause();
    void ToggleUIInteractionMode();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Camera")
    TObjectPtr<USkeletalMeshComponent> FirstPersonArms;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Camera")
    TObjectPtr<USkeletalMesh> FirstPersonArmsAsset;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Camera")
    bool bHideBodyMeshInFirstPerson = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Tools")
    TObjectPtr<UStaticMeshComponent> HeldToolMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools")
    TObjectPtr<UStaticMesh> InspectionLightMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools")
    TObjectPtr<UStaticMesh> SocketWrenchMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools")
    TObjectPtr<UStaticMesh> MultimeterMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FName InspectionLightHandSocket = TEXT("hand_r");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FName SocketWrenchHandSocket = TEXT("hand_r");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FName MultimeterHandSocket = TEXT("hand_r");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FVector InspectionLightHandOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FRotator InspectionLightHandRotation = FRotator::ZeroRotator;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FVector SocketWrenchHandOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FRotator SocketWrenchHandRotation = FRotator::ZeroRotator;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FVector MultimeterHandOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Tools|Sockets")
    FRotator MultimeterHandRotation = FRotator::ZeroRotator;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UAnimMontage> FirstPersonRepairMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Repair|Animations")
    TObjectPtr<UAnimMontage> InspectionLightRepairMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Repair|Animations")
    TObjectPtr<UAnimMontage> SocketWrenchRepairMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Repair|Animations")
    TObjectPtr<UAnimMontage> MultimeterRepairMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Repair")
    TObjectPtr<UAnimMontage> RepairMontage;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Interaction")
    TObjectPtr<UWorkshopInteractionComponent> InteractionComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workshop|Economy")
    TObjectPtr<UWorkshopEconomyComponent> EconomyComponent;

    UPROPERTY(Transient)
    TObjectPtr<UWorkshopHUDWidget> HUDWidget;

    bool bUIInteractionMode = false;
};
