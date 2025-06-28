// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ChunkManager.h"

#include "ProfileTimerSubsystem.h"
#include "Chunk/ChunkPool.h"

DEFINE_LOG_CATEGORY(LogChunk)

UChunkManager::UChunkManager()
{
}

void UChunkManager::Initialize()
{
    // 멤버 초기화
    ChunkPool = NewObject<UChunkPool>(this);
    MarchingCubes = NewObject<UMarchingCubes>(this);
    if (ChunkPool)
    {
        ChunkPool->InitializePool(InitialPoolSize, ATerrainChunk::StaticClass());
    }
    ChunkOctree = nullptr; // 필요시 Octree 구현 및 초기화

    // ChunkSize = 32 * ChunkSizeLevel;
}

ATerrainChunk* UChunkManager::CreateChunk(const FIntVector& ChunkCoord, UNoiseGenerator* NoiseGenerator)
{
    if (!ChunkPool) return nullptr;

    // 이미 활성 청크가 있다면 반환
    if (ActiveChunks.Contains(ChunkCoord))
        return ActiveChunks[ChunkCoord];

    if (ATerrainChunk* ChunkActor = ChunkPool->RentChunk())
    {
        // 청크 위치 설정 (월드 좌표 변환)
        FVector WorldLocation = ChunkToWorldLocation(ChunkCoord);
        ChunkActor->SetActorLocation(WorldLocation);
        //ChunkActor->ChunkCoordinate = ChunkCoord;

        UChunkData* ChunkData = nullptr;
        if (UChunkData** NewChunkDataPtr = ChunkDataMap.Find(ChunkCoord))
        {
            ChunkData = *NewChunkDataPtr;
        }
        else
        {
            ChunkData = NewObject<UChunkData>(ChunkActor);
            ChunkData->InitializeData(ChunkSize);
            NoiseGenerator->GenerateChunkData(ChunkData, ChunkCoord);
            ChunkDataMap.Add(ChunkCoord, ChunkData);
        }
        ChunkActor->InitializeChunk(ChunkCoord, ChunkData, MarchingCubes);
        
        // LOD, 상태 등 초기화 (필요하다면)
        ChunkActor->CurrentLOD = 0;
        ChunkActor->ChunkState = EChunkState::LoadingMesh; // 메시 재생성 필요
        
        // 활성 목록에 추가
        ActiveChunks.Add(ChunkCoord, ChunkActor);

        // 액터 활성화
        ChunkActor->SetActive(true);

        // Octree에 등록 (Octree 구현 시)
        // if (ChunkOctree) { ChunkOctree->Insert(NewChunk); }

        return ChunkActor;
    }

    // 풀에 여유가 없으면 PendingChunks에 추가
    // PendingChunks.Enqueue(ChunkCoord);
    UE_LOG(LogChunk, Warning, TEXT("Pool is empty."))
    return nullptr;
}

// void UChunkManager::ResolvePendingChunk(UNoiseGenerator* NoiseGenerator)
// {
//     if (!ChunkPool) return;
//
//     while (PendingChunks.IsEmpty())
//     {
//         if (FIntVector* PendingVector = PendingChunks.Peek())
//         {
//             if (ATerrainChunk* ChunkActor = ChunkPool->RentChunk())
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

void UChunkManager::DestroyChunk(const FIntVector& ChunkCoord)
{
    ATerrainChunk** ChunkPtr = ActiveChunks.Find(ChunkCoord);
    if (!ChunkPtr || !ChunkPool) return;

    if (ATerrainChunk* Chunk = *ChunkPtr)
    {
        // Octree에서 제거 (Octree 구현 시)
        // if (ChunkOctree) { ChunkOctree->Remove(Chunk); }
        Chunk->SetActive(false);
        ChunkPool->ReturnChunk(Chunk);
    }
    ActiveChunks.Remove(ChunkCoord);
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
        FMath::FloorToInt(WorldLocation.X / (ChunkSize * VoxelSize)),
        FMath::FloorToInt(WorldLocation.Y / (ChunkSize * VoxelSize)),
        FMath::FloorToInt(WorldLocation.Z / (ChunkSize * VoxelSize))
    );
}

FVector UChunkManager::ChunkToWorldLocation(const FIntVector& ChunkCoord) const
{
    // 청크 좌표 → 월드 좌표 변환 (청크의 시작점 위치)
    return FVector(
        ChunkCoord.X * ChunkSize * VoxelSize,
        ChunkCoord.Y * ChunkSize * VoxelSize,
        ChunkCoord.Z * ChunkSize * VoxelSize
    );
}

TArray<ATerrainChunk*> UChunkManager::GetChunksInRadius(const FVector& Center, float Radius)
{
    TArray<ATerrainChunk*> Result;
    FSphere Sphere(Center, Radius);

    // Octree 사용 시 Octree로 조회
    // if (ChunkOctree) { ChunkOctree->Query(Center, Radius, Result); return Result; }

    // Octree 미사용 시 순회
    for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
    {
        ATerrainChunk* Chunk = Pair.Value;
        if (!Chunk) continue;
        FVector Origin, Extent;
        Chunk->GetActorBounds(false, Origin, Extent);

        FBox ChunkBox(Origin - Extent, Origin + Extent);
        //일단 AABB끼리 검사. 나중에 Sphere-Box 비교 찾으면 바꾸면 될듯
        if (FBoxSphereBounds::SpheresIntersect(FBoxSphereBounds(ChunkBox),FBoxSphereBounds(Sphere)))
        {
            Result.Add(Chunk);
        }
        /*FVector ChunkLocation = Chunk->GetActorLocation();
        if (FVector::Dist(ChunkLocation, Center) <= Radius)
        {
            Result.Add(Chunk);
        }*/
    }
    return Result;
}
TArray<ATerrainChunk*> UChunkManager::GetChunksInBox(const FBox& Box)
{
    TArray<ATerrainChunk*> Result;

    for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
    {
        ATerrainChunk* Chunk = Pair.Value;
        if (!Chunk) continue;

        FVector Origin, Extent;
        Chunk->GetActorBounds(false, Origin, Extent);

        FBox ChunkBox(Origin - Extent, Origin + Extent);

        // 두 AABB가 겹치는지 검사
        if (Box.Intersect(ChunkBox))
        {
            Result.Add(Chunk);
        }
    }

    return Result;
}

void UChunkManager::GenerateChunkAsync(const FIntVector& ChunkCoord)
{
    // // 비동기 태스크로 청크 생성 (예시: FChunkGenerationTask는 AsyncTask 기반이어야 함)
    // FAsyncTask<FChunkGenerationTask>* NewTask = new FAsyncTask<FChunkGenerationTask>(this, ChunkCoord);
    // NewTask->StartBackgroundTask();
    // GenerationTasks.Add(NewTask);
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
    // 기존 코드랑 동일
    // 1. 현재 기준 좌표
    FIntVector CenterChunk = WorldToChunkCoord(ReferenceLocation);

    // 2. 필요 청크 집합 계산
    TSet<FIntVector> RequiredChunks;
    for (int32 x = -RenderDistance; x <= RenderDistance; ++x)
        for (int32 y = -RenderDistance; y <= RenderDistance; ++y)
            for (int32 z = -RenderDistance; z <= RenderDistance; ++z)
            {
                FIntVector Coord = CenterChunk + FIntVector(x, y, z);
                RequiredChunks.Add(Coord);
            }

    // 3. 이미 존재하는 청크 중 필요 없는 것 제거
    TArray<FIntVector> ActiveChunkCoords;
    ActiveChunks.GetKeys(ActiveChunkCoords);
    for (const FIntVector& Coord : ActiveChunkCoords)
    {
        if (!RequiredChunks.Contains(Coord))
        {
            DestroyChunk(Coord);
        }
    }
    
    // 4. 필요한데 없는 청크는 생성
    for (const FIntVector& Coord : RequiredChunks)
    {
        if (!ActiveChunks.Contains(Coord))
        {
            if (ATerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
            {
                NewChunk->PrepareMesh(0);
                NewChunk->GenerateMesh();
                NewChunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
            }
            else // Pool이 부족
            {
                break;
            }
        }
        else
        {
            ATerrainChunk* Chunk = ActiveChunks[Coord];
            if (Chunk->bNeedsRebuild)
            {
                Chunk->RebuildLOD(0); // 동기
                Chunk->bNeedsRebuild = false;
            }
        }
    }
}

void UChunkManager::UpdateChunksBlockingParallel(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
    // 기존 코드랑 동일
    // 1. 현재 기준 좌표
    FIntVector CenterChunk = WorldToChunkCoord(ReferenceLocation);

    // 2. 필요 청크 집합 계산
    TSet<FIntVector> RequiredChunks;
    
    for (int32 x = -RenderDistance; x <= RenderDistance; ++x)
        for (int32 y = -RenderDistance; y <= RenderDistance; ++y)
            for (int32 z = -RenderDistance; z <= RenderDistance; ++z)
            {
                FIntVector Coord = CenterChunk + FIntVector(x, y, z);
                RequiredChunks.Add(Coord);
            }

    // 3. 이미 존재하는 청크 중 필요 없는 것 제거
    TArray<FIntVector> ActiveChunkCoords;
    ActiveChunks.GetKeys(ActiveChunkCoords);
    for (const FIntVector& Coord : ActiveChunkCoords)
    {
        if (!RequiredChunks.Contains(Coord))
        {
            DestroyChunk(Coord);
        }
    }

    TArray<ATerrainChunk*> ChunksToGenerateMesh;
    ChunksToGenerateMesh.Reserve(RequiredChunks.Num());
    
    // 4. 필요한데 없는 청크는 생성
    for (const FIntVector& Coord : RequiredChunks)
    {
        if (!ActiveChunks.Contains(Coord))
        {
            if (ATerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
            {
                ChunksToGenerateMesh.Add(NewChunk);
            }
            else // Pool이 부족
            {
                break;
            }
        }
        else
        {
            ATerrainChunk* Chunk = ActiveChunks[Coord];
            if (Chunk->bNeedsRebuild)
            {
                ChunksToGenerateMesh.Add(Chunk); // 기존 청크도 포함
                Chunk->bNeedsRebuild = false;
            }
        }
    }

    const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
    if (NumChunksToGenerateMesh == 0)
    {
        return;
    }
    
    // NumThreads == 0 일 경우 청크 당 쓰레드 한 개 할당
    const uint32 NumFetchThreads = NumThreads != 0 ? NumThreads : NumChunksToGenerateMesh;
    const uint32 NumChunksPerThread = NumChunksToGenerateMesh / NumFetchThreads + 1;
    ParallelFor(NumFetchThreads, [&](int ThreadIdx)
    {
        uint32 StartChunkIdx = ThreadIdx * NumChunksPerThread;
        uint32 EndChunkIdx = FMath::Min(StartChunkIdx + NumChunksPerThread, NumChunksToGenerateMesh);

        for (uint32 ChunkIdx = StartChunkIdx; ChunkIdx < EndChunkIdx; ++ChunkIdx)
        {
            ATerrainChunk* Chunk = ChunksToGenerateMesh[ChunkIdx];
            Chunk->PrepareMesh(0);
        }
    });
    
    for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
    {
        Chunk->GenerateMesh();
        Chunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
    }
}

void UChunkManager::UpdateChunksTask(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
    PROFILE_BEGIN("UpdateChunksTask")
    // 완료된 Task 처리
    // 0. 완료된 Task 처리
    uint32 NumTaskDone = 0;
    TArray<UE::Tasks::TTask<ATerrainChunk*>> CompletedTasks;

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

    // 안전하게 GetResult (확실히 Completed된 상태)
    for (UE::Tasks::TTask<ATerrainChunk*>& Task : CompletedTasks)
    {
        ATerrainChunk* ChunkDone = Task.GetResult();
        ChunkDone->GenerateMesh();
        ChunkDone->ChunkState = EChunkState::Loaded;
        ChunkDone->SetActorRelativeScale3D(FVector(VoxelSize, VoxelSize, VoxelSize));
    }
    /*uint32 NumTaskDone = 0;
    while (!PrepareMeshTasks.IsEmpty() && (NumMeshGeneratePerTick == 0 || NumTaskDone < NumMeshGeneratePerTick))
    {
        UE::Tasks::TTask<ATerrainChunk*> TaskDone;
        if (PrepareMeshTasks.Peek(TaskDone) && TaskDone.IsCompleted())
        {
            PrepareMeshTasks.Pop();
            ATerrainChunk* ChunkDone = TaskDone.GetResult();
            ChunkDone->GenerateMesh();
            ChunkDone->ChunkState = EChunkState::Loaded;
            ChunkDone->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
            NumTaskDone++;
        }
        else
        {
            break;
        }
    }*/
    
    // 1. 기준 좌표
    FIntVector CenterChunk = WorldToChunkCoord(ReferenceLocation);

    // 2. 필요 청크 집합 계산 (중앙부터 처리)
    TArray<FIntVector> ChunkCoords;

    for (int32 x = -RenderDistance; x <= RenderDistance; ++x)
        for (int32 y = -RenderDistance; y <= RenderDistance; ++y)
            for (int32 z = -RenderDistance; z <= RenderDistance; ++z)
            {
                FIntVector Offset(x, y, z);
                ChunkCoords.Add(Offset);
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

    // 3. 불필요 청크 제거
    TArray<FIntVector> ActiveChunkCoords;
    ActiveChunks.GetKeys(ActiveChunkCoords);
    for (const FIntVector& Coord : ActiveChunkCoords)
        if (!RequiredChunks.Contains(Coord))
            DestroyChunk(Coord);

    TArray<ATerrainChunk*> ChunksToGenerateMesh;
    ChunksToGenerateMesh.Reserve(RequiredChunks.Num());
    
    // 4. 필요한데 없는 청크는 생성
    for (const FIntVector& Coord : RequiredChunks)
    {
        if (!ActiveChunks.Contains(Coord))
        {
            if (ATerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
            {
                NewChunk->ChunkState = EChunkState::LoadingData;
                ChunksToGenerateMesh.Add(NewChunk);
            }
            else // Pool이 부족
                break;
        }
        else
        {
            ATerrainChunk* Chunk = ActiveChunks[Coord];
            if (Chunk->bNeedsRebuild&&!Chunk->bMeshPreparing)
            {
                Chunk->ChunkState = EChunkState::LoadingData;
                ChunksToGenerateMesh.Add(Chunk);
                Chunk->bNeedsRebuild = false;
            }
        }
    }

    const uint32 NumChunksToGenerateMesh = ChunksToGenerateMesh.Num();
    if (NumChunksToGenerateMesh == 0)
    {
        PROFILE_END("UpdateChunksTask")
        return;
    }

    // TTask 기반 비동기 메시 준비
    TArray<TUniquePtr<UE::Tasks::TTask<void>>> Tasks;
    Tasks.Reserve(NumChunksToGenerateMesh);

    for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
    {
        UE::Tasks::TTask<ATerrainChunk*> Task =
            UE::Tasks::Launch(UE_SOURCE_LOCATION,
                [Chunk]
                {
                    Chunk->PrepareMesh(0);
                    Chunk->ChunkState = EChunkState::LoadingMesh;
                    return Chunk;
                });
        PrepareMeshTasks.Enqueue(MoveTemp(Task));
    }
    PROFILE_END("UpdateChunksTask")
}


void UChunkManager::DrawDebugBounds(UWorld* World, FColor Color, float Duration, float Thickness)
{
    if (!World) return;
    
    for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
    {
        const FIntVector& ChunkCoord = Pair.Key;

        // 원하는 작업 수행
        if (ATerrainChunk* Chunk = Pair.Value)
        {
            const FVector Origin = FVector(ChunkCoord) * ChunkSize * VoxelSize;
            const FVector BoxExtent = FVector(ChunkSize * VoxelSize * 0.5f);

            DrawDebugBox(
                World,
                Origin + BoxExtent,  // 중심 위치
                BoxExtent,           // 반지름
                Color,
                false,               // 지속적으로 그리지 않음
                Duration,
                0,
                Thickness
            );
        }
    }
}
