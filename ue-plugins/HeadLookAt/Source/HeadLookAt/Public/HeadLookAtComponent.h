#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HeadLookAtComponent.generated.h"

class USkeletalMeshComponent;

UCLASS(ClassGroup=(Animation), meta=(BlueprintSpawnableComponent))
class HEADLOOKAT_API UHeadLookAtComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At")
    FName HeadBone = TEXT("head");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At")
    FName TargetSocket = TEXT("head");

    /** World space offset, in cm. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At")
    FVector TargetOffset = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="0",ClampMax="179"))
    float MaxYaw = 70.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="0",ClampMax="89"))
    float MaxPitchUp = 35.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="0",ClampMax="89"))
    float MaxPitchDown = 25.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="0"))
    float ReentryMargin = 5.f;

    /** Degrees per second. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="1"))
    float TrackSpeed = 240.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Head Look At", meta=(ClampMin="1"))
    float ReturnSpeed = 160.f;

    UFUNCTION(BlueprintCallable, Category="Head Look At")
    void SetLookAtTarget(AActor* NewTarget);

    /** Call once per frame in Event Blueprint Update Animation on the game thread. */
    UFUNCTION(BlueprintCallable, Category="Head Look At")
    void UpdateHeadLookAt(USkeletalMeshComponent* Mesh, float DeltaSeconds,
        FVector& LookAtLocation, float& Alpha, bool& bTracking);

private:
    TWeakObjectPtr<AActor> Target;
    FVector2D Angles = FVector2D::ZeroVector;
    bool bOutside = false;
};
