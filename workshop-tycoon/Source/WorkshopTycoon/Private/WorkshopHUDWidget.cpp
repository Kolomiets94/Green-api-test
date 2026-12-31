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
#include "InputCoreTypes.h"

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
    SetIsFocusable(true);

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
    WidgetTree->RootWidget = RootCanvas;

    UVerticalBox* StatusPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
    BalanceText = WorkshopUI::MakeText(WidgetTree, TEXT("CASH  $100"), 24);
    JobText = WorkshopUI::MakeText(WidgetTree, TEXT("JOB  No active job"), 18);
    StatusPanel->AddChildToVerticalBox(BalanceText);
    StatusPanel->AddChildToVerticalBox(JobText);
    InteractionPromptText = WorkshopUI::MakeText(WidgetTree, TEXT("Look at an object to interact"), 15);
    StatusPanel->AddChildToVerticalBox(InteractionPromptText);
    FeedbackText = WorkshopUI::MakeText(WidgetTree, TEXT(""), 15);
    FeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.9f, 0.55f)));
    StatusPanel->AddChildToVerticalBox(FeedbackText);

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
    UButton* ToolButton = WorkshopUI::MakeButton(WidgetTree, ShopPanel, TEXT("Tool kit: +15% order reward  -  $150"));
    ToolButton->OnClicked.AddDynamic(this, &UWorkshopHUDWidget::BuyToolUpgrade);
    UButton* ExpansionButton = WorkshopUI::MakeButton(WidgetTree, ShopPanel, TEXT("Expansion bonus: +$10/order  -  $300"));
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
        FString JobLabel = TEXT("JOB  No active job - use the job board");
        if (Economy->HasActiveJob())
        {
            JobLabel = FString::Printf(
                TEXT("JOB  %s  |  REWARD  $%d"),
                *Economy->GetActiveJobTitle().ToString(),
                Economy->GetActiveJobReward());
            FString StepLabel = Economy->GetNextRepairStepDescription().ToString();
            if (Economy->GetRepairStep() == 1)
            {
                int32 RemovedFastenerCount = 0;
                const int32 FastenerMask = Economy->GetRemovedFastenerMask();
                for (int32 Index = 0; Index < 4; ++Index)
                {
                    if ((FastenerMask & (1 << Index)) != 0)
                    {
                        ++RemovedFastenerCount;
                    }
                }
                StepLabel += FString::Printf(TEXT("  |  BOLTS  %d/4"), RemovedFastenerCount);
            }
            JobLabel += FString::Printf(TEXT("  |  %s"), *StepLabel);
        }
        JobText->SetText(FText::FromString(JobLabel));
        const int32 ToolLevel = Economy->GetUpgradeLevel(EWorkshopUpgradeType::ToolQuality);
        const int32 ExpansionLevel = Economy->GetUpgradeLevel(EWorkshopUpgradeType::WorkshopExpansion);
        UpgradeText->SetText(FText::FromString(FString::Printf(
            TEXT("TOOL KIT  Lv. %d/3  |  +%d%% order reward\\nEXPANSION BONUS  Lv. %d/3  |  +$%d per order"),
            ToolLevel,
            ToolLevel * 15,
            ExpansionLevel,
            ExpansionLevel * 10)));
        SelectedToolText->SetText(FText::Format(
            NSLOCTEXT("WorkshopUI", "SelectedTool", "Selected: {0}  |  Required: {1}"),
            WorkshopUI::ToolName(Economy->GetSelectedRepairTool()),
            WorkshopUI::ToolName(Economy->GetRequiredRepairTool())));
    }
}

FReply UWorkshopHUDWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (bPauseMenuOpen && InKeyEvent.GetKey() == EKeys::Escape)
    {
        ResumeGame();
        return FReply::Handled();
    }

    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UWorkshopHUDWidget::ReportFeedback(const FText& Message, bool bIsError)
{
    ShowFeedback(Message, bIsError);
}

void UWorkshopHUDWidget::ShowFeedback(const FText& Message, bool bIsError)
{
    if (FeedbackText)
    {
        FeedbackText->SetText(Message);
        FeedbackText->SetColorAndOpacity(FSlateColor(bIsError
            ? FLinearColor(1.0f, 0.35f, 0.25f)
            : FLinearColor(0.35f, 0.9f, 0.55f)));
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
        ShowFeedback(bSaved
            ? NSLOCTEXT("WorkshopUI", "SaveSuccess", "Progress saved.")
            : NSLOCTEXT("WorkshopUI", "SaveFailed", "Save failed. Check available disk space and permissions."), !bSaved);
    }
}

void UWorkshopHUDWidget::BuyToolUpgrade()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        const int32 CurrentLevel = Economy->GetUpgradeLevel(EWorkshopUpgradeType::ToolQuality);
        if (CurrentLevel >= 3)
        {
            ShowFeedback(NSLOCTEXT("WorkshopUI", "ToolUpgradeMaxed", "Tool kit is already at maximum level."), true);
            return;
        }
        if (Economy->GetBalance() < 150)
        {
            const int64 Shortfall = 150LL - static_cast<int64>(Economy->GetBalance());
            ShowFeedback(FText::Format(
                NSLOCTEXT("WorkshopUI", "ToolUpgradeShortfall", "Tool kit upgrade needs ${0} more."),
                FText::AsNumber(Shortfall)), true);
            return;
        }
        if (!Economy->PurchaseUpgrade(EWorkshopUpgradeType::ToolQuality, 150))
        {
            ShowFeedback(NSLOCTEXT("WorkshopUI", "ToolUpgradeSaveFailed", "Tool kit purchase failed. Progress was not saved."), true);
            return;
        }
        ShowFeedback(FText::Format(
            NSLOCTEXT("WorkshopUI", "ToolUpgradeSuccess", "Tool kit level {0}: order reward bonus is now +{1}%."),
            FText::AsNumber(CurrentLevel + 1),
            FText::AsNumber((CurrentLevel + 1) * 15)));
    }
}

void UWorkshopHUDWidget::BuyExpansionUpgrade()
{
    if (UWorkshopEconomyComponent* Economy = GetEconomy())
    {
        const int32 CurrentLevel = Economy->GetUpgradeLevel(EWorkshopUpgradeType::WorkshopExpansion);
        if (CurrentLevel >= 3)
        {
            ShowFeedback(NSLOCTEXT("WorkshopUI", "ExpansionUpgradeMaxed", "Expansion bonus is already at maximum level."), true);
            return;
        }
        if (Economy->GetBalance() < 300)
        {
            const int64 Shortfall = 300LL - static_cast<int64>(Economy->GetBalance());
            ShowFeedback(FText::Format(
                NSLOCTEXT("WorkshopUI", "ExpansionUpgradeShortfall", "Expansion bonus needs ${0} more."),
                FText::AsNumber(Shortfall)), true);
            return;
        }
        if (!Economy->PurchaseUpgrade(EWorkshopUpgradeType::WorkshopExpansion, 300))
        {
            ShowFeedback(NSLOCTEXT("WorkshopUI", "ExpansionUpgradeSaveFailed", "Expansion bonus purchase failed. Progress was not saved."), true);
            return;
        }
        ShowFeedback(FText::Format(
            NSLOCTEXT("WorkshopUI", "ExpansionUpgradeSuccess", "Expansion bonus level {0}: +${1} per completed order."),
            FText::AsNumber(CurrentLevel + 1),
            FText::AsNumber((CurrentLevel + 1) * 10)));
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
            InputMode.SetWidgetToFocus(TakeWidget());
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
        const bool bSaved = Economy->SaveProgress();
        ShowFeedback(bSaved
            ? NSLOCTEXT("WorkshopUI", "PauseSaveSuccess", "Progress saved.")
            : NSLOCTEXT("WorkshopUI", "PauseSaveFailed", "Save failed. Resuming without a confirmed save."), !bSaved);
    }
    SetPaused(false);
}
