// Copyright 2025 J2K2. All Rights Reserved.

#include "Chunk/ChunkData.h"
#include "Math/VectorRegister.h" // SIMD 벡터 타입
#include "Destruct/DestructTypes.h"
#include "Async/ParallelFor.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
// 도형-AABB 겹침 여부 검사
bool ShapeOverlapsBox(const FBox& Box, const FTerrainDestructShape& ShapeData)
{
	return Box.Intersect(ShapeData.GetBounds());
}

// 도형이 AABB를 완전히 포함하는지 (full inside)
bool IsBoxCompletelyInsideShape(const FBox& Box, const FTerrainDestructShape& Shape)
{
	const FTransform ShapeTransform = Shape.GetTransform();

	switch (Shape.ShapeType)
	{
	case ETerrainDestructShapeType::Sphere:
		{
			const FVector SphereCenter = ShapeTransform.GetLocation();
			const float Radius = Shape.Radius * ShapeTransform.GetScale3D().GetMax(); // 가장 큰 축 기준
			const float RadiusSqr = FMath::Square(Radius);

			FVector Corners[8];
			Box.GetVertices(Corners);

			for (const FVector& Corner : Corners)
			{
				if ((Corner - SphereCenter).SizeSquared() > RadiusSqr)
					return false;
			}
			return true;
		}

	case ETerrainDestructShapeType::OBB:
		{
			const FTransform OBBTransform = ShapeTransform;
			FVector Corners[8];
			Box.GetVertices(Corners);

			for (const FVector& Corner : Corners)
			{
				const FVector Local = OBBTransform.InverseTransformPosition(Corner);
				if (FMath::Abs(Local.X) > Shape.BoxHalfExtent.X ||
					FMath::Abs(Local.Y) > Shape.BoxHalfExtent.Y ||
					FMath::Abs(Local.Z) > Shape.BoxHalfExtent.Z)
				{
					return false;
				}
			}
			return true;
		}

	default:
		return false;
	}
}

/*struct FShapeData
{
	union
	{
		UE::Math::TVector<float> BoxExtent;
		float SphereRadius;
		float CapsuleHeight;
		float CapsuleRadius;
	} Property;

	enum EType
	{
		Box,
		Sphere,
		Capsule,
		None
	} Type;

	FShapeData()
		: Property{UE::Math::TVector<float>(0.0f, 0.0f, 0.0f)}
		  , Type(None)
	{
	}
};



*/

mat_type FChunkData::GetMaterialType(FIntVector Coord)
{
	mat_type DominantMat = 0;
	float MaxDensity = -FLT_MAX;
	for (const auto& Pair : DensityMap)
	{
		const float D = Pair.Value.Get(Coord);
		if (D > MaxDensity)
		{
			MaxDensity = D;
			DominantMat = Pair.Key;
		}
	}
	return DominantMat;
}

/*int32 FChunkData::ModifyDensityRecursive_Parallel(
	const FIntVector& Min, const FIntVector& Max,
	int32 Size, float VoxelSize, const FVector& ChunkOrigin,
	const FShapeData& ShapeData, const FTransform& ShapeTransform,
	const FTransform& InverseTransform, const float& RadiusSquared,
	const ChunkDensityArray& MaxDensityArray,
	float Strength,
	TMap<mat_type, ChunkDensityArray>& OutDensityMap,
	TQueue<FDestructionEvent,EQueueMode::Mpsc>* OutDestructionEvents=nullptr,
	int32 CurrentDepth,
	int32 MaxDepth)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FChunkData::ModifyDensityRecursive_Parallel)
	int32 LocalModified = 0;

	const FVector WorldMin = ChunkOrigin + FVector(Min) * VoxelSize;
	const FVector WorldMax = ChunkOrigin + FVector(Max + FIntVector(1)) * VoxelSize;
	const FBox Bounds(WorldMin, WorldMax);

	if (!ShapeOverlapsBox(Bounds, ShapeData, ShapeTransform)) return 0;

	const bool bMaxDepth = CurrentDepth >= MaxDepth;
	const bool bFullyInside = IsBoxCompletelyInsideShape(Bounds, ShapeData, ShapeTransform);

	//TODO
	//Full inside 일 때는 검사 생략
	const float FadeThickness = VoxelSize * 1; // 부드러운 경계 두께 (원하는 값으로 조절)

	//전부 포함이면 8분할 할 필요가 없이 바로 처리
	//일정 깊이 이상이면 분할하는게 더 오래 걸리기에 bMaxDepth부터는 8분할로 나누지 않음
	if (bFullyInside || bMaxDepth)
	{
	    for (auto It = MaxDensityArray.RangeBegin(Min, Max);
	        It != MaxDensityArray.RangeEnd(Min, Max);
	        ++It)
	    {
	        const FIntVector LocalCoord = It->Key;
	        float MaxDensity = *It->Value;

	        float t = 1.f; // 기본은 완전 적용
			//전부 포함되지 않은 경우 데이터의 포함 여부 확인
	        if (!bFullyInside)
	        {
	            const FVector VoxelWorldPos = ChunkOrigin + FVector(LocalCoord) * VoxelSize;
	            const FVector LocalPoint = InverseTransform.TransformPosition(VoxelWorldPos);

	            bool bInside = false;
	            switch (ShapeData.Type)
	            {
	            case FShapeData::EType::Sphere:
	            {
	                float Dist = LocalPoint.Size();
	            	float Radius = FMath::Sqrt(RadiusSquared);
	                float FadeStart = Radius - FadeThickness;
	                float FadeEnd = Radius;
	                t = FMath::Clamp((FadeEnd - Dist) / FadeThickness, 0.f, 1.f);
	                bInside = Dist <= Radius;
	                // 부드러운 경계: t=1은 중심부, t=0은 외곽
	                break;
	            }
	            case FShapeData::EType::Box:
	            {
	                FVector AbsLocal = LocalPoint.GetAbs();
	                FVector BoxExtent = FVector(ShapeData.Property.BoxExtent);
	                FVector FadeStart = BoxExtent - FVector(FadeThickness);
	                FVector tVec = (FadeStart - AbsLocal) / FadeThickness;
	                tVec.X = FMath::Clamp(tVec.X, 0.f, 1.f);
	                tVec.Y = FMath::Clamp(tVec.Y, 0.f, 1.f);
	                tVec.Z = FMath::Clamp(tVec.Z, 0.f, 1.f);
	                t = FMath::Min3(tVec.X, tVec.Y, tVec.Z); // 세 방향 중 가장 바깥쪽 기준으로
	                bInside = 
	                    AbsLocal.X <= BoxExtent.X &&
	                    AbsLocal.Y <= BoxExtent.Y &&
	                    AbsLocal.Z <= BoxExtent.Z;
	                break;
	            }
	            default:
	                break;
	            }
				//만약 포함되지 않으면 스킵
	            if (!bInside)
	                continue;
	        }

	        // Soft transition
	        float BlendedStrength = Strength * t;
	        const float OldDensity = MaxDensity;
	        const float NewDensity = FMath::Clamp(OldDensity + BlendedStrength, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);

	        if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
	        {
	        	float Delta = NewDensity - OldDensity;
	        	TFunction<float(mat_type, float)> ModifyFunction = [=](mat_type Type, float f) -> float
	        	{
	        		float Result = f + BlendedStrength * ( 1 - Type / 256.f);
	        		return FMath::Clamp(Result, -1.f, 1.f);	
	        		// return f + Delta * FMath::Pow((float)(Type + 1), 0.7);
	        	};
	        	for (auto& Pair : OutDensityMap)
	        	{
	        		mat_type Type = Pair.Key;
	        		float Density = Pair.Value.Get(LocalCoord);
	        		Density = ModifyFunction(Type, Density);
	        		Pair.Value.Set(LocalCoord, Density);
	        	}
	        	if (OutDestructionEvents)
	        	{
	        		FDestructionEvent Event;
	        		Event.VoxelWorldPosition = ChunkOrigin + FVector(LocalCoord) * VoxelSize;
	        		Event.VoxelCoord=LocalCoord;
	        		Event.OldDensity = OldDensity;
	        		Event.NewDensity = NewDensity;
	        		Event.MaterialType = GetMaterialType(LocalCoord);

	        		OutDestructionEvents->Enqueue(Event);
	        		
	        	}
	            // SetDensityForAllArrays(LocalCoord, NewDensity);
	        	// if (!FMath::IsNearlyEqual(OldDensity, NewDensity, 0.5f))
	        	{
					++LocalModified;
	        	}
	        }
	    }
	    return LocalModified;
	}
	else
	{
		// 맨 처음 8분할로 공간을 잘라서 병렬로 실행
		const FIntVector Mid = (Min + Max) / 2;
		//8분할만
		if (CurrentDepth==0)
		{
			TArray<int32> LocalCounts;
			//LocalCounts.Init(0, 8);
			LocalCounts.SetNumUninitialized(8);
			ParallelFor(8, [&](int32 i)
			{
				const int dx = (i & 1);
				const int dy = (i >> 1) & 1;
				const int dz = (i >> 2) & 1;

				const FIntVector ChildMin(
					dx == 0 ? Min.X : Mid.X + 1,
					dy == 0 ? Min.Y : Mid.Y + 1,
					dz == 0 ? Min.Z : Mid.Z + 1);

				const FIntVector ChildMax(
					dx == 0 ? Mid.X : Max.X,
					dy == 0 ? Mid.Y : Max.Y,
					dz == 0 ? Mid.Z : Max.Z);

				// 쓰레드마다 독립적인 영역만 수정함 (index 충돌 없음 보장)

				LocalCounts[i] = ModifyDensityRecursive_Parallel(
					ChildMin, ChildMax, Size, VoxelSize, ChunkOrigin,
					ShapeData, ShapeTransform, InverseTransform, RadiusSquared, MaxDensityArray,
					Strength, OutDensityMap, OutDestructionEvents,CurrentDepth + 1, MaxDepth);
			});

			for (int32 Count : LocalCounts)
				LocalModified += Count;
		}
		else
		{
			//그 외 경우에는 해당 쓰레드에서 8분할로 나눠서 실행
			for (int dx = 0; dx <= 1; ++dx)
				for (int dy = 0; dy <= 1; ++dy)
					for (int dz = 0; dz <= 1; ++dz)
					{
				const FIntVector ChildMin(
					dx == 0 ? Min.X : Mid.X + 1,
					dy == 0 ? Min.Y : Mid.Y + 1,
					dz == 0 ? Min.Z : Mid.Z + 1);

				const FIntVector ChildMax(
					dx == 0 ? Mid.X : Max.X,
					dy == 0 ? Mid.Y : Max.Y,
					dz == 0 ? Mid.Z : Max.Z);
				LocalModified += ModifyDensityRecursive_Parallel(
					ChildMin, ChildMax, Size, VoxelSize, ChunkOrigin,
					ShapeData, ShapeTransform, InverseTransform, RadiusSquared, MaxDensityArray,
					Strength, OutDensityMap, OutDestructionEvents,CurrentDepth + 1, MaxDepth);
			}
		}
		return LocalModified;
	}
}*/

//나중에 ShapeTransform은 안받게?
int32 FChunkData::ModifyDensityRecursive_Parallel(
	const FIntVector& Min, const FIntVector& Max,
	int32 Size, float VoxelSize, const FVector& ChunkOrigin,
	const FTerrainDestructShape& ShapeData, const FTransform& ShapeTransform,
	const FTransform& InverseTransform,
	float Strength,
	TMap<mat_type, ChunkDensityArray>& OutDensityMap,
	TQueue<FDestructionEvent, EQueueMode::Mpsc>* OutDestructionEvents,
	int32 CurrentDepth,
	int32 MaxDepth)
{
	//TRACE_CPUPROFILER_EVENT_SCOPE(FChunkData::ModifyDensityRecursive_Parallel)
	int32 LocalModified = 0;

	const FVector WorldMin = ChunkOrigin + FVector(Min) * VoxelSize;
	const FVector WorldMax = ChunkOrigin + FVector(Max + FIntVector(1)) * VoxelSize;
	const FBox Bounds(WorldMin, WorldMax);

	if (!ShapeOverlapsBox(Bounds, ShapeData)) return 0;

	const bool bMaxDepth = CurrentDepth >= MaxDepth;
	const bool bFullyInside = IsBoxCompletelyInsideShape(Bounds, ShapeData);

	//TODO
	//Full inside 일 때는 검사 생략
	const float FadeThickness = VoxelSize * 1; // 부드러운 경계 두께 (원하는 값으로 조절)

	//전부 포함이면 8분할 할 필요가 없이 바로 처리
	//일정 깊이 이상이면 분할하는게 더 오래 걸리기에 bMaxDepth부터는 8분할로 나누지 않음
	if (bFullyInside || bMaxDepth)
	{
		for (auto It = MaxDensityArray.RangeBegin(Min, Max);
		     It != MaxDensityArray.RangeEnd(Min, Max);
		     ++It)
		{
			const FIntVector LocalCoord = It->Key;
			float MaxDensity = *It->Value;

			float t = 1.f; // 기본은 완전 적용
			//전부 포함되지 않은 경우 데이터의 포함 여부 확인
			if (!bFullyInside)
			{
				const FVector VoxelWorldPos = ChunkOrigin + FVector(LocalCoord) * VoxelSize;
				FFadeResult FadeResult = ShapeData.ComputeFadeAndContainment(
					VoxelWorldPos, InverseTransform, FadeThickness);
				if (!FadeResult.bInside)
					continue;

				t = FadeResult.FadeFactor;
			}

	        // Soft transition
	        float BlendedStrength = Strength * t;
	        const float OldDensity = MaxDensity;
			const float NewDensity = FMath::Tanh(OldDensity + BlendedStrength);
	        // const float NewDensity = FMath::Clamp(OldDensity + BlendedStrength, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);
	    	
	        if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
	        {
	        	float Delta = NewDensity - OldDensity;
	        	TFunction<float(mat_type, float)> ModifyFunction = [=](mat_type Type, float f) -> float
	        	{
	        		float Result = f + BlendedStrength * ( 1 - Type / 256.f);
					return FMath::Tanh(Result);
	        		// return FMath::Clamp(Result, -1.f, 1.f);	
	        		// return f + Delta * FMath::Pow((float)(Type + 1), 0.7);
	        	};
	        	for (auto& Pair : OutDensityMap)
	        	{
	        		mat_type Type = Pair.Key;
	        		float Density = Pair.Value.Get(LocalCoord);
	        		Density = ModifyFunction(Type, Density);
	        		Pair.Value.Set(LocalCoord, Density);
	        	}
	        	if (OutDestructionEvents)
	        	{
	        		FDestructionEvent Event;
	        		Event.VoxelWorldPosition = ChunkOrigin + FVector(LocalCoord) * VoxelSize;
	        		Event.VoxelCoord=LocalCoord;
	        		Event.OldDensity = OldDensity;
	        		Event.NewDensity = NewDensity;
	        		Event.MaterialType = GetMaterialType(LocalCoord);

					OutDestructionEvents->Enqueue(Event);
				}
				// SetDensityForAllArrays(LocalCoord, NewDensity);
				// if (!FMath::IsNearlyEqual(OldDensity, NewDensity, 0.5f))
				{
					++LocalModified;
				}
			}
		}
		return LocalModified;
	}
	else
	{
		// 맨 처음 8분할로 공간을 잘라서 병렬로 실행
		const FIntVector Mid = (Min + Max) / 2;
		//8분할만
		if (CurrentDepth == 1203)
		{
			TArray<int32> LocalCounts;
			//LocalCounts.Init(0, 8);
			LocalCounts.SetNumUninitialized(8);
			ParallelFor(8, [&](int32 i)
			{
				const int dx = (i & 1);
				const int dy = (i >> 1) & 1;
				const int dz = (i >> 2) & 1;

				const FIntVector ChildMin(
					dx == 0 ? Min.X : Mid.X + 1,
					dy == 0 ? Min.Y : Mid.Y + 1,
					dz == 0 ? Min.Z : Mid.Z + 1);

				const FIntVector ChildMax(
					dx == 0 ? Mid.X : Max.X,
					dy == 0 ? Mid.Y : Max.Y,
					dz == 0 ? Mid.Z : Max.Z);

				// 쓰레드마다 독립적인 영역만 수정함 (index 충돌 없음 보장)

				LocalCounts[i] = ModifyDensityRecursive_Parallel(
					ChildMin, ChildMax, Size, VoxelSize, ChunkOrigin,
					ShapeData, ShapeTransform, InverseTransform,
					Strength, OutDensityMap, OutDestructionEvents, CurrentDepth + 1, MaxDepth);
			});

			for (int32 Count : LocalCounts)
				LocalModified += Count;
		}
		else
		{
			//그 외 경우에는 해당 쓰레드에서 8분할로 나눠서 실행
			for (int dx = 0; dx <= 1; ++dx)
				for (int dy = 0; dy <= 1; ++dy)
					for (int dz = 0; dz <= 1; ++dz)
					{
						const FIntVector ChildMin(
							dx == 0 ? Min.X : Mid.X + 1,
							dy == 0 ? Min.Y : Mid.Y + 1,
							dz == 0 ? Min.Z : Mid.Z + 1);

				const FIntVector ChildMax(
					dx == 0 ? Mid.X : Max.X,
					dy == 0 ? Mid.Y : Max.Y,
					dz == 0 ? Mid.Z : Max.Z);
				LocalModified += ModifyDensityRecursive_Parallel(
					ChildMin, ChildMax, Size, VoxelSize, ChunkOrigin,
					ShapeData, ShapeTransform, InverseTransform,
					Strength, OutDensityMap, OutDestructionEvents,CurrentDepth + 1, MaxDepth);
			}
		}
		return LocalModified;
	}
}

int32 FChunkData::ModifyVoxelsByShape(const FTerrainDestructShape& Shape, float VoxelSize, const FIntVector& ChunkCoord,
                                      float Strength, TQueue<FDestructionEvent, EQueueMode::Mpsc>* OutDestructionEvents)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FChunkData::ModifyVoxelsByShape)

	const FVector ChunkOrigin = FVector(ChunkCoord) * (CHUNK_SIZE * VoxelSize);

	const FBox ShapeBounds = Shape.GetBounds();

	// Chunk bounds in world space
	const FVector ChunkWorldMin = ChunkOrigin + FVector(-CHUNK_MARGIN) * VoxelSize;
	const FVector ChunkWorldMax = ChunkOrigin + FVector(CHUNK_SIZE + CHUNK_MARGIN) * VoxelSize;
	const FBox ChunkBox(ChunkWorldMin, ChunkWorldMax);

	// 전체 Chunk가 파괴 범위와 겹치지 않으면 바로 탈출
	if (!ChunkBox.Intersect(ShapeBounds))
		return 0;

	const FTransform ShapeTransform = Shape.GetTransform(); // 월드 위치 + 회전 포함
	const FTransform InverseTransform = Shape.GetInverseTransform();
	int32 NumModified = ModifyDensityRecursive_Parallel(
		FIntVector(-CHUNK_MARGIN),
		FIntVector(CHUNK_SIZE + CHUNK_MARGIN),
		CHUNK_SIZE,
		VoxelSize,
		ChunkOrigin,
		Shape,
		ShapeTransform,
		InverseTransform,
		Strength,
		DensityMap,
		OutDestructionEvents,
		0, // CurrentDepth
		1 // MaxDepth
	);
	UpdateMaxDensity();
	return NumModified;
}


void FChunkData::SerializeToBytes(TArray<uint8>& OutBytes) const
{
	OutBytes.Reset();
	FMemoryWriter Writer(OutBytes, /*bIsPersistent=*/ true);

	const uint32 Version = 1;
	Writer << const_cast<uint32&>(Version);

	// bModified 저장
	Writer << const_cast<bool&>(bModified);

	// DensityMap 저장
	int32 DensityCount = DensityMap.Num();
	Writer << DensityCount;

	for (const auto& Pair : DensityMap)
	{
		mat_type MaterialType = Pair.Key;
		Writer << MaterialType;

		const ChunkDensityArray& Array = Pair.Value;
		const int32 NumElements = Array.GetNumElements();
		const float* RawPtr = Array.GetData().GetData();

		Writer.Serialize((void*)RawPtr, sizeof(float) * NumElements);
	}

	// DataMap 저장
	int32 DataCount = DataMap.Num();
	Writer << DataCount;

	for (const auto& Pair : DataMap)
	{
		mat_type MaterialType = Pair.Key;
		Writer << MaterialType;

		const ChunkVoxelDataArray& Array = Pair.Value;
		const int32 NumElements = Array.GetNumElements();
		const FVoxelData* RawPtr = Array.GetData().GetData();

		Writer.Serialize((void*)RawPtr, sizeof(FVoxelData) * NumElements);
	}
}

void FChunkData::DeserializeFromBytes(const TArray<uint8>& InBytes)
{
	FMemoryReader Reader(InBytes, /*bIsPersistent=*/ true);

	uint32 Version;
	Reader << Version;

	// bModified 읽기
	Reader << bModified;

	// DensityMap 읽기
	int32 DensityCount = 0;
	Reader << DensityCount;
	DensityMap.Empty(DensityCount);

	for (int32 i = 0; i < DensityCount; ++i)
	{
		mat_type MaterialType;
		Reader << MaterialType;

		ChunkDensityArray Array;
		float* RawPtr = Array.GetData().GetData();
		const int32 NumElements = Array.GetNumElements();

		Reader.Serialize(RawPtr, sizeof(float) * NumElements);
		DensityMap.Add(MaterialType, Array);
	}

	// DataMap 읽기
	int32 DataCount = 0;
	Reader << DataCount;
	DataMap.Empty(DataCount);

	for (int32 i = 0; i < DataCount; ++i)
	{
		mat_type MaterialType;
		Reader << MaterialType;

		ChunkVoxelDataArray Array;
		FVoxelData* RawPtr = Array.GetData().GetData();
		const int32 NumElements = Array.GetNumElements();

		Reader.Serialize(RawPtr, sizeof(FVoxelData) * NumElements);
		DataMap.Add(MaterialType, Array);
	}
}


TSet<uint8> FChunkData::CollectUsedMaterialTypes() const
{
	TArray<mat_type> KeyArray;
	DensityMap.GenerateKeyArray(KeyArray);

	return TSet<mat_type>(KeyArray);
}

void FChunkData::UpdateMaxDensity()
{
	MaxDensityArray = GetMaxDensity(MaxDensityMaterialArray);
}

ChunkDensityArray FChunkData::GetMaxDensity(ChunkMaterialArray& OutMaterials) const
{
	int32 NumElements = ChunkDensityArray::NumElements;
	ChunkDensityArray MaxDensity;
	MaxDensity.GetData().Init(CHUNK_DENSITY_MIN, NumElements);

	OutMaterials.GetData().SetNumUninitialized(NumElements); // 최대값의 material index 기록용

	for (const auto Pair : DensityMap)
	{
		int32 MaterialIndex = Pair.Key; // 또는 Pair에서 index 추출

		for (int32 i = 0; i < NumElements; ++i)
		{
			float Value = Pair.Value.GetData()[i];
			if (Value > MaxDensity.GetData()[i])
			{
				MaxDensity.GetData()[i] = Value;
				OutMaterials.GetData()[i] = MaterialIndex;
			}
		}
	}

	return MaxDensity;
}
int32 FChunkData::ModifyVoxelsByShapes(
	const TArray<const FPendingDigOperation*>& Ops,
	float VoxelSize,
	const FIntVector& ChunkCoord,
	TQueue<FDestructionEvent, EQueueMode::Mpsc>* OutDestructionEvents)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FChunkData::ModifyVoxelsByShapes)
	UpdateMaxDensity();
	const FVector ChunkOrigin = FVector(ChunkCoord) * (CHUNK_SIZE * VoxelSize);
	const FBox ChunkWorldBox = FBox(
		ChunkOrigin + FVector(-CHUNK_MARGIN) * VoxelSize,
		ChunkOrigin + FVector(CHUNK_SIZE + CHUNK_MARGIN) * VoxelSize);

	// 먼저 겹치는 Op만 필터링
	TArray<const FPendingDigOperation*> RelevantOps;
	for (const FPendingDigOperation* Op : Ops)
	{
		if (Op->Shape.GetBounds().Intersect(ChunkWorldBox))
		{
			RelevantOps.Add(Op);
		}
	}
	if (RelevantOps.Num() == 0)
	{
		return 0;
	}

	// MaxDensity 캐시
	//ChunkMaterialArray Material;
	//const ChunkDensityArray& MaxDensityArray = GetMaxDensity(Material);

	// 단일 OutDensityMap에 누적 적용
	TMap<mat_type, ChunkDensityArray> TempDensityMap = DensityMap; // 수정본

	int32 TotalModified = ModifyDensityRecursive_Parallel_Multi(
		FIntVector(-CHUNK_MARGIN),
		FIntVector(CHUNK_SIZE + CHUNK_MARGIN),
		CHUNK_SIZE,
		VoxelSize,
		ChunkOrigin,
		RelevantOps,
		TempDensityMap,
		OutDestructionEvents,
		0,
		1 // MaxDepth
	);

	// 최종 결과 적용
	if (TotalModified > 0)
	{
		DensityMap = MoveTemp(TempDensityMap);
	}UpdateMaxDensity();
	return TotalModified;
}
int32 FChunkData::ModifyDensityRecursive_Parallel_Multi(
	const FIntVector& Min, const FIntVector& Max,
	int32 Size, float VoxelSize, const FVector& ChunkOrigin,
	const TArray<const FPendingDigOperation*>& Ops,
	TMap<mat_type, ChunkDensityArray>& OutDensityMap,
	TQueue<FDestructionEvent, EQueueMode::Mpsc>* OutDestructionEvents,
	int32 CurrentDepth,
	int32 MaxDepth)
{
	int32 LocalModified = 0;

	const FVector WorldMin = ChunkOrigin + FVector(Min) * VoxelSize;
	const FVector WorldMax = ChunkOrigin + FVector(Max + FIntVector(1)) * VoxelSize;
	const FBox Bounds(WorldMin, WorldMax);

	// 이 박스에 영향 주는 Op만 추출
	TArray<const FPendingDigOperation*> SubOps;
	for (const FPendingDigOperation* Op : Ops)
	{
		if (Op->Shape.GetBounds().Intersect(Bounds))
		{
			SubOps.Add(Op);
		}
	}
	if (SubOps.Num() == 0)
		return 0;

	const bool bMaxDepth = CurrentDepth >= MaxDepth;

	// 부분적 포함 여부 검사 불필요한 경우
	if (bMaxDepth)
	{
		for (auto It = MaxDensityArray.RangeBegin(Min, Max); It != MaxDensityArray.RangeEnd(Min, Max); ++It)
		{
			const FIntVector LocalCoord = It->Key;
			float MaxDensity = *It->Value;
			const FVector VoxelWorldPos = ChunkOrigin + FVector(LocalCoord) * VoxelSize;

			float AccumulatedStrength = 0.0f;
			for (const FPendingDigOperation* Op : SubOps)
			{
				const FTransform& Inverse = Op->Shape.GetInverseTransform();
				const FFadeResult Fade = Op->Shape.ComputeFadeAndContainment(VoxelWorldPos, Inverse, VoxelSize);
				if (Fade.bInside)
				{
					AccumulatedStrength += Op->Strength * Fade.FadeFactor;
				}
			}

			if (!FMath::IsNearlyZero(AccumulatedStrength))
			{
				float OldDensity = MaxDensity;
				float NewDensity = FMath::Clamp(OldDensity + AccumulatedStrength, CHUNK_DENSITY_MIN, CHUNK_DENSITY_MAX);
				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
					for (auto& Pair : OutDensityMap)
					{
						mat_type Type = Pair.Key;
						float Density = Pair.Value.Get(LocalCoord);
						Density = FMath::Clamp(Density + AccumulatedStrength * (1 - Type / 256.f), -1.f, 1.f);
						Pair.Value.Set(LocalCoord, Density);
					}
					if (OutDestructionEvents)
					{
						FDestructionEvent Event;
						Event.VoxelWorldPosition = VoxelWorldPos;
						Event.VoxelCoord = LocalCoord;
						Event.OldDensity = OldDensity;
						Event.NewDensity = NewDensity;
						Event.MaterialType = GetMaterialType(LocalCoord);
						OutDestructionEvents->Enqueue(Event);
					}
					++LocalModified;
				}
			}
		}
		return LocalModified;
	}
	else
	{
		const FIntVector Mid = (Min + Max) / 2;
		TArray<int32> LocalCounts;
		LocalCounts.SetNumUninitialized(8);
		ParallelFor(8, [&](int32 i)
		{
			const int dx = (i & 1);
			const int dy = (i >> 1) & 1;
			const int dz = (i >> 2) & 1;

			const FIntVector ChildMin(
				dx == 0 ? Min.X : Mid.X + 1,
				dy == 0 ? Min.Y : Mid.Y + 1,
				dz == 0 ? Min.Z : Mid.Z + 1);
			const FIntVector ChildMax(
				dx == 0 ? Mid.X : Max.X,
				dy == 0 ? Mid.Y : Max.Y,
				dz == 0 ? Mid.Z : Max.Z);

			LocalCounts[i] = ModifyDensityRecursive_Parallel_Multi(
				ChildMin, ChildMax, Size, VoxelSize, ChunkOrigin,
				SubOps, OutDensityMap,
				OutDestructionEvents, CurrentDepth + 1, MaxDepth);
		});
		for (int32 Count : LocalCounts)
			LocalModified += Count;
		return LocalModified;
	}
}
