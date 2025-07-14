// Copyright J2K2. All Rights Reserved.

#include "Core/ModifierManager.h"

#include "ProfileTimerSubsystem.h"
#include "Chunk/TerrainChunk.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Core/TerrainSubsystem.h"
#include "Destruct/DestructTypes.h"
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
	FCriticalSection DestructionQueueLock;
	TMap<FIntVector, TQueue<FDestructionEvent, EQueueMode::Mpsc>*> ChunkEventQueues;
	//TODO: 여기 다른 Shape도 추가하기
	//일단 Sphere로 하드코딩
	int32 ShapeRadius = 0;
	if (const USphereComponent* SphereComponent = Cast<USphereComponent>(ShapeComponent))
	{
		ShapeRadius = SphereComponent->GetScaledSphereRadius();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Only SphereComponent supported for now"));
		//return 0;
	}
	FSphere Sphere(ShapeComponent->GetComponentLocation(), ShapeRadius);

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
		TQueue<FDestructionEvent, EQueueMode::Mpsc>* EventQueue = new TQueue<FDestructionEvent, EQueueMode::Mpsc>();
		if (ChunkData->ModifyVoxelsByShape(ShapeComponent, ChunkManager->VoxelSize, Chunk->ChunkCoordinate, Strength,
		                                   EventQueue))
		{
			//Chunk->MarkRebuildNeeded();
			Chunk->SetChunkState(ETerrainChunkState::Modified);
			FScopeLock Lock(&DestructionQueueLock);
			ChunkEventQueues.Add(Chunk->ChunkCoordinate, EventQueue);
			LocalCount++;
		}
		else
		{
			delete EventQueue;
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

	AsyncTask(ENamedThreads::GameThread, [this,ChunkEventQueues,Sphere]()
	{
		TArray<FDestructionEventContext> EventContexts;
		//TArray<FDestructionEvent> AllEvents;

		for (const auto& Pair : ChunkEventQueues)
		{
			const FIntVector ChunkCoord = Pair.Key;
			TQueue<FDestructionEvent, EQueueMode::Mpsc>* Queue = Pair.Value;
			if (!Queue)
			{
				continue; // nullptr 보호
			}
			FDestructionEventContext Context;
			Context.ChunkCoord = ChunkCoord;
			Context.ShapeWorldCenter = Sphere.Center;
			Context.ShapeRadius = Sphere.W;
			TMap<uint8, TArray<FVector>> MaterialToPositions;

			//Context.Events.Add(Event); // FDestructionEvent
			//TArray<FDestructionEvent> Events;
			FDestructionEvent E;
			while (Queue->Dequeue(E))
			{
				Context.Events.Add(E);
				MaterialToPositions.FindOrAdd(E.MaterialType).Add(E.VoxelWorldPosition);
			}
			delete Queue;
			// TMap -> TArray<FPerMaterialVoxels> 변환
			for (const auto& MatPair : MaterialToPositions)
			{
				FPerMaterialVoxels Entry;
				Entry.MaterialType = MatPair.Key;
				Entry.VoxelPositions = MatPair.Value;
				Context.PerMaterialVoxelPositions.Add(Entry);
			}
			if (Context.Events.Num() > 0)
			{
				/*UE_LOG(LogChunk, Warning, TEXT("BroadCast:(%d,%d,%d)%d"), ChunkCoord.X, ChunkCoord.Y, ChunkCoord.Z,
				       Context.Events.Num());*/
				OnVoxelDestruction.Broadcast(Context);
				EventContexts.Add(Context);
			}
		}
		if (EventContexts.Num() > 0)
		{
			//UE_LOG(LogChunk, Warning, TEXT("Global BroadCast:%d"), EventContexts.Num());
			OnVoxelDestructionGlobal.Broadcast(EventContexts);
		}
	});
	//UE_LOG(LogTemp, Log, TEXT("TotalModifiedCount = %d"), TotalModifiedCount);
	//PROFILE_END("DigWithShape");
	return TotalModifiedCount;
}
