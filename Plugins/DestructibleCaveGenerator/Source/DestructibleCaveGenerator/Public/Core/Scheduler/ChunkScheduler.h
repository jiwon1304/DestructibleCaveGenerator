// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ChunkScheduler.generated.h"

class UChunkManager;
class UTerrainChunk;

USTRUCT(BlueprintType)
struct FChunkTask
{
	GENERATED_BODY()

	UPROPERTY()
	UTerrainChunk* Chunk = nullptr;

	UPROPERTY()
	float Priority = 0.f;

	UPROPERTY()
	double EstimatedCost = 0.0;
};
UENUM(BlueprintType)
enum class EChunkUpdateReason : uint8
{
	Create,
	Destroy
};

UCLASS(Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UChunkScheduler : public UObject
{
	GENERATED_BODY()

public:
	UChunkScheduler() = default;
	void SetChunkManager(UChunkManager* InManager) { ChunkManager = InManager; }

	void PrepareNewChunks(TArray<UTerrainChunk*>& ChunksToGenerateMesh, const FVector& PlayerLocation);
	void PrepareExistingChunks(TArray<UTerrainChunk*>& ChunksToUpdateMesh, const FVector& PlayerLocation);

	void ProcessGenQueue();
	//void UpdateCameraInfo(const FVector& InCameraLocation,const FVector& InCameraForward);
	void UpdateCameraViewProjection(UWorld* WorldContext);
	
	int32 GetChunkCoordDistance(const FIntVector& A, const FIntVector& B) const;
	int32 GetDistanceFromCamera(const UTerrainChunk* Chunk) const;
	const FIntVector& GetCameraChunkCoord() const { return CachedCameraChunkCoord; }
private:
	//void ProcessGenQueue_Physics();
	void ProcessGenQueue_Render();
	void ProcessGenQueue_Background();

	float EvaluatePriority(UTerrainChunk* Chunk) const;
	bool IsInViewFrustum(UTerrainChunk* Chunk) const;

	//bool ShouldBeInRenderQueue(UTerrainChunk* Chunk) const;

	bool NeedsPhysicsInteraction(UTerrainChunk* Chunk, const FVector& PlayerLocation) const;

	double EstimateCost(UTerrainChunk* Chunk) const;
	UPROPERTY()
	UChunkManager* ChunkManager;

private:
	//특정 카메라 기준 우선순위 판단
	FVector CachedCameraLocation;
	FVector CachedCameraForward;
	//FMatrix ViewProjectionMatrix;
	FConvexVolume ViewFrustum;
	FIntVector CachedCameraChunkCoord;
	TQueue<UE::Tasks::TTask<UTerrainChunk*>> NewMeshTasks;
	bool IsChunkDestroyed(UTerrainChunk* Chunk) const;
	/*
	UPROPERTY()
	TArray<FChunkTask> PrepareQueue;*/

	//피직스는 바로 Gen 들어감
	//UPROPERTY()
	TMap<UTerrainChunk*, FChunkTask> GenQueue_PhysicsMap;
	//TArray<FChunkTask> GenQueue_Physics;

	//UPROPERTY()
	TMap<UTerrainChunk*, FChunkTask> GenQueue_RenderMap;
	//TArray<FChunkTask> GenQueue_Render;

	//UPROPERTY()
	TMap<UTerrainChunk*, FChunkTask> GenQueue_BackgroundMap;
	
	//TArray<FChunkTask> GenQueue_Background;

	FCriticalSection PhysicsQueueLock;
	FCriticalSection RenderQueueLock;
	FCriticalSection BackgroundQueueLock;
};