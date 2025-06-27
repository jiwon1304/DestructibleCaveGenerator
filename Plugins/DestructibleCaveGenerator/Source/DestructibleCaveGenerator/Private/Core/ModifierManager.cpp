// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ModifierManager.h"

#include "Chunk/TerrainChunk.h"
#include "Components/ShapeComponent.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"

void UModifierManager::Initialize(class ATerrainManager* InTerrainManager)
{
	TerrainManager = InTerrainManager;
}
//Shape 안 쓰고 비교해서 빠르긴 할 것
//하지만 호환성 문제로 사용 X
void UModifierManager::DigSphere(const FVector& Center, float Radius, float Strength)
{
	if (!TerrainManager) return;

	UChunkManager* ChunkManager = TerrainManager->ChunkManager;
	TArray<ATerrainChunk*> Chunks = ChunkManager->GetChunksInRadius(Center, Radius);

	for (ATerrainChunk* Chunk : Chunks)
	{
		if (Chunk && Chunk->ChunkData)
		{
			if (Chunk->ChunkData->ModifyVoxelsSphere(Center, Radius,ChunkManager->VoxelSize,Chunk->ChunkCoordinate, Strength))
			{
				Chunk->MarkRebuildNeeded();
			}
		}
	}
}
void UModifierManager::DigWithShape(UShapeComponent* ShapeComponent, float Strength)
{
	if (!TerrainManager || !ShapeComponent)
		return;

	UChunkManager* ChunkManager = TerrainManager->ChunkManager;
	if (!ChunkManager)
		return;

	// 1. Shape의 AABB 계산
	const FBoxSphereBounds Bounds = ShapeComponent->CalcBounds(ShapeComponent->GetComponentTransform());
	//FBox ShapeBox = Bounds.GetBox()+ShapeComponent->GetComponentToWorld().GetLocation(); // FBox로 변환
	FBox ShapeBox = Bounds.GetBox()+ShapeComponent->GetComponentLocation(); // FBox로 변환
	// 2. 해당 범위에 영향을 받는 Chunk 목록 가져오기
	TArray<ATerrainChunk*> AffectedChunks = ChunkManager->GetChunksInBox(ShapeBox);
	if (AffectedChunks.Num() == 0)
		return;

	// 3. 각 Chunk에 대해 Shape 내부에 포함되는 Voxel을 수정
	for (ATerrainChunk* Chunk : AffectedChunks)
	{
		if (!Chunk || !Chunk->ChunkData)
			continue;

		bool bModified = Chunk->ChunkData->ModifyVoxelsByShape(ShapeComponent, ChunkManager->VoxelSize, Chunk->ChunkCoordinate, Strength);
		if (bModified)
		{
			Chunk->MarkRebuildNeeded();
		}
	}
}