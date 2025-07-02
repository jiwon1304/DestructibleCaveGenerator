// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Mul.h"

UDensityFunction_Mul::UDensityFunction_Mul()
{
    Input1 = nullptr;
    Input2 = nullptr;
}

float UDensityFunction_Mul::Evaluate(const FDensityContext& Context) const
{
    if (!Input1 || !Input2)
    {
        return 0.0f;
    }
    return Mul(Input1->Evaluate(Context), Input2->Evaluate(Context));
}