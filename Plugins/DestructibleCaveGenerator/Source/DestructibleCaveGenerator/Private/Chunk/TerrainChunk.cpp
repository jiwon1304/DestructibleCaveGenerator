// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/TerrainChunk.h"

#include "MaterialDomain.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Mesh/CustomProceduralMeshComponent.h"


// Sets default values
ATerrainChunk::ATerrainChunk()
{
	// 프로시저럴 메시 컴포넌트 생성 및 등록
	ProceduralMesh = CreateDefaultSubobject<UCustomProceduralMeshComponent>(TEXT("ProceduralMesh"));
	SetRootComponent(ProceduralMesh); // 또는 다른 RootComp에 Attach

	// 청크 데이터와 마칭 큐브 생성기는 nullptr로 초기화
	MarchingCubesGenerator = nullptr;
}
void ATerrainChunk::SetActive(bool bActive)
{
	bActiveInGame = bActive;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);
}

void ATerrainChunk::InitializeChunk(const FIntVector& InChunkCoord,  FCaveMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager)
{
	ChunkCoordinate = InChunkCoord;
	MarchingCubesGenerator = InMarchingCubesGenerator;
	Manager = InManager;

	// 최적화 옵션 (선택)
	ProceduralMesh->SetCastShadow(false);

	// 최적화 옵션
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
	ProceduralMesh->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.
}

void ATerrainChunk::PrepareMesh(int32 LODLevel, const FChunkData* ChunkData)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::PrepareMesh)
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
	MarchingCubesGenerator->GenerateMesh(ChunkData, LODLevel, MeshData);
	Lock.Unlock();
	LODMeshCache.Add(LODLevel, MeshData);
	bIsPreparing=false;
}

void ATerrainChunk::UploadMesh(bool bEnableWireframe)
{
	ProceduralMesh->ClearAllMeshSections();
	const FMultiMeshData* MultiMeshDataPtr = GetCurrentLODMeshData();
	if (!MultiMeshDataPtr)
	{
		return;
	}
	FScopeLock Lock(&MeshDataLock);

	int SubMesh = 0;
	for (const auto& Pair : MultiMeshDataPtr->MaterialMeshMap)
	{
		uint8 MaterialType = Pair.Key;
		const FMeshData& MeshData = Pair.Value;


		int32 SectionIndex = SubMesh++;
		if (MeshData.Vertices.IsEmpty() || MeshData.Triangles.IsEmpty())
		{
			//ProceduralMesh->ClearMeshSection(SectionIndex);
			continue;
		}
		ProceduralMesh->CreateMeshSection_LinearColor(
			SectionIndex,
			MeshData.Vertices,
			MeshData.Triangles,
			MeshData.Normals,
			MeshData.UVs,
			MeshData.Colors,
			MeshData.Tangents,
			true
		);

		if (UMaterialInterface* Material = Manager->GetMaterial(MaterialType))
		{
			if (bEnableWireframe)ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
			else ProceduralMesh->SetMaterial(SectionIndex, Material);
		}
	}
}

void ATerrainChunk::ClearMesh()
{
	ProceduralMesh->bUseAsyncCooking=false;
	ProceduralMesh->ClearAllMeshSections();
	ProceduralMesh->ClearCollisionConvexMeshes();
	//ProceduralMesh->CleanUpOverrideMaterials();
	ProceduralMesh->bUseAsyncCooking=true;
}


void ATerrainChunk::ResetChunk()
{
	LODMeshCache.Empty();
	ClearMesh();
	//ProceduralMesh->ClearAllMeshSections();
	ProceduralMesh->SetMobility(EComponentMobility::Movable);
	bIsPreparing=false;
	bNeedsRebuild=false;
	
	SetActive(false);
}
/*void ATerrainChunk::RebuildLOD(int32 LODLevel, const FChunkData& ChunkData)
{
	LODMeshCache.Remove(LODLevel);
	PrepareMesh(LODLevel, ChunkData);
}*/
void ATerrainChunk::MarkRebuildNeeded()
{
	bNeedsRebuild = true;
}
//추후 ChunkManager로 옮겨도 될듯
UMaterialInterface* ATerrainChunk::GetMaterial(uint8 MaterialType) const
{
	if (OverrideMaterialMap.Contains(MaterialType))
		return OverrideMaterialMap[MaterialType];

	if (Manager.IsValid())	return Manager->GetMaterial(MaterialType);
	UE_LOG(LogChunk,Error,TEXT("TerrainChunk::Tick : Material type %d not found"),MaterialType);
	return UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface);
}

int32 ATerrainChunk::GetVerticesNum(int32 LODLevel) const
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

const FMultiMeshData* ATerrainChunk::GetLODMeshData(int32 LODLevel) const
{
	return LODMeshCache.Find(LODLevel);
}

const FMultiMeshData* ATerrainChunk::GetCurrentLODMeshData()
{
	return GetLODMeshData(CurrentLOD);
}
