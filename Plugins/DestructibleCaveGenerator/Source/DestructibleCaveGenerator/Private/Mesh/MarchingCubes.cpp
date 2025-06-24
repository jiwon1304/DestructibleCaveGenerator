// Fill out your copyright notice in the Description page of Project Settings.


#include "Mesh/MarchingCubes.h"

#include "Utils/VoxelUtils.h"
#include "ProceduralMeshComponent.h"
#include "Chunk/ChunkData.h"

UMarchingCubes::UMarchingCubes()
{
}

void UMarchingCubes::GenerateMesh(const UChunkData* ChunkData, FIntVector ChunkCoord,
                                  int32 LODLevel, FMeshData& MeshData)
{
    if (!ChunkData) return;
    UE_LOG(LogTemp, Display, TEXT("Generating mesh"));
    const TArray<FVoxelData>& Voxels = ChunkData->VoxelArray;
    TArray<FVector>& Vertices = MeshData.Vertices;
    TArray<int32>& Indices = MeshData.Triangles;
    TArray<FVector>& Normals = MeshData.Normals;

    const int ChunkSize = ChunkData->ChunkSize;

    MCUtils::GenerateVerticesFromScalarField(ChunkData->VoxelArray, Vertices, ChunkSize, ChunkCoord); // 이건 새로 구현해야 할 수도 있음
    MCUtils::GenerateIndicesFromScalarField(ChunkData->VoxelArray, Indices, ChunkSize); // 마찬가지

    // 노멀 계산 (임시 단순법)
    Normals.SetNum(Vertices.Num());
    for (int32 i = 0; i < Indices.Num(); i += 3)
    {
        const FVector& V0 = Vertices[Indices[i]];
        const FVector& V1 = Vertices[Indices[i + 1]];
        const FVector& V2 = Vertices[Indices[i + 2]];
        FVector Normal = FVector::CrossProduct(V2 - V0, V1 - V0).GetSafeNormal();
        Normals[Indices[i]] = Normals[Indices[i + 1]] = Normals[Indices[i + 2]] = Normal;
    }
}

FMeshData UMarchingCubes::GenerateMeshGPU(const class UChunkData* ChunkData, int32 LODLevel)
{
    return FMeshData();
}