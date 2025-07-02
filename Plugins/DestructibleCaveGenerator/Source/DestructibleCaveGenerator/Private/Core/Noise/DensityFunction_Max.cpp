// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Max.h"

UDensityFunction_Max::UDensityFunction_Max()
{
    Input1 = nullptr;
    Input2 = nullptr;
}

float UDensityFunction_Max::Evaluate(const FDensityContext& Context) const
{
    if (!Input1 || !Input2)
    {
        return 0.0f;
    }
    return Max(Input1->Evaluate(Context), Input2->Evaluate(Context));
}