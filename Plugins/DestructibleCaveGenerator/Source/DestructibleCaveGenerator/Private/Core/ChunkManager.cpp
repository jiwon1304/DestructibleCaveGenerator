// Copyright J2K2. All Rights Reserved.

#include "Core/ChunkManager.h"

#include <ThirdParty/ShaderConductor/ShaderConductor/External/DirectXShaderCompiler/include/dxc/DXIL/DxilConstants.h>

#include "ProfileTimerSubsystem.h"
#include "VisualizeTexture.h"
#include "Chunk/ChunkPool.h"
#include "Core/TerrainManager.h"
#include "Core/Scheduler/ChunkScheduler.h"

DEFINE_LOG_CATEGORY(LogChunk)

UChunkManager::UChunkManager()
{
}

void UChunkManager::Initialize(ATerrainManager* InManager)
{
	OwnerManager = InManager;
	//OwnerManager->GetRootComponent()->SetWorldScale3D(FVector(VoxelSize));
	ChunkScheduler = NewObject<UChunkScheduler>(this);
	ChunkScheduler->SetChunkManager(this);
	// 멤버 초기화
	ChunkPool = NewObject<UChunkPool>(this);
	if (ChunkPool)
	{
		ChunkPool->Initialize(InitialPoolSize, INT_MAX, 2, UTerrainChunk::StaticClass());
	}
	ChunkOctree = nullptr; // 필요시 Octree 구현 및 초기화
	// ChunkSize = 32 * ChunkSizeLevel;
}

void UChunkManager::ProcessChunks()
{
	ChunkPool->TickResize();
}

FChunkData* UChunkManager::GetChunkData(const FIntVector& ChunkCoord)
{
    if (FChunkData** Found = ChunkDataMap.Find(ChunkCoord))
    {
        return *Found; // 포인터 반환
    }
    return nullptr;
}

void UChunkManager::MarkAsRebuildNeeded(const FIntVector& ChunkCoord)
{
}

UTerrainChunk* UChunkManager::LoadChunk(const FIntVector& ChunkCoord, const UNoiseGenerator* NoiseGenerator)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("LoadChunk")
    if (!ChunkPool) return nullptr;
    
    // 이미 활성 청크가 있다면 반환
    if (ActiveChunks.Contains(ChunkCoord))
        return ActiveChunks[ChunkCoord];

	if (UTerrainChunk* ChunkActor = ChunkPool->RentChunk())
	{
		return ChunkActor;
	}

	// 풀에 여유가 없으면 PendingChunks에 추가
	// PendingChunks.Enqueue(ChunkCoord);
	UE_LOG(LogChunk, Warning, TEXT("Pool is empty."))
	return nullptr;
}

void UChunkManager::FillChunk(const FIntVector& ChunkCoord, UTerrainChunk* ChunkActor, const UNoiseGenerator* NoiseGenerator)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::FillChunk)
	// 청크 위치 설정 (월드 좌표 변환)
	FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
	//ChunkActor->SetActorLocation(WorldLocation);
	//ChunkActor->ChunkCoordinate = ChunkCoord;

	if (!ChunkDataMap.GetData().Contains(ChunkCoord))
	{
		FChunkData* ChunkData = new FChunkData();
		NoiseGenerator->FillChunkData(ChunkData, ChunkCoord);
		ChunkDataMap.GetData().Add(ChunkCoord, ChunkData);
	}

	ChunkActor->InitializeChunk(ChunkCoord, &MarchingCubes, OwnerManager);

	// LOD, 상태 등 초기화 (필요하다면)
	ChunkActor->CurrentLOD = 0;

	// 활성 목록에 추가
	ActiveChunks.Add(ChunkCoord, ChunkActor);

	// 액터 활성화
	ChunkActor->SetActive(true);
}

// void UChunkManager::ResolvePendingChunk(UNoiseGenerator* NoiseGenerator)
// {
//     if (!ChunkPool) return;
//
//     while (PendingChunks.IsEmpty())
//     {
//         if (FIntVector* PendingVector = PendingChunks.Peek())
//         {
//             if (UTerrainChunk* ChunkActor = ChunkPool->RentChunk())
//             {
//                 // 청크 위치 설정 (월드 좌표 변환)
//                 FIntVector ChunkCoord = *PendingVector;
//                 FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
//                 ChunkActor->SetActorLocation(WorldLocation);
//                 ChunkActor->ChunkCoordinate = ChunkCoord;
//
//                 UChunkData* ChunkData = nullptr;
//                 if (UChunkData** NewChunkDataPtr = ChunkDataMap.Find(ChunkCoord))
//                 {
//                     ChunkData = *NewChunkDataPtr;
//                 }
//                 else
//                 {
//                     ChunkData = NewObject<UChunkData>(ChunkActor);
//                     ChunkData->InitializeData(ChunkSize);
//                     NoiseGenerator->GenerateChunkData(ChunkData, ChunkCoord);
//                     ChunkDataMap.Add(ChunkCoord, ChunkData);
//                 }
//                 ChunkActor->InitializeChunk(ChunkCoord, ChunkData, MarchingCubes);
//                 
//                 // LOD, 상태 등 초기화 (필요하다면)
//                 ChunkActor->CurrentLOD = 0;
//                 ChunkActor->ChunkState = EChunkState::Modified; // 메시 재생성 필요
//                 
//                 // 활성 목록에 추가
//                 ActiveChunks.Add(ChunkCoord, ChunkActor);
//
//                 // 액터 활성화
//                 ChunkActor->SetActive(true);
//
//                 // Octree에 등록 (Octree 구현 시)
//                 // if (ChunkOctree) { ChunkOctree->Insert(NewChunk); }
//
//                 return ChunkActor;
//             }
//             else
//             {
//                 return;
//             }
//             
//         }
//     }
//
// }

void UChunkManager::UnloadChunk(const FIntVector& ChunkCoord)
{
	// 액터 비활성화 및 풀 반환
	if (UTerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord))
	{
		if (UTerrainChunk* Chunk = *ChunkPtr)
		{
			Chunk->SetActive(false);
			if (ChunkPool) ChunkPool->ReturnChunk(Chunk);
		}
		ActiveChunks.Remove(ChunkCoord);
	}

	// 메시 컴포넌트 제거
	if (UProceduralMeshComponent** MeshCompPtr = ProceduralMeshMap.Find(ChunkCoord))
	{
		UProceduralMeshComponent* MeshComp = *MeshCompPtr;
		if (MeshComp)
		{
			MeshComp->DestroyComponent();
		}
		ProceduralMeshMap.Remove(ChunkCoord);
	}
	/*UTerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord);
	if (!ChunkPtr || !ChunkPool) return;

	if (UTerrainChunk* Chunk = *ChunkPtr)
	{
		// Octree에서 제거 (Octree 구현 시)
		// if (ChunkOctree) { ChunkOctree->Remove(Chunk); }
		Chunk->SetActive(false);
		ChunkPool->ReturnChunk(Chunk);
		RemoveChunkSections(ChunkCoord);
	}
	ActiveChunks.Remove(ChunkCoord);*/
}

void UChunkManager::LoadInitialChunks(const FVector& InitialLocation, class UNoiseGenerator* NoiseGenerator)
{
	if (!bInitialChunkLoad) return;
	UpdateChunks(InitialLocation, NoiseGenerator);

	// // 1. 현재 기준 좌표
	// FIntVector CenterChunk = WorldToChunkCoord(InitialLocation);
	//
	// // 2. 필요 청크 집합 계산
	// const int32 ChunkLoadInterval = static_cast<int32>(InitialChunkLoadNum);
	// TSet<FIntVector> RequiredChunks;
	// for (int32 x = -ChunkLoadInterval; x <= ChunkLoadInterval; ++x)
	//     for (int32 y = -ChunkLoadInterval; y <= ChunkLoadInterval; ++y)
	//         for (int32 z = -ChunkLoadInterval; z <= ChunkLoadInterval; ++z)
	//         {
	//             FIntVector Coord = CenterChunk + FIntVector(x, y, z);
	//             RequiredChunks.Add(Coord);
	//         }
	//
	// // 4. 필요한데 없는 청크는 생성
	// for (const FIntVector& Coord : RequiredChunks)
	// {
	//     if (!ActiveChunks.Contains(Coord))
	//     {
	//         if (UTerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
	//         {
	//             NewChunk->PrepareMesh(0);
	//             NewChunk->GenerateMesh();
	//             NewChunk->ChunkState = EChunkState::Loaded;
	//             NewChunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
	//         }
	//         else
	//         {
	//             UE_LOG(LogChunk, Warning, TEXT("Chunk creation failed at initial loading. : Pool size is smaller than # initial chunks."))
	//         }
	//     }
	// }
}

void UChunkManager::UpdateChunkStreaming(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	if (!bUpdateStreaming)
	{
		return;
	}

	UpdateChunks(ReferenceLocation, NoiseGenerator);
}

FIntVector UChunkManager::WorldToChunkCoord(const FVector& WorldLocation) const
{
    // 월드 좌표 → 청크 좌표 변환 (음수 좌표도 정렬되도록)
    return FIntVector(
        FMath::FloorToInt(WorldLocation.X / (CHUNK_SIZE * VoxelSize)),
        FMath::FloorToInt(WorldLocation.Y / (CHUNK_SIZE * VoxelSize)),
        FMath::FloorToInt(WorldLocation.Z / (CHUNK_SIZE * VoxelSize))
    );
}

FVector UChunkManager::ChunkToWorldLocation(const FIntVector& ChunkCoord) const
{
    // 청크 좌표 → 월드 좌표 변환 (청크의 시작점 위치)
    return FVector(
        ChunkCoord.X * CHUNK_SIZE * VoxelSize,
        ChunkCoord.Y * CHUNK_SIZE * VoxelSize,
        ChunkCoord.Z * CHUNK_SIZE * VoxelSize
    );
}

TArray<UTerrainChunk*> UChunkManager::GetChunksInRadius(const FVector& Center, float Radius)
{
	TArray<UTerrainChunk*> Result;
	FSphere Sphere(Center, Radius);

	// Octree 사용 시 Octree로 조회
	// if (ChunkOctree) { ChunkOctree->Query(Center, Radius, Result); return Result; }

	// Octree 미사용 시 순회

	ActiveChunks.ForEach([&](const FIntVector& Key, UTerrainChunk* Chunk)
	{
		if (!Chunk) return;

		FVector Origin = ChunkToWorldLocation(Chunk->ChunkCoordinate);
		FVector Extent = FVector(CHUNK_SIZE * VoxelSize);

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
	});
	return Result;
}

TArray<UTerrainChunk*> UChunkManager::GetChunksInBox(const FBox& Box)
{
	PROFILE_BEGIN("GetChunksInBox")
	TArray<UTerrainChunk*> Result;

	ActiveChunks.ForEach([&](const FIntVector& Key, UTerrainChunk* Chunk)
	{
		if (!Chunk) return;

		//Chunk->GetActorBounds(false, Origin, Extent);
		FVector Origin =ChunkToWorldLocation(Chunk->ChunkCoordinate);
		FVector Extent =FVector(CHUNK_SIZE*VoxelSize);
		FBox ChunkBox(Origin - Extent, Origin + Extent);

		// 두 AABB가 겹치는지 검사
		if (Box.Intersect(ChunkBox))
		{
			Result.Add(Chunk);
		}
	});
	PROFILE_END("GetChunksInBox")
	return Result;
}

void UChunkManager::UpdateChunks(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	PROFILE_BEGIN("UpdateChunks")
	switch (ChunkLoadMode)
	{
	case EChunkLoadMode::BlockingSerial:
		UpdateChunksBlockingSerial(ReferenceLocation, NoiseGenerator);
		break;

	case EChunkLoadMode::BlockingParallel:
		UpdateChunksBlockingParallel(ReferenceLocation, NoiseGenerator);
		break;

	case EChunkLoadMode::Task:
		UpdateChunksTask(ReferenceLocation, NoiseGenerator);
		break;
	case EChunkLoadMode::ScheduledTask:
		UpdateChunksScheduled(ReferenceLocation, NoiseGenerator);
		break;
	// case EChunkLoadMode::Runnable:
	//     UpdateChunksBlockingRunnable(ReferenceLocation, NoiseGenerator);
	//     break;
	//
	// case EChunkLoadMode::GPUBlocking:
	//     UpdateChunksBlockingGPUBlocking(ReferenceLocation, NoiseGenerator);
	//     break;
	//
	// case EChunkLoadMode::GPUTask:
	//     UpdateChunksBlockingGPUTask(ReferenceLocation, NoiseGenerator);
	//     break;
	//
	// case EChunkLoadMode::GPURunnable:
	//     UpdateChunksBlockingGPURunnable(ReferenceLocation, NoiseGenerator);
	//     break;

	default:
		UE_LOG(LogTemp, Error, TEXT("Invalid EChunkLoadMode specified."));
		break;
	}
	PROFILE_END("UpdateChunks")
}

void UChunkManager::UpdateChunksBlockingSerial(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation);

	TArray<UTerrainChunk*> ChunksToPrepareMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToPrepareMesh);

	for (UTerrainChunk* Chunk : ChunksToPrepareMesh)
	{
		if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
		{
			Chunk->PrepareMesh(0, ChunkData);
			UploadMesh(Chunk);
			//Chunk->GenerateMesh();
			//Chunk->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
		}
	}
}

void UChunkManager::UpdateChunksBlockingParallel(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation);

	TArray<UTerrainChunk*> ChunksToGenerateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh);

	const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
	if (NumChunksToGenerateMesh == 0)
	{
		return;
	}

	// NumThreads == 0 일 경우 청크 당 쓰레드 한 개 할당
	const uint32 NumFetchThreads = NumThreads != 0 ? NumThreads : NumChunksToGenerateMesh;
	const uint32 NumChunksPerThread = NumThreads != 0 ? NumChunksToGenerateMesh / NumFetchThreads + 1 : 1;
	ParallelFor(NumFetchThreads, [&](const int ThreadIdx)
	{
		uint32 StartChunkIdx = ThreadIdx * NumChunksPerThread;
		uint32 EndChunkIdx = FMath::Min(StartChunkIdx + NumChunksPerThread, NumChunksToGenerateMesh);

        for (uint32 ChunkIdx = StartChunkIdx; ChunkIdx < EndChunkIdx; ++ChunkIdx)
        {
            if (UTerrainChunk* Chunk = ChunksToGenerateMesh[ChunkIdx])
            {
                if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
                {
                    Chunk->PrepareMesh(0, ChunkData);
                }
            }
        }
    });


	PROFILE_BEGIN("Parallel-GenMesh")
	for (UTerrainChunk* Chunk : ChunksToGenerateMesh)
	{
		PROFILE_SCOPE_TIME("Genmesh-SingleTime")
		UploadMesh(Chunk);
		//Chunk->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
	}
	PROFILE_END("Parallel-GenMesh")
}

void UChunkManager::UpdateChunksTask(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	PROFILE_BEGIN("UpdateChunksTask")
	// 완료된 Task 처리
	// 0. 완료된 Task 처리
	uint32 NumTaskDone = 0;
	TArray<UE::Tasks::TTask<UTerrainChunk*>> CompletedTasks;

	PROFILE_BEGIN("UpdateChunksTask-GetResult")
	// 분리된 처리 루프: IsCompleted 된 것만 추출
	while (!PrepareMeshTasks.IsEmpty())
	{
		UE::Tasks::TTask<UTerrainChunk*> TaskDone;
		if (!PrepareMeshTasks.Peek(TaskDone))
			break;

		if (!TaskDone.IsCompleted())
			break;

		PrepareMeshTasks.Pop();
		CompletedTasks.Add(MoveTemp(TaskDone));
		if (NumMeshGeneratePerTick > 0 && ++NumTaskDone >= NumMeshGeneratePerTick)
			break;
	}

	PROFILE_END("UpdateChunksTask-GetResult")
	PROFILE_BEGIN("UpdateChunksTask-GenerateMesh")
	// 안전하게 GetResult (확실히 Completed된 상태)
	for (UE::Tasks::TTask<UTerrainChunk*>& Task : CompletedTasks)
	{
		if (UTerrainChunk* ChunkDone = Task.GetResult())
		{
			UploadMesh(ChunkDone);
			//ChunkDone->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
		}
	}
	PROFILE_END("UpdateChunksTask-GenerateMesh")

	PROFILE_BEGIN("UpdateChunksTask-GetRequiredChunks")
	// 1. 기준 좌표
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, true);

	TArray<UTerrainChunk*> ChunksToGenerateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh);

	const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
	/*if (NumChunksToGenerateMesh == 0)
	{
	    PROFILE_END("UpdateChunksTask")
	    return;
	}*/

	// TTask 기반 비동기 메시 준비
	TArray<TUniquePtr<UE::Tasks::TTask<void>>> Tasks;
	Tasks.Reserve(NumChunksToGenerateMesh);

    for (UTerrainChunk* Chunk : ChunksToGenerateMesh)
    {
        // Chunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
        UE::Tasks::TTask<UTerrainChunk*> Task =
            UE::Tasks::Launch(UE_SOURCE_LOCATION,
                [this, Chunk]
                {
                    if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
                    {
                        Chunk->PrepareMesh(0, ChunkData);
                        return Chunk;
                    }
                    return static_cast<UTerrainChunk*>(nullptr);
                });
        PrepareMeshTasks.Enqueue(MoveTemp(Task));
    }
    PROFILE_END("UpdateChunksTask-GetRequiredChunks")
    PROFILE_END("UpdateChunksTask")
}

void UChunkManager::UpdateChunksScheduled(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, true);

	TArray<UTerrainChunk*> ChunksToGenerateMesh;
	TArray<UTerrainChunk*> ChunksToUpdateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh);
	ChunkScheduler->PrepareNewChunks(ChunksToGenerateMesh, ReferenceLocation);
	ChunkScheduler->PrepareExistingChunks(ChunksToUpdateMesh, ReferenceLocation);
	ChunkScheduler->ProcessGenQueue();
}

TArray<FIntVector> UChunkManager::GetRequiredChunks(const FVector& ReferenceLocation, bool SortByDistance) const
{
	// 1. 현재 기준 좌표
	FIntVector CenterChunk = WorldToChunkCoord(ReferenceLocation);

	if (!SortByDistance)
	{
		// 2. 필요 청크 집합 계산
		TArray<FIntVector> RequiredChunks;

		for (int32 x = -RenderDistance; x <= RenderDistance; ++x)
			for (int32 y = -RenderDistance; y <= RenderDistance; ++y)
				for (int32 z = -RenderDistance; z <= RenderDistance; ++z)
				{
					FIntVector Coord = CenterChunk + FIntVector(x, y, z);
					RequiredChunks.Add(Coord);
				}

		return RequiredChunks;
	}
	else
	{
		// 2. 필요 청크 집합 계산
		TArray<FIntVector> ChunkCoords;

		for (int32 x = -RenderDistance; x <= RenderDistance; ++x)
			for (int32 y = -RenderDistance; y <= RenderDistance; ++y)
				for (int32 z = -RenderDistance; z <= RenderDistance; ++z)
				{
					FIntVector Coord = FIntVector(x, y, z);
					ChunkCoords.Add(Coord);
				}

		// 중앙(0,0,0)에서 가까운 순으로 정렬
		ChunkCoords.Sort([](const FIntVector& A, const FIntVector& B)
		{
			return A.X * A.X + A.Y * A.Y + A.Z * A.Z < B.X * B.X + B.Y * B.Y + B.Z * B.Z;
		});

		TArray<FIntVector> RequiredChunks;
		for (const FIntVector& Offset : ChunkCoords)
		{
			FIntVector Coord = CenterChunk + Offset;
			RequiredChunks.Add(Coord);
		}

		return RequiredChunks;
	}
}

void UChunkManager::LoadAndUnloadChunks(const TArray<FIntVector>& ChunksToLoad, const UNoiseGenerator* Generator,
                                        TArray<UTerrainChunk*>& ChunksToPrepareMesh)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks)
	//이미 존재하는 청크 중 필요 없는 것 제거
	TArray<FIntVector> ActiveChunkCoords;
	ActiveChunks.GetKeys(ActiveChunkCoords);
	for (const FIntVector& Coord : ActiveChunkCoords)
	{
		if (!ChunksToLoad.Contains(Coord))
		{
			UnloadChunk(Coord);
		}
	}

	ChunksToPrepareMesh.Reserve(ChunksToLoad.Num());

	TArray<TPair<const FIntVector ,UTerrainChunk*>> ChunksToFill;
	ChunksToFill.Reserve(ChunksToLoad.Num());
	
	// 필요한데 없는 청크는 생성
	for (const FIntVector& Coord : ChunksToLoad)
	{
		if (!ActiveChunks.Contains(Coord))
		{
			if (UTerrainChunk* NewChunk = LoadChunk(Coord, Generator))
			{
				ChunksToFill.Add({Coord, NewChunk});
			}
		}
		else
		{
			UTerrainChunk* Chunk = ActiveChunks[Coord];
			if (Chunk->bNeedsRebuild && !Chunk->bIsPreparing)
			{
				ChunksToPrepareMesh.Add(Chunk); // 기존 청크도 포함
			}
		}
	}

	TArray<UTerrainChunk*> ChunksToPrepareMeshForThread;
	ChunksToPrepareMeshForThread.SetNum(ChunksToFill.Num());
	
	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks::FillChunks)
	{
		FScopeLock Lock(&ChunkDataMap.GetCriticalSection());
		
		ParallelFor(ChunksToFill.Num(), [&](int32 Index)
		{
			TPair<const FIntVector ,UTerrainChunk*>& Pair = ChunksToFill[Index];
			FIntVector Coord = Pair.Key;
			UTerrainChunk* Chunk = Pair.Value;
			FillChunk(Coord, Chunk, Generator);
			ChunksToPrepareMeshForThread[Index] = Chunk;
		});
	}

	ChunksToPrepareMesh.Append(ChunksToPrepareMesh);
}

void UChunkManager::LoadAndUnloadChunks(const TArray<FIntVector>& ChunksToLoad, const UNoiseGenerator* Generator,
                                        TArray<UTerrainChunk*>& ChunksToGenerateMesh,
                                        TArray<UTerrainChunk*>& ChunksToUpdateMesh)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks)
	//이미 존재하는 청크 중 필요 없는 것 제거
	TArray<FIntVector> ActiveChunkCoords;
	ActiveChunks.GetKeys(ActiveChunkCoords);
	for (const FIntVector& Coord : ActiveChunkCoords)
	{
		if (!ChunksToLoad.Contains(Coord))
		{
			UnloadChunk(Coord);
		}
	}

	//ChunksToPrepareMesh.Reserve(ChunksToLoad.Num());

	TArray<TPair<const FIntVector ,UTerrainChunk*>> ChunksToFill;
	ChunksToFill.Reserve(ChunksToLoad.Num());

	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks::FillChunks)
	// 필요한데 없는 청크는 생성
	for (const FIntVector& Coord : ChunksToLoad)
	{
		if (!ActiveChunks.Contains(Coord))
		{
			if (UTerrainChunk* NewChunk = LoadChunk(Coord, Generator))
			{
				ChunksToFill.Add({Coord, NewChunk});
			}
		}
		else
		{
			UTerrainChunk* Chunk = ActiveChunks[Coord];
			if (Chunk->bNeedsRebuild && !Chunk->bIsPreparing)
			{
				ChunksToUpdateMesh.Add(Chunk); // 기존 청크도 포함
			}
		}
	}

	TArray<UTerrainChunk*> ChunksToGenerateMeshForThread;
	ChunksToGenerateMeshForThread.SetNum(ChunksToFill.Num());
	{
		FScopeLock Lock(&ChunkDataMap.GetCriticalSection());

		ParallelFor(ChunksToFill.Num(), [&](int32 Index)
		{
			TPair<const FIntVector ,UTerrainChunk*>& Pair = ChunksToFill[Index];
			FIntVector Coord = Pair.Key;
			UTerrainChunk* Chunk = Pair.Value;
			FillChunk(Coord, Chunk, Generator);
			ChunksToGenerateMeshForThread[Index] = Chunk;
		});
	}

	ChunksToGenerateMesh.Append(ChunksToGenerateMeshForThread);
}

void UChunkManager::DrawDebugBounds(UWorld* World, FColor Color, float Duration, float Thickness)
{
	if (!World) return;

	for (const TPair<FIntVector, UTerrainChunk*>& Pair : ActiveChunks.GetData())
	{
		const FIntVector& ChunkCoord = Pair.Key;

        // 원하는 작업 수행
        if (UTerrainChunk* Chunk = Pair.Value)
        {
            const FVector Origin = FVector(ChunkCoord) * CHUNK_SIZE * VoxelSize;
            const FVector BoxExtent = FVector(CHUNK_SIZE * VoxelSize * 0.5f);

			DrawDebugBox(
				World,
				Origin + BoxExtent, // 중심 위치
				BoxExtent, // 반지름
				Color,
				false, // 지속적으로 그리지 않음
				Duration,
				0,
				Thickness
			);
		}
	}
}
UProceduralMeshComponent* UChunkManager::CreateOrGetMeshComponent(const FIntVector& ChunkCoord)
{
	if (UProceduralMeshComponent** Found = ProceduralMeshMap.Find(ChunkCoord))
	{
		return *Found;
	}

	UProceduralMeshComponent* NewMesh = NewObject<UProceduralMeshComponent>(OwnerManager);
	NewMesh->RegisterComponent();
	NewMesh->AttachToComponent(OwnerManager->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	NewMesh->SetRelativeLocation(ChunkToWorldLocation(ChunkCoord));
	NewMesh->SetWorldScale3D(FVector(VoxelSize));

	// 최적화 옵션 (선택)
	NewMesh->SetCastShadow(false);

	// 최적화 옵션
	NewMesh->bUseComplexAsSimpleCollision = true;
	NewMesh->bUseAsyncCooking = true;
	NewMesh->SetMobility(EComponentMobility::Static);
	ProceduralMeshMap.Add(ChunkCoord, NewMesh);
	return NewMesh;
}
void UChunkManager::UploadMesh(UTerrainChunk* Chunk)
{
	if (!Chunk) return;

	// 메시 컴포넌트를 청크 단위로 보관
	UProceduralMeshComponent* MeshComp = CreateOrGetMeshComponent(Chunk->ChunkCoordinate);
	if (!MeshComp) return;

	const FMultiMeshData* MultiMeshDataPtr = Chunk->GetCurrentLODMeshData();
	if (!MultiMeshDataPtr) return;

	FScopeLock Lock(&Chunk->MeshDataLock);

	int SubMesh = 0;
	for (const auto& Pair : MultiMeshDataPtr->MaterialMeshMap)
	{
		uint8 MaterialType = Pair.Key;
		const FMeshData& MeshData = Pair.Value;

		if (MeshData.Vertices.IsEmpty() || MeshData.Triangles.IsEmpty())
			continue;

		int32 SectionIndex = SubMesh++;
		MeshComp->CreateMeshSection_LinearColor(
			SectionIndex,
			MeshData.Vertices,
			MeshData.Triangles,
			MeshData.Normals,
			MeshData.UVs,
			MeshData.Colors,
			MeshData.Tangents,
			true
		);

		if (UMaterialInterface* Material = OwnerManager->GetMaterial(MaterialType))
		{
			MeshComp->SetMaterial(SectionIndex, Material);
		}
	}
}

void UChunkManager::ClearMesh(const FIntVector& ChunkCoord)
{
	if (UProceduralMeshComponent** MeshCompPtr = ProceduralMeshMap.Find(ChunkCoord))
	{
		if (UProceduralMeshComponent* MeshComp = *MeshCompPtr)
		{
			MeshComp->DestroyComponent();
		}
		ProceduralMeshMap.Remove(ChunkCoord);
	}
}
