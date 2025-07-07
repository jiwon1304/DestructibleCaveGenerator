// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/NoiseGenerator.h"
#include "FastNoiseLite/FastNoiseLite.h"
#include "NoiseSampler.generated.h"

/**
 * UNoiseSampler
 * - FastNoiseLite 등 외부 라이브러리 및 자체 노이즈 함수 래핑
 * - 다양한 노이즈 타입/파라미터 기반 샘플링 인터페이스 제공
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UNoiseSampler : public UObject
{
    GENERATED_BODY()

public:
    // 노이즈 파라미터 구조체 참조
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    FNoiseSettings NoiseSettings;

    // FastNoiseLite 인스턴스
    FastNoiseLite FNL;

    // 파라미터 기반 FastNoiseLite 설정
    UFUNCTION(BlueprintCallable, Category="Noise")
    void SetupFNL();

    // 2D 노이즈 샘플링
    UFUNCTION(BlueprintCallable, Category="Noise")
    virtual float Sample2D(float X, float Y) const;

    // 3D 노이즈 샘플링
    UFUNCTION(BlueprintCallable, Category="Noise")
    virtual float Sample3D(float X, float Y, float Z) const;
};