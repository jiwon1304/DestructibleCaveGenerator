// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/TerrainManager.h"

#include "MeshPaintVisualize.h"
#include "Chunk/ChunkPool.h"
#include "Core/ChunkManager.h"
#include "Core/ModifierManager.h"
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
}

// Called when the game starts or when spawned
void ATerrainManager::BeginPlay()
{
	Super::BeginPlay();

	if (ChunkManager)
	{
		ChunkManager->Initialize();
		ChunkManager->LoadInitialChunks(this->GetActorLocation(), NoiseGenerator);
	}
	if (ModifierManager)
	{
		ModifierManager->Initialize(this);
	}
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
	}

	// 매 프레임 청크 로드/언로드 체크
	CheckChunkLoadUnload();

	// 거리 기반 LOD 업데이트
	UpdateLOD();

	if (bDrawBounds)
	{
		DrawDebugBounds();
	}

	if (bDrawDebugPoint)
	{
		for (auto& Pair : ChunkManager->ActiveChunks)
		{
			Pair.Value->DrawDebugData();
		}
	}
	//ModifierManager->DigSphere(ReferenceLocation,300.0f,-1.0f);
}

/*void ATerrainManager::ModifyTerrain(const FVector& Location, float Radius, bool bAdditive)
{
	if (ChunkManager)
	{
		// 청크 내 지형 데이터 수정
		// 예시: ChunkManager->ModifyChunkTerrain(Location, Radius, bAdditive);
	}
}*/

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

void ATerrainManager::CheckChunkLoadUnload()
{
	if (ChunkManager)
	{
		// ReferenceLocation을 기준으로 렌더 거리 내/외 청크 로드/언로드
		ChunkManager->UpdateChunkStreaming(ReferenceLocation, NoiseGenerator);
	}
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
		ChunkManager->DrawDebugBounds(GetWorld(), FColor::Green, 10.f, 2.f);
	}
}
