// Copyright 2025 J2K2. All Rights Reserved.

#include "Core/ChunkManager.h"


#include "Chunk/ChunkPool.h"
#include "Core/TerrainManager.h"
#include "Core/Scheduler/ChunkScheduler.h"
#include "DrawDebugHelpers.h"
#include "Async/ParallelFor.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#include "Utils/ChunkUtils.h"
UE_DISABLE_OPTIMIZATION

UChunkManager::UChunkManager() : ChunkClass(ATerrainChunk::StaticClass())
{
}

void UChunkManager::Initialize(ATerrainManager* InManager)
{
	if (!ChunkClass)
	{
		ChunkClass = ATerrainChunk::StaticClass();
	}

	OwnerManager = InManager;

	// ChunkScheduler = NewObject<UChunkScheduler>(this);
	// ChunkScheduler->SetTerrainManger(OwnerManager);

	// 멤버 초기화
	ChunkPool = NewObject<UChunkPool>(this);
	if (ChunkPool)
	{
		ChunkPool->Initialize(InitialPoolSize, INT_MAX, pow(RenderDistance * 2 + 1, 3) * 2, 2,
		                      ChunkClass, InManager);
	}
	// FillDistance = RenderDistance + 2;
}

void UChunkManager::ProcessResize() const
{
	ChunkPool->TickResize();
}

TSharedPtr<FChunkData> UChunkManager::GetChunkData(const FIntVector& ChunkCoord)
{
	FScopeLock Lock(&ChunkDataMapLock);
	if (TSharedPtr<FChunkData>* Found = ChunkDataMap.Find(ChunkCoord))
	{
		return *Found; // 포인터 반환
	}
	return nullptr;
}

ATerrainChunk* UChunkManager::LoadChunk(const FIntVector& ChunkCoord)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("LoadChunk")
	if (!ChunkPool) return nullptr;

	// 이미 활성 청크가 있다면 반환
	if (ActiveChunks.Contains(ChunkCoord))
	{
		return ActiveChunks[ChunkCoord];
	}

	if (ATerrainChunk* ChunkActor = ChunkPool->RentChunk())
	{
		OnChunkLoadDelegate.Broadcast(ChunkActor->ChunkCoordinate, ChunkActor);
		return ChunkActor;
	}

	// 풀에 여유가 없으면 PendingChunks에 추가
	// PendingChunks.Enqueue(ChunkCoord);
	UE_LOG(LogDCG, Warning, TEXT("Pool is empty."))
	return nullptr;
}

void UChunkManager::UnloadChunk(const FIntVector& ChunkCoord)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::UnloadChunk)
	// 액터 비활성화 및 풀 반환
	if (ATerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord))
	{
		if (ATerrainChunk* Chunk = *ChunkPtr)
		{
			//Chunk->SetChunkState(ETerrainChunkState::Unloaded);
			OnChunkUnloadDelegate.Broadcast(Chunk->ChunkCoordinate, Chunk);
			Chunk->Deactivate();
			check(ChunkPool)
			if (ChunkPool) ChunkPool->ReturnChunk(Chunk);
			Chunk->SetActive(false);
		}
		ActiveChunks.Remove(ChunkCoord);
	}
}

void UChunkManager::LoadInitialChunks(const FVector& InitialLocation)
{
	if (!bInitialChunkLoad) return;
	UpdateChunks(InitialLocation);
}

void UChunkManager::UpdateChunkStreaming(const FVector& ReferenceLocation)
{
	UpdateReferenceCoord(WorldToChunkCoord(ReferenceLocation));
	
	if (!bUpdateStreaming)
	{
		return;
	}

	UpdateChunks(ReferenceLocation);
}

FIntVector UChunkManager::WorldToChunkCoord(const FVector& WorldLocation) const
{
	// 월드 좌표 → 청크 좌표 변환 (음수 좌표도 정렬되도록)
	return FIntVector(
		FMath::FloorToInt(WorldLocation.X / (DCG_CHUNK_SIZE * VoxelSize)),
		FMath::FloorToInt(WorldLocation.Y / (DCG_CHUNK_SIZE * VoxelSize)),
		FMath::FloorToInt(WorldLocation.Z / (DCG_CHUNK_SIZE * VoxelSize))
	);
}

FVector UChunkManager::ChunkToWorldLocation(const FIntVector& ChunkCoord) const
{
	// 청크 좌표 → 월드 좌표 변환 (청크의 시작점 위치)
	return FVector(
		ChunkCoord.X * DCG_CHUNK_SIZE * VoxelSize,
		ChunkCoord.Y * DCG_CHUNK_SIZE * VoxelSize,
		ChunkCoord.Z * DCG_CHUNK_SIZE * VoxelSize
	);
}

TSet<FIntVector> UChunkManager::GetChunkCoordsInAABB(FBox Box) const
{
	TSet<FIntVector> AffectedCoordsSet;
	FIntVector MinChunkCoord = WorldToChunkCoord(Box.Min);
	FIntVector MaxChunkCoord = WorldToChunkCoord(Box.Max);

	for (int32 z = MinChunkCoord.Z; z <= MaxChunkCoord.Z; ++z)
		for (int32 y = MinChunkCoord.Y; y <= MaxChunkCoord.Y; ++y)
			for (int32 x = MinChunkCoord.X; x <= MaxChunkCoord.X; ++x)
			{
				FIntVector ChunkCoord(x, y, z);
				FBox ChunkBound = FBox(
					ChunkToWorldLocation(ChunkCoord),
					ChunkToWorldLocation(ChunkCoord + FIntVector(1, 1, 1))
				);

				if (ChunkBound.Intersect(Box))
					AffectedCoordsSet.Add(ChunkCoord);
			}

	return AffectedCoordsSet;
}

void UChunkManager::GetChunkCoordsInRange(TSet<FIntVector>& OutCoords, const FVector& Center, int32 DistanceInChunks)
{
	// 중심 위치에서 ChunkCoord 계산
	const FIntVector CenterChunk = WorldToChunkCoord(Center);

	// 거리 범위 반복
	for (int32 z = -DistanceInChunks; z <= DistanceInChunks; ++z)
		for (int32 y = -DistanceInChunks; y <= DistanceInChunks; ++y)
			for (int32 x = -DistanceInChunks; x <= DistanceInChunks; ++x)
			{
				FIntVector ChunkCoord = CenterChunk + FIntVector(x, y, z);
				OutCoords.Add(ChunkCoord);
			}
}

TArray<ATerrainChunk*> UChunkManager::GetChunksInRadius(const FVector& Center, float Radius)
{
	TArray<ATerrainChunk*> Result;
	FSphere Sphere(Center, Radius);

	// Octree 사용 시 Octree로 조회
	// if (ChunkOctree) { ChunkOctree->Query(Center, Radius, Result); return Result; }

	// Octree 미사용 시 순회

	FScopeLock ScopeLock(&ActiveChunksLock);
	for (const auto& Pair : ActiveChunks)
	{
		const FIntVector& Key = Pair.Key;
		ATerrainChunk* Chunk = Pair.Value;
		if (!Chunk) continue;

		FVector Origin = ChunkToWorldLocation(Chunk->ChunkCoordinate);
		FVector Extent = FVector(DCG_CHUNK_SIZE * VoxelSize);

		FBox ChunkBox(Origin - Extent, Origin + Extent);
		// 일단 AABB끼리 검사. 나중에 Sphere-Box 비교 찾으면 바꾸면 될듯
		if (FBoxSphereBounds::SpheresIntersect(FBoxSphereBounds(ChunkBox), FBoxSphereBounds(Sphere)))
		{
			Result.Add(Chunk);
		}
		// FVector ChunkLocation = Chunk->GetActorLocation();
		// if (FVector::Dist(ChunkLocation, Center) <= Radius)
		// {
		//     Result.Add(Chunk);
		// }
	}
	return Result;
}

TArray<ATerrainChunk*> UChunkManager::GetChunksInBox(const FBox& Box)
{
	//PROFILE_BEGIN("GetChunksInBox")
	TArray<ATerrainChunk*> Result;

	FScopeLock ScopeLock(&ActiveChunksLock);
	for (const auto& Pair : ActiveChunks)
	{
		const FIntVector& Key = Pair.Key;
		ATerrainChunk* Chunk = Pair.Value;
		if (!Chunk) continue;

		//Chunk->GetActorBounds(false, Origin, Extent);
		FVector Origin = ChunkToWorldLocation(Chunk->ChunkCoordinate);
		FVector Extent = FVector(DCG_CHUNK_SIZE * VoxelSize);
		FBox ChunkBox(Origin - Extent, Origin + Extent);

		// 두 AABB가 겹치는지 검사
		if (Box.Intersect(ChunkBox))
		{
			Result.Add(Chunk);
		}
	}
	////PROFILE_END("GetChunksInBox")
	return Result;
}

//
// void UChunkManager::UpdateChunks(const FVector& ReferenceLocation)
// {
// 	//PROFILE_BEGIN("UpdateChunks")
// 	switch (ChunkLoadMode)
// 	{
// 	case EChunkLoadMode::BlockingSerial:
// 		UpdateChunksBlockingSerial(ReferenceLocation, NoiseGenerator);
// 		break;
//
// 	case EChunkLoadMode::BlockingParallel:
// 		UpdateChunksBlockingParallel(ReferenceLocation, NoiseGenerator);
// 		break;
//
// 	case EChunkLoadMode::Task:
// 		UpdateChunksTask(ReferenceLocation, NoiseGenerator);
// 		break;
// 	case EChunkLoadMode::ScheduledTask:
// 		UpdateChunksScheduled(ReferenceLocation, NoiseGenerator);
// 		break;
// 	// case EChunkLoadMode::Runnable:
// 	//     UpdateChunksBlockingRunnable(ReferenceLocation, NoiseGenerator);
// 	//     break;
// 	//
// 	// case EChunkLoadMode::GPUBlocking:
// 	//     UpdateChunksBlockingGPUBlocking(ReferenceLocation, NoiseGenerator);
// 	//     break;
// 	//
// 	// case EChunkLoadMode::GPUTask:
// 	//     UpdateChunksBlockingGPUTask(ReferenceLocation, NoiseGenerator);
// 	//     break;
// 	//
// 	// case EChunkLoadMode::GPURunnable:
// 	//     UpdateChunksBlockingGPURunnable(ReferenceLocation, NoiseGenerator);
// 	//     break;
//
// 	default:
// 		UE_LOG(LogDCG, Error, TEXT("Invalid EChunkLoadMode specified."));
// 		break;
// 	}
// 	////PROFILE_END("UpdateChunks")
// }
// #pragma region LegacyUpdateChunks
// void UChunkManager::UpdateChunksBlockingSerial(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
// {
// 	/*TSet<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, RenderDistance);
// 	TSet<FIntVector> FillChunks = GetRequiredChunks(ReferenceLocation, FillDistance);*/
//
// 	TArray<ATerrainChunk*> ChunksToGenerateMesh;
// 	TArray<ATerrainChunk*> ChunksToUpdateMesh;
//
// 	LoadAndUnloadChunks(NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh,ReferenceLocation);
// 	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);
// 	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
// 	{
// 		if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
// 		{
// 			Chunk->PrepareMesh(0, ChunkData);
// 			Chunk->UploadMesh();
// 			//Chunk->GenerateMesh();
// 			//Chunk->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
// 		}
// 	}
// 	FillChunks(NoiseGenerator);
// }
//
// void UChunkManager::UpdateChunksBlockingParallel(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
// {
// 	/*TSet<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, RenderDistance);
// 	TSet<FIntVector> FillChunks = GetRequiredChunks(ReferenceLocation, FillDistance);*/
//
// 	TArray<ATerrainChunk*> ChunksToGenerateMesh;
// 	TArray<ATerrainChunk*> ChunksToUpdateMesh;
//
// 	LoadAndUnloadChunks(NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh,ReferenceLocation);
// 	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);
//
// 	const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
// 	if (NumChunksToGenerateMesh == 0)
// 	{
// 		return;
// 	}
//
// 	// NumThreads == 0 일 경우 청크 당 쓰레드 한 개 할당
// 	const uint32 NumFetchThreads = NumThreads != 0 ? NumThreads : NumChunksToGenerateMesh;
// 	const uint32 NumChunksPerThread = NumThreads != 0 ? NumChunksToGenerateMesh / NumFetchThreads + 1 : 1;
// 	ParallelFor(NumFetchThreads, [&](const int ThreadIdx)
// 	{
// 		uint32 StartChunkIdx = ThreadIdx * NumChunksPerThread;
// 		uint32 EndChunkIdx = FMath::Min(StartChunkIdx + NumChunksPerThread, NumChunksToGenerateMesh);
//
// 		for (uint32 ChunkIdx = StartChunkIdx; ChunkIdx < EndChunkIdx; ++ChunkIdx)
// 		{
// 			if (ATerrainChunk* Chunk = ChunksToGenerateMesh[ChunkIdx])
// 			{
// 				if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
// 				{
// 					Chunk->PrepareMesh(0, ChunkData);
// 				}
// 			}
// 		}
// 	});
//
//
// 	//PROFILE_BEGIN("Parallel-GenMesh")
// 	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
// 	{
// 		//PROFILE_SCOPE_TIME("Genmesh-SingleTime")
// 		Chunk->UploadMesh();
// 		//Chunk->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
// 	}
// 	//PROFILE_END("Parallel-GenMesh")
// 	FillChunks(NoiseGenerator);
// }
//
// void UChunkManager::UpdateChunksTask(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
// {
// 	//PROFILE_BEGIN("UpdateChunksTask")
// 	// 완료된 Task 처리
// 	// 0. 완료된 Task 처리
// 	uint32 NumTaskDone = 0;
// 	TArray<UE::Tasks::TTask<ATerrainChunk*>> CompletedTasks;
//
// 	//PROFILE_BEGIN("UpdateChunksTask-GetResult")
// 	// 분리된 처리 루프: IsCompleted 된 것만 추출
// 	while (!PrepareMeshTasks.IsEmpty())
// 	{
// 		UE::Tasks::TTask<ATerrainChunk*> TaskDone;
// 		if (!PrepareMeshTasks.Peek(TaskDone))
// 			break;
//
// 		if (!TaskDone.IsCompleted())
// 			break;
//
// 		PrepareMeshTasks.Pop();
// 		CompletedTasks.Add(MoveTemp(TaskDone));
// 		if (NumMeshGeneratePerTick > 0 && ++NumTaskDone >= NumMeshGeneratePerTick)
// 			break;
// 	}
//
// 	//PROFILE_END("UpdateChunksTask-GetResult")
// 	//PROFILE_BEGIN("UpdateChunksTask-GenerateMesh")
// 	// 안전하게 GetResult (확실히 Completed된 상태)
// 	for (UE::Tasks::TTask<ATerrainChunk*>& Task : CompletedTasks)
// 	{
// 		if (ATerrainChunk* ChunkDone = Task.GetResult())
// 		{
// 			ChunkDone->UploadMesh();
// 			//ChunkDone->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
// 		}
// 	}
// 	//PROFILE_END("UpdateChunksTask-GenerateMesh")
//
// 	//PROFILE_BEGIN("UpdateChunksTask-GetRequiredChunks")
// 	// 1. 기준 좌표
// 	/*TSet<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, RenderDistance);
// 	TSet<FIntVector> FillChunks = GetRequiredChunks(ReferenceLocation, FillDistance);*/
//
// 	TArray<ATerrainChunk*> ChunksToGenerateMesh;
// 	TArray<ATerrainChunk*> ChunksToUpdateMesh;
//
// 	LoadAndUnloadChunks(NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh,ReferenceLocation);
// 	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);
//
// 	const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
// 	/*if (NumChunksToGenerateMesh == 0)
// 	{
// 	    //PROFILE_END("UpdateChunksTask")
// 	    return;
// 	}*/
//
// 	// TTask 기반 비동기 메시 준비
// 	TArray<TUniquePtr<UE::Tasks::TTask<void>>> Tasks;
// 	Tasks.Reserve(NumChunksToGenerateMesh);
//
// 	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
// 	{
// 		// Chunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
// 		UE::Tasks::TTask<ATerrainChunk*> Task =
// 			UE::Tasks::Launch(UE_SOURCE_LOCATION,
// 			                  [this, Chunk]
// 			                  {
// 				                  if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
// 				                  {
// 					                  Chunk->PrepareMesh(0, ChunkData);
// 					                  return Chunk;
// 				                  }
// 				                  return static_cast<ATerrainChunk*>(nullptr);
// 			                  });
// 		PrepareMeshTasks.Enqueue(MoveTemp(Task));
// 	}
// 	//PROFILE_END("UpdateChunksTask-GetRequiredChunks")
// 	//PROFILE_END("UpdateChunksTask")
// 	FillChunks(NoiseGenerator);
// }
// #pragma endregion

FString UChunkManager::GetChunkSaveFilePath(const FString& MapName)
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Chunks"), MapName + TEXT("_WorldChunks.bin"));
}

void UChunkManager::SaveChunksToDisk(const FString& MapName)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::SaveModifiedChunksToDisk);
	FScopeLock ScopeLock(&ChunkDataMapLock);

	TArray<FIntVector> ChunksToSaveCopy;
	{
		FScopeLock Lock(&ChunkCoordsToSaveLock);
		ChunksToSaveCopy = ChunkCoordsToSave.Array();
		ChunkCoordsToSave.Reset();
	}

	TArray<uint8> TotalBytes;
	FMemoryWriter Writer(TotalBytes, true);

	const uint32 Version = 1;
	Writer << const_cast<uint32&>(Version);

	int32 ChunkCount = ChunksToSaveCopy.Num();
	Writer << ChunkCount;

	for (FIntVector& Coord : ChunksToSaveCopy)
	{
		if (TSharedPtr<FChunkData>* ChunkDataPtr = ChunkDataMap.Find(Coord))
		{
			TArray<uint8> Bytes;
			(*ChunkDataPtr)->SerializeToBytes(Bytes);

			Writer << Coord.X;
			Writer << Coord.Y;
			Writer << Coord.Z;
			int32 DataSize = Bytes.Num();
			Writer << DataSize;
			Writer.Serialize(Bytes.GetData(), DataSize);
		}
	}

	const FString SavePath = GetChunkSaveFilePath(MapName);
	FString SaveDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Chunks"));
	IFileManager::Get().MakeDirectory(*SaveDir, true);
	if (FFileHelper::SaveArrayToFile(TotalBytes, *SavePath))
	{
		UE_LOG(LogDCG, Log, TEXT("Saved %d chunks to %s"), ChunkCount, *SavePath);
	}
	else
	{
		UE_LOG(LogDCG, Warning, TEXT("Failed to save chunks to %s"), *SavePath);
	}
}

void UChunkManager::LoadChunksFromDisk(const FString& MapName)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::LoadChunksFromDisk);
	FScopeLock ScopeLock(&ChunkDataMapLock);

	const FString LoadPath = GetChunkSaveFilePath(MapName);
	TArray<uint8> TotalBytes;
	if (!FFileHelper::LoadFileToArray(TotalBytes, *LoadPath))
	{
		UE_LOG(LogDCG, Warning, TEXT("No saved chunk file found at %s"), *LoadPath);
		return;
	}

	FMemoryReader Reader(TotalBytes, true);

	uint32 Version;
	Reader << Version;

	int32 ChunkCount = 0;
	Reader << ChunkCount;

	for (int32 i = 0; i < ChunkCount; ++i)
	{
		FIntVector Coord;
		int32 DataSize = 0;

		Reader << Coord.X;
		Reader << Coord.Y;
		Reader << Coord.Z;
		Reader << DataSize;

		TArray<uint8> ChunkBytes;
		ChunkBytes.SetNumUninitialized(DataSize);
		Reader.Serialize(ChunkBytes.GetData(), DataSize);

		TSharedPtr<FChunkData> NewData = MakeShared<FChunkData>();
		NewData->DeserializeFromBytes(ChunkBytes);

		ChunkDataMap.Add(Coord, NewData);
		FScopeLock Lock(&ChunkCoordsToSaveLock);
		ChunkCoordsToSave.Add(Coord);
	}
	UE_LOG(LogDCG, Log, TEXT("Loaded %d chunks from disk."), ChunkCount);
}

void UChunkManager::Release()
{
	UE_LOG(LogDCG, Log, TEXT("UChunkManager::Release() - Starting full cleanup process..."));
	// ShutdownAsyncTasks();
	// if (IsValid(ChunkScheduler))
	// {
	// 	ChunkScheduler->Release();
	// 	ChunkScheduler = nullptr;
	// }
	ReleaseChunkDataMap();
}

void UChunkManager::Reset()
{
	FScopeLock ScopeLock(&ActiveChunksLock);
	// 청크 풀 초기화 (액터 반환 및 클리어)
	if (ChunkPool)
	{
		TArray<FIntVector> ActiveChunkCoordArray;
		ActiveChunks.GetKeys(ActiveChunkCoordArray);

		for (const FIntVector& Coord : ActiveChunkCoordArray)
		{
			UnloadChunk(Coord);
		}

		ActiveChunks.Empty();
		//ChunkPool->CleanupPool();
	}
	// 저장된 ChunkData 삭제
	ReleaseChunkDataMap();
	
}

// /**
//  * 실행 중인 모든 비동기 Task가 완료될 때까지 기다리고,
//  * Task가 할당한 동적 메모리를 해제합니다.
//  */
// void UChunkManager::ShutdownAsyncTasks()
// {
// 	UE_LOG(LogDCG, Log, TEXT("Shutting down asynchronous tasks..."));
// 	
// 	// 'Chunk Data Fill' Task 정리
// 	if (PendingChunkFillTasks.Num() > 0)
// 	{
// 		UE_LOG(LogDCG, Log, TEXT("Waiting for %d pending chunk data fill tasks..."), PendingChunkFillTasks.Num());
// 		for (UE::Tasks::TTask<FChunkFillResult>& Task : PendingChunkFillTasks)
// 		{
// 			if (Task.IsValid() && !Task.IsCompleted())
// 			{
// 				Task.Wait(); // Task가 완료될 때까지 대기합니다.
// 			}
//             
// 			// Task 완료 후, Task가 할당한 메모리를 반드시 해제합니다.
// 			if (Task.IsValid())
// 			{
// 				FChunkFillResult Result = Task.GetResult();
// 				if (Result.GeneratedData)
// 				{
// 					delete Result.GeneratedData;
// 					Result.GeneratedData = nullptr;
// 				}
// 			}
// 		}
// 	}
// 	PendingChunkFillTasks.Empty();
// 	FillingChunks.Empty();
//
// 	// 'Prepare Mesh' Task 정리
// 	if (!PrepareMeshTasks.IsEmpty())
// 	{
// 		UE_LOG(LogDCG, Log, TEXT("Waiting for pending mesh preparation tasks..."));
// 		UE::Tasks::TTask<ATerrainChunk*> PrepareTask;
// 		while (PrepareMeshTasks.Dequeue(PrepareTask))
// 		{
// 			if (PrepareTask.IsValid() && !PrepareTask.IsCompleted())
// 			{
// 				PrepareTask.Wait(); // Task 완료 대기
// 			}
// 			// 결과물인 ATerrainChunk*는 UObject이므로 GC가 관리합니다. delete하지 않습니다.
// 		}
// 	}
// }
//
void UChunkManager::ReleaseChunkDataMap()
{
	FScopeLock ScopeLock(&ChunkDataMapLock);
	for (auto& Pair : ChunkDataMap)
	{
		TSharedPtr<FChunkData> Data = Pair.Value;
		if (Data)
		{
			Data.Reset();
		}
	}
	ChunkDataMap.Empty();
}


void UChunkManager::DrawDebugBounds(UWorld* World, FColor Color)
{
	if (!World) return;

	for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
	{
		const FIntVector& ChunkCoord = Pair.Key;

		// 원하는 작업 수행
		if (ATerrainChunk* Chunk = Pair.Value)
		{
			const FVector Origin = FVector(ChunkCoord) * DCG_CHUNK_SIZE * VoxelSize;
			const FVector BoxExtent = FVector(DCG_CHUNK_SIZE * VoxelSize * 0.5f);

			DrawDebugBox(
				World,
				Origin + BoxExtent, // 중심 위치
				BoxExtent, // 반지름
				Color,
				false,
				-1,
				0,
				16
			);
		}
	}
}

void UChunkManager::DrawDebugPoints(UWorld* World, int Stride, mat_type MatType, float IsoLevel)
{
	if (!World) return;

	float StrideSqrt = FMath::Sqrt(static_cast<float>(Stride));

	for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
	{
		const FIntVector& ChunkCoord = Pair.Key;

		if (ATerrainChunk* Chunk = Pair.Value)
		{
			const FVector Origin = FVector(ChunkCoord) * DCG_CHUNK_SIZE * VoxelSize;
			TSharedPtr<FChunkData> Data = nullptr;
			{
				FScopeLock Lock(&ChunkDataMapLock);
				Data = ChunkDataMap[ChunkCoord];
			}
			if (Data == nullptr)
			{
				continue;
			}
			FRWScopeLock Lock(Data->DensityLock, SLT_ReadOnly);
			if (MatType >= Data->DensityMap.Num())
			{
				return;
			}
			auto Densities = Data->DensityMap[MatType];
			for (auto DensityPair : Densities)
			{
				FIntVector LocalCoord = DensityPair.Key;
				if (LocalCoord.X % Stride == 0 && LocalCoord.Y % Stride == 0 && LocalCoord.Z % Stride == 0)
				{
					FIntVector Offset = LocalCoord * VoxelSize;
					float* Valptr = DensityPair.Value;
					float Val = *Valptr;

					FLinearColor Col;
					if (Val <= IsoLevel)
					{
						// Blue (-) → Green (IsoValue)
						float Alpha = FMath::Clamp(FMath::Pow((Val - DCG_CHUNK_DENSITY_MIN) / (IsoLevel - DCG_CHUNK_DENSITY_MIN), 0.3), 0.f,
						                           1.f);
						Col = FLinearColor::LerpUsingHSV(FLinearColor::Blue, FLinearColor::Green, Alpha);
					}
					else
					{
						// Green (IsoValue) → Red (+)
						float Alpha = FMath::Clamp(FMath::Pow((Val - IsoLevel) / (DCG_CHUNK_DENSITY_MAX - IsoLevel), 0.3), 0.f, 1.f);
						Col = FLinearColor::LerpUsingHSV(FLinearColor::Green, FLinearColor::Red, Alpha);
					}

					const float PointSize = 8.f;
					DrawDebugPoint(
						World,
						Origin + FVector(Offset),
						PointSize * StrideSqrt,
						Col.ToFColor(true)
					);
				}
			}
		}
	}
}

void UChunkManager::DrawDebugGradients(UWorld* World, int Stride)
{
	if (!World) return;

	for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
	{
		const FIntVector& ChunkCoord = Pair.Key;

		if (ATerrainChunk* Chunk = Pair.Value)
		{
			const FVector Origin = FVector(ChunkCoord) * DCG_CHUNK_SIZE * VoxelSize;
			TSharedPtr<FChunkData> Data = nullptr;
			{
				FScopeLock Lock(&ChunkDataMapLock);
				Data = ChunkDataMap[ChunkCoord];
			}
			if (Data == nullptr)
			{
				continue;
			}
			auto Densities = Data->DensityMap[0];

			FRWScopeLock Lock(Data->DensityLock, SLT_ReadOnly);
			for (auto DensityPair : Densities)
			{
				FIntVector LocalCoord = DensityPair.Key;
				if (LocalCoord.X % Stride == 0 && LocalCoord.Y % Stride == 0 && LocalCoord.Z % Stride == 0)
				{
					FIntVector Offset = LocalCoord * VoxelSize;
					FVector Start = Origin + FVector(Offset);
					float Length = VoxelSize * Stride / 4.f;
					auto Gradient = Densities.GetGradient(LocalCoord);
					FVector End = Start + Length * FVector(Gradient);

					// HSV 색상 매핑: 방향(Gradient)의 각도 → 색상(Hue)
					// 2D라면 atan2(Gradient.Y, Gradient.X), 3D라면 atan2(Gradient.Y, Gradient.X)나, Yaw 사용
					float Yaw = Gradient.Rotation().Yaw; // -180~180
					float Hue = FMath::Fmod(Yaw + 360.0f, 360.0f); // 0~360 변환

					FLinearColor HSVColor = FLinearColor::MakeFromHSV8((uint8)(Hue / 360.0f * 255.0f), 255, 255);
					FColor LineColor = HSVColor.ToFColor(true);

					DrawDebugDirectionalArrow(
						World,
						Start,
						End,
						5.f * Stride,
						LineColor
					);
				}
			}
		}
	}
}

void UChunkManager::UpdateReferenceCoord(const FChunkVector& NewReferenceCoord)
{
	LastReferenceCoord = ReferenceCoord;
	ReferenceCoord = NewReferenceCoord;
}

void UChunkManager::GetChunksToLoad(TArray<FChunkVector>& ChunkCoords) const
{
	TArray<FChunkVector> ActiveChunkCoordArray;
	ActiveChunks.GetKeys(ActiveChunkCoordArray);
	
	TArray<FChunkVector> ChunksInRange;
	int BoxSize = RenderDistance * 2 + 1;
	ChunksInRange.SetNum(BoxSize * BoxSize * BoxSize);
	FChunkVector BoxMin = ReferenceCoord - FChunkVector(RenderDistance);
	FChunkVector BoxMax = ReferenceCoord + FChunkVector(RenderDistance);

	for (int x = BoxMin.X; x <= BoxMax.X; ++x)
	{
		for	(int y = BoxMin.Y; y <= BoxMax.Y; ++y)
		{
			for (int z = BoxMin.Z; z <= BoxMax.Z; ++z)
			{
				FChunkVector Coord(x,y,z);
				const int32 Dist = FMath::Max3(FMath::Abs(Coord.X - ReferenceCoord.X),
											   FMath::Abs(Coord.Y - ReferenceCoord.Y),
											   FMath::Abs(Coord.Z - ReferenceCoord.Z));
				if (Dist <= RenderDistance && !ActiveChunks.Contains(Coord))
				{
					ChunkCoords.Emplace(Coord);
				}
			}	
		}
	}
}

void UChunkManager::GetChunksToUnload(TArray<FChunkVector>& ChunkCoords) const
{
	TArray<FChunkVector> ActiveChunkCoordArray;
	ActiveChunks.GetKeys(ActiveChunkCoordArray);
	for (const FChunkVector& Coord : ActiveChunkCoordArray)
	{
		const int32 Dist = FMath::Max3(FMath::Abs(Coord.X - ReferenceCoord.X),
									   FMath::Abs(Coord.Y - ReferenceCoord.Y),
									   FMath::Abs(Coord.Z - ReferenceCoord.Z));
		if (Dist > RenderDistance)
		{
			ChunkCoords.Emplace(Coord);
		}
	}
}
