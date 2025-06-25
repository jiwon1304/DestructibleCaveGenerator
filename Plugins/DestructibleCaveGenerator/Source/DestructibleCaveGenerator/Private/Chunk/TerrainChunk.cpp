// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"
#include "ProceduralMeshComponent.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"


// Sets default values
ATerrainChunk::ATerrainChunk()
{
	PrimaryActorTick.bCanEverTick = true;

	// 프로시저럴 메시 컴포넌트 생성 및 등록
	ProceduralMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ProceduralMesh"));
	RootComponent = ProceduralMesh;

	// 청크 데이터와 마칭 큐브 생성기는 nullptr로 초기화
	ChunkData = nullptr;
	MarchingCubesGenerator = nullptr;
}

// Called when the game starts or when spawned
void ATerrainChunk::BeginPlay()
{
	Super::BeginPlay();
}

void ATerrainChunk::InitializeChunk(const FIntVector& InChunkCoord, class UChunkData* InChunkData,
	class UMarchingCubes* InMarchingCubesGenerator)
{
	ChunkCoordinate = InChunkCoord;
	ChunkData = InChunkData;
	ChunkState = EChunkState::Unloaded;
	MarchingCubesGenerator = InMarchingCubesGenerator;

	ProceduralMesh->SetCastShadow(false);
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
}

void ATerrainChunk::PrepareMesh(int32 LODLevel)
{
	if (!ChunkData || !MarchingCubesGenerator) return;

	CurrentLOD = LODLevel;

	// 이미 캐시된 메시가 있으면 따로 생성하지 않음.
	if (LODMeshCache.Contains(LODLevel))
	{
		return;
	}

	// 마칭 큐브를 사용해서 메시를 생성
	FMeshData MeshData;
	MarchingCubesGenerator->GenerateMesh(ChunkData, ChunkCoordinate, LODLevel, MeshData);

	LODMeshCache.Add(LODLevel, MeshData);
}

void ATerrainChunk::GenerateMesh()
{
	if (!ChunkData || !MarchingCubesGenerator) return;

	if (!LODMeshCache.Contains(CurrentLOD))
	{
		UE_LOG(LogChunk, Error, TEXT("Chunk mesh data is not prepared before generating mesh."));
		return;
	}

	const FMeshData& MeshData = LODMeshCache[CurrentLOD];
	ProceduralMesh->CreateMeshSection_LinearColor(0, MeshData.Vertices, MeshData.Triangles, MeshData.Normals,
		MeshData.UVs, MeshData.Colors, TArray<FProcMeshTangent>(), true);
}

// void ATerrainChunk::ModifyVoxels(const FVector& LocalPosition, float Radius, bool bAdditive)
// {
// 	if (!ChunkData) return;
//
// 	// 청크 데이터의 복셀 값을 수정
// 	ChunkData->ModifyVoxels(LocalPosition, Radius, bAdditive);
//
// 	// 메시 재생성 (현재 LOD)
// 	GenerateMesh(CurrentLOD);
// }

void ATerrainChunk::SetActive(bool bActive)
{
	bActiveInGame = bActive;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);
}

/**
 * 청크와 메시 데이터를 빼고 액터를 비활성화 시킵니다.
 */
void ATerrainChunk::ResetChunk()
{
	ChunkData = nullptr;
	ChunkState = EChunkState::Unloaded;
	LODMeshCache.Empty();
	ProceduralMesh->ClearAllMeshSections();
	SetActive(false);
}

void ATerrainChunk::CleanupUnusedVertices()
{
}

void ATerrainChunk::DrawDebugData()
{
	for (int idx = 0; idx < ChunkData->VoxelArray.Num(); idx++)
	{
		FVector Coord = FVector(ChunkData->IndexToCoord(idx));
		Coord = Coord * GetActorRelativeScale3D() + GetActorLocation();

		float Density = ChunkData->VoxelArray[idx].Density;
		if (Density > 0.0f)
			DrawDebugPoint(GetWorld(), Coord, 10, FColor::Green);
		else
			DrawDebugPoint(GetWorld(), Coord, 10, FColor::Red);

	}
}

// Called every frame
void ATerrainChunk::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

