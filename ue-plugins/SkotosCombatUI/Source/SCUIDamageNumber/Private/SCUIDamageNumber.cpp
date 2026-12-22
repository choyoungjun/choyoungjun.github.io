#include "SCUIDamageNumber.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIDamageNumberTheme::USCUIDamageNumberTheme()
{
    Style.Anchor=FVector2D(0.5,0.5);
    Style.Offset=FVector2D(0,0);
    Style.Size=FVector2D(120,28);
    Style.Primary=FLinearColor(1,.85,.3);
    Style.Duration=1.f;
    Style.MaxItems=40;
}

USCUIDamageNumber::USCUIDamageNumber(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIDamageNumberTheme>()->Style;
}

void USCUIDamageNumber::ShowDamage(FVector WorldPoint, FText Value, bool bCritical)
{
    FSCUIItem I;
    I.Location=WorldPoint; I.Label=Value; I.bSpecial=bCritical; 
    I.Lifetime=FMath::Max(.05f,Style().Duration); Push(I,false);
}

void USCUIDamageNumber::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P;
    if(!Project(I.Location,P)) return;
    P+=D.S.Offset+FVector2D(((N%3)-1)*D.S.Gap,-D.S.Rise*I.Progress()-N%3*D.S.Gap);
    D.Text(P,I.Label,(I.bSpecial?D.S.Accent:D.S.Primary),I.bSpecial?1.4f:1.f);
}

