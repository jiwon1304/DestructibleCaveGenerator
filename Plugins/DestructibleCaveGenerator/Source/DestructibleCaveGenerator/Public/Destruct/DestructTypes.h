// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/Vector.h" // FVector, FVector::GetTypeHash
#include "Math/Quat.h"   // FQuat, FQuat::GetTypeHash
#include "Math/Transform.h"
#include "Hash/CityHash.h" // HashCombine, GetTypeHash helpers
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
private:
	/** 사용자 설정용 로컬 Transform (위치, 회전, 스케일) */
	UPROPERTY()
	FTransform LocalTransform = FTransform::Identity;

	/** 컴포넌트 기준 Transform (게임 중 외부에서 설정됨, 에디터에서 노출 안 함) */
	UPROPERTY()
	FTransform ComponentWorldTransform = FTransform::Identity;
	
	FTransform CachedWorldTransform;
	FTransform CachedInverseTransform;
	FBox CachedBounds;

public:
	void SetLocalTransform(const FTransform& InLocal);
	void SetComponentWorldTransform(const FTransform& InWorld);
	// Getter: 단순 반환
	const FTransform& GetTransform() const { return CachedWorldTransform; }
	const FTransform& GetInverseTransform() const { return CachedInverseTransform; }
	const FBox& GetBounds() const { return CachedBounds; }

	// 초기 캐시 수동 호출 (EditAnywhere에서 변경된 값으로 적용하려면)
	void UpdateCachedData();

	FFadeResult ComputeFadeAndContainment(const FVector& WorldPoint, float FadeThickness) const;


};
// 근사 비교 헬퍼
inline bool NearlyEqual(float A, float B, float Tol = KINDA_SMALL_NUMBER) { return FMath::Abs(A - B) <= Tol; }
inline bool NearlyEqual(const FVector& A, const FVector& B, float Tol = KINDA_SMALL_NUMBER) { return A.Equals(B, Tol); }

// 동등 비교
FORCEINLINE bool operator==(const FTerrainDestructShape& L, const FTerrainDestructShape& R)
{
	if (L.ShapeType != R.ShapeType) return false;

	// 공통 파라미터 비교
	bool bCommon =
		NearlyEqual(L.Radius, R.Radius) &&
		NearlyEqual(L.BoxHalfExtent, R.BoxHalfExtent) &&
		NearlyEqual(L.ConeRadius, R.ConeRadius) &&
		NearlyEqual(L.DistanceToBase, R.DistanceToBase) &&
		NearlyEqual(L.DistanceToTip, R.DistanceToTip);

	// (월드 트랜스폼까지 키에 포함하고 싶으면)
	// FTransform은 직접 Equals가 없으니 구성요소로 비교
	const FTransform& LW = L.GetTransform();
	const FTransform& RW = R.GetTransform();
	bCommon = bCommon &&
		NearlyEqual(LW.GetLocation(), RW.GetLocation()) &&
		(LW.GetRotation().Equals(RW.GetRotation(), KINDA_SMALL_NUMBER)) && // FQuat::Equals
		NearlyEqual(LW.GetScale3D(), RW.GetScale3D());

	return bCommon;
}

// 해시
FORCEINLINE uint32 GetTypeHash(const FTerrainDestructShape& S)
{
	uint32 H = ::GetTypeHash(static_cast<uint8>(S.ShapeType));

	// 파라미터들
	H = HashCombine(H, GetTypeHash(S.Radius));
	H = HashCombine(H, GetTypeHash(S.BoxHalfExtent));
	H = HashCombine(H, GetTypeHash(S.ConeRadius));
	H = HashCombine(H, GetTypeHash(S.DistanceToBase));
	H = HashCombine(H, GetTypeHash(S.DistanceToTip));

	// (월드 트랜스폼을 키에 포함하려면 — 포함하지 않으면 주석 처리)
	const FTransform& W = S.GetTransform();
	H = HashCombine(H, GetTypeHash(W.GetLocation()));
	// 회전은 쿼터니언 성질 때문에 축약해서 해시: X,Y,Z,W를 조합
	const FQuat Q = W.GetRotation();
	H = HashCombine(H, HashCombine(::GetTypeHash(Q.X), HashCombine(::GetTypeHash(Q.Y), HashCombine(::GetTypeHash(Q.Z), ::GetTypeHash(Q.W)))));
	H = HashCombine(H, GetTypeHash(W.GetScale3D()));

	return H;
}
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
	UPROPERTY(BlueprintReadWrite, Category = "Destruction", meta = (ToolTip = "Shapes used at destruct"))
	TArray<FTerrainDestructShape> DestructShapes;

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
struct FPendingDigOperation
{
	FTerrainDestructShape Shape;
	float Strength;
	FPendingDigOperation(const FTerrainDestructShape& InShape, float InStrength)
		: Shape(InShape), Strength(InStrength) {}
};