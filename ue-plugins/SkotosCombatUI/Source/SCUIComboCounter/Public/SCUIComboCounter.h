#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIComboCounter.generated.h"


UCLASS(BlueprintType)
class SCUICOMBOCOUNTER_API USCUIComboCounterTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIComboCounterTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Combo Counter"))
class SCUICOMBOCOUNTER_API USCUIComboCounter : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIComboCounter(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void AddCombo(int32 Hits, FText Rank);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
