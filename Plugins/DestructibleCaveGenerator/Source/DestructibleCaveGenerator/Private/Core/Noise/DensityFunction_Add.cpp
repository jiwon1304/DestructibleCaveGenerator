// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Add.h"

UDensityFunction_Add::UDensityFunction_Add()
{
    Input1 = nullptr;
    Input2 = nullptr;
}

float UDensityFunction_Add::Evaluate(const FDensityContext& Context) const
{
    if (!Input1 || !Input2)
    {
        return 0.0f;
    }
    return Add(Input1->Evaluate(Context), Input2->Evaluate(Context));
}