#include "UITutorialSubsystem.h"
#include "Components/Button.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GuideMask.h"

bool UUITutorialSubsystem::ShowTutorial(UWidget* Target,FText Hint,bool bAdvanceOnClick)
{
    FUITutorialStep S;
    S.Target=Target;
    S.Hint=Hint;
    S.bAdvanceOnClick=bAdvanceOnClick;
    return StartTutorial({S});
}

bool UUITutorialSubsystem::StartTutorial(const TArray<FUITutorialStep>& Steps)
{
    UGameViewportClient* Client=GetGameInstance()->GetGameViewportClient();
    if (Starting || Ending || !Client || Steps.IsEmpty() || !GetWorld() || GetWorld()->GetNetMode()==NM_DedicatedServer) return false;
    for (const FUITutorialStep& S : Steps)
        if (!IsValid(S.Target) || S.Target->GetWorld()!=GetWorld()) return false;
    if (Mask)
    {
        TGuardValue<bool> Guard(Starting,true);
        StopTutorial();
    }
    Queue=Steps;
    StartWorld=GetWorld();
    Viewport=Client;
    Mask=SNew(SGuideMask,MaskColor,FocusColor);
    Client->AddViewportWidgetContent(Mask.ToSharedRef(),ZOrder);
    Index=0;
    Timer=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&ThisClass::Poll));
    Present();
    return true;
}

void UUITutorialSubsystem::Present()
{
    Missing=0;
    const FUITutorialStep& S=Queue[Index];
    Mask->Select(S.Target,S.Hint);
    if (S.bAdvanceOnClick)
    {
        Bound=Cast<UButton>(S.Target);
        if (Bound.IsValid()) Bound->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleButton);
    }
    OnStepStarted.Broadcast(Index);
}

void UUITutorialSubsystem::HandleButton()
{
    AdvanceTutorial();
}

void UUITutorialSubsystem::AdvanceTutorial()
{
    if (Index!=INDEX_NONE) Pending=true;
}

bool UUITutorialSubsystem::Poll(float Dt)
{
    if (!StartWorld.IsValid() || GetWorld()!=StartWorld.Get() || !Viewport.IsValid())
    {
        Finish(false);
        return false;
    }
    if (Pending)
    {
        Pending=false;
        Unbind();
        if (++Index>=Queue.Num())
        {
            Finish(true);
            return false;
        }
        Present();
        return Mask.IsValid();
    }
    Missing=Mask->Ready ? 0.f : Missing+FMath::Min(Dt,0.25f);
    if (Missing>=3.f)
    {
        Finish(false);
        return false;
    }
    return true;
}

void UUITutorialSubsystem::Unbind()
{
    if (Bound.IsValid()) Bound->OnClicked.RemoveDynamic(this,&ThisClass::HandleButton);
    Bound.Reset();
}

void UUITutorialSubsystem::StopTutorial()
{
    Finish(false);
}

void UUITutorialSubsystem::Finish(bool Completed)
{
    if (!Mask) return;
    FTSTicker::GetCoreTicker().RemoveTicker(Timer);
    Timer.Reset();
    Unbind();
    if (Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Mask.ToSharedRef());
    Mask.Reset();
    Viewport.Reset();
    StartWorld.Reset();
    Queue.Reset();
    Index=INDEX_NONE;
    Pending=false;
    if (!Ending) OnTutorialEnded.Broadcast(Completed);
}

void UUITutorialSubsystem::Deinitialize()
{
    Ending=true;
    StopTutorial();
    Super::Deinitialize();
}

