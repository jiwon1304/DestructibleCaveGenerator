// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_Mul.generated.h"

UCLASS(BlueprintType, Blueprintable, EditInlineNew)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Mul : public UDensityFunction
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DensityFunction")
    UDensityFunction* Input1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DensityFunction")
    UDensityFunction* Input2;

    UDensityFunction_Mul();

    virtual float Evaluate(const FDensityContext& Context) const override;

    FORCEINLINE static float Mul(float A, float B)
    {
        return A * B;
    }
};