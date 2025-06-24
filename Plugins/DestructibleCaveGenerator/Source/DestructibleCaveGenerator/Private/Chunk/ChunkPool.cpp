// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkPool.h"

#include "Core/ChunkManager.h"

// 생성자
UChunkPool::UChunkPool()
{
    MaxPoolSize = 100;
    ChunkClass = nullptr;
}

void UChunkPool::InitializePool(int32 InitialSize, TSubclassOf<ATerrainChunk> InChunkClass)
{
    CleanupPool(); // 기존 풀 비우기

    ChunkClass = InChunkClass;

    UWorld* World = GEngine ? GEngine->GetWorldFromContextObjectChecked(this) : nullptr;
    if (!World || !*ChunkClass)
        return;

    /**
     * TODO : 현재는 Pool의 사이즈가 고정인데, 나중에 가변으로 바꾼다면 MaxPoolSize와 InitialPoolSize를 지정할 수 있게
     * 변경해야함
     * 
     */
    MaxPoolSize = InitialSize;
    
    
    for (int32 i = 0; i < FMath::Min(InitialSize, MaxPoolSize); ++i)
    {
        if (ATerrainChunk* NewChunk = CreateNewChunk())
        {
            NewChunk->SetActorHiddenInGame(true);
            NewChunk->SetActorEnableCollision(false);
            AvailableChunks.Add(NewChunk);
        }
    }
}

// 아직 미구현
void UChunkPool::CleanupPool()
{
    // 모든 청크 삭제
    for (ATerrainChunk* Chunk : AvailableChunks)
    {
        if (Chunk && !Chunk->IsPendingKillPending())
        {
            Chunk->Destroy();
        }
    }
    AvailableChunks.Empty();
    
    for (ATerrainChunk* Chunk : InUseChunks)
    {
        if (Chunk && !Chunk->IsPendingKillPending())
        {
            Chunk->Destroy();
        }
    }
    InUseChunks.Empty();
    ChunkClass = nullptr;
}

ATerrainChunk* UChunkPool::CreateNewChunk()
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObjectChecked(this) : nullptr;
    if (!World || !*ChunkClass)
        return nullptr;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = nullptr;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ATerrainChunk* NewChunk = World->SpawnActor<ATerrainChunk>(ChunkClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    return NewChunk;
}

ATerrainChunk* UChunkPool::RentChunk()
{
    // 먼저 AvailableChunks에서 가져옴
    if (AvailableChunks.Num() > 0)
    {
        ATerrainChunk* Chunk = AvailableChunks.Pop();
        InUseChunks.Add(Chunk);

        Chunk->ResetChunk();
        Chunk->SetActorHiddenInGame(false);
        Chunk->SetActorEnableCollision(true);

        UE_LOG(LogChunk, Display, TEXT("Chunk Rented."));

        return Chunk;
    }
    // 새로 생성(풀 크기 제한)
    if (InUseChunks.Num() + AvailableChunks.Num() < MaxPoolSize)
    {
        if (ATerrainChunk* NewChunk = CreateNewChunk())
        {
            InUseChunks.Add(NewChunk);
            NewChunk->SetActorHiddenInGame(false);
            NewChunk->SetActorEnableCollision(true);
            UE_LOG(LogChunk, Display, TEXT("Chunk Rented."));
            return NewChunk;
        }
    }
    // 풀 초과 시 nullptr 반환
    UE_LOG(LogChunk, Warning, TEXT("Failed to rent chunk."));
    return nullptr;
}

void UChunkPool::ReturnChunk(ATerrainChunk* Chunk)
{
    if (!Chunk)
        return;

    // 사용 중 목록에서 제거
    if (InUseChunks.Remove(Chunk) > 0)
    {
        // 풀 크기 초과 시 파괴
        if (AvailableChunks.Num() >= MaxPoolSize)
        {
            Chunk->Destroy();
        }
        else
        {
            Chunk->SetActorHiddenInGame(true);
            Chunk->SetActorEnableCollision(false);
            AvailableChunks.Add(Chunk);
        }
    }

    UE_LOG(LogChunk, Display, TEXT("Chunk Returned."));
}