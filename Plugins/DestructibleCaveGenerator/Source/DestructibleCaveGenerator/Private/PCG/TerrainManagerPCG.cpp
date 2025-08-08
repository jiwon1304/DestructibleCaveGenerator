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
	// ChunkManager->OnChunkLoadDelegate.AddDynamic(this, &ATerrainManagerPCG::RegisterDelegate);
	// ChunkManager->OnChunkUnloadDelegate.AddDynamic(this, &ATerrainManagerPCG::SaveISM);
	
	// ModifierManager->OnVoxelDestructionGlobal.AddDynamic(this, &ATerrainManagerPCG::OnDestroy);
}

void ATerrainManagerPCG::BeginPlay()
{
	Super::BeginPlay();
	ChunkManager->OnChunkLoadDelegate.AddUniqueDynamic(this, &ATerrainManagerPCG::RegisterDelegate);
	ChunkManager->OnChunkUnloadDelegate.AddUniqueDynamic(this, &ATerrainManagerPCG::SaveISM);
	ModifierManager->OnVoxelDestructionGlobal.AddUniqueDynamic(this, &ATerrainManagerPCG::OnDestroy);
	
	if (!ChunkManager->ChunkClass->IsChildOf(ATerrainChunkPCG::StaticClass()))
	{
		UE_LOG(LogDCG, Error, TEXT("Terrain Manager PCG should be used with Terrain Chunk PCG. "
							 "Change chunk class in chunk manager!"))
	}
}

void ATerrainManagerPCG::OnDestroy(const TArray<FDestructionEventContext>& Contexts)
{
	TSet<FTerrainDestructShape> Shapes;
	for (const FDestructionEventContext& Context : Contexts)
	{
		for (FTerrainDestructShape Idx:Context.DestructShapes)
			Shapes.Add(Idx);
	}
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
				//const FTerrainDestructShape& Shape = Context.DestructShape;
				//const FTransform InverseShapeTransform = Shape.GetTransform().Inverse();
				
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
				 		//FFadeResult FadeResult = Shape.ComputeFadeAndContainment(WorldPosition, ChunkManager->VoxelSize);
						for (auto Shape:Shapes)
						{
							FFadeResult FadeResult = Shape.ComputeFadeAndContainment(WorldPosition, ChunkManager->VoxelSize);
							if (FadeResult.bInside)
							{
								InstancesToRemove.Add(i);
								bDestroyedAny = true;
								break;
							}
						}

				 	}
				 	if (bDestroyedAny)
				 	{
				 		OnSamplePointDestroyedDelegate.Broadcast(Comp, InstancesToRemove);
				 	}
					// Comp->RemoveInstances(InstancesToRemove); // this will be done in BP.
				 }
				// for (AActor* Actor : )
			}
		}
	}
}

void ATerrainManagerPCG::SaveISM(FIntVector ChunkCoord, ATerrainChunk* Chunk)
{
	SavePCGInternal(ChunkCoord, Chunk);
	// FISMRequest Request = {ChunkCoord, Chunk};
	// PendingSaveQueue.Enqueue(Request);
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
	FScopeLock DataMapLock(&DataMapCriticalSection);

	ProcessISM();
	ProcessActor();

	if (IsReferenceCoordChanged(GetReferenceChunkCoord()))
	{
		FlushPCG();
	}

	// if (ChunkManager->bReferenceChunkCoordChanged)
	// {
	// 	/**
	// 	 * Sometimes static meshes spawned from PCG Component do not removed after UnloadChunk()
	// 	 * We flush the PCG cache when chunk load/unload occurs (= the player crosses chunk bounds)
	// 	 * FlushCache is only for debugging, so it may cause overhead in PCG Subsystem.
	// 	 * Maybe should flush only one graph.
	// 	 */
		// GetWorld()->GetSubsystem<UPCGSubsystem>()->FlushCache();
	// }
}

void ATerrainManagerPCG::Reset()
{
	Super::Reset();

	PCGDataMap.Empty();
}

void ATerrainManagerPCG::LoadPCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	// check(ChunkCoord == Chunk->ChunkCoordinate)
	// chunk has changed after request;
	if (ChunkCoord != Chunk->ChunkCoordinate)
	{
		UE_LOG(LogDCG, Warning, TEXT("Chunk has changed after load request. Request : (%d, %d, %d), Actor : (%d, %d, %d)\n"
							   "This happens when the chunk is prepared to load but not loaded eventually. "
							   "Usually, the player is crossing the chunk bounds too frequently."),
			ChunkCoord.X, ChunkCoord.Y, ChunkCoord.Z, Chunk->ChunkCoordinate.X, Chunk->ChunkCoordinate.Y, Chunk->ChunkCoordinate.Z);
		return;	
	}
	TUniquePtr<FChunkPCGData>& DataPtr = PCGDataMap[ChunkCoord];
	// if (!DataPtr || !DataPtr->IsValid())
	// {
	// 	return;
	// }
	FChunkPCGData& Data = *DataPtr;
	FScopeLock DataLock(&Data.CriticalSection);

	for (uint8 i = 0; i < Data.NumISMArray; ++i)
	{
		const TStructOnScope<FActorComponentInstanceData>& InstanceData = Data.ISMArray[i];
		UInstancedStaticMeshComponent* NewComp = NewObject<UInstancedStaticMeshComponent>(Chunk, Data.ISMCompName[i]);
		NewComp->SetStaticMesh(Data.ISMMeshes[i]);
		NewComp->RegisterComponent();
		NewComp->AttachToComponent(Chunk->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);

		InstanceData->ApplyToComponent(NewComp, ECacheApplyPhase::NonConstructionScript);
		Chunk->AddInstanceComponent(NewComp);
	}
	SetActorActive(ChunkCoord, Chunk);
	
	//  PCGDataMap.Remove(ChunkCoord);
}

void ATerrainManagerPCG::SavePCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	// this function is called after chunk has been 
	
	TArray<UInstancedStaticMeshComponent*> ISMComponents;
	Chunk->GetComponents<UInstancedStaticMeshComponent>(ISMComponents);

	TUniquePtr<FChunkPCGData>& DataPtr = PCGDataMap.FindOrAdd(ChunkCoord);
	if (!DataPtr)
	{
		DataPtr = MakeUnique<FChunkPCGData>();
	}
	FChunkPCGData& Data = *DataPtr;
	FScopeLock DataLock(&Data.CriticalSection);

	for (UInstancedStaticMeshComponent* Comp : ISMComponents)
	{
		TStructOnScope<FActorComponentInstanceData> InstanceData = Comp->GetComponentInstanceData();
		Data.ISMArray.Emplace(MoveTemp(InstanceData));
		Data.ISMMeshes.Emplace(Comp->GetStaticMesh());
		Data.ISMCompName.Emplace(Comp->GetFName());
		Data.NumISMArray++;
		Comp->ClearInstances();
		Comp->DestroyComponent();
	}
	SetActorInactive(ChunkCoord, Chunk);

	if (ATerrainChunkPCG* ChunkPCG = Cast<ATerrainChunkPCG>(Chunk))
	{
		ChunkPCG->CleanupPCG();
	}
}

void ATerrainManagerPCG::GeneratePCGInternal(const FIntVector& ChunkCoord, ATerrainChunk* Chunk)
{
	FISMRequest Request = {ChunkCoord, Chunk};
	PendingRestoreQueue.Enqueue(Request);
}

void ATerrainManagerPCG::RegisterDelegate(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor)
{
	TerrainChunkActor->OnUploadMeshDoneSignature.AddDynamic(this, &ATerrainManagerPCG::LoadISM);
}

void ATerrainManagerPCG::ProcessISM()
{
	// ISM 복원 처리
	// TODO : dequeue를 parallel로
	{
		FISMRequest Req;
		while (PendingSaveQueue.Dequeue(Req))
		{
			SavePCGInternal(Req.ChunkCoord, Req.Chunk);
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
				check(0)
			}

			TUniquePtr<FChunkPCGData>& DataPtr = PCGDataMap.FindOrAdd(RestoreReq.ChunkCoord);
			if (!DataPtr)
			{
				DataPtr = MakeUnique<FChunkPCGData>();
			}
			{
				FScopeLock Lock(&DataPtr->CriticalSection);
				if (DataPtr->bGenerated)
				{
					// 데이터가 있으면 Load
					LoadPCGInternal(RestoreReq.ChunkCoord, RestoreReq.Chunk);
				}
				else
				{
					if (ATerrainChunkPCG* ChunkPCG = Cast<ATerrainChunkPCG>(RestoreReq.Chunk))
					{
						ChunkPCG->GeneratePCG();
						DataPtr->bGenerated = true;
					}
				}
			}

		}
	}
}

void ATerrainManagerPCG::ProcessActor()
{
	FActorRequest Request;
	while (PendingActorQueue.Dequeue(Request))
	{
		TUniquePtr<FChunkPCGData>& DataPtr = PCGDataMap.FindOrAdd(Request.ChunkCoord);
		if (!DataPtr)
        {
        	DataPtr = MakeUnique<FChunkPCGData>();
        }
		{
			FScopeLock Lock(&DataPtr->CriticalSection);
			if (Request.bRegister)
			{
				DataPtr->ActorArray.Add(Request.Actor);
			}
			else
			{
				DataPtr->ActorArray.Remove(Request.Actor);
			}
		}
	}

	FIntVector ChunkToFlush;
	while (FlushQueue.Dequeue(ChunkToFlush))
	{
		TUniquePtr<FChunkPCGData>* DataPtr = PCGDataMap.Find(ChunkToFlush);
		if (DataPtr && DataPtr->IsValid())
		{
			DataPtr->Get()->ActorArray.Empty();
		}
	}
}

void ATerrainManagerPCG::FlushPCG() const
{
	GetWorld()->GetSubsystem<UPCGSubsystem>()->FlushCache();
}

bool ATerrainManagerPCG::IsReferenceCoordChanged(FChunkVector NewReferenceCoord)
{
	if (LastReferenceCoord != NewReferenceCoord)
	{
		LastReferenceCoord = NewReferenceCoord;
		return true;
	}
	return false;
}

void ATerrainManagerPCG::SetActorActive(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor)
{
	TUniquePtr<FChunkPCGData>* DataPtr = PCGDataMap.Find(ChunkCoord);
	if (DataPtr && DataPtr->IsValid())
	{
		FScopeLock Lock(&DataPtr->Get()->CriticalSection);
		for (AActor* Actor : DataPtr->Get()->ActorArray)
		{
			Actor->SetActorTickEnabled(true);
			Actor->SetActorScale3D(FVector(1,1,10));
			// Actor->SetActorHiddenInGame(false);
		}
	}
}

void ATerrainManagerPCG::SetActorInactive(FIntVector ChunkCoord, ATerrainChunk* TerrainChunkActor)
{
	TUniquePtr<FChunkPCGData>* DataPtr = PCGDataMap.Find(ChunkCoord);
	if (DataPtr && DataPtr->IsValid())
	{
		FScopeLock Lock(&DataPtr->Get()->CriticalSection);
		for (AActor* Actor : DataPtr->Get()->ActorArray)
		{
			// Actor->SetActorTickEnabled(false);
			Actor->SetActorScale3D(FVector(10,10,10));
			// Actor->SetActorHiddenInGame(true);
		}
	}
}

void ATerrainManagerPCG::RegisterActorToChunk(const FIntVector& ChunkCoord, AActor* Actor)
{
	ensure(Actor);
	FActorRequest Request;
	Request.ChunkCoord = ChunkCoord;
	Request.Actor = Actor;
	Request.bRegister = true;
	PendingActorQueue.Enqueue(Request);
}

void ATerrainManagerPCG::UnregisterActorFromChunk(const FIntVector& ChunkCoord, AActor* Actor)
{
	ensure(Actor);
	FActorRequest Request;
	Request.ChunkCoord = ChunkCoord;
	Request.Actor = Actor;
	Request.bRegister = false;
	PendingActorQueue.Enqueue(Request);
}

void ATerrainManagerPCG::UnregisterAllActorsFromChunk(const FIntVector& ChunkCoord)
{
	FlushQueue.Enqueue(ChunkCoord);
}
