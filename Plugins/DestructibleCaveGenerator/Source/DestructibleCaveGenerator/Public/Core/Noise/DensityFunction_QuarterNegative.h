// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_QuarterNegative.generated.h"

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_QuarterNegative : public UDensityFunction
{
    GENERATED_BODY()
public:
    UDensityFunction_QuarterNegative();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> Input;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        if (!Input) return 0.0f;
        float Value = Input->Evaluate(Context);
        return Value < 0.0f ? Value * 0.25f : Value;
    }
};