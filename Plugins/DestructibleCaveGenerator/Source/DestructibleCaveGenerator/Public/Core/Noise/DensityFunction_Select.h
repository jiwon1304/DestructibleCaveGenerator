// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_Select.generated.h"

/**
 * 조건에 따라 두 DensityFunction 중 하나를 선택
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Select : public UDensityFunction
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    UDensityFunction* Condition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    UDensityFunction* TrueFunc;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    UDensityFunction* FalseFunc;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    float Threshold = 0.f;

    virtual float Evaluate(const FDensityContext& Context) const override
    {
        float Cond = (Condition ? Condition->Evaluate(Context) : 0.f);
        if (Cond > Threshold)
        {
            return TrueFunc ? TrueFunc->Evaluate(Context) : 0.f;
        }
        else
        {
            return FalseFunc ? FalseFunc->Evaluate(Context) : 0.f;
        }
    }
};