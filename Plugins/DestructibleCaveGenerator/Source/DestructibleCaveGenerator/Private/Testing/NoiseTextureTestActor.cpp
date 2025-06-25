// Fill out your copyright notice in the Description page of Project Settings.

#include "Testing/NoiseTextureTestActor.h"
#include "Engine/Engine.h"

ANoiseTextureTestActor::ANoiseTextureTestActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ANoiseTextureTestActor::TestNoiseGeneration()
{
    // 1. 설정값 검증
    if (ImageWidth <= 0 || ImageHeight <= 0)
    {
        UE_LOG(LogTemp, Error, TEXT("NoiseTextureTestActor::TestNoiseGeneration - Invalid image size: %dx%d"), ImageWidth, ImageHeight);
        return;
    }

    // 2. NoiseGenerator 인스턴스 생성 및 설정 복사
    UNoiseGenerator* NoiseGen = NewObject<UNoiseGenerator>();
    if (!NoiseGen)
    {
        UE_LOG(LogTemp, Error, TEXT("NoiseTextureTestActor::TestNoiseGeneration - Failed to create UNoiseGenerator"));
        return;
    }
    NoiseGen->Settings = NoiseSettings; // 설정 복사

    // 3. 노이즈 생성
    TArray<float> NoiseData;
    NoiseData.SetNumUninitialized(ImageWidth * ImageHeight);

    const double StartTime = FPlatformTime::Seconds();
    for (int32 y = 0; y < ImageHeight; ++y)
    {
        for (int32 x = 0; x < ImageWidth; ++x)
        {
            // 2D 미리보기: Z=0
            FVector Pos((float)x, (float)y, 0.0f);
            float Value = NoiseGen->Generate3DNoise(Pos);
            NoiseData[y * ImageWidth + x] = Value;
        }
    }
    const double EndTime = FPlatformTime::Seconds();

    // 4. 정보 출력
    UE_LOG(LogTemp, Warning, TEXT("Noise Preview Generated: %dx%d (%.2f ms)"), ImageWidth, ImageHeight, (EndTime - StartTime) * 1000.0);
    UE_LOG(LogTemp, Warning, TEXT("NoiseType: %d, Seed: %d, Frequency: %f"), (int32)NoiseSettings.NoiseType, NoiseSettings.Seed, NoiseSettings.Frequency);

    // 5. 결과 검증
    if (NoiseData.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Noise generation failed - empty array."));
        return;
    }

    // 6. 통계 및 샘플 출력
    CalculateAndLogStatistics(NoiseData);

    if (SampleValuesToShow > 0)
    {
        LogSampleValues(NoiseData);
    }
}

void ANoiseTextureTestActor::CalculateAndLogStatistics(const TArray<float>& NoiseData)
{
    if (NoiseData.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot calculate statistics - data is empty."));
        return;
    }

    float MinValue = TNumericLimits<float>::Max();
    float MaxValue = TNumericLimits<float>::Lowest();
    float Sum = 0.0f;
    int32 ValidValues = 0;

    for (float Value : NoiseData)
    {
        if (FMath::IsFinite(Value))
        {
            MinValue = FMath::Min(MinValue, Value);
            MaxValue = FMath::Max(MaxValue, Value);
            Sum += Value;
            ++ValidValues;
        }
    }
    if (ValidValues == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("No valid noise values in data."));
        return;
    }

    float Average = Sum / ValidValues;
    float Range = MaxValue - MinValue;

    UE_LOG(LogTemp, Warning, TEXT("Stats - Min: %.4f, Max: %.4f, Avg: %.4f, Range: %.4f, Count: %d"), MinValue, MaxValue, Average, Range, ValidValues);

    if (bShowDetailedStats)
    {
        // 분포: 5구간
        int32 Buckets[5] = {0, 0, 0, 0, 0};
        int32 OutOfRange = 0;
        for (float Value : NoiseData)
        {
            if (FMath::IsFinite(Value))
            {
                if (Value >= 0.0f && Value <= 1.0f)
                {
                    int32 BucketIndex = FMath::Clamp(FMath::FloorToInt(Value * 5.0f), 0, 4);
                    Buckets[BucketIndex]++;
                }
                else
                {
                    OutOfRange++;
                }
            }
        }
        UE_LOG(LogTemp, Warning, TEXT("Distribution - [0.0-0.2]: %d, [0.2-0.4]: %d, [0.4-0.6]: %d, [0.6-0.8]: %d, [0.8-1.0]: %d"), Buckets[0], Buckets[1], Buckets[2], Buckets[3], Buckets[4]);
        if (OutOfRange > 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("Values out of [0,1]: %d"), OutOfRange);
        }

        // 표준편차
        float SumSqDiff = 0.0f;
        for (float Value : NoiseData)
        {
            if (FMath::IsFinite(Value))
            {
                float Diff = Value - Average;
                SumSqDiff += Diff * Diff;
            }
        }
        float Variance = SumSqDiff / ValidValues;
        float StdDev = FMath::Sqrt(Variance);
        UE_LOG(LogTemp, Warning, TEXT("Variance: %.4f, StdDev: %.4f"), Variance, StdDev);
    }
}

void ANoiseTextureTestActor::LogSampleValues(const TArray<float>& NoiseData)
{
    if (NoiseData.Num() == 0 || SampleValuesToShow <= 0)
    {
        return;
    }
    int32 NumSamples = FMath::Min(SampleValuesToShow, NoiseData.Num());
    FString SampleValues;
    for (int32 i = 0; i < NumSamples; ++i)
    {
        if (i > 0) SampleValues += TEXT(", ");
        SampleValues += FString::Printf(TEXT("%.4f"), NoiseData[i]);
    }
    UE_LOG(LogTemp, Warning, TEXT("First %d samples: %s"), NumSamples, *SampleValues);

    if (NoiseData.Num() > NumSamples * 2)
    {
        int32 MidIdx = NoiseData.Num() / 2;
        int32 LastIdx = NoiseData.Num() - 1;
        UE_LOG(LogTemp, Warning, TEXT("Middle [%d]: %.4f, Last [%d]: %.4f"), MidIdx, NoiseData[MidIdx], LastIdx, NoiseData[LastIdx]);
    }
}

FNoiseSettings ANoiseTextureTestActor::CreateNoiseSettings() const
{
    return NoiseSettings; // 그대로 반환
}