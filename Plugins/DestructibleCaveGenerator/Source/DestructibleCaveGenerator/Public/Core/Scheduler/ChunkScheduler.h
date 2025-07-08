// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/ChunkManager.h"
#include "UObject/Object.h"
#include "ChunkScheduler.generated.h"

class ATerrainManager;
class UChunkManager;
class ATerrainChunk;

USTRUCT(BlueprintType)
struct FChunkTask
{
	GENERATED_BODY()

	UPROPERTY()
	ATerrainChunk* Chunk = nullptr;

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
	void SetTerrainManger(ATerrainManager* InManager);

	void PrepareNewChunks(TArray<ATerrainChunk*>& ChunksToGenerateMesh, const FVector& PlayerLocation);
	void PrepareExistingChunks(TArray<ATerrainChunk*>& ChunksToUpdateMesh, const FVector& PlayerLocation);

	void ProcessGenQueue();
	//void UpdateCameraInfo(const FVector& InCameraLocation,const FVector& InCameraForward);
	void UpdateCameraViewProjection(UWorld* WorldContext);
	
	int32 GetChunkCoordDistance(const FIntVector& A, const FIntVector& B) const;
	int32 GetDistanceFromCamera(const ATerrainChunk* Chunk) const;
	const FIntVector& GetCameraChunkCoord() const { return CachedCameraChunkCoord; }
private:
	//void ProcessGenQueue_Physics();
	void ProcessGenQueue_Render();
	void ProcessGenQueue_Background();

	float EvaluatePriority(ATerrainChunk* Chunk) const;
	bool IsInViewFrustum(ATerrainChunk* Chunk) const;

	//bool ShouldBeInRenderQueue(ATerrainChunk* Chunk) const;

	bool NeedsPhysicsInteraction(ATerrainChunk* Chunk, const FVector& PlayerLocation) const;

	double EstimateCost(ATerrainChunk* Chunk) const;
	UPROPERTY()
	UChunkManager* ChunkManager;
	UPROPERTY()
	ATerrainManager* TerrainManager;
private:
	//특정 카메라 기준 우선순위 판단
	FVector CachedCameraLocation;
	FVector CachedCameraForward;
	//FMatrix ViewProjectionMatrix;
	FConvexVolume ViewFrustum;
	FIntVector CachedCameraChunkCoord;
	TQueue<UE::Tasks::TTask<ATerrainChunk*>> NewMeshTasks;
	bool IsChunkDestroyed(ATerrainChunk* Chunk) const;
	/*
	UPROPERTY()
	TArray<FChunkTask> PrepareQueue;*/

	//피직스는 바로 Gen 들어감
	//UPROPERTY()
	TMap<ATerrainChunk*, FChunkTask> GenQueue_PhysicsMap;
	//TArray<FChunkTask> GenQueue_Physics;

	//UPROPERTY()
	TMap<ATerrainChunk*, FChunkTask> GenQueue_RenderMap;
	//TArray<FChunkTask> GenQueue_Render;

	//UPROPERTY()
	TMap<ATerrainChunk*, FChunkTask> GenQueue_BackgroundMap;
	
	//TArray<FChunkTask> GenQueue_Background;

	FCriticalSection PhysicsQueueLock;
	FCriticalSection RenderQueueLock;
	FCriticalSection BackgroundQueueLock;

};