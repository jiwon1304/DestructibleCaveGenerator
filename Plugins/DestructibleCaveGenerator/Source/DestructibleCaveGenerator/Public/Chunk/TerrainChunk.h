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
	EChunkState ChunkState = EChunkState::Inactive;

	// 청크 초기화
	UFUNCTION(BlueprintCallable)
	void InitializeChunk(const FIntVector& InChunkCoord, class UChunkData* InChunkData,
		class UMarchingCubes* InMarchingCubesGenerator);

	// 메시 생성
	UFUNCTION(BlueprintCallable)
	void GenerateMesh(int32 LODLevel = 0);

	// 지형 수정
	// UFUNCTION(BlueprintCallable)
	// void ModifyVoxels(const FVector& LocalPosition, float Radius, bool bAdditive);

	// 청크 활성화/비활성화
	UFUNCTION(BlueprintCallable)
	void SetActive(bool bActive);

	// 청크 리셋 (풀링용)
	UFUNCTION(BlueprintCallable)
	void ResetChunk();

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

public:
	void DrawDebugData();
};