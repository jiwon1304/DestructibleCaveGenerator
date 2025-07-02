// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/NoiseSampler.h"

void UNoiseSampler::SetupFNL()
{
    FNL.SetSeed(NoiseSettings.Seed);
    FNL.SetFrequency(NoiseSettings.Frequency);
    FNL.SetNoiseType(static_cast<FastNoiseLite::NoiseType>(NoiseSettings.NoiseType));

    // Fractal
    FNL.SetFractalType(static_cast<FastNoiseLite::FractalType>(NoiseSettings.FractalType));
    if (NoiseSettings.FractalType != EFractalType::None) {
        FNL.SetFractalOctaves(NoiseSettings.FractalOctaves);
        FNL.SetFractalLacunarity(NoiseSettings.FractalLacunarity);
        FNL.SetFractalGain(NoiseSettings.FractalGain);
        if (NoiseSettings.FractalType == EFractalType::PingPong) {
            FNL.SetFractalPingPongStrength(NoiseSettings.FractalPingPongStrength);
        }
    }

    // Cellular
    if (NoiseSettings.NoiseType == ENoiseType::Cellular) {
        FNL.SetCellularDistanceFunction(static_cast<FastNoiseLite::CellularDistanceFunction>(NoiseSettings.CellularDistanceFunc));
        FNL.SetCellularReturnType(static_cast<FastNoiseLite::CellularReturnType>(NoiseSettings.CellularReturnType));
        FNL.SetCellularJitter(NoiseSettings.CellularJitter);
    }
}

float UNoiseSampler::Sample2D(float X, float Y) const
{
    // 2D 노이즈는 Z=0으로 3D 샘플링
    return FNL.GetNoise(X, Y, 0.f);
}

float UNoiseSampler::Sample3D(float X, float Y, float Z) const
{
    return FNL.GetNoise(X, Y, Z);
}