// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ModifierManager.h"

#include "ProfileTimerSubsystem.h"
#include "Chunk/TerrainChunk.h"
#include "Components/ShapeComponent.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Core/TerrainSubsystem.h"
#include "Stats/GameplayStatsManager.h"

void UModifierManager::Initialize(class ATerrainManager* InTerrainManager)
{
	TerrainManager = InTerrainManager;
}

void UModifierManager::DigWithShape(UShapeComponent* ShapeComponent, float Strength)
{
	if (!TerrainManager || !ShapeComponent)
		return;

	UChunkManager* ChunkManager = TerrainManager->ChunkManager;
	if (!ChunkManager)
		return;
	PROFILE_BEGIN("DigWithShape");
	// 1. Shape의 AABB 계산
	const FBoxSphereBounds Bounds = ShapeComponent->CalcBounds(ShapeComponent->GetComponentTransform());
	FBox ShapeBox = Bounds.GetBox() + ShapeComponent->GetComponentLocation(); // FBox로 변환
	// 2. 해당 범위에 영향을 받는 Chunk 목록 가져오기
	PROFILE_BEGIN("GetChunksInBox");
	TArray<ATerrainChunk*> AffectedChunks = ChunkManager->GetChunksInBox(ShapeBox);
	PROFILE_END("GetChunksInBox");
	if (AffectedChunks.Num() == 0)
		return;

	// 3. 각 Chunk에 대해 Shape 내부에 포함되는 Voxel을 수정
	std::atomic<int32> TotalModifiedCount = 0;
	ParallelFor(AffectedChunks.Num(), [&](int32 Index)
	{
		ATerrainChunk* Chunk = AffectedChunks[Index];
		if (!Chunk || !Chunk->ChunkData)
			return;

		const int32 ModifiedCount = Chunk->ChunkData->ModifyVoxelsByShape(ShapeComponent, ChunkManager->VoxelSize,
		                                                             Chunk->ChunkCoordinate, Strength);
		if (ModifiedCount > 0)
		{
			Chunk->MarkRebuildNeeded();
			TotalModifiedCount += ModifiedCount;
		}
	}, /* bForceSingleThread = */ false); // 필요시 true로 변경
	// 4. 통계 누적 등 (예: StatsManager)
	if (TotalModifiedCount > 0)
	{
		if (UWorld* World = ShapeComponent->GetWorld())
		{
			if (UTerrainSubsystem* Subsystem = World->GetSubsystem<UTerrainSubsystem>())
			{
				if (UGameplayStatsManager* Stats = Subsystem->GetStatsManager())
				{
					Stats->Destruction.RegisterDig(TotalModifiedCount, ChunkManager->VoxelSize);
				}
			}
		}
	}
	PROFILE_END("DigWithShape");
}
