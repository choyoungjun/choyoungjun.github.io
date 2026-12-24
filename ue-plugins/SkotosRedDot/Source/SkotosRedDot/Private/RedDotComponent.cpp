#include "RedDotComponent.h"
#include "Engine/LocalPlayer.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> URedDotComponent::RebuildWidget()
{
    return SNew(SBox)
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SAssignNew(Badge, SBox)
            [
                SNew(SBorder)
                .BorderImage(&Background)
                .Padding(0)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SAssignNew(Label, STextBlock)
                ]
            ]
        ];
}

void URedDotComponent::UnbindModel()
{
    if (Model.IsValid())
        Model->OnRedDotChanged.RemoveDynamic(this, &ThisClass::HandleChange);
    Model.Reset();
}

void URedDotComponent::SynchronizeProperties()
{
    Super::SynchronizeProperties();
    UnbindModel();
    if (!IsDesignTime())
    {
        Model = ULocalPlayer::GetSubsystem<URedDotSubsystem>(GetOwningLocalPlayer());
        if (Model.IsValid())
            Model->OnRedDotChanged.AddUniqueDynamic(this, &ThisClass::HandleChange);
    }
    Refresh();
}

void URedDotComponent::WatchRedDot(FGameplayTag Tag, bool bWatchChildren)
{
    WatchedTag = Tag;
    bIncludeChildren = bWatchChildren;
    if (Badge.IsValid()) SynchronizeProperties();
}

void URedDotComponent::HandleChange(FGameplayTag Tag, int32 Total)
{
    if (Tag == WatchedTag) Refresh();
}

void URedDotComponent::Refresh()
{
    if (!Badge.IsValid()) return;
    const int32 Count = IsDesignTime() ? PreviewCount :
        (Model.IsValid() ? Model->GetRedDotCount(WatchedTag, bIncludeChildren) : 0);
    const float Size = FMath::Max(2.f, Diameter);
    Background = FSlateRoundedBoxBrush(BadgeColor, Size * 0.5f);
    Badge->SetVisibility(Count > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    Badge->SetMinDesiredWidth(Size);
    Badge->SetMinDesiredHeight(Size);
    Badge->SetPadding(FMargin(bShowNumber ? Size * 0.23f : 0.f, 0.f));
    Label->SetVisibility(bShowNumber ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    Label->SetColorAndOpacity(TextColor);
    Label->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(1, FMath::RoundToInt(Size * 0.5f))));
    const int32 Limit = FMath::Max(1, MaxNumber);
    Label->SetText(FText::FromString(Count > Limit ? FString::Printf(TEXT("%d+"), Limit) : FString::FromInt(Count)));
    Badge->Invalidate(EInvalidateWidgetReason::Paint);
}

void URedDotComponent::ReleaseSlateResources(bool bReleaseChildren)
{
    UnbindModel();
    Badge.Reset();
    Label.Reset();
    Super::ReleaseSlateResources(bReleaseChildren);
}

#if WITH_EDITOR
const FText URedDotComponent::GetPaletteCategory()
{
    return NSLOCTEXT("SkotosRedDot", "Palette", "SKOTOS");
}
#endif
