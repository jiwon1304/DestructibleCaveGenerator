// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ChunkManager/ChunkManagerBlockingSerial.h"

#include "Chunk/TerrainChunk.h"
#include "Core/NoiseGenerator.h"
#include "Core/TerrainManager.h"

void UChunkManagerBlockingSerial::UpdateChunks(const FVector& ReferenceLocation)
{
	const UNoiseGenerator* NoiseGenerator = OwnerManager->NoiseGenerator;
	check(NoiseGenerator);

	/**
	 * Unload chunks outisde the render distance
	 */
	TArray<FChunkVector> ChunksToUnload;

	if (IsReferenceChunkCoordChanged())
	{
		GetChunksToUnload(ChunksToUnload);
		for (const FChunkVector& Coord : ChunksToUnload)
		{
			UnloadChunk(Coord);
		}
	}

	/**
	 * Load chunks inside the render distance
	 */
	TArray<FChunkVector> ChunksToLoad;

	if (IsReferenceChunkCoordChanged())
	{
		GetChunksToLoad(ChunksToLoad);
		// Generate noises
		for (const FChunkVector& Coord : ChunksToLoad)
		{
			TSharedPtr<FChunkData> NewChunkData = MakeShared<FChunkData>();
			NoiseGenerator->FillChunkData(NewChunkData, Coord);
			FScopeLock ScopeLock(&ChunkDataMapLock);
			ChunkDataMap.Add(Coord, NewChunkData);
		}
	}

	// Get Actors from pool
	TArray<ATerrainChunk*> ChunksToProcess;
	ChunksToProcess.Reserve(ChunksToLoad.Num());

	for (const FChunkVector& Coord : ChunksToLoad)
	{
		if (ATerrainChunk* NewChunk = LoadChunk(Coord))
		{
			NewChunk->ChunkCoordinate = Coord;
			const FVector WorldLocation = ChunkToWorldLocation(Coord);
			NewChunk->ResetAndActivate(Coord, WorldLocation, FVector(VoxelSize));
			NewChunk->SetActive(true);
			ChunksToProcess.Emplace(NewChunk);
			FScopeLock ScopeLock(&ActiveChunksLock);
			ActiveChunks.Add(Coord, NewChunk);
		}
	}

	{
		FScopeLock ScopeLock(&ActiveChunksLock);
		for (const auto& Pair : ActiveChunks)
		{
			ATerrainChunk* Chunk = Pair.Value;
			if (Chunk->GetChunkState() == ETerrainChunkState::Modified)
			{
				ChunksToProcess.Add(Chunk);
				Chunk->SetChunkState(ETerrainChunkState::Idle);
			}
		}
	}
	
	// // Add modified chunks
	// for (auto Pair : ActiveChunks.GetData())
	// {
	// 	ATerrainChunk* Chunk = Pair.Value;
	// 	if (Chunk->GetChunkState() == ETerrainChunkState::Modified)
	// 	{
	// 		ChunksToProcess.Add(Chunk);
	// 		Chunk->SetChunkState(ETerrainChunkState::Idle);
	// 	}
	// }
	
	// Build vertices
	{
		FScopeLock ScopeLock(&ChunkDataMapLock);
		for (ATerrainChunk* Chunk : ChunksToProcess)
		{
			const FChunkVector& Coord = Chunk->ChunkCoordinate;
			Chunk->PrepareMesh(-1, ChunkDataMap[Coord]);
		}
	}
	// Build Meshes
	for (ATerrainChunk* Chunk : ChunksToProcess)
	{
		Chunk->UploadMesh();
	}
}
