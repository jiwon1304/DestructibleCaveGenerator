// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ModifierManager.generated.h"

/**
 * 
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UModifierManager : public UObject
{
	GENERATED_BODY()

public:
	/** 초기화 함수 (TerrainManager 주입 등) */
	void Initialize(class ATerrainManager* InTerrainManager);

	/** ShapeComponent 기반 파괴 (Sphere, Box, Capsule 등 다형 지원) */
	void DigWithShape(UShapeComponent* ShapeComponent, float Strength);

	/** 향후 AddTerrain, SmoothTerrain 등으로 확장 가능 */
	/*void AddTerrainSphere(const FVector& Center, float Radius, float Strength);
	void SmoothTerrainSphere(const FVector& Center, float Radius);*/

private:
	/** Chunk 및 Voxel 수정에 필요한 TerrainManager
	 *  ChunkManager만 가져도 될지 확인 필요
	 */
	UPROPERTY()
	ATerrainManager* TerrainManager;
};
