// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/ChunkManager.h"
#include "Core/Scheduler/TimeBudgetSystem.h"
#include "ChunkManagerScheduler.generated.h"

/**
 * Represents the result of a chunk data generation pass.
 */
struct FChunkFillResult
{
	TSharedPtr<FChunkData> GeneratedData = nullptr; // 생성된 노이즈 데이터
	FIntVector ChunkCoord;               // 청크 좌표

	// 기본 생성자 (TArray 초기화를 위해 필요)
	FChunkFillResult() = default;

	FChunkFillResult(TSharedPtr<FChunkData> InData, const FIntVector& InCoord)
		: GeneratedData(InData), ChunkCoord(InCoord) {}
};

class UNoiseGenerator;
/**
 * Manages chunks concurrently. Use this class unless debugging
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UChunkManagerScheduler : public UChunkManager
{
	GENERATED_BODY()
public:
	virtual void Initialize(ATerrainManager* InManager) override;
	
	virtual void UpdateChunks(const FVector& ReferenceLocation) override;

	virtual void Release() override;

	virtual void Reset() override;
	
	/** Extended generation range beyond render distance (internal use) */
	UPROPERTY(BlueprintReadOnly)
	int32 FillDistance = 0; // RenderDistance보다 넓게 설정

	//Chunk Fill 관련 함수
	void AddChunksToFill(FChunkVector Coord)
	{
		if (GetChunkData(Coord))
			return;
		ChunksToFill.Add(Coord);
	}
	
protected:
	/** Chunk scheduler that dispatches prepare/upload tasks */
	UPROPERTY()
	UChunkScheduler* ChunkScheduler = nullptr;

	// 비동기 태스크 관리
	/**
	 * ATerrainChunk::PrepareMesh()를 호출하는 Queue
	 */
	TQueue<UE::Tasks::TTask<ATerrainChunk*>> PrepareMeshTasks; // TTask<void> = FTask
	
	void LoadAndUnloadChunks(const UNoiseGenerator* Generator,
							TArray<ATerrainChunk*>& ChunksToGenerateMesh,
							TArray<ATerrainChunk*>& ChunksToUpdateMesh,
							const FVector& ReferenceLocation);

	void FillChunks(const UNoiseGenerator* Generator);

	//Fill 관련 함수
	//Actor와는 별도로 동작
	void LaunchChunkDataTasks(/*const TSet<FIntVector>&,*/const UNoiseGenerator* Generator);
	void ProcessPendingChunkFillTasks();
	//void FinalizeGeneratedChunks(const TArray<FChunkFillResult>& GenerationResults, TArray<ATerrainChunk*>& OutChunksToGenerateMesh);

	UPROPERTY()
	TSet<FIntVector> FillingChunks;
	TArray<UE::Tasks::TTask<FChunkFillResult>> PendingChunkFillTasks;
		
	UPROPERTY()
	TSet<FIntVector> ChunksToFill;
	
	// Release 헬퍼 함수들
	/** Waits for all pending async tasks to complete and cleans up their resources. */
	void ShutdownAsyncTasks();

private:
	void UpdateCameraInfo() const;

	uint64 GenerationTaskId = 0u;

public:
	/** Configuration for time budget-based tick scheduling */
	UPROPERTY(EditAnywhere, Category = "Performance|TimeBudget", meta=(ToolTip="Time budget configuration to control chunk update CPU usage per frame"))
	FTimeBudgetConfig TimeBudgetConfig;

	/** Runtime state of the time budget system */
	FTimeBudgetState TimeBudgetState;
	
	UPROPERTY(EditAnywhere, Category = "Performance")
	bool bLogTimeBudget = false;
};
