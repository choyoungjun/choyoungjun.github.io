#include "SCUILayer.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"

float FSCUIItem::Progress() const { return Lifetime>0 ? FMath::Clamp(Age/Lifetime,0.f,1.f) : 0.f; }
float FSCUIItem::Remaining() const { return FMath::Max(0.f,Lifetime-Age); }

FVector2D FSCUIDraw::Anchor() const { return View*S.Anchor+S.Offset; }
void FSCUIDraw::Box(FVector2D Center,FVector2D Size,FLinearColor Color,UTexture2D* Icon)
{
    if(Size.X<=0 || Size.Y<=0) return;
    Color.A*=Alpha;
    FSlateBrush Brush;
    if(Icon) { Brush.SetResourceObject(Icon); Brush.DrawAs=ESlateBrushDrawType::Image; }
    FSlateDrawElement::MakeBox(List,++Layer,Geo.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(Center-Size*.5))),
        Icon ? &Brush : FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
}
void FSCUIDraw::Text(FVector2D Center,const FText& Label,FLinearColor Color,float Scale)
{
    if(Label.IsEmpty()) return;
    const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Clamp(FMath::RoundToInt(S.FontSize*Scale),8,120));
    const FVector2D Size=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Font);
    Color.A*=Alpha;
    for(int32 N=1;N>=0;--N)
        FSlateDrawElement::MakeText(List,++Layer,Geo.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(Center-Size*.5+FVector2D(N,N*2)))),
            Label,Font,ESlateDrawEffect::None,N ? FLinearColor(0,0,0,Color.A*.85f) : Color);
}
void FSCUIDraw::Line(FVector2D A,FVector2D B,FLinearColor Color,float Thickness)
{
    Color.A*=Alpha;
    TArray<FVector2f> P{FVector2f(A),FVector2f(B)};
    FSlateDrawElement::MakeLines(List,++Layer,Geo.ToPaintGeometry(),P,ESlateDrawEffect::None,Color,true,Thickness);
}
void FSCUIDraw::Bar(FVector2D Center,float Fraction,FLinearColor Color)
{
    Box(Center,S.Size+FVector2D(4,4),S.Background);
    const double W=S.Size.X*FMath::Clamp(Fraction,0.f,1.f);
    Box(Center+FVector2D((W-S.Size.X)*.5,0),FVector2D(W,S.Size.Y),Color);
}
void FSCUIDraw::Arc(FVector2D Center,float Radius,float Fraction,FLinearColor Color,float Width)
{
    if(Fraction<=0 || Radius<=0) return;
    TArray<FVector2f> Points;
    const int32 Seg=FMath::Clamp(FMath::CeilToInt(48*Fraction),2,48);
    Points.Reserve(Seg+1);
    for(int32 N=0;N<=Seg;++N)
    {
        float A=2*PI*Fraction*N/Seg;
        Points.Add(FVector2f(Center)+FVector2f(FMath::Sin(A),-FMath::Cos(A))*Radius);
    }
    Color.A*=Alpha;
    FSlateDrawElement::MakeLines(List,++Layer,Geo.ToPaintGeometry(),Points,ESlateDrawEffect::None,Color,true,Width);
}

USCUILayer::USCUILayer(const FObjectInitializer& Init):Super(Init)
{
    SetVisibility(ESlateVisibility::HitTestInvisible);
}
bool USCUILayer::Project(const FVector& Point,FVector2D& Position) const
{
    return GetOwningPlayer() && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),Point,Position,true);
}
void USCUILayer::Push(FSCUIItem Item,bool Replace)
{
    if(Replace)
    {
        for(auto& E:Items) if(E.Id==Item.Id){ E=MoveTemp(Item); InvalidateLayoutAndVolatility(); return; }
    }
    const int32 Limit=FMath::Clamp(Style().MaxItems,1,256);
    if(Items.Num()>=Limit) Items.RemoveAt(0,Items.Num()-Limit+1,EAllowShrinking::No);
    Items.Add(MoveTemp(Item));
    InvalidateLayoutAndVolatility();
}
void USCUILayer::RemoveItem(FName Id)
{
    if(Items.RemoveAll([Id](const FSCUIItem& E){return E.Id==Id;}))
    {
        InvalidateLayoutAndVolatility();
        OnItemRemoved.Broadcast(Id);
    }
}
void USCUILayer::ClearItems()
{
    TArray<FSCUIItem> Old=MoveTemp(Items);
    InvalidateLayoutAndVolatility();
    for(const auto& E:Old) OnItemRemoved.Broadcast(E.Id);
}
void USCUILayer::NativeTick(const FGeometry& G,float Dt)
{
    Super::NativeTick(G,Dt);
    if(Items.IsEmpty()) return;
    UpdateLayer(Dt);
    TArray<FName,TInlineAllocator<4>> Removed;
    for(int32 N=Items.Num()-1;N>=0;--N)
    {
        auto& I=Items[N];
        I.Age+=Dt;
        if((I.Lifetime>0 && I.Age>=I.Lifetime) || (I.bTrack && !I.Subject.IsValid()))
        {
            Removed.Add(I.Id);
            Items.RemoveAt(N,1,EAllowShrinking::No);
        }
    }
    if(auto Slate=GetCachedWidget()) Slate->Invalidate(EInvalidateWidgetReason::Paint);
    for(FName Id:Removed) OnItemRemoved.Broadcast(Id);
}
int32 USCUILayer::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,
    FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& StyleIn,bool Enabled) const
{
    Layer=Super::NativePaint(Args,G,Clip,List,Layer,StyleIn,Enabled);
    if(!bDrawDefault || Items.IsEmpty()) return Layer;
    FSCUIDraw D{G,List,Layer,Style(),1.f,G.GetLocalSize()};
    for(int32 N=0;N<Items.Num();++N)
    {
        const auto& I=Items[N];
        D.Alpha=StyleIn.GetColorAndOpacityTint().A;
        if(I.Lifetime>0 && D.S.FadeOut>0) D.Alpha*=FMath::Min(1.f,I.Remaining()/D.S.FadeOut);
        DrawItem(D,I,N);
    }
    return D.Layer;
}

