// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Chunk/ChunkGenerationTask.h"
#include "ChunkManager.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UChunkManager : public UObject
{
	GENERATED_BODY()

public:
	UChunkManager();

	// 청크 풀
	UPROPERTY()
	class UChunkPool* ChunkPool;

	// 활성 청크 맵 (좌표 -> 청크)
	UPROPERTY()
	TMap<FIntVector, class ATerrainChunk*> ActiveChunks;

	// 로딩 대기 청크들
	UPROPERTY()
	TArray<FIntVector> PendingChunks;

	// 청크 크기
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ChunkSize = 32;

	// 복셀 크기
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float VoxelSize = 100.0f;

	// 청크 생성/삭제
	UFUNCTION(BlueprintCallable)
	class ATerrainChunk* CreateChunk(const FIntVector& ChunkCoord);
    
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

	// 멀티스레딩 지원
	void GenerateChunkAsync(const FIntVector& ChunkCoord);

private:
	// Octree for spatial partitioning
	class FOctree* ChunkOctree;
    
	// 비동기 태스크 관리
	TArray<class FAsyncTask<FChunkGenerationTask>*> GenerationTasks;
};