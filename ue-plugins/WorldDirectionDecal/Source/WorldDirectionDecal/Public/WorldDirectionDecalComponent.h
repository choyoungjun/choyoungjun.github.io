#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "WorldDirectionDecalComponent.generated.h"

class AActor;
class UDecalComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EWorldDirectionTargetType : uint8
{
    None,
    WorldLocation,
    Actor
};

/**
 * Client-side ground direction indicator. Does not perform movement or hit detection.
 * Add one to a Character or Actor and set a world target or actor target.
 */
UCLASS(ClassGroup=(Rendering), meta=(BlueprintSpawnableComponent, DisplayName="World Direction Decal"))
class WORLDDIRECTIONDECAL_API UWorldDirectionDecalComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWorldDirectionDecalComponent();

    /** Assign generated M_WorldDirectionDecal here (hard reference for cooking). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance")
    TObjectPtr<UMaterialInterface> IndicatorMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance")
    FLinearColor IndicatorColor = FLinearColor(0.05f, 0.85f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="0", ClampMax="1"))
    float IndicatorOpacity = 1.0f;

    /** Decal square half extent in cm. Visible shape fits inside it. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="1", Units="cm"))
    float Radius = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="0", ClampMax="1"))
    float RingOpacity = 0.22f;

    /** Width of the dim ring as a fraction of Radius. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="0.01", ClampMax="0.3"))
    float RingWidth = 0.065f;

    /** Total angular width of the highlighted arc. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="5", ClampMax="180", Units="deg"))
    float ArcAngleDegrees = 70.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="0"))
    float EmissiveStrength = 0.6f;

    /** Template material points towards +V / local Y at zero offset. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(Units="deg"))
    float RotationOffsetDegrees = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance")
    int32 SortOrder = 10;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Appearance", meta=(ClampMin="0"))
    float FadeScreenSize = 0.01f;

    /** Half of the projection depth. Keep shallow to avoid projecting on bodies/walls. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(ClampMin="1", Units="cm"))
    float ProjectionHalfDepth = 25.0f;

    /** Use capsule bottom for Character owners. Other Actors use their origin. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground")
    bool bUseCharacterFeet = true;

    /** World-space vertical offset added to the calculated foot position. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(Units="cm"))
    float FootOffsetZ = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground")
    TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Visibility;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(ClampMin="0", Units="cm"))
    float TraceUp = 35.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(ClampMin="1", Units="cm"))
    float TraceDown = 140.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(ClampMin="0", ClampMax="89", Units="deg"))
    float MaxGroundSlopeDegrees = 60.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground")
    bool bAlignToGround = true;

    /** Hide instead of projecting at the foot position when no acceptable ground hit exists. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground")
    bool bRequireGroundHit = true;

    /** Position slightly above the sampled ground, along the ground normal. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Ground", meta=(Units="cm"))
    float GroundOffset = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Tracking", meta=(ClampMin="0", Units="cm"))
    float ArrivalTolerance = 20.0f;

    /** 0 = every frame. Nonzero = maximum tracking frequency (seconds). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Tracking", meta=(ClampMin="0", Units="s"))
    float UpdateInterval = 0.0f;

    /** If true, only the locally controlled Pawn can render this indicator. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Tracking")
    bool bOnlyLocallyControlled = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Direction Decal|Tracking")
    bool bStartVisible = true;

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetTargetLocation(FVector WorldLocation);

    /** Tracks Actor location. Passing null clears the target. */
    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetTargetActor(AActor* NewTarget);

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void ClearTarget();

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void ShowIndicator();

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void HideIndicator();

    /** NewColor is linear RGB. Alpha multiplies the indicator opacity. */
    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetIndicatorColor(FLinearColor NewColor);

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetIndicatorOpacity(float NewOpacity);

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetIndicatorRadius(float NewRadius);

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetIndicatorArcAngle(float NewArcAngle);

    UFUNCTION(BlueprintCallable, Category="Direction Decal")
    void SetIndicatorMaterial(UMaterialInterface* NewMaterial);

    UFUNCTION(BlueprintPure, Category="Direction Decal")
    EWorldDirectionTargetType GetTargetType() const;

    UFUNCTION(BlueprintPure, Category="Direction Decal")
    bool IsIndicatorVisible() const;

    /** Returns the last requested target if it is still valid. */
    UFUNCTION(BlueprintPure, Category="Direction Decal")
    bool GetTargetLocation(FVector& OutLocation) const;

    /** Optional access to the MID for additional project-specific parameters. */
    UFUNCTION(BlueprintPure, Category="Direction Decal")
    UMaterialInstanceDynamic* GetIndicatorMID() const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UDecalComponent> Decal;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MID;

    UPROPERTY(Transient)
    TWeakObjectPtr<AActor> TargetActor;

    FVector TargetLocation = FVector::ZeroVector;
    EWorldDirectionTargetType TargetType = EWorldDirectionTargetType::None;
    bool bVisibilityRequested = true;
    bool bVisibilityExplicitlySet = false;
    bool bWarnedAboutMaterial = false;

    bool CanRenderLocally() const;
    bool EnsureDecal();
    void DestroyDecal();
    void ApplyAppearance();
    void ApplySize();
    void RefreshTracking();
    void UpdateTickState();
    void SetDecalVisible(bool bVisible);
    FVector GetFootLocation() const;
};
