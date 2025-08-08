// Copyright 2025 J2K2. All Rights Reserved.

#include "Destruct/TerrainDestructComponent.h"

#include "NiagaraDataInterfaceExport.h"
#include "Core/TerrainSubsystem.h"
#include "Engine/World.h"
#include "Core/ChunkManager.h"
#include "Core/ModifierManager.h"
#include "Core/TerrainManager.h"
#include "Core/ChunkManager/ChunkManagerScheduler.h"

UTerrainDestructComponent::UTerrainDestructComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	//PrimaryComponentTick.TickInterval = 0.05f;
}

void UTerrainDestructComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UTerrainDestructComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (UChunkManagerScheduler* Manager = Cast<UChunkManagerScheduler>(ChunkManager))
	{
		ChunkManager->GetChunkCoordsInRange(CoordsInFillDistance, GetComponentLocation(), FillDistance);
		for (FIntVector& It : CoordsInFillDistance)
		{
			Manager->AddChunksToFill(It);
		}
	}
}

/*
int32 UTerrainDestructComponent::ApplyDestruction()
{
	FTransform Transform = GetComponentTransform();
	return ApplyDestructionWithTransform(Transform);
}

int32 UTerrainDestructComponent::ApplyDestructionWithTransform(const FTransform& Transform)
{
	if (!ModifierManager)
	{
		if (UWorld* World = GetWorld())
		{
			if (UTerrainSubsystem* TerrainSubsystem = World->GetSubsystem<UTerrainSubsystem>())
			{
				if (ATerrainManager* TerrainManager = TerrainSubsystem->GetTerrainManager())
				{
					ModifierManager = TerrainManager->ModifierManager;
					ChunkManager = TerrainManager->ChunkManager;
					switch (DestructShape.ShapeType)
					{
					case ETerrainDestructShapeType::Sphere:
						FillDistance = DestructShape.Radius / (CHUNK_SIZE * ChunkManager->VoxelSize) + 1;
						break;
					default:
						break;
					}
				}
			}
		}
	}

	if (!ModifierManager)
	{
		UE_LOG(LogDCG, Warning, TEXT("UTerrainDestructComponent: Failed to find ModifierManager"));
		return 0;
	}

	DestructShape.ComponentWorldTransform=Transform;
	//return ModifierManager->DigWithDestructShape(DestructShape, Strength);
}

int32 UTerrainDestructComponent::ApplyDestructionWithParticleData(const TArray<FBasicParticleData>& ParticleData)
{
	
	int32 ModifiedCount=0;
	TArray<int32> LocalModifiedCounts;
	LocalModifiedCounts.SetNumUninitialized(ParticleData.Num());
	ParallelFor(ParticleData.Num(),[this,&ParticleData, &LocalModifiedCounts](int32 Idx)
	{
		LocalModifiedCounts[Idx]+=ApplyDestructionWithTransform(FTransform(ParticleData[Idx].Position));
	});
	for (auto LocalModifiedCount : LocalModifiedCounts)
	{
		ModifiedCount+=LocalModifiedCount;
	}
	return ModifiedCount;
}*/
void UTerrainDestructComponent::QueueDestruction()
{
	FTransform Transform = GetComponentTransform();
	QueueDestructionWithTransform(Transform);
}

void UTerrainDestructComponent::QueueDestructionWithTransform(const FTransform& Transform)
{
	if (!ModifierManager)
	{
		if (UWorld* World = GetWorld())
		{
			if (UTerrainSubsystem* TerrainSubsystem = World->GetSubsystem<UTerrainSubsystem>())
			{
				if (ATerrainManager* TerrainManager = TerrainSubsystem->GetTerrainManager())
				{
					ModifierManager = TerrainManager->ModifierManager;
					ChunkManager = TerrainManager->ChunkManager;
				}
			}
		}
	}

	if (!ModifierManager)
	{
		UE_LOG(LogDCG, Warning, TEXT("UTerrainDestructComponent: Failed to find ModifierManager"));
		return;
	}

	DestructShape.SetComponentWorldTransform(Transform);
	ModifierManager->QueueDestructShape(DestructShape, Strength);
}
void UTerrainDestructComponent::QueueDestructionWithParticles(const TArray<FBasicParticleData>& ParticleData)
{
	for (const FBasicParticleData& Particle : ParticleData)
	{
		QueueDestructionWithTransform(FTransform(Particle.Position));
	}
}
void UTerrainDestructComponent::OnRegister()
{
	Super::OnRegister();
}
