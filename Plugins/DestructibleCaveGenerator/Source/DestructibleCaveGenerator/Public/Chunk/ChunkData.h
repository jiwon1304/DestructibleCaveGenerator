// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Container/LinearArray3D.h"
#include "Container/MortonArray32.h"
#include "Core/Macros.h"
#include "UObject/Object.h"
#include "ChunkData.generated.h"

struct FDestructionEvent;
using mat_type = uint8;

struct FVoxelData
{
	// 바이옴 정보
	uint8 BiomeType = 0;

	// 경도
	uint8 Hardness = 0;
};

// using ChunkMaterialArray = TMortonArray32<mat_type, CHUNK_SIZE + 1, CHUNK_MARGIN>;
// using ChunkVoxelDataArray = TMortonArray32<FVoxelData, CHUNK_SIZE + 1, CHUNK_MARGIN>;
using ChunkDensityArray = TLinearArray3D<float, CHUNK_SIZE + 1, CHUNK_MARGIN>; 
using ChunkVoxelDataArray = TLinearArray3D<FVoxelData, CHUNK_SIZE + 1, CHUNK_MARGIN>;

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
	// ChunkMaterialArray MaterialData;
	// ChunkVoxelDataArray VoxelData;
	TMap<mat_type, ChunkDensityArray> DensityMap;

	TMap<mat_type, ChunkVoxelDataArray> DataMap;
	
	// 데이터 수정
	int32 ModifyVoxelsByShape(UShapeComponent* ShapeComponent, float VoxelSize, const FIntVector& ChunkCoord, float Strength,TQueue<FDestructionEvent,EQueueMode::Mpsc>* OutDestructionEvents=nullptr);
	
	// 직렬화 (디스크 저장용)
	void SerializeToBytes(TArray<uint8>& OutBytes) const;
	void DeserializeFromBytes(const TArray<uint8>& InBytes);

	//Mat 관련
	TSet<uint8> CollectUsedMaterialTypes() const;

	// 전체 Density중 가장 큰 값만을 저장
	ChunkDensityArray GetMaxDensity() const;

	// 모든 Array의 값을 수정
	void SetDensityForAllArrays(int16 x, int16 y, int16 z, float InDensity)
	{
		SetDensityForAllArrays(FIntVector(x, y, z), InDensity);
	}

	void SetDensityForAllArrays(FIntVector Coord, float InDensity)
	{
		for (auto& Pair : DensityMap)
		{
			Pair.Value.Set(Coord, InDensity);
		}
	}

	void ApplyForAllArrays(FIntVector Coord, const TFunction<float(mat_type, float)>& Func)
	{
		for (auto& Pair : DensityMap)
		{
			mat_type Type = Pair.Key;
			float Density = Pair.Value.Get(Coord);
			Density = Func(Type, Density);
			Pair.Value.Set(Coord, Density);
		}
	}
	//해당 좌표의 제일 큰 Density 가진 Mat 반환
	mat_type GetMaterialType(FIntVector Coord);
	
private:
	int32 ModifyDensityRecursive_Parallel(
		const FIntVector& Min, const FIntVector& Max,
		int32 Size, float VoxelSize, const FVector& ChunkOrigin,
		const FShapeData& ShapeData, const FTransform& ShapeTransform,
		const FTransform& InverseTransform, const float& RadiusSquared,
		const ChunkDensityArray& MaxDensityArray,
		float Strength,
		TQueue<FDestructionEvent,EQueueMode::Mpsc>* OutDestructionEvents,
		int32 CurrentDepth = 0,
		int32 MaxDepth = 2);

	void ModifyDensityRecursive(
		const FIntVector& Min, const FIntVector& Max,
		int32 Size, float VoxelSize, const FVector& ChunkOrigin,
		const FShapeData& ShapeData, const FTransform& ShapeTransform,
		const ChunkDensityArray& MaxDensityArray,
		float Strength,
		int32& NumModified,
		int32 CurrentDepth = 0,
		int32 MaxDepth = 2);
};