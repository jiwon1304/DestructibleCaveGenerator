// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelUtils.generated.h"

/**
 * 
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UVoxelUtils : public UObject
{
	GENERATED_BODY()
	
public:
	// 3D 좌표 → 1D 배열 인덱스
	UFUNCTION(BlueprintPure, Category="Voxel")
	static int32 CoordToIndex(int32 X, int32 Y, int32 Z, int32 ChunkSize);

	// 1D 인덱스 → 3D 좌표
	UFUNCTION(BlueprintPure, Category="Voxel")
	static FIntVector IndexToCoord(int32 Index, int32 ChunkSize);

	// 월드 좌표 → 복셀 좌표
	UFUNCTION(BlueprintPure, Category="Voxel")
	static FIntVector WorldToVoxelCoord(const FVector& WorldLocation, float VoxelSize);

	// 복셀 좌표 → 월드 좌표
	UFUNCTION(BlueprintPure, Category="Voxel")
	static FVector VoxelCoordToWorld(const FIntVector& VoxelCoord, float VoxelSize);

	// 구 범위 내 복셀 좌표 나열
	UFUNCTION(BlueprintPure, Category="Voxel")
	static TArray<FIntVector> GetVoxelsInSphere(const FVector& Center, float Radius, float VoxelSize);

	// 선형 보간 (Density 등)
	UFUNCTION(BlueprintPure, Category="Voxel")
	static float Lerp(float A, float B, float Alpha);

	// Clamp
	UFUNCTION(BlueprintPure, Category="Voxel")
	static int32 ClampVoxelCoord(int32 Coord, int32 ChunkSize);

	// 마스킹 (예: 경계 체크)
	UFUNCTION(BlueprintPure, Category="Voxel")
	static bool IsInsideChunk(int32 X, int32 Y, int32 Z, int32 ChunkSize);

	// 등치선 보간 (Marching Cubes)
	UFUNCTION(BlueprintPure, Category="Voxel")
	static FVector InterpolateIsoSurface(const FVector& P1, const FVector& P2, float V1, float V2, float IsoLevel);
};