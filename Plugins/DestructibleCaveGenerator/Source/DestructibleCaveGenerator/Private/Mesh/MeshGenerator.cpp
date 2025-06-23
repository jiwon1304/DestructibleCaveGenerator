// Fill out your copyright notice in the Description page of Project Settings.

#include "Mesh/MeshGenerator.h"
#include "Mesh/MarchingCubes.h"


// Add default functionality here for any IMeshGenerator functions that are not pure virtual.
FMeshData IMeshGenerator::GenerateMesh(const class UChunkData* ChunkData, int32 LODLevel)
{
	return FMeshData();
}
