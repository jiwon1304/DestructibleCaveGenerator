// Fill out your copyright notice in the Description page of Project Settings.


#include "Utils/VoxelUtils.h"

#include "MovieSceneTimeHelpers.h"

int32 UVoxelUtils::CoordToIndex(int32 X, int32 Y, int32 Z, int32 ChunkSize)
{
	return 0;
}

FIntVector UVoxelUtils::IndexToCoord(int32 Index, int32 ChunkSize)
{
	return FIntVector();
}

FIntVector UVoxelUtils::WorldToVoxelCoord(const FVector& WorldLocation, float VoxelSize)
{
	return FIntVector();
}

FVector UVoxelUtils::VoxelCoordToWorld(const FIntVector& VoxelCoord, float VoxelSize)
{
	return FVector();
}

TArray<FIntVector> UVoxelUtils::GetVoxelsInSphere(const FVector& Center, float Radius, float VoxelSize)
{
	return TArray<FIntVector>();
}

float UVoxelUtils::Lerp(float A, float B, float Alpha)
{
	return 0.f;
}

int32 UVoxelUtils::ClampVoxelCoord(int32 Coord, int32 ChunkSize)
{
	return 0;
}

bool UVoxelUtils::IsInsideChunk(int32 X, int32 Y, int32 Z, int32 ChunkSize)
{
	return false;
}

FVector UVoxelUtils::InterpolateIsoSurface(const FVector& P1, const FVector& P2, float V1, float V2, float IsoLevel)
{
	return FVector();
}
