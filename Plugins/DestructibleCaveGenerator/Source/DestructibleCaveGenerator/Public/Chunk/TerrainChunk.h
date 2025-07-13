// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mesh/LODCalculator.h"
#include "Mesh/MarchingCubes.h"
#include "TerrainChunk.generated.h"

class ATerrainManager;
struct FChunkData;
struct FMarchingCubes;
UENUM(BlueprintType)
enum class ETerrainChunkState : uint8
{
	//언로드됨. Fill 등 태스크 없는 놈들 언로드해야 하는데 어케하지
	Unloaded UMETA(DisplayName = "Unloaded"),
	//풀에서 가져온 직후
	Idle UMETA(DisplayName = "Idle"),
	//채우기 전
	NeedsFill UMETA(DisplayName = "NeedsFill"),
	//노이즈 넣는중, 다른 작업 하면 절대 안됨
	Filling UMETA(DisplayName = "Filling"),
	//변경된 상태. 해당 상태일 때 LoadAndUnload에서 수집하여 NeedsPrepare로 상태 변경하여 넘겨줌
	Modified UMETA(DisplayName = "Modified"),
	//Filling 종료시, 혹은 메시 변경 시 진입
	NeedsPrepare UMETA(DisplayName = "NeedsPrepare"),
	//태스크에서 prepare를 할 때 사용 예정.
	//두 Prepare 간 PrepareTaskGeneration 비교
	Preparing UMETA(DisplayName = "Preparing"),
	//Preparing 종료 시 진입
	NeedsUpload UMETA(DisplayName = "NeedsUpload"),
	//어짜피 GameThread에서 진행되어 의미는 없지만 업로드 중일 때
	Uploading UMETA(DisplayName = "Uploading"),
	//전부 완료된 상태
	Complete UMETA(DisplayName = "Complete")
};
/**
 * 실제 월드에 배치되는 청크 액터
 * 메시는 ProceduralMesh, 데이터는 ChunkData에 들어 있습니다.
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainChunk : public AActor
{
	GENERATED_BODY()

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	//ETerrainChunkState ChunkState = ETerrainChunkState::Idle;
	std::atomic<ETerrainChunkState> ChunkState = ETerrainChunkState::Idle;
public:
	ETerrainChunkState GetChunkState() const { return ChunkState; }
	void SetChunkState(ETerrainChunkState NewState) { ChunkState = NewState; }
	ATerrainChunk();

	// 메시
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UCustomProceduralMeshComponent* ProceduralMesh;

	// 청크 데이터 : ChunkCoordinate로 UChunkManager를 통해 접근할것
	// FChunkData* ChunkData;

	// 청크 좌표
	UPROPERTY(BlueprintReadOnly)
	FIntVector ChunkCoordinate;
	// 현재 LOD 레벨
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentLOD = 0;

	// 청크 초기화
	void InitializeChunk(const FIntVector& InChunkCoord, FCaveMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager,const FVector& InLocation, const FVector& InScale);

	/**
	 * 메시에 이용될 데이터 (버텍스, 인덱스 등)을 생성합니다.
	 */
	std::atomic<int32> PrepareTaskGeneration = 0; // 증가하는 generation
	void PrepareMesh(int32 LODLevel, const FChunkData* ChunkData);

	/**
	* Procedural Mesh에서 사용되는 메시를 생성합니다. Game Thread에서만 실행해야 합니다.
	* 현재 LOD를 기준으로 생성합니다.
	*/
	/*void GenerateMesh();
	void ClearMesh() const;*/
	void UploadMesh(bool bEnableWireframe=false);
	void ClearMesh();
	// 청크 활성화/비활성화
	UFUNCTION(BlueprintCallable)
	void SetActive(bool bActive);

	// 청크 리셋 (풀링용)
	UFUNCTION(BlueprintCallable)
	void ResetChunk();

	//청크 재생성(수정 시 사용)
	//void RebuildLOD(int32 LODLevel, const FChunkData& ChunkData);

	/**
	 *Material
	 */
	// 청크 메시 생성 시 사용될 매니저 참조
	UPROPERTY()
	//ATerrainManager* Manager=nullptr;
	TWeakObjectPtr<ATerrainManager> Manager=nullptr;

	// MaterialType 별로 Chunk 고유 머티리얼 오버라이드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	TMap<uint8, UMaterialInterface*> OverrideMaterialMap;

	// MaterialType에 대응하는 머티리얼 반환
	UMaterialInterface* GetMaterial(uint8 MaterialType) const;

	int32 GetVerticesNum(int32 LODLevel=0) const;

private:
	// 마칭 큐브 생성기
	FCaveMarchingCubes* MarchingCubesGenerator;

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
