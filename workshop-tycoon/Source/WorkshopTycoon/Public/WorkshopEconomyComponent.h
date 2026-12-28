#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WorkshopEconomyComponent.generated.h"

/** Owns the player's prototype cash balance and one active job. */
UCLASS(ClassGroup=(Workshop), meta=(BlueprintSpawnableComponent))
class WORKSHOPTYCOON_API UWorkshopEconomyComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWorkshopEconomyComponent();

    UFUNCTION(BlueprintCallable, Category = "Workshop|Economy")
    bool AcceptJob(const FText& JobTitle, int32 Reward);

    UFUNCTION(BlueprintCallable, Category = "Workshop|Economy")
    bool CompleteActiveJob(FText& CompletedJob, int32& EarnedAmount);

    UFUNCTION(BlueprintPure, Category = "Workshop|Economy")
    int32 GetBalance() const { return Balance; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Economy")
    bool HasActiveJob() const { return bHasActiveJob; }

    UFUNCTION(BlueprintPure, Category = "Workshop|Economy")
    FText GetActiveJobTitle() const { return ActiveJobTitle; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Workshop|Economy", meta=(ClampMin="0"))
    int32 StartingBalance;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Economy")
    int32 Balance;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    bool bHasActiveJob;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    FText ActiveJobTitle;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workshop|Jobs")
    int32 ActiveJobReward;
};