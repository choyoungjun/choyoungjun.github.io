#include "SCUIEnemyHealth.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIEnemyHealthTheme::USCUIEnemyHealthTheme()
{
    Style.Anchor=FVector2D(0.5,0.5);
    Style.Offset=FVector2D(0,-20);
    Style.Size=FVector2D(140,9);
    Style.Primary=FLinearColor(1,.2,.15);
    Style.Duration=0.f;
    Style.MaxItems=64;
}

USCUIEnemyHealth::USCUIEnemyHealth(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIEnemyHealthTheme>()->Style;
}

void USCUIEnemyHealth::SetEnemyHealth(AActor* Enemy, float HealthRatio, FText Name, FVector WorldOffset)
{
    FSCUIItem I;
    if(!IsValid(Enemy)) return;
    I.Id=Enemy->GetFName();
    if(HealthRatio<=0) { RemoveItem(I.Id); return; }
    I.Subject=Enemy; I.bTrack=true; I.Ratio=FMath::Clamp(HealthRatio,0.f,1.f);
    I.Label=Name; I.Location=WorldOffset; I.Lifetime=Style().Duration; Push(I);
}

void USCUIEnemyHealth::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    auto* Actor=I.Subject.Get();
    if(!Actor) return;
    const auto Pos=Actor->GetActorLocation()+I.Location;
    if(D.S.MaxDistance>0 && GetOwningPlayerPawn() && FVector::DistSquared(GetOwningPlayerPawn()->GetActorLocation(),Pos)>FMath::Square(D.S.MaxDistance)) return;
    FVector2D P;
    if(!Project(Pos,P)) return;
    P+=D.S.Offset;
    D.Bar(P,I.Ratio,D.S.Primary);
    D.Text(P-FVector2D(0,D.S.FontSize+4),I.Label,D.S.TextColor,.85f);
}

