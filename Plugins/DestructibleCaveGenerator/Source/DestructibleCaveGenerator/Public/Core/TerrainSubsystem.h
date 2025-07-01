// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TerrainSubsystem.generated.h"

class ATerrainManager;
/**
 * 
 */
/**
 * 지형 시스템의 월드 단위 Subsystem.
 * UTerrainManager를 생성 및 소유하며, 외부에서 접근 가능한 진입점 역할.
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UTerrainSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** TerrainManager 반환 */
	UFUNCTION(BlueprintCallable, Category = "Terrain")
	ATerrainManager* GetTerrainManager();

	UFUNCTION(BlueprintCallable)
	UGameplayStatsManager* GetStatsManager() const { return StatsManager; }
private:
	/** 지형을 제어하는 메인 매니저 */
	UPROPERTY()
	ATerrainManager* TerrainManager;
	UPROPERTY()
	UGameplayStatsManager* StatsManager;
};