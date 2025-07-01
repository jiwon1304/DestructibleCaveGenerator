// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TerrainDestructComponent.generated.h"

class UModifierManager;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class DESTRUCTIBLECAVEGENERATOR_API UTerrainDestructComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UTerrainDestructComponent();

protected:
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnRegister() override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terrain", meta=(ExposeOnSpawn=true))
	UShapeComponent* ShapeComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	float Strength = -1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	bool bTickApplyEnabled = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	bool bAutoApplyOnBeginPlay = true;

	UFUNCTION(BlueprintCallable, Category = "Destruction")
	void ApplyDestruction();

private:
	UPROPERTY()
	UModifierManager* ModifierManager;
};
