// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "Core/TerrainManager.h"

#include "MaterialDomain.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Chunk/ChunkPool.h"
#include "Core/ChunkManager.h"
#include "Core/ModifierManager.h"
#include "Core/NoiseGenerator.h"
#include "Core/CavePresetManager.h"
#include "Core/Noise/CavePreset.h"
#include "Core/Noise/CavePreset_Cheese.h"
#include "Core/Noise/CavePreset_Spaghetti.h"
#include "Core/Noise/CavePreset_Noodle.h"
#include "Core/Noise/CavePreset_Pillar.h"
#include "Core/Scheduler/ChunkScheduler.h"
#include "Mesh/LODCalculator.h"

// Sets default values
ATerrainManager::ATerrainManager()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 컴포넌트 생성 및 초기화
	ChunkManager = CreateDefaultSubobject<UChunkManager>(TEXT("ChunkManager"));
	NoiseGenerator = CreateDefaultSubobject<UNoiseGenerator>(TEXT("NoiseGenerator"));
	LODCalculator = CreateDefaultSubobject<ULODCalculator>(TEXT("LODCalculator"));
	ModifierManager = CreateDefaultSubobject<UModifierManager>(TEXT("ModifierManager"));
	CavePresetManager = CreateDefaultSubobject<UCavePresetManager>(TEXT("CavePresetManager"));


	//Procedural 부착용
	//RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	/*TerrainMeshComponent = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMeshComponent"));
	SetRootComponent(TerrainMeshComponent);
	// 최적화 옵션 (선택)
	TerrainMeshComponent->SetCastShadow(false);

	// 최적화 옵션
	TerrainMeshComponent->bUseComplexAsSimpleCollision = false;
	TerrainMeshComponent->bUseAsyncCooking = true;
	TerrainMeshComponent->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.*/
}

ATerrainManager::~ATerrainManager()
{
	UE_LOG(LogChunk, Error, TEXT("~ATerrainManager"));
}

// Called when the game starts or when spawned
void ATerrainManager::BeginPlay()
{
	Super::BeginPlay();
	//AddToRoot();
	TimeBudgetState.Initialize(TimeBudgetConfig);
	if (MaterialList.IsEmpty())
	{
		MaterialList.Add(UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface));
	}
	// CavePreset 시스템 초기화
	InitializeCavePresetSystem();

	if (ChunkManager)
	{
		ChunkManager->Initialize(this);
		ChunkManager->LoadInitialChunks(this->GetActorLocation(), NoiseGenerator);
	}
	if (ModifierManager)
	{
		ModifierManager->Initialize(this);
	}
	if (NoiseGenerator)
	{
		NoiseGenerator->Initialize();
	}
	/*static ConstructorHelpers::FObjectFinder<UNiagaraSystem> DefaultParticleFinder(
	TEXT("/All/Plugins/DestructibleCaveGenerator/FX_ParticleTest.FX_ParticleTest"));
	if (DefaultParticleFinder.Succeeded())
	{
		DefaultDestructionParticle = DefaultParticleFinder.Object;
	}*/
	/*if (!RootComponent)
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
		SetRootComponent(RootComponent);
	}*/
	InitDestructionFX();
	/*// MaterialTypeToParticleMap 초기화
	for (uint8 Type = 0; Type < MaterialList.Num(); ++Type)
	{
		MaterialTypeToParticleMap.Add(Type, DefaultDestructionParticle);
	}*/
}

void ATerrainManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::EndPlay. Reason = %d"), (int32)EndPlayReason);
}

// Called every frame
void ATerrainManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 플레이어 위치 업데이트
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* PlayerPawn = PlayerController->GetPawn())
		{
			ReferenceLocation = PlayerPawn->GetActorLocation();
		}
		const FVector CamLoc = PlayerController->PlayerCameraManager->GetCameraLocation();
		const FVector CamForward = PlayerController->PlayerCameraManager->GetActorForwardVector();
		//ChunkManager->ChunkScheduler->UpdateCameraInfo(CamLoc, CamForward);
		ChunkManager->ChunkScheduler->UpdateCameraViewProjection(GetWorld());
	}

	// CavePresetManager 블렌딩 업데이트
	if (CavePresetManager)
	{
		CavePresetManager->TickBlending(DeltaTime);
	}
	//미완료 파괴 처리
	ModifierManager->Tick(DeltaTime);
	// 청크 재생성 처리
	ProcessChunkRegeneration();

	ChunkManager->ProcessChunks();

	ChunkManager->UpdateChunkStreaming(ReferenceLocation, NoiseGenerator);

	// 거리 기반 LOD 업데이트
	UpdateLOD();

	if (bLogTimeBudget)TimeBudgetState.LogSectionTimes();
	if (bDrawBounds)
	{
		DrawDebugBounds();
	}
	if (bDrawDebugPoint)
	{
		DrawDebugPoints();
	}
	if (bDrawDebugGradient)
	{
		DrawDebugGradients();
	}
	//FlushDestructionFX();
}

void ATerrainManager::UpdateLOD()
{
	// if (ChunkManager && LODCalculator)
	// {
	// 	for (ATerrainChunk* Chunk : ChunkManager->ChunkPool->RentedChunks)
	// 	{
	// 		// 메시를 새로 생성 필요
	// 		if (Chunk->ChunkState == EChunkState::LoadingMesh)
	// 		{
	// 			Chunk->PrepareMesh(Chunk->CurrentLOD);
	// 			Chunk->GenerateMesh();
	// 			Chunk->ChunkState = EChunkState::Loaded;
	// 		}
	// 	}
	// 	// 거리 기반으로 LOD 계산 및 적용
	// 	// 예시: ChunkManager->UpdateChunksLOD(ReferenceLocation, RenderDistance, LODCalculator);
	// }
}

void ATerrainManager::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	check(ChunkManager); // 필수 컴포넌트 누락 확인
	check(NoiseGenerator);
	check(LODCalculator);
	check(ModifierManager);
	check(CavePresetManager);
}

void ATerrainManager::SaveChunkToDisk(const FIntVector& ChunkCoord)
{
	if (ChunkManager)
	{
		// 특정 청크를 디스크에 저장
		// 예시: ChunkManager->SaveChunkData(ChunkCoord);
	}
}

void ATerrainManager::LoadChunkFromDisk(const FIntVector& ChunkCoord)
{
	if (ChunkManager)
	{
		// 디스크에서 청크 데이터 로드
		// 예시: ChunkManager->LoadChunkData(ChunkCoord);
	}
}

void ATerrainManager::DrawDebugBounds()
{
	if (ChunkManager)
	{
		ChunkManager->DrawDebugBounds(GetWorld(), FColor::Green);
	}
}

void ATerrainManager::DrawDebugPoints()
{
	if (ChunkManager)
	{
		ChunkManager->DrawDebugPoints(GetWorld(), PointSamplingStride, MaterialTypeForDebug, IsoSurfaceLevelForDebug);
	}
}

void ATerrainManager::DrawDebugGradients()
{
	if (ChunkManager)
	{
		ChunkManager->DrawDebugGradients(GetWorld(), GradientSamplingStride);
	}
}

UMaterialInterface* ATerrainManager::GetMaterial(uint8 Type) const
{
	return MaterialList.IsValidIndex(Type)
		       ? MaterialList[Type]
		       : UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface);
}

// === CavePreset 시스템 구현 ===

void ATerrainManager::InitializeCavePresetSystem()
{
	if (!CavePresetManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::InitializeCavePresetSystem - CavePresetManager is null"));
		return;
	}

	// CavePresetManager와 NoiseGenerator 연결
	if (NoiseGenerator)
	{
		NoiseGenerator->SetCavePresetManager(CavePresetManager);
		NoiseGenerator->SetMaterials(MaterialList);
		UE_LOG(LogTemp, Log,
		       TEXT("ATerrainManager::InitializeCavePresetSystem - Connected CavePresetManager to NoiseGenerator"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::InitializeCavePresetSystem - NoiseGenerator is null"));
	}

	// 이벤트 바인딩
	CavePresetManager->OnCavePresetChanged.AddDynamic(this, &ATerrainManager::OnCavePresetChanged);

	// 기본 프리셋 로드
	if (bAutoLoadDefaultPresets)
	{
		LoadDefaultPresets();
	}

	UE_LOG(LogTemp, Log, TEXT("ATerrainManager::InitializeCavePresetSystem - CavePreset system initialized"));
}

void ATerrainManager::LoadDefaultPresets()
{
	if (!CavePresetManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::LoadDefaultPresets - CavePresetManager is null"));
		return;
	}

	// 기본 프리셋 클래스들 등록
	DefaultPresetClasses.Add(TEXT("Cheese"), UCavePreset_Cheese::StaticClass());
	DefaultPresetClasses.Add(TEXT("Spaghetti"), UCavePreset_Spaghetti::StaticClass());
	DefaultPresetClasses.Add(TEXT("Noodle"), UCavePreset_Noodle::StaticClass());
	DefaultPresetClasses.Add(TEXT("Pillar"), UCavePreset_Pillar::StaticClass());

	// 클래스에서 프리셋 인스턴스 생성
	int32 LoadedPresetCount = 0;
	UCavePreset* FirstLoadedPreset = nullptr;

	for (const auto& PresetPair : DefaultPresetClasses)
	{
		if (PresetPair.Value)
		{
			UCavePreset* PresetInstance = CreateCavePresetFromClass(PresetPair.Value);
			if (PresetInstance)
			{
				CavePresetManager->AddPreset(PresetPair.Key, PresetInstance);
				UE_LOG(LogTemp, Log, TEXT("ATerrainManager::LoadDefaultPresets - Loaded preset '%s'"),
				       *PresetPair.Key.ToString());

				// 첫 번째로 로드된 프리셋을 기억
				if (!FirstLoadedPreset)
				{
					FirstLoadedPreset = PresetInstance;
				}
				LoadedPresetCount++;
			}
			else
			{
				UE_LOG(LogTemp, Warning,
				       TEXT("ATerrainManager::LoadDefaultPresets - Failed to create preset instance for '%s'"),
				       *PresetPair.Key.ToString());
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::LoadDefaultPresets - Invalid preset class for '%s'"),
			       *PresetPair.Key.ToString());
		}
	}

	// 프리셋이 하나라도 로드되었으면 첫 번째 프리셋을 ActivePreset으로 자동 설정
	if (LoadedPresetCount > 0 && FirstLoadedPreset)
	{
		CavePresetManager->SetActiveCavePreset(FirstLoadedPreset, false); // 블렌딩 없이 즉시 설정
		UE_LOG(LogTemp, Log,
		       TEXT(
			       "ATerrainManager::LoadDefaultPresets - Auto-set ActivePreset to first loaded preset. Total loaded: %d"
		       ), LoadedPresetCount);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::LoadDefaultPresets - No presets were loaded successfully"));
	}
}

void ATerrainManager::SetCavePreset(UCavePreset* NewPreset, bool bBlendTransition)
{
	if (CavePresetManager)
	{
		CavePresetManager->SetActiveCavePreset(NewPreset, bBlendTransition);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::SetCavePreset - CavePresetManager is null"));
	}
}

void ATerrainManager::SetCavePresetByName(FName PresetName, bool bBlendTransition)
{
	if (CavePresetManager)
	{
		CavePresetManager->SetActiveCavePresetByName(PresetName, bBlendTransition);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::SetCavePresetByName - CavePresetManager is null"));
	}
}

UCavePreset* ATerrainManager::GetCurrentCavePreset() const
{
	return CavePresetManager ? CavePresetManager->GetActiveCavePreset() : nullptr;
}

TArray<FName> ATerrainManager::GetAvailableCavePresets() const
{
	return CavePresetManager ? CavePresetManager->GetAvailablePresetNames() : TArray<FName>();
}

void ATerrainManager::SetNoiseGenerationMode(ENoiseGenerationMode Mode)
{
	if (NoiseGenerator)
	{
		NoiseGenerator->SetGenerationMode(Mode);
		UE_LOG(LogTemp, Log, TEXT("ATerrainManager::SetNoiseGenerationMode - Set to %d"), (int32)Mode);

		// 모드 변경 시 지형 새로고침
		RefreshTerrain(true);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::SetNoiseGenerationMode - NoiseGenerator is null"));
	}
}

ENoiseGenerationMode ATerrainManager::GetNoiseGenerationMode() const
{
	return NoiseGenerator ? NoiseGenerator->GenerationMode : ENoiseGenerationMode::CavePresets;
}

void ATerrainManager::RefreshTerrain(bool bForceRegeneration)
{
	if (!ChunkManager || !ChunkManager->ChunkPool)
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainManager::RefreshTerrain - ChunkManager or ChunkPool is null"));
		return;
	}

	if (bForceRegeneration)
	{
		// 모든 활성화된 청크들을 재생성 대상으로 마킹
		TArray<FIntVector> AllChunks;
		for (ATerrainChunk* Chunk : ChunkManager->ChunkPool->GetRentedChunks())
		{
			if (Chunk)
			{
				AllChunks.Add(Chunk->ChunkCoordinate);
			}
		}

		MarkChunksForRegeneration(AllChunks);
		UE_LOG(LogTemp, Log, TEXT("ATerrainManager::RefreshTerrain - Marked %d chunks for regeneration"),
		       AllChunks.Num());
	}
}

void ATerrainManager::RefreshChunksInRadius(const FVector& Center, float Radius)
{
	if (!ChunkManager)
	{
		return;
	}

	TArray<FIntVector> ChunksToRefresh;
	const float ChunkSize = 32.0f * 100.0f; // 청크 크기 (cm)
	const int32 ChunkRadius = FMath::CeilToInt(Radius / ChunkSize);

	FIntVector CenterChunk = FIntVector(
		FMath::FloorToInt(Center.X / ChunkSize),
		FMath::FloorToInt(Center.Y / ChunkSize),
		FMath::FloorToInt(Center.Z / ChunkSize)
	);

	// 영향 받는 청크들 수집
	for (int32 x = -ChunkRadius; x <= ChunkRadius; ++x)
	{
		for (int32 y = -ChunkRadius; y <= ChunkRadius; ++y)
		{
			for (int32 z = -ChunkRadius; z <= ChunkRadius; ++z)
			{
				FIntVector ChunkCoord = CenterChunk + FIntVector(x, y, z);
				FVector ChunkCenter = FVector(ChunkCoord) * ChunkSize + FVector(ChunkSize * 0.5f);

				if (FVector::Dist(Center, ChunkCenter) <= Radius)
				{
					ChunksToRefresh.Add(ChunkCoord);
				}
			}
		}
	}

	MarkChunksForRegeneration(ChunksToRefresh);
	UE_LOG(LogTemp, Log, TEXT("ATerrainManager::RefreshChunksInRadius - Marked %d chunks for regeneration"),
	       ChunksToRefresh.Num());
}

void ATerrainManager::RefreshChunksInBounds(const FBox& Bounds)
{
	if (!ChunkManager)
	{
		return;
	}

	TArray<FIntVector> ChunksToRefresh;
	const float ChunkSize = 32.0f * 100.0f;

	FIntVector MinChunk = FIntVector(
		FMath::FloorToInt(Bounds.Min.X / ChunkSize),
		FMath::FloorToInt(Bounds.Min.Y / ChunkSize),
		FMath::FloorToInt(Bounds.Min.Z / ChunkSize)
	);

	FIntVector MaxChunk = FIntVector(
		FMath::CeilToInt(Bounds.Max.X / ChunkSize),
		FMath::CeilToInt(Bounds.Max.Y / ChunkSize),
		FMath::CeilToInt(Bounds.Max.Z / ChunkSize)
	);

	for (int32 x = MinChunk.X; x <= MaxChunk.X; ++x)
	{
		for (int32 y = MinChunk.Y; y <= MaxChunk.Y; ++y)
		{
			for (int32 z = MinChunk.Z; z <= MaxChunk.Z; ++z)
			{
				ChunksToRefresh.Add(FIntVector(x, y, z));
			}
		}
	}

	MarkChunksForRegeneration(ChunksToRefresh);
	UE_LOG(LogTemp, Log, TEXT("ATerrainManager::RefreshChunksInBounds - Marked %d chunks for regeneration"),
	       ChunksToRefresh.Num());
}

void ATerrainManager::AddCavePreset(FName PresetName, UCavePreset* Preset)
{
	if (CavePresetManager)
	{
		CavePresetManager->AddPreset(PresetName, Preset);
	}
}

UCavePreset* ATerrainManager::CreateCavePresetFromClass(TSubclassOf<UCavePreset> PresetClass)
{
	if (!PresetClass)
	{
		return nullptr;
	}

	UCavePreset* NewPreset = NewObject<UCavePreset>(this, PresetClass);
	UE_LOG(LogTemp, Warning, TEXT("[Preset] CreateCavePresetFromClass: PresetClass=%s, NewPresetClass=%s"),
	       *PresetClass->GetName(),
	       *NewPreset->GetClass()->GetName());
	return NewPreset;
}

void ATerrainManager::OnCavePresetChanged(UCavePreset* NewPreset)
{
	UE_LOG(LogTemp, Log, TEXT("ATerrainManager::OnCavePresetChanged - Preset changed to %s"),
	       NewPreset ? *NewPreset->GetName() : TEXT("None"));

	// 프리셋 변경 시 지형 새로고침
	RefreshTerrain(true);
}

void ATerrainManager::MarkChunksForRegeneration(const TArray<FIntVector>& ChunkCoords)
{
	for (const FIntVector& ChunkCoord : ChunkCoords)
	{
		ChunksToRegenerate.Add(ChunkCoord);
	}

	UE_LOG(LogTemp, Log, TEXT("ATerrainManager::MarkChunksForRegeneration - Added %d chunks to regeneration queue"),
	       ChunkCoords.Num());
}

void ATerrainManager::ProcessChunkRegeneration()
{
	if (ChunksToRegenerate.Num() == 0 || !ChunkManager)
	{
		return;
	}

	// 프레임당 최대 처리 개수 제한
	constexpr int32 MaxChunksPerFrame = 3;
	int32 ProcessedCount = 0;

	TArray<FIntVector> ProcessedChunks;
	for (auto It = ChunksToRegenerate.CreateIterator(); It && ProcessedCount < MaxChunksPerFrame; ++It)
	{
		FIntVector ChunkCoord = *It;

		// 청크 재생성 (실제 ChunkManager 인터페이스에 따라 구현)
		// ChunkManager->ForceReloadChunk(ChunkCoord, NoiseGenerator);
		ProcessedChunks.Add(ChunkCoord);

		It.RemoveCurrent();
		++ProcessedCount;
	}

	if (ProcessedChunks.Num() > 0)
	{
		OnTerrainRefreshed.Broadcast(ProcessedChunks);
		UE_LOG(LogTemp, Log, TEXT("ATerrainManager::ProcessChunkRegeneration - Processed %d chunks"),
		       ProcessedChunks.Num());
	}
}

/*void ATerrainManager::SpawnDestructionParticle(uint8 MaterialType, const FVector& Location/*, const FVector& Velocity#1#)
{
	if (!MaterialTypeToParticleMap.Find(MaterialType) || !MaterialTypeToParticleMap[MaterialType])
		return;

	UNiagaraSystem* NiagaraFX = MaterialTypeToParticleMap[MaterialType];
	UMaterialInterface* Mat = MaterialList.IsValidIndex(MaterialType) ? MaterialList[MaterialType] : nullptr;

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		NiagaraFX,
		Location,
		FRotator::ZeroRotator,
		FVector(1.f),
		true,  // AutoDestroy
		true,  // AutoActivate
		ENCPoolMethod::None,
		true   // PreCullCheck
	);

	if (NiagaraComp && Mat)
	{
		NiagaraComp->SetVariableMaterial(FName("User.ChunkMaterial"), Mat);
		//NiagaraComp->SetVariableVec3(FName("User.Velocity"), Velocity); // 필요 시
	}
}*/
void ATerrainManager::InitDestructionFX()
{
	for (uint8 i = 0; i < MaterialList.Num(); ++i)
	{
		if (!DefaultDestructionSystem) continue;


		/*UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			DefaultDestructionSystem,
			GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			false);*/
		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			DefaultDestructionSystem,
			GetActorLocation(),
			GetActorRotation()
		);

		if (NiagaraComp)
		{
			//NiagaraComp->SetAutoActivate(false);
			NiagaraComp->SetVariableMaterial(FName("User.ChunkMaterial"), MaterialList[i]);
			NiagaraEmitters.Add(i, NiagaraComp);
		}
	}
}

/*void ATerrainManager::QueueDestructionFX(uint8 MaterialType, const FVector& WorldPos)
{
	MaterialDestructionPositions.FindOrAdd(MaterialType).Add(WorldPos);
}

void ATerrainManager::FlushDestructionFX()
{
	for (auto& Pair : MaterialDestructionPositions)
	{
		if (Pair.Value.IsEmpty())continue;
		uint8 MatType = Pair.Key;
		TArray<FVector>& Locations = Pair.Value;

		if (UNiagaraComponent* NiagaraComp = NiagaraEmitters.FindRef(MatType))
		{
			NiagaraComp->SetVariableInt("User.SpawnCount",Locations.Num()/100);
			UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(
				NiagaraComp, "User.ExplosionLocations", Locations);
			FVector Center = ReferenceLocation;
			FVector Offset = FVector(100,100,100);
			NiagaraComp->SetSystemFixedBounds(FBox(Center-Offset,Center+Offset));
			NiagaraComp->Activate(true); // Burst 발생
		}
	}

	MaterialDestructionPositions.Reset(); // 다음 틱을 위해 초기화
}*/
void ATerrainManager::TriggerDestructionFXImmediate(uint8 MaterialType, const TArray<FVector>& Locations,const int SpawnCount)
{
	if (!Locations.Num()||SpawnCount<=0)
		return;

	if (UNiagaraComponent* NiagaraComp = NiagaraEmitters.FindRef(MaterialType))
	{
		// Niagara 변수 설정
		NiagaraComp->SetVariableInt("User.SpawnCount", SpawnCount==0?Locations.Num():SpawnCount); // 또는 다른 비율

		UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(
			NiagaraComp, "User.ExplosionLocations", Locations);

		// Bound 업데이트
		FBox Bounds(ForceInitToZero);
		for (const FVector& Pos : Locations)
		{
			Bounds += Pos;
		}
		if (Bounds.IsValid)
		{
			FVector Center = Bounds.GetCenter();
			FVector Extent = Bounds.GetExtent() + FVector(50.f); // 약간의 여유
			NiagaraComp->SetSystemFixedBounds(FBox(Center - Extent, Center + Extent));
		}

		// Burst
		NiagaraComp->Activate(true);
	}
}
