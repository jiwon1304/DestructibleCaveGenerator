// Fill out your copyright notice in the Description page of Project Settings.

#include "Mesh/MarchingCubes.h"

#include "Generators/MarchingCubes.h"
#include "Chunk/ChunkData.h"
#include "Mesh/Mesher/FTransvoxelTransition.h"
#include "Mesh/Mesher/TransvoxelRegular.h"

void ConvertMeshShapeGeneratorToMeshData(const UE::Geometry::FMeshShapeGenerator* Generator,
                                         const FVector& ChunkWorldOrigin,
                                         FMeshData& OutMeshData)
{
	// 정점 변환
	const TArray<FVector3d>& InVertices = Generator->Vertices;
	OutMeshData.Vertices.Reset(InVertices.Num());
	for (const FVector3d& V : InVertices)
	{
		OutMeshData.Vertices.Add(FVector(V.X, V.Y, V.Z)+ChunkWorldOrigin);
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

	if (!Generator->Normals.IsEmpty())
	{
		const TArray<FVector3f>& InNormals = Generator->Normals;
		OutMeshData.Normals.Reset(InNormals.Num());
		for (const FVector3f& N : InNormals)
		{
			OutMeshData.Normals.Add(FVector(N.X, N.Y, N.Z));
		}
	}
	else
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
// void ConvertMeshShapeGeneratorToMultiMeshData(
// 	const UE::Geometry::FMeshShapeGenerator* Generator,
// 	const FChunkData* ChunkData,
// 	FMultiMeshData& OutMultiMeshData)
// {
	// const TArray<FVector3d>& InVertices = Generator.Vertices;
	// const TArray<UE::Geometry::FIndex3i>& InTriangles = Generator.Triangles;
	//
	// // 매 MaterialType 별로 데이터를 초기화
	// TMap<uint8, TArray<FVector>> TempVertices;
	// TMap<uint8, TArray<int32>> TempIndices;
	// TMap<uint8, TArray<FVector>> TempNormals;
	//
	// // 정점마다 노멀 초기화
	// TMap<uint8, TArray<FVector>> TempAccumulatedNormals;
	// TMap<uint8, TMap<int32, int32>> VertexIndexRemap;
	//
	// for (int32 TriIdx = 0; TriIdx < InTriangles.Num(); ++TriIdx)
	// {
	// 	const UE::Geometry::FIndex3i& Tri = InTriangles[TriIdx];
	// 	const FVector3d& V0D = InVertices[Tri.A];
	// 	const FVector3d& V1D = InVertices[Tri.B];
	// 	const FVector3d& V2D = InVertices[Tri.C];
	// 	const FVector V0 = FVector(V0D), V1 = FVector(V1D), V2 = FVector(V2D);
	//
	// 	// 삼각형 중심 좌표로 머티리얼 타입 결정
	// 	//const FIntVector Center = FIntVector((V0 + V1 + V2) / 3.f);
	// 	//const FVoxelData& Voxel = ChunkData.GetVoxelData(Center);
	// 	//각 마다 를 해서 떤 Mat 인지 정결어표투점
	// 	TMap<uint8, int32> Vote;
	// 	Vote.FindOrAdd(ChunkData->MaterialData.Get(FIntVector(V0)))++;
	// 	Vote.FindOrAdd(ChunkData->MaterialData.Get(FIntVector(V1)))++;
	// 	Vote.FindOrAdd(ChunkData->MaterialData.Get(FIntVector(V2)))++;
	// 	uint8 MatType = 0;
	// 	int32 MaxVotes = -1;
	// 	for (const auto& Pair : Vote)
	// 	{
	// 		if (Pair.Value > MaxVotes)
	// 		{
	// 			MaxVotes = Pair.Value;
	// 			MatType = Pair.Key;
	// 		}
	// 	}
	// 	//const uint8 MatType = Voxel.MaterialType;
	//
	// 	TArray<FVector>& Vertices = TempVertices.FindOrAdd(MatType);
	// 	TArray<int32>& Indices = TempIndices.FindOrAdd(MatType);
	// 	TMap<int32, int32>& Remap = VertexIndexRemap.FindOrAdd(MatType);
	// 	TArray<FVector>& Normals = TempAccumulatedNormals.FindOrAdd(MatType);
	//
	// 	auto AddVertex = [&](int32 OrigIndex) -> int32
	// 	{
	// 		if (int32* Mapped = Remap.Find(OrigIndex))
	// 			return *Mapped;
	//
	// 		int32 NewIndex = Vertices.Num();
	// 		Vertices.Add(FVector(InVertices[OrigIndex]));
	// 		Normals.Add(FVector::ZeroVector);
	// 		Remap.Add(OrigIndex, NewIndex);
	// 		return NewIndex;
	// 	};
	//
	// 	int32 A = AddVertex(Tri.A);
	// 	int32 B = AddVertex(Tri.B);
	// 	int32 C = AddVertex(Tri.C);
	// 	Indices.Add(A);
	// 	Indices.Add(B);
	// 	Indices.Add(C);
	//
	// 	// 노멀 계산
	// 	FVector Normal = FVector::CrossProduct(V2 - V0, V1 - V0).GetSafeNormal();
	// 	Normals[A] += Normal;
	// 	Normals[B] += Normal;
	// 	Normals[C] += Normal;
	// }
	//
	// // 최종 FMeshData 생성
	// OutMultiMeshData.MaterialMeshMap.Reset();
	// for (auto& Pair : TempVertices)
	// {
	// 	uint8 MatType = Pair.Key;
	// 	FMeshData MeshData;
	// 	MeshData.Vertices = MoveTemp(Pair.Value);
	// 	MeshData.Triangles = MoveTemp(TempIndices[MatType]);
	//
	// 	TArray<FVector>& Normals = TempAccumulatedNormals[MatType];
	// 	for (FVector& N : Normals)
	// 		N.Normalize();
	// 	MeshData.Normals = MoveTemp(Normals);
	//
	// 	OutMultiMeshData.MaterialMeshMap.Add(MatType, MoveTemp(MeshData));
	// }
// }
#define SUBMESH_SINGLE 1

void FCaveMarchingCubes::GenerateMesh(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh)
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
	case EMarchingCubesType::Transition:
		GenerateMeshTransition(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::DemoScene:
		GenerateMeshDemoScene(ChunkData, LODLevel, OutMultiMesh);
		break;
	case EMarchingCubesType::GPU:
		break;
	default: ;
	}
}

void FCaveMarchingCubes::GenerateMeshLegacy(
	const FChunkData* ChunkData,
	int32 LODLevel,
	FMultiMeshData& OutMultiMesh)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(GenerateMeshLegacy)
	// UE::Geometry::FMarchingCubes* Marcher = new UE::Geometry::FMarchingCubes();
	// Marcher->Reset();
	//
	// // 0~ChunkSize 범위로 정규화된 공간
	// FVector WorldMin = FVector::ZeroVector;
	// FVector WorldMax = FVector(CHUNK_SIZE-1);
	//
	// Marcher->Bounds = UE::Geometry::TAxisAlignedBox3<double>(WorldMin, WorldMax);
	// Marcher->CubeSize = 1.0f;
	// Marcher->bParallelCompute = true;
	
#ifndef SUBMESH_SINGLE
	Marcher->IsoValue = 0.0;
	ChunkDensityArray MaxDensity = ChunkData->GetMaxDensity();
	Marcher->Implicit = [&MaxDensity](UE::Math::TVector<double> Pos) -> double
	{
		FIntVector Coord = FIntVector(Pos);
		return MaxDensity.Get(Coord);
	};
	
	Marcher->Generate();
	ConvertMeshShapeGeneratorToMultiMeshData(Marcher, ChunkData,OutMultiMesh);
	Marcher->Reset();
#else
	// const TSet<uint8> MaterialTypes = ChunkData->CollectUsedMaterialTypes();
	// for (uint8 MaterialType : MaterialTypes)
	// for (const auto& Pair : ChunkData->DensityMap)
	// {
	// 	Marcher->IsoValue += 0.3;
	// 	mat_type MatType = Pair.Key;
	// 	const ChunkDensityArray& Array = Pair.Value;
	// 	Marcher->Implicit = [&Array](UE::Math::TVector<double> Pos) -> double
	// 	{
	// 		FIntVector Coord = FIntVector(Pos);
	// 		return Array.Get(Coord);
	// 	};
	//
	// 	Marcher->Generate();
	//
	// 	FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
	// 	ConvertMeshShapeGeneratorToMeshData(Marcher,/*ChunkWorldOrigin*/FVector::Zero(), OutMesh);
	// 	Marcher->Reset();
	// }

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
			// Coord = AxisTransform::TransformToZ(Coord, AxisTransform::EAxisToZ::YPlus, Array.PaddedSize);
			// Coord = AxisTransform::TransformFromZ(Coord, AxisTransform::EAxisToZ::YMinus, Array.PaddedSize);
			
			return Array.Get(Coord);
		};

		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, FVector::Zero(), TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			// TempMeshData의 내용을 OutMesh에 머지하는 로직 필요 (Add, Append 등)
			OutMesh = TempMeshData; // 예시 함수, 실제로는 직접 구현 필요
		}
		delete Marcher;
	});
#endif
}

void FCaveMarchingCubes::GenerateMeshMesher(const FChunkData* ChunkData, int32 LODLevel, FMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FVoxelMesher* Marcher = new FVoxelMesher();
		Marcher->Reset();
	
	// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i::Zero();
		constexpr UE::Geometry::FVector3i WorldMax = UE::Geometry::FVector3i(CHUNK_SIZE,CHUNK_SIZE,CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->CubeSize = 1.0f;
		Marcher->bParallelCompute =	false;

		Marcher->IsoValue += 0.3;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};


		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, FVector::Zero(), TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			// TempMeshData의 내용을 OutMesh에 머지하는 로직 필요 (Add, Append 등)
			OutMesh = TempMeshData; // 예시 함수, 실제로는 직접 구현 필요
		}
		delete Marcher;
	});
}


void FCaveMarchingCubes::GenerateMeshTransVoxel(
	const FChunkData* ChunkData,
	int32 LODLevel,
	FMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FTransvoxelRegular* Marcher = new FTransvoxelRegular();
		Marcher->Reset();
	
		// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i::Zero();
		constexpr UE::Geometry::FVector3i WorldMax = UE::Geometry::FVector3i(CHUNK_SIZE,CHUNK_SIZE,CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->CubeSize = 1.0f;
		Marcher->bParallelCompute = true;

		Marcher->IsoValue += 0.3;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};


		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, FVector::Zero(), TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			// TempMeshData의 내용을 OutMesh에 머지하는 로직 필요 (Add, Append 등)
			OutMesh = TempMeshData; // 예시 함수, 실제로는 직접 구현 필요
		}
		delete Marcher;
	});
}

void FCaveMarchingCubes::GenerateMeshTransition(const FChunkData* ChunkData, int32 LODLevel,
	FMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FTransvoxelTransition* Marcher = new FTransvoxelTransition();
		Marcher->Reset();
	
		// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i::Zero();
		constexpr UE::Geometry::FVector3i WorldMax = UE::Geometry::FVector3i(CHUNK_SIZE,CHUNK_SIZE,CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->CubeSize = 1.0f;
		Marcher->bParallelCompute = false;

		Marcher->IsoValue += 0.3;
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};


		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, FVector::Zero(), TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			// TempMeshData의 내용을 OutMesh에 머지하는 로직 필요 (Add, Append 등)
			OutMesh = TempMeshData; // 예시 함수, 실제로는 직접 구현 필요
		}
		delete Marcher;
	});
}

// UNoiseGenerator::FillChunkDataDemoScene 참고
void FCaveMarchingCubes::GenerateMeshDemoScene(const FChunkData* ChunkData, int32 LODLevel,
	FMultiMeshData& OutMultiMesh)
{
	TArray<TPair<mat_type, ChunkDensityArray>> DensityArray = ChunkData->DensityMap.Array();
	FCriticalSection MeshMapSection;

	ParallelFor(DensityArray.Num(), [&](int32 Index)
	{
		FVoxelMesher* Marcher = new FVoxelMesher();
		Marcher->Reset();
	
		// 0~ChunkSize 범위로 정규화된 공간
		const UE::Geometry::FVector3i WorldMin = UE::Geometry::FVector3i::Zero();
		constexpr UE::Geometry::FVector3i WorldMax = UE::Geometry::FVector3i(CHUNK_SIZE,CHUNK_SIZE,CHUNK_SIZE);

		Marcher->Bounds = FVoxelMesher::FVoxelAxisAlignedBox3i(WorldMin, WorldMax);
		Marcher->CubeSize = 1.0f;
		Marcher->bParallelCompute = true;

		if (Index < 3)
		{
			Marcher->IsoValue = 0.5f;
		}
		else
		{
			Marcher->IsoValue = 0.2f;
		}
		mat_type MatType = DensityArray[Index].Key;
		const ChunkDensityArray& Array = DensityArray[Index].Value;

		Marcher->Implicit = [&Array](UE::Geometry::FVector3i Pos) -> double
		{
			FIntVector Coord(Pos.X, Pos.Y, Pos.Z);
			return Array.Get(Coord);
		};


		Marcher->Generate();

		FMeshData TempMeshData;
		ConvertMeshShapeGeneratorToMeshData(Marcher, FVector::Zero(), TempMeshData);
		{
			FScopeLock Lock(&MeshMapSection);
			FMeshData& OutMesh = OutMultiMesh.MaterialMeshMap.FindOrAdd(MatType);
			// TempMeshData의 내용을 OutMesh에 머지하는 로직 필요 (Add, Append 등)
			OutMesh = TempMeshData; // 예시 함수, 실제로는 직접 구현 필요
		}
		delete Marcher;
	});
}

