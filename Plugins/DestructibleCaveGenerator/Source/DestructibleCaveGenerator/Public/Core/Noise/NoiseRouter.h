// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/Noise/DensityFunction.h"
#include "Core/Noise/DensityContext.h"
#include "NoiseRouter.generated.h"

/**
 * UNoiseRouter
 * - 여러 DensityFunction(지형, 동굴, 지하수 등)을 레이어별로 관리
 * - 위치별로 최종 노이즈/밀도값을 반환
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UNoiseRouter : public UObject
{
    GENERATED_BODY()

public:
    // 레이어별 DensityFunction 등록
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category="Noise")
    TMap<FName, UDensityFunction*> LayerFunctions;

    // 레이어별로 밀도값 평가
    UFUNCTION(BlueprintCallable, Category="Noise")
    virtual float EvaluateNoiseLayer(FName Layer, float X, float Y, float Z) const;

    // FDensityContext 기반 평가 함수
    virtual float EvaluateNoiseLayer(FName Layer, const struct FDensityContext& Context) const
    {
        if (const UDensityFunction* Func = LayerFunctions.FindRef(Layer))
        {
            return Func->Evaluate(Context);
        }
        return 0.f;
    }
};