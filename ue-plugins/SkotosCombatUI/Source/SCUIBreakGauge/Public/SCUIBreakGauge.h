#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIBreakGauge.generated.h"


UCLASS(BlueprintType)
class SCUIBREAKGAUGE_API USCUIBreakGaugeTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIBreakGaugeTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Break Gauge"))
class SCUIBREAKGAUGE_API USCUIBreakGauge : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIBreakGauge(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void SetBreakGauge(float Ratio, bool bBroken, FText Caption);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
