// Fill out your copyright notice in the Description page of Project Settings.


#include "Mesh/MarchingCubes.h"

UMarchingCubes::UMarchingCubes()
{
}

FMeshData UMarchingCubes::GenerateMesh(const class UChunkData* ChunkData, int32 LODLevel)
{
	return FMeshData();
}

FMeshData UMarchingCubes::GenerateMeshGPU(const class UChunkData* ChunkData, int32 LODLevel)
{
	return FMeshData();
}

FVector UMarchingCubes::InterpolateVertex(const FVector& P1, const FVector& P2, float V1, float V2) const
{
	return FVector();
}
