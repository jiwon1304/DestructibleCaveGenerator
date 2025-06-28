// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mesh/LODCalculator.h"
#include "Mesh/MarchingCubes.h"
#include "TerrainChunk.generated.h"

/**
 * 실제 월드에 배치되는 청크 액터
 * 메시는 ProceduralMesh, 데이터는 ChunkData에 들어 있습니다.
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainChunk : public AActor
{
	GENERATED_BODY()

public:
	ATerrainChunk();

	// 메시
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UProceduralMeshComponent* ProceduralMesh;

	// 청크 데이터
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UChunkData* ChunkData;

	// 청크 좌표
	UPROPERTY(BlueprintReadOnly)
	FIntVector ChunkCoordinate;

	// 현재 LOD 레벨
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentLOD = 0;

	// 청크 상태
	UPROPERTY(BlueprintReadOnly)
	EChunkState ChunkState = EChunkState::Unloaded;

	// 청크 초기화
	UFUNCTION(BlueprintCallable)
	void InitializeChunk(const FIntVector& InChunkCoord, class UChunkData* InChunkData,
	                     class UMarchingCubes* InMarchingCubesGenerator);
	/**
	 * 메시에 이용될 데이터 (버텍스, 인덱스 등)을 생성합니다.
	 * @param LODLevel 
	 */
	void PrepareMesh(int32 LODLevel);
	// 메시 생성
	//TUniquePtr<UE::Geometry::FMarchingCubes> Marcher;
	UE::Geometry::FMarchingCubes* Marcher;
	/**
	* Procedural Mesh에서 사용되는 메시를 생성합니다. Game Thread에서만 실행해야 합니다.
	* 현재 LOD를 기준으로 생성합니다.
	*/
	UFUNCTION(BlueprintCallable)
	void GenerateMesh();
	//void GenerateMesh(int32 LODLevel = 0);
	//void GenerateMesh(int32 LODLevel = 0, bool bUseGPU = false);

	// 지형 수정
	// UFUNCTION(BlueprintCallable)
	// void ModifyVoxels(const FVector& LocalPosition, float Radius, bool bAdditive);

	// 청크 활성화/비활성화
	UFUNCTION(BlueprintCallable)
	void SetActive(bool bActive);

	// 청크 리셋 (풀링용)
	UFUNCTION(BlueprintCallable)
	void ResetChunk();
	//청크 재생성(수정 시 사용)
	void RebuildLOD(int32 LODLevel);
	//청크 변경 체크(ChunkManager에서 한 번에 처리)
	//두개를 Enum 등으로 State 표현하게 바꿀까
	UPROPERTY()
	bool bNeedsRebuild = false;
	UPROPERTY()
	bool bMeshPreparing = false;
	void MarkRebuildNeeded();
protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

private:
	// 마칭 큐브 생성기
	UPROPERTY()
	class UMarchingCubes* MarchingCubesGenerator;

	// LOD별 메시 데이터 캐시
	UPROPERTY(VisibleAnywhere)
	TMap<int32, FMeshData> LODMeshCache;

	// Lazy 정점 제거 타이머
	FTimerHandle VertexCleanupTimer;

	void CleanupUnusedVertices();

	UPROPERTY(EditAnywhere)
	bool bActiveInGame = false;

public:
	void DrawDebugData();
};
