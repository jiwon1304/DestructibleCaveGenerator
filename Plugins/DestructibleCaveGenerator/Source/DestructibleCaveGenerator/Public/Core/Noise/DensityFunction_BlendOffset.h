// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_BlendOffset.generated.h"

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_BlendOffset : public UDensityFunction
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> From;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    TObjectPtr<UDensityFunction> To;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DensityFunction")
    float Offset = 0.0f;

    UDensityFunction_BlendOffset();

    virtual float Evaluate(const FDensityContext& Context) const override;
};