#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SkotosAutoQA.generated.h"

USTRUCT(BlueprintType)
struct SKOTOSAUTOQA_API FAutoQAStep
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QA")
    FGameplayTag Action;
    /** Map name, or payload for a custom action. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QA")
    FString Argument;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QA")
    FKey Key;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QA", meta=(ClampMin="0"))
    float Duration = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QA", meta=(ClampMin="0.1"))
    float Timeout = 60.f;
};

UCLASS(BlueprintType)
class SKOTOSAUTOQA_API UAutoQAScenario : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="QA")
    TArray<FAutoQAStep> Steps;
    UPROPERTY(EditAnywhere, Category="QA", meta=(ClampMin="0.1"))
    float StuckSeconds = 3.f;
    UPROPERTY(EditAnywhere, Category="QA", meta=(ClampMin="1"))
    float MinMoveCm = 10.f;
    UPROPERTY(EditAnywhere, Category="QA", meta=(ClampMin="0"))
    float MinFPS = 20.f;
    UPROPERTY(EditAnywhere, Category="QA", meta=(ClampMin="1"))
    float LowFPSSeconds = 5.f;
    /** Zero disables working set growth alerts. */
    UPROPERTY(EditAnywhere, Category="QA", meta=(ClampMin="0"))
    float GrowthMB = 512.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FQAActionRequest, int32, RequestId, FAutoQAStep, Step);

UCLASS()
class SKOTOSAUTOQA_API USkotosAutoQASubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UPROPERTY(BlueprintAssignable, Category="AutoQA")
    FQAActionRequest OnAction;
    UFUNCTION(BlueprintPure, Category="AutoQA")
    bool IsQARunning() const { return bRunning; }
    UFUNCTION(BlueprintCallable, Category="AutoQA")
    void CompleteAction(int32 RequestId, bool bSuccess, FString Detail);
    UFUNCTION(BlueprintCallable, Category="AutoQA")
    void ReportIssue(FGameplayTag Issue, FString Detail);
private:
    UPROPERTY(Transient)
    TObjectPtr<UAutoQAScenario> Plan;
    FTSTicker::FDelegateHandle Handle;
    TWeakObjectPtr<APlayerController> KeyOwner;
    FKey HeldKey;
    FString Dir;
    FRandomStream Random;
    int32 Index=0, Cycle=0, Limit=0, Serial=0, Frames=0;
    double Started=0, Sample=0, LastMove=0, BaseMB=-1, LowTime=0;
    float FPS=0, MB=0;
    bool bRunning=false, bNew=true, bSent=false, bLow=false;
    FVector Origin=FVector::ZeroVector, Direction=FVector::ZeroVector;
    bool Tick(float Delta);
    void Record(const FString& Type, const FString& Code, const FString& Detail=FString());
    void Finish(bool bOk, const FString& Why);
    void Fail(const FString& Code, const FString& Why);
    void Release();
};
