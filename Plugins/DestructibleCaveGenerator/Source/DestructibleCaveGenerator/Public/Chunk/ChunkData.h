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
 * 청크 내부의 정보
 * ***갖고 있음***
 * 1. 청크의 크기(= 갖고 있는 복셀의 수)
 * 2. 복셀의 값(Density, Material, Biome)
 *
 * *** 갖고 있지 않음***
 * 1. 복셀의 월드상 위치
 * 2. 청크의 위치
 * 3. 청크 외부의 정보들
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
	
	// 복셀 접근
	UFUNCTION(BlueprintPure)
	FVoxelData GetVoxel(const FIntVector& Coord) const;
	
	UFUNCTION(BlueprintCallable)
	void SetVoxel(const FIntVector& Coord, const FVoxelData& VoxelData);
	
	UFUNCTION(BlueprintCallable)
	void SetDensity(const FIntVector& Coord, const float InDensity);

	// 3D 인덱스 변환
	UFUNCTION(BlueprintPure)
	int32 CoordToIndex(const FIntVector& Coord) const;
	
	UFUNCTION(BlueprintPure)
	FIntVector IndexToCoord(int32 Index) const;
	
	UFUNCTION(BlueprintPure)
	bool IsValidCoord(const FIntVector& Coord) const;

	// 데이터 초기화
	UFUNCTION(BlueprintCallable)
	void InitializeData(int32 InChunkSize);

	// 데이터 수정
	bool  ModifyVoxelsSphere(const FVector& Center, float Radius, float VoxelSize, const FIntVector& ChunkCoord, float Strength=-1.0f);
	bool ModifyVoxelsByShape(UShapeComponent* ShapeComponent, float VoxelSize, const FIntVector& ChunkCoord, float Strength=-1.0f);
	
	// 직렬화 (디스크 저장용)
	void SerializeToBytes(TArray<uint8>& OutBytes) const;
	void DeserializeFromBytes(const TArray<uint8>& InBytes);

};