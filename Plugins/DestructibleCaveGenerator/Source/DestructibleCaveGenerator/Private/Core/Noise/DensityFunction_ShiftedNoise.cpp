// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_ShiftedNoise.h"

UDensityFunction_ShiftedNoise::UDensityFunction_ShiftedNoise()
{
    ShiftX = 0.f;
    ShiftY = 0.f;
    ShiftZ = 0.f;
    NoiseSampler = nullptr;
}

float UDensityFunction_ShiftedNoise::Evaluate(const FDensityContext& Context) const
{
    if (!NoiseSampler)
    {
        // NoiseSampler가 없으면 0 반환
        return 0.f;
    }
    // Context에서 좌표 추출
    float X = Context.BlockX;
    float Y = Context.BlockY;
    float Z = Context.BlockZ;
    // 시프트 적용 후 샘플링
    return NoiseSampler->Sample3D(X + ShiftX, Y + ShiftY, Z + ShiftZ);
}