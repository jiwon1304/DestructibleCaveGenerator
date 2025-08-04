// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MeshData.h"
#include "Chunk/ChunkData.h"
#include "UObject/Object.h"
#include "MarchingCubes.generated.h"

UENUM(BlueprintType)
enum class EMarchingCubesType : uint8
{
	Legacy			UMETA(DisplayName="FMarchingCubes"),
	VoxelMesher		UMETA(DisplayName="VoxelMesher"),
	TransVoxel		UMETA(DisplayName="TransVoxel"),
	// Regular			UMETA(DisplayName="Regular"),
	// Transition		UMETA(DisplayName="Transition"),
	// GPU				UMETA(DisplayName="GPU")
};

/**
 * 
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FCaveMarchingCubes
{
	GENERATED_BODY()

public:
	void GenerateMesh(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	
	UPROPERTY(EditAnywhere,Category="Marching Cubes")
	EMarchingCubesType Type=EMarchingCubesType::VoxelMesher;

	/** UV TexCoord is wrapped within this value. To avoid discontinuous uv, set this value as a divisor of CHUNK_SIZE(32) */
	UPROPERTY(EditAnywhere, Category="Textures")
	int UVStride = CHUNK_SIZE;
	
private:
	void GenerateMeshLegacy(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshMesher(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshTransVoxel(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshRegular(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshTransition(const TSharedPtr<FChunkData> ChunkData, int32 LODLevel, FChunkLODLevel& OutMultiMesh);

	static constexpr float IsoValue = 0.f;
public:
	void GenerateMaxDensityMesh(const TSharedPtr<FChunkData> ChunkData, FMeshMaterialData& OutMaxDensityMeshData);
};
