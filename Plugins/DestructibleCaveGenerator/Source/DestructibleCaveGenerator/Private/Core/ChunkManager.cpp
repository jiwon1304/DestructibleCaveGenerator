// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ChunkManager.h"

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

    ChunkSize = 32 * ChunkSizeLevel;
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
        ChunkActor->ChunkCoordinate = ChunkCoord;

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
        ChunkActor->ChunkState = EChunkState::Modified; // 메시 재생성 필요
        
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

    // 1. 현재 기준 좌표
    FIntVector CenterChunk = WorldToChunkCoord(InitialLocation);

    // 2. 필요 청크 집합 계산
    const int32 ChunkLoadInterval = static_cast<int32>(InitialChunkLoadNum);
    TSet<FIntVector> RequiredChunks;
    for (int32 x = -ChunkLoadInterval; x <= ChunkLoadInterval; ++x)
        for (int32 y = -ChunkLoadInterval; y <= ChunkLoadInterval; ++y)
            for (int32 z = -ChunkLoadInterval; z <= ChunkLoadInterval; ++z)
            {
                FIntVector Coord = CenterChunk + FIntVector(x, y, z);
                RequiredChunks.Add(Coord);
            }

    // 4. 필요한데 없는 청크는 생성
    for (const FIntVector& Coord : RequiredChunks)
    {
        if (!ActiveChunks.Contains(Coord))
        {
            if (ATerrainChunk* NewChunk = CreateChunk(Coord, NoiseGenerator))
            {
                NewChunk->GenerateMesh();
                NewChunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
            }
            else
            {
                UE_LOG(LogChunk, Warning, TEXT("Chunk creation failed at initial loading. : Pool size is smaller than # initial chunks."))
            }
        }
    }
}

void UChunkManager::UpdateChunkStreaming(const FVector& ReferenceLocation, UNoiseGenerator* NoiseGenerator)
{
    if (!bUpdateStreaming)
    {
        return;
    }
    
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
                NewChunk->GenerateMesh();
                NewChunk->SetActorRelativeScale3D(FVector(VoxelSize,VoxelSize,VoxelSize));
            }
            else // Pool이 부족
            {
                break;
            }
        }
    }

    // for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
    // {
    //     Pair.Value->GenerateMesh();
    // }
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

    // Octree 사용 시 Octree로 조회
    // if (ChunkOctree) { ChunkOctree->Query(Center, Radius, Result); return Result; }

    // Octree 미사용 시 순회
    for (const TPair<FIntVector, ATerrainChunk*>& Pair : ActiveChunks)
    {
        ATerrainChunk* Chunk = Pair.Value;
        if (!Chunk) continue;

        FVector ChunkLocation = Chunk->GetActorLocation();
        if (FVector::Dist(ChunkLocation, Center) <= Radius)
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
