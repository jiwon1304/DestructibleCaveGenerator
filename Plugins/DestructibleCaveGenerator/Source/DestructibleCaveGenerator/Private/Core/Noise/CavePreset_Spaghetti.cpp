// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/CavePreset_Spaghetti.h"
#include "Core/Noise/DensityFunction_RangeChoice.h"
#include "Core/Noise/DensityFunction_Interpolated.h"
#include "Core/Noise/DensityFunction_ShiftedNoise.h"
#include "Core/Noise/DensityFunction_Constant.h"
#include "Core/Noise/DensityFunction_Min.h"
#include "Core/Noise/NoiseSampler.h"
#include "UObject/ConstructorHelpers.h"

UCavePreset_Spaghetti::UCavePreset_Spaghetti()
{
    CaveType = ECaveType::Spaghetti;
    MinZ = 0.0f;
    MaxZ = 256.0f;

    // Spaghetti Cave 특화 파라미터 - Perlinworm 스타일로 개선
    TunnelWidth = 0.4f;         // 더 좁은 터널 (연결성 향상)
    TunnelLength = 7.0f;        // 더 긴 터널 (길이 연장)
    DirectionBias = 1.2f;       // 더 강한 방향성 (길쭉한 형태)
    ConnectionDensity = 0.8f;   // 높은 연결 밀도

    // Noise 파라미터 - 더 긴 패턴을 위한 낮은 빈도
    NoiseSeed = 2025;
    NoiseFrequency = 0.035f;    // 낮은 빈도로 더 긴 터널 패턴
    NoiseAmplitude = 1.0f;
}

UDensityFunction* UCavePreset_Spaghetti::CreateDensityFunction()
{
    // 1. 방향성 노이즈 샘플러 (XY 우선)
    auto* Sampler = NewObject<UNoiseSampler>(this);
    Sampler->NoiseSettings.Seed = NoiseSeed;
    Sampler->NoiseSettings.Frequency = NoiseFrequency;
    // Amplitude와 DirectionBias는 FNoiseSettings에 없음 - FastNoiseLite 기본값 사용
    Sampler->SetupFNL();

    // 1.5. 기본 ShiftedNoise: 주 방향성 노이즈
    auto* PrimaryNoise = NewObject<UDensityFunction_ShiftedNoise>(this);
    PrimaryNoise->NoiseSampler = Sampler;
    PrimaryNoise->ShiftX = DirectionBias * 0.8f;  // X축 방향성
    PrimaryNoise->ShiftY = DirectionBias * 0.6f;  // Y축 약간 약한 방향성
    PrimaryNoise->ShiftZ = DirectionBias * 0.2f;  // Z축 약한 방향성 (3D 연결)

    // 1.6. 보조 ShiftedNoise: 연결성 향상을 위한 교차 패턴
    auto* SecondaryNoise = NewObject<UDensityFunction_ShiftedNoise>(this);
    SecondaryNoise->NoiseSampler = Sampler;
    SecondaryNoise->ShiftX = DirectionBias * 0.3f;  // 교차 방향
    SecondaryNoise->ShiftY = DirectionBias * 0.9f;  // 주 교차축
    SecondaryNoise->ShiftZ = DirectionBias * 0.1f;

    // 1.7. Min 조합: 두 노이즈의 최솟값으로 연결된 터널 네트워크 생성
    auto* CombinedNoise = NewObject<UDensityFunction_Min>(this);
    CombinedNoise->Input1 = PrimaryNoise;
    CombinedNoise->Input2 = SecondaryNoise;

    // 2. RangeChoice: 터널 영역 선별 - 더 넓은 범위로 연결성 향상
    auto* RangeChoice = NewObject<UDensityFunction_RangeChoice>(this);
    RangeChoice->Input = CombinedNoise;
    RangeChoice->MinInclusive = -TunnelWidth * 1.2f;  // 범위 확대로 연결성 향상
    RangeChoice->MaxExclusive = TunnelWidth * 1.2f;
    RangeChoice->WhenInRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(RangeChoice->WhenInRange)->Value = 1.0f;   // 터널 외부(암석)
    RangeChoice->WhenOutOfRange = NewObject<UDensityFunction_Constant>(this);
    Cast<UDensityFunction_Constant>(RangeChoice->WhenOutOfRange)->Value = -1.0f; // 터널 내부(동굴)

    // 4. 연결 밀도 조정(추후 확장 가능)
    // RangeChoice->ConnectionDensity = ConnectionDensity; // 필요시 DensityFunction_Composite 등에서 활용

    return RangeChoice;
}