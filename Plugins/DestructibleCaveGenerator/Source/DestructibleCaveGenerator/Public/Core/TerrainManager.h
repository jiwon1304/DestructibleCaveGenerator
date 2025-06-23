// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TerrainManager.generated.h"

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

	// 참조 위치 (플레이어 위치)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector ReferenceLocation;

	// 청크 렌더 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = 1))
	int32 RenderDistance = 8;

	// 지형 수정
	UFUNCTION(BlueprintCallable)
	void ModifyTerrain(const FVector& Location, float Radius, bool bAdditive = false);

	// 거리 기반 LOD 업데이트
	UFUNCTION(BlueprintCallable)
	void UpdateLOD();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	// 청크 로드/언로드 체크
	void CheckChunkLoadUnload();
    
	// 디스크 저장/로드
	void SaveChunkToDisk(const FIntVector& ChunkCoord);
	void LoadChunkFromDisk(const FIntVector& ChunkCoord);
};