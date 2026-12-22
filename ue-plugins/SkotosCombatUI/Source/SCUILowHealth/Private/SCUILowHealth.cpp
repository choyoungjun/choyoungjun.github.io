#include "SCUILowHealth.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUILowHealthTheme::USCUILowHealthTheme()
{
    Style.Anchor=FVector2D(0.5,0.5);
    Style.Offset=FVector2D(0,0);
    Style.Size=FVector2D(40,40);
    Style.Primary=FLinearColor(1,.02,.015);
    Style.Duration=0.f;
    Style.MaxItems=1;
}

USCUILowHealth::USCUILowHealth(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUILowHealthTheme>()->Style;
}

void USCUILowHealth::UpdateHealth(float HealthRatio)
{
    FSCUIItem I;
    if(HealthRatio<=0 || HealthRatio>Style().Threshold){ ClearItems(); return; }
    I.Id=TEXT("Warning"); I.Ratio=HealthRatio; Push(I);
}

void USCUILowHealth::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FLinearColor Color=D.S.Primary;
    Color.A*=.32f+.18f*FMath::Sin(I.Age*6.f);
    const FVector2D C=D.View*.5;
    for(int32 K=0;K<10;++K)
    {
        const double W=D.S.Size.X*.1, H=D.S.Size.Y*.1;
        for(int32 Sign:{-1,1})
        {
            D.Box(C+FVector2D(Sign*(C.X-W*(K+.5)),0),FVector2D(W+1,D.View.Y),Color);
            D.Box(C+FVector2D(0,Sign*(C.Y-H*(K+.5))),FVector2D(D.View.X,H+1),Color);
        }
        Color.A*=.79f;
    }
}

