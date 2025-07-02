// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "DensityFunction_Interpolated.generated.h"

/**
 * 두 DensityFunction 사이를 보간(선형 보간)하는 함수
 * Alpha는 DensityFunction 또는 상수값으로 지정 가능
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_Interpolated : public UDensityFunction
{
    GENERATED_BODY()

public:
    UDensityFunction_Interpolated();

    /** 시작 DensityFunction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interpolated")
    TObjectPtr<UDensityFunction> From;

    /** 끝 DensityFunction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interpolated")
    TObjectPtr<UDensityFunction> To;

    /** 보간 인자 (DensityFunction) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interpolated")
    TObjectPtr<UDensityFunction> AlphaFunc;

    /** 보간 인자 (상수, AlphaFunc가 없을 때 사용) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interpolated")
    float AlphaConst;

    virtual float Evaluate(const FDensityContext& Context) const override;
};