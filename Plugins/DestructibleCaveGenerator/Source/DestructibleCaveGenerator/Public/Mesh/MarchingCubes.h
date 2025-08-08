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
	/** Using Unreal Engine's FMarchingCubes struct. */ 
	Legacy			UMETA(DisplayName="FMarchingCubes"),
	/** Slightly modified FMarchingCubes for voxel data. */
	VoxelMesher		UMETA(DisplayName="VoxelMesher"),
	/** Using Eric Lengyel’s Transvoxel Algorithm. */
	TransVoxel		UMETA(DisplayName="TransVoxel"),
#if DCG_MAX_LOD_LEVEL != 0
	Regular			UMETA(DisplayName="Regular"),
	Transition		UMETA(DisplayName="Transition"),
#endif
	// GPU				UMETA(DisplayName="GPU")
};

// using FDensityArrays = TArray<TPair<mat_type, ChunkDensityArray>>;
/**
 * 
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FCaveMarchingCubes
{
	GENERATED_BODY()

public:
	/**
	 * To avoid data race, we should copy the array
	 */
	void GenerateMesh(const FDensityArrays DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	
	UPROPERTY(EditAnywhere,Category="Marching Cubes")
	EMarchingCubesType Type=EMarchingCubesType::VoxelMesher;

	/** UV TexCoord is wrapped within this value. To avoid discontinuous uv, set this value as a divisor of CHUNK_SIZE(32) */
	UPROPERTY(EditAnywhere, Category="Textures")
	int UVStride = DCG_CHUNK_SIZE;
	
private:
	void GenerateMeshLegacy(const FDensityArrays& DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshMesher(const FDensityArrays& DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshTransVoxel(const FDensityArrays& DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshRegular(const FDensityArrays& DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);
	void GenerateMeshTransition(const FDensityArrays& DensityArrays, int32 LODLevel, FChunkLODLevel& OutMultiMesh);

	static constexpr float IsoValue = 0.f;
public:
	void GenerateMaxDensityMesh(const ChunkDensityArray& MaxDensities, const ChunkMaterialArray& MaxMaterials, FMeshMaterialData& OutMaxDensityMeshData);
};
