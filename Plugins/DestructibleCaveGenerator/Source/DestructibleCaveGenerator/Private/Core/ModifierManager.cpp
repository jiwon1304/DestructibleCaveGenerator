// Copyright 2025 J2K2. All Rights Reserved.

#include "Core/ModifierManager.h"

#include "Stats/GameplayStatsManager.h"
#include "Chunk/TerrainChunk.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Core/TerrainSubsystem.h"
#include "Destruct/DestructTypes.h"
#include "Engine/World.h"
#include "Async/ParallelFor.h"
#include "Async/Async.h"

void UModifierManager::Initialize(class ATerrainManager* InTerrainManager)
{
	TerrainManager = InTerrainManager;
}
void UModifierManager::Tick(float DeltaTime)
{
	//Super::Tick(DeltaTime);
	TSet<FIntVector> FailedCoords;
	int32 Result = FlushQueuedDestruction(FailedCoords);
	/*if (RetryList.IsEmpty()) return;
	//RetryList.Empty();
	TArray<FPendingDigOperation> RemainingRetries;

	for (FPendingDigOperation& Op : RetryList)
	{
		TSet<FIntVector> FailedCoords;
		// 아직 실패한 청크만 대상으로 재시도
		const int32 RetryResult = DigWithDestructShape(Op.Shape, Op.Strength, FailedCoords,&Op.FailedCoords);
		
		
		// 일부라도 실패했으면 다시 시도해야 함
		if (RetryResult > 0 && !FailedCoords.IsEmpty())
		{
			RemainingRetries.Add(FPendingDigOperation(Op.Shape, FailedCoords, Op.Strength));
		}
	}

	RetryList = MoveTemp(RemainingRetries);*/
}
void UModifierManager::QueueDestructShape(const FTerrainDestructShape& Shape, float Strength)
{
	PendingDestructShapes.Add({ Shape, Strength });
}
/*int32 UModifierManager::DigWithDestructShape(const FTerrainDestructShape& Shape, float Strength)
{
	TSet<FIntVector> FailedCoords;
	int32 Result = DigWithDestructShape(Shape,Strength,FailedCoords);
	//RetryList.Add({Shape,FailedCoords,Strength});
	return Result;
}*/
int32 UModifierManager::FlushQueuedDestruction(TSet<FIntVector>& OutFailedCoords, const TSet<FIntVector>* MaskingCoords)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UModifierManager::FlushQueuedDestruction)

	if (!TerrainManager || !TerrainManager->ChunkManager)
		return 0;
	UChunkManager* ChunkManager = TerrainManager->ChunkManager;

	TMap<FIntVector, TSet<const FPendingDigOperation*>> CoordToOps;
	TMap<FIntVector, TArray<const FPendingDigOperation*>> FinalCoordToOps;
	for (const FPendingDigOperation& Op : PendingDestructShapes)
	{
		FBox Bounds = Op.Shape.GetBounds();
		TSet<FIntVector> Coords = ChunkManager->GetChunkCoordsInAABB(Bounds);
		for (const FIntVector& Coord : Coords)
		{
			if (!MaskingCoords || MaskingCoords->Contains(Coord))
			{
				CoordToOps.FindOrAdd(Coord).Add(&Op);
			}
		}
	}
	for (const auto& Pair : CoordToOps)
	{
		FinalCoordToOps.Add(Pair.Key, Pair.Value.Array());
	}
	TMap<FIntVector, FChunkData> ModifiedChunkData;
	TMap<FIntVector, TQueue<FDestructionEvent, EQueueMode::Mpsc>*> ChunkEventQueues;
	TArray<FIntVector> CoordKeys;
	FinalCoordToOps.GetKeys(CoordKeys);

	FCriticalSection ResultLock;
	TArray<int32> ModifiedCountThd;
	ModifiedCountThd.SetNum(CoordKeys.Num());
	ParallelFor(CoordKeys.Num(), [&](int32 Index)
	{
		const FIntVector& Coord = CoordKeys[Index];
		const TArray<const FPendingDigOperation*>& OpList = FinalCoordToOps[Coord];

		TSharedPtr<FChunkData> ChunkData = nullptr;
		{
			//FScopeLock Lock(&ChunkManager->ChunkDataMap.GetCriticalSection());
			ChunkData = ChunkManager->GetChunkData(Coord);
		}
		if (!ChunkData)
		{
			FScopeLock Lock(&ResultLock);
			OutFailedCoords.Add(Coord);
			ModifiedCountThd[Index] = 0;
			return;
		}

		FChunkData LocalData = *ChunkData;
		TQueue<FDestructionEvent, EQueueMode::Mpsc>* EventQueue = new TQueue<FDestructionEvent, EQueueMode::Mpsc>();
		int32 LocalModifiedCount = 0;
		LocalModifiedCount+=LocalData.ModifyVoxelsByShapes(OpList,ChunkManager->VoxelSize, Coord,EventQueue);
		/*for (const FPendingDigOperation* Op : OpList)
		{
			LocalModifiedCount += LocalData.ModifyVoxelsByShape(Op->Shape, ChunkManager->VoxelSize, Coord, Op->Strength, EventQueue);
		}*/

		if (LocalModifiedCount > 0)
		{
			FScopeLock Lock(&ResultLock);
			ModifiedChunkData.Add(Coord, MoveTemp(LocalData));
			ChunkEventQueues.Add(Coord, EventQueue);
		}
		else
		{
			delete EventQueue;
		}

		ModifiedCountThd[Index] = LocalModifiedCount;
	});

	int32 TotalModifiedCount = 0;
	for (int32 Count : ModifiedCountThd)
	{
		TotalModifiedCount += Count;
	}

	if (TotalModifiedCount > 0)
	{
		for (const auto& Pair : ModifiedChunkData)
		{
			const FIntVector& Coord = Pair.Key;
			const FChunkData& Local = Pair.Value;

			if (TSharedPtr<FChunkData> Target = ChunkManager->GetChunkData(Coord))
			{
				*Target = Local;
				ChunkManager->ChunkCoordsToSave.Add(Coord);
				if (ATerrainChunk** ChunkRef = ChunkManager->ActiveChunks.Find(Coord))
				{
					if (ATerrainChunk* Chunk = *ChunkRef){
						Chunk->SetChunkState(ETerrainChunkState::Modified);
					}
				}
			}
		}
		if (UWorld* World = TerrainManager->GetWorld())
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

	TMap<FIntVector, TArray<const FPendingDigOperation>> LocalCoordToOps;
	for (auto CoordToOp:FinalCoordToOps){
		TArray<const FPendingDigOperation> PendingDigOperations;
		for (int32 Idx = 0;Idx<CoordToOp.Value.Num();Idx++)
		{
			PendingDigOperations.Add(*CoordToOp.Value[Idx]);
		}
		LocalCoordToOps.Add(CoordToOp.Key,PendingDigOperations);
	}
	AsyncTask(ENamedThreads::GameThread, [this, ChunkEventQueues, LocalCoordToOps]
	{
		TArray<FDestructionEventContext> EventContexts;
		for (const auto& Pair : ChunkEventQueues)
		{
			const FIntVector ChunkCoord = Pair.Key;
			TQueue<FDestructionEvent, EQueueMode::Mpsc>* Queue = Pair.Value;
			if (!Queue) continue;

			FDestructionEventContext Context;
			Context.ChunkCoord = ChunkCoord;
			for (auto Idx:LocalCoordToOps[ChunkCoord])
			{
				Context.DestructShapes.Add(Idx.Shape);
			}
			TMap<uint8, TArray<FVector>> MaterialToPositions;
			FDestructionEvent E;
			while (Queue->Dequeue(E))
			{
				Context.Events.Add(E);
				MaterialToPositions.FindOrAdd(E.MaterialType).Add(E.VoxelWorldPosition);
			}
			delete Queue;

			for (const auto& MatPair : MaterialToPositions)
			{
				FPerMaterialVoxels Entry;
				Entry.MaterialType = MatPair.Key;
				Entry.VoxelPositions = MatPair.Value;
				Context.PerMaterialVoxelPositions.Add(Entry);
			}

			if (Context.Events.Num() > 0)
			{
				OnVoxelDestruction.Broadcast(Context);
				EventContexts.Add(Context);
			}
		}
		if (EventContexts.Num() > 0)
		{
			OnVoxelDestructionGlobal.Broadcast(EventContexts);
		}
	});

	PendingDestructShapes.Empty();
	return TotalModifiedCount;
}



/*int32 UModifierManager::DigWithDestructShape(const FTerrainDestructShape& Shape, float Strength, TSet<FIntVector>& FailedCoords, const TSet<FIntVector>* MaskingCoords)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UModifierManager::DigWithDestructShape)

	if (!TerrainManager || !TerrainManager->ChunkManager)
		return 0;
	UChunkManager* ChunkManager = TerrainManager->ChunkManager;

	const FBox ShapeBounds = Shape.GetBounds();

	TArray<FIntVector> AllCoords = ChunkManager->GetChunkCoordsInAABB(ShapeBounds).Array();
	TArray<FIntVector> AffectedCoords;
	AffectedCoords.Reserve(AllCoords.Num());

	for (const FIntVector& Coord : AllCoords)
	{
		if (!MaskingCoords || MaskingCoords->Contains(Coord))
		{
			AffectedCoords.Add(Coord);
		}
	}

	TArray<int32> ModifiedCountThd;
	ModifiedCountThd.SetNum(AffectedCoords.Num());

	TMap<FIntVector, TQueue<FDestructionEvent, EQueueMode::Mpsc>*> ChunkEventQueues;
	FCriticalSection DestructionQueueLock;
	FCriticalSection FailedSection;

	ParallelFor(AffectedCoords.Num(), [&](int32 Index)
	{
		int32 LocalCount = 0;
		const FIntVector ChunkCoord = AffectedCoords[Index];
		ATerrainChunk* Chunk = nullptr;
		if (ChunkManager->ActiveChunks.Contains(ChunkCoord))
		{
			Chunk = ChunkManager->ActiveChunks[ChunkCoord];
		}
		FChunkData LocalChunkData;
		FChunkData* ChunkData = nullptr;
		{
			FScopeLock Lock(&ChunkManager->ChunkDataMap.GetCriticalSection()); // 또는 적절한 락
			ChunkData = ChunkManager->GetChunkData(ChunkCoord);
			LocalChunkData = *ChunkData;
		}
		if (!ChunkData)
		{
			FScopeLock Lock(&FailedSection);
			FailedCoords.Add(ChunkCoord);
			return;
		}
		TQueue<FDestructionEvent, EQueueMode::Mpsc>* EventQueue = new TQueue<FDestructionEvent, EQueueMode::Mpsc>();

		if (LocalChunkData.ModifyVoxelsByShape(Shape, ChunkManager->VoxelSize, ChunkCoord, Strength, EventQueue) > 0)
		{
			if (Chunk)
				Chunk->SetChunkState(ETerrainChunkState::Modified);

			{
				FScopeLock Lock(&DestructionQueueLock);
				ChunkEventQueues.Add(ChunkCoord, EventQueue);
			}
			{
				FScopeLock Lock(&ChunkManager->ChunkDataMap.GetCriticalSection());
				*ChunkData = LocalChunkData;
			}
			{
				FScopeLock Lock(&ChunkManager->ChunkCoordsToSaveLock);
				ChunkManager->ChunkCoordsToSave.Add(ChunkCoord);
			}
			LocalCount++;
		}
		else
		{
			delete EventQueue;
		}
		ModifiedCountThd[Index] = LocalCount;
	});

	int32 TotalModifiedCount = 0;
	for (int32 Count : ModifiedCountThd)
	{
		TotalModifiedCount += Count;
	}

	if (TotalModifiedCount > 0)
	{
		if (UWorld* World = TerrainManager->GetWorld())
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

	// === 결과 전달 ===
	AsyncTask(ENamedThreads::GameThread, [this, ChunkEventQueues, Shape]()
	{
		TArray<FDestructionEventContext> EventContexts;

		for (const auto& Pair : ChunkEventQueues)
		{
			const FIntVector ChunkCoord = Pair.Key;
			TQueue<FDestructionEvent, EQueueMode::Mpsc>* Queue = Pair.Value;
			if (!Queue) continue;

			FDestructionEventContext Context;
			Context.ChunkCoord = ChunkCoord;
			Context.DestructShape=Shape;

			TMap<uint8, TArray<FVector>> MaterialToPositions;
			FDestructionEvent E;
			while (Queue->Dequeue(E))
			{
				Context.Events.Add(E);
				MaterialToPositions.FindOrAdd(E.MaterialType).Add(E.VoxelWorldPosition);
			}
			delete Queue;

			for (const auto& MatPair : MaterialToPositions)
			{
				FPerMaterialVoxels Entry;
				Entry.MaterialType = MatPair.Key;
				Entry.VoxelPositions = MatPair.Value;
				Context.PerMaterialVoxelPositions.Add(Entry);
			}

			if (Context.Events.Num() > 0)
			{
				OnVoxelDestruction.Broadcast(Context);
				EventContexts.Add(Context);
			}
		}

		if (EventContexts.Num() > 0)
		{
			OnVoxelDestructionGlobal.Broadcast(EventContexts);
		}
	});

	return TotalModifiedCount;
}*/
