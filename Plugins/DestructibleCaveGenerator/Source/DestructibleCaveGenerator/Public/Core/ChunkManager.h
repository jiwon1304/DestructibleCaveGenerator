// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "UObject/Object.h"
#include "Chunk/ChunkGenerationTask.h"
#include "ChunkManager.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogChunk, Warning, All);

class UMarchingCubes;
class ATerrainChunk;

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UChunkManager : public UObject
{
	GENERATED_BODY()

public:
	UChunkManager();

	void Initialize();

public:
	/**
	 * 청크 풀
	 */
	UPROPERTY()
	class UChunkPool* ChunkPool = nullptr;
	
	/**
	 * 활성 청크 맵 (좌표 -> 청크)
	 */
	TMap<FIntVector, ATerrainChunk*> ActiveChunks;

	/**
	 * 	로딩 대기 청크들
	 */
	// TQueue<FIntVector> PendingChunks;

	/**
	 * 액터 풀 사이즈. ChunkSizeLevel의 세제곱보다 커야 합니다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 InitialPoolSize = 128;
	
	/**
	 * 청크 렌더 거리 
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = 1))
	int32 RenderDistance = 1;

	/**
	 * 청크 업데이트를 실시간으로 할 것인지의 여부
	 */
	UPROPERTY(EditAnywhere)
	bool bUpdateStreaming = true;

	/**
	 * 청크 생성 초기값으로, BeginPlay()호출 시 x,y,z방향으로 2*InitialChunkLoadNum개의 청크가 로드됩니다.
	 */
	UPROPERTY(EditAnywhere)
	uint32 InitialChunkLoadNum = 0;

	UPROPERTY(EditAnywhere)
	bool bInitialChunkLoad = false;

	/**
	 * TerrainManager가 BeginPlay()시 처음 청크를 로드
	 */
	void LoadInitialChunks(const FVector& InitialLocation, class UNoiseGenerator* NoiseGenerator);
	
	/**
	 * 해당 위치 근처의 청크를 업데이트
	 */
	void UpdateChunkStreaming(const FVector& ReferenceLocation, class UNoiseGenerator* NoiseGenerator);
	
	/**
	 * 청크와 관련된 옵션
	 */
	// 청크의 크기는 32의 배수입니다. (ChunkSize = 32 * ChunkSizeLevel)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ChunkSizeLevel = 1;
	
	int32 ChunkSize = 32;
	
	// 복셀과 복셀 사이의 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float VoxelSize = 100.0f;

	// (디버그) 청크의 경계 표시		
	void DrawDebugBounds(UWorld* World, FColor Color, float Duration /*= 5.f*/, float Thickness /*= 2.f*/);

	/////////////////////////////////////////////////////////////////////
	/* 이하는 내부에서 사용하는 함수 */
private:
	/**
	 * 청크 데이터(복셀 데이터) 저장
	 */
	// 청크 데이터 저장
	UPROPERTY()
	TMap<FIntVector, UChunkData*> ChunkDataMap;
	
	/**
	 * 청크 풀링 관리를 위한 함수
	 */

	/**
	 * 청크를 풀에서 가져옵니다. 만약 가능한 청크가 없으면 PendingChunks로 넣습니다.
	 */
	UFUNCTION(BlueprintCallable)
	ATerrainChunk* CreateChunk(const FIntVector& ChunkCoord, UNoiseGenerator* NoiseGenerator);

	/**
	 * 지난 생성에서 실패한 청크를 다시 생성합니다.
	 */
	// void ResolvePendingChunk(UNoiseGenerator* NoiseGenerator);
	
	// 청크를 풀로 반납합니다.
	UFUNCTION(BlueprintCallable)
	void DestroyChunk(const FIntVector& ChunkCoord);

	
	// 청크 좌표 변환
	UFUNCTION(BlueprintPure)
	FIntVector WorldToChunkCoord(const FVector& WorldLocation) const;
    
	UFUNCTION(BlueprintPure)
	FVector ChunkToWorldLocation(const FIntVector& ChunkCoord) const;

	// 청크 검색 (Octree 기반)
	UFUNCTION(BlueprintCallable)
	TArray<ATerrainChunk*> GetChunksInRadius(const FVector& Center, float Radius);

	// 비동기 생성(미구현)
	void GenerateChunkAsync(const FIntVector& ChunkCoord);

private:
	// Octree for spatial partitioning
	class FOctree* ChunkOctree = nullptr;
    
	// 비동기 태스크 관리
	TArray<class FAsyncTask<FChunkGenerationTask>*> GenerationTasks;

	UPROPERTY()
	UMarchingCubes* MarchingCubes = nullptr;

private:
// #if WITH_EDITOR
// 	// ChunkSizeLevel에 따라서 ChunkSize가 변경되도록 
// 	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override
// 	{
// 		Super::PostEditChangeProperty(PropertyChangedEvent);
//
// 		if(ChunkSizeLevel < 1)
// 		{
// 			ChunkSizeLevel = 1;
// 		}
// 		ChunkSize = 32 * ChunkSizeLevel;
// 	}
// #endif
};