// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/NoiseGenerator.h"

#include "Chunk/ChunkData.h"
#include "Core/Noise/NoiseType.h"
#include "Core/Noise/PerlinNoiseType.h"

UNoiseGenerator::UNoiseGenerator()
{
	// 기본 Perlin Noise
	FNoiseLayer DefaultNoiseLayer;
	DefaultNoiseLayer.NoiseType = CreateDefaultSubobject<UPerlinNoiseType>(TEXT("DefaultPerlinNoise"));

	NoiseLayers.Add(DefaultNoiseLayer);
}

void UNoiseGenerator::GenerateChunkData(class UChunkData* ChunkData, const FIntVector& ChunkCoord)
{
	if (!ChunkData) return;

	const int ChunkSize = ChunkData->ChunkSize;
	const int Stride = ChunkSize + 1;
	for (int32 x = 0; x < Stride; ++x)
	{
		for (int32 y = 0; y < Stride; ++y)
		{
			for (int32 z = 0; z < Stride; ++z)
			{
				// 청크의 원점(복셀 그리드 기준)
				FIntVector ChunkOrigin = ChunkCoord * ChunkSize;
				// 청크 내에서의 위치
				FIntVector LocalPosition = FIntVector(x,y,z);
				// 복셀의 복셀 그리드 기준 위치
				FIntVector GridPos = ChunkOrigin + LocalPosition;
				
				float NoiseValue = 0.f;

				// 여러 NoiseSettings를 합성할 수도 있음
 				for (const FNoiseLayer& Layer : NoiseLayers)
				{
					NoiseValue += Generate3DNoise(FVector(GridPos), Layer);
				}
				// 청크 데이터에 값 기록 (예시)
				ChunkData->SetDensity(LocalPosition, NoiseValue);

				// if (z < Stride / 2)
				// {
				// 	ChunkData->SetDensity(FIntVector(x,y,z), 1);
				// }
				// else
				// {
				// 	ChunkData->SetDensity(FIntVector(x,y,z), 0);
				// }
			}
		}
	}
}

float UNoiseGenerator::Generate3DNoise(const FVector& Position, const FNoiseLayer& Layer) const
{
	if (INoiseType* NoiseType = Cast<INoiseType>(Layer.NoiseType))
	{
		return NoiseType->GetNoise(Position, Layer.Settings);
	}
	return 0.f;
}

float UNoiseGenerator::Generate2DNoise(const FVector2D& Position, const FNoiseLayer& Layer) const
{
	return Generate3DNoise(FVector(Position, 0.f), Layer);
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
