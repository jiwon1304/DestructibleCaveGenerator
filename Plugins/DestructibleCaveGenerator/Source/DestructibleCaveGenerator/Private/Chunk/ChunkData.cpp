// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkData.h"

UChunkData::UChunkData()
{
}

FVoxelData UChunkData::GetVoxel(const FIntVector& Coord) const
{
	int32 Index = CoordToIndex(Coord);
	return VoxelArray.IsValidIndex(Index) ? VoxelArray[Index] : FVoxelData();
}

void UChunkData::SetVoxel(const FIntVector& Coord, const FVoxelData& VoxelData)
{
	int32 Index = CoordToIndex(Coord);
	if (VoxelArray.IsValidIndex(Index))
	{
		VoxelArray[Index] = VoxelData;
	}
}

void UChunkData::SetDensity(const FIntVector& Coord, const float InDensity)
{
	int32 Index = CoordToIndex(Coord);
	if (VoxelArray.IsValidIndex(Index))
	{
		VoxelArray[Index].Density = InDensity;
	}
}

int32 UChunkData::CoordToIndex(const FIntVector& Coord) const
{
	const int Stride = ChunkSize + 1;
	return Coord.Z * Stride * Stride + Coord.Y * Stride + Coord.X;
}

FIntVector UChunkData::IndexToCoord(int32 Index) const
{
	const int Stride = ChunkSize + 1;
	int32 Z = Index / (Stride * Stride);
	int32 Y = (Index / Stride) % Stride;
	int32 X = Index % Stride;
	return FIntVector(X, Y, Z);
}
bool UChunkData::IsValidCoord(const FIntVector& Coord) const
{
	return Coord.X >= 0 && Coord.X <= ChunkSize &&
		   Coord.Y >= 0 && Coord.Y <= ChunkSize &&
		   Coord.Z >= 0 && Coord.Z <= ChunkSize;
}


void UChunkData::InitializeData(int32 InChunkSize)
{
	ChunkSize = InChunkSize;
	const int Stride = ChunkSize + 1;
	VoxelArray.SetNum(Stride * Stride * Stride);
}

void UChunkData::SerializeToBytes(TArray<uint8>& OutBytes) const
{
}

void UChunkData::DeserializeFromBytes(const TArray<uint8>& InBytes)
{
}
