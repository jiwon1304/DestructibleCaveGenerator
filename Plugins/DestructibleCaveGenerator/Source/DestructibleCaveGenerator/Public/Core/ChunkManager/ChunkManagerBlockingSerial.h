// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/ChunkManager.h"
#include "ChunkManagerBlockingSerial.generated.h"

/**
 * Non-concurrent, serial manager for debugging.
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UChunkManagerBlockingSerial : public UChunkManager
{
	GENERATED_BODY()

public:
	virtual void UpdateChunks(const FVector& ReferenceLocation) override;
};