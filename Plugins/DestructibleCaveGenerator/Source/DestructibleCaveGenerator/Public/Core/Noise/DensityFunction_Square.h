// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_Square.generated.h"

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Square : public UDensityFunction
{
    GENERATED_BODY()
public:
    UDensityFunction_Square();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> Input;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        if (!Input) return 0.0f;
        float Value = Input->Evaluate(Context);
        return Value * Value;
    }
};