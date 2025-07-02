// Copyright J2K2. All Rights Reserved.

#pragma once

#include "Core/Noise/CavePreset.h"
#include "CavePreset_Spaghetti.generated.h"

UCLASS()
class UCavePreset_Spaghetti : public UCavePreset
{
    GENERATED_BODY()
public:
    UCavePreset_Spaghetti();

    // Spaghetti Cave 특화 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float TunnelWidth;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float TunnelLength;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float DirectionBias; // XY 방향성

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float ConnectionDensity;

    // Noise 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    int32 NoiseSeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float NoiseFrequency;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaghettiCave")
    float NoiseAmplitude;

    // DensityFunction 생성 오버라이드
    virtual UDensityFunction* CreateDensityFunction() override;
};