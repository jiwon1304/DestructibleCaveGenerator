// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/NoiseGenerator.h"
#include "Scheduler/TimeBudgetSystem.h"
#include "TerrainManager.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class ATerrainChunk;
class UCavePreset;

UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API ATerrainManager : public AActor
{
	GENERATED_BODY()

public:
	ATerrainManager();
	~ATerrainManager();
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
	UFUNCTION(BlueprintCallable)
	UModifierManager* GetModifierManager() const { return ModifierManager; }
	UPROPERTY(EditAnywhere, Category = "Performance|TimeBudget")
	FTimeBudgetConfig TimeBudgetConfig;

	FTimeBudgetState TimeBudgetState;


	//파티클 관련 코드, 추후 별도 매니저로 이동
	// 파티클용 Niagara 매핑
	/*
	UPROPERTY(EditAnywhere, Category = "Destruction|Particles")
	TMap<uint8, UNiagaraSystem*> MaterialTypeToParticleMap;

	// 디폴트 파티클 시스템 (FX_ParticleTest)
	UPROPERTY(EditAnywhere, Category = "Destruction|Particles")
	UNiagaraSystem* DefaultDestructionParticle;
	
	UFUNCTION(BlueprintCallable, Category = "Destruction|Particles")
	void SpawnDestructionParticle(uint8 MaterialType, const FVector& Location/*, const FVector& Velocity = FVector::ZeroVector#1#);
	*/
	// Niagara 시스템 기본값
	UPROPERTY(EditAnywhere, Category = "Destruction FX")
	UNiagaraSystem* DefaultDestructionSystem;

	// 머티리얼 타입별 NiagaraComponent 맵
	UPROPERTY()
	TMap<uint8, UNiagaraComponent*> NiagaraEmitters;

	// 머티리얼 타입별 파괴 위치 큐
	TMap<uint8, TArray<FVector>> MaterialDestructionPositions;
private:
	void InitDestructionFX();

	/*UFUNCTION(BlueprintCallable, Category = "DestructionFX")
	void QueueDestructionFX(uint8 MaterialType, const FVector& WorldPos);
private:
	void FlushDestructionFX();*/
public:
	UFUNCTION(BlueprintCallable, Category = "DestructionFX")
	void TriggerDestructionFXImmediate(uint8 MaterialType, const TArray<FVector>& Locations,const int SpawnCount=0);

public:
	
	// === 새로운 CavePreset 시스템 ===
	
	/** CavePreset 관리자 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cave System")
	class UCavePresetManager* CavePresetManager;

	// === 기본 프리셋 라이브러리 ===
	
	/** 기본 프리셋 클래스들 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave System")
	TMap<FName, TSubclassOf<class UCavePreset>> DefaultPresetClasses;

	/** 시작 시 기본 프리셋들을 자동으로 로드할지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave System")
	bool bAutoLoadDefaultPresets = true;

	// 참조 위치 (플레이어 위치)
	FVector ReferenceLocation;

	// === Blueprint 인터페이스 ===
	//나중에 다른 정보나 배열로 바꿀 수 있음
	//Chunk 등에서 카메라 기반으로 처리할 때 사용
	UPROPERTY()
	APlayerCameraManager* CachedCameraManager;
	
	/** CavePreset 설정 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void SetCavePreset(class UCavePreset* NewPreset, bool bBlendTransition = true);

	/** 이름으로 CavePreset 설정 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void SetCavePresetByName(FName PresetName, bool bBlendTransition = true);

	/** 현재 CavePreset 반환 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	class UCavePreset* GetCurrentCavePreset() const;

	/** 사용 가능한 CavePreset 목록 반환 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	TArray<FName> GetAvailableCavePresets() const;

	/** 노이즈 생성 모드 설정 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void SetNoiseGenerationMode(ENoiseGenerationMode Mode);

	/** 노이즈 생성 모드 반환 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	ENoiseGenerationMode GetNoiseGenerationMode() const;

	// === 런타임 지형 갱신 ===
	
	/** 지형 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshTerrain(bool bForceRegeneration = false);

	/** 특정 범위 내 청크들 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshChunksInRadius(const FVector& Center, float Radius);

	/** 특정 영역 내 청크들 새로고침 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void RefreshChunksInBounds(const FBox& Bounds);

	// === 프리셋 관리 ===
	
	/** CavePreset 추가 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	void AddCavePreset(FName PresetName, class UCavePreset* Preset);

	/** 클래스에서 CavePreset 생성 */
	UFUNCTION(BlueprintCallable, Category = "Cave System")
	class UCavePreset* CreateCavePresetFromClass(TSubclassOf<class UCavePreset> PresetClass);

	// 거리 기반 LOD 업데이트
	// 메시 생성 및 로드
	UFUNCTION(BlueprintCallable)
	void UpdateLOD();

	UPROPERTY(EditAnywhere)
	bool bDrawDebugPoint = false;

	UPROPERTY(EditAnywhere)
	bool bDrawDebugGradient = false;

	UPROPERTY(EditAnywhere)
	int PointSamplingStride = 4;

	UPROPERTY(EditAnywhere)
	int GradientSamplingStride = 4;
	
	UPROPERTY(EditAnywhere)
	bool bDrawBounds = false;
	UPROPERTY(EditAnywhere)
	bool bLogTimeBudget = false;
	// === 이벤트 ===
	
	/** 지형 새로고침 시 호출되는 이벤트 */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTerrainRefreshed, const TArray<FIntVector>&, RefreshedChunks);
	UPROPERTY(BlueprintAssignable)
	FOnTerrainRefreshed OnTerrainRefreshed;
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;;

	virtual void Tick(float DeltaTime) override;
	virtual void PostInitializeComponents()override;

private:
	// === 초기화 ===
	
	/** CavePreset 시스템 초기화 */
	void InitializeCavePresetSystem();
	
	/** 기본 프리셋들 로드 */
	void LoadDefaultPresets();

	// === 이벤트 핸들러 ===
	
	/** CavePreset 변경 시 호출 */
	UFUNCTION()
	void OnCavePresetChanged(class UCavePreset* NewPreset);

	// === 청크 재생성 관련 ===
	
	/** 재생성이 필요한 청크들 */
	TSet<FIntVector> ChunksToRegenerate;
	
	/** 청크 재생성 처리 */
	void ProcessChunkRegeneration();
	
	/** 청크들을 재생성 대상으로 마킹 */
	void MarkChunksForRegeneration(const TArray<FIntVector>& ChunkCoords);

	// === 기존 메서드들 ===
	
	/** 디스크 저장/로드 */
	void SaveChunkToDisk(const FIntVector& ChunkCoord);
	void LoadChunkFromDisk(const FIntVector& ChunkCoord);
	
	/** 디버그 드로잉 */
	void DrawDebugBounds();
	void DrawDebugPoints();
	void DrawDebugGradients();
public:
	//UPROPERTY(EditDefaultsOnly)
	UPROPERTY(EditAnywhere)
	TArray<UMaterialInterface*> MaterialList;

	UMaterialInterface* GetMaterial(uint8 Type) const;
};