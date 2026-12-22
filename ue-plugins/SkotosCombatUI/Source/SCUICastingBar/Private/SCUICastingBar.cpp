#include "SCUICastingBar.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUICastingBarTheme::USCUICastingBarTheme()
{
    Style.Anchor=FVector2D(0.5,0.5);
    Style.Offset=FVector2D(0,135);
    Style.Size=FVector2D(340,12);
    Style.Primary=FLinearColor(.45,.6,1);
    Style.Duration=0.f;
    Style.MaxItems=1;
    Style.FadeOut=0;
}

USCUICastingBar::USCUICastingBar(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUICastingBarTheme>()->Style;
}

void USCUICastingBar::StartCast(FName CastId, FText SkillName, float TotalSeconds, float RemainingSeconds)
{
    FSCUIItem I;
    if(TotalSeconds<=0 || RemainingSeconds<=0){ RemoveItem(CastId); return; }
    I.Id=CastId; I.Label=SkillName; I.Lifetime=TotalSeconds;
    I.Age=TotalSeconds-FMath::Min(TotalSeconds,RemainingSeconds); Push(I);
}

void USCUICastingBar::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    P.Y+=N*(D.S.Size.Y+D.S.FontSize*2+D.S.Gap);
    D.Bar(P,I.Progress(),D.S.Primary);
    D.Text(P-FVector2D(0,D.S.FontSize+D.S.Size.Y*.5),I.Label,D.S.TextColor);
    D.Text(P+FVector2D(D.S.Size.X*.5+34,0),FText::FromString(FString::Printf(TEXT("%.1f"),I.Remaining())),D.S.TextColor,.8f);
}

