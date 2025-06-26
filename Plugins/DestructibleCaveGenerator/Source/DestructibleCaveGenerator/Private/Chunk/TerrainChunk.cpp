// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"
#include "ProceduralMeshComponent.h"
#include "ProfileTimerSubsystem.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"
#include "Generators/MarchingCubes.h"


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

	// 최적화 옵션 (선택)
	ProceduralMesh->SetCastShadow(false);

	// 최적화 옵션
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
	ProceduralMesh->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.

	PrimaryActorTick.bCanEverTick = false;
	SetActorTickEnabled(false);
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
	//MarchingCubesGenerator->GenerateMesh(ChunkData, ChunkCoordinate, LODLevel, MeshData);
	// 개별 보유 Marcher 사용 (생성자는 생성 시점에 초기화되어야 함)
	//if (!Marcher.IsValid())
	if (!Marcher)
	{
		Marcher = new UE::Geometry::FMarchingCubes();
		//Marcher = MakeUnique<UE::Geometry::FMarchingCubes>();
	}

	//Marcher->Clear(); // 이전 결과가 있을 수 있으니 초기화
	//PROFILE_BEGIN("GenMesh")
	//1. 직진만 하는데 한 오브젝트에서 2번 호출될 수 있는지 확인
	//2. 공유데이터 여부 확인
	Marcher->Reset();
	UMarchingCubes::GenerateMeshCPU(*Marcher,ChunkData,LODLevel,MeshData);
	Marcher->Reset();
	//MarchingCubesGenerator->GenerateMesh(ChunkData,ChunkCoordinate, LODLevel, MeshData);
	LODMeshCache.Add(LODLevel, MeshData);
	//PROFILE_END("GenMesh")

}
void ATerrainChunk::GenerateMesh()
{
	if (!ChunkData || !MarchingCubesGenerator) return;

	if (!LODMeshCache.Contains(CurrentLOD))
	{
		UE_LOG(LogChunk, Error, TEXT("Chunk mesh data is not prepared before generating mesh."));
		return;
	}
	PROFILE_BEGIN("GenMesh")
	const FMeshData& MeshData = LODMeshCache[CurrentLOD];
	ProceduralMesh->CreateMeshSection_LinearColor(0, MeshData.Vertices, MeshData.Triangles, MeshData.Normals,
		MeshData.UVs, MeshData.Colors, TArray<FProcMeshTangent>(), true);
	PROFILE_END("GenMesh")
}
/*void ATerrainChunk::GenerateMesh(int32 LODLevel, bool bUseGPU)
{
	if (!ChunkData) return;
	CurrentLOD = LODLevel;

	// 캐시가 있으면 바로 사용
	if (LODMeshCache.Contains(LODLevel))
	{
		const FMeshData& Cached = LODMeshCache[LODLevel];
		ProceduralMesh->CreateMeshSection_LinearColor(0, Cached.Vertices, Cached.Triangles, Cached.Normals, Cached.UVs, Cached.Colors, TArray<FProcMeshTangent>(), true);
		return;
	}

	// 메시 생성
	FMeshData MeshData;

	if (bUseGPU)
	{
		// 전역 GPU Generator 사용 (싱글톤 또는 GameInstance에서 관리)
		MeshData = MarchingCubesGenerator->GenerateMeshGPU(ChunkData, LODLevel);
	}
	else
	{
		// 개별 보유 Marcher 사용 (생성자는 생성 시점에 초기화되어야 함)
		//if (!Marcher.IsValid())
		if (!Marcher)
		{
			Marcher = new UE::Geometry::FMarchingCubes();
			//Marcher = MakeUnique<UE::Geometry::FMarchingCubes>();
		}

		//Marcher->Clear(); // 이전 결과가 있을 수 있으니 초기화
		UMarchingCubes::GenerateMeshCPU(*Marcher,ChunkData,LODLevel,MeshData);
		//MarchingCubesGenerator->GenerateMesh(ChunkData,ChunkCoordinate, LODLevel, MeshData);
		//MarchingCubesUtils::GenerateMeshCPU(*Marcher, ChunkData, ChunkCoordinate, LODLevel, MeshData); // 또는 멤버 함수
	}
	/*UE_LOG(LogTemp, Warning, TEXT("[LOD %d] Generated Mesh: Vertices=%d, Triangles=%d, Normals=%d"),
	LODLevel, MeshData.Vertices.Num(), MeshData.Triangles.Num(), MeshData.Normals.Num());#1#
	// 메시 적용
	ProceduralMesh->CreateMeshSection_LinearColor(0, MeshData.Vertices, MeshData.Triangles, MeshData.Normals, MeshData.UVs, MeshData.Colors, TArray<FProcMeshTangent>(), true);
	// 캐시 저장
	LODMeshCache.Add(LODLevel, MeshData);
}*/

/*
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
*/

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

void ATerrainChunk::ResetChunk()
{
	ChunkData = nullptr;
	ChunkState = EChunkState::Unloaded;
	LODMeshCache.Empty();
	ProceduralMesh->ClearAllMeshSections();
	ProceduralMesh->SetMobility(EComponentMobility::Movable);
	Marcher->Reset();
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

