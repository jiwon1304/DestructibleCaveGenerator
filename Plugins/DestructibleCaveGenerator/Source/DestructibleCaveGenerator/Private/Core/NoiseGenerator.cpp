// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/NoiseGenerator.h"

#include "Chunk/ChunkData.h"
#include "Core/Noise/NoiseType.h"

UNoiseGenerator::UNoiseGenerator()
{
}

float UNoiseGenerator::Generate3DNoise(const FVector& Position, const FNoiseSettings& Settings,
	int32 NoiseTypeIndex) const
{
	if (NoiseTypeObjects.IsValidIndex(NoiseTypeIndex))
	{
		if (INoiseType* NoiseType = Cast<INoiseType>(NoiseTypeObjects[NoiseTypeIndex]))
		{
			return NoiseType->GetNoise(Position, Settings);
		}
	}
	return 0.f;
}

float UNoiseGenerator::Generate2DNoise(const FVector2D& Position, const FNoiseSettings& Settings,
	int32 NoiseTypeIndex) const
{
	return this->Generate3DNoise(FVector(Position, 0.f), Settings, NoiseTypeIndex);
}

void UNoiseGenerator::GenerateChunkData(class UChunkData* ChunkData, const FIntVector& ChunkCoord,
	const TArray<struct FNoiseSettings>& NoiseSettings)
{
	if (!ChunkData) return;

	// 예시: 모든 좌표에 대해 노이즈를 적용하여 데이터 생성
	for (int32 x = 0; x < ChunkData->ChunkSize; ++x)
	{
		for (int32 y = 0; y < ChunkData->ChunkSize; ++y)
		{
			for (int32 z = 0; z < ChunkData->ChunkSize; ++z)
			{
				FVector WorldPos = ChunkData->GetWorldPosition(x, y, z, ChunkCoord);
				float NoiseValue = 0.f;

				// 여러 NoiseSettings를 합성할 수도 있음
				for (int32 i = 0; i < NoiseSettings.Num(); ++i)
				{
					NoiseValue += Generate3DNoise(WorldPos, NoiseSettings[i], i % NoiseTypeObjects.Num());
				}
				// 청크 데이터에 값 기록 (예시)
				FVoxelData VoxelData;
				VoxelData.Density = NoiseValue;
				
				ChunkData->SetVoxel(x, y, z, VoxelData);
			}
		}
	}
}

// float UNoiseGenerator::PerlinNoise(const FVector& Position, const FNoiseSettings& Settings) const
// {
// 	return 0.f;
// }
//
// float UNoiseGenerator::SimplexNoise(const FVector& Position, const FNoiseSettings& Settings) const
// {
// 	return 0.f;
// }
//
// float UNoiseGenerator::RidgedNoise(const FVector& Position, const FNoiseSettings& Settings) const
// {
// 	return 0.f;
// }
