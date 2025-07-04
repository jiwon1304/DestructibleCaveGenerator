// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Object.h"
#include "MarchingCubes.generated.h"


namespace UE::Geometry
{
	class FMarchingCubes;
}

struct FChunkData;
/**
 * UProceduralMeshComponent를 위한 정보를 담고 있는 구조체
 */
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FMeshData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> Vertices;

	UPROPERTY(BlueprintReadWrite)
	TArray<int32> Triangles;

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector> Normals;

	UPROPERTY(BlueprintReadWrite)
	TArray<FVector2D> UVs;

	UPROPERTY(BlueprintReadWrite)
	TArray<FLinearColor> Colors;

	UPROPERTY(BlueprintReadWrite)
	TArray<FProcMeshTangent> Tangents;
};
USTRUCT(BlueprintType)
struct DESTRUCTIBLECAVEGENERATOR_API FMultiMeshData
{
	GENERATED_BODY()

	// MaterialType → MeshData
	UPROPERTY(BlueprintReadWrite)
	TMap<uint8, FMeshData> MaterialMeshMap;
};
/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UMarchingCubes : public UObject
{
	GENERATED_BODY()

public:
	UMarchingCubes();
	~UMarchingCubes();
	//TUniquePtr<UE::Geometry::FMarchingCubes> Marcher;
	//UE::Geometry::FMarchingCubes* Marcher=nullptr;
	/**
	 * ProceduralMeshComponent를 위한 데이터를 생성하는 CPU 코드
	 */
	// static void GenerateMesh(const FChunkData& ChunkData, FIntVector ChunkCoord,
	//                          int32 LODLevel, FMeshData& MeshData);

	/**
	 * ProceduralMeshComponent를 위한 데이터를 생성하는 ComputeShader를 호출
	 */
	FMeshData GenerateMeshGPU(const FChunkData* ChunkData, int32 LODLevel = 0);
	
	// 임계값
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float IsoLevel = 0.3f;
	
	static void GenerateMeshCPU(UE::Geometry::FMarchingCubes& Marcher,
	                            const FChunkData* ChunkData,
	                            int32 LODLevel,
	                            FMultiMeshData& OutMultiMesh);
private:
	// 마칭 큐브 테이블
	//MarchingTable.h에 선언되어있음
	//static const int32 EdgeTable[256];
	//static const int32 TriTable[256][16];
	
	// 컴퓨트 셰이더 인터페이스
	UPROPERTY()
	class UComputeShaderInterface* ComputeShader;

private:
	// CPU 계산을 위한 함수들
	// 정점 보간
	//FVector InterpolateVertex(const FIntVector& P1, const FIntVector& P2, const float V1, const float V2) const;
	
};
