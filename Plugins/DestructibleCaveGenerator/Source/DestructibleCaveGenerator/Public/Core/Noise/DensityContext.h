// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityContext.generated.h"

/**
 * DensityFunction 평가용 좌표 컨텍스트 (Z축 기준)
 */
USTRUCT(BlueprintType)
struct FDensityContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category="Density")
    int32 BlockX = 0;

    UPROPERTY(BlueprintReadWrite, Category="Density")
    int32 BlockZ = 0; // Z축(높이)

    UPROPERTY(BlueprintReadWrite, Category="Density")
    int32 BlockY = 0; // Y축(좌우)

    // 향후 Blender, NoiseChunk 등 확장 가능

    FDensityContext() = default;
    FDensityContext(int32 InX, int32 InZ, int32 InY)
        : BlockX(InX), BlockZ(InZ), BlockY(InY) {}
};