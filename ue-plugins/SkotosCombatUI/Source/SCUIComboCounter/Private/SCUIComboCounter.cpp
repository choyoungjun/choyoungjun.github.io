#include "SCUIComboCounter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIComboCounterTheme::USCUIComboCounterTheme()
{
    Style.Anchor=FVector2D(1,0.4);
    Style.Offset=FVector2D(-135,0);
    Style.Size=FVector2D(180,32);
    Style.Primary=FLinearColor(1,.7,.12);
    Style.Duration=2.f;
    Style.MaxItems=1;
}

USCUIComboCounter::USCUIComboCounter(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIComboCounterTheme>()->Style;
}

void USCUIComboCounter::AddCombo(int32 Hits, FText Rank)
{
    FSCUIItem I;
    I.Id=TEXT("Combo"); I.Count=Hits+(Items.IsEmpty()?0:Items[0].Count);
    if(I.Count<=0){ ClearItems(); return; }
    I.Label=Rank; I.Lifetime=Style().Duration; Push(I);
}

void USCUIComboCounter::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    D.Text(P,FText::FromString(FString::Printf(TEXT("%d HIT"),I.Count)),D.S.Primary,1.45f+.4f*FMath::Max(0.f,1-I.Age*6));
    D.Text(P+FVector2D(0,32),I.Label,D.S.TextColor);
}

