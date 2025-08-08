// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "Container/ThreadSafeMap.h"
#include "Core/TerrainManager.h"
#include "Destruct/DestructTypes.h"
#include "Containers/MpscQueue.h"
#include "Core/DCGMacros.h"
#include "TerrainManagerPCG.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSamplePointDestroyedSignature, UInstancedStaticMeshComponent*, InstancedStaticMeshComponent,
	const TArray<int32>&, Instances);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPCGActorEventSignature, AActor*, Actor);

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
	
	virtual void Reset() override;

public:
	UPCGGraphInterface* GetGraph() const { return PCGGraph; }

	// Broadcasts when a voxel which static mesh spawned on is destroyed  
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnSamplePointDestroyedSignature OnSamplePointDestroyedDelegate;

	// UPROPERTY(BlueprintAssignable, Category = "Event")
	// FPCGActorEventSignature OnLoadPCGActor;
	//
	// UPROPERTY(BlueprintAssignable, Category = "Event")
	// FPCGActorEventSignature OnUnloadPCGActor;
	
	UFUNCTION()
	void OnDestroy(const TArray<FDestructionEventContext>& Contexts);
	
	UFUNCTION()
	void SaveISM(FIntVector ChunkCoord, ATerrainChunk* Chunk);
	
	UFUNCTION()
	void LoadISM(ATerrainChunk* Chunk);
	
	UFUNCTION()
	void RegisterActorToChunk(const FIntVector& ChunkCoord, AActor* Actor);

	UFUNCTION()
	void UnregisterActorFromChunk(const FIntVector& ChunkCoord, AActor* Actor);

	UFUNCTION()
	void UnregisterAllActorsFromChunk(const FIntVector& ChunkCoord);
	
	UFUNCTION()
	void SetActorActive(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor);
	
	UFUNCTION()
	void SetActorInactive(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor);

protected:
	void SavePCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);
	void LoadPCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);
	void GeneratePCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk);

	/**
	 * PCG Graph to sample on terrain's surface.
	 */
	UPROPERTY(EditAnywhere,Category="PCG")
	UPCGGraphInterface* PCGGraph = nullptr;

	struct FChunkPCGData
	{
		bool bGenerated = false;
		TArray<TStructOnScope<FActorComponentInstanceData>> ISMArray;
		TArray<UStaticMesh*> ISMMeshes;
		TArray<FName> ISMCompName;
		uint8 NumISMArray = 0;

		TArray<AActor*> ActorArray;
		mutable FCriticalSection CriticalSection;
	};

	TMap<FIntVector, TUniquePtr<FChunkPCGData>> PCGDataMap;

	// 무조건 gamethread에서 처리하게 하기?
	mutable FCriticalSection DataMapCriticalSection;
	
	// Pending restore struct
	struct FISMRequest {
		FIntVector ChunkCoord;
		ATerrainChunk* Chunk;
	};

	TMpscQueue<FISMRequest> PendingRestoreQueue;
	TMpscQueue<FISMRequest> PendingSaveQueue;

	struct FActorRequest
	{
		FIntVector ChunkCoord;
		AActor* Actor;
		bool bRegister;
	};
	TMpscQueue<FActorRequest> PendingActorQueue;

	TMpscQueue<FIntVector> FlushQueue;
	
	UFUNCTION()
	void RegisterDelegate(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor);

	void ProcessISM();

	void ProcessActor();

	void FlushPCG() const;

private:
	FChunkVector LastReferenceCoord = DCG_INVALID_CHUNKVECTOR;

	bool IsReferenceCoordChanged(FChunkVector NewReferenceCoord);
};
