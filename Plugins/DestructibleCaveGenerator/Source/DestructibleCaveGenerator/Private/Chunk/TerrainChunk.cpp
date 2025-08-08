// Copyright 2025 J2K2. All Rights Reserved.

#include "Chunk/TerrainChunk.h"

#include "MaterialDomain.h"
#include "Chunk/ChunkData.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Mesh/CustomProceduralMeshComponent.h"
#include "Mesh/LODCalculator.h"
#include "Materials/Material.h"

// Sets default values
ATerrainChunk::ATerrainChunk()
{
	// 프로시저럴 메시 컴포넌트 생성 및 등록
	ProceduralMesh = CreateDefaultSubobject<UCustomProceduralMeshComponent>(TEXT("ProceduralMesh"));
	SetRootComponent(ProceduralMesh); // 또는 다른 RootComp에 Attach

	// 청크 데이터와 마칭 큐브 생성기는 nullptr로 초기화
	MarchingCubesGenerator = nullptr;
	LODCalculator = nullptr;
}
void ATerrainChunk::SetActive(bool bActive)
{
	bActiveInGame = bActive;
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
	SetActorTickEnabled(bActive);
}
void ATerrainChunk::InitializeOnce(ATerrainManager* InManager,FCaveMarchingCubes* InMarchingCubesGenerator)
{
	MarchingCubesGenerator = InMarchingCubesGenerator;
	Manager = InManager;
	LODCalculator = Manager->LODCalculator;

	ProceduralMesh->SetMobility(EComponentMobility::Movable);
	ProceduralMesh->SetCastShadow(Manager->ChunkManager->bCastShadows);
	ProceduralMesh->BoundsScale = Manager->ChunkManager->BoundsScale;
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;

}

void ATerrainChunk::ResetAndActivate(const FIntVector& InChunkCoord, const FVector& InLocation, const FVector& InScale)
{
	ChunkCoordinate = InChunkCoord;
	SetActorLocation(InLocation);
	SetActorScale3D(InScale);
	ProceduralMesh->SetVisibility(true);
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
	SetActorEnableCollision(true);
	InitLODCache();

}
void ATerrainChunk::Deactivate()
{
	ProceduralMesh->SetVisibility(false);
	ProceduralMesh->ClearAllMeshSections();
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	SetActorEnableCollision(false);

	// 필요시 상태 리셋
	SetChunkState(ETerrainChunkState::Idle);
	ChunkLOD = 0;

	// 데이터 초기화나 파괴 이벤트는 필요 시 추가
	// ChunkData = nullptr;
}
/*void ATerrainChunk::InitializeChunk(const FIntVector& InChunkCoord,  FCaveMarchingCubes* InMarchingCubesGenerator, ATerrainManager* InManager,const FVector& InLocation, const FVector& InScale)
{
	ChunkCoordinate = InChunkCoord;
	MarchingCubesGenerator = InMarchingCubesGenerator;
	Manager = InManager;
	LODCalculator = Manager->LODCalculator;
	//ProceduralMesh->SetMobility(EComponentMobility::Movable);
	//ProceduralMesh->Activate(true);
	ProceduralMesh->SetMobility(EComponentMobility::Movable);
	SetActorLocation(InLocation);
	SetActorScale3D(InScale);
	// 최적화 옵션 (선택)
	ProceduralMesh->SetCastShadow(false);

	ProceduralMesh->BoundsScale=Manager->ChunkManager->BoundsScale;
	// 최적화 옵션
	ProceduralMesh->bUseComplexAsSimpleCollision = true;
	ProceduralMesh->bUseAsyncCooking = true;
	//ProceduralMesh->SetMobility(EComponentMobility::Static); // 이건 나중에 액터 위치 변경할때 풀어야함.

	InitLODCache();
}*/

//나중에 적용 안하고 반환만 하게 한 후에 밖에서 적용하도록?
bool ATerrainChunk::PrepareMesh(int32 LODLevel, const TSharedPtr<FChunkData> ChunkData)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::PrepareMesh)
	if (bUseChunkState && ChunkState != ETerrainChunkState::NeedsPrepare)
	{
		return false;
	}
	if (!MarchingCubesGenerator)
	{
		return false;
	}
	SetChunkState(ETerrainChunkState::Preparing);
	PrepareTaskGeneration = (PrepareTaskGeneration+1)%100000;
	const int32 MyGeneration = PrepareTaskGeneration;
	const FIntVector MyCoord = ChunkCoordinate;

	// LODCalculator->CalculateLOD(ChunkCoordinate, Manager->GetReferenceChunkCoord(),
	// 	CurrentLOD, CurrentLODFace);
	
	if (!bUseChunkState || /*LODMeshCache.IsEmpty()||*/ChunkState == ETerrainChunkState::Preparing&&PrepareTaskGeneration==MyGeneration&&MyCoord==ChunkCoordinate)
	{
		ChunkData->DensityLock.ReadLock();
		FDensityArrays DensityArrays = ChunkData->DensityMap;
		ChunkDensityArray MaxDensities = ChunkData->MaxDensityArray;
		ChunkMaterialArray MaxMaterials = ChunkData->MaxDensityMaterialArray;
		ChunkData->DensityLock.ReadUnlock();

		FChunkLODLevel LODMeshData[DCG_MAX_LOD_LEVEL + 1];
		for (int LOD = 0; LOD <= DCG_MAX_LOD_LEVEL; ++LOD)
		{
			MarchingCubesGenerator->GenerateMesh(DensityArrays, LOD, LODMeshData[LOD]);
		}
		
		FMeshMaterialData MaxDensityMeshData;
		MarchingCubesGenerator->GenerateMaxDensityMesh(MaxDensities, MaxMaterials, MaxDensityMeshData);
		FScopeLock Lock(&MeshDataLock);
		for (int LOD = 0; LOD <= DCG_MAX_LOD_LEVEL; ++LOD)
		{
			LODMeshCache.LODLevels[LOD] = MoveTemp(LODMeshData[LOD]);
		}
		LODMeshCache.MaxDensityMesh = MaxDensityMeshData;
		SetChunkState(ETerrainChunkState::NeedsUpload);
		OnPrepareMeshDoneDelegate.Broadcast(this);
		return true;
	}
	
	return false;
}

void ATerrainChunk::UploadMesh(/*bool bEnableWireframe*/)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh)
	if (bUseChunkState && ChunkState != ETerrainChunkState::NeedsUpload) return;
	SetChunkState(ETerrainChunkState::Uploading);

	ProceduralMesh->ClearAllMeshSections();

#if DCG_MAX_LOD_LEVEL != 0
	/**
	 * Material0
	 * LOD0			
	 * idx0			
	 * LOD1(Interior)
	 * idx1			
	 * LOD1(Regular)
	 * idx2	
	 * LOD1(Transition1)	LOD1(Transition2)		...		LOD1(Border6)	
	 * idx3					idx4							idx8		
	 * LOD2(Interior)		...
	 * idx9					...
	 * Material1
	 * LOD0			LOD1(Interior)	LOD1(Border1)	LOD1(Border2) ...	LOD1(Border6)	LOD2(Interior)	LOD2(Border1) ...
	 * idx22		idx23			idx24			idx25				idx26			idx27			idx28
	 *
	 *
	 *
	 *
	 * LOD0
	 * Mat0				Mat1			Mat2
	 * idx0				idx1			idx2
	 *
	 * LOD1
	 * Mat0-Interior	Mat0-Border1	Mat0-Border2	Mat0-Border3	Mat0-Border4	Mat0-Border5	Mat0-Border6
	 * idx3				idx4			idx5			idx6			idx7
	 */
	const int32 NumSections = NumSectionsPerMaterial * Manager->GetNumMaterials();
	ProceduralMesh->SetNumSections(NumSections);

	// Upload all LOD levels
	MeshDataLock.Lock();
	const FChunkStaticMeshData LODMesh = LODMeshCache;
	MeshDataLock.Unlock();	
	
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh_AfterLock)
	int32 SectionIndex = 0;
	for (int MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
	{
		UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx);
		TRACE_CPUPROFILER_EVENT_SCOPE(PerMaterialSection)
		int32 LOD = 0;
		{
			const FChunkMaterialSection& Section = LODMesh.LODLevels[LOD].MaterialSections[MaterialIdx];
			ProceduralMesh->SetMaterial(SectionIndex, Material);
			ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
			// ProceduralMesh->CreateMeshSection_LinearColor(
				SectionIndex,
				Section.Interior.Vertices,
				Section.Interior.Triangles,
				Section.Interior.Normals,
				Section.Interior.UVs,
				Section.Interior.Colors,
				Section.Interior.Tangents,
				true
			);
			ProceduralMesh->SetMeshSectionVisible(SectionIndex, false);
			SectionIndex = SectionIndex + 1;
		}
		
		for (LOD = 1; LOD <= MAX_LOD_LEVEL; ++LOD)
		{
			const FChunkMaterialSection& Section = LODMesh.LODLevels[LOD].MaterialSections[MaterialIdx];
			ProceduralMesh->SetMaterial(SectionIndex, Material);
			ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
			// ProceduralMesh->CreateMeshSection_LinearColor(
				SectionIndex,
				Section.Interior.Vertices,
				Section.Interior.Triangles,
				Section.Interior.Normals,
				Section.Interior.UVs,
				Section.Interior.Colors,
				Section.Interior.Tangents,
				true
			);
			ProceduralMesh->SetMeshSectionVisible(SectionIndex, false);
			SectionIndex = SectionIndex + 1;

			ProceduralMesh->SetMaterial(SectionIndex, Material);
			ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
			// ProceduralMesh->CreateMeshSection_LinearColor(
				SectionIndex,
				Section.BorderRegular.Vertices,
				Section.BorderRegular.Triangles,
				Section.BorderRegular.Normals,
				Section.BorderRegular.UVs,
				Section.BorderRegular.Colors,
				Section.BorderRegular.Tangents,
				true
			);
			ProceduralMesh->SetMeshSectionVisible(SectionIndex, false);
			SectionIndex = SectionIndex + 1;

			for (int Face = 0; Face < 6; ++Face)
			{
				ProceduralMesh->SetMaterial(SectionIndex, Material);
				ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
				// ProceduralMesh->CreateMeshSection_LinearColor(
					SectionIndex,
					Section.BorderTransitions.Borders[Face].Vertices,
					Section.BorderTransitions.Borders[Face].Triangles,
					Section.BorderTransitions.Borders[Face].Normals,
					Section.BorderTransitions.Borders[Face].UVs,
					Section.BorderTransitions.Borders[Face].Colors,
					Section.BorderTransitions.Borders[Face].Tangents,
					true
				);
				ProceduralMesh->SetMeshSectionVisible(SectionIndex, false);
				SectionIndex = SectionIndex + 1;
			}
		}
	}
		ensure(NumSections == SectionIndex);

	ProceduralMesh->CreateMeshSection_LinearColor_MarkAsDirty();
	ProceduralMesh->SetMeshSectionVisible(0, true);

#else
	const FChunkLODLevel& MultiMeshData = GetCurrentLODMeshData();
	FScopeLock Lock(&MeshDataLock);
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh_AfterLock)
		// TODO : transition Border 메시도 업로드 
		int32 SectionIndex = 0;
		for (int MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(PerMaterialSection)
			const FChunkMaterialSection& MaterialEntry = MultiMeshData.MaterialSections[MaterialIdx];

			if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
			{
				// if (bEnableWireframe)
				// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
				// else
				ProceduralMesh->SetMaterial(SectionIndex, Material);
			}
			const FMeshData& Interior = MaterialEntry.Interior; // TODO : LOD
			ProceduralMesh->CreateMeshSection_LinearColor(
				SectionIndex,
				Interior.Vertices,
				Interior.Triangles,
				Interior.Normals,
				Interior.UVs,
				Interior.Colors,
				Interior.Tangents,
				true
			);
			SectionIndex++;
		}
	}
#endif
	
	OnUploadMeshDoneSignature.Broadcast(this);
	SetChunkState(ETerrainChunkState::Complete);
}

void ATerrainChunk::UploadMesh_NoUpdate()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh)
	
	FScopeLock Lock(&MeshDataLock);
	const FChunkLODLevel& MultiMeshData = GetCurrentLODMeshData();
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh_AfterLock)
		// TODO : transition Border 메시도 업로드 
		int32 SectionIndex = 0;
		for (int MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(PerMaterialSection)
			const FChunkMaterialSection& MaterialEntry = MultiMeshData.MaterialSections[MaterialIdx];
		
			if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
			{
				// if (bEnableWireframe)
				// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
				// else
				// ProceduralMesh->SetMaterial(SectionIndex, Material);
			}
			const FMeshData& Interior = MaterialEntry.Interior; // TODO : LOD
			ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
				SectionIndex,
				Interior.Vertices,
				Interior.Triangles,
				Interior.Normals,
				Interior.UVs,
				Interior.Colors,
				Interior.Tangents,
				true
			);
			SectionIndex++;

			if (ChunkLODFace == -1)
			{
				TRACE_CPUPROFILER_EVENT_SCOPE(UploadBorderRegular)

				const FMeshData& RegularFace = MaterialEntry.BorderRegular;
				if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
				{
					// if (bEnableWireframe)
					// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
					// else
					// ProceduralMesh->SetMaterial(SectionIndex, Material);
				}
				ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
					SectionIndex,
					RegularFace.Vertices,
					RegularFace.Triangles,
					RegularFace.Normals,
					RegularFace.UVs,
					RegularFace.Colors,
					RegularFace.Tangents,
					true
				);
				SectionIndex++;
			}
			else
			{
				TRACE_CPUPROFILER_EVENT_SCOPE(UploadBorder)
				const FMeshData& RegularFace = MaterialEntry.BorderTransitions.Borders[ChunkLODFace];
				if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
				{
					// if (bEnableWireframe)
					// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
					// else
					// ProceduralMesh->SetMaterial(SectionIndex, Material);
				}
				ProceduralMesh->CreateMeshSection_LinearColor_NoUpdate(
					SectionIndex,
					RegularFace.Vertices,
					RegularFace.Triangles,
					RegularFace.Normals,
					RegularFace.UVs,
					RegularFace.Colors,
					RegularFace.Tangents,
					true
				);
				SectionIndex++;
			}
		}
		SetChunkState(ETerrainChunkState::Complete);
	}
}

void ATerrainChunk::MarkAsDirtyMesh()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh)
	
	FScopeLock Lock(&MeshDataLock);
	const FChunkLODLevel& MultiMeshData = GetCurrentLODMeshData();
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMesh_AfterLock)
		int32 SectionIndex = 0;
		for (int MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(PerMaterialSection)

			if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
			{
				// if (bEnableWireframe)
				// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
				// else
				ProceduralMesh->SetMaterial(SectionIndex, Material);
			}
			SectionIndex++;

			if (ChunkLODFace == -1)
			{
				if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
				{
					// if (bEnableWireframe)
					// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
					// else
					ProceduralMesh->SetMaterial(SectionIndex, Material);
				}
				SectionIndex++;
			}
			else
			{
				if (UMaterialInterface* Material = Manager->GetMaterial(MaterialIdx))
				{
					// if (bEnableWireframe)
					// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
					// else
					ProceduralMesh->SetMaterial(SectionIndex, Material);
				}
				SectionIndex++;
			}
		}
	}
	
	ProceduralMesh->CreateMeshSection_LinearColor_MarkAsDirty();
	OnUploadMeshDoneSignature.Broadcast(this);
}

#if DCG_MAX_LOD_LEVEL != 0
void ATerrainChunk::UpdateLOD(int32 NewLOD, int32 NewFace)
{
	if (NewLOD == ChunkLOD && NewFace == ChunkLODFace)
	{
		return;
	}
	
	for (int32 SectionIdx = 0; SectionIdx < NumSectionsPerMaterial * Manager->GetNumMaterials(); ++SectionIdx)
	{
		ProceduralMesh->SetMeshSectionVisible(SectionIdx, false);
	}
	
	if (NewLOD != ChunkLOD)
	{
		if (NewLOD == 0)
		{
			for (int32 MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
			{
				ProceduralMesh->SetMeshSectionVisible(NumSectionsPerMaterial * MaterialIdx, true);
			}
		}
		else
		{
			for (int32 MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
			{
				constexpr int32 LODOffset = 1; // LOD0 has one mesh section
				constexpr int32 LODStride = 8; // one LOD level(!= 0) has interior + border + 6 transitions
				const int32 SectionOffset = MaterialIdx * NumSectionsPerMaterial + LODOffset + LODStride * (NewLOD - 1);
				ProceduralMesh->SetMeshSectionVisible(SectionOffset + 0, true); // Interior

				// Face is -1 when no transition -> +1
				// Interior -> +1
				const int32 FaceOffset = NewFace + 1 + 1;
				ProceduralMesh->SetMeshSectionVisible(SectionOffset + FaceOffset, true);
			}
		}
	}
	else if (NewFace != ChunkLODFace)
	{
		for (int32 MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
		{
			constexpr int32 LODOffset = 1; // LOD0 has one mesh section
			constexpr int32 LODStride = 8; // one LOD level(!= 0) has interior + border + 6 transitions
			const int32 SectionOffset = MaterialIdx * NumSectionsPerMaterial + LODOffset + LODStride * (NewLOD - 1);

			// Face is -1 when no transition -> +1
			// Interior -> +1
			const int32 FaceOffset = NewFace + 1 + 1;
			ProceduralMesh->SetMeshSectionVisible(SectionOffset + FaceOffset, true);
		}
	}
	
	ChunkLOD = NewLOD;
	ChunkLODFace = NewFace;

	// // When LOD changes, update both interior and border
	// if (NewLOD != CurrentLOD)
	// {
	// 	CurrentLOD = NewLOD;
	// }
	// // When LOD remains but Face changes, update only borders
	// else if (NewFace != CurrentLODFace && CurrentLOD != 0)
	// {
	// 	CurrentLODFace = NewFace;
	// }
}
#endif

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
	InitLODCache();
	ClearMesh();
	SetActive(false);
	SetChunkState(ETerrainChunkState::Unloaded);
	//PrepareTaskGeneration=0;
	//ProceduralMesh->Activate(false);
	
}

UMaterialInterface* ATerrainChunk::GetMaterial(uint8 MaterialType) const
{
	if (OverrideMaterialMap.Contains(MaterialType))
		return OverrideMaterialMap[MaterialType];

	if (Manager.IsValid())	return Manager->GetMaterial(MaterialType);
	UE_LOG(LogDCG,Error,TEXT("TerrainChunk::Tick : Material type %d not found"),MaterialType);
	return UMaterial::GetDefaultMaterial(EMaterialDomain::MD_Surface);
}

int32 ATerrainChunk::GetVerticesNum(int32 LODLevel)
{
	if (LODMeshCache.LODLevels.IsEmpty()||LODLevel >= LODMeshCache.LODLevels.Num())
	{
		return -1;
	}

	if (LODLevel == -1)
	{
		LODLevel = ChunkLOD;
		if (LODLevel == -1)return 0;
	}
	
	const FChunkLODLevel& MeshData = LODMeshCache.LODLevels[LODLevel];
	if (MeshData.MaterialSections.IsEmpty())
		return 0;

	int32 VerticesNum = 0;
	for (int MaterialIdx = 0; MaterialIdx < Manager->GetNumMaterials(); ++MaterialIdx)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(PerMaterialSection)
		const FChunkMaterialSection& LODData = MeshData.MaterialSections[MaterialIdx];
		VerticesNum += LODData.Interior.Vertices.Num();
		VerticesNum += LODData.BorderRegular.Vertices.Num();
	}
	return VerticesNum;
}

const FChunkLODLevel& ATerrainChunk:: GetLODMeshData(int32 LODLevel) const
{
	return LODMeshCache.LODLevels[LODLevel];
}

const FChunkLODLevel& ATerrainChunk::GetCurrentLODMeshData()
{
	return GetLODMeshData(ChunkLOD);
}

void ATerrainChunk::LoadMeshData(FChunkStaticMeshData InMeshData)
{
	FScopeLock Lock(&MeshDataLock);
	// LODMeshCache = MoveTemp(InMeshData);
	LODMeshCache = InMeshData;
}
//
// void ATerrainChunk::UploadMeshFace()
// {
// 	TRACE_CPUPROFILER_EVENT_SCOPE(ATerrainChunk::UploadMeshBorder)
// 	if (bUseChunkState && ChunkState != ETerrainChunkState::NeedsUpload) return;
// 	SetChunkState(ETerrainChunkState::Uploading);
// 	
// 	const FChunkLODLevel& MultiMeshData = GetCurrentLODMeshData();
// 	FScopeLock Lock(&MeshDataLock);
//
// 	// Border's SectionIndex is odd number.
// 	int32 SectionIndex = 1;
// 	for (const TPair<mat_type, FChunkMaterialSection>& Pair : MultiMeshData.MaterialSections)
// 	{
// 		const mat_type MaterialType = Pair.Key;
// 		const FChunkMaterialSection& MaterialEntry = Pair.Value;
// 		
// 		const FMeshData& RegularFace = MaterialEntry.BorderTransitions.Borders[CurrentLODFace];
// 		if (UMaterialInterface* Material = Manager->GetMaterial(MaterialType))
// 		{
// 			// if (bEnableWireframe)
// 			// ProceduralMesh->SetMaterial(SectionIndex,GEngine->WireframeMaterial);
// 			// else
// 			ProceduralMesh->SetMaterial(SectionIndex, Material);
// 		}
// 		ProceduralMesh->CreateMeshSection_LinearColor(
// 			SectionIndex,
// 			RegularFace.Vertices,
// 			RegularFace.Triangles,
// 			RegularFace.Normals,
// 			RegularFace.UVs,
// 			RegularFace.Colors,
// 			RegularFace.Tangents,
// 			true
// 		);
// 		SectionIndex += 2;
// 	}
// }

void ATerrainChunk::InitLODCache()
{
	constexpr int32 NumLODs = DCG_MAX_LOD_LEVEL + 1;
	const int32 NumMat = Manager->GetNumMaterials();
	LODMeshCache.Init(NumLODs, NumMat);

	ChunkLOD = 0;
	ChunkLODFace = -1;
}
