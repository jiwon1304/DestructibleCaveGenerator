// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/NoiseRouter.h"
#include "Core/Noise/DensityFunction.h"
#include "Core/Noise/DensityContext.h"
#include "Core/Noise/DensityFunction_Add.h"
#include "Core/Noise/DensityFunction_Constant.h"
#include "Core/Noise/DensityFunction_Select.h"

float UNoiseRouter::EvaluateNoiseLayer(FName Layer, float X, float Y, float Z) const
{
    if (const UDensityFunction* Func = LayerFunctions.FindRef(Layer))
    {
        FDensityContext Context(X, Z, Y); // X, Z, Y 순서로 Context 생성
        return Func->Evaluate(Context);
    }
    return 0.f;
}
