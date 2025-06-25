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
     */
    MaxPoolSize = InitialSize;

    PoolLock.Lock();
    for (int32 i = 0; i < FMath::Min(InitialSize, MaxPoolSize); ++i)
    {
        if (ATerrainChunk* NewChunk = CreateNewChunk())
        {
            NewChunk->SetActorHiddenInGame(true);
            NewChunk->SetActorEnableCollision(false);
            ReturnedChunks.Add(NewChunk);
        }
    }
    PoolLock.Unlock();
}

// 아직 미구현
void UChunkPool::CleanupPool()
{
    PoolLock.Lock();
    // 모든 청크 삭제
    for (ATerrainChunk* Chunk : ReturnedChunks)
    {
        if (Chunk && !Chunk->IsPendingKillPending())
        {
            Chunk->Destroy();
        }
    }
    ReturnedChunks.Empty();
    
    for (ATerrainChunk* Chunk : RentedChunks)
    {
        if (Chunk && !Chunk->IsPendingKillPending())
        {
            Chunk->Destroy();
        }
    }
    RentedChunks.Empty();
    PoolLock.Unlock();
    ChunkClass = nullptr;
}

ATerrainChunk* UChunkPool::CreateNewChunk() const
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

/**
 * 청크를 Pool에서 가져오거나 생성합니다.
 * @return Reset된 ATerrainChunk*입니다. Initialize되지 않은 값입니다.
 */
ATerrainChunk* UChunkPool::RentChunk()
{
    // 먼저 AvailableChunks에서 가져옴
    PoolLock.Lock();
    if (ReturnedChunks.Num() > 0)
    {
        ATerrainChunk* Chunk = ReturnedChunks.Pop();
        RentedChunks.Add(Chunk);
        PoolLock.Unlock();
        
        Chunk->ResetChunk();
        //UE_LOG(LogChunk, Display, TEXT("Chunk Rented."));
        return Chunk;
    }
    // 새로 생성(풀 크기 제한)
    if (RentedChunks.Num() + ReturnedChunks.Num() < MaxPoolSize)
    {
        if (ATerrainChunk* NewChunk = CreateNewChunk())
        {
            RentedChunks.Add(NewChunk);
            PoolLock.Unlock();
            
            NewChunk->ResetChunk();
            //UE_LOG(LogChunk, Display, TEXT("Chunk Rented."));
            return NewChunk;
        }
    }
    // 풀 초과 시 nullptr 반환
    PoolLock.Unlock();
    UE_LOG(LogChunk, Warning, TEXT("Failed to rent chunk."));
    return nullptr;
}

void UChunkPool::ReturnChunk(ATerrainChunk* Chunk)
{
    if (!Chunk)
        return;

    PoolLock.Lock();
    // 사용 중 목록에서 제거
    if (RentedChunks.Remove(Chunk) > 0)
    {
        // 풀 크기 초과 시 파괴
        if (ReturnedChunks.Num() >= MaxPoolSize)
        {
            Chunk->Destroy();
        }
        else
        {
            Chunk->ResetChunk();
            ReturnedChunks.Add(Chunk);
        }
    }
    PoolLock.Unlock();
    UE_LOG(LogChunk, Display, TEXT("Chunk Returned."));
}