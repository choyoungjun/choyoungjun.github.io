#include "SCUICombatNotice.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUICombatNoticeTheme::USCUICombatNoticeTheme()
{
    Style.Anchor=FVector2D(0.5,0.35);
    Style.Offset=FVector2D(0,0);
    Style.Size=FVector2D(280,36);
    Style.Primary=FLinearColor(1,.9,.4);
    Style.Duration=1.3f;
    Style.MaxItems=4;
}

USCUICombatNotice::USCUICombatNotice(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUICombatNoticeTheme>()->Style;
}

void USCUICombatNotice::NotifyCombat(FText Message, bool bEmphasize)
{
    FSCUIItem I;
    I.Label=Message; I.bSpecial=bEmphasize;
    I.Lifetime=FMath::Max(.05f,Style().Duration); Push(I,false);
}

void USCUICombatNotice::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    P.Y-=(Items.Num()-1-N)*(D.S.Size.Y+D.S.Gap)+D.S.Rise*I.Progress()*.4;
    D.Text(P,I.Label,I.bSpecial?D.S.Accent:D.S.Primary,I.bSpecial?1.35f:1.f);
}

