#include "RedDotSubsystem.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, SkotosRedDot)

int32 URedDotSubsystem::GetRedDotCount(FGameplayTag Tag, bool bIncludeChildren) const
{
    return bIncludeChildren ? int32(FMath::Min<int64>(Totals.FindRef(Tag), MAX_int32)) : Direct.FindRef(Tag);
}

void URedDotSubsystem::Apply(FGameplayTag Tag, int32 Value)
{
    if (!Tag.IsValid()) return;
    const int64 Delta = int64(Value) - Direct.FindRef(Tag);
    if (!Delta) return;
    if (Value) Direct.Add(Tag, Value);
    else Direct.Remove(Tag);

    for (FGameplayTag Node = Tag; Node.IsValid(); Node = Node.RequestDirectParent())
    {
        const int64 NewTotal = Totals.FindRef(Node) + Delta;
        if (NewTotal) Totals.Add(Node, NewTotal);
        else Totals.Remove(Node);
        Pending.AddUnique(Node);
    }
}

void URedDotSubsystem::Dispatch()
{
    // Subscribers may enqueue more changes. Never hold map references across callbacks.
    if (bDispatching) return;
    TGuardValue<bool> Guard(bDispatching, true);
    while (!Pending.IsEmpty())
    {
        TArray<FGameplayTag> Batch = MoveTemp(Pending);
        for (FGameplayTag Node : Batch)
        {
            OnRedDotChanged.Broadcast(Node, GetRedDotCount(Node));
        }
    }
}

void URedDotSubsystem::SetRedDotCount(FGameplayTag Tag, int32 Count)
{
    Apply(Tag, FMath::Max(0, Count));
    Dispatch();
}

void URedDotSubsystem::AddRedDotCount(FGameplayTag Tag, int32 Delta)
{
    SetRedDotCount(Tag, int32(FMath::Clamp<int64>(int64(Direct.FindRef(Tag)) + Delta, 0, MAX_int32)));
}

void URedDotSubsystem::ClearRedDot(FGameplayTag Tag, bool bIncludeChildren)
{
    if (!bIncludeChildren) return SetRedDotCount(Tag, 0);
    TArray<FGameplayTag> Keys;
    Direct.GenerateKeyArray(Keys);
    for (FGameplayTag Key : Keys)
    {
        if (Key.MatchesTag(Tag)) Apply(Key, 0);
    }
    Dispatch();
}

void URedDotSubsystem::ResetRedDots()
{
    for (const auto& Pair : Totals) Pending.AddUnique(Pair.Key);
    Direct.Reset();
    Totals.Reset();
    Dispatch();
}
