// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"


// Sets default values
ATerrainChunk::ATerrainChunk()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void ATerrainChunk::BeginPlay()
{
	Super::BeginPlay();
	
}

void ATerrainChunk::InitializeChunk(const FIntVector& InChunkCoord, class UChunkData* InChunkData)
{
}

void ATerrainChunk::GenerateMesh(int32 LODLevel)
{
}

void ATerrainChunk::ModifyVoxels(const FVector& LocalPosition, float Radius, bool bAdditive)
{
}

void ATerrainChunk::SetActive(bool bActive)
{
}

void ATerrainChunk::ResetChunk()
{
}

void ATerrainChunk::CleanupUnusedVertices()
{
}

// Called every frame
void ATerrainChunk::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

