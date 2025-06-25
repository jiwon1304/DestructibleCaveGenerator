// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Chunk/TerrainChunk.h"
#include "Misc/SpinLock.h"
#include "ChunkPool.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UChunkPool : public UObject
{
	GENERATED_BODY()

public:
	UChunkPool();

	// 풀 크기 제한
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = 10))
	int32 MaxPoolSize = 100;

	// 풀 초기화
	UFUNCTION(BlueprintCallable)
	void InitializePool(int32 InitialSize, TSubclassOf<ATerrainChunk> InChunkClass);

	// 풀 정리
	UFUNCTION(BlueprintCallable)
	void CleanupPool();

	// 청크 대여/반납
	UFUNCTION(BlueprintCallable)
	class ATerrainChunk* RentChunk();
    
	UFUNCTION(BlueprintCallable)
	void ReturnChunk(class ATerrainChunk* Chunk);

private:
	// 청크 풀
	UPROPERTY()
	TArray<class ATerrainChunk*> ReturnedChunks;

	// 사용 중인 청크
	UPROPERTY()
	TArray<class ATerrainChunk*> RentedChunks;
	
	// 청크 클래스
	UPROPERTY()
	TSubclassOf<ATerrainChunk> ChunkClass;

	/**
	 * 새 청크를 생성합니다. Pool에 넣지는 않습니다.
	 * @return 초기화가 되지 않은 청크입니다.
	 */
	ATerrainChunk* CreateNewChunk() const;

	UE::FSpinLock PoolLock;
};