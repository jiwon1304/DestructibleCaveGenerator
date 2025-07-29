// Copyright 2025 J2K2. All Rights Reserved.

#include "Destruct/DestructTypes.h"

FBox FTerrainDestructShape::GetBounds() const
{
	{
		const FTransform WorldTransform = GetTransform();

		switch (ShapeType)
		{
		case ETerrainDestructShapeType::Sphere:
			{
				const FVector Center = WorldTransform.GetLocation();
				const float ScaledRadius = Radius * WorldTransform.GetScale3D().GetMax(); // 구는 가장 큰 축 기준
				return FBox(Center - FVector(ScaledRadius), Center + FVector(ScaledRadius));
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
					const FVector WorldPos = WorldTransform.TransformPosition(Corner * BoxHalfExtent);
					Box += WorldPos;
				}
				return Box;
			}
		default:
			return FBox(ForceInit);
		}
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
	default:
		break;
	}

	return Result;
}
