// Copyright J2K2. All Rights Reserved.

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
	bool bAutoApplyOnBeginPlay = false;

	UFUNCTION(BlueprintCallable, Category = "Destruction")
	int32 ApplyDestruction();

private:
	UPROPERTY()
	UModifierManager* ModifierManager;
};
