// Copyright J2K2. All Rights Reserved.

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

int32 UModifierManager::DigWithShape(UShapeComponent* ShapeComponent, float Strength)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UModifierManager::DigWithShape)
	if (!TerrainManager || !ShapeComponent)
		return 0;

	UChunkManager* ChunkManager = TerrainManager->ChunkManager;
	if (!ChunkManager)
		return 0;
	//PROFILE_BEGIN("DigWithShape");
	// 1. Shape의 AABB 계산
	const FBoxSphereBounds Bounds = ShapeComponent->CalcBounds(ShapeComponent->GetComponentTransform());
	FBox ShapeBox = Bounds.GetBox() + ShapeComponent->GetComponentLocation(); // FBox로 변환
	// 2. 해당 범위에 영향을 받는 Chunk 목록 가져오기
	TArray<ATerrainChunk*> AffectedChunks = ChunkManager->GetChunksInBox(ShapeBox);
	if (AffectedChunks.Num() == 0)
		return 0;

	int TotalModifiedCount = 0;
	TArray<int32> ModifiedCountThd;
	ModifiedCountThd.SetNum(AffectedChunks.Num());
	// 3. 각 Chunk에 대해 Shape 내부에 포함되는 Voxel을 수정 (병렬화)
	ParallelFor(AffectedChunks.Num(), [&](int32 Index)
	{
		int32 LocalCount = 0;
		ATerrainChunk* Chunk = AffectedChunks[Index];
		if (!Chunk)
			return;
		auto ChunkState = Chunk->GetChunkState();
		//Complete 시에만 부술지, 아니면 Idle/Filling 아니면 다 부술지 생각해봐야함
		if (ChunkState < ETerrainChunkState::Modified)return;
		FChunkData* ChunkData = ChunkManager->GetChunkData(Chunk->ChunkCoordinate);
		if (!ChunkData)
			return;
	
		if (ChunkData->ModifyVoxelsByShape(ShapeComponent, ChunkManager->VoxelSize, Chunk->ChunkCoordinate, Strength))
		{
			//Chunk->MarkRebuildNeeded();
			Chunk->SetChunkState(ETerrainChunkState::Modified);
			LocalCount++;
		}

		ModifiedCountThd[Index] = LocalCount;
	}); // 필요시 true로 변경

	for (int32 Count : ModifiedCountThd)
	{
		TotalModifiedCount += Count;
	}
	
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
	UE_LOG(LogTemp, Log, TEXT("TotalModifiedCount = %d"), TotalModifiedCount);
	//PROFILE_END("DigWithShape");
	return TotalModifiedCount;
}