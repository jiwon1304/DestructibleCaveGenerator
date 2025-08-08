// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ModifierManager.h"
#include "Containers/Queue.h"
#include "UObject/Object.h"
#include "Container/ThreadSafeMap.h"
#include "Mesh/MarchingCubes.h"
#include "ChunkManager.generated.h"

class ATerrainChunk;
class UChunkScheduler;
struct FMarchingCubes;


/**
 * Describes different chunk loading strategies.
 */
// UENUM()
// enum class EChunkLoadMode : uint8
// {
// 	// 청크 로드까지 대기. 싱글쓰레드 이용
// 	BlockingSerial       UMETA(DisplayName = "Blocking (Single Thread)"),
// 	// 청크 로드까지 대기. 멀티쓰레딩 이용
// 	BlockingParallel     UMETA(DisplayName = "Blocking (Multi Threaded)"),
// 	// 비동기로 로드. FTask 이용 
// 	Task                 UMETA(DisplayName = "Async Task"),
// 	//스케줄링 후 태스크와 대기 적절히 사용
// 	ScheduledTask        UMETA(DisplayName = "Scheduled Task"),
// 	// 비동기로 로드. FRunnable 이용
// 	Runnable             UMETA(DisplayName = "Async Runnable"),
// 	// 청크 로드까지 대기. GPU 이용
// 	GPUBlocking          UMETA(DisplayName = "Blocking GPU"),
// 	// 비동기로 로드. FTask를 이용해서 GPU에 command를 전송
// 	GPUTask              UMETA(DisplayName = "Async GPU Task"),
// 	// 비동기로 로드. FRunnable을 이용해서 GPU에 command를 전송
// 	GPURunnable          UMETA(DisplayName = "Async GPU Runnable")
// };

//FIntVector::XYZ deprecated Warning
PRAGMA_DISABLE_DEPRECATION_WARNINGS
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChunkLoadEvent, FIntVector, ChunkCoord, ATerrainChunk*, TerrainChunkActor);
PRAGMA_ENABLE_DEPRECATION_WARNINGS
/**
 * (Abstract class)
 * UChunkManager controls the lifecycle of terrain chunks including creation,
 * destruction, streaming, and LOD management. It supports various async modes.
 */
UCLASS(EditInlineNew, BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UChunkManager : public UObject
{
	GENERATED_BODY()

	friend UModifierManager;

protected:
	/** Reference to owning TerrainManager */
	UPROPERTY()
	ATerrainManager* OwnerManager = nullptr;

public:
	UChunkManager();
	virtual void Initialize(ATerrainManager* InManager);

	void ProcessResize() const;

	/**
	 * Delegate after chunk is loaded
	 * Broadcasts in the game thread, non-concurrently, per-chunk, after chunk unload
	 */
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnChunkLoadEvent OnChunkLoadDelegate;
	
	/**
	 * Delegate after chunk is unloaded
	 * Broadcasts in the game thread, non-concurrently, per-chunk, before chunk load
	 */
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnChunkLoadEvent OnChunkUnloadDelegate;

	/**
	 * Class of chunks to spawn. You can use your own Blueprint actors.
	 */
	UPROPERTY(EditAnywhere, Category="Runtime Class")
	TSubclassOf<ATerrainChunk> ChunkClass;


	/**
	 * 청크 풀
	 */
	/** Pool of reusable terrain chunks */
	UPROPERTY()
	class UChunkPool* ChunkPool = nullptr;

	/**
	 * 모두 로드가 된 청크
	 */
	/** Map of currently active (loaded) chunks */
	TMap<FIntVector, ATerrainChunk*> ActiveChunks;
	
	mutable FCriticalSection ActiveChunksLock;
	/**
	 * 액터 풀 사이즈. ChunkSizeLevel의 세제곱보다 커야 합니다.
	 */
	/** Initial chunk pool size (must be >= ChunkSize^3) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pool", meta=(ClampMin=1, ToolTip="Initial size of the chunk pool. Should be at least larger than the chunk volume (e.g., ChunkSize^3)."))
	int32 InitialPoolSize = 128;
	
	/** Initial chunk pool size (must be >= ChunkSize^3) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pool", meta=(ToolTip="If on, chunk actor pool shrinks when unneeded."))
	bool bShrinkEnable = false;

	/**
	 * 청크 업데이트를 실시간으로 할 것인지의 여부
	 */
	/** Enable streaming-based chunk updates */
	UPROPERTY(EditAnywhere, Category="Streaming", meta=(ToolTip="If true, chunks will be updated automatically around the player."))
	bool bUpdateStreaming = true;

	/**
	 * 실시간으로 청크 업데이트를 할 때의 범위 
	 */
	/** Number of chunks loaded in each direction from camera */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Streaming", meta = (EditCondition = "bUpdateStreaming", ClampMin = 0, ToolTip="Number of chunks to render in each direction from the player."))
	int32 RenderDistance = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Streaming", meta = (EditCondition = "bUpdateStreaming", ClampMin = 0, ToolTip="Distance of chunks to render immediate.-1 to disable"))
	int32 PhysicsDistance=-1;

	/**
	 * BeginPlay에서 청크를 생성할 지의 여부
	 */
	/** If true, load initial chunk grid at BeginPlay */
	UPROPERTY(EditAnywhere, Category="Streaming", meta=(ToolTip="Whether to load initial chunk region on BeginPlay."))
	bool bInitialChunkLoad = false;
	
	/**
	 * TerrainManager가 BeginPlay()시 처음 청크를 로드
	 */
	void LoadInitialChunks(const FVector& InitialLocation);

	/**
	 * 해당 위치 근처의 청크를 업데이트
	 */
	void UpdateChunkStreaming(const FVector& ReferenceLocation);

	/**
	 * 복셀과 복셀 사이의 거리
	 */
	/** Voxel size (spacing between sample points) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Generation", meta=(ClampMin=1.0, ToolTip="Spacing between voxel samples."))
	float VoxelSize = 100.0f;

	/**
	 * 각 청크의 BoundScale
	 * 늘리면 Flickering 현상이 줄어들음
	 */
	/** Scale applied to bounding box to prevent flickering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Debug", meta=(ToolTip="Bounds scaling applied to each chunk to reduce flickering or occlusion culling artifacts."))
	float BoundsScale=5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Chunk Settings", meta=(ToolTip="Use shadow of ChunkActor"))
	bool bCastShadows=false;
	
	// (디버그) 청크의 경계 표시		
	void DrawDebugBounds(UWorld* World, FColor Color);

	void DrawDebugPoints(UWorld* World, int Stride, mat_type MatType, float IsoLevel);

	void DrawDebugGradients(UWorld* World, int Stride);
	
	/////////////////////////////////////////////////////////////////////
	/* 이하는 내부에서 사용하는 함수 */
protected:
	//Delete At Release
	TMap<FIntVector, TSharedPtr<FChunkData>> ChunkDataMap;

	FCriticalSection ChunkDataMapLock;

	/**
	 * 청크 풀링 관리를 위한 함수
	 */

	/**
	 * 청크를 풀에서 가져옵니다. 만약 가능한 청크가 없으면 nullptr를 반환합니다.
	 * game thread 전용입니다.
	 */
	UFUNCTION(BlueprintCallable,Category = "Terrain Manager")
	ATerrainChunk* LoadChunk(const FIntVector& ChunkCoord);
	
	// 청크를 풀로 반납합니다.
	// TODO : 내부 검증로직 삭제
	UFUNCTION(BlueprintCallable,Category = "Terrain Manager")
	void UnloadChunk(const FIntVector& ChunkCoord);

public:
	
	TSharedPtr<FChunkData> GetChunkData(const FIntVector& ChunkCoord);

	// UFUNCTION(BlueprintCallable, Category="Terrain")
	// FChunkData& GetChunkDataRef(const FIntVector& ChunkCoord) { return *GetChunkData(ChunkCoord); }
	
	// 청크 좌표 변환
	UFUNCTION(BlueprintPure, Category="Coordinate", meta=(ToolTip="Converts world position to chunk coordinates."))
	FIntVector WorldToChunkCoord(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category="Coordinate", meta=(ToolTip="Converts chunk coordinates to world space position."))
	FVector ChunkToWorldLocation(const FIntVector& ChunkCoord) const;

	UFUNCTION(BlueprintPure, Category="Coordinate", meta=(ToolTip="Returns all chunk coordinates intersecting the given box."))
	TSet<FIntVector> GetChunkCoordsInAABB(FBox Box) const;

	UFUNCTION(BlueprintPure, Category="Coordinate", meta=(ToolTip="Collects all chunk coordinates within a given range from a center position (in chunk units)."))
	void GetChunkCoordsInRange(TSet<FIntVector>& OutCoords,const FVector& Center, int32 DistanceInChunks);
public:
	// 청크 검색 (Octree 기반)
	UFUNCTION(BlueprintCallable, Category="Query", meta=(ToolTip="Returns all loaded chunks within a sphere centered at the given position."))
	TArray<ATerrainChunk*> GetChunksInRadius(const FVector& Center, float Radius);
	UFUNCTION(BlueprintCallable, Category="Query", meta=(ToolTip="Returns all loaded chunks within a given axis-aligned bounding box."))
	TArray<ATerrainChunk*> GetChunksInBox(const FBox& Box);
public:
	//Disk Save/Load
	UFUNCTION(BlueprintCallable, Category="IO", meta=(ToolTip="Save Chunk Datas"))
	void SaveChunksToDisk(const FString& MapName);
	UFUNCTION(BlueprintCallable, Category="IO", meta=(ToolTip="Load Chunk Datas"))
	void LoadChunksFromDisk(const FString& MapName);
	static FString GetChunkSaveFilePath(const FString& MapName);

	//Chunks To Save(Modified etc...)
	mutable FCriticalSection ChunkCoordsToSaveLock;
	UPROPERTY()
	TSet<FIntVector> ChunkCoordsToSave;
	/**
	 * UChunkData -> FMeshData 변환에 사용
	 */
	UPROPERTY(EditAnywhere, Category="Generation", meta=(ToolTip="Instance of marching cubes used to extract mesh from voxel data."))
	FCaveMarchingCubes MarchingCubes;
private:
	/**
	 * 비동기 관련 함수/변수
	 */

	// // 비동기 태스크 관리
	// /**
	//  * ATerrainChunk::PrepareMesh()를 호출하는 Queue
	//  */
	// TQueue<UE::Tasks::TTask<ATerrainChunk*>> PrepareMeshTasks; // TTask<void> = FTask

	/**
	 * 실제 청크 생성 구현부
	 */
	virtual void UpdateChunks(const FVector& ReferenceLocation) {}

public:
	virtual void Release();
	UFUNCTION(BlueprintCallable, Category="Terrain")
	virtual void Reset();
private:
	//
	// // Release 헬퍼 함수들
	// /** Waits for all pending async tasks to complete and cleans up their resources. */
	// void ShutdownAsyncTasks();
	/** Releases all memory held by the chunk data map. */
	void ReleaseChunkDataMap();



protected:
	void UpdateReferenceCoord(const FChunkVector& NewReferenceCoord);

	bool IsReferenceChunkCoordChanged() const { return ReferenceCoord != LastReferenceCoord; }
	
	FChunkVector ReferenceCoord = /*FChunkVector::ZeroValue*/DCG_INVALID_CHUNKVECTOR;
	FChunkVector LastReferenceCoord/* = INVALID_CHUNKVECTOR*/;
	
	void GetChunksToLoad(TArray<FChunkVector>& ChunkCoords) const;

	void GetChunksToUnload(TArray<FChunkVector>& ChunkCoords) const;
















	
};
