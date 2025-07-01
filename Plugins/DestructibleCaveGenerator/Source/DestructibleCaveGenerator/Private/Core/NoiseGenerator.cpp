// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/NoiseGenerator.h"
#include "Chunk/ChunkData.h"

void UNoiseGenerator::SetupFNL(FastNoiseLite& FNL, const FNoiseSettings& InSettings, bool bWarp) const
{
	if (!bWarp) {
		// Main noise
		FNL.SetSeed(InSettings.Seed);
		FNL.SetFrequency(InSettings.Frequency);
		FNL.SetNoiseType(static_cast<FastNoiseLite::NoiseType>(InSettings.NoiseType));

		// Fractal
		FNL.SetFractalType(static_cast<FastNoiseLite::FractalType>(InSettings.FractalType));
		if (InSettings.FractalType != EFractalType::None) {
			FNL.SetFractalOctaves(InSettings.FractalOctaves);
			FNL.SetFractalLacunarity(InSettings.FractalLacunarity);
			FNL.SetFractalGain(InSettings.FractalGain);
			if (InSettings.FractalType == EFractalType::PingPong) {
				FNL.SetFractalPingPongStrength(InSettings.FractalPingPongStrength);
			}
		}

		// Cellular
		if (InSettings.NoiseType == ENoiseType::Cellular) {
			FNL.SetCellularDistanceFunction(static_cast<FastNoiseLite::CellularDistanceFunction>(InSettings.CellularDistanceFunc));
			FNL.SetCellularReturnType(static_cast<FastNoiseLite::CellularReturnType>(InSettings.CellularReturnType));
			FNL.SetCellularJitter(InSettings.CellularJitter);
		}
	} else {
		const FDomainWarpSettings& Warp = InSettings.DomainWarp;
		FNL.SetSeed(Warp.DomainWarpSeed);
		FNL.SetFrequency(Warp.DomainWarpFrequency);
		FNL.SetDomainWarpType(static_cast<FastNoiseLite::DomainWarpType>(Warp.DomainWarpType == EDomainWarpType::None
			                                                                 ? 0
			                                                                 : static_cast<int>(Warp.DomainWarpType) - 1));
		FNL.SetDomainWarpAmp(Warp.DomainWarpAmplitude);
	}
}

float UNoiseGenerator::Generate3DNoise(const FVector& Position) const
{
	// 1. Domain Warp 적용
	FVector Pos = Position;
	if (Settings.DomainWarp.bEnableDomainWarp && Settings.DomainWarp.DomainWarpType != EDomainWarpType::None)
	{
		SetupFNL(FNLDomainWarp, Settings, true);
		float x = Pos.X, y = Pos.Y, z = Pos.Z;
		FNLDomainWarp.DomainWarp(x, y, z);
		Pos.X = x; Pos.Y = y; Pos.Z = z;
	}

	// 2. FastNoiseLite 설정
	SetupFNL(FNLNoise, Settings, false);

	// 3. 샘플링
	return FNLNoise.GetNoise(Pos.X, Pos.Y, Pos.Z);
}

float UNoiseGenerator::Generate2DNoise(const FVector2D& Position) const
{
	// 2D 노이즈는 Z=0으로 3D 노이즈를 호출
	return Generate3DNoise(FVector(Position.X, Position.Y, 0.f));
}

void UNoiseGenerator::FillChunkData(FChunkData& ChunkData, const FIntVector& ChunkCoord) const
{
	const int ChunkSize = ChunkData.GetChunkSize();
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

				// TODO: Noise 합성에 관해 RnD 필요
				NoiseValue += Generate3DNoise(FVector(GridPos));
				
				// 청크 데이터에 값 기록 (예시)
				ChunkData.SetDensity(LocalPosition, NoiseValue);

				//TODO
				//노이즈로 생성하기
				FVoxelData Voxel;
				if (NoiseValue >= 0.2f)Voxel.MaterialType=0;
				else if (NoiseValue >= 0.1f)Voxel.MaterialType=1;
				else if (NoiseValue >= 0.0f)Voxel.MaterialType=2;
				else Voxel.MaterialType=0;
				// 기록
				ChunkData.SetVoxelData(LocalPosition, Voxel);
			}
		}
	}
}
