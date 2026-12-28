#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WorkshopHUDWidget.generated.h"

class UCanvasPanel;
class UVerticalBox;
class UTextBlock;
class UButton;
class UWorkshopEconomyComponent;

/** Native prototype HUD: cash, current job, upgrade shop, and pause overlay. */
UCLASS()
class WORKSHOPTYCOON_API UWorkshopHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Workshop|UI")
    void TogglePauseMenu();

protected:
    UPROPERTY()
    TObjectPtr<UCanvasPanel> RootCanvas;

    UPROPERTY()
    TObjectPtr<UTextBlock> BalanceText;

    UPROPERTY()
    TObjectPtr<UTextBlock> JobText;

    UPROPERTY()
    TObjectPtr<UTextBlock> UpgradeText;

    UPROPERTY()
    TObjectPtr<UVerticalBox> PausePanel;

    UPROPERTY()
    TObjectPtr<UWorkshopEconomyComponent> CachedEconomy;

    UFUNCTION()
    void AcceptStarterJob();

    UFUNCTION()
    void PerformRepairStepFromHUD();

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
    UWorkshopEconomyComponent* GetEconomy();
};
