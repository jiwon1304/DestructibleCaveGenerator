// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"
#include "ProceduralMeshComponent.h"
#include "Chunk/ChunkData.h"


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
	ChunkState = EChunkState::Modified;
	MarchingCubesGenerator = InMarchingCubesGenerator;
}

void ATerrainChunk::GenerateMesh(int32 LODLevel)
{
	if (!ChunkData || !MarchingCubesGenerator) return;

	CurrentLOD = LODLevel;

	// 이미 캐시된 메시가 있으면 재사용
	if (LODMeshCache.Contains(LODLevel))
	{
		const FMeshData& MeshData = LODMeshCache[LODLevel];
		ProceduralMesh->CreateMeshSection_LinearColor(0, MeshData.Vertices, MeshData.Triangles, MeshData.Normals, MeshData.UVs, MeshData.Colors, TArray<FProcMeshTangent>(), true);
		return;
	}

	// 메시 생성 (마칭 큐브 사용)
	FMeshData MeshData;
	MarchingCubesGenerator->GenerateMesh(ChunkData, ChunkCoordinate, LODLevel, MeshData);

	// 메시 적용
	ProceduralMesh->CreateMeshSection_LinearColor(0, MeshData.Vertices, MeshData.Triangles, MeshData.Normals, MeshData.UVs, MeshData.Colors, TArray<FProcMeshTangent>(), true);

	// 캐시 저장
	LODMeshCache.Add(LODLevel, MeshData);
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
	ChunkState = bActive ? EChunkState::Active : EChunkState::Inactive;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);
}

void ATerrainChunk::ResetChunk()
{
	ChunkData = nullptr;
	ChunkState = EChunkState::Inactive;
	LODMeshCache.Empty();
	ProceduralMesh->ClearAllMeshSections();
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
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

