// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/NoiseGenerator.h"
#include "Engine/DataTable.h"
#include "TerrainManager.generated.h"

class UTerrainDestructionFXManager;
struct FTerrainData;
class UNiagaraComponent;
class UNiagaraSystem;
class ATerrainChunk;

class UChunkManager;
/**
 * TerrainManager manages procedural terrain generation and destruction,
 * including chunk streaming, noise-based voxel generation, LOD control,
 * and integration with cave presets and destruction effects.
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainManager : public AActor
{
	GENERATED_BODY()

public:
	ATerrainManager();
	~ATerrainManager();
	/** Main chunk manager handling terrain chunk lifecycle */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Terrain")
	UChunkManager* ChunkManager;

	/** Noise generator for voxel density calculation */
	UPROPERTY(BlueprintReadOnly, Category="Terrain")
	class UNoiseGenerator* NoiseGenerator;

	/** LOD calculator for terrain chunks. Currently work in progress */
	UPROPERTY(BlueprintReadOnly, Category="Terrain")
	class ULODCalculator* LODCalculator;

	/** Runtime terrain modifier system */
	UPROPERTY(BlueprintReadOnly, Category="Terrain")
	class UModifierManager* ModifierManager;

	/** Get ModifierManager owned by the manager */
	UFUNCTION(BlueprintCallable, Category="Terrain")
	UModifierManager* GetModifierManager() const { return ModifierManager; }
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Terrain")
	UTerrainDestructionFXManager* DestructionFXManager;
	/** Default Niagara system for destruction FX */
	/*
	UPROPERTY(EditAnywhere, Category = "Destruction FX", meta=(ToolTip="Default particle system for destruction effects"))
	UNiagaraSystem* DefaultDestructionSystem;
	*/

	/** Mapping of material type to pooled NiagaraComponents for FX reuse */
	/*UPROPERTY()
	TMap<uint8, UNiagaraComponent*> NiagaraEmitters;*/

	/*// 머티리얼 타입별 파괴 위치 큐
	TMap<uint8, TArray<FVector>> MaterialDestructionPositions;*/
protected:
	//void InitDestructionFX();

	bool bIsInitialized;

public:
	UPROPERTY(EditAnywhere, Category="LOD")
	bool bUseLOD = false;
	/** Immediately spawn destruction FX at given locations */
	/*
	UFUNCTION(BlueprintCallable, Category = "DestructionFX")
	void TriggerDestructionFXImmediate(uint8 MaterialType, const TArray<FVector>& Locations,const int SpawnCount=0);
	*/

public:
	/** Current player reference location for distance-based processing */
	FVector ReferenceLocation;

	// === Blueprint 인터페이스 ===
	//나중에 다른 정보나 배열로 바꿀 수 있음
	//Chunk 등에서 카메라 기반으로 처리할 때 사용
	/** Cached reference to player camera (used for LOD calculations) */
	UPROPERTY()
	class APlayerCameraManager* CachedCameraManager;

	// Runtime Terrain Update in runtime
	
	/** 지형 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshTerrain(bool bForceRegeneration = false);

	/** 특정 범위 내 청크들 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshChunksInRadius(const FVector& Center, float Radius);

	/** 특정 영역 내 청크들 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshChunksInBounds(const FBox& Bounds);

	/** 플레이어가 소속한 청크의 좌표를 반환 */
	/** Chunk coordinate where the player is located */
	FIntVector GetReferenceChunkCoord() const;
	
	// === Debug Draw Settings ===
	/**
	 * Draw the voxel data
	 * Blue for -1, Red for +1
	 */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDrawDebugPoint = false;

	/** Stride of debug points. Giving small value to this property may cause low framerate. */
	UPROPERTY(EditAnywhere, Category = "Debug", meta=(ClampMin="1"))
	int PointSamplingStride = 4;

	/** Voxel data with this value will be drawn in green. */
	UPROPERTY(EditAnywhere, Category = "Debug", meta=(ClampMin="-1", ClampMax="1"))
	float IsoSurfaceLevelForDebug = 0;

	/**
	 * Choose target material to draw debug points. The type(index) follows the Data Table asset.
	 * Note that the index in data table starts with 1, but this property starts with 0.
	 */
	UPROPERTY(EditAnywhere, Category = "Debug", meta=(ClampMin="0", ClampMax="255"))
	uint8 MaterialTypeForDebug = 0;

	/** Draw the voxel data's gradient. The gradients are used for generating normals of the meshes. */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDrawDebugGradient = false;

	/** Stride of debug gradient points. Giving small value to this property may cause low framerate. */
	UPROPERTY(EditAnywhere, Category = "Debug", meta=(ClampMin="1"))
	int GradientSamplingStride = 4;

	/** Draw debug lines along the chunks' borders  */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDrawBounds = false;

	// === 이벤트 ===
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTerrainRefreshed, const TArray<FIntVector>&, RefreshedChunks);
	/** 지형 새로고침 시 호출되는 이벤트 */
	/** Called when terrain is refreshed */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnTerrainRefreshed OnTerrainRefreshed;
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;;

	virtual void Tick(float DeltaTime) override;
	virtual void PostInitializeComponents()override;

protected:
	/** Update reference coord / chunk coord */
	void UpdateReferences();
	// === 청크 재생성 관련 ===
	
	/** 재생성이 필요한 청크들 */
	UPROPERTY()
	TSet<FIntVector> ChunksToRegenerate;
	
	/** 청크 재생성 처리 */
	void ProcessChunkRegeneration();
	
	/** 청크들을 재생성 대상으로 마킹 */
	void MarkChunksForRegeneration(const TArray<FIntVector>& ChunkCoords);

	// === 기존 메서드들 ===
	
	/** 디스크 저장/로드 */
	void SaveChunkToDisk(const FIntVector& ChunkCoord);
	void LoadChunkFromDisk(const FIntVector& ChunkCoord);
	UFUNCTION(CallInEditor, Category = "Terrain")
	void RegenerateAllChunks();
	/** 디버그 드로잉 */
	void DrawDebug();
	void DrawDebugBounds();
	void DrawDebugPoints();
	void DrawDebugGradients();
	
public:
	UPROPERTY(EditAnywhere, Category="Terrain", meta=(ToolTip="TerrainDatas used for different voxel types"))
	FDataTableRowHandle TerrainDataInfo;

	int32 TerrainDataCount;
	TArray<FTerrainData*> TerrainDatas;

public:
	UMaterialInterface* GetMaterial(uint8 Type) const;
	uint8 GetNumMaterials() const;

// #if WITH_EDITOR
	// virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
// #endif
};