// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NoiseGenerator.generated.h"

class UNoiseTypeBase;


/**
 * 노이즈를 생성하기 위한 정보를 담은 구조체로, 특정 구간만 반환하는
 * UNoiseType(Perlin, Simplex, ...)에 변형을 줍니다.
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FNoiseSettings
{
	GENERATED_BODY()

	/**
	 * Noise 함수에서 위치를 기반으로 Sampling할 때 파라미터에 곱해줄 크기로, VoxelSize나 ChunkSize에 무관합니다.
	 * VoxelSize가 작아질수록 Frequency도 작아져야지 노이즈가 정상적으로 생성됩니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Frequency = 0.05f;
	
	/**
	 * Noise를 몇 겹으로 생성할지 결정합니다. 동일한 NoiseType에 대해서만 Octave가 됩니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Octaves = 1;

	/**
	 * 한 Octave가 올라갈 때 Amplitude에 곱해지는 수치입니다.
	 * 1보다 작을 경우 Octave가 올라갈 때 노이즈의 영향은 줄어듭니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Persistence = 0.05f;

	/**
	 * 한 Octave가 올라갈 때 Frequency에 곱해지는 수치입니다.
	 * 1보다 클 경우 Octave가 올라갈 때 노이즈는 Dense해집니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Lacunarity = 2.0f;
	
	/**
	 * Noise를 샘플링할 때 현재 복셀 위치에 더해질 offset 값입니다.
	 * 전체적인 노이즈의 형태를 이동합니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Offset = FVector::ZeroVector;

	/**
	 * 첫 번째 Octave에서 생성되는 Noise의 범위는 [-Amplitude, Amplitude]입니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Amplitude = 1.0f;
};

USTRUCT(BlueprintType)
struct FNoiseLayer
{
	GENERATED_BODY()

	/**
	 * 이 레이어를 생성할 때 사용하는 파라미터입니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
	FNoiseSettings Settings;

	/**
	 * 노이즈 생성 알고리즘
	 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Noise")
	TObjectPtr<UNoiseTypeBase> NoiseType = nullptr;
};

/**
 * 노이즈를 생성하는 클래스로, NoiseLayer에 따라서 ChunkData에 값을 채워넣습니다.
 * 현재는 Density만 채우고 있지만, 추후 필요한 데이터가 있으면 수정할 수 있습니다.
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UNoiseGenerator : public UObject
{
	GENERATED_BODY()

public:
	UNoiseGenerator();

	/**
	 * 노이즈 생성에 사용되는 파라미터
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
	TArray<FNoiseLayer> NoiseLayers;

	// 청크 데이터에서 노이즈를 통해서 Density를 채웁니다.
	UFUNCTION(BlueprintCallable)
	void GenerateChunkData(class UChunkData* ChunkData, const FIntVector& ChunkCoord);

private:	
	// 3D 노이즈 (동굴, 지형용)
	UFUNCTION(BlueprintPure, Category="Noise")
	float Generate3DNoise(const FVector& Position, const FNoiseLayer& Layer) const;

	// 2D 노이즈 (하이트맵용)
	UFUNCTION(BlueprintPure, Category="Noise")
	float Generate2DNoise(const FVector2D& Position, const FNoiseLayer& Layer) const;// private:
// 	// 다양한 노이즈 타입
// 	float PerlinNoise(const FVector& Position, const FNoiseSettings& Settings) const;
// 	float SimplexNoise(const FVector& Position, const FNoiseSettings& Settings) const;
// 	float RidgedNoise(const FVector& Position, const FNoiseSettings& Settings) const;
};
