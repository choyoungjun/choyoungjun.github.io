#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ScreenTargetIndicatorComponent.generated.h"

class ULocalPlayer;
class UGameViewportClient;
class SWidget;
class AActor;
class SScreenTargetLayer;

UCLASS(ClassGroup=(UI),meta=(BlueprintSpawnableComponent,DisplayName="Screen Target Indicator"))
class SCREENTARGETINDICATOR_API UScreenTargetIndicatorComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UScreenTargetIndicatorComponent();

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    bool bShowMarker = true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    bool bShowDistance = true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    bool bShowOffscreen = true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    FLinearColor IndicatorColor = FLinearColor::White;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    FLinearColor ArrowColor = FLinearColor(0.72f,0.78f,1.f,1.f);

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI",meta=(ClampMin="0.4",ClampMax="3"))
    float MarkerScale = 1.f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI",meta=(ClampMin="0"))
    float EdgePadding = 14.f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target UI")
    FVector WorldOffset = FVector::ZeroVector;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Target UI")
    int32 ZOrder = 10;

    /** Development only. Create a fixed point ahead of the pawn at first local possession. */
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Target UI|Test")
    bool bTestOnStart = false;

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void SetTargetLocation(FVector WorldLocation);

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void SetTargetActor(AActor* NewTarget);

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void ClearTarget();

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void SetIndicatorColor(FLinearColor Color);

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void ShowIndicator();

    UFUNCTION(BlueprintCallable,Category="Target UI")
    void HideIndicator();

    UFUNCTION(BlueprintPure,Category="Target UI")
    bool GetTargetLocation(FVector& Location) const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void OnUnregister() override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
private:
    friend class SScreenTargetLayer;
    void DetachLayer();
    void SyncLayer();
    TWeakObjectPtr<AActor> TrackedActor;
    TWeakObjectPtr<ULocalPlayer> Player;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SWidget> Layer;
    FVector Point = FVector::ZeroVector;
    bool bHasPoint = false;
    bool bConfigured = false;
};
