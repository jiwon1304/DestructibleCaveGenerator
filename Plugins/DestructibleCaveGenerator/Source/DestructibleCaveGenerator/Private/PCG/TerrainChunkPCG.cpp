// Copyright 2025 J2K2. All Rights Reserved.

#include "PCG/TerrainChunkPCG.h"

#include "PCGComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Core/TerrainManager.h"
#include "PCG/TerrainManagerPCG.h"

ATerrainChunkPCG::ATerrainChunkPCG()
{
	PCGComponent = CreateDefaultSubobject<UPCGComponent>(TEXT("PCGComponent"));
}

void ATerrainChunkPCG::InitializeOnce(ATerrainManager* InManager, FCaveMarchingCubes* InMarchingCubesGenerator)
{
	check(InManager->IsA<ATerrainManagerPCG>())

	Super::InitializeOnce(InManager, InMarchingCubesGenerator);

	ATerrainManagerPCG* ManagerPCG = Cast<ATerrainManagerPCG>(InManager);
	check(ManagerPCG)
	PCGComponent->SetGraph(ManagerPCG->GetGraph());
	PCGComponent->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
	
	// OnUploadMeshDoneSignature.AddDynamic(ManagerPCG, &ATerrainManagerPCG::LoadISM);
}

// void ATerrainChunkPCG::Initialize(const FIntVector& InChunkCoord, FCaveMarchingCubes* InMarchingCubesGenerator,
//                                   ATerrainManager* InManager, const FVector& InLocation, const FVector& InScale)
// {
// 	// ATerrainChunkPCG should be used with subclass of ATerrainManager
// 	check(InManager->IsA<ATerrainManagerPCG>())
// 	
// 	Super::Initialize(InChunkCoord, InMarchingCubesGenerator, InManager, InLocation, InScale);
//
// 	ATerrainManagerPCG* ManagerPCG = Cast<ATerrainManagerPCG>(InManager);
// 	check(ManagerPCG)
// 	PCGComponent->SetGraph(ManagerPCG->GetGraph());
// 	PCGComponent->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
// 	if (!bDelegateInitialized)
// 	{
// 		OnPrepareMeshDoneDelegate.AddDynamic(ManagerPCG, &ATerrainManagerPCG::LoadISM);
// 		bDelegateInitialized = true;
// 	}
// }

// void ATerrainChunkPCG::ResetChunk()
// {
// 	// TArray<UInstancedStaticMeshComponent*> ISMComponents;
// 	// GetComponents<UInstancedStaticMeshComponent>(ISMComponents);
// 	// for (UInstancedStaticMeshComponent* ISM : ISMComponents)
// 	// {
// 	// 	ISM->DestroyComponent(true);
// 	// }
// 	Super::ResetChunk();
// }

void ATerrainChunkPCG::GeneratePCG()
{
	PCGComponent->Generate();
}

void ATerrainChunkPCG::CleanupPCG()
{
	PCGComponent->CleanupLocalImmediate(true, true);
}

