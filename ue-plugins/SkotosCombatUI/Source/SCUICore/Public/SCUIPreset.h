#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIPreset.generated.h"

USTRUCT(BlueprintType)
struct SCUICORE_API FSCUISlot
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    TSubclassOf<USCUILayer> WidgetClass;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    TObjectPtr<USCUITheme> Theme;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    int32 ZOrder=10;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    bool bEnabled=true;
};

/** Optional setup for groups of layers. Created widgets belong to the player, never to the asset. */
UCLASS(BlueprintType)
class SCUICORE_API USCUIPreset : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Combat UI")
    TMap<FName,FSCUISlot> Slots;

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    TMap<FName,USCUILayer*> CreateCombatLayers(APlayerController* Player) const;

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void RemoveCombatLayers(const TMap<FName,USCUILayer*>& Layers) const;
};
