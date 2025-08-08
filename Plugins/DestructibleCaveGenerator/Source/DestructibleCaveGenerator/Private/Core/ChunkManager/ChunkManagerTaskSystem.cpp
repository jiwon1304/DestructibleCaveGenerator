// Copyright 2025 J2K2. All Rights Reserved.

#include "Core/ChunkManager/ChunkManagerTaskSystem.h"

#include "Chunk/TerrainChunk.h"
#include "Core/TerrainManager.h"

DECLARE_STATS_GROUP(TEXT("UChunkManagerTaskSystem"), STATGROUP_CHUNKMANAGER_TASKSYSTEM, STATCAT_Advanced);
DECLARE_CYCLE_STAT(TEXT("RequestGenerateData"), STAT_GENERATE, STATGROUP_CHUNKMANAGER_TASKSYSTEM)
DECLARE_CYCLE_STAT(TEXT("RequestMeshTasks"), STAT_MESH, STATGROUP_CHUNKMANAGER_TASKSYSTEM)
DECLARE_CYCLE_STAT(TEXT("RequestLoadChunk"), STAT_LOAD, STATGROUP_CHUNKMANAGER_TASKSYSTEM)
DECLARE_CYCLE_STAT(TEXT("RequestMeshUpload"), STAT_UPLOAD, STATGROUP_CHUNKMANAGER_TASKSYSTEM)
DECLARE_CYCLE_STAT(TEXT("RequestUnloadChunk"), STAT_UNLOAD, STATGROUP_CHUNKMANAGER_TASKSYSTEM)

UE_DISABLE_OPTIMIZATION

using namespace UE::Tasks;

void UChunkManagerTaskSystem::UpdateChunks(const FVector& ReferenceLocation)
{
	FGraphEventRef tmp = FFunctionGraphTask::CreateAndDispatchWhenReady(
	[]
	{
		return;
	});
	
	LoadDispatcher.Process();
	UnloadDispatcher.Process();
	UploadDispatcher.Process();
	
	if (!IsReferenceChunkCoordChanged())
	{
		return;
	}
	
	// TMap<FChunkVector, FGraphEventRef> Copy = RequestTasks;
	// for (auto& Pair : Copy)
	// {
	// 	FGraphEventRef Task = Pair.Value;
	// 	if (Task)
	// 	{
	// 		if (Task->IsComplete())
	// 		{
	// 			RequestTasks.Remove(Pair.Key);
	// 		}
	// 	}
	// }
	
	TArray<FChunkVector> ChunksToLoad;
	GetChunksToLoad(ChunksToLoad);
	for (FChunkVector v : ChunksToLoad)
	{
		bStopUpload.Emplace(v, false);

		if (RequestTasks.Contains(v) && RequestTasks[v].IsValid())
		{
			FGraphEventRef EventsOnProcess = RequestTasks[v];
			if (EventsOnProcess.IsValid())
			{
				RequestTasks[v] = BuildChunkTaskGraph(v, EventsOnProcess);
			}
			else
			{
				RequestTasks.Add({v, BuildChunkTaskGraph(v, tmp)});
			}
		}
		else
		{
			RequestTasks.Add({v, BuildChunkTaskGraph(v, tmp)});
		}
	}

	TArray<FChunkVector> ChunksToUnload;
	GetChunksToUnload(ChunksToUnload);
	for (FChunkVector v : ChunksToUnload)
	{
		TSharedPtr<FChunkTaskResults> Results = MakeShared<FChunkTaskResults>();
		Results->ChunkCoord = v;
		if (RequestTasks.Contains(v))
		{
			FGraphEventRef EventsOnProcess = RequestTasks[v];
			if (EventsOnProcess.IsValid())
			{
				RequestTasks[v] = RequestUnloadChunk(Results, EventsOnProcess);
			}
			else
			{
				RequestTasks.Add({v, RequestUnloadChunk(Results, tmp)});
			}
		}
		else
		{
			RequestTasks.Add({v, RequestUnloadChunk(Results, tmp)});
		}
		
		// RequestTasks.Add(RequestUnloadChunk(Results, tmp));
	}
	/**
	 * Get chunks to process
	 * 1. Loaded chunks with chunk data
	 * 2. Loaded chunks without chunk data (= newly generated chunk)
	 * 3. Modified chunks
	 */
	
	/**
	 * Now the tasks are concurrently run
	 */
	
	//
	// /**
	//  * Load chunks inside the render distance
	//  */
	// TArray<FChunkVector> ChunksToLoad;
	// GetChunksToLoad(ChunksToLoad);
}

// void UChunkManagerTaskSystem::RequestMeshUpdate(const FChunkVector& ChunkCoord, TSharedPtr<FChunkData> ChunkData)
// {
// 	FScopeLock Lock(&RequestMapLock);
// 	if (!Requests.Contains(ChunkCoord))
// 	{
// 		auto Request = MakeUnique<FChunkRequest>();
// 		Requests.Add(ChunkCoord, MoveTemp(Request));
// 	}
//
// 	// now we are safe from race condition
// 	Requests[ChunkCoord]->Queue.Enqueue( ChunkData);
// }

void UChunkManagerTaskSystem::Release()
{
	Reset();
	Super::Release();
}

void UChunkManagerTaskSystem::Reset()
{
	bTerminate = true;
	for (auto& Pair : RequestTasks)
	{
		if (Pair.Value)
		{
			Pair.Value->Wait();
		}
	}
	RequestTasks.Empty();
	
	Super::Reset();

}

void UChunkManagerTaskSystem::LoadAndUnloadChunks()
{
	/**
	 * Unload chunks outisde the render distance
	 */
	TArray<FChunkVector> ChunksToUnload;
	GetChunksToUnload(ChunksToUnload);

	for (const FChunkVector& Coord : ChunksToUnload)
	{
		UnloadChunk(Coord);
	}

	/**
	* Load chunks inside the render distance
	*/
	TArray<FChunkVector> ChunksToLoad;
	GetChunksToLoad(ChunksToLoad);

	// Get Actors from pool
	TArray<FChunkVector> ChunksToFill;
	ChunksToFill.Reserve(ChunksToLoad.Num());

	FScopeLock ScopeLock(&ActiveChunksLock);
	for (const FChunkVector& Coord : ChunksToLoad)
	{
		if (ATerrainChunk* NewChunk = LoadChunk(Coord))
		{
			NewChunk->ChunkCoordinate = Coord;
			const FVector WorldLocation = ChunkToWorldLocation(Coord);
			NewChunk->ResetAndActivate(Coord, WorldLocation, FVector(VoxelSize));
			NewChunk->SetActive(true);
			ActiveChunks.Add(Coord, NewChunk);
			FScopeLock Lock(&ChunkDataMapLock);
			if (!ChunkDataMap.Contains(Coord))
			{
				ChunksToFill.Add(Coord);
			}
		}
	}

	// fill chunks asynchronously
	

	// now we request for mesh
}

// void UChunkManagerTaskSystem::ProcessRequests()
// {
// 	FScopeLock Lock(&RequestMapLock);
// 	for (auto& Pair : Requests)
// 	{
// 		FChunkVector Coord = Pair.Key;
// 		/** Dequeue until last element */
// 		TSharedPtr<FChunkData> ChunkData = nullptr;
// 		while (Pair.Value->Queue.Dequeue(ChunkData))
// 		{
// 			// dequeue until empty	
// 		}
// 		if (ChunkData)
// 		{
// 			LaunchTasks(Coord, ChunkData);
// 		}
// 	}
// }

void UChunkManagerTaskSystem::LaunchTasks(FChunkVector ChunkCoord, const TSharedPtr<FChunkData> ChunkData)
{
	// FGraphEventRef Prepare = FFunctionGraphTask::CreateAndDispatchWhenReady([this, ChunkData]
	// {
	//
	// })
}

// void UChunkManagerTaskSystem::FillAndRequest(TArray<FChunkVector> CoordsToFill)
// {
// 	for (const FChunkVector& Coord : CoordsToFill)
// 	{
// 		FTask Task = UE::Tasks::Launch(
// 			*FString::Printf(TEXT("FillAndRequest(%d, %d, %d)"), Coord.X, Coord.Y, Coord.Z),
// 			[this, Coord]()
// 			{
// 				TSharedPtr<FChunkData> ChunkData = GenerateChunkData(Coord);
// 				this->RequestMeshUpdate(Coord, ChunkData);
// 			}
// 			);
// 	}
// }

void UChunkManagerTaskSystem::UnloadChunksFunc()
{
	TArray<FChunkVector> ChunksToUnload;
	GetChunksToUnload(ChunksToUnload);
	for (const FChunkVector& ChunkCoord : ChunksToUnload)
	{
		UnloadChunk(ChunkCoord);	
	}
}

TSharedPtr<FChunkData> UChunkManagerTaskSystem::GenerateChunkData(const FChunkVector& ChunkCoord)
{
	TSharedPtr<FChunkData> NewChunkData = MakeShared<FChunkData>();
	OwnerManager->NoiseGenerator->FillChunkData(NewChunkData, ChunkCoord);
	
	FScopeLock ScopeLock(&ChunkDataMapLock);
	ChunkDataMap.Add(ChunkCoord, NewChunkData);
	
	return NewChunkData;
}

FGraphEventRef UChunkManagerTaskSystem::BuildChunkTaskGraph(
	const FChunkVector& ChunkCoord, FGraphEventRef Prerequisite)
{
	auto Results = MakeShared<FChunkTaskResults>();
	Results->ChunkCoord = ChunkCoord;

	// 1. Generate Chunk Data
	FGraphEventRef GenerateDataTask = RequestGenerateData(Results, Prerequisite);

	// 2. Mesh Generation (after GenerateDataTask)
	FGraphEventRef MeshTask = RequestMeshTasks(Results, GenerateDataTask);

	// 3. Load Chunk Actor (after MeshTask)
	FGraphEventRef LoadChunkTask = RequestLoadChunk(Results, MeshTask);

	// 4. Mesh Upload (after LoadChunkTask)
	FGraphEventRef MeshUploadTask = RequestMeshUpload(Results, LoadChunkTask);

	return MeshUploadTask;
}

FGraphEventRef UChunkManagerTaskSystem::RequestGenerateData(
	TSharedPtr<FChunkTaskResults> Results,
	FGraphEventRef Prerequisite)
{
	if (bTerminate)
	{
		return FGraphEventRef();
	}
	FGraphEventRef FillTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
	[this, Results]()
	{
		Results->ChunkData = MakeShared<FChunkData>();
		OwnerManager->NoiseGenerator->FillChunkData(Results->ChunkData, Results->ChunkCoord);
	}, TStatId(), Prerequisite, ENamedThreads::AnyBackgroundThreadNormalTask
	);
	
	return FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, Results]()
		{
			FScopeLock ScopeLock(&ChunkDataMapLock);
			ChunkDataMap.Add(Results->ChunkCoord, Results->ChunkData);
		},
		GET_STATID(STAT_GENERATE), FillTask, ENamedThreads::AnyBackgroundThreadNormalTask
	);
}

FGraphEventRef UChunkManagerTaskSystem::RequestMeshTasks(
	TSharedPtr<FChunkTaskResults> Results,
	FGraphEventRef Prerequisite)
{
	if (bTerminate || bStopUpload[Results->ChunkCoord])
	{
		return FGraphEventRef();
	}

	Results->MeshData = MakeShared<FChunkStaticMeshData>();
	Results->MeshData->Init(DCG_MAX_LOD_LEVEL + 1, OwnerManager->GetNumMaterials());

	FGraphEventArray TaskRefs;

	for (int Level = 0; Level <= DCG_MAX_LOD_LEVEL; ++Level)
	{
		FGraphEventRef LODTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
			[this, Results, Level]()
			{
				Results->ChunkData->DataLock.ReadLock();
				FDensityArrays DensityArrays = Results->ChunkData->DensityMap;
				Results->ChunkData->DataLock.ReadUnlock();
				MarchingCubes.GenerateMesh(
					DensityArrays,
					Level,
					Results->MeshData->LODLevels[Level]
				);
			},
			TStatId(), Prerequisite, ENamedThreads::AnyBackgroundThreadNormalTask
		);
		TaskRefs.Add(LODTask);
	}

	FGraphEventRef MaxDensityTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, Results]()
		{
			Results->ChunkData->DataLock.ReadLock();
			ChunkDensityArray MaxDensities = Results->ChunkData->MaxDensityArray;
			ChunkMaterialArray MaxMaterials = Results->ChunkData->MaxDensityMaterialArray;
			Results->ChunkData->DataLock.ReadUnlock();

			MarchingCubes.GenerateMaxDensityMesh(
				MaxDensities,
				MaxMaterials,
				Results->MeshData->MaxDensityMesh
			);
		},
		TStatId(), Prerequisite, ENamedThreads::AnyBackgroundThreadNormalTask
	);
	TaskRefs.Add(MaxDensityTask);

	// 마지막 작업: 모든 TaskRefs가 끝난 이후에 실행
	FGraphEventRef FinalTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[]() {},
		GET_STATID(STAT_MESH), &TaskRefs, ENamedThreads::AnyBackgroundThreadNormalTask
	);

	return FinalTask;
}

FGraphEventRef UChunkManagerTaskSystem::RequestLoadChunk(
	TSharedPtr<FChunkTaskResults> Results,
	FGraphEventRef Prerequisite)
{
	return FFunctionGraphTask::CreateAndDispatchWhenReady(
	[this, Results]()
	{
		if (bTerminate || bStopUpload[Results->ChunkCoord])
		{
			return;
		}
		FGameThreadDispatcher::FTaskHandle Handle = LoadDispatcher.Enqueue([Results, this]
		{
			LoadAndIntializeChunk(Results->ChunkCoord, Results->Chunk);
		});
		while (!LoadDispatcher.IsTaskCompleted(Handle.Id))
		{
			LoadDispatcher.Wait(Handle, FTimespan(0,0,0,0,1000*1000));
		}
		
	}, GET_STATID(STAT_LOAD), Prerequisite, ENamedThreads::AnyBackgroundThreadNormalTask
	);
}
// FGraphEventRef UChunkManagerTaskSystem::RequestLoadChunk(
// 	TSharedPtr<FChunkTaskResults> Results,
// 	FGraphEventRef Prerequisite)
// {
// 	if (bTerminate)
// 	{
// 		return FGraphEventRef();
// 	}
// 	return FFunctionGraphTask::CreateAndDispatchWhenReady(
// 	[this, Results]()
// 	{
// 		LoadAndIntializeChunk(Results->ChunkCoord, Results->Chunk);
// 	}, GET_STATID(STAT_LOAD), Prerequisite, ENamedThreads::GameThread
// 	);
// }

FGraphEventRef UChunkManagerTaskSystem::RequestMeshUpload(
	TSharedPtr<FChunkTaskResults> Results,
	FGraphEventRef Prerequisite)
{
	if (bTerminate || bStopUpload[Results->ChunkCoord])
	{
		return FGraphEventRef();
	}
	FGraphEventRef LoadTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[Results, this]()
		{
			if (bTerminate || bStopUpload[Results->ChunkCoord])
			{
				return;
			}
			if (Results->Chunk)
			{
				Results->Chunk->LoadMeshData(*Results->MeshData.Get());
			}
		}, TStatId(), Prerequisite, ENamedThreads::AnyBackgroundThreadNormalTask
		);

	FGraphEventRef UploadTask = FFunctionGraphTask::CreateAndDispatchWhenReady(
		[this, LoadTask, Results]()
		{
			if (bTerminate || bStopUpload[Results->ChunkCoord])
			{
				return;
			}
			if (Results->Chunk)
			{
				Results->Chunk->UploadMesh_NoUpdate();
			}
		}, GET_STATID(STAT_UPLOAD), LoadTask, ENamedThreads::AnyBackgroundThreadNormalTask
		);

	return FFunctionGraphTask::CreateAndDispatchWhenReady(
		[Results, this]()
		{
			if (bTerminate || bStopUpload[Results->ChunkCoord])
			{
				return;
			}
			if (Results->Chunk)
			{
				UploadDispatcher.Enqueue([Results]
				{
					Results->Chunk->MarkAsDirtyMesh();
				});
			}
		}, GET_STATID(STAT_UPLOAD), LoadTask, ENamedThreads::AnyBackgroundThreadNormalTask
		);
}

FGraphEventRef UChunkManagerTaskSystem::RequestUnloadChunk(
	TSharedPtr<FChunkTaskResults> Results,
		FGraphEventRef Prerequisite)
{
	bStopUpload[Results->ChunkCoord] = true;
	Prerequisite->Wait();
	UnloadDispatcher.Enqueue(
	[Results, this]()
	{
		if (bTerminate)
		{
			return;
		}
		FScopeLock ScopeLock(&ActiveChunksLock);
		UnloadChunk(Results->ChunkCoord);
	}
	);
	return nullptr;
	//
	//
	// return FFunctionGraphTask::CreateAndDispatchWhenReady(
	// 	[Results, this]()
	// 	{
	// 		if (bTerminate)
	// 		{
	// 			return;
	// 		}
	// 		FScopeLock ScopeLock(&ActiveChunksLock);
	// 		UnloadChunk(Results->ChunkCoord);
	// 	}, GET_STATID(STAT_UNLOAD), Prerequisite, ENamedThreads::GameThread
	// 	);
}

void UChunkManagerTaskSystem::LoadAndIntializeChunk(const FChunkVector& ChunkCoord, TObjectPtr<ATerrainChunk>& Chunk)
{
	FScopeLock ScopeLock(&ActiveChunksLock);
	if (ActiveChunks.Contains(ChunkCoord))
	{
		Chunk = ActiveChunks[ChunkCoord];
	}
	else
	{
		Chunk = LoadChunk(ChunkCoord); // LoadChunk가 ATerrainChunk* 반환
		if (Chunk)
		{
			Chunk->ChunkCoordinate = ChunkCoord;
			const FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
			Chunk->ResetAndActivate(ChunkCoord, WorldLocation, FVector(VoxelSize));
			Chunk->SetActive(true);
			ActiveChunks.Add(ChunkCoord, Chunk);
		}
	}
	check(Chunk)
}
