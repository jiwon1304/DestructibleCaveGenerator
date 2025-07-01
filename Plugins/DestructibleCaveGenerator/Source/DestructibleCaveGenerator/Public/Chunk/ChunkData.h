// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ChunkData.generated.h"

/**
 * 현재는 TBitArray를 쓰면 더 느려짐.
 * 해결하려면 TBitArray전용 Iterator를 사용해야함
 * -> FMarchingCubes를 조금 수정해서 Implicit을 evaluate하지 않고 array를 iterate 할 수 있도록 코드를 수정해야함.
 */
// #define DCG_USE_BITARRAY


USTRUCT(/*BlueprintType*/)
struct DESTRUCTIBLECAVEGENERATOR_API FVoxelData
{
	GENERATED_BODY()
	
	// 재료 타입 (광물 등)
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 MaterialType = 0;

	// 바이옴 정보
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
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
USTRUCT()
struct DESTRUCTIBLECAVEGENERATOR_API FChunkData
{
	GENERATED_BODY()

public:
	FChunkData();
	// 데이터 초기화
	void InitializeData(int32 InChunkSize);

	// 복셀 접근
	FVoxelData GetVoxelData(const FIntVector& Coord) const;

	float GetDensity(const FIntVector& Coord) const;

// 	TFunction<float(int32)> GetDensityFunction() const
// 	{
// 		return [this](int32 Index)
// 		{
// #ifndef DCG_USE_BITARRAY
// 			return Density[Index];
// #else
// 			return Density[Index] ? 1.f : 0.f;
// #endif
// 		};
// 	}

	void SetVoxelData(const FIntVector& Coord, const FVoxelData& InVoxelData);
	
	void SetDensity(const FIntVector& Coord, const float InDensity);

	bool IsValidCoord(const FIntVector& Coord) const;

	int32 GetChunkSize() const { return Size; }

	// 3D 인덱스 변환
	int32 CoordToIndex(const FIntVector& Coord) const;

	// 데이터 수정
	bool ModifyVoxelsSphere(const FVector& Center, float Radius, float VoxelSize, const FIntVector& ChunkCoord, float Strength=-1.0f);
	int32 ModifyVoxelsByShape(UShapeComponent* ShapeComponent, float VoxelSize, const FIntVector& ChunkCoord, float Strength=-1.0f);

private:
	// 복셀 데이터 배열 (3D)
#ifndef DCG_USE_BITARRAY
	TArray<float> Density;
#else
	TBitArray<> Density;
#endif

	TArray<FVoxelData> VoxelData;
	
	int32 Size = 32;

private:
	bool bInitialized = false;

	FORCEINLINE void SetDensityByIndex(int32 Index, float InDensity	) {
#ifndef DCG_USE_BITARRAY
		Density[Index] = InDensity;
#else
		Density[Index] = InDensity > 0;
#endif
	}

	FIntVector IndexToCoord(int32 Index) const;

	// 직렬화 (디스크 저장용)
	void SerializeToBytes(TArray<uint8>& OutBytes) const;
	void DeserializeFromBytes(const TArray<uint8>& InBytes);
public:
	//Mat 관련
	TSet<uint8> CollectUsedMaterialTypes() const;

};