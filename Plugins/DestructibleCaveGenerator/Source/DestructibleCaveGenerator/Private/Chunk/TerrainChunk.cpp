// Fill out your copyright notice in the Description page of Project Settings.

#include "Chunk/TerrainChunk.h"

#include "MaterialDomain.h"
#include "Chaos/Deformable/MuscleActivationConstraints.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Customizations/MathStructProxyCustomizations.h"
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

void ATerrainChunk::InitializeChunk(const FIntVector& InChunkCoord,  FCaveMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager,const FVector& InLocation, const FVector& InScale)
{
	ChunkCoordinate = InChunkCoord;
	MarchingCubesGenerator = InMarchingCubesGenerator;
	Manager = InManager;
	//ProceduralMesh->SetMobility(EComponentMobility::Movable);
	SetActorLocation(InLocation);
	SetActorScale3D(InScale);
	// 최적화 옵션 (선택)
	ProceduralMesh->SetCastShadow(false);

	ProceduralMesh->BoundsScale=Manager->ChunkManager->BoundsScale;
	// 최적화 옵션
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
	ProceduralMesh->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.
}

//나중에 적용 안하고 반환만 하게 한 후에 밖에서 적용하도록?
void ATerrainChunk::PrepareMesh(int32 LODLevel, const FChunkData* ChunkData)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::PrepareMesh)
	if (ChunkState != ETerrainChunkState::NeedsPrepare) return;
	if (!MarchingCubesGenerator) return;
	SetChunkState(ETerrainChunkState::Preparing);
	PrepareTaskGeneration = (PrepareTaskGeneration+1)%100000;
	const int32 MyGeneration = PrepareTaskGeneration;
	const FIntVector MyCoord = ChunkCoordinate;
	//만약 LOD를 바꿔야 한다면 다른 State 추가
	//ChangeLOD 등의 State 시에는 반환만
	/*if (bNeedsRebuild)
	{
		LODMeshCache.Empty();
		bNeedsRebuild=false;.
	}
	else
	{
		// 이미 캐시된 메시가 있으면 따로 생성하지 않음.
		if (LODMeshCache.Contains(LODLevel))
		{
			return;
		}
	}*/

	// 마칭 큐브를 사용해서 메시를 생성
	FVoxelMultiMeshData MeshData;
	//여기 매개변수로 this 넘겨서 PrepareTaskGeneration 추적하게 하면 중도 중단 가능
	MarchingCubesGenerator->GenerateMesh(ChunkData, LODLevel, MeshData);
	if (/*LODMeshCache.IsEmpty()||*/ChunkState == ETerrainChunkState::Preparing&&PrepareTaskGeneration==MyGeneration&&MyCoord==ChunkCoordinate)
	{
		FScopeLock Lock(&MeshDataLock); // 이 함수 전체를 Lock
		SetChunkState(ETerrainChunkState::NeedsUpload);
		CurrentLOD = LODLevel;
		LODMeshCache.Empty();
		LODMeshCache.Add(LODLevel, MeshData);
	}
}

void ATerrainChunk::UploadMesh(bool bEnableWireframe)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh)
	if (ChunkState != ETerrainChunkState::NeedsUpload) return;
	SetChunkState(ETerrainChunkState::Uploading);
	
	const FVoxelMultiMeshData* MultiMeshDataPtr = GetCurrentLODMeshData();
	if (!MultiMeshDataPtr)
	{
		return;
	}
	FScopeLock Lock(&MeshDataLock);

	//ProceduralMesh->ClearAllMeshSections();
	// TODO : transition Border 메시도 업로드 
	int32 SectionIndex = 0;
	for (const auto& Pair : MultiMeshDataPtr->MaterialMeshMap)
	{
		uint8 MaterialType = Pair.Key;
		const FVoxelLODData& LODData = Pair.Value.LOD[CurrentLOD];
		const FMeshData& Interior = LODData.Interior; // TODO : LOD
		
		// if (Interior.Vertices.IsEmpty() || Interior.Triangles.IsEmpty())
		// {
		// 	ProceduralMesh->ClearMeshSection(SectionIndex);
		// }
		if (UMaterialInterface* Material = Manager->GetMaterial(MaterialType))
		{
			if (bEnableWireframe)ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
			else ProceduralMesh->SetMaterial(SectionIndex, Material);
		}
		ProceduralMesh->CreateMeshSection_LinearColor(
			SectionIndex++,
			Interior.Vertices,
			Interior.Triangles,
			Interior.Normals,
			Interior.UVs,
			Interior.Colors,
			Interior.Tangents,
			true
		);


		// TODO : 변경
		// if (CurrentLOD == 0)
		{
			constexpr int32 NumFaces = 6;
			for (int32 i = 0; i < NumFaces; ++i)
			{
				const FMeshData& Face = LODData.BorderRegular.Face[i];
				if (UMaterialInterface* Material = Manager->GetMaterial(MaterialType))
				{
					if (bEnableWireframe)ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
					else ProceduralMesh->SetMaterial(SectionIndex, Material);
				}
				ProceduralMesh->CreateMeshSection_LinearColor(
					SectionIndex++,
					Face.Vertices,
					Face.Triangles,
					Face.Normals,
					Face.UVs,
					Face.Colors,
					Face.Tangents,
					true
				);
			}
		}
	}
	SetChunkState(ETerrainChunkState::Complete);
}

void ATerrainChunk::ClearMesh()
{
	ProceduralMesh->bUseAsyncCooking=false;
	ProceduralMesh->ClearAllMeshSections();
	//ProceduralMesh->ClearCollisionConvexMeshes();
	//ProceduralMesh->CleanUpOverrideMaterials();
	ProceduralMesh->bUseAsyncCooking=true;
}


void ATerrainChunk::ResetChunk()
{
	LODMeshCache.Empty();
	ClearMesh();
	//ProceduralMesh->ClearAllMeshSections();
	ProceduralMesh->SetMobility(EComponentMobility::Movable);
	SetChunkState(ETerrainChunkState::Unloaded);
	//PrepareTaskGeneration=0;
	SetActive(false);
	
}
/*void ATerrainChunk::RebuildLOD(int32 LODLevel, const FChunkData& ChunkData)
{
	LODMeshCache.Remove(LODLevel);
	PrepareMesh(LODLevel, ChunkData);
}*/
//추후 ChunkManager로 옮겨도 될듯
UMaterialInterface* ATerrainChunk::GetMaterial(uint8 MaterialType) const
{
	if (OverrideMaterialMap.Contains(MaterialType))
		return OverrideMaterialMap[MaterialType];

	if (Manager.IsValid())	return Manager->GetMaterial(MaterialType);
	UE_LOG(LogChunk,Error,TEXT("TerrainChunk::Tick : Material type %d not found"),MaterialType);
	return UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface);
}

int32 ATerrainChunk::GetVerticesNum(int32 LODLevel)
{
	const FVoxelMultiMeshData* MeshDataPtr = LODMeshCache.Find(LODLevel);
	if (!MeshDataPtr||MeshDataPtr->MaterialMeshMap.IsEmpty())
		return 0;

	int32 VerticesNum = 0;
	for (const TPair<unsigned char, FVoxelLODResources>& i : MeshDataPtr->MaterialMeshMap)
	{
		const FVoxelLODData& LODData = i.Value.LOD[LODLevel];
		VerticesNum += LODData.Interior.Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[0].Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[1].Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[2].Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[3].Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[4].Vertices.Num();
		VerticesNum += LODData.BorderRegular.Face[5].Vertices.Num();
	}
	return VerticesNum;
	
	/*int32 VerticesNum = 0;
	for (FMeshData& MeshData : LODMeshCache[LODLevel])
	{
		VerticesNum += MeshData.Vertices.Num();
	}
	return VerticesNum;*/
}

const FVoxelMultiMeshData* ATerrainChunk::GetLODMeshData(int32 LODLevel) const
{
	return LODMeshCache.Find(LODLevel);
}

const FVoxelMultiMeshData* ATerrainChunk::GetCurrentLODMeshData()
{
	return GetLODMeshData(CurrentLOD);
}
