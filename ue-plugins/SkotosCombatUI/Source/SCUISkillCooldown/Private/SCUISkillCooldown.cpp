#include "SCUISkillCooldown.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUISkillCooldownTheme::USCUISkillCooldownTheme()
{
    Style.Anchor=FVector2D(1,1);
    Style.Offset=FVector2D(-105,-100);
    Style.Size=FVector2D(60,60);
    Style.Primary=FLinearColor(.15,.85,1);
    Style.Duration=0.f;
    Style.MaxItems=8;
    Style.FadeOut=0;
}

USCUISkillCooldown::USCUISkillCooldown(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUISkillCooldownTheme>()->Style;
}

void USCUISkillCooldown::SetSkill(FName SkillId, float TotalSeconds, float RemainingSeconds, int32 Charges, UTexture2D* Icon)
{
    FSCUIItem I;
    I.Id=SkillId; I.Icon=Icon; I.Count=Charges;
    I.Lifetime=FMath::Max(TotalSeconds,RemainingSeconds);
    I.Age=FMath::Max(0.f,I.Lifetime-RemainingSeconds);
    if(RemainingSeconds<=0) I.Lifetime=I.Age=0;
    Push(I);
}

void USCUISkillCooldown::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    P.X-=N*(D.S.Size.X+D.S.Gap);
    D.Box(P,D.S.Size,D.S.Background);
    if(auto* Icon=I.Icon?I.Icon.Get():D.S.DefaultIcon.Get()) D.Box(P,D.S.Size*.89,FLinearColor::White,Icon);
    const bool Ready=I.Lifetime<=0;
    D.Arc(P,D.S.Size.X*.48,Ready?1.f:1.f-I.Progress(),Ready?D.S.Primary:D.S.Accent,4);
    if(!Ready) D.Text(P,FText::AsNumber(FMath::CeilToInt(I.Remaining())),D.S.TextColor);
    if(I.Count>=0) D.Text(P+D.S.Size*.36,FText::AsNumber(I.Count),D.S.TextColor,.72f);
}

void USCUISkillCooldown::UpdateLayer(float Dt)
{
    for(auto& Entry:Items)
        if(Entry.Lifetime>0 && Entry.Remaining()<=Dt)
            Entry.Lifetime=Entry.Age=0;
}

