// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MarchingCubes.generated.h"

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
	TArray<FColor> VertexColors;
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

	// 메시 생성
	UFUNCTION(BlueprintCallable)
	FMeshData GenerateMesh(const class UChunkData* ChunkData, int32 LODLevel = 0);

	// GPU 가속 지원
	UFUNCTION(BlueprintCallable)
	FMeshData GenerateMeshGPU(const class UChunkData* ChunkData, int32 LODLevel = 0);

	// 임계값
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float IsoLevel = 0.5f;

private:
	// 마칭 큐브 테이블
	static const int32 EdgeTable[256];
	static const int32 TriTable[256][16];

	// 정점 보간
	FVector InterpolateVertex(const FVector& P1, const FVector& P2, float V1, float V2) const;

	// 컴퓨트 셰이더 인터페이스
	UPROPERTY()
	class UComputeShaderInterface* ComputeShader;
};
