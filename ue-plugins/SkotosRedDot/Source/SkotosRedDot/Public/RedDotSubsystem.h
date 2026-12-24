#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "RedDotSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRedDotChanged, FGameplayTag, Tag, int32, Total);

UCLASS(BlueprintType)
class SKOTOSREDDOT_API URedDotSubsystem : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable, Category="Red Dot")
    FRedDotChanged OnRedDotChanged;

    /** Replace only the value owned directly by Tag. */
    UFUNCTION(BlueprintCallable, Category="Red Dot")
    void SetRedDotCount(FGameplayTag Tag, int32 Count);

    UFUNCTION(BlueprintCallable, Category="Red Dot")
    void AddRedDotCount(FGameplayTag Tag, int32 Delta = 1);

    UFUNCTION(BlueprintPure, Category="Red Dot")
    int32 GetRedDotCount(FGameplayTag Tag, bool bIncludeChildren = true) const;

    UFUNCTION(BlueprintCallable, Category="Red Dot")
    void ClearRedDot(FGameplayTag Tag, bool bIncludeChildren = false);

    UFUNCTION(BlueprintCallable, Category="Red Dot")
    void ResetRedDots();

private:
    TMap<FGameplayTag, int32> Direct;
    TMap<FGameplayTag, int64> Totals;
    TArray<FGameplayTag> Pending;
    bool bDispatching = false;
    void Apply(FGameplayTag Tag, int32 Value);
    void Dispatch();
};
