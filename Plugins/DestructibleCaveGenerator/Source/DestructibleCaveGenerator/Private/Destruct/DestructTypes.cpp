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


FFadeResult FTerrainDestructShape::ComputeFadeAndContainment(const FVector& WorldPoint, float FadeThickness) const
{
	FFadeResult Result;

	// 월드 → 로컬(스케일/회전/위치 모두 포함)
	const FVector LocalPoint = CachedInverseTransform.TransformPosition(WorldPoint);

	switch (ShapeType)
	{
	case ETerrainDestructShapeType::Sphere:
		{
			const float Dist = LocalPoint.Size();
			const float FadeStart = Radius - FadeThickness;
			const float FadeEnd   = Radius;

			Result.FadeFactor = FMath::Clamp((FadeEnd - Dist) / FadeThickness, 0.f, 1.f);
			Result.bInside    = (Dist <= Radius);
			break;
		}
	case ETerrainDestructShapeType::OBB:
		{
			const FVector AbsLocal = LocalPoint.GetAbs();
			const FVector Ext = BoxHalfExtent;
			const FVector FadeStart = Ext - FVector(FadeThickness);
			const FVector tVec = (FadeStart - AbsLocal) / FadeThickness;

			Result.FadeFactor = FMath::Min3(
				FMath::Clamp(tVec.X, 0.f, 1.f),
				FMath::Clamp(tVec.Y, 0.f, 1.f),
				FMath::Clamp(tVec.Z, 0.f, 1.f)
			);

			Result.bInside =
				(AbsLocal.X <= Ext.X) &&
				(AbsLocal.Y <= Ext.Y) &&
				(AbsLocal.Z <= Ext.Z);
			break;
		}
	case ETerrainDestructShapeType::Cone:
		{
			const float R = ConeRadius;
			const float TotalHeight = DistanceToBase + DistanceToTip;

			if (TotalHeight <= KINDA_SMALL_NUMBER)
			{
				break; // 퇴각
			}

			const float x = LocalPoint.X;
			if (x < -DistanceToBase || x > DistanceToTip)
			{
				break; // 높이 범위 밖
			}

			// x에서의 유효 반지름 (Base→Tip 선형감소)
			const float RadiusAtX = R * (DistanceToTip - x) / TotalHeight;

			const float yzDist = FVector2D(LocalPoint.Y, LocalPoint.Z).Size();
			Result.bInside = (yzDist <= RadiusAtX);
			if (Result.bInside)
			{
				Result.FadeFactor = FMath::Clamp((RadiusAtX - yzDist) / FadeThickness, 0.f, 1.f);
			}
			break;
		}
	default:
		break;
	}

	return Result;
}
