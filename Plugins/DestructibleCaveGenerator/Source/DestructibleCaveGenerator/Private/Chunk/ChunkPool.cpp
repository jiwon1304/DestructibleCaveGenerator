// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkPool.h"

#include "Core/ChunkManager.h"

UChunkPool::UChunkPool()
    : CurrentPoolSize(0)
    , TargetPoolSize(0)
    , MaxPoolSize(0)
    , MinPoolSize(1)
    , StepPerTick(1)
    , ResizeState(EChunkPoolResizeState::None)
{
}

void UChunkPool::Initialize(int32 InitialSize, int32 InMaxSize, int32 InStepSize, TSubclassOf<ATerrainChunk> InChunkClass)
{
    CleanupPool();

    ChunkClass = InChunkClass;
    MaxPoolSize = InMaxSize;
    MinPoolSize = 1;
    StepPerTick = InStepSize;

    TargetPoolSize = FMath::Clamp(FMath::RoundUpToPowerOfTwo(InitialSize), MinPoolSize, MaxPoolSize);
    ResizeState = EChunkPoolResizeState::Expanding;
}

void UChunkPool::RequestResize(int32 NewSize)
{
    TargetPoolSize = FMath::Clamp(FMath::RoundUpToPowerOfTwo(NewSize), MinPoolSize, MaxPoolSize);
    ResizeState = (TargetPoolSize > CurrentPoolSize) ? EChunkPoolResizeState::Expanding :
                  (TargetPoolSize < CurrentPoolSize) ? EChunkPoolResizeState::Shrinking :
                  EChunkPoolResizeState::None;
}

void UChunkPool::TickResize()
{
    if (ResizeState == EChunkPoolResizeState::None)
        return;

    const int32 Diff = TargetPoolSize - CurrentPoolSize;
    const int32 Step = FMath::Min(FMath::Abs(Diff), StepPerTick);

    for (int32 i = 0; i < Step; ++i)
    {
        if (Diff > 0)
        {
            if (ATerrainChunk* NewChunk = CreateNewChunk())
            {
                ReturnedChunks.Add(NewChunk);
                ++CurrentPoolSize;
            }
        }
        else if (Diff < 0)
        {
            if (ReturnedChunks.Num() > 0)
            {
                ATerrainChunk* ChunkToDestroy = ReturnedChunks.Pop();
                ChunkToDestroy->Destroy();
                --CurrentPoolSize;
            }
        }
    }

    if (CurrentPoolSize == TargetPoolSize)
    {
        ResizeState = EChunkPoolResizeState::None;
    }

    UE_LOG(LogChunk, Warning, TEXT("Resized to %d"), CurrentPoolSize)
}

ATerrainChunk* UChunkPool::RentChunk()
{
    if (ReturnedChunks.Num() == 0)
    {
        // Ensure we always return a chunk: double the pool size and begin expansion
        int32 NewTargetSize = FMath::Clamp(FMath::RoundUpToPowerOfTwo(CurrentPoolSize * 2), MinPoolSize, MaxPoolSize);
        if (NewTargetSize > CurrentPoolSize)
        {
            RequestResize(NewTargetSize);
        }

        // Create one chunk immediately for return
        if (ATerrainChunk* NewChunk = CreateNewChunk())
        {
            ++CurrentPoolSize;
            RentedChunks.Add(NewChunk);
            return NewChunk;
        }

        UE_LOG(LogTemp, Error, TEXT("Failed to create chunk during RentChunk"));
        return nullptr;
    }

    ATerrainChunk* Chunk = ReturnedChunks.Pop();
    RentedChunks.Add(Chunk);
    return Chunk;
}

void UChunkPool::ReturnChunk(ATerrainChunk* Chunk)
{
    if (RentedChunks.Remove(Chunk) > 0)
    {
        Chunk->ResetChunk();
        ReturnedChunks.Add(Chunk);
    }
    
    // Check if we should shrink
    if (ReturnedChunks.Num() > CurrentPoolSize / 2)
    {
        int32 ShrinkTarget = FMath::Clamp(CurrentPoolSize / 2, MinPoolSize, MaxPoolSize);
        RequestResize(ShrinkTarget);
    }
}

void UChunkPool::CleanupPool()
{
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

    CurrentPoolSize = 0;
    TargetPoolSize = 0;
    ResizeState = EChunkPoolResizeState::None;
}

ATerrainChunk* UChunkPool::CreateNewChunk() const
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObjectChecked(this) : nullptr;
    if (!World || !*ChunkClass)
        return nullptr;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    return World->SpawnActor<ATerrainChunk>(ChunkClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
}