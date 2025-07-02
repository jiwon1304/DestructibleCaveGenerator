// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DensityContext.h"

#include "DensityFunction.generated.h" // 반드시 마지막에 위치!

UCLASS(BlueprintType, Abstract)
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunction : public UObject
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Noise")
    virtual float Evaluate(const FDensityContext& Context) const PURE_VIRTUAL(UDensityFunction::Evaluate, return 0.0f;);

    // 기타 멤버 및 함수 선언
};
