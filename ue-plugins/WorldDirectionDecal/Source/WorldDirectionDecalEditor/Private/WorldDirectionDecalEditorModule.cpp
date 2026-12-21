#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogWorldDirectionDecalEditor, Log, All);

namespace
{
    constexpr const TCHAR* PackageName =
        TEXT("/WorldDirectionDecal/Materials/M_WorldDirectionDecal");
    constexpr const TCHAR* AssetName = TEXT("M_WorldDirectionDecal");

    template<typename T>
    T* MakeNode(UMaterial* Material, int32 X, int32 Y)
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(
            Material, T::StaticClass(), X, Y));
    }

    UMaterialExpressionScalarParameter* MakeScalar(UMaterial* Material,
        const FName Name, float DefaultValue, int32 X, int32 Y)
    {
        auto* Node = MakeNode<UMaterialExpressionScalarParameter>(Material, X, Y);
        Node->ParameterName = Name;
        Node->DefaultValue = DefaultValue;
        return Node;
    }

    void AddInput(UMaterialExpressionCustom* Custom, const FName Name, UMaterialExpression* Expression)
    {
        FCustomInput& Input = Custom->Inputs.AddDefaulted_GetRef();
        Input.InputName = Name;
        Input.Input.Connect(0, Expression);
    }

    void CreateDefaultMaterial()
    {
        const FString ObjectPath = FString::Printf(TEXT("%s.%s"), PackageName, AssetName);
        if (LoadObject<UMaterial>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn))
        {
            UE_LOG(LogWorldDirectionDecalEditor, Display, TEXT("Material already exists: %s"), *ObjectPath);
            return;
        }

        const FString Filename = FPackageName::LongPackageNameToFilename(
            PackageName, FPackageName::GetAssetPackageExtension());
        if (IFileManager::Get().FileExists(*Filename))
        {
            UE_LOG(LogWorldDirectionDecalEditor, Error,
                TEXT("Existing file could not be loaded; refusing to overwrite: %s"), *Filename);
            return;
        }
        if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true) &&
            !IFileManager::Get().DirectoryExists(*FPaths::GetPath(Filename)))
        {
            UE_LOG(LogWorldDirectionDecalEditor, Error,
                TEXT("Unable to create material folder: %s"), *Filename);
            return;
        }

        UPackage* Package = CreatePackage(PackageName);
        UMaterial* Material = NewObject<UMaterial>(Package, AssetName,
            RF_Public | RF_Standalone | RF_Transactional);
        Material->PreEditChange(nullptr);
        Material->MaterialDomain = MD_DeferredDecal;
        Material->BlendMode = BLEND_Translucent;

        auto* UV = MakeNode<UMaterialExpressionTextureCoordinate>(Material, -1200, -300);
        auto* RingOpacity = MakeScalar(Material, TEXT("RingOpacity"), 0.22f, -1200, -100);
        auto* RingWidth = MakeScalar(Material, TEXT("RingWidth"), 0.065f, -1200, 50);
        auto* Angle = MakeScalar(Material, TEXT("ArcAngleDegrees"), 70.0f, -1200, 200);
        auto* Opacity = MakeScalar(Material, TEXT("IndicatorOpacity"), 1.0f, -1200, 350);
        auto* Color = MakeNode<UMaterialExpressionVectorParameter>(Material, -700, -650);
        Color->ParameterName = TEXT("IndicatorColor");
        Color->DefaultValue = FLinearColor(0.05f, 0.85f, 1.0f, 1.0f);
        auto* Glow = MakeScalar(Material, TEXT("EmissiveStrength"), 0.6f, -700, -450);

        auto* Mask = MakeNode<UMaterialExpressionCustom>(Material, -700, -100);
        Mask->Description = TEXT("Direction ring and highlighted arc (+V)");
        Mask->OutputType = CMOT_Float1;
        Mask->Inputs.Reset();
        AddInput(Mask, TEXT("UV"), UV);
        AddInput(Mask, TEXT("RingOpacity"), RingOpacity);
        AddInput(Mask, TEXT("RingWidth"), RingWidth);
        AddInput(Mask, TEXT("ArcAngleDegrees"), Angle);
        AddInput(Mask, TEXT("IndicatorOpacity"), Opacity);

        // Original procedural shape: thin ring, a wider highlighted arc and tapered cap.
        // No external textures, shaders or game assets are needed.
        Mask->Code = TEXT(R"HLSL(
float2 P = (UV - 0.5) * 2.0;
float R = length(P);
float AA = max(fwidth(R), 0.002);
float W = clamp(RingWidth, 0.01, 0.3);
float Ring = 1.0 - smoothstep(W * 0.5 - AA, W * 0.5 + AA, abs(R - 0.72));
float Facing = P.y / max(R, 0.0001);
float Limit = cos(clamp(ArcAngleDegrees, 5.0, 180.0) * 0.00872664626);
float AngleAA = max(fwidth(Facing), 0.004);
float Sector = smoothstep(Limit - AngleAA, Limit + AngleAA, Facing);
float ArcHalfWidth = max(W * 0.7, 0.052);
float Arc = (1.0 - smoothstep(ArcHalfWidth - AA, ArcHalfWidth + AA, abs(R - 0.72))) * Sector;
// Triangle on the arc's outer edge deliberately makes direction readable at low angles.
float Tip = 1.0 - smoothstep(0.0, AA * 2.0, max(max(0.73 - P.y, P.y - 0.94),
    abs(P.x) - (0.94 - P.y) * 0.60));
return saturate(max(Ring * saturate(RingOpacity), max(Arc, Tip)) * IndicatorOpacity);
)HLSL");

        auto* Emissive = MakeNode<UMaterialExpressionMultiply>(Material, -380, -550);
        Emissive->A.Connect(0, Color);
        Emissive->B.Connect(0, Glow);

        auto* Data = Material->GetEditorOnlyData();
        Data->BaseColor.Connect(0, Color);
        Data->EmissiveColor.Connect(0, Emissive);
        Data->Opacity.Connect(0, Mask);

        Material->PostEditChange();
        UMaterialEditingLibrary::RecompileMaterial(Material);
        FAssetRegistryModule::AssetCreated(Material);
        Material->MarkPackageDirty();

        FSavePackageArgs SaveArgs;
        SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
        SaveArgs.SaveFlags = SAVE_None;
        const bool bSaved = UPackage::SavePackage(Package, Material, *Filename, SaveArgs);
        if (bSaved)
        {
            UE_LOG(LogWorldDirectionDecalEditor, Display,
                TEXT("Created %s. Assign this material in the component's Indicator Material property."), *ObjectPath);
        }
        else
        {
            UE_LOG(LogWorldDirectionDecalEditor, Error,
                TEXT("Material is in memory but save failed: %s. Check permissions and use Save All."), *Filename);
        }
    }
}

class FWorldDirectionDecalEditorModule final : public IModuleInterface
{
public:
    void StartupModule() override
    {
        CreateMaterialCommand = IConsoleManager::Get().RegisterConsoleCommand(
            TEXT("WorldDirectionDecal.CreateMaterial"),
            TEXT("Create and save the default procedural direction decal material in plugin content."),
            FConsoleCommandDelegate::CreateStatic(&CreateDefaultMaterial), ECVF_Default);
    }

    void ShutdownModule() override
    {
        if (CreateMaterialCommand)
        {
            IConsoleManager::Get().UnregisterConsoleObject(CreateMaterialCommand);
            CreateMaterialCommand = nullptr;
        }
    }

private:
    IConsoleObject* CreateMaterialCommand = nullptr;
};

IMPLEMENT_MODULE(FWorldDirectionDecalEditorModule, WorldDirectionDecalEditor)
