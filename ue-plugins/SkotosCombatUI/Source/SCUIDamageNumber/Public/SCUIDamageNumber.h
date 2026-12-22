#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIDamageNumber.generated.h"


UCLASS(BlueprintType)
class SCUIDAMAGENUMBER_API USCUIDamageNumberTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIDamageNumberTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Damage Number"))
class SCUIDAMAGENUMBER_API USCUIDamageNumber : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIDamageNumber(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void ShowDamage(FVector WorldPoint, FText Value, bool bCritical);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
