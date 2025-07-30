// Copyright 2025 J2K2. All Rights Reserved.

#include "PCG/TerrainManagerPCG.h"

#include "PCGSubsystem.h"
#include "Chunk/TerrainChunk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Core/ChunkManager.h"
#include "PCG/TerrainChunkPCG.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
ATerrainManagerPCG::ATerrainManagerPCG()
{
	// ChunkManager->OnChunkLoadDelegate.AddDynamic(this, &ATerrainManagerPCG::WaitForPrepare);
	ChunkManager->OnChunkLoadDelegate.AddDynamic(this, &ATerrainManagerPCG::RegisterDelegate);
	ChunkManager->OnChunkUnloadDelegate.AddDynamic(this, &ATerrainManagerPCG::SaveISM);
	ModifierManager->OnVoxelDestructionGlobal.AddDynamic(this, &ATerrainManagerPCG::OnDestroy);
}

void ATerrainManagerPCG::BeginPlay()
{
	Super::BeginPlay();

	if (!ChunkManager->ChunkClass->IsChildOf(ATerrainChunkPCG::StaticClass()))
	{
		UE_LOG(LogDCG, Error, TEXT("Terrain Manager PCG should be used with Terrain Chunk PCG. "
							 "Change chunk class in chunk manager!"))
	}
}

void ATerrainManagerPCG::OnDestroy(const TArray<FDestructionEventContext>& Contexts)
{
	for (const FDestructionEventContext& Context : Contexts)
	{
		FIntVector ChunkCoord = Context.ChunkCoord;
		
		// only for active chunks
		ATerrainChunk** ChunkPtr = ChunkManager->ActiveChunks.Find(ChunkCoord);
		if (ChunkPtr)
		{
			ATerrainChunkPCG* ChunkPCG = Cast<ATerrainChunkPCG>(*ChunkPtr);
			if (ChunkPCG)
			{
				const FTerrainDestructShape& Shape = Context.DestructShape;
				const FTransform InverseShapeTransform = Shape.GetTransform().Inverse();
				
				 TArray<UInstancedStaticMeshComponent*> ISMComponents;
				 ChunkPCG->GetComponents<UInstancedStaticMeshComponent>(ISMComponents);
				
				 for (UInstancedStaticMeshComponent* Comp : ISMComponents)
				 {
					const FTransform CompTransform = Comp->GetComponentTransform();
				 	int32 NumInstances = Comp->GetNumInstances();
				 	TArray<int32> InstancesToRemove;
				 	bool bDestroyedAny = false;

				 	for (int32 i = 0; i < NumInstances; i++)
				 	{
				 		FTransform InstanceLocalTransform;
				 		Comp->GetInstanceTransform(i, InstanceLocalTransform);
				 		FTransform InstanceWorldTransform = InstanceLocalTransform * CompTransform;
				 		FVector WorldPosition = InstanceWorldTransform.GetLocation();

				 		FFadeResult FadeResult = Shape.ComputeFadeAndContainment(WorldPosition, InverseShapeTransform, ChunkManager->VoxelSize);
				 		if (FadeResult.bInside)
				 		{
				 			InstancesToRemove.Add(i);
				 			bDestroyedAny = true;
				 		}
				 	}
				 	if (bDestroyedAny)
				 	{
				 		OnSamplePointDestroyedDelegate.Broadcast(Comp, InstancesToRemove);
				 	}
					// Comp->RemoveInstances(InstancesToRemove); // this will be done in BP.
				 }
			}
		}
	}
}

void ATerrainManagerPCG::SaveISM(FIntVector ChunkCoord, ATerrainChunk* Chunk)
{
	// SaveISMInternal(ChunkCoord, Chunk);
	FISMRequest Request = {ChunkCoord, Chunk};
	PendingSaveQueue.Enqueue(Request);
	// 멀티쓰레딩 환경에서 남아있는 경우가 발생함.
	Chunk->OnUploadMeshDoneSignature.RemoveDynamic(this, &ATerrainManagerPCG::LoadISM);
}

void ATerrainManagerPCG::LoadISM(ATerrainChunk* Chunk)
{
	FIntVector ChunkCoord = Chunk->ChunkCoordinate;
	FISMRequest Request = {ChunkCoord, Chunk};
	PendingRestoreQueue.Enqueue(Request);

	// discard this.
	Chunk->OnUploadMeshDoneSignature.RemoveDynamic(this, &ATerrainManagerPCG::LoadISM);
}

void ATerrainManagerPCG::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// ISM 복원 처리
	{
		FScopeLock DataMapLock(&DataMapCriticalSection);

		FISMRequest Req;
		while (PendingSaveQueue.Dequeue(Req))
		{
			SaveISMInternal(Req.ChunkCoord, Req.Chunk);
		}

		TSet<FIntVector> temp;
		FISMRequest RestoreReq;
		while (PendingRestoreQueue.Dequeue(RestoreReq))
		{
			// 중복 검증 확인
			if (!temp.Contains(RestoreReq.ChunkCoord))
			{
				temp.Add(RestoreReq.ChunkCoord);
			}
			else
			{
				check(1)
			}


			
			TUniquePtr<SafeISMDataArray>* DataPtr = ISMDataMap.Find(RestoreReq.ChunkCoord);
			if (DataPtr && DataPtr->IsValid())
			{
				// 데이터가 있으면 Load
				LoadISMInternal(RestoreReq.ChunkCoord, RestoreReq.Chunk);
			}
			else
			{
				// 데이터가 없으면 Generate
				if (ATerrainChunkPCG* ChunkPCG = Cast<ATerrainChunkPCG>(RestoreReq.Chunk))
				{
					ChunkPCG->GeneratePCG();
				}
			}
		}
	}

	if (ChunkManager->bReferenceChunkCoordChanged)
	{
		/**
		 * Sometimes static meshes spawned from PCG Component do not removed after UnloadChunk()
		 * We flush the PCG cache when chunk load/unload occurs (= the player crosses chunk bounds)
		 * FlushCache is only for debugging, so it may cause overhead in PCG Subsystem.
		 * Maybe should flush only one graph.
		 */
		GetWorld()->GetSubsystem<UPCGSubsystem>()->FlushCache();
	}
}

void ATerrainManagerPCG::LoadISMInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	check(ChunkCoord == Chunk->ChunkCoordinate)
	TUniquePtr<SafeISMDataArray>* DataPtr = ISMDataMap.Find(ChunkCoord);
	if (!DataPtr || !DataPtr->IsValid())
	{
		return;
	}
	SafeISMDataArray& Data = **DataPtr;
	FScopeLock DataLock(&Data.CriticalSection);

	for (uint8 i = 0; i < Data.NumArray; ++i)
	{
		const TStructOnScope<FActorComponentInstanceData>& InstanceData = Data.Array[i];
		UInstancedStaticMeshComponent* NewComp = NewObject<UInstancedStaticMeshComponent>(Chunk, Data.CompName[i]);
		NewComp->SetStaticMesh(Data.Meshes[i]);
		NewComp->RegisterComponent();
		NewComp->AttachToComponent(Chunk->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);

		InstanceData->ApplyToComponent(NewComp, ECacheApplyPhase::NonConstructionScript);
		Chunk->AddInstanceComponent(NewComp);
	}
	ISMDataMap.Remove(ChunkCoord);
}

void ATerrainManagerPCG::SaveISMInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	TArray<UInstancedStaticMeshComponent*> ISMComponents;
	Chunk->GetComponents<UInstancedStaticMeshComponent>(ISMComponents);

	TUniquePtr<SafeISMDataArray>& DataPtr = ISMDataMap.FindOrAdd(ChunkCoord);
	if (!DataPtr)
	{
		DataPtr = MakeUnique<SafeISMDataArray>();
	}
	SafeISMDataArray& Data = *DataPtr;
	FScopeLock DataLock(&Data.CriticalSection);

	for (UInstancedStaticMeshComponent* Comp : ISMComponents)
	{
		TStructOnScope<FActorComponentInstanceData> InstanceData = Comp->GetComponentInstanceData();
		Data.Array.Emplace(MoveTemp(InstanceData));
		Data.Meshes.Emplace(Comp->GetStaticMesh());
		Data.CompName.Emplace(Comp->GetFName());
		Data.NumArray++;
		Comp->ClearInstances();
		Comp->DestroyComponent();
	}

	if (ATerrainChunkPCG* ChunkPCG = Cast<ATerrainChunkPCG>(Chunk))
	{
		ChunkPCG->CleanupPCG();
	}
}

void ATerrainManagerPCG::GenerateActorPCG(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	FISMRequest Request = {ChunkCoord, Chunk};
	PendingRestoreQueue.Enqueue(Request);
}

void ATerrainManagerPCG::RegisterDelegate(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor)
{
	TerrainChunkActor->OnUploadMeshDoneSignature.AddDynamic(this, &ATerrainManagerPCG::LoadISM);
}
