#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIBossEncounter.generated.h"


UCLASS(BlueprintType)
class SCUIBOSSENCOUNTER_API USCUIBossEncounterTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIBossEncounterTheme();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSCUIBossStarted,AActor*,BossActor);

UCLASS(Blueprintable,meta=(DisplayName="SCUI Boss Encounter"))
class SCUIBOSSENCOUNTER_API USCUIBossEncounter : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIBossEncounter(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void SetBossHealth(AActor* Boss, float HealthRatio, FText BossName);

    UPROPERTY(BlueprintAssignable,Category="Combat UI")
    FSCUIBossStarted OnBossStarted;

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void UpdateActiveBoss(AActor* Boss, float HealthRatio);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
    virtual void UpdateLayer(float Dt) override;
private:
    float Outside=0, PollTime=0;
};

