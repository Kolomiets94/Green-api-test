#include "WorkshopPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Math/RotationMatrix.h"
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

    FirstPersonArms = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonArms"));
    FirstPersonArms->SetupAttachment(FirstPersonCamera);
    FirstPersonArms->SetRelativeLocation(FVector(8.0f, 0.0f, -34.0f));
    FirstPersonArms->SetOnlyOwnerSee(true);
    FirstPersonArms->SetCastShadow(false);
    FirstPersonArms->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeldToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeldToolMesh"));
    HeldToolMesh->SetupAttachment(FirstPersonCamera);
    HeldToolMesh->SetRelativeLocation(FVector(32.0f, 17.0f, -18.0f));
    HeldToolMesh->SetRelativeRotation(FRotator(0.0f, -15.0f, 0.0f));
    HeldToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeldToolMesh->SetOnlyOwnerSee(true);
    HeldToolMesh->SetCastShadow(false);
    HeldToolMesh->SetVisibility(false);

    InteractionComponent = CreateDefaultSubobject<UWorkshopInteractionComponent>(TEXT("InteractionComponent"));
    EconomyComponent = CreateDefaultSubobject<UWorkshopEconomyComponent>(TEXT("EconomyComponent"));
}

void AWorkshopPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (FirstPersonArms && FirstPersonArmsAsset)
    {
        FirstPersonArms->SetSkeletalMesh(FirstPersonArmsAsset);
    }
    if (GetMesh() && bHideBodyMeshInFirstPerson && FirstPersonArmsAsset)
    {
        GetMesh()->SetOwnerNoSee(true);
    }

    RefreshHeldToolVisual();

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
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AWorkshopPlayerCharacter::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AWorkshopPlayerCharacter::LookUp);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AWorkshopPlayerCharacter::Interact);
    PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &AWorkshopPlayerCharacter::SelectInspectionLight);
    PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AWorkshopPlayerCharacter::SelectSocketWrench);
    PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AWorkshopPlayerCharacter::SelectMultimeter);
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWorkshopPlayerCharacter::TogglePause);
    PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AWorkshopPlayerCharacter::ToggleUIInteractionMode);
}

void AWorkshopPlayerCharacter::MoveForward(float Value)
{
    if (Controller && !IsCursorInteractionActive() && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
    }
}

void AWorkshopPlayerCharacter::MoveRight(float Value)
{
    if (Controller && !IsCursorInteractionActive() && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
    }
}

void AWorkshopPlayerCharacter::Turn(float Value)
{
    if (!IsCursorInteractionActive())
    {
        AddControllerYawInput(Value);
    }
}

void AWorkshopPlayerCharacter::LookUp(float Value)
{
    if (!IsCursorInteractionActive())
    {
        AddControllerPitchInput(Value);
    }
}

bool AWorkshopPlayerCharacter::IsCursorInteractionActive() const
{
    const APlayerController* PC = Cast<APlayerController>(Controller);
    return PC && PC->bShowMouseCursor;
}

void AWorkshopPlayerCharacter::Interact()
{
    if (!IsCursorInteractionActive() && InteractionComponent)
    {
        InteractionComponent->Interact();
    }
}

void AWorkshopPlayerCharacter::SelectInspectionLight()
{
    if (EconomyComponent && EconomyComponent->SelectRepairTool(EWorkshopRepairTool::InspectionLight))
    {
        RefreshHeldToolVisual();
    }
}

void AWorkshopPlayerCharacter::SelectSocketWrench()
{
    if (EconomyComponent && EconomyComponent->SelectRepairTool(EWorkshopRepairTool::SocketWrench))
    {
        RefreshHeldToolVisual();
    }
}

void AWorkshopPlayerCharacter::SelectMultimeter()
{
    if (EconomyComponent && EconomyComponent->SelectRepairTool(EWorkshopRepairTool::Multimeter))
    {
        RefreshHeldToolVisual();
    }
}

void AWorkshopPlayerCharacter::RefreshHeldToolVisual()
{
    if (!HeldToolMesh || !EconomyComponent)
    {
        return;
    }

    UStaticMesh* SelectedMesh = nullptr;
    FName HandSocket = NAME_None;
    FVector HandOffset = FVector::ZeroVector;
    FRotator HandRotation = FRotator::ZeroRotator;

    switch (EconomyComponent->GetSelectedRepairTool())
    {
    case EWorkshopRepairTool::InspectionLight:
        SelectedMesh = InspectionLightMesh;
        HandSocket = InspectionLightHandSocket;
        HandOffset = InspectionLightHandOffset;
        HandRotation = InspectionLightHandRotation;
        break;
    case EWorkshopRepairTool::SocketWrench:
        SelectedMesh = SocketWrenchMesh;
        HandSocket = SocketWrenchHandSocket;
        HandOffset = SocketWrenchHandOffset;
        HandRotation = SocketWrenchHandRotation;
        break;
    case EWorkshopRepairTool::Multimeter:
        SelectedMesh = MultimeterMesh;
        HandSocket = MultimeterHandSocket;
        HandOffset = MultimeterHandOffset;
        HandRotation = MultimeterHandRotation;
        break;
    default:
        break;
    }

    HeldToolMesh->SetStaticMesh(SelectedMesh);
    if (!SelectedMesh)
    {
        HeldToolMesh->SetVisibility(false);
        return;
    }

    const bool bCanAttachToHand = FirstPersonArms
        && FirstPersonArms->GetSkeletalMeshAsset()
        && !HandSocket.IsNone()
        && FirstPersonArms->DoesSocketExist(HandSocket);

    if (bCanAttachToHand)
    {
        HeldToolMesh->AttachToComponent(
            FirstPersonArms,
            FAttachmentTransformRules::SnapToTargetNotIncludingScale,
            HandSocket);
        HeldToolMesh->SetRelativeLocation(HandOffset);
        HeldToolMesh->SetRelativeRotation(HandRotation);
    }
    else
    {
        HeldToolMesh->AttachToComponent(
            FirstPersonCamera,
            FAttachmentTransformRules::KeepRelativeTransform);
        HeldToolMesh->SetRelativeLocation(FVector(32.0f, 17.0f, -18.0f));
        HeldToolMesh->SetRelativeRotation(FRotator(0.0f, -15.0f, 0.0f));
        if (FirstPersonArms && !HandSocket.IsNone())
        {
            UE_LOG(LogTemp, Warning, TEXT("First-person hand socket '%s' was not found. The selected tool is attached to the camera as a fallback."), *HandSocket.ToString());
        }
    }

    HeldToolMesh->SetVisibility(true);
}

void AWorkshopPlayerCharacter::PlayRepairAnimation()
{
    UAnimMontage* SelectedMontage = FirstPersonRepairMontage;
    if (EconomyComponent)
    {
        switch (EconomyComponent->GetSelectedRepairTool())
        {
        case EWorkshopRepairTool::InspectionLight:
            if (InspectionLightRepairMontage) SelectedMontage = InspectionLightRepairMontage;
            break;
        case EWorkshopRepairTool::SocketWrench:
            if (SocketWrenchRepairMontage) SelectedMontage = SocketWrenchRepairMontage;
            break;
        case EWorkshopRepairTool::Multimeter:
            if (MultimeterRepairMontage) SelectedMontage = MultimeterRepairMontage;
            break;
        default:
            break;
        }
    }

    if (FirstPersonArms && SelectedMontage)
    {
        if (UAnimInstance* ArmsAnimInstance = FirstPersonArms->GetAnimInstance())
        {
            ArmsAnimInstance->Montage_Play(SelectedMontage);
            return;
        }
    }

    if (RepairMontage)
    {
        PlayAnimMontage(RepairMontage);
    }
}

void AWorkshopPlayerCharacter::ShowPlayerFeedback(const FText& Message, bool bIsError)
{
    if (HUDWidget)
    {
        HUDWidget->ReportFeedback(Message, bIsError);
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
