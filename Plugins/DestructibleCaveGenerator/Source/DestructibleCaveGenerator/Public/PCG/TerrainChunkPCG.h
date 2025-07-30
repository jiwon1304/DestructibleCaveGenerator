// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Chunk/TerrainChunk.h"
#include "Container/ThreadSafeMap.h"
#include "TerrainChunkPCG.generated.h"

class UPCGComponent;
/**
 * Terrain Chunk Actor with PCG support
 * use with ATerrainManagerPCG
 */
UCLASS(BlueprintType)

class DESTRUCTIBLECAVEGENERATOR_API ATerrainChunkPCG : public ATerrainChunk
{
	GENERATED_BODY()

public:
	ATerrainChunkPCG();
	virtual void InitializeOnce(ATerrainManager* InManager, FCaveMarchingCubes* InMarchingCubesGenerator) override;
	
	void GeneratePCG();

	void CleanupPCG();
	
	/** Contains PCG graph */
	UPROPERTY(BlueprintReadWrite,Category="PCG")
	UPCGComponent* PCGComponent = nullptr;
};
