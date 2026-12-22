#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUICombatNotice.generated.h"


UCLASS(BlueprintType)
class SCUICOMBATNOTICE_API USCUICombatNoticeTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUICombatNoticeTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Combat Notification"))
class SCUICOMBATNOTICE_API USCUICombatNotice : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUICombatNotice(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void NotifyCombat(FText Message, bool bEmphasize);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
