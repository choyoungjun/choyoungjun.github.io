#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Components/Widget.h"
#include "UITutorialSubsystem.generated.h"

class UButton;
class SGuideMask;
class UGameViewportClient;

USTRUCT(BlueprintType)
struct UITUTORIAL_API FUITutorialStep
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    TObjectPtr<UWidget> Target = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    FText Hint;

    /** Advance on the real UButton click. Other widgets require Advance Tutorial. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tutorial")
    bool bAdvanceOnClick = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUITutorialStepEvent, int32, StepIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUITutorialEndEvent, bool, bCompleted);

/** Single shared screen overlay per game instance. */
UCLASS()
class UITUTORIAL_API UUITutorialSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable, Category="UI Tutorial")
    FUITutorialStepEvent OnStepStarted;

    UPROPERTY(BlueprintAssignable, Category="UI Tutorial")
    FUITutorialEndEvent OnTutorialEnded;

    UPROPERTY(BlueprintReadWrite, Category="UI Tutorial")
    FLinearColor MaskColor = FLinearColor(0.005f,0.012f,0.03f,0.76f);

    UPROPERTY(BlueprintReadWrite, Category="UI Tutorial")
    FLinearColor FocusColor = FLinearColor(0.12f,1.f,0.72f,1.f);

    UPROPERTY(BlueprintReadWrite, Category="UI Tutorial")
    int32 ZOrder = 10000;

    UFUNCTION(BlueprintCallable, Category="UI Tutorial")
    bool ShowTutorial(UWidget* Target, FText Hint, bool bAdvanceOnClick = true);

    UFUNCTION(BlueprintCallable, Category="UI Tutorial")
    bool StartTutorial(const TArray<FUITutorialStep>& Steps);

    UFUNCTION(BlueprintCallable, Category="UI Tutorial")
    void AdvanceTutorial();

    UFUNCTION(BlueprintCallable, Category="UI Tutorial")
    void StopTutorial();

    UFUNCTION(BlueprintPure, Category="UI Tutorial")
    int32 GetTutorialIndex() const { return Index; }

    virtual void Deinitialize() override;
private:
    UFUNCTION()
    void HandleButton();

    UPROPERTY(Transient)
    TArray<FUITutorialStep> Queue;
    TWeakObjectPtr<UButton> Bound;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakObjectPtr<UWorld> StartWorld;
    TSharedPtr<SGuideMask> Mask;
    int32 Index = INDEX_NONE;
    bool Pending = false;
    bool Starting = false;
    bool Ending = false;
    float Missing = 0.f;
    FTSTicker::FDelegateHandle Timer;
    void Present();
    void Unbind();
    void Finish(bool Completed);
    bool Poll(float Dt);
};

