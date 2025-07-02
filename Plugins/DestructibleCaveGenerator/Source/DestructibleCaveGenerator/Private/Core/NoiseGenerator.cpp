// Copyright J2K2. All Rights Reserved.

#include "Core/NoiseGenerator.h"
#include "Chunk/ChunkData.h"
#include "Core/Noise/NoiseRouter.h"
#include "Core/Noise/DensityContext.h"
#include "Core/CavePresetManager.h"
#include "Core/Noise/CavePreset.h"
#include "Core/Noise/DensityFunction.h"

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

void UNoiseGenerator::SetGenerationMode(ENoiseGenerationMode NewMode)
{
	GenerationMode = NewMode;
	UE_LOG(LogTemp, Log, TEXT("UNoiseGenerator::SetGenerationMode - Changed to %d"), (int32)GenerationMode);
}

void UNoiseGenerator::SetCavePresetManager(UCavePresetManager* Manager)
{
	CavePresetManager = Manager;
	
	if (Manager)
	{
		UE_LOG(LogTemp, Log, TEXT("UNoiseGenerator::SetCavePresetManager - Successfully set CavePresetManager"));
		
		// 현재 ActivePreset 상태 확인
		UCavePreset* ActivePreset = Manager->GetActiveCavePreset();
		if (ActivePreset)
		{
			UE_LOG(LogTemp, Log, TEXT("UNoiseGenerator::SetCavePresetManager - ActivePreset is set: %s"), *ActivePreset->GetName());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::SetCavePresetManager - ActivePreset is null, CavePresets mode will fallback to Legacy"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::SetCavePresetManager - Manager is null"));
	}
}

void UNoiseGenerator::SetHybridBlendRatio(float Ratio)
{
	HybridBlendRatio = FMath::Clamp(Ratio, 0.0f, 1.0f);
	UE_LOG(LogTemp, Log, TEXT("UNoiseGenerator::SetHybridBlendRatio - Set to %f"), HybridBlendRatio);
}

void UNoiseGenerator::FillChunkData(FChunkData& ChunkData, const FIntVector& ChunkCoord) const
{
	// 생성 모드에 따라 분기
	switch (GenerationMode)
	{
	case ENoiseGenerationMode::Legacy:
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		break;
		
	case ENoiseGenerationMode::CavePresets:
		FillChunkDataCavePresets(ChunkData, ChunkCoord);
		break;
		
	case ENoiseGenerationMode::Hybrid:
		FillChunkDataHybrid(ChunkData, ChunkCoord);
		break;
		
	default:
		UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkData - Unknown GenerationMode, falling back to Legacy"));
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		break;
	}
}

void UNoiseGenerator::FillChunkDataLegacy(FChunkData& ChunkData, const FIntVector& ChunkCoord) const
{
	// 기존 코드 그대로 유지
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
				FIntVector LocalPosition = FIntVector(x, y, z);
				// 복셀의 복셀 그리드 기준 위치
				FIntVector GridPos = ChunkOrigin + LocalPosition;

				float NoiseValue = 0.f;

				// DensityFunction 시스템이 연결되어 있다면 FDensityContext 기반 평가 사용
				if (NoiseRouter && NoiseRouter->LayerFunctions.Contains("FinalDensity"))
				{
					FDensityContext Context(GridPos.X, GridPos.Z, GridPos.Y);
					NoiseValue += NoiseRouter->EvaluateNoiseLayer("FinalDensity", Context);
				}
				else
				{
					NoiseValue += Generate3DNoise(FVector(GridPos));
				}
				
				// 청크 데이터에 값 기록
				ChunkData.SetDensity(LocalPosition, NoiseValue);

				// Legacy 머티리얼 로직
				FVoxelData Voxel;
				if (NoiseValue >= 0.2f) Voxel.MaterialType = 0;
				else if (NoiseValue >= 0.1f) Voxel.MaterialType = 1;
				else if (NoiseValue >= 0.0f) Voxel.MaterialType = 2;
				else Voxel.MaterialType = 0;
				
				ChunkData.SetVoxelData(LocalPosition, Voxel);
			}
		}
	}
}

void UNoiseGenerator::FillChunkDataCavePresets(FChunkData& ChunkData, const FIntVector& ChunkCoord) const
{
	// 상세한 디버그 로그 추가
	if (!CavePresetManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - CavePresetManager is null, falling back to Legacy"));
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		return;
	}
	
	UCavePreset* ActivePreset = CavePresetManager->GetActiveCavePreset();
	if (!ActivePreset)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - ActivePreset is null (CavePresetManager exists but no active preset), falling back to Legacy"));
		
		// 사용 가능한 프리셋 목록 출력
		TArray<FName> AvailablePresets = CavePresetManager->GetAvailablePresetNames();
		if (AvailablePresets.Num() > 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - Available presets in library: %d"), AvailablePresets.Num());
			for (const FName& PresetName : AvailablePresets)
			{
				UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - Available preset: %s"), *PresetName.ToString());
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - No presets available in library"));
		}
		
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		return;
	}
	
	UE_LOG(LogTemp, VeryVerbose, TEXT("UNoiseGenerator::FillChunkDataCavePresets - Using ActivePreset: %s"), *ActivePreset->GetName());

	UDensityFunction* DensityFunc = CavePresetManager->GetCurrentDensityFunction();
	if (!DensityFunc)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNoiseGenerator::FillChunkDataCavePresets - No DensityFunction available, falling back to Legacy"));
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		return;
	}

	const int ChunkSize = ChunkData.GetChunkSize();
	const int Stride = ChunkSize + 1;
	
	for (int32 x = 0; x < Stride; ++x)
	{
		for (int32 y = 0; y < Stride; ++y)
		{
			for (int32 z = 0; z < Stride; ++z)
			{
				FIntVector ChunkOrigin = ChunkCoord * ChunkSize;
				FIntVector LocalPosition = FIntVector(x, y, z);
				FIntVector GridPos = ChunkOrigin + LocalPosition;

				// DensityFunction 평가
				FDensityContext Context(GridPos.X, GridPos.Z, GridPos.Y);
				float DensityValue = DensityFunc->Evaluate(Context);
				ChunkData.SetDensity(LocalPosition, DensityValue);

				// DensityFunction 기반 머티리얼 결정
				FVoxelData Voxel;
				if (DensityValue < -0.5f) Voxel.MaterialType = 0;      // 공기
				else if (DensityValue < 0.0f) Voxel.MaterialType = 3;  // 동굴 경계
				else if (DensityValue < 0.5f) Voxel.MaterialType = 1;  // 일반 암석
				else Voxel.MaterialType = 2;                           // 단단한 암석
				
				ChunkData.SetVoxelData(LocalPosition, Voxel);
			}
		}
	}
}

void UNoiseGenerator::FillChunkDataHybrid(FChunkData& ChunkData, const FIntVector& ChunkCoord) const
{
	const int ChunkSize = ChunkData.GetChunkSize();
	const int Stride = ChunkSize + 1;
	
	for (int32 x = 0; x < Stride; ++x)
	{
		for (int32 y = 0; y < Stride; ++y)
		{
			for (int32 z = 0; z < Stride; ++z)
			{
				FIntVector ChunkOrigin = ChunkCoord * ChunkSize;
				FIntVector LocalPosition = FIntVector(x, y, z);
				FIntVector GridPos = ChunkOrigin + LocalPosition;

				// Legacy 노이즈값
				float LegacyValue = Generate3DNoise(FVector(GridPos));
				
				// CavePreset 값
				float CavePresetValue = 0.0f;
				if (CavePresetManager && CavePresetManager->GetActiveCavePreset())
				{
					if (UDensityFunction* DensityFunc = CavePresetManager->GetCurrentDensityFunction())
					{
						FDensityContext Context(GridPos.X, GridPos.Z, GridPos.Y);
						CavePresetValue = DensityFunc->Evaluate(Context);
					}
				}
				
				// 블렌딩
				float BlendedValue = FMath::Lerp(LegacyValue, CavePresetValue, HybridBlendRatio);
				ChunkData.SetDensity(LocalPosition, BlendedValue);

				// 블렌딩된 값에 기반한 머티리얼 결정
				FVoxelData Voxel;
				if (BlendedValue < -0.3f) Voxel.MaterialType = 0;
				else if (BlendedValue < 0.0f) Voxel.MaterialType = 3;
				else if (BlendedValue < 0.3f) Voxel.MaterialType = 1;
				else Voxel.MaterialType = 2;
				
				ChunkData.SetVoxelData(LocalPosition, Voxel);
			}
		}
	}
}
