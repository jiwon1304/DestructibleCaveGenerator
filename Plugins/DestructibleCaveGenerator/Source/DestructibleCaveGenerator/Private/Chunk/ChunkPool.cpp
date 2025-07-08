// Copyright J2K2. All Rights Reserved.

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

void UChunkPool::Initialize(int32 InitialSize, int32 InMaxSize, int32 InStepSize, TSubclassOf<UTerrainChunk> InChunkClass)
{
    CleanupPool();

    ChunkClass = InChunkClass;
    MaxPoolSize = InMaxSize;
    MinPoolSize = 32; // > 3x3x3
    StepPerTick = InStepSize;

    TargetPoolSize = FMath::Clamp(FMath::RoundUpToPowerOfTwo(InitialSize), MinPoolSize, MaxPoolSize);
    for (int i = 0; i < TargetPoolSize; i++)
    {
        if (UTerrainChunk* NewChunk = CreateNewChunk())
        {
            ReturnedChunks.Add(NewChunk);
            ++CurrentPoolSize;
        }
    }
    ResizeState = EChunkPoolResizeState::None;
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
            if (UTerrainChunk* NewChunk = CreateNewChunk())
            {
                ReturnedChunks.Add(NewChunk);
                ++CurrentPoolSize;
            }
        }
        else if (Diff < 0)
        {
            if (ReturnedChunks.Num() > 0)
            {
                UTerrainChunk* ChunkToDestroy = ReturnedChunks.Pop();
                ChunkToDestroy->MarkAsGarbage();
                --CurrentPoolSize;
            }
        }
    }

    if (CurrentPoolSize == TargetPoolSize)
    {
        ResizeState = EChunkPoolResizeState::None;
    }

    //UE_LOG(LogChunk, Warning, TEXT("Resized to %d"), CurrentPoolSize)
}

UTerrainChunk* UChunkPool::RentChunk()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("UChunkPool::RentChunk")
    if (ReturnedChunks.Num() == 0)
    {
        // Ensure we always return a chunk: double the pool size and begin expansion
        int32 NewTargetSize = FMath::Clamp(FMath::RoundUpToPowerOfTwo(CurrentPoolSize * 2), MinPoolSize, MaxPoolSize);
        if (NewTargetSize > CurrentPoolSize)
        {
            RequestResize(NewTargetSize);
        }

        // Create one chunk immediately for return
        UTerrainChunk* NewChunk = CreateNewChunk();
        if (NewChunk)
        {
            ++CurrentPoolSize;
            RentedChunks.Add(NewChunk);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to create chunk during RentChunk"));
        }
        return NewChunk;
    }

    UTerrainChunk* Chunk = ReturnedChunks.Pop();
    RentedChunks.Add(Chunk);
    return Chunk;
}

void UChunkPool::ReturnChunk(UTerrainChunk* Chunk)
{
    if (RentedChunks.Remove(Chunk) > 0)
    {
        Chunk->ResetChunk();
        if (!ReturnedChunks.Contains(Chunk))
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
    for (UTerrainChunk* Chunk : ReturnedChunks)
    {
        if (IsValid(Chunk))
        {
            // GC에 맡기기 위해 더 이상 참조하지 않음
            Chunk->Rename(nullptr, GetTransientPackage());
            Chunk->MarkAsGarbage();
        }
    }
    ReturnedChunks.Empty();

    for (UTerrainChunk* Chunk : RentedChunks)
    {
        if (IsValid(Chunk))
        {
            Chunk->Rename(nullptr, GetTransientPackage());
            Chunk->MarkAsGarbage();
        }
    }
    RentedChunks.Empty();

    CurrentPoolSize = 0;
    TargetPoolSize = 0;
    ResizeState = EChunkPoolResizeState::None;
}


UTerrainChunk* UChunkPool::CreateNewChunk()
{
    if (!ChunkClass)
        return nullptr;

    UTerrainChunk* NewChunk = NewObject<UTerrainChunk>(this, ChunkClass); // 또는 Outer로 this 사용 가능
    return NewChunk;
}