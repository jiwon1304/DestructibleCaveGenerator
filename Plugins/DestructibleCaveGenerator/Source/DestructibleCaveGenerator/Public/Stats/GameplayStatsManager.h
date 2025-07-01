// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayStatsManager.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct FDestructionStats
{
	GENERATED_BODY()

	UPROPERTY()
	int32 NumDigOperations = 0;

	UPROPERTY()
	int32 NumVoxelsModified = 0;

	UPROPERTY()
	double EstimatedDestroyedVolumeM = 0.0;
	
	void RegisterDig(int32 NumModifiedVoxels, float VoxelSize);
};
//일단 구현 안하고 확장 예시로 선언만
USTRUCT(BlueprintType)
struct FExplorationStats
{
	GENERATED_BODY()

	UPROPERTY()
	float DistanceTraveled = 0.0f;

	UPROPERTY()
	int32 NumChunksEntered = 0;

	// 추후 추가
};
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UGameplayStatsManager : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FDestructionStats Destruction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FExplorationStats Exploration;

	void ResetAllStats();
};
