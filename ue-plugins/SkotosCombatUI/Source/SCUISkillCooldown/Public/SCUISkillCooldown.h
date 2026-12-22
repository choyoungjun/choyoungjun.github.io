#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUISkillCooldown.generated.h"


UCLASS(BlueprintType)
class SCUISKILLCOOLDOWN_API USCUISkillCooldownTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUISkillCooldownTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Skill Cooldown"))
class SCUISKILLCOOLDOWN_API USCUISkillCooldown : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUISkillCooldown(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void SetSkill(FName SkillId, float TotalSeconds, float RemainingSeconds, int32 Charges, UTexture2D* Icon);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
    virtual void UpdateLayer(float Dt) override;
};
