#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIBuffDebuff.generated.h"


UCLASS(BlueprintType)
class SCUIBUFFDEBUFF_API USCUIBuffDebuffTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIBuffDebuffTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Buff & Debuff UI"))
class SCUIBUFFDEBUFF_API USCUIBuffDebuff : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIBuffDebuff(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void SetStatus(FName StatusId, FText Name, UTexture2D* Icon, int32 Stacks, float Seconds, bool bDebuff);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
