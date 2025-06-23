// Fill out your copyright notice in the Description page of Project Settings.


#include "Mesh/LODCalculator.h"

ULODCalculator::ULODCalculator()
{
}

int32 ULODCalculator::CalculateLOD(const FVector& ChunkLocation, const FVector& ReferenceLocation) const
{
	return 0;
}

void ULODCalculator::UpdateChunkLOD(const FIntVector& ChunkCoord, const FVector& ReferenceLocation)
{
}

void ULODCalculator::CleanupLODCache()
{
}
