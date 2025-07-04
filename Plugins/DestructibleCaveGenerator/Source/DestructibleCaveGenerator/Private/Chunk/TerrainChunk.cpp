// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"

#include "MaterialDomain.h"
#include "ProceduralMeshComponent.h"
#include "ProfileTimerSubsystem.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Generators/MarchingCubes.h"


// Sets default values
UTerrainChunk::UTerrainChunk()
{
	/*// 프로시저럴 메시 컴포넌트 생성 및 등록
	ProceduralMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ProceduralMesh"));
	RootComponent = ProceduralMesh;*/

	// 청크 데이터와 마칭 큐브 생성기는 nullptr로 초기화
	MarchingCubesGenerator = nullptr;
}
void UTerrainChunk::SetActive(bool bActive)
{
	bActiveInGame = bActive;
	/*SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);*/
}

void UTerrainChunk::InitializeChunk(const FIntVector& InChunkCoord,const int32& InChunkSize,const float& InVoxelSize,  UMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager)
{
	ChunkCoordinate = InChunkCoord;
	MarchingCubesGenerator = InMarchingCubesGenerator;
	Manager = InManager;

	ChunkSize=InChunkSize;
	VoxelSize=InVoxelSize;
	/*// 최적화 옵션 (선택)
	ProceduralMesh->SetCastShadow(false);

	// 최적화 옵션
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
	ProceduralMesh->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.*/
}


void UTerrainChunk::PrepareMesh(int32 LODLevel, const FChunkData& ChunkData)
{
	FScopeLock Lock(&MeshDataLock); // 이 함수 전체를 Lock
	if (!MarchingCubesGenerator) return;
	bIsPreparing=true;
	CurrentLOD = LODLevel;


	if (bNeedsRebuild)
	{
		LODMeshCache.Empty();
		bNeedsRebuild=false;
	}
	else
	{
		// 이미 캐시된 메시가 있으면 따로 생성하지 않음.
		if (LODMeshCache.Contains(LODLevel))
		{
			return;
		}
	}

	// 마칭 큐브를 사용해서 메시를 생성
	FMultiMeshData MeshData;
	//MarchingCubesGenerator->GenerateMesh(ChunkData, ChunkCoordinate, LODLevel, MeshData);
	// 개별 보유 Marcher 사용 (생성자는 생성 시점에 초기화되어야 함)
	//if (!Marcher.IsValid())
	if (!Marcher)
	{
		Marcher = new UE::Geometry::FMarchingCubes();
		//Marcher = MakeUnique<UE::Geometry::FMarchingCubes>();
	}

	//Marcher->Clear(); // 이전 결과가 있을 수 있으니 초기화
	//1. 직진만 하는데 한 오브젝트에서 2번 호출될 수 있는지 확인
	//2. 공유데이터 여부 확인
	Marcher->Reset();
	//임시로 이렇게 하고 바꿔야함
	UMarchingCubes::GenerateMeshCPU(*Marcher, ChunkData, LODLevel,FVector(ChunkCoordinate*ChunkData.GetChunkSize()),MeshData);
	Marcher->Reset();
	Lock.Unlock();
	LODMeshCache.Add(LODLevel, MeshData);
	bIsPreparing=false;
}

// void UTerrainChunk::ModifyVoxels(const FVector& LocalPosition, float Radius, bool bAdditive)
// {
// 	if (!ChunkData) return;
//
// 	// 청크 데이터의 복셀 값을 수정
// 	ChunkData->ModifyVoxels(LocalPosition, Radius, bAdditive);
//
// 	// 메시 재생성 (현재 LOD)
// 	GenerateMesh(CurrentLOD);
// }

/*
void UTerrainChunk::GenerateMesh()
{
    FScopeLock Lock(&MeshDataLock);
	if (!IsValid(this)|| !ProceduralMesh)
		return;
	ProceduralMesh->ClearAllMeshSections(); // 기존 메시 제거
	const FMultiMeshData* MultiMeshDataPtr = LODMeshCache.Find(CurrentLOD);
	if (!MultiMeshDataPtr)
	{
		UE_LOG(LogTemp, Warning, TEXT("LODMeshCache does not contain LOD level %d for chunk %s"), CurrentLOD, *GetName());
		return;
	}
	const FMultiMeshData& MultiMeshData = *MultiMeshDataPtr;

	int32 SectionIndex = 0;
	for (const auto& Pair : MultiMeshData.MaterialMeshMap)
	{
		uint8 MaterialType = Pair.Key;
		const FMeshData& MeshData = Pair.Value;

		if (MeshData.Vertices.Num() == 0 || MeshData.Triangles.Num() == 0)continue; // 빈 메시 스킵

		ProceduralMesh->CreateMeshSection_LinearColor(SectionIndex,
			MeshData.Vertices,MeshData.Triangles,MeshData.Normals,MeshData.UVs,MeshData.Colors,MeshData.Tangents,
			true // bCreateCollision
		);
		ProceduralMesh->SetMaterial(SectionIndex, GetMaterial(MaterialType));
		++SectionIndex;
	}
	return;
}
*/

/*void UTerrainChunk::ClearMesh() const
{
	ProceduralMesh->bUseAsyncCooking=false;
	ProceduralMesh->ClearAllMeshSections(); // 기존 메시 제거
	ProceduralMesh->bUseAsyncCooking=true;
}*/

void UTerrainChunk::ResetChunk()
{
	LODMeshCache.Empty();
	/*ProceduralMesh->ClearAllMeshSections();
	ProceduralMesh->SetMobility(EComponentMobility::Movable);*/
	Marcher->Reset();
	SetActive(false);
}
/*void UTerrainChunk::RebuildLOD(int32 LODLevel, const FChunkData& ChunkData)
{
	LODMeshCache.Remove(LODLevel);
	PrepareMesh(LODLevel, ChunkData);
}*/
void UTerrainChunk::MarkRebuildNeeded()
{
	bNeedsRebuild = true;
}
//추후 ChunkManager로 옮겨도 될듯
UMaterialInterface* UTerrainChunk::GetMaterial(uint8 MaterialType) const
{
	if (OverrideMaterialMap.Contains(MaterialType))
		return OverrideMaterialMap[MaterialType];

	if (Manager.IsValid())
		return Manager->GetMaterial(MaterialType);
	UE_LOG(LogChunk,Error,TEXT("TerrainChunk::Tick : Material type %d not found"),MaterialType);
	return UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface);
}

int32 UTerrainChunk::GetVerticesNum(int32 LODLevel) const
{
	const FMultiMeshData* MeshDataPtr = LODMeshCache.Find(LODLevel);
	if (!MeshDataPtr)
		return 0;

	int32 VerticesNum = 0;
	for (const TPair<unsigned char,FMeshData>& i : MeshDataPtr->MaterialMeshMap)
	{
		VerticesNum += i.Value.Vertices.Num();
	}
	return VerticesNum;
	
	/*int32 VerticesNum = 0;
	for (FMeshData& MeshData : LODMeshCache[LODLevel])
	{
		VerticesNum += MeshData.Vertices.Num();
	}
	return VerticesNum;*/
}

const FMultiMeshData* UTerrainChunk::GetLODMeshData(int32 LODLevel) const
{
	return LODMeshCache.Find(LODLevel);
}

const FMultiMeshData* UTerrainChunk::GetCurrentLODMeshData()
{
	return GetLODMeshData(CurrentLOD);
}
