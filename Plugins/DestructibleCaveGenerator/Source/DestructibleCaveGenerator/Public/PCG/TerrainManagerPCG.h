// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "Container/ThreadSafeMap.h"
#include "Core/TerrainManager.h"
#include "Destruct/DestructTypes.h"
#include "Containers/MpscQueue.h"
#include "TerrainManagerPCG.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSamplePointDestroyedSignature, UInstancedStaticMeshComponent*, InstancedStaticMeshComponent,
	const TArray<int32>&, Instances);

class UPCGGraphInterface;
/**
 * TerrainManager with PCG support
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainManagerPCG : public ATerrainManager
{
	GENERATED_BODY()

public:
	ATerrainManagerPCG();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UPCGGraphInterface* GetGraph() const { return PCGGraph; }

	UPROPERTY(VisibleAnywhere, BlueprintAssignable, Category = "Event")
	FOnSamplePointDestroyedSignature OnSamplePointDestroyedDelegate;
	
	UFUNCTION()
	void OnDestroy(const TArray<FDestructionEventContext>& Contexts);
	
	UFUNCTION()
	void SaveISM(FIntVector ChunkCoord, ATerrainChunk* Chunk);
	UFUNCTION()
	void LoadISM(ATerrainChunk* Chunk);

protected:
	void SaveISMInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);
	void LoadISMInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);
	void GenerateActorPCG(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);
	
	UPROPERTY(EditAnywhere,Category="PCG")
	UPCGGraphInterface* PCGGraph = nullptr;

	struct SafeISMDataArray
	{
		TArray<TStructOnScope<FActorComponentInstanceData>> Array;
		TArray<UStaticMesh*> Meshes;
		TArray<FName> CompName;
		uint8 NumArray = 0;
		mutable FCriticalSection CriticalSection;
	};

	TMap<FIntVector, TUniquePtr<SafeISMDataArray>> ISMDataMap;

	mutable FCriticalSection DataMapCriticalSection;
	
	// Pending restore struct
	struct FISMRequest {
		FIntVector ChunkCoord;
		ATerrainChunk* Chunk;
	};

	TMpscQueue<FISMRequest> PendingRestoreQueue;
	// TArray<FISMRestoreRequest> PendingISMRestoreMap;
	// mutable FCriticalSection RestoreMapeCiritcalSection;

	TMpscQueue<FISMRequest> PendingSaveQueue;
	// TArray<FISMRestoreRequest> PendingISMSaveMap;
	// FCriticalSection SaveMapCriticalSection;
	
	// TMpscQueue<FISMRequest> PendingGenerateQueue;
	// TArray<ATerrainChunk*> PendingPCGGenerationArray;
	// FCriticalSection PendingPCGGenerationCriticalSection;

private:
	UFUNCTION()
	void RegisterDelegate(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor);
};
