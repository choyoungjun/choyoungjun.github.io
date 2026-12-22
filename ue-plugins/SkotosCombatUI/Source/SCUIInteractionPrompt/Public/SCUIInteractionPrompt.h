#pragma once

#include "CoreMinimal.h"
#include "SCUILayer.h"
#include "SCUIInteractionPrompt.generated.h"


UCLASS(BlueprintType)
class SCUIINTERACTIONPROMPT_API USCUIInteractionPromptTheme : public USCUITheme
{
    GENERATED_BODY()
public:
    USCUIInteractionPromptTheme();
};

UCLASS(Blueprintable,meta=(DisplayName="SCUI Interaction Prompt"))
class SCUIINTERACTIONPROMPT_API USCUIInteractionPrompt : public USCUILayer
{
    GENERATED_BODY()
public:
    USCUIInteractionPrompt(const FObjectInitializer& Init);

    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void ShowPrompt(FText Action, FText KeyName, float HoldRatio, UTexture2D* Icon);
protected:
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const override;
};
