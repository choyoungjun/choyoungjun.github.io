#include "ScreenTargetIndicatorComponent.h"
#include "MarkerPlacement.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Styling/CoreStyle.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, ScreenTargetIndicator)

class SScreenTargetLayer final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SScreenTargetLayer) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, UScreenTargetIndicatorComponent* Source)
    {
        Component=Source;
        SetVisibility(EVisibility::HitTestInvisible);
        ForceVolatile(true);
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
        FSlateWindowElementList& List, int32 Base, const FWidgetStyle&, bool) const override
    {
        auto* C=Component.Get();
        FVector Target;
        if (!C || !C->bShowMarker || !C->GetTargetLocation(Target)) return Base;
        auto* LP=C->Player.Get();
        auto* VC=C->Viewport.Get();
        if (!LP || !VC || !VC->Viewport || !C->GetWorld()) return Base;
        auto* PC=LP->GetPlayerController(C->GetWorld());
        FSceneViewProjectionData View;
        if (!PC || !LP->GetProjectionData(VC->Viewport,View,INDEX_NONE)) return Base;

        const FVector4 Clip=View.ComputeViewProjectionMatrix().TransformFVector4(
            FVector4(Target+C->WorldOffset,1.0));
        const FVector2D Size=Geo.GetLocalSize();
        if (Size.X<80 || Size.Y<80 || Clip.ContainsNaN()) return Base;
        const FVector Origin=PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : View.ViewOrigin;
        const FString Label=C->bShowDistance ?
            FString::Printf(TEXT("%.1fm"),FVector::Dist(Origin,Target)*0.01) : FString();
        const float Scale=FMath::Min(FMath::Clamp(C->MarkerScale,0.4f,3.f),
            float(FMath::Min(Size.X,Size.Y)/130.0));
        const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(6,FMath::RoundToInt(14.f*Scale)));
        FVector2D TextSize=FVector2D::ZeroVector;
        if (!Label.IsEmpty())
        {
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            TextSize=FVector2D(Measure->Measure(Label,Font));
        }
        const double Pad=FMath::Max(0.f,C->EdgePadding);
        const double MX=Pad+FMath::Max(41.0*Scale,TextSize.X*0.5+3.0);
        const double MY=Pad+FMath::Max(41.0*Scale,23.0*Scale+TextSize.Y+3.0);
        const bool Behind=Clip.W<=0 || (!View.IsPerspectiveProjection() && Clip.Z>Clip.W);
        const auto R=ScreenTargetMath::Place(Clip.X,Clip.Y,Clip.W,Behind,Size.X/2,Size.Y/2,MX,MY);
        if (R.Edge && !C->bShowOffscreen) return Base;
        const FVector2f Center(float(Size.X/2+R.X),float(Size.Y/2+R.Y));
        const auto Paint=Geo.ToPaintGeometry();
        const FLinearColor Shadow(0.006f,0.008f,0.025f,C->IndicatorColor.A*0.85f);
        auto Stroke=[&](const TArray<FVector2f>& Points,FLinearColor Color,float Width)
        {
            FLinearColor Border=Shadow;
            Border.A=Color.A*0.72f;
            FSlateDrawElement::MakeLines(List,Base,Paint,Points,ESlateDrawEffect::None,Border,true,(Width+2.6f)*Scale);
            FSlateDrawElement::MakeLines(List,Base+1,Paint,Points,ESlateDrawEffect::None,Color,true,Width*Scale);
        };
        auto Diamond=[&](float Radius,FLinearColor Color,float Width)
        {
            const FVector2f X(Radius*Scale,0),Y(0,Radius*Scale);
            Stroke({Center-Y,Center+X,Center+Y,Center-X,Center-Y},Color,Width);
        };
        if (!R.Edge)
        {
            auto Outer=C->IndicatorColor;
            Outer.A*=0.48f;
            Diamond(19.f,Outer,1.f);
        }
        Diamond(13.f,C->IndicatorColor,2.7f);

        const FVector2f D(float(R.DX),float(R.DY));
        if (R.Edge)
        {
            const FVector2f N(-D.Y,D.X);
            auto At=[&](float Along,float Across)
            {
                return Center+(D*Along+N*Across)*Scale;
            };
            TArray<FVector2f> Arc;
            for (int32 I=-8; I<=8; ++I)
            {
                const float A=I*0.09f;
                Arc.Add(At(25.f*FMath::Cos(A),25.f*FMath::Sin(A)));
            }
            Stroke(Arc,C->ArrowColor,1.6f);
            Stroke({At(23,-6),At(36,0),At(23,6)},C->ArrowColor,2.5f);
            Stroke({At(25,0),At(34,0)},C->ArrowColor,3.f);
        }
        if (!Label.IsEmpty())
        {
            // Keep the text clear of the downward-facing pointer.
            const bool Above=R.Edge && D.Y>0.28f;
            const FVector2f Pos(Center.X-float(TextSize.X)*0.5f,
                Center.Y+(Above ? -22.f*Scale-float(TextSize.Y) : 22.f*Scale));
            auto Text=[&](int32 LayerId,FVector2f Offset,FLinearColor Color)
            {
                const auto G=Geo.ToPaintGeometry(FVector2f(TextSize),FSlateLayoutTransform(Pos+Offset));
                FSlateDrawElement::MakeText(List,LayerId,G,Label,Font,ESlateDrawEffect::None,Color);
            };
            Text(Base+2,FVector2f(1,1.5f),Shadow);
            Text(Base+3,FVector2f(0,0),C->IndicatorColor);
        }
        return Base+3;
    }
private:
    TWeakObjectPtr<UScreenTargetIndicatorComponent> Component;
};

UScreenTargetIndicatorComponent::UScreenTargetIndicatorComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    SetIsReplicatedByDefault(false);
}

void UScreenTargetIndicatorComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!Cast<APawn>(GetOwner()) && !Cast<APlayerController>(GetOwner()))
    {
        UE_LOG(LogTemp,Warning,TEXT("[ScreenTarget] Attach to the player Pawn or PlayerController. Owner: %s"),*GetNameSafe(GetOwner()));
        SetComponentTickEnabled(false);
        return;
    }
    SyncLayer();
}

void UScreenTargetIndicatorComponent::TickComponent(float DT,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(DT,Type,Fn);
    SyncLayer();
}

void UScreenTargetIndicatorComponent::SyncLayer()
{
    if (!GetWorld() || GetWorld()->GetNetMode()==NM_DedicatedServer || !bShowMarker)
    {
        DetachLayer();
        return;
    }
    APlayerController* PC=Cast<APlayerController>(GetOwner());
    if (APawn* Pawn=Cast<APawn>(GetOwner())) PC=Cast<APlayerController>(Pawn->GetController());
    ULocalPlayer* LP=IsValid(PC) ? PC->GetLocalPlayer() : nullptr;
    UGameViewportClient* VC=GetWorld()->GetGameViewport();
    if (!LP || !VC || !VC->Viewport || !FSlateApplication::IsInitialized())
    {
        DetachLayer();
        return;
    }
#if !UE_BUILD_SHIPPING
    if (!bConfigured && bTestOnStart && PC->GetPawn())
    {
        auto* P=PC->GetPawn();
        SetTargetLocation(P->GetActorLocation()+P->GetActorForwardVector()*3460.0);
    }
#endif
    if (!bHasPoint && !TrackedActor.IsValid()) { DetachLayer(); return; }
    if (Layer.IsValid() && Player.Get()==LP && Viewport.Get()==VC) return;
    DetachLayer();
    Player=LP;
    Viewport=VC;
    Layer=SNew(SScreenTargetLayer,this);
    VC->AddViewportWidgetForPlayer(LP,Layer.ToSharedRef(),ZOrder);
}

void UScreenTargetIndicatorComponent::DetachLayer()
{
    if (Layer.IsValid() && Viewport.IsValid() && Player.IsValid() && FSlateApplication::IsInitialized())
        Viewport->RemoveViewportWidgetForPlayer(Player.Get(),Layer.ToSharedRef());
    Layer.Reset();
    Viewport.Reset();
    Player.Reset();
}

void UScreenTargetIndicatorComponent::OnUnregister()
{
    DetachLayer();
    Super::OnUnregister();
}
void UScreenTargetIndicatorComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    DetachLayer();
    Super::EndPlay(Reason);
}
void UScreenTargetIndicatorComponent::SetTargetLocation(FVector WorldLocation)
{
    bConfigured=true;
    TrackedActor.Reset();
    Point=WorldLocation;
    bHasPoint=!Point.ContainsNaN();
}
void UScreenTargetIndicatorComponent::SetTargetActor(AActor* NewTarget)
{
    bConfigured=true;
    bHasPoint=false;
    TrackedActor=NewTarget;
}
void UScreenTargetIndicatorComponent::ClearTarget()
{
    bConfigured=true;
    bHasPoint=false;
    TrackedActor.Reset();
    DetachLayer();
}
bool UScreenTargetIndicatorComponent::GetTargetLocation(FVector& Location) const
{
    Location=FVector::ZeroVector;
    if (bHasPoint) { Location=Point; return true; }
    if (const auto* A=TrackedActor.Get()) { Location=A->GetActorLocation(); return true; }
    return false;
}
void UScreenTargetIndicatorComponent::SetIndicatorColor(FLinearColor Color)
{
    IndicatorColor=Color;
    ArrowColor=Color;
}
void UScreenTargetIndicatorComponent::ShowIndicator() { bShowMarker=true; }
void UScreenTargetIndicatorComponent::HideIndicator() { bShowMarker=false; DetachLayer(); }
