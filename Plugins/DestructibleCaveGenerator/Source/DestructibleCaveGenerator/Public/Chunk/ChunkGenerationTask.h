// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ChunkData.h"
#include "Core/NoiseGenerator.h"

// 태스크 결과 데이터 구조
struct FChunkGenerationResult
{
	FChunkData* ChunkData;
	bool bSuccess;
};

/**
 * 
 */
class DESTRUCTIBLECAVEGENERATOR_API FChunkGenerationTask : public FNonAbandonableTask
{
	friend class FAsyncTask<FChunkGenerationTask>;

public:
	FChunkGenerationTask(
		FChunkData* InChunkData,
		FIntVector InChunkCoord,
		UNoiseGenerator* InNoiseGenerator,
		TArray<FNoiseSettings> InNoiseSettings)
		: ChunkData(InChunkData)
		, ChunkCoord(InChunkCoord)
		, NoiseGenerator(InNoiseGenerator)
		, NoiseSettings(MoveTemp(InNoiseSettings))
	{}

	// 태스크 실제 실행 코드
	void DoWork()
	{
		// if (ChunkData && NoiseGenerator)
		// {
		// 	NoiseGenerator->GenerateChunkData(ChunkData, ChunkCoord, NoiseSettings);
		// 	Result.ChunkData = ChunkData;
		// 	Result.bSuccess = true;
		// }
		// else
		// {
		// 	Result.ChunkData = nullptr;
		// 	Result.bSuccess = false;
		// }
	}

	FORCEINLINE TStatId GetStatId() const
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(FChunkGenerationTask, STATGROUP_ThreadPoolAsyncTasks);
	}

	// 결과 반환 (필요시)
	FChunkGenerationResult GetResult() const { return Result; }

private:
	FChunkData* ChunkData;
	FIntVector ChunkCoord;
	UNoiseGenerator* NoiseGenerator;
	TArray<FNoiseSettings> NoiseSettings;

	FChunkGenerationResult Result;
};