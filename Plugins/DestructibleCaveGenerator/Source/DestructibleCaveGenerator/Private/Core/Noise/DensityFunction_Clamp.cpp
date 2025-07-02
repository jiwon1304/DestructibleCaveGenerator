// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Clamp.h"

UDensityFunction_Clamp::UDensityFunction_Clamp()
{
    Input = nullptr;
    MinValue = 0.f;
    MaxValue = 1.f;
}

float UDensityFunction_Clamp::Evaluate(const FDensityContext& Context) const
{
    if (!Input)
    {
        return 0.0f;
    }
    return Clamp(Input->Evaluate(Context), MinValue, MaxValue);
}