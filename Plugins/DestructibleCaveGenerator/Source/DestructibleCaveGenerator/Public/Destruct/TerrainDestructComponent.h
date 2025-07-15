// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TerrainDestructComponent.generated.h"

class UChunkManager;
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
	//나중에 다른걸로 변경해야함
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terrain", meta=(ExposeOnSpawn=true))
	UShapeComponent* ShapeComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	float Strength = -1.0f;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	bool bTickApplyEnabled = false;*/
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	bool bAutoApplyOnBeginPlay = false;*/

	UFUNCTION(BlueprintCallable, Category = "Destruction")
	int32 ApplyDestruction();

private:
	UPROPERTY()
	UChunkManager* ChunkManager=nullptr;
	UPROPERTY()
	UModifierManager* ModifierManager=nullptr;
	//크기에 따라 조절 자동으로 해줘야 함
	UPROPERTY()
	int32 FillDistance=2;
	UPROPERTY()
	TSet<FIntVector> CoordsInFillDistance;
};
