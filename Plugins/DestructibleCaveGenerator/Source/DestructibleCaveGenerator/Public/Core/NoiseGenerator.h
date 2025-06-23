// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NoiseGenerator.generated.h"

class UNoiseType;

USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FNoiseSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Octaves = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Persistence = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Lacunarity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Offset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Amplitude = 1.0f;
};

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UNoiseGenerator : public UObject
{
	GENERATED_BODY()

public:
	UNoiseGenerator();

private:
	UPROPERTY(EditAnywhere, Instanced)
	TArray<TObjectPtr<UNoiseType>> NoiseTypeObjects;
	
	// 3D 노이즈 (동굴, 지형용)
	UFUNCTION(BlueprintPure)
	float Generate3DNoise(const FVector& Position, const FNoiseSettings& Settings, int32 NoiseTypeIndex) const;

	// 2D 노이즈 (하이트맵용)
	UFUNCTION(BlueprintPure)
	float Generate2DNoise(const FVector2D& Position, const FNoiseSettings& Settings, int32 NoiseTypeIndex) const;

	// 청크 데이터 생성
	UFUNCTION(BlueprintCallable)
	void GenerateChunkData(class UChunkData* ChunkData, const FIntVector& ChunkCoord, const TArray<struct FNoiseSettings>& NoiseSettings);

// private:
// 	// 다양한 노이즈 타입
// 	float PerlinNoise(const FVector& Position, const FNoiseSettings& Settings) const;
// 	float SimplexNoise(const FVector& Position, const FNoiseSettings& Settings) const;
// 	float RidgedNoise(const FVector& Position, const FNoiseSettings& Settings) const;
};
