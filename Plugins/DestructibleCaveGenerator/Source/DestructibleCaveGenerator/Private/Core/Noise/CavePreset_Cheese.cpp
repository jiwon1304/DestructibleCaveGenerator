// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/CavePreset_Cheese.h"
#include "Core/Noise/DensityFunction_ShiftedNoise.h"
#include "Core/Noise/DensityFunction_ZClampedGradient.h"
#include "Core/Noise/NoiseSampler.h"
#include "UObject/ConstructorHelpers.h"

UCavePreset_Cheese::UCavePreset_Cheese()
{
    CaveType = ECaveType::Cheese;
    MinZ = 0.0f;
    MaxZ = 256.0f;
    CaveSize = 1.0f;
    CaveFrequency = 1.0f;
    NoiseSeed = 1337;
    NoiseFrequency = 0.025f;
    NoiseAmplitude = 1.0f;
    GradientFromValue = 0.8f;
    GradientToValue = -0.8f;
}

UDensityFunction* UCavePreset_Cheese::CreateDensityFunction()
{
    // 1. ZClampedGradient 생성 (깊이에 따른 동굴 크기 변화)
    auto* Gradient = NewObject<UDensityFunction_ZClampedGradient>(this);
    Gradient->FromZ = static_cast<int32>(MinZ);
    Gradient->ToZ = static_cast<int32>(MaxZ);
    Gradient->FromValue = GradientFromValue;
    Gradient->ToValue = GradientToValue;

    // 2. NoiseSampler 생성 (저빈도, 고밀도)
    auto* Sampler = NewObject<UNoiseSampler>(this);
    Sampler->NoiseSettings.Seed = NoiseSeed;
    Sampler->NoiseSettings.Frequency = NoiseFrequency;
    // Amplitude는 FNoiseSettings에 없음 - FastNoiseLite는 내부적으로 1.0 사용
    Sampler->SetupFNL();

    // 3. ShiftedNoise 생성 (큰 공간, 부드러운 경계)
    auto* ShiftedNoise = NewObject<UDensityFunction_ShiftedNoise>(this);
    ShiftedNoise->ShiftX = 0.0f;
    ShiftedNoise->ShiftY = 0.0f;
    ShiftedNoise->ShiftZ = 0.0f;
    ShiftedNoise->NoiseSampler = Sampler;

    // 4. Cheese Cave: Gradient * ShiftedNoise (부드러운 블렌딩)
    // Unreal에서 직접 곱셈 조합이 없다면, Evaluate에서 곱해질 수 있도록 래퍼를 추가하거나,
    // 여기서는 Gradient와 ShiftedNoise를 더하는 방식으로 반환 (실제 곱셈 조합은 DensityFunction_Composite 등에서 구현 가능)
    // 임시로 Gradient + ShiftedNoise를 반환
    // 실제로는 DensityFunction_Composite(Operator=Multiply, A=Gradient, B=ShiftedNoise) 추천

    // 단일 DensityFunction만 반환 가능하므로, ShiftedNoise의 Evaluate에서 Gradient를 곱하도록 커스텀 구현 필요
    // 여기서는 ShiftedNoise만 반환 (실제 조합은 추후 확장)
    return ShiftedNoise;
}