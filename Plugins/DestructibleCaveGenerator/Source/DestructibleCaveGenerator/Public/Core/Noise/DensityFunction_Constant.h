// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_Constant.generated.h"

/**
 * 항상 동일한 값을 반환하는 DensityFunction (Minecraft Constant)
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Constant : public UDensityFunction
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Constant")
    float Value = 0.f;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        return Value;
    }
};