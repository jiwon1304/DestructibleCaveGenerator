// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Chunk/ChunkData.h"
#include "UObject/Object.h"
#include "MarchingCubes.generated.h"

struct FChunkData;
/**
 * UProceduralMeshComponent를 위한 정보를 담고 있는 구조체
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FMeshData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> Vertices;

	UPROPERTY(BlueprintReadWrite)
	TArray<int32> Triangles;

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> Normals;

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector2D> UVs;

	UPROPERTY(BlueprintReadWrite)
	TArray<FLinearColor> Colors;

	UPROPERTY(BlueprintReadWrite)
	TArray<FProcMeshTangent> Tangents;
};
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FMultiMeshData
{
	GENERATED_BODY()

	// MaterialType → MeshData
	UPROPERTY(BlueprintReadWrite)
	TMap<uint8, FMeshData> MaterialMeshMap;
};

UENUM(BlueprintType)
enum class EMarchingCubesType : uint8
{
	Legacy			UMETA(DisplayName="FMarchingCubes"),
	VoxelMesher		UMETA(DisplayName="VoxelMesher"),
	TransVoxel		UMETA(DisplayName="TransVoxel"),
	Transition		UMETA(DisplayName="Transition"),
	GPU				UMETA(DisplayName="GPU"),
	DemoScene 		UMETA(DisplayName="DemoScene")
};

/**
 * 
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FCaveMarchingCubes
{
	GENERATED_BODY()

public:
	void GenerateMesh(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);

	UPROPERTY(EditAnywhere)
	EMarchingCubesType Type;
private:
	static void GenerateMeshLegacy(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);
	static void GenerateMeshMesher(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);
	static void GenerateMeshTransVoxel(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);
	static void GenerateMeshTransition(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);
	static void GenerateMeshDemoScene(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh);
};
