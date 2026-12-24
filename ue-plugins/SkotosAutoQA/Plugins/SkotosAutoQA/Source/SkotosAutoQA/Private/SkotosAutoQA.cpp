#include "SkotosAutoQA.h"
#include "NativeGameplayTags.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, SkotosAutoQA)
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAPawn,"QA.Action.WaitPawn");
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAMap,"QA.Action.WaitMap");
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAMove,"QA.Action.Move");
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAJump,"QA.Action.Jump");
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAWait,"QA.Action.Wait");
UE_DEFINE_GAMEPLAY_TAG_STATIC(QAKey,"QA.Action.Key");

void USkotosAutoQASubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if !UE_BUILD_SHIPPING
    const TCHAR* Cmd=FCommandLine::Get();
    if (IsRunningDedicatedServer() || GIsEditor || !FParse::Param(Cmd,TEXT("SkotosQA"))) return;
    if (!FParse::Value(Cmd,TEXT("QAOut="),Dir) || Dir.IsEmpty()) return;
    if (!IFileManager::Get().MakeDirectory(*Dir,true)) return;
    int32 Seed=42;
    FParse::Value(Cmd,TEXT("QASeed="),Seed);
    FParse::Value(Cmd,TEXT("QACycles="),Limit);
    Random.Initialize(Seed);
    FString Path;
    if (FParse::Value(Cmd,TEXT("QAPlan="),Path))
    {
        Plan=LoadObject<UAutoQAScenario>(nullptr,*Path);
    }
    else
    {
        Plan=NewObject<UAutoQAScenario>(this);
        auto Add=[this](FGameplayTag Tag,float Seconds)
        {
            auto& S=Plan->Steps.AddDefaulted_GetRef();
            S.Action=Tag;
            S.Duration=Seconds;
        };
        if (FParse::Param(Cmd,TEXT("QASmoke")))
        {
            Add(QAWait,2);
        }
        else
        {
        Add(QAPawn,0);
        Add(QAMove,5);
        Add(QAJump,0.3f);
        Add(QAWait,1);
        }
    }
    bRunning=true;
    Sample=FPlatformTime::Seconds();
    Record(TEXT("start"),TEXT("Session"),FString::FromInt(Seed));
    if (!Plan || Plan->Steps.IsEmpty() || Limit<0)
    {
        Fail(TEXT("InvalidPlan"),Path);
        return;
    }
    Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&ThisClass::Tick));
#endif
}

void USkotosAutoQASubsystem::Record(const FString& Type,const FString& Code,const FString& Detail)
{
    TSharedRef<FJsonObject> J=MakeShared<FJsonObject>();
    J->SetStringField(TEXT("utc"),FDateTime::UtcNow().ToIso8601());
    J->SetStringField(TEXT("type"),Type);
    J->SetStringField(TEXT("code"),Code);
    J->SetStringField(TEXT("detail"),Detail.Left(1000));
    J->SetNumberField(TEXT("cycle"),Cycle+1);
    J->SetNumberField(TEXT("step"),Index+1);
    J->SetNumberField(TEXT("fps"),FPS);
    J->SetNumberField(TEXT("mb"),MB);
    if (UWorld* W=GetWorld())
    {
        J->SetStringField(TEXT("map"),W->GetMapName());
        if (auto* PC=W->GetFirstPlayerController())
            if (APawn* Pawn=PC->GetPawn())
                J->SetStringField(TEXT("pos"),Pawn->GetActorLocation().ToCompactString());
    }
    FString Line;
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Line);
    FJsonSerializer::Serialize(J,Writer);
    FFileHelper::SaveStringToFile(Line+TEXT("\n"),*(Dir/TEXT("events.jsonl")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append|FILEWRITE_AllowRead);
    if (Type==TEXT("done") && FParse::Param(FCommandLine::Get(),TEXT("QAExit")))
        FPlatformMisc::RequestExit(false);
}

void USkotosAutoQASubsystem::Release()
{
    if (KeyOwner.IsValid() && HeldKey.IsValid())
        KeyOwner->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),HeldKey,IE_Released,0.f,false,FPlatformTime::Cycles64()));
    KeyOwner.Reset();
    HeldKey=FKey();
}

void USkotosAutoQASubsystem::Fail(const FString& Code,const FString& Why)
{
    bRunning=false;
    Release();
    Record(TEXT("issue"),Code,Why);
    Record(TEXT("done"),TEXT("Failed"));
}

void USkotosAutoQASubsystem::Finish(bool bOk,const FString& Why)
{
    if (!bOk) return Fail(TEXT("Assertion"),Why);
    Release();
    Record(TEXT("pass"),Plan->Steps[Index].Action.ToString(),Why);
    bNew=true;
    if (++Index==Plan->Steps.Num())
    {
        Index=0;
        Record(TEXT("cycle"),TEXT("Completed"));
        if (Limit>0 && Cycle+1>=Limit)
        {
            bRunning=false;
            Record(TEXT("done"),TEXT("Passed"));
        }
        ++Cycle;
    }
}

void USkotosAutoQASubsystem::CompleteAction(int32 RequestId,bool bSuccess,FString Detail)
{
    if (bRunning && !bNew && bSent && Serial==RequestId)
    {
        bSent=false;
        Finish(bSuccess,Detail);
    }
}

void USkotosAutoQASubsystem::ReportIssue(FGameplayTag Issue,FString Detail)
{
    if (bRunning) Record(TEXT("issue"),Issue.ToString(),Detail);
}

void USkotosAutoQASubsystem::Deinitialize()
{
    FTSTicker::GetCoreTicker().RemoveTicker(Handle);
    Release();
    bRunning=false;
    Super::Deinitialize();
}

bool USkotosAutoQASubsystem::Tick(float Delta)
{
    if (!bRunning) return false;
    const double Now=FPlatformTime::Seconds();
    ++Frames;
    if (Now-Sample>=1)
    {
        FPS=Frames/(Now-Sample);
        MB=FPlatformMemory::GetStats().UsedPhysical/(1024.f*1024.f);
        if (FPS<Plan->MinFPS)
        {
            LowTime+=Now-Sample;
            if (!bLow && LowTime>=Plan->LowFPSSeconds)
            {
                Record(TEXT("issue"),TEXT("LowFPS"));
                bLow=true;
            }
        }
        else { LowTime=0; bLow=false; }
        if (BaseMB<0) BaseMB=MB;
        if (Plan->GrowthMB>0 && MB-BaseMB>=Plan->GrowthMB)
        {
            Record(TEXT("issue"),TEXT("MemoryGrowth"),FString::SanitizeFloat(MB-BaseMB));
            BaseMB=MB;
        }
        Sample=Now;
        Frames=0;
        Record(TEXT("pulse"),TEXT("Alive"));
    }

    const FAutoQAStep S=Plan->Steps[Index];
    UWorld* W=GetWorld();
    APlayerController* PC=W ? W->GetFirstPlayerController() : nullptr;
    APawn* Pawn=PC ? PC->GetPawn() : nullptr;
    if (bNew)
    {
        Started=LastMove=Now;
        bNew=bSent=false;
        ++Serial;
        Origin=Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
        if (S.Action==QAMove) Direction=FRotator(0,Random.FRandRange(-180.f,180.f),0).Vector();
        Record(TEXT("begin"),S.Action.ToString(),S.Action==QAMove ? Direction.ToCompactString() : S.Argument);
    }
    const double T=Now-Started;
    if (!S.Action.IsValid()) Fail(TEXT("InvalidAction"),TEXT("Missing Gameplay Tag"));
    else if (T>=S.Timeout) Fail(S.Action==QAMap ? TEXT("LoadingTimeout") : TEXT("StepTimeout"),S.Action.ToString());
    else if (S.Action==QAPawn)
    {
        if (Pawn) Finish(true,TEXT(""));
    }
    else if (S.Action==QAMap)
    {
        if (W && W->HasBegunPlay() && W->GetMapName()==S.Argument) Finish(true,S.Argument);
    }
    else if (S.Action==QAWait)
    {
        if (T>=S.Duration) Finish(true,TEXT(""));
    }
    else if (S.Action==QAMove)
    {
        if (!Pawn) Fail(TEXT("NoPawn"),S.Action.ToString());
        else
        {
            const FVector Pos=Pawn->GetActorLocation();
            if (FVector::Dist2D(Origin,Pos)>=Plan->MinMoveCm)
            {
                Origin=Pos;
                LastMove=Now;
            }
            if (Now-LastMove>=Plan->StuckSeconds || (T>=S.Duration && LastMove==Started))
                Fail(TEXT("CharacterStuck"),Pos.ToCompactString());
            else if (T>=S.Duration) Finish(true,TEXT(""));
            else Pawn->AddMovementInput(Direction);
        }
    }
    else if (S.Action==QAJump)
    {
        ACharacter* C=Cast<ACharacter>(Pawn);
        if (!C) Fail(TEXT("NoCharacter"),TEXT("Jump requires ACharacter"));
        else if (T==0) C->Jump();
        else if (T>=S.Duration) { C->StopJumping(); Finish(true,TEXT("Input only")); }
    }
    else if (S.Action==QAKey)
    {
        if (!PC || !S.Key.IsValid()) Fail(TEXT("InvalidKey"),S.Key.ToString());
        else if (!HeldKey.IsValid())
        {
            KeyOwner=PC;
            HeldKey=S.Key;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),HeldKey,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        }
        else if (T>=S.Duration) Finish(true,TEXT("Input only"));
    }
    else if (!bSent && OnAction.IsBound())
    {
        bSent=true;
        OnAction.Broadcast(Serial,S);
    }
    return bRunning;
}
