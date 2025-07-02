// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/CavePreset.h"
#include "CavePreset_Noodle.generated.h"

UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UCavePreset_Noodle : public UCavePreset
{
    GENERATED_BODY()
public:
    UCavePreset_Noodle();

    // 실 같은 터널 두께
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float ThreadWidth;

    // 비틀림 강도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float TwistIntensity;

    // 연결점 빈도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float ConnectionFrequency;

    // Blend 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float BlendAlpha;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float BlendOffset;

    // Noise 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    int32 NoiseSeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float NoiseFrequency;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noodle Cave")
    float NoiseAmplitude;

    virtual UDensityFunction* CreateDensityFunction() override;
};