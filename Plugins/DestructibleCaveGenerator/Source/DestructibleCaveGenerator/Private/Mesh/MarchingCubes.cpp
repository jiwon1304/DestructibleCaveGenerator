// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
// UE_DISABLE_OPTIMIZATION

#include "Mesh/MarchingCubes.h"

#include "Generators/MarchingCubes.h"
#include "Chunk/ChunkData.h"
#include "Mesh/Mesher/FTransvoxelTransition.h"
#include "Mesh/Mesher/TransvoxelRegular.h"

void ConvertMeshShapeGeneratorToMeshData(const UE::Geometry::FMeshShapeGenerator* Generator,
                                         FMeshData& OutMeshData)
{
	// 정점 변환
	const TArray<FVector3d>& InVertices = Generator->Vertices;
	OutMeshData.Vertices.Reset(InVertices.Num());
	for (const FVector3d& V : InVertices)
	{
		OutMeshData.Vertices.Add(FVector(V.X, V.Y, V.Z));
	}


	// 삼각형 인덱스 복사
	const TArray<UE::Geometry::FIndex3i>& InTriangles = Generator->Triangles;
	OutMeshData.Triangles.Reset(InTriangles.Num() * 3);
	for (const UE::Geometry::FIndex3i& Tri : InTriangles)
	{
		OutMeshData.Triangles.Add(Tri.A);
		OutMeshData.Triangles.Add(Tri.B);
		OutMeshData.Triangles.Add(Tri.C);
	}

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	{
		const TArray<FVector3f>& InNormals = Generator->Normals;
		OutMeshData.Normals.Reset(InNormals.Num());
		for (const FVector3f& N : InNormals)
		{
			OutMeshData.Normals.Add(FVector(N.X, N.Y, N.Z));
		}
	}
#else
	{
		// 노멀은 직접 계산 (Generator.Normals는 사용 안 함)
		OutMeshData.Normals.SetNumZeroed(OutMeshData.Vertices.Num());
		for (int32 i = 0; i < OutMeshData.Triangles.Num(); i += 3)
		{
			const int32 I0 = OutMeshData.Triangles[i];
			const int32 I1 = OutMeshData.Triangles[i + 1];
			const int32 I2 = OutMeshData.Triangles[i + 2];
			
			const FVector& V0 = OutMeshData.Vertices[I0];
			const FVector& V1 = OutMeshData.Vertices[I1];
			const FVector& V2 = OutMeshData.Vertices[I2];
			FVector Normal = FVector::CrossProduct(V2 - V0, V1 - V0).GetSafeNormal();
		
			OutMeshData.Normals[I0] += Normal;
			OutMeshData.Normals[I1] += Normal;
			OutMeshData.Normals[I2] += Normal;
		}
		for (FVector& N : OutMeshData.Normals)
		{
			N.Normalize();
		}
	}
#endif

	if (!Generator->UVs.IsEmpty())
	{
		const TArray<FVector2f>& InUVs = Generator->UVs;
		OutMeshData.UVs.Reset(InUVs.Num());
		for (const FVector2f& UV : InUVs)
		{
			OutMeshData.UVs.Add({UV.X, UV.Y});
		}
	}
	else
	{
	}
	OutMeshData.Tangents.Empty();
}

void FCaveMarchingCubes::GenerateMesh(const FChunkData* ChunkData, int32 LODLevel, FVoxelMultiMeshData& OutMultiMesh)
{
	switch (Type)
	{
	case EMarchingCubesType::Legacy:
		GenerateMeshLegacy(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::VoxelMesher:
		GenerateMeshMesher(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::TransVoxel:
		GenerateMeshTransVoxel(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::Regular:
		GenerateMeshRegular(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::Transition:
		GenerateMeshTransition(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::GPU:
		break;
	default: ;
	}
}

void FCaveMarchingCubes::GenerateMeshLegacy(
	const FChunkData* ChunkData,
	int32 LODLevel,
	FVoxelMultiMeshData& OutMultiMesh)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(GenerateMeshLegacy)

	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(GenerateMeshLegacy-Parellel)
		UE::Geometry::FMarchingCubes* Marcher = new UE::Geometry::FMarchingCubes();
		Marcher->Reset();
	
		// 0~ChunkSize 범위로 정규화된 공간
		FVector WorldMin = FVector::ZeroVector;
		FVector WorldMax = FVector(CHUNK_SIZE-1);

		Marcher->Bounds = UE::Geometry::TAxisAlignedBox3<double>(WorldMin, WorldMax);
		Marcher->CubeSize = 1.0f;
		Marcher->bParallelCompute = true;

		Marcher->IsoValue += 0.3;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Math::TVector<double> Pos) -> double
		{
			FIntVector Coord = FIntVector(Pos);
			return Array.Get(Coord);
		};

		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FVoxelLODResources& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			OutMesh.LOD[LODLevel].Interior = TempMeshData;
		}
		delete Marcher;
	});
}

void FCaveMarchingCubes::GenerateMeshMesher(const FChunkData* ChunkData, int32 LODLevel, FVoxelMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FVoxelMesher* Marcher = new FVoxelMesher();
		Marcher->Reset();
	
	// 0~ChunkSize 범위로 정규화된 공간
		// const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(2, 2, 2);
		// const UE::Geometry::FVector3i WorldMax =
		// 	UE::Geometry::FVector3i(CHUNK_SIZE - 2,
		// 							CHUNK_SIZE - 2,
		// 							CHUNK_SIZE - 2);
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(0, 0, 0);
		const UE::Geometry::FVector3i WorldMax =
			UE::Geometry::FVector3i(CHUNK_SIZE,
									CHUNK_SIZE,
									CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->Step = 2;
		Marcher->bParallelCompute =	false;

		Marcher->IsoValue = 0.0f;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Marcher->ImplicitGradient = [&Array](UE::Geometry::FVector3i Pos) -> FVector3f
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return -Array.GetGradient(Coord);
		};
#endif

		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FVoxelLODResources& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			OutMesh.LOD[LODLevel].Interior = TempMeshData;
		}
		delete Marcher;
	});
}


void FCaveMarchingCubes::GenerateMeshTransVoxel(
	const FChunkData* ChunkData,
	int32 LODLevel,
	FVoxelMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	float IsoValue = 0.0f;
	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FTransvoxelRegular* Marcher = new FTransvoxelRegular();
		Marcher->Reset();
	
		// 0~ChunkSize 범위로 정규화된 공간
		// const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(2, 2, 2);
		// const UE::Geometry::FVector3i WorldMax =
		// 	UE::Geometry::FVector3i(CHUNK_SIZE - 2,
		// 							CHUNK_SIZE - 2,
		// 							CHUNK_SIZE - 2);
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(0,0,0);
		const UE::Geometry::FVector3i WorldMax =
			UE::Geometry::FVector3i(CHUNK_SIZE,
									CHUNK_SIZE,
									CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->Step = 2;
		Marcher->bParallelCompute = false;

		Marcher->IsoValue = IsoValue;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Marcher->ImplicitGradient = [&Array](UE::Geometry::FVector3i Pos) -> FVector3f
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return -Array.GetGradient(Coord);
		};
#endif
		
		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FVoxelLODResources& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			OutMesh.LOD[LODLevel].Interior = TempMeshData;
		}
		delete Marcher;

		// IsoValue += 0.1;
	});
}

void FCaveMarchingCubes::GenerateMeshRegular(const FChunkData* ChunkData, int32 LODLevel,
	FVoxelMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	float IsoValue = 0;
	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FTransvoxelRegular* RegularMarcher = new FTransvoxelRegular();
		RegularMarcher->Reset();
		const int32 Step = 2;
	
		// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(Step, Step, Step);
		const UE::Geometry::FVector3i WorldMax =
			UE::Geometry::FVector3i(CHUNK_SIZE - Step,
									CHUNK_SIZE - Step,
									CHUNK_SIZE - Step);

		RegularMarcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		RegularMarcher->Step = Step;
		RegularMarcher->bParallelCompute = false;

		RegularMarcher->IsoValue = IsoValue;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		RegularMarcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		RegularMarcher->ImplicitGradient = [&Array](UE::Geometry::FVector3i Pos) -> FVector3f
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return -Array.GetGradient(Coord);
		};
#endif
		
		RegularMarcher->Generate();

		FMeshData InteriorMeshData;
		ConvertMeshShapeGeneratorToMeshData(RegularMarcher, InteriorMeshData);
				
		FMeshData MeshDataTransition[6];
		for (int i = 0; i < 6; ++i)
		{
			RegularMarcher->Reset();

			UE::Geometry::FVector3i TransitionMin, TransitionMax;

			switch (i)
			{
				case 0: // XPlus (x == CHUNK_SIZE - Step ~ CHUNK_SIZE)
					TransitionMin = UE::Geometry::FVector3i(CHUNK_SIZE - Step, 0, 0);
					TransitionMax = UE::Geometry::FVector3i(CHUNK_SIZE, CHUNK_SIZE, CHUNK_SIZE);
					break;
				case 1: // XMinus (x == 0 ~ Step)
					TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
					TransitionMax = UE::Geometry::FVector3i(Step, CHUNK_SIZE, CHUNK_SIZE);
					break;
				case 2: // YPlus (y == CHUNK_SIZE - Step ~ CHUNK_SIZE)
					TransitionMin = UE::Geometry::FVector3i(0, CHUNK_SIZE - Step, 0);
					TransitionMax = UE::Geometry::FVector3i(CHUNK_SIZE, CHUNK_SIZE, CHUNK_SIZE);
					break;
				case 3: // YMinus (y == 0 ~ Step)
					TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
					TransitionMax = UE::Geometry::FVector3i(CHUNK_SIZE, Step, CHUNK_SIZE);
					break;
				case 4: // ZPlus (z == CHUNK_SIZE - Step ~ CHUNK_SIZE)
					TransitionMin = UE::Geometry::FVector3i(0, 0, CHUNK_SIZE - Step);
					TransitionMax = UE::Geometry::FVector3i(CHUNK_SIZE, CHUNK_SIZE, CHUNK_SIZE);
					break;
				case 5: // ZMinus (z == 0 ~ Step)
					TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
					TransitionMax = UE::Geometry::FVector3i(CHUNK_SIZE, CHUNK_SIZE, Step);
					break;
			}

			RegularMarcher->Bounds = FTransvoxelRegular::FVoxelAxisAlignedBox3i(TransitionMin, TransitionMax);
			RegularMarcher->Generate();

			ConvertMeshShapeGeneratorToMeshData(RegularMarcher, MeshDataTransition[i]);
		}

		{
			FScopeLock Lock(&MeshMapSection);
			FVoxelLODResources& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			OutMesh.LOD[LODLevel].Interior = InteriorMeshData;
			for (int i = 0; i < 6; ++i)
			{
				OutMesh.LOD[LODLevel].BorderRegular.Face[i] = MeshDataTransition[i];
			}
		}
		// IsoValue += 0.3;
		delete RegularMarcher;
	});
}

void FCaveMarchingCubes::GenerateMeshTransition(const FChunkData* ChunkData, int32 LODLevel,
                                                FVoxelMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	float IsoValue = 0;
	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FTransvoxelRegular* RegularMarcher = new FTransvoxelRegular();
		RegularMarcher->Reset();
		// const int32 Step = 1u << LODLevel;
		const int32 Step = 2;
		
		// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i(Step, Step, Step);
		const UE::Geometry::FVector3i WorldMax =
			UE::Geometry::FVector3i(CHUNK_SIZE - Step,
									CHUNK_SIZE - Step,
									CHUNK_SIZE - Step);

		RegularMarcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		RegularMarcher->Step = Step;
		RegularMarcher->bParallelCompute = false;

		RegularMarcher->IsoValue = IsoValue;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		RegularMarcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		RegularMarcher->ImplicitGradient = [&Array](UE::Geometry::FVector3i Pos) -> FVector3f
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return -Array.GetGradient(Coord);
		};
#endif
		
		RegularMarcher->Generate();

		FMeshData InteriorMeshData;
		ConvertMeshShapeGeneratorToMeshData(RegularMarcher, InteriorMeshData);

		delete RegularMarcher;

		FTransvoxelTransition* TransitionMarcher = new FTransvoxelTransition();
		TransitionMarcher->Step = Step / 2;
		TransitionMarcher->bParallelCompute = false;
		TransitionMarcher->IsoValue = IsoValue;

		TransitionMarcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		TransitionMarcher->ImplicitGradient = [&Array](UE::Geometry::FVector3i Pos) -> FVector3f
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return -Array.GetGradient(Coord);
		};
#endif

		constexpr int32 InitialFace = 1;
		constexpr int32 NumFaces = InitialFace + 1;
		FMeshData MeshDataTransition[NumFaces];
		for (int i = InitialFace; i < NumFaces; ++i)
		{
			TransitionMarcher->Reset();

			TransitionMarcher->Direction = static_cast<FTransvoxelTransition::EWorldZMapping>(i);
			UE::Geometry::FVector3i TransitionMin(0,0,0);
			UE::Geometry::FVector3i TransitionMax(CHUNK_SIZE, CHUNK_SIZE, CHUNK_SIZE);

			TransitionMarcher->Bounds = FTransvoxelRegular::FVoxelAxisAlignedBox3i(TransitionMin, TransitionMax);
			TransitionMarcher->Generate();

			ConvertMeshShapeGeneratorToMeshData(TransitionMarcher, MeshDataTransition[i]);
		}
		delete TransitionMarcher;

		{
			FScopeLock Lock(&MeshMapSection);
			FVoxelLODResources& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			OutMesh.LOD[LODLevel].Interior = InteriorMeshData;
			for (int i = InitialFace; i < NumFaces; ++i)
			{
				OutMesh.LOD[LODLevel].BorderRegular.Face[i] = MeshDataTransition[i];
			}
		}
		IsoValue += 0.3;
	});
}

