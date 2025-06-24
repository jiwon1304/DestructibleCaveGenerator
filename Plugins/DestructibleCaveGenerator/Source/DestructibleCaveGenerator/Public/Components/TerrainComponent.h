// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/NoiseGenerator.h"
#include "TerrainComponent.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class DESTRUCTIBLECAVEGENERATOR_API UTerrainComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UTerrainComponent();
	// 지형 매니저 참조
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class ATerrainManager* TerrainManager;
	// 노이즈 설정
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// TArray<FNoiseSettings> NoiseSettings;
	// 지형 수정 함수
	UFUNCTION(BlueprintCallable)
	void DigTerrain(const FVector& Location, float Radius);
	UFUNCTION(BlueprintCallable)
	void AddTerrain(const FVector& Location, float Radius);
protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};