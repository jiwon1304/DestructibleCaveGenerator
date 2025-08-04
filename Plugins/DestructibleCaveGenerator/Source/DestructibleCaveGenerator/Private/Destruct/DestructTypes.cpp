// Copyright 2025 J2K2. All Rights Reserved.

#include "Destruct/DestructTypes.h"
void FTerrainDestructShape::SetLocalTransform(const FTransform& InLocal)
{
	LocalTransform = InLocal;
	UpdateCachedData();
}

void FTerrainDestructShape::SetComponentWorldTransform(const FTransform& InWorld)
{
	ComponentWorldTransform = InWorld;
	UpdateCachedData();
}

void FTerrainDestructShape::UpdateCachedData()
{
	CachedWorldTransform = LocalTransform * ComponentWorldTransform;
	CachedInverseTransform = CachedWorldTransform.Inverse();

	const FVector Scale = CachedWorldTransform.GetScale3D();
	switch (ShapeType)
	{
	case ETerrainDestructShapeType::Sphere:
		{
			const FVector Center = CachedWorldTransform.GetLocation();
			const float ScaledRadius = Radius * Scale.GetMax();
			CachedBounds = FBox(Center - FVector(ScaledRadius), Center + FVector(ScaledRadius));
			break;
		}
	case ETerrainDestructShapeType::OBB:
		{
			const FVector Corners[8] = {
				FVector(-1, -1, -1), FVector(1, -1, -1),
				FVector(-1, 1, -1), FVector(1, 1, -1),
				FVector(-1, -1, 1), FVector(1, -1, 1),
				FVector(-1, 1, 1), FVector(1, 1, 1)
			};
			FBox Box(EForceInit::ForceInit);
			for (const FVector& Corner : Corners)
			{
				Box += CachedWorldTransform.TransformPosition(Corner * BoxHalfExtent);
			}
			CachedBounds = Box;
			break;
		}
	case ETerrainDestructShapeType::Cone:
		{
			const FVector LocalBaseCenter = FVector(-DistanceToBase, 0, 0);
			const FVector LocalTip = FVector(DistanceToTip, 0, 0);

			const FVector WorldBase = CachedWorldTransform.TransformPosition(LocalBaseCenter);
			const FVector WorldTip = CachedWorldTransform.TransformPosition(LocalTip);

			const float ScaledRadius = ConeRadius * FMath::Max(Scale.Y, Scale.Z);
			const FVector WorldY = CachedWorldTransform.GetRotation().GetRightVector() * ScaledRadius;
			const FVector WorldZ = CachedWorldTransform.GetRotation().GetUpVector() * ScaledRadius;
			const FVector BaseExtent = WorldY.GetAbs() + WorldZ.GetAbs();

			FBox Box(WorldBase - BaseExtent, WorldBase + BaseExtent);
			Box += WorldTip;

			CachedBounds = Box;
			break;
		}
	default:
		CachedBounds = FBox(ForceInit);
		break;
	}
}


FFadeResult FTerrainDestructShape::ComputeFadeAndContainment(const FVector& WorldPoint, const FTransform& InverseTransform, float FadeThickness) const
{
	FFadeResult Result;
	const FVector LocalPoint = InverseTransform.TransformPosition(WorldPoint);

	switch (ShapeType)
	{
	case ETerrainDestructShapeType::Sphere:
		{
			const float Dist = LocalPoint.Size();
			const float FadeStart = Radius - FadeThickness;
			const float FadeEnd = Radius;

			Result.FadeFactor = FMath::Clamp((FadeEnd - Dist) / FadeThickness, 0.f, 1.f);
			Result.bInside = Dist <= Radius;
			break;
		}
	case ETerrainDestructShapeType::OBB:
		{
			const FVector AbsLocal = LocalPoint.GetAbs();
			const FVector BoxExtent = this->BoxHalfExtent;
			const FVector FadeStart = BoxExtent - FVector(FadeThickness);
			const FVector tVec = (FadeStart - AbsLocal) / FadeThickness;

			Result.FadeFactor = FMath::Min3(
				FMath::Clamp(tVec.X, 0.f, 1.f),
				FMath::Clamp(tVec.Y, 0.f, 1.f),
				FMath::Clamp(tVec.Z, 0.f, 1.f));

			Result.bInside = 
				AbsLocal.X <= BoxExtent.X &&
				AbsLocal.Y <= BoxExtent.Y &&
				AbsLocal.Z <= BoxExtent.Z;
			break;
		}
	case ETerrainDestructShapeType::Cone:
		{
			const float R = ConeRadius;
			const float TotalHeight = DistanceToBase + DistanceToTip;

			// Handle zero-height cone to prevent division by zero
			if (TotalHeight <= KINDA_SMALL_NUMBER)
			{
				break;
			}
			
			// 1. Check if the point is within the height range of the cone [-DistanceToBase, DistanceToTip]
			const float x = LocalPoint.X;
			if (x < -DistanceToBase || x > DistanceToTip)
			{
				break; // Point is outside the cone's height range
			}
			
			// 2. Calculate the cone's radius at the point's height (x)
			// Radius is linearly interpolated from R at the base (x = -DistanceToBase) to 0 at the tip (x = DistanceToTip).
			// The formula simplifies to: R * (DistanceToTip - x) / TotalHeight
			const float RadiusAtLocalX = R * (DistanceToTip - x) / TotalHeight;
			
			// 3. Check if the point is inside the radius at that height
			const float yzDist = FVector2D(LocalPoint.Y, LocalPoint.Z).Size();

			Result.bInside = yzDist <= RadiusAtLocalX;
			if (Result.bInside)
			{
				// 4. If inside, calculate fade factor based on distance to the surface
				Result.FadeFactor = FMath::Clamp((RadiusAtLocalX - yzDist) / FadeThickness, 0.f, 1.f);
			}
			// If not inside, Result.FadeFactor remains 0.f by default
			
			break;
		}



	default:
		break;
	}

	return Result;
}
