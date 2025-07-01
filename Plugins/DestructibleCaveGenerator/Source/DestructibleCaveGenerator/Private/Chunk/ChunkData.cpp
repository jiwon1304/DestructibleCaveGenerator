// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkData.h"

#include <bit>

#include "Math/VectorRegister.h" // SIMD 벡터 타입

#include "Components/BoxComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"

FChunkData::FChunkData()
{
}

FVoxelData FChunkData::GetVoxelData(const FIntVector& Coord) const
{
	int32 Index = CoordToIndex(Coord);
	return VoxelData.IsValidIndex(Index) ? VoxelData[Index] : FVoxelData();
}

float FChunkData::GetDensity(const FIntVector& Coord) const
{
	int32 Index = CoordToIndex(Coord);
	if (Density.IsValidIndex(Index))
	{
#ifndef DCG_USE_BITARRAY
		return Density[Index];
#else
		return Density[Index] > 0.f  ? 1.f : -1.f;
#endif
	}
	else
	{
		return -1.f;
	}
}

void FChunkData::SetVoxelData(const FIntVector& Coord, const FVoxelData& InVoxelData)
{
	int32 Index = CoordToIndex(Coord);
	if (Density.IsValidIndex(Index))
	{
		VoxelData[Index] = InVoxelData;
	}
}

void FChunkData::SetDensity(const FIntVector& Coord, const float InDensity)
{
	int32 Index = CoordToIndex(Coord);
	if (Density.IsValidIndex(Index))
	{
#ifndef DCG_USE_BITARRAY
		Density[Index] = InDensity;
#else
		Density[Index] = InDensity > 0.f;
#endif
	}
}

int32 FChunkData::CoordToIndex(const FIntVector& Coord) const
{
	const int Stride = Size + 1;
	return Coord.Z * Stride * Stride + Coord.Y * Stride + Coord.X;
}

FIntVector FChunkData::IndexToCoord(int32 Index) const
{
	const int Stride = Size + 1;
	int32 Z = Index / (Stride * Stride);
	int32 Y = (Index / Stride) % Stride;
	int32 X = Index % Stride;
	return FIntVector(X, Y, Z);
}
bool FChunkData::IsValidCoord(const FIntVector& Coord) const
{
	return Coord.X >= 0 && Coord.X <= Size &&
		   Coord.Y >= 0 && Coord.Y <= Size &&
		   Coord.Z >= 0 && Coord.Z <= Size;
}


void FChunkData::InitializeData(int32 InChunkSize)
{
	Size = InChunkSize;
	const int Stride = Size + 1;
	const int32 NumVoxel = Stride * Stride * Stride;
	Density.SetNum(NumVoxel, EAllowShrinking::No);
	VoxelData.SetNum(NumVoxel, EAllowShrinking::No);
	bInitialized = true;
}

//TODO
//나중에 태스크로 분리 가능할듯.
bool FChunkData::ModifyVoxelsSphere(const FVector& Center, float Radius, float VoxelSize, const FIntVector& ChunkCoord, float Strength)
{
	if (!bInitialized)
	{
		return false;
	}
	
	const float RadiusSquared = FMath::Square(Radius);

	// Chunk의 월드 원점 좌표 계산
	const FVector ChunkOrigin = FVector(ChunkCoord) * (Size * VoxelSize);
	bool bModified = false;

	for (int32 z = 0; z <= Size; ++z)
		for (int32 y = 0; y <= Size; ++y)
			for (int32 x = 0; x <= Size; ++x)
			{
				FIntVector LocalCoord(x, y, z);
				int32 Index = CoordToIndex(LocalCoord);
				if (!Density.IsValidIndex(Index))
					continue;

				FVector VoxelWorldPos = ChunkOrigin + FVector(x, y, z) * VoxelSize;

				float DistSquared = FVector::DistSquared(VoxelWorldPos, Center);
				if (DistSquared > RadiusSquared)
					continue;

				//추후에 거리 기반 감쇠 적용?
				//그냥 Strength로 하는 것에 비해 이점이 없어 보여 일단 적용X
				const float OldDensity = Density[Index];
				const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.0f, 1.0f);

 				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
 					SetDensityByIndex(Index,NewDensity);
					// Density[Index] = NewDensity;
					bModified = true;
				}
			}
	return bModified;
}

int32 FChunkData::ModifyVoxelsByShape(UShapeComponent* ShapeComponent, float VoxelSize, const FIntVector& ChunkCoord, float Strength)
{
	struct FShapeData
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
		: Property{ UE::Math::TVector<float>(0.0f, 0.0f, 0.0f) }
			, Type(None)
			{}
	};
	
	if (!bInitialized)
	{
		return false;
	}
	
	if (!ShapeComponent || Density.Num() == 0)
		return false;

	const FVector ChunkOrigin = FVector(ChunkCoord) * (Size * VoxelSize);
	int32 NumModified = 0;

	FShapeData ShapeData;

	if (const USphereComponent* Sphere = Cast<USphereComponent>(ShapeComponent))
	{
		ShapeData.Type = FShapeData::EType::Sphere;
		ShapeData.Property.SphereRadius = Sphere->GetUnscaledSphereRadius();
	}
	else if (const UBoxComponent* Box = Cast<UBoxComponent>(ShapeComponent))
	{
		ShapeData.Type = FShapeData::EType::Box;
		ShapeData.Property.BoxExtent = UE::Math::TVector<float>(Box->GetUnscaledBoxExtent());
	}
	else
	{
		ShapeData.Type = FShapeData::EType::None;
	}

	const FTransform ShapeTransform = ShapeComponent->GetComponentTransform();

	/**
	 * 아직 테스트중이기 때문에 매크로로 해놓았습니다.
	 * 속도는 Parallel_SIMD > Parallel > SIMD > Serial 순입니다.
	 */
//#define FChunkData_Modify_Serial
#define FChunkData_Modify_Parallel
//#define FChunkData_Modify_SIMD
//#define FChunkData_Modify_Parallel_SIMD
	
#ifdef FChunkData_Modify_Serial
	float RadiusSquared = FMath::Square(ShapeData.Property.SphereRadius);

	for (int32 z = 0; z <= Size; ++z)
		for (int32 y = 0; y <= Size; ++y)
			for (int32 x = 0; x <= Size; ++x)
			{
				const FIntVector LocalCoord(x, y, z);
				const int32 Index = CoordToIndex(LocalCoord);
				if (!Density.IsValidIndex(Index))
					continue;
	
				const FVector VoxelWorldPos = ChunkOrigin + FVector(x, y, z) * VoxelSize;
	
				// Shape 내부에 포함되는지 판정
				const FVector LocalPoint = ShapeTransform.InverseTransformPosition(VoxelWorldPos);
	
				bool bInside = false;
	
				switch (ShapeData.Type)
				{
				case FShapeData::EType::Sphere:
					bInside = LocalPoint.X * LocalPoint.X + LocalPoint.Y * LocalPoint.Y + LocalPoint.Z * LocalPoint.Z <= RadiusSquared;
					break;

				case FShapeData::EType::Box:
					bInside =
						FMath::Abs(LocalPoint.X) <= ShapeData.Property.BoxExtent.X &&
						FMath::Abs(LocalPoint.Y) <= ShapeData.Property.BoxExtent.Y &&
						FMath::Abs(LocalPoint.Z) <= ShapeData.Property.BoxExtent.Z;
					break;
				default:
					// TODO : CapsuleComponent
					return false;
				}
	
				if (!bInside) continue;
	
				const float OldDensity = Density[Index];
				const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.0f, 1.0f);
	
				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
					SetDensityByIndex(Index,NewDensity);
					// Density[Index] = NewDensity;
					++NumModified;
				}
			}
#endif

#ifdef FChunkData_Modify_Parallel
	float RadiusSquared = FMath::Square(ShapeData.Property.SphereRadius);

	TArray<int32> NumModifiedThd;
	NumModifiedThd.SetNum(Size + 1);
	// z축을 병렬처리
	// TODO : 이미 이 함수도 ParallelFor로 실행되는데, 이거까지 그래야하는가?
	ParallelFor(Size + 1, [&](int32 z) -> void
	{
		int32 LocalNumModified = 0;
		for (int32 y = 0; y <= Size; ++y)
		{
			for (int32 x = 0; x <= Size; ++x)
			{
				const FIntVector LocalCoord(x, y, z);
				const int32 Index = CoordToIndex(LocalCoord);
				if (!Density.IsValidIndex(Index))
					continue;
	
				const FVector VoxelWorldPos = ChunkOrigin + FVector(x, y, z) * VoxelSize;
	
				// Shape 내부에 포함되는지 판정
				const FVector LocalPoint = ShapeTransform.InverseTransformPosition(VoxelWorldPos);
	
				bool bInside = false;
	
				switch (ShapeData.Type)
				{
				case FShapeData::EType::Sphere:
					{
						float DistSq = LocalPoint.X * LocalPoint.X + LocalPoint.Y * LocalPoint.Y + LocalPoint.Z * LocalPoint.Z;
						bInside = DistSq <= RadiusSquared;
						break;
					}

				case FShapeData::EType::Box:
					bInside =
						FMath::Abs(LocalPoint.X) <= ShapeData.Property.BoxExtent.X &&
						FMath::Abs(LocalPoint.Y) <= ShapeData.Property.BoxExtent.Y &&
						FMath::Abs(LocalPoint.Z) <= ShapeData.Property.BoxExtent.Z;
					break;
				default:
					return;
				}
	
				if (!bInside) continue;
	
				const float OldDensity = Density[Index];
				const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.0f, 1.0f);
	
				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
					SetDensityByIndex(Index, NewDensity);
					++LocalNumModified;
				}
			}
		}
		NumModifiedThd[z] = LocalNumModified;
	});
	
	for (int32 Num : NumModifiedThd)
	{
		NumModified += Num;
	}
#endif

#ifdef FChunkData_Modify_SIMD
	float RadiusSquared = FMath::Square(ShapeData.Property.SphereRadius);
	VectorRegister4Float RadiusSq = VectorLoadFloat1(&RadiusSquared);

    // SIMD로 한 번에 4개씩 처리
    const int32 NumVoxels = Density.Num();
	constexpr int32 Step = 4;
	// 포인터로 넣어야 할때 사용
	// 어차피 최적화 안될듯...
	constexpr float ThresholdFloat = UE_KINDA_SMALL_NUMBER;
	constexpr float PlusOne = 1.f;
	constexpr float MinusOne = -1.f;

	int32 i = 0;
	for (; i <= NumVoxels - Step; i += Step)
	{
	    FVector VoxelWorldPos[Step];
	    UE::Math::TVector<float> LocalPoints[Step];

	    for (int32 j = 0; j < Step; ++j)
	    {
	        FIntVector coord = IndexToCoord(i + j);
	        VoxelWorldPos[j] = ChunkOrigin + FVector(coord) * VoxelSize;
	        LocalPoints[j] = UE::Math::TVector<float>(ShapeTransform.InverseTransformPosition(VoxelWorldPos[j]));
	    }

		VectorRegister4Float Mask;
		
		if (ShapeData.Type == FShapeData::EType::Sphere)
		{
			VectorRegister4Float Px = MakeVectorRegister(LocalPoints[0].X, LocalPoints[1].X, LocalPoints[2].X, LocalPoints[3].X);
			VectorRegister4Float Py = MakeVectorRegister(LocalPoints[0].Y, LocalPoints[1].Y, LocalPoints[2].Y, LocalPoints[3].Y);
			VectorRegister4Float Pz = MakeVectorRegister(LocalPoints[0].Z, LocalPoints[1].Z, LocalPoints[2].Z, LocalPoints[3].Z);

			VectorRegister4Float Sq = VectorAdd(
				VectorAdd(
					VectorMultiply(Px, Px),
					VectorMultiply(Py, Py)
				),
				VectorMultiply(Pz, Pz)
			);
			Mask = VectorCompareLE(Sq, RadiusSq);
		}
		else if (ShapeData.Type == FShapeData::EType::Box)
		{
			UE::Math::TVector<float> Ext = ShapeData.Property.BoxExtent;

			VectorRegister4Float AbsX = VectorAbs(MakeVectorRegister(LocalPoints[0].X, LocalPoints[1].X, LocalPoints[2].X, LocalPoints[3].X));
			VectorRegister4Float AbsY = VectorAbs(MakeVectorRegister(LocalPoints[0].Y, LocalPoints[1].Y, LocalPoints[2].Y, LocalPoints[3].Y));
			VectorRegister4Float AbsZ = VectorAbs(MakeVectorRegister(LocalPoints[0].Z, LocalPoints[1].Z, LocalPoints[2].Z, LocalPoints[3].Z));

			VectorRegister4Float ExtX = VectorLoadFloat1(&Ext.X);
			VectorRegister4Float ExtY = VectorLoadFloat1(&Ext.Y);
			VectorRegister4Float ExtZ = VectorLoadFloat1(&Ext.Z);

			VectorRegister4Float MaskX = VectorCompareLE(AbsX, ExtX);
			VectorRegister4Float MaskY = VectorCompareLE(AbsY, ExtY);
			VectorRegister4Float MaskZ = VectorCompareLE(AbsZ, ExtZ);

			Mask = VectorBitwiseAnd(VectorBitwiseAnd(MaskX, MaskY), MaskZ);
		}
		
		VectorRegister4Float OldDensity = MakeVectorRegister(
			Density[i + 0], Density[i + 1], Density[i + 2], Density[i + 3]
		);

		VectorRegister4Float StrengthV = VectorLoadFloat1(&Strength);

		VectorRegister4Float Added = VectorAdd(OldDensity, StrengthV);
		VectorRegister4Float ClampedLow = VectorMax(Added, VectorLoadFloat1(&MinusOne));
		VectorRegister4Float NewDensity = VectorMin(ClampedLow, VectorLoadFloat1(&PlusOne));

		VectorRegister4Float Diff = VectorAbs(VectorSubtract(OldDensity, NewDensity));
		VectorRegister4Float Threshold = VectorLoadFloat1(&ThresholdFloat);
		VectorRegister4Float NearlyEqualMask = VectorCompareGE(Diff, Threshold);

		VectorRegister4Float WriteMask = VectorBitwiseAnd(Mask, NearlyEqualMask);

		alignas(16) float WriteMaskArray[4];
		VectorStore(WriteMask, WriteMaskArray);
	    				
		alignas(16) float NewDensityArray[4];
		VectorStore(NewDensity, NewDensityArray);
	}

	for (int32 j = i; j < NumVoxels; ++j)
	{
		FIntVector coord = IndexToCoord(j);
		FVector VoxelWorldPos = ChunkOrigin + FVector(coord) * VoxelSize;
		FVector LocalPoint = ShapeTransform.InverseTransformPosition(VoxelWorldPos);

		bool bInside = false;
		if (ShapeData.Type == FShapeData::EType::Sphere)
		{
			float DistSq = LocalPoint.X * LocalPoint.X + LocalPoint.Y * LocalPoint.Y + LocalPoint.Z * LocalPoint.Z;
			bInside = DistSq <= RadiusSquared;
		}
		else if (ShapeData.Type == FShapeData::EType::Box)
		{
			bInside =
				FMath::Abs(LocalPoint.X) <= ShapeData.Property.BoxExtent.X &&
				FMath::Abs(LocalPoint.Y) <= ShapeData.Property.BoxExtent.Y &&
				FMath::Abs(LocalPoint.Z) <= ShapeData.Property.BoxExtent.Z;
		}

		if (!bInside)
			continue;

		const float OldDensity = Density[j];
		const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.f, 1.f);
		if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
		{
			SetDensityByIndex(j, NewDensity);
			NumModified++;
		}
	}
#endif

#ifdef FChunkData_Modify_Parallel_SIMD
	const int32 NumVoxels = Density.Num();
	
	float RadiusSquared = FMath::Square(ShapeData.Property.SphereRadius);
	VectorRegister4Float RadiusSq = VectorLoadFloat1(&RadiusSquared);

	constexpr float ThresholdFloat = UE_KINDA_SMALL_NUMBER;
	constexpr float PlusOne = 1.f;
	constexpr float MinusOne = -1.f;

	// 병렬 처리할 batch 수 계산
	constexpr int32 NumThreads = 32;
	const int32 NumVoxelsPerThread = (NumVoxels / (NumThreads - 1) / 4) * 4; // 4개 단위로

	TArray<int32> NumModifiedThd;
	NumModifiedThd.SetNum(NumThreads);
	
	ParallelFor(NumThreads, [&](int32 ThreadIdx)
	{
		int32 LocalNumThread = 0;
		const int32 StartVoxelIdx = ThreadIdx * NumVoxelsPerThread;
		const int32 EndVoxelIdx = FMath::Min(StartVoxelIdx + NumVoxelsPerThread, NumVoxels - 4);
		
		for (int32 VoxelIdx = StartVoxelIdx; VoxelIdx < EndVoxelIdx; VoxelIdx += 4)
		{
			FVector VoxelWorldPos[4];
			UE::Math::TVector<float> LocalPoints[4];

			for (int i = 0; i < 4; i++)
			{
				FIntVector coord = IndexToCoord(VoxelIdx + i);
				VoxelWorldPos[i] = ChunkOrigin + FVector(coord) * VoxelSize;
				LocalPoints[i] = UE::Math::TVector<float>(ShapeTransform.InverseTransformPosition(VoxelWorldPos[i]));
			}

			VectorRegister4Float Mask;
			
			switch (ShapeData.Type)
			{
			case FShapeData::EType::Sphere:
				VectorRegister4Float Px = MakeVectorRegister(LocalPoints[0].X, LocalPoints[1].X, LocalPoints[2].X, LocalPoints[3].X);
				VectorRegister4Float Py = MakeVectorRegister(LocalPoints[0].Y, LocalPoints[1].Y, LocalPoints[2].Y, LocalPoints[3].Y);
				VectorRegister4Float Pz = MakeVectorRegister(LocalPoints[0].Z, LocalPoints[1].Z, LocalPoints[2].Z, LocalPoints[3].Z);

				VectorRegister4Float Sq = VectorAdd(
					VectorAdd(
						VectorMultiply(Px, Px),
						VectorMultiply(Py, Py)
					),
					VectorMultiply(Pz, Pz)
				);
				Mask = VectorCompareLE(Sq, RadiusSq);
				break;
			
			case FShapeData::EType::Box:
				UE::Math::TVector<float> Ext = ShapeData.Property.BoxExtent;

				VectorRegister4Float AbsX = VectorAbs(MakeVectorRegister(LocalPoints[0].X, LocalPoints[1].X, LocalPoints[2].X, LocalPoints[3].X));
				VectorRegister4Float AbsY = VectorAbs(MakeVectorRegister(LocalPoints[0].Y, LocalPoints[1].Y, LocalPoints[2].Y, LocalPoints[3].Y));
				VectorRegister4Float AbsZ = VectorAbs(MakeVectorRegister(LocalPoints[0].Z, LocalPoints[1].Z, LocalPoints[2].Z, LocalPoints[3].Z));

				VectorRegister4Float ExtX = VectorLoadFloat1(&Ext.X);
				VectorRegister4Float ExtY = VectorLoadFloat1(&Ext.Y);
				VectorRegister4Float ExtZ = VectorLoadFloat1(&Ext.Z);

				VectorRegister4Float MaskX = VectorCompareLE(AbsX, ExtX);
				VectorRegister4Float MaskY = VectorCompareLE(AbsY, ExtY);
				VectorRegister4Float MaskZ = VectorCompareLE(AbsZ, ExtZ);

				Mask = VectorBitwiseAnd(VectorBitwiseAnd(MaskX, MaskY), MaskZ);
				break;
				
			default:
				return;
			}
			
			VectorRegister4Float OldDensity = MakeVectorRegister(
				Density[VoxelIdx + 0], Density[VoxelIdx + 1], Density[VoxelIdx + 2], Density[VoxelIdx + 3]
			);

			VectorRegister4Float StrengthV = VectorLoadFloat1(&Strength);

			VectorRegister4Float Added = VectorAdd(OldDensity, StrengthV);
			VectorRegister4Float ClampedLow = VectorMax(Added, VectorLoadFloat1(&MinusOne));
			VectorRegister4Float NewDensity = VectorMin(ClampedLow, VectorLoadFloat1(&PlusOne));

			VectorRegister4Float Diff = VectorAbs(VectorSubtract(OldDensity, NewDensity));
			VectorRegister4Float Threshold = VectorLoadFloat1(&ThresholdFloat);
			VectorRegister4Float NearlyEqualMask = VectorCompareGE(Diff, Threshold);

			VectorRegister4Float WriteMask = VectorBitwiseAnd(Mask, NearlyEqualMask);

			alignas(16) float WriteMaskArray[4];
			VectorStore(WriteMask, WriteMaskArray);
	    					
			alignas(16) float NewDensityArray[4];
			VectorStore(NewDensity, NewDensityArray);

			for (int i = 0; i < 4; i++)
			{
				if (std::bit_cast<uint32>(WriteMaskArray[i]) != 0)
				{
					SetDensityByIndex(VoxelIdx + i, NewDensityArray[i]);
					LocalNumThread++;
				}
			}
		} // for (int32 VoxelIdx = StartVoxelIdx; VoxelIdx < EndVoxelIdx; VoxelIdx += 4)

	});

	// 남은 나머지 스칼라 처리
	const int32 StartIdx = FMath::Min((NumThreads - 1) + NumVoxelsPerThread, NumVoxels - 4);
	
	for (int32 j = StartIdx; j < NumVoxels; ++j)
	{
		FIntVector coord = IndexToCoord(j);
		FVector VoxelWorldPos = ChunkOrigin + FVector(coord) * VoxelSize;
		FVector LocalPoint = ShapeTransform.InverseTransformPosition(VoxelWorldPos);

		bool bInside = false;
		switch (ShapeData.Type)
		{
		case FShapeData::EType::Sphere:
			{
				float DistSq = LocalPoint.X * LocalPoint.X + LocalPoint.Y * LocalPoint.Y + LocalPoint.Z * LocalPoint.Z;
				bInside = DistSq <= RadiusSquared;
				break;
			}

		case FShapeData::EType::Box:
			bInside =
				FMath::Abs(LocalPoint.X) <= ShapeData.Property.BoxExtent.X &&
				FMath::Abs(LocalPoint.Y) <= ShapeData.Property.BoxExtent.Y &&
				FMath::Abs(LocalPoint.Z) <= ShapeData.Property.BoxExtent.Z;
			break;
		default:
			return false;
		}

		if (!bInside)
			continue;

		const float OldDensity = Density[j];
		const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.f, 1.f);
		if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
		{
			SetDensityByIndex(j, NewDensity);
			LocalNumThread++;
		}
		NumModifiedThd[ThreadIdx] = LocalNumThread;
	}

	for (int32 Num : NumModifiedThd)
	{
		NumModified += Num;
	}
#endif
	
	return NumModified;
}

void FChunkData::SerializeToBytes(TArray<uint8>& OutBytes) const
{
}

void FChunkData::DeserializeFromBytes(const TArray<uint8>& InBytes)
{
}
TSet<uint8> FChunkData::CollectUsedMaterialTypes() const
{
	//나중에 캐싱 고려.
	//다만 런타임 중 Mat 추가/파괴 고려해야함
	TSet<uint8> Result;
	for (const FVoxelData& Voxel : VoxelData)
	{
		Result.Add(Voxel.MaterialType);
	}
	return Result;
}
