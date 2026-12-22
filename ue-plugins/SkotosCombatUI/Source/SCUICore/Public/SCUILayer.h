#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/DataAsset.h"
#include "Engine/Texture2D.h"
#include "SCUILayer.generated.h"

USTRUCT(BlueprintType)
struct SCUICORE_API FSCUIStyle
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout")
    FVector2D Anchor = FVector2D(.5,.5);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout")
    FVector2D Offset = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout")
    FVector2D Size = FVector2D(180,20);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout")
    float Gap = 12;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout",meta=(ClampMin="8",ClampMax="96"))
    int32 FontSize = 17;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style")
    FLinearColor Primary = FLinearColor::White;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style")
    FLinearColor Accent = FLinearColor(1.f,.23f,.13f);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style")
    FLinearColor Background = FLinearColor(.012f,.022f,.047f,.87f);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style")
    FLinearColor TextColor = FLinearColor::White;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style")
    TObjectPtr<UTexture2D> DefaultIcon = nullptr;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Timing",meta=(ClampMin="0"))
    float Duration = 1.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Timing",meta=(ClampMin="0"))
    float FadeOut = .25f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Layout",meta=(ClampMin="1",ClampMax="256"))
    int32 MaxItems = 16;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Behavior")
    float Rise = 72;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Behavior",meta=(ClampMin="0",ClampMax="1"))
    float Threshold = .3f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Behavior",meta=(ClampMin="0"))
    float MaxDistance = 3000;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Behavior",meta=(ClampMin="0"))
    float ExitDelay = 2;
};

UCLASS(BlueprintType)
class SCUICORE_API USCUITheme : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Combat UI")
    FSCUIStyle Style;
};

USTRUCT(BlueprintType)
struct SCUICORE_API FSCUIItem
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    FName Id;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    FText Label;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    TObjectPtr<UTexture2D> Icon = nullptr;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    TWeakObjectPtr<AActor> Subject;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    FVector Location = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    float Ratio=1;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    float Lifetime=0;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    float Age=0;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    int32 Count=0;
    UPROPERTY(BlueprintReadOnly,Category="Combat UI")
    bool bSpecial=false;
    bool bTrack=false;
    float Progress() const;
    float Remaining() const;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSCUIRemoved,FName,Id);

struct SCUICORE_API FSCUIDraw
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 Layer;
    const FSCUIStyle& S;
    float Alpha;
    FVector2D View;
    FVector2D Anchor() const;
    void Box(FVector2D Center,FVector2D Size,FLinearColor Color,UTexture2D* Icon=nullptr);
    void Text(FVector2D Center,const FText& Label,FLinearColor Color,float Scale=1.f);
    void Line(FVector2D A,FVector2D B,FLinearColor Color,float Thickness);
    void Bar(FVector2D Center,float Fraction,FLinearColor Color);
    void Arc(FVector2D Center,float Radius,float Fraction,FLinearColor Color,float Width);
};

UCLASS(Abstract,Blueprintable)
class SCUICORE_API USCUILayer : public UUserWidget
{
    GENERATED_BODY()
public:
    USCUILayer(const FObjectInitializer& Init);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI",meta=(ExposeOnSpawn="true"))
    TObjectPtr<USCUITheme> Theme;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    FSCUIStyle Fallback;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat UI")
    bool bDrawDefault=true;
    UPROPERTY(BlueprintReadOnly,Transient,Category="Combat UI")
    TArray<FSCUIItem> Items;
    UPROPERTY(BlueprintAssignable,Category="Combat UI")
    FSCUIRemoved OnItemRemoved;
    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void RemoveItem(FName Id);
    UFUNCTION(BlueprintCallable,Category="Combat UI")
    void ClearItems();
    UFUNCTION(BlueprintPure,Category="Combat UI")
    FSCUIStyle GetActiveStyle() const { return Style(); }
protected:
    const FSCUIStyle& Style() const { return Theme ? Theme->Style : Fallback; }
    void Push(FSCUIItem Item,bool Replace=true);
    bool Project(const FVector& Point,FVector2D& Position) const;
    virtual void UpdateLayer(float Dt) {}
    virtual void DrawItem(FSCUIDraw& D,const FSCUIItem& I,int32 Index) const {}
    virtual void NativeTick(const FGeometry& G,float Dt) override;
    virtual int32 NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,
        FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& StyleIn,bool Enabled) const override;
};
