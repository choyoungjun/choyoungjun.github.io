#pragma once
#include "GuideLayout.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SWindow.h"

class SGuideBlock final : public SBorder
{
public:
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnTouchStarted(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnTouchMoved(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnTouchEnded(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
};

class SGuideMask final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SGuideMask) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, FLinearColor Shade, FLinearColor Accent)
    {
        SetVisibility(EVisibility::SelfHitTestInvisible);
        Focus = Accent;
        TSharedPtr<SConstraintCanvas> Canvas;
        ChildSlot [ SAssignNew(Canvas,SConstraintCanvas) ];
        for (int32 I=0; I<4; ++I)
        {
            Canvas->AddSlot().Expose(Slots[I]).Alignment(FVector2D::ZeroVector)
            [
                SNew(SGuideBlock).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(Shade).Padding(0)
            ];
        }
        Canvas->AddSlot().Expose(Slots[4]).Alignment(FVector2D::ZeroVector).ZOrder(1)
        [
            SAssignNew(Card,SBorder).Visibility(EVisibility::Collapsed)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.012f,0.025f,0.055f,0.98f))
            .Padding(FMargin(16,10)).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SAssignNew(Label,STextBlock).ColorAndOpacity(FLinearColor::White)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",15))
                .Justification(ETextJustify::Center)
            ]
        ];
    }

    void Select(UWidget* Widget, const FText& Text)
    {
        Target = Widget;
        Label->SetText(Text);
        LastWidth = -1.f;
        Ready = false;
        Card->SetVisibility(EVisibility::Collapsed);
    }

    bool Ready = false;

    virtual void Tick(const FGeometry& G,double Time,float Delta) override
    {
        SCompoundWidget::Tick(G,Time,Delta);
        const FVector2D Size = G.GetLocalSize();
        const float W=Size.X,H=Size.Y;
        FVector2D A(0,0),B(0,0);
        TSharedPtr<SWidget> Leaf = Target.IsValid() ? Target->GetCachedWidget() : nullptr;
        if (Leaf && IsReachable(Leaf))
        {
            const FGeometry& Geo = Leaf->GetCachedGeometry();
            A = G.AbsoluteToLocal(Geo.LocalToAbsolute(FVector2D::ZeroVector));
            B = G.AbsoluteToLocal(Geo.LocalToAbsolute(Geo.GetLocalSize()));
        }
        GuideLayout::Rect Areas[4];
        Ready = GuideLayout::Split(W,H,A.X,A.Y,B.X,B.Y,Areas);
        for (int32 I=0; I<4; ++I)
        {
            const auto& R=Areas[I];
            Place(I,FMargin(R.X,R.Y,R.W,R.H));
        }
        if (!Ready)
        {
            Card->SetVisibility(EVisibility::Collapsed);
            return;
        }
        MinPt=A; MaxPt=B;
        Pulse = 0.5f + 0.5f*FMath::Sin(Time*5.0);
        Below = (H-B.Y >= A.Y);
        const float Width = FMath::Min(360.f,W-24.f);
        if (!Label->GetText().IsEmpty() && Width>56.f)
        {
            Card->SetVisibility(EVisibility::HitTestInvisible);
            if (Width != LastWidth)
            {
                LastWidth=Width;
                Label->SetWrapTextAt(Width-32);
                Card->SlatePrepass(G.GetAccumulatedLayoutTransform().GetScale());
            }
            const float Height=FMath::Max(46.f,float(Card->GetDesiredSize().Y));
            const float X=FMath::Clamp(float((A.X+B.X-Width)*0.5),12.f,W-Width-12.f);
            const float Y=Below ? B.Y+32 : A.Y-32-Height;
            if (Y>=0 && Y+Height<=H)
                Place(4,FMargin(X,Y,Width,Height));
            else
                Card->SetVisibility(EVisibility::Collapsed);
        }
        else Card->SetVisibility(EVisibility::Collapsed);
        Invalidate(EInvalidateWidgetReason::Paint);
    }

    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const override
    {
        int32 Top=SCompoundWidget::OnPaint(Args,G,Cull,Out,Layer,Style,Enabled);
        if (!Ready) return Top;
        const FVector2f A(MinPt), B(MaxPt);
        const float D=2+Pulse*2;
        TArray<FVector2f> Frame{{A.X-D,A.Y-D},{B.X+D,A.Y-D},{B.X+D,B.Y+D},{A.X-D,B.Y+D},{A.X-D,A.Y-D}};
        FSlateDrawElement::MakeLines(Out,++Top,G.ToPaintGeometry(),Frame,ESlateDrawEffect::None,Focus,true,2.5f);
        const float X=(A.X+B.X)*0.5f, Sign=Below ? 1.f : -1.f;
        const float Y=(Below ? B.Y : A.Y)+Sign*(11+Pulse*5);
        TArray<FVector2f> Arrow{{X-8,Y+Sign*8},{X,Y},{X+8,Y+Sign*8}};
        FSlateDrawElement::MakeLines(Out,Top,G.ToPaintGeometry(),Arrow,ESlateDrawEffect::None,Focus,true,3.f);
        return Top;
    }

private:
    bool IsReachable(TSharedPtr<SWidget> Node) const
    {
        while (Node)
        {
            const EVisibility V=Node->GetVisibility();
            if (!V.IsVisible() || !V.AreChildrenHitTestVisible() || !Node->IsEnabled()) return false;
            if (Node->Advanced_IsWindow()) return true;
            Node=Node->GetParentWidget();
        }
        return false;
    }

    void Place(int32 I,const FMargin& Rect)
    {
        if (Slots[I]->GetOffset()!=Rect) Slots[I]->SetOffset(Rect);
    }
    SConstraintCanvas::FSlot* Slots[5]={};
    TWeakObjectPtr<UWidget> Target;
    TSharedPtr<SBorder> Card;
    TSharedPtr<STextBlock> Label;
    FVector2D MinPt,MaxPt;
    FLinearColor Focus;
    float LastWidth=-1;
    float Pulse=0;
    bool Below=true;
};

