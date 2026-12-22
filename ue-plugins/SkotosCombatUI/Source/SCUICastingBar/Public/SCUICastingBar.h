#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUICastingBar.generated.h"


UCLASS(BlueprintType)
class SCUICASTINGBAR_API USCUICastingBarTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUICastingBarTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Skill Casting Bar"))
class SCUICASTINGBAR_API USCUICastingBar : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUICastingBar(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void StartCast(FName CastId, FText SkillName, float TotalSeconds, float RemainingSeconds);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
