#include "SCUIDamageDirection.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

USCUIDamageDirectionTheme::USCUIDamageDirectionTheme()
{
    Style.Anchor=FVector2D(0.5,0.5);
    Style.Offset=FVector2D(0,0);
    Style.Size=FVector2D(170,24);
    Style.Primary=FLinearColor(1,.15,.08);
    Style.Duration=1.f;
    Style.MaxItems=8;
}

USCUIDamageDirection::USCUIDamageDirection(const FObjectInitializer& Init):Super(Init)
{
    Fallback=GetDefault<USCUIDamageDirectionTheme>()->Style;
}

void USCUIDamageDirection::ShowIncomingHit(FVector AttackerLocation)
{
    FSCUIItem I;
    I.Location=AttackerLocation; I.Lifetime=FMath::Max(.05f,Style().Duration); Push(I,false);
}

void USCUIDamageDirection::DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 N) const
{
    FVector2D P=D.Anchor();
    auto* PC=GetOwningPlayer();
    if(!PC) return;
    FVector Eye; FRotator Rot;
    PC->GetPlayerViewPoint(Eye,Rot);
    const FVector Origin=PC->GetPawn()?PC->GetPawn()->GetActorLocation():Eye;
    const FVector Delta=I.Location-Origin;
    const double Angle=FMath::DegreesToRadians(Delta.Rotation().Yaw-Rot.Yaw);
    const FVector2D V(FMath::Sin(Angle),-FMath::Cos(Angle)), Side(-V.Y,V.X);
    const FVector2D Tip=P+V*D.S.Size.X;
    for(int32 Sign:{-1,1}) D.Line(Tip,Tip+(-V+Side*Sign)*D.S.Size.Y,D.S.Primary,5);
}

