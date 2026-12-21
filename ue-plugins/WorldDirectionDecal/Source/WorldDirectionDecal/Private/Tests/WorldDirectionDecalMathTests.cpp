#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "WorldDirectionDecalMath.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldDirectionDecalRotationTest,
    "WorldDirectionDecal.Math.ProjectionAndHeading",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorldDirectionDecalRotationTest::RunTest(const FString& Parameters)
{
    using namespace WorldDirectionDecalMath;
    const FVector CardinalDirections[] =
    {
        FVector(100, 0, 10), FVector(0, 100, -10),
        FVector(-100, 0, 0), FVector(0, -100, 0)
    };
    for (const FVector& Direction : CardinalDirections)
    {
        FQuat Rotation;
        if (!TestTrue(TEXT("Valid horizontal direction"),
            TryMakeRotation(Direction, FVector::UpVector, 0.0f, Rotation)))
        {
            continue;
        }
        TestTrue(TEXT("Local X points downward"),
            Rotation.GetAxisX().Equals(-FVector::UpVector, 0.001));
        TestTrue(TEXT("Local Y points at the target"),
            Rotation.GetAxisY().Equals(Direction.GetSafeNormal2D(), 0.001));
    }

    const FVector SlopeNormal = FVector(0.0, 0.5, 0.8660254).GetSafeNormal();
    FQuat SlopeRotation;
    if (TestTrue(TEXT("Valid slope"), TryMakeRotation(FVector(100, 100, 100),
        SlopeNormal, 0.0f, SlopeRotation)))
    {
        TestTrue(TEXT("Projection normal"), SlopeRotation.GetAxisX().Equals(-SlopeNormal, 0.001));
        TestTrue(TEXT("Heading is tangent to slope"),
            FMath::IsNearlyZero(FVector::DotProduct(SlopeRotation.GetAxisY(), SlopeNormal), 0.001));
    }

    FQuat OffsetRotation;
    if (TestTrue(TEXT("Rotation offset"), TryMakeRotation(FVector::ForwardVector,
        FVector::UpVector, 90.0f, OffsetRotation)))
    {
        TestTrue(TEXT("90 degree rotation"), OffsetRotation.GetAxisY().Equals(FVector::RightVector, 0.001));
    }

    FQuat Invalid;
    TestFalse(TEXT("No heading for vertical-only or coincident target"),
        TryMakeRotation(FVector(0, 0, 500), FVector::UpVector, 0.0f, Invalid));
    TestFalse(TEXT("Invalid ground normal"),
        TryMakeRotation(FVector::ForwardVector, FVector::ZeroVector, 0.0f, Invalid));
    return true;
}
#endif
