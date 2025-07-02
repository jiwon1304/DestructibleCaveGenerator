// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_ZClampedGradient.generated.h"

/**
 * Z축 기준으로 선형 보간(gradient) 값을 반환하는 DensityFunction
 * FromZ~ToZ 구간에서 FromValue~ToValue로 선형 변화, 그 외는 clamp
 * (Minecraft YClampedGradient → Unreal ZClampedGradient)
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_ZClampedGradient : public UDensityFunction
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gradient")
    int32 FromZ = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gradient")
    int32 ToZ = 255;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gradient")
    float FromValue = 0.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gradient")
    float ToValue = 1.f;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        float Z = Context.BlockZ;
        if (Z <= FromZ) return FromValue;
        if (Z >= ToZ) return ToValue;
        float Alpha = (Z - FromZ) / float(ToZ - FromZ);
        return FMath::Lerp(FromValue, ToValue, Alpha);
    }
};