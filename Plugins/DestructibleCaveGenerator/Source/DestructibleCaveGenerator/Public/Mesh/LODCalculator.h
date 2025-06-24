// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LODCalculator.generated.h"

UENUM(BlueprintType)
enum class EChunkState : uint8
{
	Inactive,
	Active, // 메시가 정상적으로 생성됨
	Loading,
	Unloading, 
	Modified // 메시(LOD) 재생성 필요
};

USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FLODData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 LODLevel = 0;

	UPROPERTY(BlueprintReadWrite)
	EChunkState State = EChunkState::Inactive;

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
