#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WorkshopEconomyComponent.h"
#include "WorkshopHUDWidget.generated.h"

class UCanvasPanel;
class UVerticalBox;
class UTextBlock;
class UButton;
class UWorkshopEconomyComponent;

/** Native prototype HUD: cash, current job, repair tool selection, upgrade shop, and pause overlay. */
UCLASS()
class WORKSHOPTYCOON_API UWorkshopHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

    UFUNCTION(BlueprintCallable, Category = "Workshop|UI")
    void TogglePauseMenu();

    UFUNCTION(BlueprintCallable, Category = "Workshop|UI")
    void ReportFeedback(const FText& Message, bool bIsError = false);

protected:
    UPROPERTY()
    TObjectPtr<UCanvasPanel> RootCanvas;

    UPROPERTY()
    TObjectPtr<UTextBlock> BalanceText;

    UPROPERTY()
    TObjectPtr<UTextBlock> JobText;

    UPROPERTY()
    TObjectPtr<UTextBlock> InteractionPromptText;

    UPROPERTY()
    TObjectPtr<UTextBlock> FeedbackText;

    UPROPERTY()
    TObjectPtr<UTextBlock> UpgradeText;

    UPROPERTY()
    TObjectPtr<UTextBlock> SelectedToolText;

    UPROPERTY()
    TObjectPtr<UVerticalBox> PausePanel;

    UPROPERTY()
    TObjectPtr<UWorkshopEconomyComponent> CachedEconomy;

    UFUNCTION()
    void SelectInspectionLight();

    UFUNCTION()
    void SelectSocketWrench();

    UFUNCTION()
    void SelectMultimeter();

    UFUNCTION()
    void SaveProgressFromHUD();

    UFUNCTION()
    void BuyToolUpgrade();

    UFUNCTION()
    void BuyExpansionUpgrade();

    UFUNCTION()
    void ResumeGame();

    UFUNCTION()
    void SaveAndResume();

private:
    bool bPauseMenuOpen = false;
    void SetPaused(bool bPaused);
    void ShowFeedback(const FText& Message, bool bIsError = false);
    UWorkshopEconomyComponent* GetEconomy();
};
