// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/CavePreset.h"
#include "Core/Noise/DensityFunction.h"
#include "Core/Noise/DensityFunction_ShiftedNoise.h"
#include "Core/Noise/DensityFunction_ZClampedGradient.h"
#include "Core/Noise/NoiseSampler.h"
#include "CavePreset_Cheese.generated.h"

/**
 * Cheese Cave 프리셋 (대형 개방형 동굴)
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UCavePreset_Cheese : public UCavePreset
{
    GENERATED_BODY()

public:
    UCavePreset_Cheese();

    // Cheese Cave 전용: 노이즈 시드
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseCave")
    int32 NoiseSeed = 1337;

    // Cheese Cave 전용: 노이즈 주파수 (낮을수록 큰 동굴)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseCave")
    float NoiseFrequency = 0.025f;

    // Cheese Cave 전용: 노이즈 진폭
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseCave")
    float NoiseAmplitude = 1.0f;

    // Cheese Cave 전용: Z축 그라디언트 시작/끝값
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseCave")
    float GradientFromValue = 0.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseCave")
    float GradientToValue = -0.8f;

    // DensityFunction 조합 생성
    virtual UDensityFunction* CreateDensityFunction() override;
};