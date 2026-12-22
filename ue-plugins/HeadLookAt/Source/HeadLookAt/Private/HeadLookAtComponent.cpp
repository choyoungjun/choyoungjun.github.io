#include "HeadLookAtComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GazeLimits.h"

void UHeadLookAtComponent::SetLookAtTarget(AActor* NewTarget)
{
    if (Target.Get() != NewTarget)
    {
        Target = NewTarget;
        bOutside = false;
    }
}

void UHeadLookAtComponent::UpdateHeadLookAt(USkeletalMeshComponent* Mesh, float DeltaSeconds,
    FVector& LookAtLocation, float& Alpha, bool& bTracking)
{
    Alpha = 0.f;
    bTracking = false;
    LookAtLocation = FVector::ZeroVector;
    AActor* OwnerActor = GetOwner();
    if (!IsValid(OwnerActor) || !IsValid(Mesh) || !Mesh->DoesSocketExist(HeadBone))
    {
        Angles = FVector2D::ZeroVector;
        bOutside = false;
        return;
    }

    const FVector Origin = Mesh->GetSocketLocation(HeadBone);
    const FQuat Frame = OwnerActor->GetActorQuat();
    FVector2D Goal = FVector2D::ZeroVector;
    AActor* Other = Target.Get();
    if (Other && Other != OwnerActor)
    {
        const ACharacter* Character = Cast<ACharacter>(Other);
        const USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
        const FVector Point = IsValid(Body) && Body->DoesSocketExist(TargetSocket)
            ? Body->GetSocketLocation(TargetSocket) : (Character ? Character->GetPawnViewLocation() : Other->GetActorLocation());
        const FVector Local = Frame.UnrotateVector(Point + TargetOffset - Origin);
        if (Local.SizeSquared() > 1.0)
        {
            const FRotator Aim = Local.Rotation();
            bTracking = HeadGaze::Accept(Aim.Yaw, Aim.Pitch, MaxYaw, MaxPitchUp, MaxPitchDown, ReentryMargin, bOutside);
            if (bTracking)
            {
                Goal = FVector2D(Aim.Yaw, Aim.Pitch);
            }
        }
    }
    const double Step = FMath::Max(0.f, DeltaSeconds) * FMath::Max(1.f, bTracking ? TrackSpeed : ReturnSpeed);
    const FVector2D Diff = Goal - Angles;
    const double Length = Diff.Size();
    Angles = Length <= Step || Length < 1.e-6 ? Goal : Angles + Diff * (Step / Length);
    // Project far enough to keep small differences between cached and live head poses negligible.
    LookAtLocation = Origin + Frame.RotateVector(FRotator(Angles.Y, Angles.X, 0).Vector()) * 10000.0;
    Alpha = 1.f;
}
