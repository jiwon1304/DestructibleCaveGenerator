// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mesh/LODCalculator.h"
#include "Mesh/MarchingCubes.h"
#include "TerrainChunk.generated.h"

class ATerrainManager;
struct FChunkData;
class UMarchingCubes;
/**
 * 실제 월드에 배치되는 청크 액터
 * 메시는 ProceduralMesh, 데이터는 ChunkData에 들어 있습니다.
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UTerrainChunk : public UObject
{
	GENERATED_BODY()

public:
	UTerrainChunk();

	// 메시
	/*UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UProceduralMeshComponent* ProceduralMesh;*/

	// 청크 데이터 : ChunkCoordinate로 UChunkManager를 통해 접근할것
	// FChunkData* ChunkData;

	// 청크 좌표
	UPROPERTY(BlueprintReadOnly)
	FIntVector ChunkCoordinate;
	//청크 크기/위치 계산하려면 필요
	//다른 좋은 방법 있으면 추가
	int32 ChunkSize;
	float VoxelSize;
	FORCEINLINE FVector GetWorldOrigin() const
	{
		return FVector(ChunkCoordinate) * ChunkSize * VoxelSize;
	}
	// 현재 LOD 레벨
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentLOD = 0;

	// 청크 초기화
	void InitializeChunk(const FIntVector& InChunkCoord,const int32& InChunkSize,const float& InVoxelSize,UMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager);

	/**
	 * 메시에 이용될 데이터 (버텍스, 인덱스 등)을 생성합니다.
	 */
	void PrepareMesh(int32 LODLevel, const FChunkData& ChunkData);

	// 메시 생성
	//TUniquePtr<UE::Geometry::FMarchingCubes> Marcher;
	UE::Geometry::FMarchingCubes* Marcher;

	/**
	* Procedural Mesh에서 사용되는 메시를 생성합니다. Game Thread에서만 실행해야 합니다.
	* 현재 LOD를 기준으로 생성합니다.
	*/
	/*void GenerateMesh();
	void ClearMesh() const;*/
	// 청크 활성화/비활성화
	UFUNCTION(BlueprintCallable)
	void SetActive(bool bActive);

	// 청크 리셋 (풀링용)
	UFUNCTION(BlueprintCallable)
	void ResetChunk();

	//청크 재생성(수정 시 사용)
	//void RebuildLOD(int32 LODLevel, const FChunkData& ChunkData);

	//청크 변경 체크(ChunkManager에서 한 번에 처리)
	//두개를 Enum 등으로 State 표현하게 바꿀까
	
	UPROPERTY()
	bool bNeedsRebuild = false;
	UPROPERTY()
	bool bIsPreparing = false;
	
	void MarkRebuildNeeded();

	/**
	 *Material
	 */
	// 청크 메시 생성 시 사용될 매니저 참조
	TWeakObjectPtr<ATerrainManager> Manager;

	// MaterialType 별로 Chunk 고유 머티리얼 오버라이드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	TMap<uint8, UMaterialInterface*> OverrideMaterialMap;

	// MaterialType에 대응하는 머티리얼 반환
	UMaterialInterface* GetMaterial(uint8 MaterialType) const;

	int32 GetVerticesNum(int32 LODLevel=0) const;

private:
	// 마칭 큐브 생성기
	UPROPERTY()
	UMarchingCubes* MarchingCubesGenerator;

	// LOD별 메시 데이터 캐시
	UPROPERTY(VisibleAnywhere)
	TMap<int32, FMultiMeshData> LODMeshCache;

	// Lazy 정점 제거 타이머
	FTimerHandle VertexCleanupTimer;

	UPROPERTY(EditAnywhere)
	bool bActiveInGame = false;
public:
	FCriticalSection MeshDataLock;
public:
	// ATerrainChunk.h
	const FMultiMeshData* GetLODMeshData(int32 LODLevel) const;
	const FMultiMeshData* GetCurrentLODMeshData();
};
