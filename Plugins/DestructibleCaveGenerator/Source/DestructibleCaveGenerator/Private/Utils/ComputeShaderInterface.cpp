// Fill out your copyright notice in the Description page of Project Settings.

#include "Utils/ComputeShaderInterface.h"

UComputeShaderInterface::UComputeShaderInterface()
{
}

FMeshData UComputeShaderInterface::GenerateMarchingCubesMesh(const TArray<float>& DensityData, int32 ChunkSize,
	int32 LODLevel)
{
	return FMeshData();
}

TArray<float> UComputeShaderInterface::ComputeNoise(const FVector& StartPosition, int32 ChunkSize,
	const struct FNoiseSettings& Settings)
{
	return TArray<float>();	
}

TArray<int32> UComputeShaderInterface::ComputeLODLevels(const TArray<FVector>& ChunkPositions,
	const FVector& ReferencePosition, const TArray<float>& LODDistances)
{
	return TArray<int32>();
}

void UComputeShaderInterface::CreateBuffers()
{
}

void UComputeShaderInterface::ReleaseBuffers()
{
}
