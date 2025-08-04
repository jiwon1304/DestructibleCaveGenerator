// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TerrainDestructionFXManager.generated.h"

struct FDestructionEventContext;
class ATerrainManager;

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UTerrainDestructionFXManager : public UObject
{
	GENERATED_BODY()

public:
	/** Called from TerrainManager to set up FXManager */
	UFUNCTION(BlueprintCallable, Category="Destruction FX")
	void Initialize(ATerrainManager* InTerrainManager);

	/** Manual FX trigger */
	UFUNCTION(BlueprintCallable, Category="Destruction FX")
	void TriggerDestructionFXImmediate(uint8 MaterialType, const TArray<FVector>& Locations, int SpawnCount);

	/** Whether destruction FX is enabled */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction FX")
	bool bEnableDestructionFX = true;

	/** Controls how many locations correspond to a single FX spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction FX", meta = (ClampMin = "1"))
	int32 SpawnDivider = 10;

	/** FX template for all destruction effects */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction FX")
	UNiagaraSystem* DefaultDestructionSystem=nullptr;

protected:
	UFUNCTION()
	void OnDestructionEventReceived(const FDestructionEventContext& Context);

private:
	UPROPERTY()
	ATerrainManager* TerrainManager;

	UPROPERTY()
	TMap<uint8, UNiagaraComponent*> NiagaraEmitters;

	void BindDestructionEvent();
};