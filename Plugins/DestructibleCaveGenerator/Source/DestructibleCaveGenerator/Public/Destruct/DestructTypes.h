// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DestructTypes.generated.h"

UENUM(BlueprintType)
enum class ETerrainDestructShapeType : uint8
{
	Sphere     UMETA(DisplayName="Sphere"),
	OBB        UMETA(DisplayName="Oriented Box"),
	Cone       UMETA(DisplayName="Cone"),
	//Box,
	// Capsule, Cylinder, Mesh 등 확장 가능
};
struct FFadeResult
{
	bool bInside = false;
	float FadeFactor = 0.f;
};
USTRUCT(BlueprintType)
struct FTerrainDestructShape
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape")
	ETerrainDestructShapeType ShapeType = ETerrainDestructShapeType::Sphere;

	/** 사용자 설정용 로컬 Transform (위치, 회전, 스케일) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape")
	FTransform LocalTransform = FTransform::Identity;

	/** 컴포넌트 기준 Transform (게임 중 외부에서 설정됨, 에디터에서 노출 안 함) */
	UPROPERTY(Transient)
	FTransform ComponentWorldTransform = FTransform::Identity;

	/** Sphere 반지름 (스케일 포함되기 전 값) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape", meta = (EditCondition = "ShapeType == ETerrainDestructShapeType::Sphere"))
	float Radius = 300.0f;

	/** OBB 크기 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape", meta = (EditCondition = "ShapeType == ETerrainDestructShapeType::OBB"))
	FVector BoxHalfExtent = FVector(200.0f);
	
	/** Cone 용 - 반지름 (Base Radius) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape", meta = (EditCondition = "ShapeType == ETerrainDestructShapeType::Cone"))
	float ConeRadius = 300.0f;

	/** Cone 용 - Transform 원점으로부터 원판(Base)까지의 거리 (+X축 반대방향) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape", meta = (EditCondition = "ShapeType == ETerrainDestructShapeType::Cone", ClampMin = "0.0", DisplayName = "Distance to Base"))
	float DistanceToBase = 100.0f;

	/** Cone 용 - Transform 원점으로부터 꼭지점(Tip)까지의 거리 (+X축 방향) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruct Shape", meta = (EditCondition = "ShapeType == ETerrainDestructShapeType::Cone", ClampMin = "0.0", DisplayName = "Distance to Tip"))
	float DistanceToTip = 400.0f;
	
	/** 최종 월드 기준 Transform 반환 (Component 기준 × 로컬 오프셋) */
	FTransform GetTransform() const
	{
		return LocalTransform * ComponentWorldTransform;
	}

	/** Bound 박스 계산 (변환 적용 후) */
	FBox GetBounds() const;
	FFadeResult ComputeFadeAndContainment(const FVector& WorldPoint, const FTransform& InverseTransform, float FadeThickness) const;

};
/**
 * Holds voxel positions grouped by material type.
 */
USTRUCT(BlueprintType)
struct FPerMaterialVoxels
{
	GENERATED_BODY()

	/** Material ID used for this group of voxels */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "Material type (ID) associated with this group of voxels."))
	uint8 MaterialType=0;

	/** World positions of voxels that share the same material */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "World-space positions of voxels with the same material type."))
	TArray<FVector> VoxelPositions;
};
/**
 * Describes a single voxel modification event, including position and density change.
 */
USTRUCT(BlueprintType)
struct FDestructionEvent
{
	GENERATED_BODY()

	/** World-space position of the modified voxel */
	UPROPERTY(BlueprintReadOnly, Category = "Destruction", meta = (ToolTip = "World-space position of the voxel that was modified."))
	FVector VoxelWorldPosition=FVector::ZeroVector;
	
	/** Voxel coordinate within its chunk */
	UPROPERTY(BlueprintReadOnly, Category = "Destruction", meta = (ToolTip = "Local voxel coordinate inside the chunk."))
	FIntVector VoxelCoord=FIntVector::ZeroValue;

	/** Material type of the voxel before/after modification */
	UPROPERTY(BlueprintReadOnly, Category = "Destruction", meta = (ToolTip = "Material type (ID) of the voxel."))
	uint8 MaterialType=0;

	/** Density before destruction */
	UPROPERTY(BlueprintReadOnly, Category = "Destruction", meta = (ToolTip = "Original density of the voxel before modification."))
	float OldDensity=0.0f;

	/** Density after destruction */
	UPROPERTY(BlueprintReadOnly, Category = "Destruction", meta = (ToolTip = "New density of the voxel after modification."))
	float NewDensity=0.0f;
};
/**
 * Aggregated context for a destruction operation, including affected voxels and shape.
 */
USTRUCT(BlueprintType)
struct FDestructionEventContext
{
	GENERATED_BODY()

	/** Center of the destructive shape in world space */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "Shape used at destruct"))
	FTerrainDestructShape DestructShape;

	/** Chunk coordinate where the destruction occurred */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "Coordinate of the chunk that was affected by destruction."))
	FIntVector ChunkCoord=FIntVector::ZeroValue;

	/** List of individual voxel destruction events */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "List of individual voxels that were modified in this chunk."))
	TArray<FDestructionEvent> Events;

	/** Per-material voxel world positions for optimized visualization or grouping */
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "Voxel world positions grouped by material type."))
	TArray<FPerMaterialVoxels> PerMaterialVoxelPositions;
};
