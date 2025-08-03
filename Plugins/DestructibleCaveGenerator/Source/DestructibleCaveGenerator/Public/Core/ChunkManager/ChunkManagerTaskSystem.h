// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/ChunkManager.h"
#include "Misc/SpinLock.h"
#include "Utils/GameThreadDispatcher.h"
#include "ChunkManagerTaskSystem.generated.h"

/**
 * (In development, HIGHLY UNSTABLE) Uses UE's TaskGraph system. 
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UChunkManagerTaskSystem : public UChunkManager
{
	GENERATED_BODY()

public:
	virtual void UpdateChunks(const FVector& ReferenceLocation) override;

	// void RequestMeshUpdate(const FChunkVector& ChunkCoord, TSharedPtr<FChunkData> ChunkData);

	virtual void Release() override;

	virtual void Reset() override;
protected:
	void LoadAndUnloadChunks();

	// void ProcessRequests();

	void LaunchTasks(FChunkVector ChunkCoord, const TSharedPtr<FChunkData> ChunkData);

	// void FillAndRequest(TArray<FChunkVector> CoordsToFill);
	
	void UnloadChunksFunc();

	// struct FChunkRequest
	// {
	// 	TMpscQueue<TSharedPtr<FChunkData>> Queue;
	// 	FGraphEventRef LastEvent = nullptr;
	// };
	/**
	 * The value TMpscQueue<TSharedPtr<FChunkData>> is thread-safe so we don't need additional locks.
	 */
	// TMap<FChunkVector, TUniquePtr<FChunkRequest>> Requests;

	/**
	 * We use spinlock for accessing variable Requests itself, not its elements
	 * This is only useful when multiple threads are trying to add a new chunk coordinate to the map
	 */
	FCriticalSection RequestMapLock;

protected:
	struct FChunkTaskResults
	{
		FChunkVector ChunkCoord;
		TSharedPtr<FChunkData> ChunkData;
		TSharedPtr<FChunkStaticMeshData> MeshData;
		TObjectPtr<ATerrainChunk> Chunk;
	};
	
	TSharedPtr<FChunkData> GenerateChunkData(const FChunkVector& ChunkCoord);
	FGraphEventRef BuildChunkTaskGraph(const FChunkVector& ChunkCoord, FGraphEventRef Prerequisite);

	FGraphEventRef RequestGenerateData(TSharedPtr<FChunkTaskResults> Results,
	                                   FGraphEventRef Prerequisite);
	FGraphEventRef RequestMeshTasks(TSharedPtr<FChunkTaskResults> Results, FGraphEventRef Prerequisite);
	FGraphEventRef RequestLoadChunk(TSharedPtr<FChunkTaskResults> Results, FGraphEventRef Prerequisite);
	FGraphEventRef RequestMeshUpload(TSharedPtr<FChunkTaskResults> Results,	FGraphEventRef Prerequisite);

	FGraphEventRef RequestUnloadChunk(TSharedPtr<FChunkTaskResults> Results, FGraphEventRef Prerequisite);
private:
	void LoadAndIntializeChunk(const FChunkVector& ChunkCoord, TObjectPtr<ATerrainChunk>& Chunk);

	bool bTerminate = false;

	// TSet<FGraphEventRef> RequestTasks;

	FGameThreadDispatcher LoadDispatcher;
	FGameThreadDispatcher UnloadDispatcher;
	FGameThreadDispatcher UploadDispatcher;
	
	TMap<FChunkVector, FGraphEventRef> RequestTasks;
	TMap<FChunkVector, bool> bStopUpload;
};
