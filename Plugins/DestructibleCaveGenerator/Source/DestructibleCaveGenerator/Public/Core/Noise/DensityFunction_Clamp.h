// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/DensityFunction.h"
#include "DensityFunction_Clamp.generated.h"

UCLASS(BlueprintType, Blueprintable, EditInlineNew)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Clamp : public UDensityFunction
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DensityFunction")
    UDensityFunction* Input;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clamp")
    float MinValue = 0.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clamp")
    float MaxValue = 1.f;

    UDensityFunction_Clamp();

    virtual float Evaluate(const FDensityContext& Context) const override;

    UFUNCTION(BlueprintCallable, Category = "DensityFunction")
    FORCEINLINE float Clamp(float Value, float Min, float Max) const
    {
        return FMath::Clamp(Value, Min, Max);
    }
};