#include "WorkshopHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Fonts/SlateFontInfo.h"

#include "WorkshopEconomyComponent.h"
#include "WorkshopPlayerCharacter.h"
#include "WorkshopInteractionComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace WorkshopUI
{
    static UTextBlock* MakeText(UWidgetTree* Tree, const FString& Text, int32 FontSize)
    {
        UTextBlock* Widget = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        Widget->SetText(FText::FromString(Text));
        FSlateFontInfo Font = Widget->GetFont();
        Font.Size = FontSize;
        Widget->SetFont(Font);
        Widget->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.94f, 0.96f)));
        return Widget;
    }

    static UButton* MakeButton(UWidgetTree* Tree, UVerticalBox* Parent, const FString& Label)
    {
        UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
        UTextBlock* ButtonText = MakeText(Tree, Label, 16);
        Button->AddChild(ButtonText);
        Parent->AddChildToVerticalBox(Button);
        return Button;
    }

    static FText ToolName(EWorkshopRepairTool Tool)
    {
        const UEnum* Enum = StaticEnum<EWorkshopRepairTool>();
        return Enum ? Enum->GetDisplayNameTextByValue(static_cast<int64>(Tool)) : FText::FromString(TEXT("Unknown"));
    }
}

void UWorkshopHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
    WidgetTree->RootWidget = RootCanvas;

    UVerticalBox* StatusPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
    BalanceText = WorkshopUI::MakeText(WidgetTree, TEXT("CASH  $100"), 24);
    JobText = WorkshopUI::MakeText(WidgetTree, TEXT("JOB  No active job"), 18);
    StatusPanel->AddChildToVerticalBox(BalanceText);
    StatusPanel->AddChildToVerticalBox(JobText);
    InteractionPromptText = WorkshopUI::MakeText(WidgetTree, TEXT("Look at an object to interact"), 15);
    StatusPanel->AddChildToVerticalBox(InteractionPromptText);

    UButton* AcceptJobButton = WorkshopUI::MakeButton(WidgetTree, StatusPanel, TEXT("Accept starter order  -  +$40"));
    AcceptJobButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::AcceptStarterJob);
    UButton* SaveButton = WorkshopUI::MakeButton(WidgetTree, StatusPanel, TEXT("Save progress"));
    SaveButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::SaveProgressFromHUD);
    if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(StatusPanel))
    {
        Slot->SetPosition(FVector2D(28.0f, 24.0f));
        Slot->SetSize(FVector2D(540.0f, 300.0f));
    }

    UVerticalBox* ToolPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
    ToolPanel->AddChildToVerticalBox(WorkshopUI::MakeText(WidgetTree, TEXT("REPAIR TOOLS"), 20));
    SelectedToolText = WorkshopUI::MakeText(WidgetTree, TEXT("Selected: Inspection Light"), 15);
    ToolPanel->AddChildToVerticalBox(SelectedToolText);
    UButton* LightButton = WorkshopUI::MakeButton(WidgetTree, ToolPanel, TEXT("Select inspection light"));
    LightButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::SelectInspectionLight);
    UButton* WrenchButton = WorkshopUI::MakeButton(WidgetTree, ToolPanel, TEXT("Select socket wrench"));
    WrenchButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::SelectSocketWrench);
    UButton* MeterButton = WorkshopUI::MakeButton(WidgetTree, ToolPanel, TEXT("Select multimeter"));
    MeterButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::SelectMultimeter);
    if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(ToolPanel))
    {
        Slot->SetPosition(FVector2D(28.0f, 330.0f));
        Slot->SetSize(FVector2D(300.0f, 250.0f));
    }

    UVerticalBox* ShopPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
    ShopPanel->AddChildToVerticalBox(WorkshopUI::MakeText(WidgetTree, TEXT("WORKSHOP STORE"), 22));
    UpgradeText = WorkshopUI::MakeText(WidgetTree, TEXT("Tools Lv. 0 | Expansion Lv. 0"), 15);
    ShopPanel->AddChildToVerticalBox(UpgradeText);
    UButton* ToolButton = WorkshopUI::MakeButton(WidgetTree, ShopPanel, TEXT("Buy tool kit  -  $150"));
    ToolButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::BuyToolUpgrade);
    UButton* ExpansionButton = WorkshopUI::MakeButton(WidgetTree, ShopPanel, TEXT("Expand workshop  -  $300"));
    ExpansionButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::BuyExpansionUpgrade);
    if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(ShopPanel))
    {
        Slot->SetPosition(FVector2D(360.0f, 330.0f));
        Slot->SetSize(FVector2D(300.0f, 220.0f));
    }

    PausePanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
    PausePanel->AddChildToVerticalBox(WorkshopUI::MakeText(WidgetTree, TEXT("PAUSED"), 32));
    UButton* ResumeButton = WorkshopUI::MakeButton(WidgetTree, PausePanel, TEXT("Resume"));
    ResumeButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::ResumeGame);
    UButton* PauseSaveButton = WorkshopUI::MakeButton(WidgetTree, PausePanel, TEXT("Save and resume"));
    PauseSaveButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::SaveAndResume);
    if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(PausePanel))
    {
        Slot->SetAnchors(FAnchors(0.5f, 0.5f));
        Slot->SetAlignment(FVector2D(0.5f, 0.5f));
        Slot->SetPosition(FVector2D(0.0f, 0.0f));
        Slot->SetSize(FVector2D(300.0f, 180.0f));
    }
    PausePanel->SetVisibility(ESlateVisibility::Collapsed);
    GetEconomy();
}

void UWorkshopHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (APawn* Pawn = PC->GetPawn())
        {
            if (UWorkshopInteractionComponent* Interaction = Pawn->FindComponentByClass<UWorkshopInteractionComponent>())
            {
                const FText Prompt = Interaction->GetCurrentPrompt();
                InteractionPromptText->SetText(Prompt.IsEmpty()
                    ? NSLOCTEXT("WorkshopUI", "NoInteractionPrompt", "Look at an object to interact")
                    : Prompt);
            }
        }
    }
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        BalanceText->SetText(FText::FromString(FString::Printf(TEXT("CASH  $%d"), Economy->GetBalance())));
        const FString JobLabel = Economy->HasActiveJob()
            ? FString::Printf(TEXT("JOB  %s"), *Economy->GetActiveJobTitle().ToString())
            : TEXT("JOB  No active job - use the job board");
        JobText->SetText(Economy->HasActiveJob()
            ? FText::Format(FText::FromString(TEXT("{0}  |  {1}")), FText::FromString(JobLabel), Economy->GetNextRepairStepDescription())
            : FText::FromString(JobLabel));
        UpgradeText->SetText(FText::FromString(FString::Printf(
            TEXT("Tools Lv. %d  |  Expansion Lv. %d"),
            Economy->GetUpgradeLevel(EWorkshopUpgradeType::ToolQuality),
            Economy->GetUpgradeLevel(EWorkshopUpgradeType::WorkshopExpansion))));
        SelectedToolText->SetText(FText::Format(
            NSLOCTEXT("WorkshopUI", "SelectedTool", "Selected: {0}  |  Required: {1}"),
            WorkshopUI::ToolName(Economy->GetSelectedRepairTool()),
            WorkshopUI::ToolName(Economy->GetRequiredRepairTool())));
    }
}

UWorkshopEconomyComponent* UWorkshopHUDWidget::GetEconomy()
{
    if (!CachedEconomy)
    {
        if (APlayerController* PC = GetOwningPlayer())
        {
            if (APawn* Pawn = PC->GetPawn())
            {
                CachedEconomy = Pawn->FindComponentByClass<UWorkshopEconomyComponent>();
            }
        }
    }
    return CachedEconomy;
}

void UWorkshopHUDWidget::AcceptStarterJob()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        if (!Economy->AcceptJob(FText::FromString(TEXT("Repair a customer toolbox")), 40))
        {
            UE_LOG(LogTemp, Log, TEXT("Cannot accept order: finish the current order first."));
        }
    }
}


void UWorkshopHUDWidget::SelectInspectionLight()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        Economy->SelectRepairTool(EWorkshopRepairTool::InspectionLight);
        if (APlayerController* PC = GetOwningPlayer())
        {
            if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(PC->GetPawn()))
            {
                Player->RefreshHeldToolVisual();
            }
        }
    }
}

void UWorkshopHUDWidget::SelectSocketWrench()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        Economy->SelectRepairTool(EWorkshopRepairTool::SocketWrench);
        if (APlayerController* PC = GetOwningPlayer())
        {
            if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(PC->GetPawn()))
            {
                Player->RefreshHeldToolVisual();
            }
        }
    }
}

void UWorkshopHUDWidget::SelectMultimeter()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        Economy->SelectRepairTool(EWorkshopRepairTool::Multimeter);
        if (APlayerController* PC = GetOwningPlayer())
        {
            if (AWorkshopPlayerCharacter* Player = Cast<AWorkshopPlayerCharacter>(PC->GetPawn()))
            {
                Player->RefreshHeldToolVisual();
            }
        }
    }
}

void UWorkshopHUDWidget::SaveProgressFromHUD()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        const bool bSaved = Economy->SaveProgress();
        UE_LOG(LogTemp, Log, TEXT("Workshop save %s."), bSaved ? TEXT("completed") : TEXT("failed"));
    }
}

void UWorkshopHUDWidget::BuyToolUpgrade()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        if (!Economy->PurchaseUpgrade(EWorkshopUpgradeType::ToolQuality, 150))
        {
            UE_LOG(LogTemp, Log, TEXT("Tool kit purchase unavailable: need $150 and a free upgrade level."));
        }
    }
}

void UWorkshopHUDWidget::BuyExpansionUpgrade()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        if (!Economy->PurchaseUpgrade(EWorkshopUpgradeType::WorkshopExpansion, 300))
        {
            UE_LOG(LogTemp, Log, TEXT("Expansion purchase unavailable: need $300 and a free upgrade level."));
        }
    }
}

void UWorkshopHUDWidget::TogglePauseMenu()
{
    SetPaused(!bPauseMenuOpen);
}

void UWorkshopHUDWidget::SetPaused(bool bPaused)
{
    bPauseMenuOpen = bPaused;
    PausePanel->SetVisibility(bPaused ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (APlayerController* PC = GetOwningPlayer())
    {
        PC->bShowMouseCursor = bPaused;
        if (bPaused)
        {
            FInputModeGameAndUI InputMode;
            InputMode.SetWidgetToFocus(PausePanel->TakeWidget());
            InputMode.SetHideCursorDuringCapture(false);
            PC->SetInputMode(InputMode);
        }
        else
        {
            PC->SetInputMode(FInputModeGameOnly());
        }
        UGameplayStatics::SetGamePaused(PC, bPaused);
    }
}

void UWorkshopHUDWidget::ResumeGame()
{
    SetPaused(false);
}

void UWorkshopHUDWidget::SaveAndResume()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        Economy->SaveProgress();
    }
    SetPaused(false);
}
