// Copyright 2025 J2K2. All Rights Reserved.

#include "Core/NoiseGenerator.h"
#include "Chunk/ChunkData.h"
#include "Container/HeightArray.h"
#include "Container/ThreadSafeMap.h"

DCG_DISABLE_OPTIMIZATION

UNoiseGenerator::UNoiseGenerator()
{
	if (Settings.IsEmpty())
	{
		Settings.Add(FNoiseSettings());
	}
}

//TSharedPtr<FastNoiseLite> NoiseInstance;
void UNoiseGenerator::Initialize(TArray<UMaterialInterface*> InMaterials)
{
	for (auto Setting : Settings)
	{
		GetNoiseInstance(Setting);
	}
	Materials = InMaterials;
	if (Materials.IsEmpty())
	{
		UE_LOG(LogDCG, Error, TEXT("Material List is not set."))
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

float UNoiseGenerator::Generate3DNoise(const FVector& Position) const
{
	//TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Generate3DNoise)
    FVector Pos = Position;
	//일단 무시
    /*if (Settings.DomainWarp.bEnableDomainWarp && Settings.DomainWarp.DomainWarpType != EDomainWarpType::None)
    {
        TSharedPtr<FastNoiseLite> WarpInstance = GetDomainWarpInstance(Settings.DomainWarp);
        float x = Pos.X, y = Pos.Y, z = Pos.Z;
        WarpInstance->DomainWarp(x, y, z);
        Pos.X = x; Pos.Y = y; Pos.Z = z;
    }*/

    TSharedPtr<FastNoiseLite> NoiseInstance = GetNoiseInstance(Settings[0]);
    return NoiseInstance->GetNoise(Pos.X, Pos.Y, Pos.Z);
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

float UNoiseGenerator::Generate2DNoise(const FVector2D& Position) const
{
	// 2D 노이즈는 Z=0으로 3D 노이즈를 호출
	return Generate3DNoise(FVector(Position.X, Position.Y, 0.f));
}

void UNoiseGenerator::Reset()
{
	// 1. 노이즈 인스턴스 캐시 초기화
	NoiseInstances.Reset();
	DomainWarpInstances.Reset();
	// 노이즈 재생성
	for (auto Setting : Settings)
	{
		GetNoiseInstance(Setting);
	}
}


void UNoiseGenerator::SetGenerationMode(ENoiseGenerationMode NewMode)
{
	GenerationMode = NewMode;
	UE_LOG(LogDCG, Log, TEXT("UNoiseGenerator::SetGenerationMode - Changed to %d"), (int32)GenerationMode);
}

void UNoiseGenerator::FillChunkData(FChunkData* ChunkData, const FIntVector& ChunkCoord) const
{
	if (!ChunkData) return;
	
	// 생성 모드에 따라 분기
	switch (GenerationMode)
	{
	case ENoiseGenerationMode::Legacy:
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		break;

	case ENoiseGenerationMode::DemoScene:
		FillChunkDataDemoScene(ChunkData, ChunkCoord);
		break;
			
	default:
		UE_LOG(LogDCG, Warning, TEXT("UNoiseGenerator::FillChunkData - Unknown GenerationMode, falling back to Legacy"));
		FillChunkDataLegacy(ChunkData, ChunkCoord);
		break;
	}
}

void UNoiseGenerator::FillChunkDataLegacy(FChunkData* ChunkData, const FIntVector& ChunkCoord) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::FillChunkDataLegacy)

	// 루프에 진입하기 전에 필요한 NoiseInstance를 지역 변수에 단 한 번만 가져옴
	TSharedPtr<FastNoiseLite> LocalNoiseInstance = nullptr;

	//미리 생성되어 있어야 함
	const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Settings[0]));
	if (FoundInstance)
	{
		LocalNoiseInstance = *FoundInstance;
	}
	else
	{
		// 병렬 처리 중에 이 경로로 들어오면 안 됩니다.
		// 만약 들어왔다면, Init 단계에서 인스턴스가 생성되지 않았다는 의미입니다.
		ensureAlwaysMsgf(false, TEXT("Noise instance for legacy mode was not pre-cached!"));
		return; // 또는 에러 처리
	}
	
	for (int32 idx = 0; idx < Materials.Num(); ++idx)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::PerMaterial)
		ChunkDensityArray Densities;
		FIntVector IdxVector = FIntVector(idx<<10,idx<<14,idx<<6);
		// 청크의 원점(복셀 그리드 기준)
		FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
		for (auto Pair : Densities)
		{
			// 청크 내에서의 위치
			FIntVector LocalPosition = Pair.Key;
			// 복셀의 복셀 그리드 기준 위치
			FIntVector GridPos = ChunkOrigin + LocalPosition;

			float NoiseValue = Generate3DNoise(LocalNoiseInstance,FVector(GridPos + IdxVector));
									
			Densities.Set(Pair.Key, NoiseValue);
		}
		ChunkData->DensityMap.Add(idx, MoveTemp(Densities));
	}	
}
void UNoiseGenerator::FillChunkDataDemoScene(FChunkData* ChunkData, const FIntVector& ChunkCoord) const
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

/*// FCaveMarchingCubes::GenerateMeshDemoScene 참고
void UNoiseGenerator::FillChunkDataDemoScene(FChunkData* ChunkData, const FIntVector& ChunkCoord) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::FillChunkDataDemoScene)
	
	// 루프에 진입하기 전에 필요한 NoiseInstance를 지역 변수에 단 한 번만 가져옴
	TSharedPtr<FastNoiseLite> LocalNoiseInstance = nullptr;

	if (Settings.IsEmpty())
	{
		UE_LOG(LogDCG, Error, TEXT("You need at least one noise setting in NoiseGenerator."))
		return;
	}
	const TSharedPtr<FastNoiseLite>* FoundInstance = NoiseInstances.Find(GetSettingsHash(Settings[0]));
	if (FoundInstance)
	{
		LocalNoiseInstance = *FoundInstance;
	}
	else
	{
		// 병렬 처리 중에 이 경로로 들어오면 안 됩니다.
		// 만약 들어왔다면, Init 단계에서 인스턴스가 생성되지 않았다는 의미입니다.
		ensureAlwaysMsgf(false, TEXT("Noise instance for legacy mode was not pre-cached!"));
		return; // 또는 에러 처리
	}

	/*UE_LOG(LogTemp, Log, TEXT("[NOTICE] Please Make 4 Settings at Noise Generator!!!"));
	TSharedPtr<FastNoiseLite> NoiseInstance1 = *NoiseInstances.Find(GetSettingsHash(Settings[1]));
	TSharedPtr<FastNoiseLite> NoiseInstance2 = *NoiseInstances.Find(GetSettingsHash(Settings[2]));
	TSharedPtr<FastNoiseLite> NoiseInstance3 = *NoiseInstances.Find(GetSettingsHash(Settings[3]));#1#

	FIntVector2 ChunkCoord2D = {ChunkCoord.X, ChunkCoord.Y};
	// idx = 0 풀
	// idx = 1 흙
	// idx = 2 돌
	// idx > 2 광물
	using HeightMapType = TLinearArray2D<CHUNK_SIZE + 1, CHUNK_MARGIN, float>;
	
	static TThreadSafeMap<FIntVector2, HeightMapType> SurfaceHeightMapMap;
	HeightMapType SurfaceHeightMap;
	SurfaceHeightMapMap.GetCriticalSection().Lock();
	if (!SurfaceHeightMapMap.GetData().Contains(ChunkCoord2D))
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::GenerateHeightMap)
		for (int y = -CHUNK_MARGIN; y <= CHUNK_SIZE + CHUNK_MARGIN; ++y)
			for (int x = -CHUNK_MARGIN; x <= CHUNK_SIZE + CHUNK_MARGIN; ++x)
			{
				FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
				FIntVector LocalPosition = FIntVector(x,y,0);
				FIntVector GridPos = ChunkOrigin + LocalPosition;

				// SurfaceHeight 캐싱
				float SurfaceHeight = Generate2DNoise(FVector2D(GridPos.X, GridPos.Y));
				SurfaceHeight *= 10;
				SurfaceHeight -= 10;
				SurfaceHeightMap.Set(LocalPosition.X, LocalPosition.Y, SurfaceHeight);
			}
		SurfaceHeightMapMap[ChunkCoord2D] = SurfaceHeightMap;
	}
	else
	{
		SurfaceHeightMap = SurfaceHeightMapMap[ChunkCoord2D];
	}
	SurfaceHeightMapMap.GetCriticalSection().Unlock();

	
	const FVector2D RockNoiseOffset = {12.34, 56.78};
	const float RockDepthOffset = 64.f;
	
	static TThreadSafeMap<FIntVector2, HeightMapType> RockDepthMapMap;
	HeightMapType RockDepthMap;
	if (!RockDepthMapMap.Contains(ChunkCoord2D))
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::RockDepthMapMap)
		RockDepthMapMap.GetCriticalSection().Lock();
		for (int y = -CHUNK_MARGIN; y <= CHUNK_SIZE + CHUNK_MARGIN; ++y)
			for (int x = -CHUNK_MARGIN; x <= CHUNK_SIZE + CHUNK_MARGIN; ++x)
			{
				FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
				FIntVector LocalPosition = FIntVector(x,y,0);
				FIntVector GridPos = ChunkOrigin + LocalPosition;

				// SurfaceHeight 캐싱
				float RockDepth = Generate2DNoise(FVector2D(GridPos.X, GridPos.Y) + RockNoiseOffset);
				RockDepth *= 32;
				RockDepth -= RockDepthOffset;
				RockDepthMap.Set(LocalPosition.X, LocalPosition.Y, RockDepth);
			}
		RockDepthMapMap[ChunkCoord2D] = RockDepthMap;
		RockDepthMapMap.GetCriticalSection().Unlock();
	}
	else
	{
		RockDepthMap = RockDepthMapMap[ChunkCoord2D];
	}

	
	const float GrassThickness = 10.f; // 풀 두께
	// Grass Layer
	if (Materials.Num() > 0)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Grass)
		int32 idx = 0;
		ChunkDensityArray Densities;

		for (auto Pair : Densities)
		{
			
			FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
			FIntVector LocalPosition = Pair.Key;
			FIntVector GridPos = ChunkOrigin + LocalPosition;

			float SurfaceHeight = SurfaceHeightMap.Get(LocalPosition.X, LocalPosition.Y);

			float Density = -1.f;
			if (GridPos.Z > SurfaceHeight + GrassThickness)
			{
				// 지상 (깊이 -10, 두께 +10, +- 노이즈)
				Density = -1.f;
			}
			else if (GridPos.Z > SurfaceHeight - 1)
			{
				// 지상 경계 -1 ~ 지하 경계 1
				Density = ((GrassThickness + SurfaceHeight - 1) - GridPos.Z)/GrassThickness * 2 - 1;
			}
			else
			{
				Density = -1.f;
			}
			Densities.Set(Pair.Key, Density);
		}
		ChunkData->DensityMap.Add(idx, MoveTemp(Densities));
	}

	// Dirt Layer
	if (Materials.Num() > 1)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Dirt)
		int32 idx = 1;
		ChunkDensityArray Densities;
	
		for (auto Pair : Densities)
		{
			// 청크의 원점(복셀 그리드 기준)
			FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
			// 청크 내에서의 위치
			FIntVector LocalPosition = Pair.Key;
			// 복셀의 복셀 그리드 기준 위치
			FIntVector GridPos = ChunkOrigin + LocalPosition;
			
			float SurfaceHeight = SurfaceHeightMap.Get(LocalPosition.X, LocalPosition.Y);
			float RockDepth = RockDepthMap.Get(LocalPosition.X, LocalPosition.Y);
			
			float Density = -1.f;
			if (GridPos.Z > SurfaceHeight)
			{
				Density = -1.f;
			}
			else if (GridPos.Z > RockDepth)
			{
				Density = 1.f;
			}
			else
			{
				Density = -1.f;
			}
			Densities.Set(Pair.Key, Density);
		}
		ChunkData->DensityMap.Add(idx, MoveTemp(Densities));
	}
	
	// Rock Layer
	if (Materials.Num() > 2)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Rock)
		int32 idx = 2;
		ChunkDensityArray Densities;
	
		for (auto Pair : Densities)
		{
			// 청크의 원점(복셀 그리드 기준)
			FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
			// 청크 내에서의 위치
			FIntVector LocalPosition = Pair.Key;
			// 복셀의 복셀 그리드 기준 위치
			FIntVector GridPos = ChunkOrigin + LocalPosition;
	
			float Density = CHUNK_DENSITY_MIN;
			
			float RockDepth = RockDepthMap.Get(LocalPosition.X, LocalPosition.Y);
	
			if (GridPos.Z > RockDepth)
			{
				Density = CHUNK_DENSITY_MIN;
			}
			else
			{
				float DirectionBias = 1.2f;
				float TunnelWidth = 0.4f;

				//float Area = Generate3DNoise(NoiseInstance1, FVector(GridPos));
				float Area = Generate3DNoise(LocalNoiseInstance, FVector(GridPos));

				// [-1,1] 범위에서 항상 증가하면서, f(x) > 0인 부분이 더 많아지게 하는 함수
				auto f = [](float a, float x)
				{
						return a*x*x + x - a;
				};

				Density = f(-0.4, Area);
				// float Noise1 = Generate3DNoise(NoiseInstance1, FVector(GridPos.X + DirectionBias * 0.8f, GridPos.Y + DirectionBias * 0.6f, GridPos.Z + DirectionBias * 0.2f));
				// float Noise2 = Generate3DNoise(NoiseInstance2, FVector(GridPos.X + DirectionBias * 0.3f, GridPos.Y + DirectionBias * 0.9f, GridPos.Z + DirectionBias * 0.1f));
				// float Value = FMath::Max(Area, FMath::Min(Noise1, Noise2));
				// if ( Value >= -TunnelWidth * 1.2f && Value <= TunnelWidth * 1.2f)
				// {
				// 	Density = FMath::Clamp(Value / TunnelWidth, -1.f, 0.1f);
				// }
				// else
				// {
				// 	Density = CHUNK_DENSITY_MIN;
				// }
			}
									
			Densities.Set(Pair.Key, Density);
		}
		ChunkData->DensityMap.Add(idx, MoveTemp(Densities));
	}
	
	// Ore Layers
	for (int32 idx = 3; idx < Materials.Num(); ++idx)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNoiseGenerator::Ore)
		ChunkDensityArray Densities;
		for (auto Pair : Densities)
		{
			// 청크의 원점(복셀 그리드 기준)
			FIntVector ChunkOrigin = ChunkCoord * CHUNK_SIZE;
			// 청크 내에서의 위치
			FIntVector LocalPosition = Pair.Key;
			// 복셀의 복셀 그리드 기준 위치
			FIntVector GridPos = ChunkOrigin + LocalPosition;

			float NoiseValue = 0.f;

			float RockDepth = RockDepthMap.Get(LocalPosition.X, LocalPosition.Y);
			
			if (GridPos.Z > RockDepth)
			{
				NoiseValue = -1.f;
			}
			else
			{
				float Area = ChunkData->DensityMap.Find(2)->Get(Pair.Key);
				float Value = Generate3DNoise(LocalNoiseInstance,FVector(GridPos + FIntVector(7*idx,3*idx,12345*idx)));
				//float Value = Generate3DNoise(NoiseInstance3,FVector(GridPos + FIntVector(7*idx,3*idx,12345*idx)));
				float CutOff = 0.3f;
				if (Area > 0.f)
				{
					NoiseValue = FMath::Clamp((Value - CutOff), -1.f, 1.f);
				}
				else
				{
					NoiseValue = Area;
				}
			}
			Densities.Set(Pair.Key, NoiseValue);
		}
		ChunkData->DensityMap.Add(idx, MoveTemp(Densities));
	}
}*/
