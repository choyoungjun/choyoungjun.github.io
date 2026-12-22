#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUILowHealth.generated.h"


UCLASS(BlueprintType)
class SCUILOWHEALTH_API USCUILowHealthTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUILowHealthTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Low Health Warning"))
class SCUILOWHEALTH_API USCUILowHealth : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUILowHealth(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void UpdateHealth(float HealthRatio);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
