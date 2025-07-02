// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Min.h"

UDensityFunction_Min::UDensityFunction_Min()
{
    Input1 = nullptr;
    Input2 = nullptr;
}

float UDensityFunction_Min::Evaluate(const FDensityContext& Context) const
{
    if (!Input1 || !Input2)
    {
        return 0.0f;
    }
    return Min(Input1->Evaluate(Context), Input2->Evaluate(Context));
}