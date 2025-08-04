// Copyright 2025 J2K2. All Rights Reserved.


#include "Core/TerrainDestructionFXManager.h"

#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Core/ModifierManager.h"
#include "Core/TerrainManager.h"
#include "Core/Noise/TerrainData.h"
#include "Kismet/GameplayStatics.h"

void UTerrainDestructionFXManager::Initialize(ATerrainManager* InTerrainManager)
{
	TerrainManager = InTerrainManager;
	//DefaultDestructionSystem = TerrainManager->DefaultDestructionSystem;
	if (!DefaultDestructionSystem)
	{
		const FString AssetPath = TEXT("/DestructibleCaveGenerator/DestructibleCaveGenerator/FX/FX_OnDestructionParticle.FX_OnDestructionParticle");
		DefaultDestructionSystem = LoadObject<UNiagaraSystem>(nullptr, *AssetPath);

		if (!DefaultDestructionSystem)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to load NiagaraSystem from %s"), *AssetPath);
		}
	}

	NiagaraEmitters.Empty();

	for (uint8 i = 0; i < TerrainManager->TerrainDataCount; ++i)
	{
		if (!DefaultDestructionSystem) continue;

		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			TerrainManager,
			DefaultDestructionSystem,
			TerrainManager->GetActorLocation(),
			TerrainManager->GetActorRotation()
		);

		if (NiagaraComp)
		{
			//NiagaraComp->SetAutoActivate(false);
			NiagaraComp->SetVariableMaterial(FName("User.ChunkMaterial"), TerrainManager->TerrainDatas[i]->Material);
			NiagaraEmitters.Add(i, NiagaraComp);
		}
	}

	BindDestructionEvent();
}

void UTerrainDestructionFXManager::BindDestructionEvent()
{
	if (!TerrainManager || !TerrainManager->GetModifierManager()) return;

	TerrainManager->GetModifierManager()->OnVoxelDestruction.AddDynamic(
		this, &UTerrainDestructionFXManager::OnDestructionEventReceived);
}

void UTerrainDestructionFXManager::OnDestructionEventReceived(const FDestructionEventContext& Context)
{
	if (!bEnableDestructionFX) return;

	for (const FPerMaterialVoxels& Entry : Context.PerMaterialVoxelPositions)
	{
		const uint8 MaterialType = Entry.MaterialType;
		const TArray<FVector>& Positions = Entry.VoxelPositions;
		if (Positions.Num() == 0) continue;

		const int32 SpawnCount = FMath::Max(1, Positions.Num() / SpawnDivider);
		TriggerDestructionFXImmediate(MaterialType, Positions, SpawnCount);
	}
}

void UTerrainDestructionFXManager::TriggerDestructionFXImmediate(uint8 MaterialType, const TArray<FVector>& Locations,
                                                                 const int SpawnCount)
{
	if (!Locations.Num() || SpawnCount <= 0)
		return;

	if (UNiagaraComponent* NiagaraComp = NiagaraEmitters.FindRef(MaterialType))
	{
		// Niagara 변수 설정
		NiagaraComp->SetVariableInt("User.SpawnCount", SpawnCount == 0 ? Locations.Num() : SpawnCount); // 또는 다른 비율

		UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(
			NiagaraComp, "User.ExplosionLocations", Locations);

		// Bound 업데이트
		FBox Bounds(ForceInitToZero);
		for (const FVector& Pos : Locations)
		{
			Bounds += Pos;
		}
		if (Bounds.IsValid)
		{
			FVector Center = Bounds.GetCenter();
			FVector Extent = Bounds.GetExtent() + FVector(50.f); // 약간의 여유
			NiagaraComp->SetSystemFixedBounds(FBox(Center - Extent, Center + Extent));
		}

		// Burst
		NiagaraComp->Activate(true);
	}
}
