// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ModifierManager.generated.h"
// 청크 단위 delegate
//DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FVoxelDestructionEvent, FIntVector, ChunkCoord, const TArray<FDestructionEvent>&, Events);

// 전역 리스트 delegate
//DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVoxelDestructionGlobalEvent, const TArray<FDestructionEvent>&, Events);
// 단일 청크 이벤트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVoxelDestructionEvent, const FDestructionEventContext&, Context);

// 전체 이벤트 (여러 청크)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVoxelDestructionGlobalEvent, const TArray<FDestructionEventContext>&, Contexts);

struct FPendingDigOperation
{
	FSphere Sphere;
	TSet<FIntVector> FailedCoords;
	float Strength;
};

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UModifierManager : public UObject
{
	GENERATED_BODY()

public:
	/** 초기화 함수 (TerrainManager 주입 등) */
	void Initialize(class ATerrainManager* InTerrainManager);
	void Tick(float DeltaTime);

	/** ShapeComponent 기반 파괴 (Sphere, Box, Capsule 등 다형 지원) */
	int32 DigWithShape(const UShapeComponent* ShapeComponent,float Strength);
	
	int32 DigWithSphere(const FSphere& Sphere, float Strength);
	int32 DigWithSphere(const FSphere& Sphere, float Strength,TSet<FIntVector>& FailedCoords,const TSet<FIntVector>* MaskingCoords=nullptr);

	/** 향후 AddTerrain, SmoothTerrain 등으로 확장 가능 */
	/*void AddTerrainSphere(const FVector& Center, float Radius, float Strength);
	void SmoothTerrainSphere(const FVector& Center, float Radius);*/

	//Map으로 ChunkCoord-복셀 정보 배열로 매핑됨
	UPROPERTY(BlueprintAssignable)
	FVoxelDestructionEvent OnVoxelDestruction;
	//복셀 정보 배열를 전부 합쳐서 한번에 보냄
	UPROPERTY(BlueprintAssignable)
	FVoxelDestructionGlobalEvent OnVoxelDestructionGlobal;
private:
	/** Chunk 및 Voxel 수정에 필요한 TerrainManager
	 *  ChunkManager만 가져도 될지 확인 필요
	 */
	UPROPERTY()
	ATerrainManager* TerrainManager;

	TArray<FPendingDigOperation> RetryList;
};
