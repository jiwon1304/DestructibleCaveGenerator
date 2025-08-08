// Copyright 2025 J2K2. All Rights Reserved.

#include "Core/NoiseGenerator.h"
#include "Chunk/ChunkData.h"
#include "Container/HeightArray.h"
#include "Container/ThreadSafeMap.h"
#include "Core/Noise/TerrainData.h"

UNoiseGenerator::UNoiseGenerator()
{}

//TSharedPtr<FastNoiseLite> NoiseInstance;
void UNoiseGenerator::Initialize(TArray<FTerrainData*> InTerrainDatas)
{
	for (auto Data : InTerrainDatas)
	{
		if (Data->UseNoise2DUpperBound)
		{
			GetNoiseInstance(Data->Noise2DUpperBound);
		}
		if (Data->UseNoise2DLowerBound)
		{
			GetNoiseInstance(Data->Noise2DLowerBound);
		}
		if (Data->UseNoise3D)
		{
			GetNoiseInstance(Data->Noise3D);
		}
		
		TerrainDatas.Add(Data);
	}

	if (TerrainDatas.IsEmpty())
	{
		UE_LOG(LogDCG, Error, TEXT("Terrain Data is not set."))
	}
}

uint32 UNoiseGenerator::GetSettingsHash(const FNoiseSettings& InSettings) const
{
    uint32 Hash = FCrc::MemCrc32(&InSettings, sizeof(FNoiseSettings));
    return Hash;
}

uint32 UNoiseGenerator::GetSettingsHash(const FDomainWarpSettings& InWarpSettings) const
{
    uint32 Hash = FCrc::MemCrc32(&InWarpSettings, sizeof(FDomainWarpSettings));
    return Hash;
}

TSharedPtr<FastNoiseLite> UNoiseGenerator::GetNoiseInstance(const FNoiseSettings& InSettings) const
{
    const uint32 Hash = GetSettingsHash(InSettings);
    if (NoiseInstances.Contains(Hash))
    {
        return NoiseInstances[Hash];
    }
	
	//병렬 처리 시 이 구간에 오면 안됨
    TSharedPtr<FastNoiseLite> NewInstance = MakeShared<FastNoiseLite>();
    SetupFNL(*NewInstance, InSettings, false);
    NoiseInstances.Add(Hash, NewInstance);
    return NewInstance;
}

TSharedPtr<FastNoiseLite> UNoiseGenerator::GetDomainWarpInstance(const FDomainWarpSettings& InWarpSettings) const
{
	//FScopeLock Lock(&DomainWarpInstancesCS);
    const uint32 Hash = GetSettingsHash(InWarpSettings);
    if (DomainWarpInstances.Contains(Hash))
    {
        return DomainWarpInstances[Hash];
    }

    TSharedPtr<FastNoiseLite> NewInstance = MakeShared<FastNoiseLite>();
    FNoiseSettings TempSettings; // SetupFNL requires FNoiseSettings
    TempSettings.DomainWarp = InWarpSettings;
    SetupFNL(*NewInstance, TempSettings, true);
    DomainWarpInstances.Add(Hash, NewInstance);
    return NewInstance;
}

void UNoiseGenerator::SetupFNL(FastNoiseLite& FNL, const FNoiseSettings& InSettings, bool bWarp) const
{
    if (!bWarp) {
        // ... (original SetupFNL logic for main noise)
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
		if (InSettings.NoiseType == ECaveNoiseType::Cellular) {
			FNL.SetCellularDistanceFunction(static_cast<FastNoiseLite::CellularDistanceFunction>(InSettings.CellularDistanceFunc));
			FNL.SetCellularReturnType(static_cast<FastNoiseLite::CellularReturnType>(InSettings.CellularReturnType));
			FNL.SetCellularJitter(InSettings.CellularJitter);
		}
    } else {
        // ... (original SetupFNL logic for domain warp)
		const FDomainWarpSettings& Warp = InSettings.DomainWarp;
		FNL.SetSeed(Warp.DomainWarpSeed);
		FNL.SetFrequency(Warp.DomainWarpFrequency);
		FNL.SetDomainWarpType(static_cast<FastNoiseLite::DomainWarpType>(Warp.DomainWarpType == EDomainWarpType::None
			                                                                 ? 0
			                                                                 : static_cast<int>(Warp.DomainWarpType) - 1));
		FNL.SetDomainWarpAmp(Warp.DomainWarpAmplitude);
    }
}

float UNoiseGenerator::Generate3DNoise(const TSharedPtr<FastNoiseLite>& InNoiseInstance, const FVector& Position) const
{
	//TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Generate3DNoise)
	if (!InNoiseInstance.IsValid())
	{
		// 유효하지 않은 인스턴스가 들어온 경우 에러를 로그하고 0을 반환
		UE_LOG(LogDCG, Warning, TEXT("Generate3DNoise called with an invalid NoiseInstance."));
		return 0.f;
	}

	return InNoiseInstance->GetNoise(Position.X, Position.Y, Position.Z);
}

float UNoiseGenerator::Generate2DNoise(const TSharedPtr<FastNoiseLite>& InNoiseInstance, const FVector2D& Position) const
{
	if (!InNoiseInstance.IsValid())
	{
		// 유효하지 않은 인스턴스가 들어온 경우 에러를 로그하고 0을 반환
		UE_LOG(LogDCG, Warning, TEXT("Generate2DNoise called with an invalid NoiseInstance."));
		return 0.f;
	}
	
	// 2D 노이즈는 Z=0으로 3D 노이즈를 호출
	return Generate3DNoise(InNoiseInstance, FVector(Position.X, Position.Y, 0.f));
}

void UNoiseGenerator::Reset()
{
	// 1. 노이즈 인스턴스 캐시 초기화
	NoiseInstances.Reset();
	DomainWarpInstances.Reset();
	// 노이즈 재생성
	for (auto Datas : TerrainDatas)
	{
		if (Datas->UseNoise2DLowerBound)
		{
			GetNoiseInstance(Datas->Noise2DLowerBound);
		}
		if (Datas->UseNoise2DUpperBound)
		{
			GetNoiseInstance(Datas->Noise2DUpperBound);
		}
		if (Datas->UseNoise3D)
		{
			GetNoiseInstance(Datas->Noise3D);
		}
	}
}

void UNoiseGenerator::FillChunkData(TSharedPtr<FChunkData> ChunkData, const FIntVector& ChunkCoord) const
{
	if (!ChunkData) return;
	
	TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::FillChunkData)

	if (TerrainDatas.IsEmpty())
	{
		UE_LOG(LogDCG, Error, TEXT("TerrainDataInfo.DataTable is null! Please assign a valid DataTable asset to TerrainManager."))
		return;
	}
	
	FIntVector2 ChunkCoord2D = {ChunkCoord.X, ChunkCoord.Y};
	using HeightMapType = TLinearArray2D<DCG_CHUNK_SIZE + 1, DCG_CHUNK_MARGIN, float>;
	static TThreadSafeMap<FHeightMapKey, HeightMapType> HeightMapMap;
	
	TArray<HeightMapType> UpperHeightMaps;
	TArray<HeightMapType> LowerHeightMaps;
	UpperHeightMaps.SetNum(TerrainDatas.Num());
	LowerHeightMaps.SetNum(TerrainDatas.Num());

	for (int32 i = 0; i < TerrainDatas.Num(); ++i)
	{
		auto& Data = TerrainDatas[i];
		if (Data->UseNoise2DUpperBound)
		{
			const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Data->Noise2DUpperBound));
			if (FoundInstance)
			{
				uint32 ParamHash = GetSettingsHash(Data->Noise2DUpperBound);
				FHeightMapKey MapKey(ChunkCoord2D, ParamHash);

				// no need to lock. Adding new element is guaranteed to be thread-safe.
				// FScopeLock Lock(&HeightMapMap.GetCriticalSection());
				if (HeightMapType* FoundMap = HeightMapMap.Find(MapKey))
				{
					UpperHeightMaps[i] = *FoundMap;
				}
				else
				{
					HeightMapType NewHeightMap;
					for (int y = -DCG_CHUNK_MARGIN; y <= DCG_CHUNK_SIZE + DCG_CHUNK_MARGIN; ++y)
					{
						for (int x = -DCG_CHUNK_MARGIN; x <= DCG_CHUNK_SIZE + DCG_CHUNK_MARGIN; ++x)
						{
							FIntVector ChunkOrigin = ChunkCoord * DCG_CHUNK_SIZE;
							FIntVector LocalPosition = FIntVector(x,y,0);
							FIntVector GridPos = ChunkOrigin + LocalPosition;
							float SurfaceHeight = Generate2DNoise(*FoundInstance, FVector2D(GridPos.X, GridPos.Y));
							NewHeightMap.Set(LocalPosition.X, LocalPosition.Y, SurfaceHeight);
						}
					}
					UpperHeightMaps[i] = NewHeightMap;
					HeightMapMap.Add(MapKey, NewHeightMap);
				}
			}
		}
		if (Data->UseNoise2DLowerBound)
		{
			const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Data->Noise2DLowerBound));
			if (FoundInstance)
			{
				uint32 ParamHash = GetSettingsHash(Data->Noise2DLowerBound);
				FHeightMapKey MapKey(ChunkCoord2D, ParamHash);

				// FScopeLock Lock(&HeightMapMap.GetCriticalSection());
				if (HeightMapType* FoundMap = HeightMapMap.Find(MapKey))
				{
					LowerHeightMaps[i] = *FoundMap;
				}
				else
				{
					HeightMapType NewHeightMap;
					for (int y = -DCG_CHUNK_MARGIN; y <= DCG_CHUNK_SIZE + DCG_CHUNK_MARGIN; ++y)
					{
						for (int x = -DCG_CHUNK_MARGIN; x <= DCG_CHUNK_SIZE + DCG_CHUNK_MARGIN; ++x)
						{
							FIntVector ChunkOrigin = ChunkCoord * DCG_CHUNK_SIZE;
							FIntVector LocalPosition = FIntVector(x,y,0);
							FIntVector GridPos = ChunkOrigin + LocalPosition;
							float SurfaceHeight = Generate2DNoise(*FoundInstance, FVector2D(GridPos.X, GridPos.Y));
							NewHeightMap.Set(LocalPosition.X, LocalPosition.Y, SurfaceHeight);
						}
					}
					LowerHeightMaps[i] = NewHeightMap;
					HeightMapMap.Add(MapKey, NewHeightMap);
				}
			}
		}
	}

	// 0. 데이터 분류 및 인덱스 매핑
	TMap<FName, int32> RowNameToIndexMap;
	TArray<int32> BaseTerrainIndices;
	TArray<int32> OreIndices;

	for (int32 i = 0; i < TerrainDatas.Num(); ++i)
	{
		RowNameToIndexMap.Add(TerrainDatas[i]->RowName, i);
		
		if (TerrainDatas[i]->bIsOre)
		{
			OreIndices.Add(i);
		}
		else
		{
			BaseTerrainIndices.Add(i);
		}
	}

	// 1. 모든 재질에 대한 DensityMap을 미리 생성하여 ChunkData에 추가합니다.
	ChunkData->DensityMap.SetNum(TerrainDatas.Num());
	for (int32 i = 0; i < TerrainDatas.Num(); ++i)
	{
		ChunkData->DensityMap[i] = ChunkDensityArray();
	}

	const ChunkDensityArray TempVoxelIterator;
	const FIntVector ChunkOrigin = ChunkCoord * DCG_CHUNK_SIZE;

	// --- Pass 1: Generate Base Terrains ---
	for (const auto& Pair : TempVoxelIterator)
	{
		const FIntVector LocalPosition = Pair.Key;
		const FIntVector GridPos = ChunkOrigin + LocalPosition;

		for (const int32 Index : BaseTerrainIndices)
		{
			const auto& Data = TerrainDatas[Index];
			float Density = DCG_CHUNK_DENSITY_MIN;

			const float UpperHeight = Data->UseNoise2DUpperBound ? UpperHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->UpperBound : Data->UpperBound;
			const float LowerHeight = Data->UseNoise2DLowerBound ? LowerHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->LowerBound : Data->LowerBound;
			constexpr float Sharpness = 2.0f;

			if (Data->UseNoise3D)
			{
				const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Data->Noise3D));
				if (FoundInstance)
				{
					const float Area = Generate3DNoise(*FoundInstance, FVector(GridPos)) - TerrainDatas[Index]->Noise3D.Cutoff;
					auto Func = [](const float A, const float X) { return A * X * X + X - A; };
					
					const float NoiseDensity = Func(-0.4, Area);
					
					const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
					const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
					const float sdf = FMath::Min(sdfUpper, sdfLower);
					
					if (sdf < -1.0f) Density = DCG_CHUNK_DENSITY_MIN;
					else if (sdf > 1.0f) Density = NoiseDensity;
					else Density = FMath::Lerp(DCG_CHUNK_DENSITY_MIN, NoiseDensity, (sdf + 1.0f) * 0.5f);
				}
			}
			else
			{
				const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
				const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
				const float sdf = FMath::Min(sdfUpper, sdfLower);
				
				// Density = FMath::Clamp(sdf, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);
				Density = FMath::Tanh(sdf);
			}
			ChunkData->DensityMap[Index].Set(LocalPosition, Density);
		}
	}

	// --- Pass 2: Generate Ores ---
	for (const auto& Pair : TempVoxelIterator)
	{
		const FIntVector LocalPosition = Pair.Key;
		const FIntVector GridPos = ChunkOrigin + LocalPosition;

		for (const int32 Index : OreIndices)
		{
			const auto& Data = TerrainDatas[Index];
			float Density = DCG_CHUNK_DENSITY_MIN;

			// 1. 이 광물이 속할 기반 지형의 인덱스를 찾습니다.
			const int32* BaseTerrainIndexPtr = RowNameToIndexMap.Find(Data->BaseTerrainRowName);

			// 2. 기반 지형이 유효하고, 해당 위치가 '내부'일 때만 광물 생성을 시도합니다.
			if (Data->IsInsideTerrain)
			{
				if (BaseTerrainIndexPtr && ChunkData->DensityMap[*BaseTerrainIndexPtr].Get(LocalPosition) + Data->OffSet > 0.0f)
				{
					const float UpperHeight = Data->UseNoise2DUpperBound ? UpperHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->UpperBound : Data->UpperBound;
					const float LowerHeight = Data->UseNoise2DLowerBound ? LowerHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->LowerBound : Data->LowerBound;
					constexpr float Sharpness = 2.0f;
					
					if (Data->UseNoise3D)
					{
						const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Data->Noise3D));
						if (FoundInstance)
						{
							const float Area = Generate3DNoise(*FoundInstance, FVector(GridPos)) - TerrainDatas[Index]->Noise3D.Cutoff;
							auto Func = [](const float A, const float X) { return A * X * X + X - A; };
							
							const float NoiseDensity = Func(-0.4, Area);
							
							const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
							const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
							const float sdf = FMath::Min(sdfUpper, sdfLower);
							
							if (sdf < -1.0f) Density = DCG_CHUNK_DENSITY_MIN;
							else if (sdf > 1.0f) Density = NoiseDensity;
							else Density = FMath::Lerp(DCG_CHUNK_DENSITY_MIN, NoiseDensity, (sdf + 1.0f) * 0.5f);
						}
					}
					else
					{
						const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
						const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
						const float sdf = FMath::Min(sdfUpper, sdfLower);
						
						// Density = FMath::Clamp(sdf, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);
						Density = FMath::Tanh(sdf);
					}
				}
			}
			else
			{
				const float UpperHeight = Data->UseNoise2DUpperBound ? UpperHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->UpperBound : Data->UpperBound;
				const float LowerHeight = Data->UseNoise2DLowerBound ? LowerHeightMaps[Index].Get(LocalPosition.X, LocalPosition.Y) * 16.f + Data->LowerBound : Data->LowerBound;
				constexpr float Sharpness = 2.0f;
					
				if (Data->UseNoise3D)
				{
					const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Data->Noise3D));
					if (FoundInstance)
					{
						const float Area = Generate3DNoise(*FoundInstance, FVector(GridPos)) - TerrainDatas[Index]->Noise3D.Cutoff;
						auto Func = [](const float A, const float X) { return A * X * X + X - A; };
							
						const float NoiseDensity = Func(-0.4, Area);
							
						const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
						const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
						const float sdf = FMath::Min(sdfUpper, sdfLower);
							
						if (sdf < -1.0f) Density = DCG_CHUNK_DENSITY_MIN;
						else if (sdf > 1.0f) Density = NoiseDensity;
						else Density = FMath::Lerp(DCG_CHUNK_DENSITY_MIN, NoiseDensity, (sdf + 1.0f) * 0.5f);
					}
				}
				else
				{
					const float sdfUpper = (UpperHeight - GridPos.Z) / Sharpness;
					const float sdfLower = (GridPos.Z - LowerHeight) / Sharpness;
					const float sdf = FMath::Min(sdfUpper, sdfLower);

					// Density = FMath::Clamp(sdf, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);
					Density = FMath::Tanh(sdf);
				}
			}
			
			// 기반 지형이 '내부'가 아니면 Density는 기본값인 CHUNK_DENSITY_MIN으로 유지됩니다.
			ChunkData->DensityMap[Index].Set(LocalPosition, Density);
		}
	}
	ChunkData->UpdateMaxDensity();
}

/*
void UNoiseGenerator::FillChunkDataDemoScene(TSharedPtr<FChunkData> ChunkData, const FIntVector& ChunkCoord) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::FillChunkDataDemoScene)

	if (Settings.IsEmpty())
	{
		UE_LOG(LogDCG, Error, TEXT("You need at least one noise setting in NoiseGenerator."));
		return;
	}

	const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Settings[0]));
	if (!FoundInstance)
	{
		ensureAlwaysMsgf(false, TEXT("Noise instance for legacy mode was not pre-cached!"));
		return;
	}
	const TSharedPtr<FastNoiseLite>& LocalNoiseInstance = *FoundInstance;

	// 준비
	const FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
	const FIntVector2 ChunkCoord2D = {ChunkCoord.X, ChunkCoord.Y};
	using HeightMapType = TLinearArray2D<CHUNK_SIZE + 1, CHUNK_MARGIN, float>;

	// SurfaceHeightMap 캐싱
	static TThreadSafeMap<FIntVector2, HeightMapType> SurfaceHeightMapMap;
	HeightMapType SurfaceHeightMap;
	{
		FScopeLock Lock(&SurfaceHeightMapMap.GetCriticalSection());
		if (HeightMapType* Found = SurfaceHeightMapMap.GetData().Find(ChunkCoord2D))
		{
			SurfaceHeightMap = *Found;
		}
		else
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::GenerateSurfaceHeightMap)
			for (int y = -CHUNK_MARGIN; y <= CHUNK_SIZE + CHUNK_MARGIN; ++y)
			for (int x = -CHUNK_MARGIN; x <= CHUNK_SIZE + CHUNK_MARGIN; ++x)
			{
				const FIntVector GridPos = ChunkOrigin + FIntVector(x, y, 0);
				float Height = Generate2DNoise(FVector2D(GridPos.X, GridPos.Y)) * 10.f - 10.f;
				SurfaceHeightMap.Set(x, y, Height);
			}
			SurfaceHeightMapMap.GetData().Add(ChunkCoord2D, SurfaceHeightMap);
		}
	}

	// RockDepthMap 캐싱
	const FVector2D RockNoiseOffset = {12.34, 56.78};
	const float RockDepthOffset = 64.f;
	static TThreadSafeMap<FIntVector2, HeightMapType> RockDepthMapMap;
	HeightMapType RockDepthMap;
	{
		FScopeLock Lock(&RockDepthMapMap.GetCriticalSection());
		if (HeightMapType* Found = RockDepthMapMap.GetData().Find(ChunkCoord2D))
		{
			RockDepthMap = *Found;
		}
		else
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::GenerateRockDepthMap)
			for (int y = -CHUNK_MARGIN; y <= CHUNK_SIZE + CHUNK_MARGIN; ++y)
			for (int x = -CHUNK_MARGIN; x <= CHUNK_SIZE + CHUNK_MARGIN; ++x)
			{
				const FIntVector GridPos = ChunkOrigin + FIntVector(x, y, 0);
				float RockDepth = Generate2DNoise(FVector2D(GridPos.X, GridPos.Y) + RockNoiseOffset) * 32.f - RockDepthOffset;
				RockDepthMap.Set(x, y, RockDepth);
			}
			RockDepthMapMap.GetData().Add(ChunkCoord2D, RockDepthMap);
		}
	}

	// 재사용용 캐시
	const int32 MaxMat = Materials.Num();
	ChunkDensityArray Grass, Dirt, Rock;
	TArray<ChunkDensityArray> Ore;
	if (MaxMat > 3)
	{
		Ore.SetNum(MaxMat - 3);
	}

	for (int z = -CHUNK_MARGIN; z <= CHUNK_SIZE + CHUNK_MARGIN; ++z)
	for (int y = -CHUNK_MARGIN; y <= CHUNK_SIZE + CHUNK_MARGIN; ++y)
	for (int x = -CHUNK_MARGIN; x <= CHUNK_SIZE + CHUNK_MARGIN; ++x)
	{
		const FIntVector Local(x, y, z);
		const FIntVector World = ChunkOrigin + Local;
		const float Surface = SurfaceHeightMap.Get(x, y);
		const float RockDepth = RockDepthMap.Get(x, y);

		// Grass
		if (MaxMat > 0)
		{
			if (World.Z > Surface - 1.f && World.Z <= Surface + 10.f)
			{
				float Density = ((10.f + Surface - 1.f) - World.Z) / 10.f * 2.f - 1.f;
				Grass.Set(Local, Density);
			}
		}

		// Dirt
		if (MaxMat > 1 && World.Z <= Surface && World.Z > RockDepth)
		{
			Dirt.Set(Local, 1.f);
		}

		// Rock
		float RockDensity = -1.f;
		if (MaxMat > 2 && World.Z <= RockDepth)
		{
			const float Area = Generate3DNoise(LocalNoiseInstance, FVector(World));
			RockDensity = -0.4f * Area * Area + Area + 0.4f;
			Rock.Set(Local, RockDensity);
		}

		// Ore
		for (int32 MatIdx = 3; MatIdx < MaxMat; ++MatIdx)
		{
			if (World.Z <= RockDepth && RockDensity > 0.f)
			{
				const FIntVector NoiseOffset = FIntVector(7 * MatIdx, 3 * MatIdx, 12345 * MatIdx);
				const float Noise = Generate3DNoise(LocalNoiseInstance, FVector(World + NoiseOffset));
				const float CutOff = 0.3f;
				float OreDensity = Noise - CutOff;
				OreDensity = FMath::Clamp(OreDensity, -1.f, 1.f);
				Ore[MatIdx - 3].Set(Local, OreDensity);
			}
		}
	}

	// 저장
	if (MaxMat > 0) ChunkData->DensityMap.Add(0, MoveTemp(Grass));
	if (MaxMat > 1) ChunkData->DensityMap.Add(1, MoveTemp(Dirt));
	if (MaxMat > 2) ChunkData->DensityMap.Add(2, MoveTemp(Rock));
	for (int32 MatIdx = 3; MatIdx < MaxMat; ++MatIdx)
	{
		ChunkData->DensityMap.Add(MatIdx, MoveTemp(Ore[MatIdx - 3]));
	}
}
*/