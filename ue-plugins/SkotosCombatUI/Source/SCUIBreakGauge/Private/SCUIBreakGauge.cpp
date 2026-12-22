#include "SCUIBreakGauge.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIBreakGaugeTheme::USCUIBreakGaugeTheme()
{
    Style.Anchor=FVector2D(0.5,0);
    Style.Offset=FVector2D(0,102);
    Style.Size=FVector2D(540,8);
    Style.Primary=FLinearColor(1,.75,.14);
    Style.Duration=0.f;
    Style.MaxItems=1;
}

USCUIBreakGauge::USCUIBreakGauge(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIBreakGaugeTheme>()->Style;
}

void USCUIBreakGauge::SetBreakGauge(float Ratio, bool bBroken, FText Caption)
{
    FSCUIItem I;
    I.Id=TEXT("Break"); I.Ratio=FMath::Clamp(Ratio,0.f,1.f);
    I.bSpecial=bBroken; I.Label=Caption; Push(I);
}

void USCUIBreakGauge::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    D.Bar(P,I.Ratio,I.bSpecial?D.S.Accent:D.S.Primary);
    D.Text(P+FVector2D(0,D.S.FontSize),I.Label,D.S.TextColor,.8f);
}

