// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_Max.generated.h"

UCLASS(BlueprintType, Blueprintable, EditInlineNew)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Max : public UDensityFunction
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DensityFunction")
    UDensityFunction* Input1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DensityFunction")
    UDensityFunction* Input2;

    UDensityFunction_Max();

    virtual float Evaluate(const FDensityContext& Context) const override;

    FORCEINLINE static float Max(float A, float B)
    {
        return FMath::Max(A, B);
    }
};