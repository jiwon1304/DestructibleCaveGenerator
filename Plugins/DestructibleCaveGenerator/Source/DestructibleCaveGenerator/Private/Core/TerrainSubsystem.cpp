// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/TerrainSubsystem.h"

#include "EngineUtils.h"
#include "Core/TerrainManager.h"
#include "Stats/GameplayStatsManager.h"

void UTerrainSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	StatsManager = NewObject<UGameplayStatsManager>(this);
}

void UTerrainSubsystem::Deinitialize()
{
	if (TerrainManager)
	{
		TerrainManager->RemoveFromRoot();
		TerrainManager = nullptr;
	}

	Super::Deinitialize();
}
ATerrainManager* UTerrainSubsystem::GetTerrainManager()
{
	if (!IsValid(TerrainManager))
	{
		UWorld* World = GetWorld();
		if (!World || !World->IsGameWorld()) return nullptr;

		for (TActorIterator<ATerrainManager> It(World); It; ++It)
		{
			TerrainManager = *It;
			break; // 첫 번째 TerrainManager만 등록
		}
	}
	return TerrainManager;
}
