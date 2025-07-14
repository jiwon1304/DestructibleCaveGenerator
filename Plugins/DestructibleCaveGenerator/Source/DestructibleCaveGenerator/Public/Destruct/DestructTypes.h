#pragma once
#include "CoreMinimal.h"
#include "DestructTypes.generated.h"
USTRUCT(BlueprintType)
struct FPerMaterialVoxels
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	uint8 MaterialType;

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> VoxelPositions;
};

USTRUCT(BlueprintType)
struct FDestructionEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FVector VoxelWorldPosition;
	
	UPROPERTY(BlueprintReadOnly)
	FIntVector VoxelCoord;

	UPROPERTY(BlueprintReadOnly)
	uint8 MaterialType;

	UPROPERTY(BlueprintReadOnly)
	float OldDensity;

	UPROPERTY(BlueprintReadOnly)
	float NewDensity;
};
USTRUCT(BlueprintType)
struct FDestructionEventContext
{
	GENERATED_BODY()

	// 공통 정보
	UPROPERTY(BlueprintReadWrite)
	FVector ShapeWorldCenter;

	UPROPERTY(BlueprintReadWrite)
	float ShapeRadius;

	UPROPERTY(BlueprintReadWrite)
	FIntVector ChunkCoord;

	// 개별 Voxel 정보들
	UPROPERTY(BlueprintReadWrite)
	TArray<FDestructionEvent> Events;

	//Mat별 복셀 월드 좌표
	UPROPERTY(BlueprintReadWrite)
	TArray<FPerMaterialVoxels> PerMaterialVoxelPositions;
};