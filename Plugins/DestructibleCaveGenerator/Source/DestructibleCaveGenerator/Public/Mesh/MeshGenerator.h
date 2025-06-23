// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MeshGenerator.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, Blueprintable)
class UMeshGenerator : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class DESTRUCTIBLECAVEGENERATOR_API IMeshGenerator
{
	GENERATED_BODY()

public:
    virtual struct FMeshData GenerateMesh(const class UChunkData* ChunkData, int32 LODLevel = 0);
public:
};
