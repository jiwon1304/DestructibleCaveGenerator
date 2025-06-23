// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ChunkManager.h"

UChunkManager::UChunkManager()
{
}

class ATerrainChunk* UChunkManager::CreateChunk(const FIntVector& ChunkCoord)
{
	return nullptr;
}

void UChunkManager::DestroyChunk(const FIntVector& ChunkCoord)
{
}

FIntVector UChunkManager::WorldToChunkCoord(const FVector& WorldLocation) const
{
	return FIntVector();
}

FVector UChunkManager::ChunkToWorldLocation(const FIntVector& ChunkCoord) const
{
	return FVector();
}

TArray<ATerrainChunk*> UChunkManager::GetChunksInRadius(const FVector& Center, float Radius)
{
	return TArray<ATerrainChunk*>();
}

void UChunkManager::GenerateChunkAsync(const FIntVector& ChunkCoord)
{
}
