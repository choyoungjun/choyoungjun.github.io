#include "SCUIBossEncounter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIBossEncounterTheme::USCUIBossEncounterTheme()
{
    Style.Anchor=FVector2D(0.5,0);
    Style.Offset=FVector2D(0,72);
    Style.Size=FVector2D(640,18);
    Style.Primary=FLinearColor(1,.23,.1);
    Style.Duration=0.f;
    Style.MaxItems=1;
}

USCUIBossEncounter::USCUIBossEncounter(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIBossEncounterTheme>()->Style;
}

void USCUIBossEncounter::SetBossHealth(AActor* Boss, float HealthRatio, FText BossName)
{
    FSCUIItem I;
    if(!IsValid(Boss) || HealthRatio<=0)
    {
        if(!Boss || (!Items.IsEmpty() && Items[0].Subject.Get()==Boss)) ClearItems();
        return;
    }
    const bool NewBoss=Items.IsEmpty() || Items[0].Subject.Get()!=Boss;
    if(NewBoss) { Outside=0; PollTime=0; }
    I.Id=TEXT("Boss"); I.Subject=Boss; I.bTrack=true;
    I.Label=BossName; I.Ratio=FMath::Clamp(HealthRatio,0.f,1.f); Push(I);
    if(NewBoss) OnBossStarted.Broadcast(Boss);
}

void USCUIBossEncounter::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    D.Bar(P,I.Ratio,D.S.Primary);
    D.Text(P-FVector2D(0,D.S.FontSize+D.S.Size.Y*.5),I.Label,D.S.TextColor);
    D.Text(P,FText::AsPercent(I.Ratio),D.S.TextColor,.72f);
}

void USCUIBossEncounter::UpdateLayer(float Dt)
{
    PollTime+=Dt;
    if(PollTime<.2f) return;
    const float Elapsed=PollTime;
    PollTime=0;
    const AActor* Boss=Items[0].Subject.Get();
    const APawn* Player=GetOwningPlayerPawn();
    if(!Boss || !Player){ ClearItems(); return; }
    if(Style().MaxDistance>0 && FVector::DistSquared(Boss->GetActorLocation(),Player->GetActorLocation())>FMath::Square(Style().MaxDistance))
    {
        Outside+=Elapsed;
        if(Outside>=Style().ExitDelay) ClearItems();
    }
    else Outside=0;
}


void USCUIBossEncounter::UpdateActiveBoss(AActor* Boss,float HealthRatio)
{
    if(Items.IsEmpty() || Items[0].Subject.Get()!=Boss) return;
    if(!IsValid(Boss) || HealthRatio<=0) { ClearItems(); return; }
    Items[0].Ratio=FMath::Clamp(HealthRatio,0.f,1.f);
}
