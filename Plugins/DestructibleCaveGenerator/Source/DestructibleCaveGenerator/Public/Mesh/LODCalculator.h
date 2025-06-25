// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LODCalculator.generated.h"

/**
 * ATerrainChunk를 Pooling 하고 있기 때문에, ATerrainChunk에는 크게 세 가지 상태가 있습니다.
 * 1. 로드 되지 않음 = 멀리 있음
 * 2. Pool에서 꺼냈지만, 데이터가 아직 들어있지 않음
 *
 * 
 */
UENUM(BlueprintType)
enum class EChunkState : uint8
{
	Unloaded,		// Pool에 들어가있음
	LoadingData,	// Pool에서 나왔지만, 아직 ChunkData가 들어있지 않음(아마 생성중)
	LoadingMesh,	// ChunkData는 있지만, MeshData가 아직 로드/생성되지 않음. 또는 LOD가 변경되어 메시를 새로 생성해야함
	Loaded,			// Mesh가 로드됨 
	Unloading,      // 데이터를 정리하고 Pool에 다시 반환하기 전
};

USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FLODData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 LODLevel = 0;

	UPROPERTY(BlueprintReadWrite)
	EChunkState State = EChunkState::Unloaded;

	UPROPERTY(BlueprintReadWrite)
	float LastUpdateTime = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	bool bNeedsUpdate = true;
};

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API ULODCalculator : public UObject
{
	GENERATED_BODY()

public:
	ULODCalculator();

	// LOD 레벨 설정
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<float> LODDistances = {500.0f, 1000.0f, 2000.0f, 4000.0f};

	// LOD 계산
	UFUNCTION(BlueprintPure)
	int32 CalculateLOD(const FVector& ChunkLocation, const FVector& ReferenceLocation) const;

	// 청크별 LOD 캐시
	UPROPERTY()
	TMap<FIntVector, struct FLODData> LODCache;

	// LOD 상태 업데이트
	UFUNCTION(BlueprintCallable)
	void UpdateChunkLOD(const FIntVector& ChunkCoord, const FVector& ReferenceLocation);

	// 캐시 정리
	UFUNCTION(BlueprintCallable)
	void CleanupLODCache();

private:
	// Lazy 정점 정리 타이머
	FTimerHandle LODCleanupTimer;
};
