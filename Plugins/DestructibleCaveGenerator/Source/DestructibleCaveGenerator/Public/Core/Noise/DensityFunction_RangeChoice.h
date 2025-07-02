// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_RangeChoice.generated.h"

/**
 * 입력값이 지정된 범위 내에 있는지에 따라 다른 DensityFunction을 선택적으로 평가
 * (Minecraft RangeChoice와 동일한 범위 체크: [MinInclusive, MaxExclusive))
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_RangeChoice : public UDensityFunction
{
    GENERATED_BODY()

public:
    UDensityFunction_RangeChoice();

    /** 입력 DensityFunction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RangeChoice")
    TObjectPtr<UDensityFunction> Input;

    /** 범위: 최소(포함) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RangeChoice")
    float MinInclusive;

    /** 범위: 최대(미포함) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RangeChoice")
    float MaxExclusive;

    /** 범위 내일 때 평가할 DensityFunction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RangeChoice")
    TObjectPtr<UDensityFunction> WhenInRange;

    /** 범위 밖일 때 평가할 DensityFunction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RangeChoice")
    TObjectPtr<UDensityFunction> WhenOutOfRange;

    virtual float Evaluate(const FDensityContext& Context) const override;
};