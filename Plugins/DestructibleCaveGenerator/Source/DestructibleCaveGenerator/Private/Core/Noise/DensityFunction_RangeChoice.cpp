// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_RangeChoice.h"

UDensityFunction_RangeChoice::UDensityFunction_RangeChoice()
{
    Input = nullptr;
    MinInclusive = 0.f;
    MaxExclusive = 1.f;
    WhenInRange = nullptr;
    WhenOutOfRange = nullptr;
}

float UDensityFunction_RangeChoice::Evaluate(const FDensityContext& Context) const
{
    if (!Input)
    {
        // 입력이 없으면 0 반환
        return 0.f;
    }
    float Value = Input->Evaluate(Context);
    // [MinInclusive, MaxExclusive) 범위 체크
    if (Value >= MinInclusive && Value < MaxExclusive)
    {
        return WhenInRange ? WhenInRange->Evaluate(Context) : 0.f;
    }
    else
    {
        return WhenOutOfRange ? WhenOutOfRange->Evaluate(Context) : 0.f;
    }
}