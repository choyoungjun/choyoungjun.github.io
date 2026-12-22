#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIEnemyHealth.generated.h"


UCLASS(BlueprintType)
class SCUIENEMYHEALTH_API USCUIEnemyHealthTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIEnemyHealthTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Enemy Health Bar"))
class SCUIENEMYHEALTH_API USCUIEnemyHealth : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIEnemyHealth(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void SetEnemyHealth(AActor* Enemy, float HealthRatio, FText Name, FVector WorldOffset);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
