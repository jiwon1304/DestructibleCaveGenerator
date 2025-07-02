// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_Abs.generated.h"

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Abs : public UDensityFunction
{
    GENERATED_BODY()
public:
    UDensityFunction_Abs();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> Input;

    FORCEINLINE float Evaluate(const FDensityContext& Context) const override
    {
        if (!Input) return 0.0f;
        return FMath::Abs(Input->Evaluate(Context));
    }
};