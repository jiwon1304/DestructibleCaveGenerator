// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityFunction.h"
#include "NoiseSampler.h"
#include "DensityFunction_ShiftedNoise.generated.h"

/**
 * 동굴 노이즈의 핵심: 입력 좌표에 시프트를 적용한 뒤 NoiseSampler로 값을 샘플링
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction_ShiftedNoise : public UDensityFunction
{
    GENERATED_BODY()

public:
    UDensityFunction_ShiftedNoise();

    /** X축 시프트 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ShiftedNoise")
    float ShiftX;

    /** Y축 시프트 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ShiftedNoise")
    float ShiftY;

    /** Z축 시프트 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ShiftedNoise")
    float ShiftZ;

    /** 사용할 NoiseSampler */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ShiftedNoise")
    TObjectPtr<UNoiseSampler> NoiseSampler;

    virtual float Evaluate(const FDensityContext& Context) const override;
};