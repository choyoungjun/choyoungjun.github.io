#include "SCUIBuffDebuff.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIBuffDebuffTheme::USCUIBuffDebuffTheme()
{
    Style.Anchor=FVector2D(0,0);
    Style.Offset=FVector2D(76,106);
    Style.Size=FVector2D(46,46);
    Style.Primary=FLinearColor(.25,1,.55);
    Style.Duration=0.f;
    Style.MaxItems=12;
}

USCUIBuffDebuff::USCUIBuffDebuff(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIBuffDebuffTheme>()->Style;
}

void USCUIBuffDebuff::SetStatus(FName StatusId, FText Name, UTexture2D* Icon, int32 Stacks, float Seconds, bool bDebuff)
{
    FSCUIItem I;
    I.Id=StatusId; I.Label=Name; I.Icon=Icon; I.Count=Stacks;
    I.Lifetime=FMath::Max(0.f,Seconds); I.bSpecial=bDebuff; Push(I);
}

void USCUIBuffDebuff::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    P.X+=N*(D.S.Size.X+D.S.Gap);
    const auto C=I.bSpecial?D.S.Accent:D.S.Primary;
    D.Box(P,D.S.Size+FVector2D(4,4),C);
    D.Box(P,D.S.Size,D.S.Background);
    if(auto* Icon=I.Icon?I.Icon.Get():D.S.DefaultIcon.Get()) D.Box(P,D.S.Size,FLinearColor::White,Icon);
    else D.Text(P,I.Label,D.S.TextColor,.7f);
    if(I.Count>1) D.Text(P+D.S.Size*.38,FText::AsNumber(I.Count),D.S.TextColor,.75f);
    if(I.Lifetime>0) D.Text(P+FVector2D(0,D.S.Size.Y*.5+14),FText::AsNumber(FMath::CeilToInt(I.Remaining())),C,.8f);
}

