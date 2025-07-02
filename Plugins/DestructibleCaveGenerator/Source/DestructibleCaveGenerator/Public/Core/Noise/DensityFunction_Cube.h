// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_Cube.generated.h"

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Cube : public UDensityFunction
{
    GENERATED_BODY()
public:
    UDensityFunction_Cube();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> Input;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        if (!Input) return 0.0f;
        float Value = Input->Evaluate(Context);
        return Value * Value * Value;
    }
};