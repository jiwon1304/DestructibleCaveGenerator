// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "UObject/Object.h"
#include "FastNoiseLite/FastNoiseLite.h"
#include "Materials/MaterialInstance.h"
#include "NoiseGenerator.generated.h"

UENUM(BlueprintType)
enum class ENoiseGenerationMode : uint8
{
    Legacy      UMETA(DisplayName = "Legacy FNoiseSettings"),
    DemoScene   UMETA(DisplayName = "DemoScene")
};

UENUM(BlueprintType)
enum class ECaveNoiseType : uint8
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

    /** Whether domain warping is enabled */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    bool bEnableDomainWarp = false;

    /** Type of domain warp algorithm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    EDomainWarpType DomainWarpType = EDomainWarpType::None;

    /** Seed for domain warp noise */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    int32 DomainWarpSeed = 1337;

    /** Frequency of domain warp */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    float DomainWarpFrequency = 0.01f;

    /** Amplitude of domain warp */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    float DomainWarpAmplitude = 1.0f;
};

USTRUCT(BlueprintType)
struct FNoiseSettings
{
    GENERATED_BODY()

    /** Type of base noise */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    ECaveNoiseType NoiseType = ECaveNoiseType::OpenSimplex2;

    /** Seed for the noise generator */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    int32 Seed = 1337;

    /** Base frequency for noise */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    float Frequency = 0.1f;

    // --- Fractal Options ---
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

    // --- Cellular Options ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ECaveNoiseType::Cellular"))
    ECellularDistanceFunc CellularDistanceFunc = ECellularDistanceFunc::EuclideanSq;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ECaveNoiseType::Cellular"))
    ECellularReturnType CellularReturnType = ECellularReturnType::Distance;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ECaveNoiseType::Cellular"))
    float CellularJitter = 1.0f;

    /** Optional domain warp settings */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Domain Warp")
    FDomainWarpSettings DomainWarp;
};


struct FChunkData;
class UNoiseRouter;

UCLASS(BlueprintType)
class UNoiseGenerator : public UObject
{
    GENERATED_BODY()

public:
    /** Create default noise settings */
    UNoiseGenerator();
    
    //쓰레드 세이프할 수 있도록 각 Setting별 인스턴스 미리 생성
    /** Initialize internal noise instances and presets */
    void Initialize(TArray<UMaterialInterface*> InMaterials);
    UFUNCTION(BlueprintCallable, Category="Noise")
    void Reset();
    /** Main noise settings */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    TArray<FNoiseSettings> Settings;

    /** 노이즈 생성 모드 */
    /** Mode used for terrain noise generation */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cave System")
    ENoiseGenerationMode GenerationMode = ENoiseGenerationMode::Legacy;

    // === Blueprint 인터페이스 ===
    // === Blueprint Interface ===

    /** 노이즈 생성 모드 설정 */
    /** Set active noise generation mode */
    UFUNCTION(BlueprintCallable, Category="Cave System")
    void SetGenerationMode(ENoiseGenerationMode NewMode);

    // === 기존 메서드 ===
    /** Fill given chunk data with noise values */
    void FillChunkData(FChunkData* ChunkData, const FIntVector& ChunkCoord) const;
    
    /** Generate 3D noise value at world position */
    UFUNCTION(BlueprintCallable, Category="Noise")
    float Generate3DNoise(const FVector& Position) const;
    /** Generate 3D noise using a specific noise instance */
    float Generate3DNoise(const TSharedPtr<FastNoiseLite>& InNoiseInstance, const FVector& Position) const;
    /** Generate 2D noise value at world position */
    UFUNCTION(BlueprintCallable, Category="Noise")
    float Generate2DNoise(const FVector2D& Position) const;

private:
    /** 생성용 Material */
    /** Internal materials used for terrain generation */
    UPROPERTY()
    TArray<UMaterialInterface*> Materials;
    
    // === 생성 모드별 구현 ===
    // --- Chunk Filling Implementations ---
    /** Legacy FNoiseSettings 방식으로 청크 데이터 채우기 */
    void FillChunkDataLegacy(FChunkData* ChunkData, const FIntVector& ChunkCoord) const;
    
    /** DemoScene용 */
    void FillChunkDataDemoScene(FChunkData* ChunkData, const FIntVector& ChunkCoord) const;
    
    // === FastNoiseLite 인스턴스 캐시 ===
    // --- FastNoiseLite Caching ---

    /** 메인 노이즈 인스턴스를 위한 TMap 캐시 */
    mutable TMap<uint32, TSharedPtr<FastNoiseLite>> NoiseInstances;
    
    /** DomainWarp 인스턴스를 위한 TMap 캐시 */
    mutable TMap<uint32, TSharedPtr<FastNoiseLite>> DomainWarpInstances;
    
    /*// 각 TMap에 대한 잠금
    mutable FCriticalSection NoiseInstancesCS;
    mutable FCriticalSection DomainWarpInstancesCS;*/

    /** FNoiseSettings로부터 해시를 생성 */
    uint32 GetSettingsHash(const FNoiseSettings& InSettings) const;

    /** FDomainWarpSettings로부터 해시를 생성 */
    uint32 GetSettingsHash(const FDomainWarpSettings& InWarpSettings) const;

    /** 캐시로부터 FastNoiseLite 인스턴스를 가져오거나 생성 */
    TSharedPtr<FastNoiseLite> GetNoiseInstance(const FNoiseSettings& InSettings) const;

    /** 캐시로부터 DomainWarp FastNoiseLite 인스턴스를 가져오거나 생성 */
    TSharedPtr<FastNoiseLite> GetDomainWarpInstance(const FDomainWarpSettings& InWarpSettings) const;

    void SetupFNL(FastNoiseLite& FNL, const FNoiseSettings& InSettings, bool bWarp) const;
};
