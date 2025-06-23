// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkData.h"

UChunkData::UChunkData()
{
}

FVoxelData UChunkData::GetVoxel(int32 X, int32 Y, int32 Z) const
{
	return FVoxelData();
}

void UChunkData::SetVoxel(int32 X, int32 Y, int32 Z, const FVoxelData& VoxelData)
{
}

int32 UChunkData::CoordToIndex(int32 X, int32 Y, int32 Z) const
{
	return 0;
}

FIntVector UChunkData::IndexToCoord(int32 Index) const
{
	return FIntVector();
}

void UChunkData::InitializeData(int32 InChunkSize)
{
}

void UChunkData::SerializeToBytes(TArray<uint8>& OutBytes) const
{
}

void UChunkData::DeserializeFromBytes(const TArray<uint8>& InBytes)
{
}
