#include "WorldDirectionDecalComponent.h"
#include "WorldDirectionDecalMath.h"

#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogWorldDirectionDecal, Log, All);

namespace
{
    const TCHAR* DefaultMaterialPath =
        TEXT("/WorldDirectionDecal/Materials/M_WorldDirectionDecal.M_WorldDirectionDecal");
    const FName ColorParam(TEXT("IndicatorColor"));
    const FName OpacityParam(TEXT("IndicatorOpacity"));
    const FName RingOpacityParam(TEXT("RingOpacity"));
    const FName RingWidthParam(TEXT("RingWidth"));
    const FName ArcAngleParam(TEXT("ArcAngleDegrees"));
    const FName EmissiveParam(TEXT("EmissiveStrength"));
}

UWorldDirectionDecalComponent::UWorldDirectionDecalComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
    SetIsReplicatedByDefault(false);
}

void UWorldDirectionDecalComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!bVisibilityExplicitlySet)
    {
        bVisibilityRequested = bStartVisible;
    }
    SetComponentTickInterval(FMath::Max(0.0f, UpdateInterval));
    UpdateTickState();
    RefreshTracking();
}

void UWorldDirectionDecalComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    SetComponentTickEnabled(false);
    DestroyDecal();
    Super::EndPlay(EndPlayReason);
}

void UWorldDirectionDecalComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
    DestroyDecal();
    Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UWorldDirectionDecalComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    RefreshTracking();
}

void UWorldDirectionDecalComponent::SetTargetLocation(FVector WorldLocation)
{
    if (WorldLocation.ContainsNaN())
    {
        ClearTarget();
        return;
    }
    TargetActor.Reset();
    TargetLocation = WorldLocation;
    TargetType = EWorldDirectionTargetType::WorldLocation;
    UpdateTickState();
    RefreshTracking();
}

void UWorldDirectionDecalComponent::SetTargetActor(AActor* NewTarget)
{
    if (!IsValid(NewTarget) || NewTarget == GetOwner())
    {
        ClearTarget();
        return;
    }
    TargetActor = NewTarget;
    TargetType = EWorldDirectionTargetType::Actor;
    UpdateTickState();
    RefreshTracking();
}

void UWorldDirectionDecalComponent::ClearTarget()
{
    TargetActor.Reset();
    TargetLocation = FVector::ZeroVector;
    TargetType = EWorldDirectionTargetType::None;
    SetDecalVisible(false);
    UpdateTickState();
}

void UWorldDirectionDecalComponent::ShowIndicator()
{
    bVisibilityExplicitlySet = true;
    bVisibilityRequested = true;
    bWarnedAboutMaterial = false;
    UpdateTickState();
    RefreshTracking();
}

void UWorldDirectionDecalComponent::HideIndicator()
{
    bVisibilityExplicitlySet = true;
    bVisibilityRequested = false;
    SetDecalVisible(false);
    UpdateTickState();
}

void UWorldDirectionDecalComponent::SetIndicatorColor(FLinearColor NewColor)
{
    IndicatorColor = NewColor;
    ApplyAppearance();
}

void UWorldDirectionDecalComponent::SetIndicatorOpacity(float NewOpacity)
{
    IndicatorOpacity = FMath::Clamp(NewOpacity, 0.0f, 1.0f);
    ApplyAppearance();
}

void UWorldDirectionDecalComponent::SetIndicatorRadius(float NewRadius)
{
    Radius = FMath::Max(1.0f, NewRadius);
    ApplySize();
}

void UWorldDirectionDecalComponent::SetIndicatorArcAngle(float NewArcAngle)
{
    ArcAngleDegrees = FMath::Clamp(NewArcAngle, 5.0f, 180.0f);
    ApplyAppearance();
}

void UWorldDirectionDecalComponent::SetIndicatorMaterial(UMaterialInterface* NewMaterial)
{
    if (IndicatorMaterial == NewMaterial && MID)
    {
        return;
    }
    IndicatorMaterial = NewMaterial;
    bWarnedAboutMaterial = false;
    DestroyDecal();
    UpdateTickState();
    RefreshTracking();
}

EWorldDirectionTargetType UWorldDirectionDecalComponent::GetTargetType() const
{
    return TargetType == EWorldDirectionTargetType::Actor && !TargetActor.IsValid()
        ? EWorldDirectionTargetType::None : TargetType;
}

bool UWorldDirectionDecalComponent::IsIndicatorVisible() const
{
    return IsValid(Decal) && Decal->IsVisible();
}

bool UWorldDirectionDecalComponent::GetTargetLocation(FVector& OutLocation) const
{
    OutLocation = FVector::ZeroVector;
    if (TargetType == EWorldDirectionTargetType::WorldLocation)
    {
        OutLocation = TargetLocation;
        return true;
    }
    if (TargetType == EWorldDirectionTargetType::Actor)
    {
        if (const AActor* Actor = TargetActor.Get())
        {
            OutLocation = Actor->GetActorLocation();
            return true;
        }
    }
    return false;
}

UMaterialInstanceDynamic* UWorldDirectionDecalComponent::GetIndicatorMID() const
{
    return MID.Get();
}

bool UWorldDirectionDecalComponent::CanRenderLocally() const
{
    const UWorld* World = GetWorld();
    if (!World || World->GetNetMode() == NM_DedicatedServer || !IsValid(GetOwner()))
    {
        return false;
    }

    if (bOnlyLocallyControlled)
    {
        const APawn* Pawn = Cast<APawn>(GetOwner());
        return Pawn && Pawn->IsLocallyControlled();
    }
    return true;
}

bool UWorldDirectionDecalComponent::EnsureDecal()
{
    if (IsValid(Decal) && IsValid(MID))
    {
        return true;
    }
    if (bWarnedAboutMaterial)
    {
        return false;
    }

    UMaterialInterface* Source = IndicatorMaterial.Get();
    // Editor convenience only: assign the asset to a component/Blueprint for a hard cook reference.
    if (!Source)
    {
        Source = LoadObject<UMaterialInterface>(nullptr, DefaultMaterialPath, nullptr, LOAD_NoWarn);
    }
    if (!IsValid(Source) || !Source->GetMaterial() ||
        Source->GetMaterial()->MaterialDomain != MD_DeferredDecal)
    {
        UE_LOG(LogWorldDirectionDecal, Warning,
            TEXT("%s: Assign a Deferred Decal material. Generate the default with WorldDirectionDecal.CreateMaterial."),
            *GetNameSafe(GetOwner()));
        bWarnedAboutMaterial = true;
        UpdateTickState();
        return false;
    }

    AActor* Owner = GetOwner();
    Decal = NewObject<UDecalComponent>(Owner, NAME_None, RF_Transient);
    MID = UMaterialInstanceDynamic::Create(Source, this);
    if (!IsValid(Decal) || !IsValid(MID))
    {
        DestroyDecal();
        return false;
    }

    Decal->SetMobility(EComponentMobility::Movable);
    Decal->SetAbsolute(true, true, true);
    Decal->SetVisibility(false);
    Decal->SetWorldScale3D(FVector::OneVector);
    Decal->SetIsReplicated(false);
    Decal->SetDecalMaterial(MID.Get());
    Decal->SetSortOrder(SortOrder);
    Decal->SetFadeScreenSize(FMath::Max(0.0f, FadeScreenSize));
    ApplySize();
    ApplyAppearance();
    Decal->RegisterComponent();
    return true;
}

void UWorldDirectionDecalComponent::DestroyDecal()
{
    if (IsValid(Decal))
    {
        Decal->DestroyComponent();
    }
    Decal = nullptr;
    MID = nullptr;
}

void UWorldDirectionDecalComponent::ApplyAppearance()
{
    if (IsValid(MID))
    {
        MID->SetVectorParameterValue(ColorParam, IndicatorColor);
        MID->SetScalarParameterValue(OpacityParam,
            FMath::Clamp(IndicatorOpacity, 0.0f, 1.0f) * FMath::Clamp(IndicatorColor.A, 0.0f, 1.0f));
        MID->SetScalarParameterValue(RingOpacityParam, FMath::Clamp(RingOpacity, 0.0f, 1.0f));
        MID->SetScalarParameterValue(RingWidthParam, FMath::Clamp(RingWidth, 0.01f, 0.3f));
        MID->SetScalarParameterValue(ArcAngleParam, FMath::Clamp(ArcAngleDegrees, 5.0f, 180.0f));
        MID->SetScalarParameterValue(EmissiveParam, FMath::Max(0.0f, EmissiveStrength));
    }
}

void UWorldDirectionDecalComponent::ApplySize()
{
    if (IsValid(Decal))
    {
        Decal->DecalSize = FVector(FMath::Max(1.0f, ProjectionHalfDepth),
            FMath::Max(1.0f, Radius), FMath::Max(1.0f, Radius));
        Decal->UpdateBounds();
        Decal->MarkRenderStateDirty();
    }
}

void UWorldDirectionDecalComponent::SetDecalVisible(bool bVisible)
{
    if (IsValid(Decal) && Decal->IsVisible() != bVisible)
    {
        Decal->SetVisibility(bVisible);
    }
}

void UWorldDirectionDecalComponent::UpdateTickState()
{
    const UWorld* World = GetWorld();
    const bool bShouldTick = HasBegunPlay() && bVisibilityRequested && !bWarnedAboutMaterial &&
        GetTargetType() != EWorldDirectionTargetType::None &&
        World && World->GetNetMode() != NM_DedicatedServer;
    SetComponentTickEnabled(bShouldTick);
}

FVector UWorldDirectionDecalComponent::GetFootLocation() const
{
    FVector Feet = GetOwner()->GetActorLocation();
    if (bUseCharacterFeet)
    {
        if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
        {
            if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
            {
                Feet = Capsule->GetComponentLocation() -
                    Capsule->GetUpVector() * Capsule->GetScaledCapsuleHalfHeight();
            }
        }
    }
    Feet.Z += FootOffsetZ;
    return Feet;
}

void UWorldDirectionDecalComponent::RefreshTracking()
{
    if (!HasBegunPlay() || !bVisibilityRequested || !CanRenderLocally())
    {
        SetDecalVisible(false);
        return;
    }

    FVector Destination;
    if (!GetTargetLocation(Destination))
    {
        ClearTarget();
        return;
    }

    const FVector Feet = GetFootLocation();
    const FVector Delta = Destination - Feet;
    const double Tolerance = FMath::Max(0.0f, ArrivalTolerance);
    if (Delta.SizeSquared2D() <= Tolerance * Tolerance)
    {
        // Keep tracking: if target moves away, the indicator becomes visible again.
        SetDecalVisible(false);
        return;
    }

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WorldDirectionDecalGround), false, GetOwner());
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit,
        Feet + FVector::UpVector * FMath::Max(0.0f, TraceUp),
        Feet - FVector::UpVector * FMath::Max(1.0f, TraceDown),
        GroundTraceChannel, Params);

    const double MinGroundZ = FMath::Cos(FMath::DegreesToRadians(
        FMath::Clamp(MaxGroundSlopeDegrees, 0.0f, 89.0f)));
    const bool bValidGround = bHit && !Hit.bStartPenetrating && Hit.ImpactNormal.Z >= MinGroundZ;
    if (!bValidGround && bRequireGroundHit)
    {
        SetDecalVisible(false);
        return;
    }

    const FVector Position = bValidGround ? Hit.ImpactPoint : Feet;
    const FVector Normal = bValidGround && bAlignToGround ?
        Hit.ImpactNormal.GetSafeNormal() : FVector::UpVector;

    FQuat Rotation;
    if (!WorldDirectionDecalMath::TryMakeRotation(Delta, Normal, RotationOffsetDegrees, Rotation))
    {
        SetDecalVisible(false);
        return;
    }

    if (EnsureDecal())
    {
        Decal->SetWorldLocationAndRotation(Position + Normal * GroundOffset, Rotation);
        SetDecalVisible(true);
    }
}
