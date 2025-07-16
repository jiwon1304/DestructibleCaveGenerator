// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "UObject/Object.h"
#include "FastNoiseLite/FastNoiseLite.h"
#include "NoiseGenerator.generated.h"

UENUM(BlueprintType)
enum class ENoiseGenerationMode : uint8
{
    Legacy      UMETA(DisplayName = "Legacy FNoiseSettings"),
    CavePresets UMETA(DisplayName = "CavePreset DensityFunction"),
    Hybrid      UMETA(DisplayName = "Hybrid Blending"),
    DemoScene   UMETA(DisplayName = "DemoScene")
};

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
    ENoiseType NoiseType = ENoiseType::OpenSimplex2;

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
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
    ECellularDistanceFunc CellularDistanceFunc = ECellularDistanceFunc::EuclideanSq;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
    ECellularReturnType CellularReturnType = ECellularReturnType::Distance;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cellular", meta=(EditCondition="NoiseType==ENoiseType::Cellular"))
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
    //쓰레드 세이프할 수 있도록 각 Setting별 인스턴스 미리 생성
    /** Initialize internal noise instances and presets */
    void Initialize();
    
    /** Assign material list for runtime use */
    void SetMaterials(const TArray<UMaterialInterface*>& InMaterials) { Materials = InMaterials; }
    
    /** Main noise settings */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    TArray<FNoiseSettings> Settings;

    // NoiseRouter 참조 (DensityFunction 시스템 사용 시)
    /** External density function system (used when GenerationMode = CavePresets or Hybrid) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
    class UNoiseRouter* NoiseRouter = nullptr;

    // === 새로운 CavePreset 시스템 ===
    
    /** CavePreset 관리자 참조 */
    /** Reference to the CavePreset manager */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cave System")
    class UCavePresetManager* CavePresetManager = nullptr;

    /** 노이즈 생성 모드 */
    /** Mode used for terrain noise generation */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cave System")
    ENoiseGenerationMode GenerationMode = ENoiseGenerationMode::CavePresets;

    /** 하이브리드 모드에서의 블렌딩 비율 (0.0 = Legacy, 1.0 = CavePreset) */
    /** Blend ratio used in hybrid mode (0 = Legacy, 1 = CavePreset) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cave System",
              meta=(EditCondition="GenerationMode==ENoiseGenerationMode::Hybrid", ClampMin="0.0", ClampMax="1.0"))
    float HybridBlendRatio = 0.5f;

    // === Blueprint 인터페이스 ===
    // === Blueprint Interface ===

    /** 노이즈 생성 모드 설정 */
    /** Set active noise generation mode */
    UFUNCTION(BlueprintCallable, Category="Cave System")
    void SetGenerationMode(ENoiseGenerationMode NewMode);

    /** CavePresetManager 설정 */
    /** Assign CavePresetManager */
    UFUNCTION(BlueprintCallable, Category="Cave System")
    void SetCavePresetManager(UCavePresetManager* Manager);

    /** 하이브리드 블렌딩 비율 설정 */
    /** Set blend ratio for hybrid mode */
    UFUNCTION(BlueprintCallable, Category="Cave System")
    void SetHybridBlendRatio(float Ratio);

    // === 기존 메서드 (개선됨) ===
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
    
    /** CavePreset DensityFunction 방식으로 청크 데이터 채우기 */
    void FillChunkDataCavePresets(FChunkData* ChunkData, const FIntVector& ChunkCoord) const;
    
    /** Hybrid 방식으로 청크 데이터 채우기 */
    void FillChunkDataHybrid(FChunkData* ChunkData, const FIntVector& ChunkCoord) const;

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
