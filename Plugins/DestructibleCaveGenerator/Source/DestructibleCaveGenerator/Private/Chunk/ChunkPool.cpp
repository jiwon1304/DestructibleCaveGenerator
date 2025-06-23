// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkPool.h"

UChunkPool::UChunkPool()
{
}

void UChunkPool::ReturnChunk(ATerrainChunk* Chunk)
{
}

void UChunkPool::InitializePool(int32 InitialSize, TSubclassOf<ATerrainChunk> InChunkClass)
{
}

void UChunkPool::CleanupPool()
{
}

ATerrainChunk* UChunkPool::CreateNewChunk()
{
	return nullptr;
}

ATerrainChunk* UChunkPool::RentChunk()
{
	return nullptr;
}
