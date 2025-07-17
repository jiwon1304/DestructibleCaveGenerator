// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "MeshData.generated.h"

#define CHUNK_MAX_LOD 3

USTRUCT()
struct DESTRUCTIBLECAVEGENERATOR_API FMeshData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FVector> Vertices;

	UPROPERTY()
	TArray<int32> Triangles;

	UPROPERTY()
	TArray<FVector> Normals;

	UPROPERTY()
	TArray<FVector2D> UVs;

	UPROPERTY()
	TArray<FLinearColor> Colors;

	UPROPERTY()
	TArray<FProcMeshTangent> Tangents;
};

UENUM()
enum class EBorderFace : uint8
{
	XPlus	UMETA(DisplayName = "XPlus"),
	XMinus	UMETA(DisplayName = "XMinus"),
	YPlus	UMETA(DisplayName = "YPlus"),
	YMinus	UMETA(DisplayName = "YMinus"),
	ZMinus	UMETA(DisplayName = "ZMinus"),
	ZPlus	UMETA(DisplayName = "ZPlus")
};

USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FBorderMeshData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FMeshData> Face;

	FBorderMeshData()
	{
		Face.SetNum(6);
	}
};

USTRUCT()
struct DESTRUCTIBLECAVEGENERATOR_API FVoxelLODData
{
	GENERATED_BODY()

	UPROPERTY()
	FMeshData Interior;

	UPROPERTY()
	FBorderMeshData BorderRegular;

	UPROPERTY()
	FBorderMeshData BorderTransition;
};

USTRUCT()
struct DESTRUCTIBLECAVEGENERATOR_API FVoxelLODResources
{
	GENERATED_BODY()
	
	TArray<FVoxelLODData> LOD;

	FVoxelLODResources()
	{
		LOD.SetNum(CHUNK_MAX_LOD + 1);
	}
};

USTRUCT()
struct DESTRUCTIBLECAVEGENERATOR_API FVoxelMultiMeshData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<uint8, FVoxelLODResources> MaterialMeshMap;
};