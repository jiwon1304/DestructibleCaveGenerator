#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "UObject/Object.h"
#include "FastNoiseLite.h"
#include "NoiseGenerator.generated.h"

UENUM(BlueprintType)
enum class ENoiseType : uint8
{
    OpenSimplex2,
    OpenSimplex2S,
    Perlin,
    Cellular,
    ValueCubic,
    Value
};

UENUM(BlueprintType)
enum class EFractalType : uint8
{
    None,
    FBm,
    Ridged,
    PingPong
};

UENUM(BlueprintType)
enum class ECellularDistanceFunc : uint8
{
    Euclidean,
    EuclideanSq,
    Manhattan,
    Hybrid
};

UENUM(BlueprintType)
enum class ECellularReturnType : uint8
{
    CellValue,
    Distance,
    Distance2,
    Distance2Add,
    Distance2Sub,
    Distance2Mul,
    Distance2Div
};

UENUM(BlueprintType)
enum class EDomainWarpType : uint8
{
    None,
    OpenSimplex2,
    OpenSimplex2Reduced,
    BasicGrid
};

USTRUCT(BlueprintType)
struct FDomainWarpSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    bool bEnableDomainWarp = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    EDomainWarpType DomainWarpType = EDomainWarpType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    int32 DomainWarpSeed = 1337;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    float DomainWarpFrequency = 0.01f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    float DomainWarpAmplitude = 1.0f;
};

USTRUCT(BlueprintType)
struct FNoiseSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    ENoiseType NoiseType = ENoiseType::OpenSimplex2;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    int32 Seed = 1337;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    float Frequency = 0.1f;

    // Fractal
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fractal")
    EFractalType FractalType = EFractalType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fractal", meta=(EditCondition="FractalType!=EFractalType::None"))
    int32 FractalOctaves = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fractal", meta=(EditCondition="FractalType!=EFractalType::None"))
    float FractalLacunarity = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fractal", meta=(EditCondition="FractalType!=EFractalType::None"))
    float FractalGain = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fractal", meta=(EditCondition="FractalType==EFractalType::PingPong"))
    float FractalPingPongStrength = 2.0f;

    // Cellular
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
    ECellularDistanceFunc CellularDistanceFunc = ECellularDistanceFunc::EuclideanSq;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
    ECellularReturnType CellularReturnType = ECellularReturnType::Distance;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
    float CellularJitter = 1.0f;

    // Domain Warp (별도 구조체)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DomainWarp")
    FDomainWarpSettings DomainWarp;
};

UCLASS(BlueprintType)
class UNoiseGenerator : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    FNoiseSettings Settings;

    UFUNCTION(BlueprintCallable, Category="Noise")
    void GenerateChunkData(class UChunkData* ChunkData, const FIntVector& ChunkCoord);

    UFUNCTION(BlueprintCallable, Category="Noise")
    float Generate3DNoise(const FVector& Position) const;

    UFUNCTION(BlueprintCallable, Category="Noise")
    float Generate2DNoise(const FVector2D& Position) const;

private:
    // 내부 FastNoiseLite 인스턴스 (DomainWarp/Noise용 각각 별도)
    mutable FastNoiseLite FNLNoise;
    mutable FastNoiseLite FNLDomainWarp;

    void SetupFNL(FastNoiseLite& FNL, const FNoiseSettings& InSettings, bool bWarp = false) const;
};
