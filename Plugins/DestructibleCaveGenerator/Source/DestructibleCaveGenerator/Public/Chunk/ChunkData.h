// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ChunkData.generated.h"

USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FVoxelData
{
	GENERATED_BODY()

	// 밀도값 (Marching Cubes용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Density = 0.0f;

	// 재료 타입 (광물 등)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 MaterialType = 0;

	// 바이옴 정보
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 BiomeType = 0;
};

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UChunkData : public UObject
{
	GENERATED_BODY()

public:
	UChunkData();

	// 복셀 데이터 배열 (3D)
	UPROPERTY()
	TArray<FVoxelData> VoxelArray;

	UPROPERTY(BlueprintReadOnly)
	int32 ChunkSize = 32;
	
	UPROPERTY(BlueprintReadOnly)
	float VoxelSize = 100.0f;
	
	// 복셀 접근
	UFUNCTION(BlueprintPure)
	FVoxelData GetVoxel(int32 X, int32 Y, int32 Z) const;
    
	UFUNCTION(BlueprintCallable)
	void SetVoxel(int32 X, int32 Y, int32 Z, const FVoxelData& VoxelData);

	// 3D 인덱스 변환
	UFUNCTION(BlueprintPure)
	int32 CoordToIndex(int32 X, int32 Y, int32 Z) const;
    
	// 청크 내 위치에서 월드 위치로 변환
	FVector GetWorldPosition(int32 X, int32 Y, int32 Z, FIntVector ChunkCoord);

	UFUNCTION(BlueprintPure)
	FIntVector IndexToCoord(int32 Index) const;

	// 데이터 초기화
	UFUNCTION(BlueprintCallable)
	void InitializeData(int32 InChunkSize);

	// 직렬화 (디스크 저장용)
	void SerializeToBytes(TArray<uint8>& OutBytes) const;
	void DeserializeFromBytes(const TArray<uint8>& InBytes);

};