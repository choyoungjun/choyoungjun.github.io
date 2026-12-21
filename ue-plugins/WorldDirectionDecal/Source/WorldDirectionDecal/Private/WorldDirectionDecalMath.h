#pragma once

#include "CoreMinimal.h"
#include "Math/RotationMatrix.h"

namespace WorldDirectionDecalMath
{
    /**
     * Decal local +X projects into the ground; +Y corresponds to increasing V.
     * The template's arc points to +V. Offsets rotate around the ground normal.
     */
    inline bool TryMakeRotation(const FVector& WorldDelta, const FVector& GroundNormal,
        float OffsetDegrees, FQuat& OutRotation)
    {
        FVector Planar(WorldDelta.X, WorldDelta.Y, 0.0);
        if (!Planar.Normalize())
        {
            return false;
        }

        const FVector Normal = GroundNormal.GetSafeNormal();
        if (Normal.IsNearlyZero())
        {
            return false;
        }

        FVector Tangent = FVector::VectorPlaneProject(Planar, Normal);
        if (!Tangent.Normalize())
        {
            return false;
        }

        Tangent = Tangent.RotateAngleAxis(OffsetDegrees, Normal);
        OutRotation = FRotationMatrix::MakeFromXY(-Normal, Tangent).ToQuat();
        return true;
    }
}
