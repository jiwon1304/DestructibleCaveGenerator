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
	ChunkScheduler->SetTerrainManger(OwnerManager);
	// 멤버 초기화
	ChunkPool = NewObject<UChunkPool>(this);
	if (ChunkPool)
	{
		ChunkPool->Initialize(InitialPoolSize, INT_MAX, 2, ATerrainChunk::StaticClass());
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

ATerrainChunk* UChunkManager::LoadChunk(const FIntVector& ChunkCoord, const UNoiseGenerator* NoiseGenerator)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("LoadChunk")
    if (!ChunkPool) return nullptr;
    
    // 이미 활성 청크가 있다면 반환
    if (ActiveChunks.Contains(ChunkCoord))
        return ActiveChunks[ChunkCoord];

	if (ATerrainChunk* ChunkActor = ChunkPool->RentChunk())
	{
		return ChunkActor;
	}

	// 풀에 여유가 없으면 PendingChunks에 추가
	// PendingChunks.Enqueue(ChunkCoord);
	UE_LOG(LogChunk, Warning, TEXT("Pool is empty."))
	return nullptr;
}

//일단 FillChunk를 병렬로 해야 하기에 LoadAndUnload에서 진행
void UChunkManager::FillChunk(const FIntVector& ChunkCoord, ATerrainChunk* ChunkActor, const UNoiseGenerator* NoiseGenerator)
{
	/*TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::FillChunk)
	// 청크 위치 설정 (월드 좌표 변환)
	FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
	ChunkActor->SetActorLocation(WorldLocation);
	ChunkActor->ChunkCoordinate = ChunkCoord;
	ChunkActor->SetActorScale3D(FVector(VoxelSize));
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
	ChunkActor->SetActive(true);*/
}



void UChunkManager::UnloadChunk(const FIntVector& ChunkCoord)
{
	// 액터 비활성화 및 풀 반환
	if (ATerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord))
	{
		if (ATerrainChunk* Chunk = *ChunkPtr)
		{
			Chunk->SetActive(false);
			if (ChunkPool) ChunkPool->ReturnChunk(Chunk);
		}
		ActiveChunks.Remove(ChunkCoord);
	}
	/*ATerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord);
	if (!ChunkPtr || !ChunkPool) return;

	if (ATerrainChunk* Chunk = *ChunkPtr)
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
	//         if (ATerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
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

TArray<ATerrainChunk*> UChunkManager::GetChunksInRadius(const FVector& Center, float Radius)
{
	TArray<ATerrainChunk*> Result;
	FSphere Sphere(Center, Radius);

	// Octree 사용 시 Octree로 조회
	// if (ChunkOctree) { ChunkOctree->Query(Center, Radius, Result); return Result; }

	// Octree 미사용 시 순회

	ActiveChunks.ForEach([&](const FIntVector& Key, ATerrainChunk* Chunk)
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

TArray<ATerrainChunk*> UChunkManager::GetChunksInBox(const FBox& Box)
{
	PROFILE_BEGIN("GetChunksInBox")
	TArray<ATerrainChunk*> Result;

	ActiveChunks.ForEach([&](const FIntVector& Key, ATerrainChunk* Chunk)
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

	
	TArray<ATerrainChunk*> ChunksToGenerateMesh;
	TArray<ATerrainChunk*> ChunksToUpdateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh);
	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);
	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
	{
		if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
		{
			Chunk->PrepareMesh(0, ChunkData);
			Chunk->UploadMesh();
			//Chunk->GenerateMesh();
			//Chunk->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
		}
	}
}

void UChunkManager::UpdateChunksBlockingParallel(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation);

	
	TArray<ATerrainChunk*> ChunksToGenerateMesh;
	TArray<ATerrainChunk*> ChunksToUpdateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh);
	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);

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
            if (ATerrainChunk* Chunk = ChunksToGenerateMesh[ChunkIdx])
            {
                if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
                {
                    Chunk->PrepareMesh(0, ChunkData);
                }
            }
        }
    });


	PROFILE_BEGIN("Parallel-GenMesh")
	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
	{
		PROFILE_SCOPE_TIME("Genmesh-SingleTime")
		Chunk->UploadMesh();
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
	TArray<UE::Tasks::TTask<ATerrainChunk*>> CompletedTasks;

	PROFILE_BEGIN("UpdateChunksTask-GetResult")
	// 분리된 처리 루프: IsCompleted 된 것만 추출
	while (!PrepareMeshTasks.IsEmpty())
	{
		UE::Tasks::TTask<ATerrainChunk*> TaskDone;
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
	for (UE::Tasks::TTask<ATerrainChunk*>& Task : CompletedTasks)
	{
		if (ATerrainChunk* ChunkDone = Task.GetResult())
		{
			ChunkDone->UploadMesh();
			//ChunkDone->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
		}
	}
	PROFILE_END("UpdateChunksTask-GenerateMesh")

	PROFILE_BEGIN("UpdateChunksTask-GetRequiredChunks")
	// 1. 기준 좌표
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, true);

	
	TArray<ATerrainChunk*> ChunksToGenerateMesh;
	TArray<ATerrainChunk*> ChunksToUpdateMesh;
	LoadAndUnloadChunks(RequiredChunks, NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh);
	ChunksToGenerateMesh.Append(ChunksToUpdateMesh);

	const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
	/*if (NumChunksToGenerateMesh == 0)
	{
	    PROFILE_END("UpdateChunksTask")
	    return;
	}*/

	// TTask 기반 비동기 메시 준비
	TArray<TUniquePtr<UE::Tasks::TTask<void>>> Tasks;
	Tasks.Reserve(NumChunksToGenerateMesh);

    for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
    {
        // Chunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
        UE::Tasks::TTask<ATerrainChunk*> Task =
            UE::Tasks::Launch(UE_SOURCE_LOCATION,
                [this, Chunk]
                {
                    if (FChunkData* ChunkData = GetChunkData(Chunk->ChunkCoordinate))
                    {
                        Chunk->PrepareMesh(0, ChunkData);
                        return Chunk;
                    }
                    return static_cast<ATerrainChunk*>(nullptr);
                });
        PrepareMeshTasks.Enqueue(MoveTemp(Task));
    }
    PROFILE_END("UpdateChunksTask-GetRequiredChunks")
    PROFILE_END("UpdateChunksTask")
}

void UChunkManager::UpdateChunksScheduled(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
	TArray<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, true);

	TArray<ATerrainChunk*> ChunksToGenerateMesh;
	TArray<ATerrainChunk*> ChunksToUpdateMesh;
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
struct FChunkFillResult
{
	ATerrainChunk* ChunkActor = nullptr; // 데이터가 적용될 액터
	FChunkData* GeneratedData = nullptr; // 생성된 노이즈 데이터
	FIntVector ChunkCoord;               // 청크 좌표

	// 기본 생성자 (TArray 초기화를 위해 필요)
	FChunkFillResult() = default;

	FChunkFillResult(ATerrainChunk* InActor, FChunkData* InData, const FIntVector& InCoord)
		: ChunkActor(InActor), GeneratedData(InData), ChunkCoord(InCoord) {}
};


void UChunkManager::LoadAndUnloadChunks(const TArray<FIntVector>& ChunksToLoad, const UNoiseGenerator* Generator,
                                        TArray<ATerrainChunk*>& ChunksToGenerateMesh,
                                        TArray<ATerrainChunk*>& ChunksToUpdateMesh)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks)

	// 1. 필요 없는 청크 언로드 (기존과 동일)
	TArray<FIntVector> ActiveChunkCoords;
	ActiveChunks.GetKeys(ActiveChunkCoords);
	for (const FIntVector& Coord : ActiveChunkCoords)
	{
		if (!ChunksToLoad.Contains(Coord))
		{
			UnloadChunk(Coord);
		}
	}

	// 2. 생성/업데이트가 필요한 청크 식별 (기존과 동일)
	// ChunksToFill에는 새로 생성된, 아직 데이터가 없는 액터들이 들어갑니다.
	TArray<TPair<const FIntVector, ATerrainChunk*>> ChunksToFill;
	ChunksToFill.Reserve(ChunksToLoad.Num());

	for (const FIntVector& Coord : ChunksToLoad)
	{
		if (!ActiveChunks.Contains(Coord))
		{
			// LoadChunk는 액터를 스폰하므로 반드시 게임 스레드에서 실행되어야 합니다.
			if (ATerrainChunk* NewChunk = LoadChunk(Coord, Generator))
			{
				ChunksToFill.Add({Coord, NewChunk});
			}
		}
		else
		{
			ATerrainChunk* Chunk = ActiveChunks[Coord];
			if (Chunk->bNeedsRebuild && !Chunk->bIsPreparing)
			{
				ChunksToUpdateMesh.Add(Chunk);
			}
		}
	}

    // --- 병렬 처리 시작 ---
	if (ChunksToFill.Num() > 0)
	{
		
		// 병렬 작업의 결과를 저장할 배열
		TArray<FChunkFillResult> GenerationResults;
		GenerationResults.SetNum(ChunksToFill.Num());
		{
			// 3. (병렬) 각 청크의 FChunkData를 병렬로 생성
			TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks::FillChunkData_Parallel)

		
			ParallelFor(ChunksToFill.Num(), [&](int32 Index)
			//for (int32 Index = 0; Index < ChunksToFill.Num(); Index++)
			{
				TRACE_CPUPROFILER_EVENT_SCOPE(ParallelTasks)
				//PROFILE_SCOPE_TIME("ParallelFor");
				// 이 람다는 여러 워커 스레드에서 동시에 실행됩니다.
				// 절대로 UObject/AActor를 직접 조작해서는 안 됩니다.
			
				const TPair<const FIntVector, ATerrainChunk*>& Pair = ChunksToFill[Index];
				const FIntVector& Coord = Pair.Key;
				ATerrainChunk* ChunkActor = Pair.Value;

				// 이전에 이미 데이터가 생성되었는지 확인 (안전장치)
				// ChunkDataMap 접근은 스레드에 안전하지 않으므로, 이 로직은 병렬 루프 밖으로 빼거나
				// ChunkDataMap이 스레드 안전한 래퍼(e.g. FScopeLock 사용)를 제공해야 합니다.
				// 여기서는 새로 생성된 청크는 데이터가 없다고 가정합니다.
			
				// 스레드-세이프한 작업: 노이즈 데이터 생성
				FChunkData* NewChunkData = new FChunkData();
				Generator->FillChunkData(NewChunkData, Coord); // 이 함수가 병렬로 실행되는 핵심입니다.

				// 결과 저장 (각 스레드는 고유한 Index에 쓰기 때문에 안전함)
				GenerationResults[Index] = FChunkFillResult(ChunkActor, NewChunkData, Coord);

				//UE_LOG(LogTemp, Display, TEXT("%d %d %s"), Index,ChunksToFill.Num(),*ChunkActor->GetName());
			});
		}
		// 4. (게임 스레드) 병렬 생성된 데이터를 기반으로 액터 최종 설정
		TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks::FinalizeChunks)
		
		// ParallelFor는 블로킹 함수이므로, 이 코드는 모든 병렬 작업이 완료된 후 실행됩니다.
		for (const FChunkFillResult& Result : GenerationResults)
		{
			// 이제 안전하게 게임 스레드에서 액터를 조작합니다.
			ATerrainChunk* ChunkActor = Result.ChunkActor;
			const FIntVector& ChunkCoord = Result.ChunkCoord;
			FChunkData* ChunkData = Result.GeneratedData;

			// 기존 FillChunk 함수의 액터 관련 로직을 여기에 넣습니다.
			FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
			ChunkActor->SetActorLocation(WorldLocation);
			ChunkActor->ChunkCoordinate = ChunkCoord;
			ChunkActor->SetActorScale3D(FVector(VoxelSize));

			// 생성된 데이터를 맵에 추가
			ChunkDataMap.GetData().Add(ChunkCoord, ChunkData);

			ChunkActor->InitializeChunk(ChunkCoord, &MarchingCubes, OwnerManager);
			ChunkActor->CurrentLOD = 0;
			
			ActiveChunks.Add(ChunkCoord, ChunkActor);
			ChunkActor->SetActive(true);

			// 최종적으로 메쉬를 생성할 청크 목록에 추가
			ChunksToGenerateMesh.Add(ChunkActor);
		}
	}
}
/*
void UChunkManager::LoadAndUnloadChunks(const TArray<FIntVector>& ChunksToLoad, const UNoiseGenerator* Generator,
                                        TArray<ATerrainChunk*>& ChunksToGenerateMesh,
                                        TArray<ATerrainChunk*>& ChunksToUpdateMesh)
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

	TArray<TPair<const FIntVector ,ATerrainChunk*>> ChunksToFill;
	ChunksToFill.Reserve(ChunksToLoad.Num());

	TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks::FillChunks)
	// 필요한데 없는 청크는 생성
	for (const FIntVector& Coord : ChunksToLoad)
	{
		if (!ActiveChunks.Contains(Coord))
		{
			if (ATerrainChunk* NewChunk = LoadChunk(Coord, Generator))
			{
				ChunksToFill.Add({Coord, NewChunk});
			}
		}
		else
		{
			ATerrainChunk* Chunk = ActiveChunks[Coord];
			if (Chunk->bNeedsRebuild && !Chunk->bIsPreparing)
			{
				ChunksToUpdateMesh.Add(Chunk); // 기존 청크도 포함
			}
		}
	}

	TArray<ATerrainChunk*> ChunksToGenerateMeshForThread;
	ChunksToGenerateMeshForThread.SetNum(ChunksToFill.Num());
	{
		//FScopeLock Lock(&ChunkDataMap.GetCriticalSection());
		//Actor로 다시 바꾸면서 아마 병렬 불가
		for (int Index = 0; Index < ChunksToGenerateMeshForThread.Num(); Index++)
		//ParallelFor(ChunksToFill.Num(), [&](int32 Index)
		{
			TPair<const FIntVector ,ATerrainChunk*>& Pair = ChunksToFill[Index];
			FIntVector Coord = Pair.Key;
			ATerrainChunk* Chunk = Pair.Value;
			FillChunk(Coord, Chunk, Generator);
			ChunksToGenerateMeshForThread[Index] = Chunk;
		}/*)#1#;
	}

	ChunksToGenerateMesh.Append(ChunksToGenerateMeshForThread);
}
*/

void UChunkManager::DrawDebugBounds(UWorld* World, FColor Color, float Duration, float Thickness)
{
	if (!World) return;

	for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks.GetData())
	{
		const FIntVector& ChunkCoord = Pair.Key;

        // 원하는 작업 수행
        if (ATerrainChunk* Chunk = Pair.Value)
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
/*UProceduralMeshComponent* UChunkManager::CreateOrGetMeshComponent(const FIntVector& ChunkCoord)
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
}*/
