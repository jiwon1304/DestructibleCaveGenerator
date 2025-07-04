// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Chunk/TerrainChunk.h"
#include "Misc/SpinLock.h"
#include "ChunkPool.generated.h"

/**
 * 풀의 사이즈는 한번에 커지지 않습니다.
 * 부족했으면 틱당 조금씩 채웁니다.
 */
UENUM()
enum class EChunkPoolResizeState : uint8
{
	None,
	Expanding,
	Shrinking
};

UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UChunkPool : public UObject
{
	GENERATED_BODY()

public:
	UChunkPool();

	const TArray<UTerrainChunk*>& GetRentedChunks() const { return RentedChunks; }

	void Initialize(int32 InitialSize, int32 InMaxSize, int32 InStepSize, TSubclassOf<UTerrainChunk> InChunkClass);
	void RequestResize(int32 NewSize);
	void TickResize();

	UTerrainChunk* RentChunk();
	void ReturnChunk(UTerrainChunk* Chunk);
	void CleanupPool();

protected:
	UTerrainChunk* CreateNewChunk();

private:
	UPROPERTY()
	TSubclassOf<UTerrainChunk> ChunkClass;

	UPROPERTY()
	TArray<UTerrainChunk*> ReturnedChunks;

	UPROPERTY()
	TArray<UTerrainChunk*> RentedChunks;

	int32 CurrentPoolSize;
	int32 TargetPoolSize;
	int32 MaxPoolSize;
	int32 MinPoolSize;
	int32 StepPerTick;

	EChunkPoolResizeState ResizeState;
};
