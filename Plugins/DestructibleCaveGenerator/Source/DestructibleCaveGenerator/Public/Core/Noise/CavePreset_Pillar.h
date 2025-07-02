// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/CavePreset.h"
#include "CavePreset_Pillar.generated.h"

UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UCavePreset_Pillar : public UCavePreset
{
    GENERATED_BODY()
public:
    UCavePreset_Pillar();

    // 기둥 두께
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float PillarThickness;

    // 기둥 밀도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float PillarDensity;

    // Z축 방향 편향
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float VerticalBias;

    // 기둥 높이 범위
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float PillarHeight;

    // Blend 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float BlendAlpha;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float BlendOffset;

    // Noise 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    int32 NoiseSeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float NoiseFrequency;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pillar Cave")
    float NoiseAmplitude;

    virtual UDensityFunction* CreateDensityFunction() override;
};