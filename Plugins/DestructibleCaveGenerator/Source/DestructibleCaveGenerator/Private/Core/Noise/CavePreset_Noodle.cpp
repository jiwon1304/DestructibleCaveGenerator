// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/CavePreset_Noodle.h"
#include "Core/Noise/DensityFunction_RangeChoice.h"
#include "Core/Noise/DensityFunction_Interpolated.h"
#include "Core/Noise/DensityFunction_ShiftedNoise.h"
#include "Core/Noise/DensityFunction_Constant.h"
#include "Core/Noise/DensityFunction_Min.h"
#include "Core/Noise/NoiseSampler.h"
#include "UObject/ConstructorHelpers.h"

UCavePreset_Noodle::UCavePreset_Noodle()
{
    CaveType = ECaveType::Noodle;
    MinZ = 0.0f;
    MaxZ = 256.0f;

    // Noodle Cave 특화 파라미터 - 얇지만 긴 연속적인 터널
    ThreadWidth = 0.35f;         // 약간 두껍게 (연결성 향상)
    TwistIntensity = 0.8f;       // 적당한 비틀림 (과도한 시프트 방지)
    ConnectionFrequency = 1.8f;  // 높은 연결 빈도
    BlendAlpha = 0.9f;           // 강한 블렌딩 (연속성 향상)
    BlendOffset = 0.1f;          // 약간의 오프셋

    // Noise 파라미터 - 더 긴 연속적인 패턴
    NoiseSeed = 3031;
    NoiseFrequency = 0.05f;      // 낮은 빈도로 긴 패턴 생성
    NoiseAmplitude = 1.0f;
}

UDensityFunction* UCavePreset_Noodle::CreateDensityFunction()
{
    // 1. NoiseSampler 생성
    auto* Sampler = NewObject<UNoiseSampler>(this);
    Sampler->NoiseSettings.Seed = NoiseSeed;
    Sampler->NoiseSettings.Frequency = NoiseFrequency;
    // Amplitude는 FNoiseSettings에 없음 - FastNoiseLite 기본값 사용
    Sampler->SetupFNL();

    // 2. 주 방향 ShiftedNoise: 긴 연속적인 실 패턴
    auto* MainThread = NewObject<UDensityFunction_ShiftedNoise>(this);
    MainThread->NoiseSampler = Sampler;
    MainThread->ShiftX = TwistIntensity * 0.7f;  // 주 방향
    MainThread->ShiftY = TwistIntensity * 0.9f;  // 강한 Y축 방향성
    MainThread->ShiftZ = TwistIntensity * 0.3f;  // 적당한 Z축 변화

    // 2.5. 보조 ShiftedNoise: 연결성을 위한 교차 실
    auto* CrossThread = NewObject<UDensityFunction_ShiftedNoise>(this);
    CrossThread->NoiseSampler = Sampler;
    CrossThread->ShiftX = TwistIntensity * 0.4f;  // 교차 방향
    CrossThread->ShiftY = TwistIntensity * 0.5f;
    CrossThread->ShiftZ = TwistIntensity * 0.6f;  // 더 강한 Z축 연결

    // 2.6. Interpolated: 두 패턴을 부드럽게 블렌딩
    auto* BlendedThreads = NewObject<UDensityFunction_Interpolated>(this);
    BlendedThreads->From = MainThread;
    BlendedThreads->To = CrossThread;
    BlendedThreads->AlphaConst = BlendAlpha;

    // 2.7. 추가 노이즈 샘플러: 더 세밀한 연결성
    auto* DetailSampler = NewObject<UNoiseSampler>(this);
    DetailSampler->NoiseSettings.Seed = NoiseSeed + 1000;
    DetailSampler->NoiseSettings.Frequency = NoiseFrequency * 2.0f;  // 더 높은 빈도로 세부 연결
    DetailSampler->SetupFNL();

    auto* DetailNoise = NewObject<UDensityFunction_ShiftedNoise>(this);
    DetailNoise->NoiseSampler = DetailSampler;
    DetailNoise->ShiftX = TwistIntensity * 0.2f;
    DetailNoise->ShiftY = TwistIntensity * 0.3f;
    DetailNoise->ShiftZ = TwistIntensity * 0.4f;

    // 2.8. Min 조합: 모든 실 패턴을 연결
    auto* CombinedThreads = NewObject<UDensityFunction_Min>(this);
    CombinedThreads->Input1 = BlendedThreads;
    CombinedThreads->Input2 = DetailNoise;

    // 3. RangeChoice: 실 같은 터널 두께 - 연결성을 위해 범위 확대
    auto* RangeChoice = NewObject<UDensityFunction_RangeChoice>(this);
    RangeChoice->Input = CombinedThreads;
    RangeChoice->MinInclusive = -ThreadWidth * 1.1f;  // 약간 확대된 범위
    RangeChoice->MaxExclusive = ThreadWidth * 1.1f;
    RangeChoice->WhenInRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(RangeChoice->WhenInRange)->Value = -1.0f;   // 터널 내부
    RangeChoice->WhenOutOfRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(RangeChoice->WhenOutOfRange)->Value = 1.0f; // 암석

    return RangeChoice;
}