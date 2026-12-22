#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIDamageDirection.generated.h"


UCLASS(BlueprintType)
class SCUIDAMAGEDIRECTION_API USCUIDamageDirectionTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIDamageDirectionTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Damage Direction Indicator"))
class SCUIDAMAGEDIRECTION_API USCUIDamageDirection : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIDamageDirection(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void ShowIncomingHit(FVector AttackerLocation);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
