#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "RedDotSubsystem.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "RedDotComponent.generated.h"

class SBox;
class STextBlock;

UCLASS(meta=(DisplayName="Red Dot"))
class SKOTOSREDDOT_API URedDotComponent : public UWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Red Dot")
    FGameplayTag WatchedTag;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Red Dot")
    bool bIncludeChildren = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Red Dot")
    bool bShowNumber = false;

    UPROPERTY(EditAnywhere, Category="Red Dot", meta=(ClampMin="1"))
    int32 MaxNumber = 99;

    UPROPERTY(EditAnywhere, Category="Red Dot", meta=(ClampMin="2"))
    float Diameter = 18.f;

    UPROPERTY(EditAnywhere, Category="Red Dot")
    FLinearColor BadgeColor = FLinearColor(0.94f, 0.025f, 0.055f, 1.f);

    UPROPERTY(EditAnywhere, Category="Red Dot")
    FLinearColor TextColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, Category="Red Dot", meta=(ClampMin="0"))
    int32 PreviewCount = 3;

    UFUNCTION(BlueprintCallable, Category="Red Dot")
    void WatchRedDot(FGameplayTag Tag, bool bWatchChildren = true);

    virtual void SynchronizeProperties() override;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
    virtual const FText GetPaletteCategory() override;
#endif
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    UFUNCTION()
    void HandleChange(FGameplayTag Tag, int32 Total);
    void Refresh();
    void UnbindModel();
    TWeakObjectPtr<URedDotSubsystem> Model;
    TSharedPtr<SBox> Badge;
    TSharedPtr<STextBlock> Label;
    FSlateRoundedBoxBrush Background{FLinearColor::White, 100.f};
};
