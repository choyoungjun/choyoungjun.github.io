#include "SCUIInteractionPrompt.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIInteractionPromptTheme::USCUIInteractionPromptTheme()
{
    Style.Anchor=FVector2D(0.5,1);
    Style.Offset=FVector2D(0,-185);
    Style.Size=FVector2D(285,48);
    Style.Primary=FLinearColor(.4,1,.9);
    Style.Duration=0.f;
    Style.MaxItems=1;
}

USCUIInteractionPrompt::USCUIInteractionPrompt(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIInteractionPromptTheme>()->Style;
}

void USCUIInteractionPrompt::ShowPrompt(FText Action, FText KeyName, float HoldRatio, UTexture2D* Icon)
{
    FSCUIItem I;
    I.Id=TEXT("Prompt"); I.Label=FText::Format(NSLOCTEXT("SCUI","ActionKey","{0}   {1}"),KeyName,Action);
    I.Icon=Icon; I.Ratio=FMath::Clamp(HoldRatio,0.f,1.f); Push(I);
}

void USCUIInteractionPrompt::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    D.Box(P,D.S.Size,D.S.Background);
    if(auto* Icon=I.Icon?I.Icon.Get():D.S.DefaultIcon.Get()) D.Box(P-FVector2D(D.S.Size.X*.4,0),FVector2D(28,28),FLinearColor::White,Icon);
    D.Text(P,I.Label,D.S.TextColor);
    const double W=I.Ratio*D.S.Size.X;
    D.Box(P+FVector2D((W-D.S.Size.X)*.5,D.S.Size.Y*.5),FVector2D(W,4),D.S.Primary);
}

