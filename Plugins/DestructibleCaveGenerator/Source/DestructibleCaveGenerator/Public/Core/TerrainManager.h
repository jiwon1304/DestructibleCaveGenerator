// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TerrainManager.generated.h"

class ATerrainChunk;

UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainManager : public AActor
{
	GENERATED_BODY()

public:
	ATerrainManager();

	// 청크 관리자
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UChunkManager* ChunkManager;

	// 노이즈 생성기
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UNoiseGenerator* NoiseGenerator;

	// LOD 계산기
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class ULODCalculator* LODCalculator;

	//지형 런타임 변형
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UModifierManager* ModifierManager;
	// 참조 위치 (플레이어 위치)
	FVector ReferenceLocation;

	// 지형 수정-ModifierManager 사용으로 제거
	//UFUNCTION(BlueprintCallable)
	//void ModifyTerrain(const FVector& Location, float Radius, bool bAdditive = false);
	
	// 거리 기반 LOD 업데이트
	// 메시 생성 및 로드
	UFUNCTION(BlueprintCallable)
	void UpdateLOD();

	UPROPERTY(EditAnywhere)
	bool bDrawDebugPoint = false;
	
	UPROPERTY(EditAnywhere)
	bool bDrawBounds = false;
	
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	// 디스크 저장/로드
	void SaveChunkToDisk(const FIntVector& ChunkCoord);
	void LoadChunkFromDisk(const FIntVector& ChunkCoord);

private:
	void DrawDebugBounds();
public:
	//UPROPERTY(EditDefaultsOnly)
	UPROPERTY(EditAnywhere)
	TArray<UMaterialInterface*> MaterialList;

	UMaterialInterface* GetMaterial(uint8 Type) const;
};