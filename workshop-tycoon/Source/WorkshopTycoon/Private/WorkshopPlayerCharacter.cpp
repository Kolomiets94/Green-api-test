#include "WorkshopPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "WorkshopInteractionComponent.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopHUDWidget.h"
#include "Blueprint/UserWidget.h"

AWorkshopPlayerCharacter::AWorkshopPlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->bUsePawnControlRotation = true;

    InteractionComponent = CreateDefaultSubobject<UWorkshopInteractionComponent>(TEXT("InteractionComponent"));
    EconomyComponent = CreateDefaultSubobject<UWorkshopEconomyComponent>(TEXT("EconomyComponent"));
}

void AWorkshopPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());

        HUDWidget = CreateWidget<UWorkshopHUDWidget>(PC, UWorkshopHUDWidget::StaticClass());
        if (HUDWidget)
        {
            HUDWidget->AddToViewport(0);
        }
    }
}

void AWorkshopPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    check(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AWorkshopPlayerCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AWorkshopPlayerCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AWorkshopPlayerCharacter::Interact);
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWorkshopPlayerCharacter::TogglePause);
    PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AWorkshopPlayerCharacter::ToggleUIInteractionMode);
}

void AWorkshopPlayerCharacter::MoveForward(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
    }
}

void AWorkshopPlayerCharacter::MoveRight(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
    }
}

void AWorkshopPlayerCharacter::Interact()
{
    if (InteractionComponent)
    {
        InteractionComponent->Interact();
    }
}

void AWorkshopPlayerCharacter::TogglePause()
{
    if (HUDWidget)
    {
        HUDWidget->TogglePauseMenu();
    }
}

void AWorkshopPlayerCharacter::ToggleUIInteractionMode()
{
    if (!HUDWidget || !Controller || GetWorld()->IsPaused())
    {
        return;
    }

    APlayerController* PC = Cast<APlayerController>(Controller);
    if (!PC)
    {
        return;
    }

    bUIInteractionMode = !PC->bShowMouseCursor;
    PC->bShowMouseCursor = bUIInteractionMode;
    if (bUIInteractionMode)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetWidgetToFocus(HUDWidget->TakeWidget());
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
    else
    {
        PC->SetInputMode(FInputModeGameOnly());
    }
}
