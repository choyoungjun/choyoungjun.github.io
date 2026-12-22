#include "SCUIPreset.h"
#include "GameFramework/PlayerController.h"

TMap<FName,USCUILayer*> USCUIPreset::CreateCombatLayers(APlayerController* Player) const
{
    TMap<FName,USCUILayer*> Result;
    if(!IsValid(Player) || !Player->IsLocalController() || !Player->GetLocalPlayer()) return Result;
    for(const auto& Pair:Slots)
    {
        const FSCUISlot& Slot=Pair.Value;
        if(!Slot.bEnabled || !Slot.WidgetClass || Slot.WidgetClass->HasAnyClassFlags(CLASS_Abstract)) continue;
        if(auto* Layer=CreateWidget<USCUILayer>(Player,Slot.WidgetClass))
        {
            if(Slot.Theme) Layer->Theme=Slot.Theme;
            if(Layer->AddToPlayerScreen(Slot.ZOrder)) Result.Add(Pair.Key,Layer);
        }
    }
    return Result;
}

void USCUIPreset::RemoveCombatLayers(const TMap<FName,USCUILayer*>& Layers) const
{
    TArray<USCUILayer*> Widgets;
    Layers.GenerateValueArray(Widgets);
    for(auto* Layer:Widgets) if(IsValid(Layer)) Layer->RemoveFromParent();
}
