// Fill out your copyright notice in the Description page of Project Settings.


#include "Generators/MarchingCubes.h"
#include "Mesh/MarchingCubes.h"
#include "Utils/VoxelUtils.h"
#include "ProceduralMeshComponent.h"
#include "Chunk/ChunkData.h"
#include "ProfileTimerSubsystem.h"
UMarchingCubes::UMarchingCubes()
{
	//Marcher = MakeUnique<UE::Geometry::FMarchingCubes>();
	/*Marcher = new UE::Geometry::FMarchingCubes();
	Marcher->bParallelCompute = true;
	Marcher->bEnableValueCaching = true;*/
}

UMarchingCubes::~UMarchingCubes()
{
}

void ConvertMeshShapeGeneratorToMeshData(const UE::Geometry::FMeshShapeGenerator& Generator, FMeshData& OutMeshData)
{
	// 정점 변환
	const TArray<FVector3d>& InVertices = Generator.Vertices;
	OutMeshData.Vertices.Reset(InVertices.Num());
	for (const FVector3d& V : InVertices)
	{
		OutMeshData.Vertices.Add(FVector(V.X, V.Y, V.Z));
	}

	// 삼각형 인덱스 복사
	const TArray<UE::Geometry::FIndex3i>& InTriangles = Generator.Triangles;
	OutMeshData.Triangles.Reset(InTriangles.Num() * 3);
	for (const UE::Geometry::FIndex3i& Tri : InTriangles)
	{
		OutMeshData.Triangles.Add(Tri.A);
		OutMeshData.Triangles.Add(Tri.B);
		OutMeshData.Triangles.Add(Tri.C);
	}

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
		//FVector Normal = FVector::CrossProduct(V2 - V0, V1 - V0).GetUnsafeNormal();
		//OutMeshData.Normals[OutMeshData.Triangles[i]] = OutMeshData.Normals[OutMeshData.Triangles[i+1]] = OutMeshData.Normals[OutMeshData.Triangles[i+2]] = Normal;
		/*OutMeshData.Normals[OutMeshData.Triangles[i]] += Normal;
		OutMeshData.Normals[OutMeshData.Triangles[i + 1]] += Normal;
		OutMeshData.Normals[OutMeshData.Triangles[i + 2]] += Normal;*/
	}
	for (FVector& N : OutMeshData.Normals)
	{
		N.Normalize();
	}

	// UVs는 없으면 빈 배열
	//OutMeshData.UVs.Init(FVector2D::ZeroVector, OutMeshData.Vertices.Num());

	// 컬러는 기본값
	//OutMeshData.Colors.Init(FLinearColor::White, OutMeshData.Vertices.Num());

	// 탄젠트는 현재 미생성
	OutMeshData.Tangents.Empty();
}

/*void UMarchingCubes::GenerateMesh(const UChunkData* ChunkData, FIntVector ChunkCoord, int32 LODLevel, FMeshData& MeshData)
{
    if (!ChunkData) return;

    const int32 ChunkSize = ChunkData->ChunkSize;
    //const float VoxelSize = 1.0f/static_cast<float>(ChunkSize);
    
    //FVector WorldMin = FVector(ChunkCoord) * ChunkSize * VoxelSize;
    //FVector WorldMax = WorldMin + FVector(ChunkSize * VoxelSize);
    FVector WorldMin = FVector::ZeroVector;
    FVector WorldMax = FVector(ChunkSize,ChunkSize,ChunkSize);
    UE_LOG(LogTemp, Warning, TEXT("MarchingCubes::GenerateMesh %d %d"),Marcher->Vertices.Num(),Marcher->Triangles.Num());
    Marcher->Bounds = UE::Geometry::TAxisAlignedBox3<double>(WorldMin, WorldMax);
    Marcher->CubeSize = 1;
    Marcher->IsoValue = 0.0;

    Marcher->Implicit = [=](UE::Math::TVector<double> Pos) -> double {
        // 이미 Pos는 (0~ChunkSize) 범위
        FIntVector Coord = FIntVector(FMath::FloorToInt(Pos.X), FMath::FloorToInt(Pos.Y), FMath::FloorToInt(Pos.Z));
        if (!ChunkData->IsValidCoord(Coord))
            return 1.0;
        return ChunkData->VoxelArray[ChunkData->CoordToIndex(Coord)].Density;
    };

    
    Marcher->Generate();
    ConvertMeshShapeGeneratorToMeshData(*Marcher, MeshData); // FMeshData로 복사

    // Convert results to MeshData...
}*/
static int c=0;
void UMarchingCubes::GenerateMesh(const UChunkData* ChunkData, FIntVector ChunkCoord,
                                  int32 LODLevel, FMeshData& MeshData)
{
	if (!ChunkData) return;
	//FString str = "B"+FString::FromInt(c++);
	//PROFILE_BEGIN(str)
	const TArray<FVoxelData>& Voxels = ChunkData->VoxelArray;
	TArray<FVector>& Vertices = MeshData.Vertices;
	TArray<int32>& Indices = MeshData.Triangles;
	TArray<FVector>& Normals = MeshData.Normals;

	const int ChunkSize = ChunkData->ChunkSize;

	MCUtils::GenerateVerticesFromScalarField(ChunkData->VoxelArray, Vertices, ChunkSize, ChunkCoord);
	// 이건 새로 구현해야 할 수도 있음
	MCUtils::GenerateIndicesFromScalarField(ChunkData->VoxelArray, Indices, ChunkSize); // 마찬가지

	// 노멀 계산 (임시 단순법)
	Normals.SetNum(Vertices.Num());
	for (int32 i = 0; i < Indices.Num(); i += 3)
	{
		const FVector& V0 = Vertices[Indices[i]];
		const FVector& V1 = Vertices[Indices[i + 1]];
		const FVector& V2 = Vertices[Indices[i + 2]];
		FVector Normal = FVector::CrossProduct(V2 - V0, V1 - V0).GetSafeNormal();
		Normals[Indices[i]] = Normals[Indices[i + 1]] = Normals[Indices[i + 2]] = Normal;
	}
	//PROFILE_END(str)
}
void UMarchingCubes::GenerateMeshCPU(UE::Geometry::FMarchingCubes& Marcher,
                                     const UChunkData* ChunkData,
                                     int32 LODLevel,
                                     FMeshData& OutMeshData)
{
	if (!ChunkData) return;

	const int32 ChunkSize = ChunkData->ChunkSize;

	//Marcher.Clear(); // 반드시 클리어

	// 0~ChunkSize 범위로 정규화된 공간
	FVector WorldMin = FVector::ZeroVector;
	FVector WorldMax = FVector(ChunkSize-1);

	Marcher.Bounds = UE::Geometry::TAxisAlignedBox3<double>(WorldMin, WorldMax);
	Marcher.CubeSize = 1.0;
	Marcher.IsoValue = 0.0;

	Marcher.Implicit = [=](UE::Math::TVector<double> Pos) -> double
	{
		FIntVector Coord = FIntVector(Pos);
		/*FIntVector Coord = FIntVector(
			static_cast<int32>(FMath::FloorToDouble(Pos.X)),
			static_cast<int32>(FMath::FloorToDouble(Pos.Y)),
			static_cast<int32>(FMath::FloorToDouble(Pos.Z))
		);*/
		if (!ChunkData->IsValidCoord(Coord))
		{
			return 1.0;
		}
		return ChunkData->VoxelArray[ChunkData->CoordToIndex(Coord)].Density;
	};
	//FString str = "B"+FString::FromInt(c++);
	//PROFILE_BEGIN(str)
	Marcher.bParallelCompute=false;
	Marcher.Generate();
	ConvertMeshShapeGeneratorToMeshData(Marcher, OutMeshData);
	//PROFILE_END(str)
}

FMeshData UMarchingCubes::GenerateMeshGPU(const class UChunkData* ChunkData, int32 LODLevel)
{
	return FMeshData();
}
