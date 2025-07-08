// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunctionBlueprintLibrary.h"
#include "Core/Noise/DensityFunction.h"
#include "Core/Noise/DensityFunction_Noise.h"
#include "Core/Noise/DensityFunction_Constant.h"
#include "Core/Noise/DensityFunction_Add.h"
#include "Core/Noise/DensityFunction_Min.h"
#include "Core/Noise/DensityFunction_Max.h"
#include "Core/Noise/DensityFunction_Clamp.h"
#include "Core/Noise/NoiseSampler.h"

// Helper function to create a new DensityFunction object of a given class
// This is needed because the nodes themselves are static and don't have an owner.
// We use the BlueprintFunctionLibrary itself as a transient outer object.
template<class T>
T* NewDensityFunction(UObject* Outer)
{
    return NewObject<T>(GetTransientPackage());
}

UDensityFunction* UDensityFunctionBlueprintLibrary::MakeNoise(UObject* Outer, TSubclassOf<UNoiseSampler> NoiseSamplerClass, float XScale, float YScale, float ZScale)
{
    if (!Outer || !NoiseSamplerClass)
    {
        return nullptr;
    }

    UDensityFunction_Noise* NoiseFunction = NewObject<UDensityFunction_Noise>(Outer);
    NoiseFunction->NoiseSampler = NewObject<UNoiseSampler>(NoiseFunction, NoiseSamplerClass);
    NoiseFunction->XScale = XScale;
    NoiseFunction->YScale = YScale;
    NoiseFunction->ZScale = ZScale;
    return NoiseFunction;
}

UDensityFunction* UDensityFunctionBlueprintLibrary::MakeConstant(UObject* Outer, float Value)
{
    if (!Outer) return nullptr;
    UDensityFunction_Constant* ConstantFunction = NewObject<UDensityFunction_Constant>(Outer);
    ConstantFunction->Value = Value;
    return ConstantFunction;
}

UDensityFunction* UDensityFunctionBlueprintLibrary::Add(UObject* Outer, UDensityFunction* Input1, UDensityFunction* Input2)
{
    if (!Outer || !Input1 || !Input2) return nullptr;
    UDensityFunction_Add* AddFunction = NewObject<UDensityFunction_Add>(Outer);
    AddFunction->Input1 = Input1;
    AddFunction->Input2 = Input2;
    return AddFunction;
}

UDensityFunction* UDensityFunctionBlueprintLibrary::Min(UObject* Outer, UDensityFunction* Input1, UDensityFunction* Input2)
{
    if (!Outer || !Input1 || !Input2) return nullptr;
    UDensityFunction_Min* MinFunction = NewObject<UDensityFunction_Min>(Outer);
    MinFunction->Input1 = Input1;
    MinFunction->Input2 = Input2;
    return MinFunction;
}

UDensityFunction* UDensityFunctionBlueprintLibrary::Max(UObject* Outer, UDensityFunction* Input1, UDensityFunction* Input2)
{
    if (!Outer || !Input1 || !Input2) return nullptr;
    UDensityFunction_Max* MaxFunction = NewObject<UDensityFunction_Max>(Outer);
    MaxFunction->Input1 = Input1;
    MaxFunction->Input2 = Input2;
    return MaxFunction;
}

UDensityFunction* UDensityFunctionBlueprintLibrary::Clamp(UObject* Outer, UDensityFunction* Source, float Min, float Max)
{
    if (!Outer || !Source) return nullptr;
    UDensityFunction_Clamp* ClampFunction = NewObject<UDensityFunction_Clamp>(Outer);
    ClampFunction->Input = Source;
    ClampFunction->MinValue = Min;
    ClampFunction->MaxValue = Max;
    return ClampFunction;
}
