// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/CavePreset_Pillar.h"
#include "Core/Noise/DensityFunction_RangeChoice.h"
#include "Core/Noise/DensityFunction_Interpolated.h"
#include "Core/Noise/DensityFunction_ShiftedNoise.h"
#include "Core/Noise/DensityFunction_Constant.h"
#include "Core/Noise/NoiseSampler.h"
#include "Core/Noise/DensityFunction_Max.h"
#include "Core/Noise/DensityFunction_Min.h"
#include "Core/Noise/DensityFunction_Noise.h"
#include "Core/Noise/DensityFunction_ZClampedGradient.h"

UCavePreset_Pillar::UCavePreset_Pillar()
{
    CaveType = ECaveType::Pillar;
    MinZ = 0.0f;
    MaxZ = 256.0f;

    // Pillar Cave 특화 파라미터
    PillarThickness = 0.2f;      // 기둥 두께
    PillarDensity = 0.45f;       // 기둥 밀도
    VerticalBias = 4.0f;         // Z축 방향성 (값이 클수록 길어짐)
    PillarHeight = 32.0f;        // 기둥 높이 범위
    BlendAlpha = 0.5f;
    BlendOffset = 0.0f;

    // Noise 파라미터
    NoiseSeed = 4047;
    NoiseFrequency = 0.02f;      // 기둥 간격 (값이 낮을수록 넓어짐)
    NoiseAmplitude = 1.0f;
}

UDensityFunction* UCavePreset_Pillar::CreateDensityFunction()
{
    UE_LOG(LogTemp, Warning, TEXT("[Pillar] CreateDensityFunction 진입"));
    UE_LOG(LogTemp, Warning, TEXT("[Pillar] 파라미터: PillarThickness=%.2f, PillarDensity=%.2f, VerticalBias=%.2f, NoiseFreq=%.2f"),
        PillarThickness, PillarDensity, VerticalBias, NoiseFrequency);

    // 1. Cheese 스타일 동굴 공간 DensityFunction 생성
    auto* CheeseSampler = NewObject<UNoiseSampler>(this);
    CheeseSampler->NoiseSettings.Seed = 1337;
    CheeseSampler->NoiseSettings.Frequency = 0.025f;
    CheeseSampler->SetupFNL();

    auto* CheeseCave = NewObject<UDensityFunction_Noise>(this);
    CheeseCave->NoiseSampler = CheeseSampler;
    CheeseCave->XScale = 1.0f;
    CheeseCave->ZScale = 1.0f;
    CheeseCave->YScale = 1.0f;

    // 2. Pillar(기둥) DensityFunction 생성
    auto* PillarSampler = NewObject<UNoiseSampler>(this);
    PillarSampler->NoiseSettings.Seed = NoiseSeed;
    PillarSampler->NoiseSettings.Frequency = NoiseFrequency; // Base frequency
    PillarSampler->SetupFNL();

    // Use UDensityFunction_Noise and adjust scaling to stretch the noise vertically
    auto* StretchedPillarNoise = NewObject<UDensityFunction_Noise>(this);
    StretchedPillarNoise->NoiseSampler = PillarSampler;

    // Horizontal frequency
    StretchedPillarNoise->XScale = NoiseFrequency;
    StretchedPillarNoise->YScale = NoiseFrequency;

    // Vertical frequency is reduced by VerticalBias to make pillars taller
    StretchedPillarNoise->ZScale = NoiseFrequency / VerticalBias;

    // Use RangeChoice to define the pillars
    auto* PillarShape = NewObject<UDensityFunction_RangeChoice>(this);
    PillarShape->Input = StretchedPillarNoise;
    PillarShape->MinInclusive = -PillarThickness;
    PillarShape->MaxExclusive = PillarThickness;
    PillarShape->WhenInRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(PillarShape->WhenInRange)->Value = PillarDensity;
    PillarShape->WhenOutOfRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(PillarShape->WhenOutOfRange)->Value = -1.0f;

    // 3. Max 합성: 동굴 공간과 기둥을 합친다.
    auto* MaxFunc = NewObject<UDensityFunction_Max>(this);
    MaxFunc->Input1 = CheeseCave;
    MaxFunc->Input2 = PillarShape;

    UE_LOG(LogTemp, Warning, TEXT("[Pillar] CheeseCave + PillarShape를 Max로 합성하여 반환"));

    return MaxFunc;
}