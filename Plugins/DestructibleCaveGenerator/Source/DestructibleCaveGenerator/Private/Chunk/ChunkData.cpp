// Fill out your copyright notice in the Description page of Project Settings.


#include "Chunk/ChunkData.h"

#include "Components/BoxComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"

UChunkData::UChunkData()
{
}

FVoxelData UChunkData::GetVoxel(const FIntVector& Coord) const
{
	int32 Index = CoordToIndex(Coord);
	return VoxelArray.IsValidIndex(Index) ? VoxelArray[Index] : FVoxelData();
}

void UChunkData::SetVoxel(const FIntVector& Coord, const FVoxelData& VoxelData)
{
	int32 Index = CoordToIndex(Coord);
	if (VoxelArray.IsValidIndex(Index))
	{
		VoxelArray[Index] = VoxelData;
	}
}

void UChunkData::SetDensity(const FIntVector& Coord, const float InDensity)
{
	int32 Index = CoordToIndex(Coord);
	if (VoxelArray.IsValidIndex(Index))
	{
		VoxelArray[Index].Density = InDensity;
	}
}

int32 UChunkData::CoordToIndex(const FIntVector& Coord) const
{
	const int Stride = ChunkSize + 1;
	return Coord.Z * Stride * Stride + Coord.Y * Stride + Coord.X;
}

FIntVector UChunkData::IndexToCoord(int32 Index) const
{
	const int Stride = ChunkSize + 1;
	int32 Z = Index / (Stride * Stride);
	int32 Y = (Index / Stride) % Stride;
	int32 X = Index % Stride;
	return FIntVector(X, Y, Z);
}
bool UChunkData::IsValidCoord(const FIntVector& Coord) const
{
	return Coord.X >= 0 && Coord.X <= ChunkSize &&
		   Coord.Y >= 0 && Coord.Y <= ChunkSize &&
		   Coord.Z >= 0 && Coord.Z <= ChunkSize;
}


void UChunkData::InitializeData(int32 InChunkSize)
{
	ChunkSize = InChunkSize;
	const int Stride = ChunkSize + 1;
	VoxelArray.SetNum(Stride * Stride * Stride);
}
//TODO
//나중에 태스크로 분리 가능할듯.
bool UChunkData::ModifyVoxelsSphere(const FVector& Center, float Radius, float VoxelSize, const FIntVector& ChunkCoord, float Strength)
{
	if (VoxelArray.Num() == 0)
		return false;
	const float RadiusSquared = FMath::Square(Radius);

	// Chunk의 월드 원점 좌표 계산
	const FVector ChunkOrigin = FVector(ChunkCoord) * (ChunkSize * VoxelSize);
	bool bModified = false;

	for (int32 z = 0; z <= ChunkSize; ++z)
		for (int32 y = 0; y <= ChunkSize; ++y)
			for (int32 x = 0; x <= ChunkSize; ++x)
			{
				FIntVector LocalCoord(x, y, z);
				int32 Index = CoordToIndex(LocalCoord);
				if (!VoxelArray.IsValidIndex(Index))
					continue;

				FVector VoxelWorldPos = ChunkOrigin + FVector(x, y, z) * VoxelSize;

				float DistSquared = FVector::DistSquared(VoxelWorldPos, Center);
				if (DistSquared > RadiusSquared)
					continue;

				//추후에 거리 기반 감쇠 적용?
				//그냥 Strength로 하는 것에 비해 이점이 없어 보여 일단 적용X
				const float OldDensity = VoxelArray[Index].Density;
				const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.0f, 1.0f);

 				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
					VoxelArray[Index].Density = NewDensity;
					bModified = true;
				}
			}
	return bModified;
}
bool UChunkData::ModifyVoxelsByShape(UShapeComponent* ShapeComponent, float VoxelSize, const FIntVector& ChunkCoord, float Strength)
{
	if (!ShapeComponent || VoxelArray.Num() == 0)
		return false;

	const FVector ChunkOrigin = FVector(ChunkCoord) * (ChunkSize * VoxelSize);
	bool bModified = false;

	// Shape의 월드 Transform
	const FTransform ShapeTransform = ShapeComponent->GetComponentTransform();

	for (int32 z = 0; z <= ChunkSize; ++z)
		for (int32 y = 0; y <= ChunkSize; ++y)
			for (int32 x = 0; x <= ChunkSize; ++x)
			{
				const FIntVector LocalCoord(x, y, z);
				const int32 Index = CoordToIndex(LocalCoord);
				if (!VoxelArray.IsValidIndex(Index))
					continue;

				const FVector VoxelWorldPos = ChunkOrigin + FVector(x, y, z) * VoxelSize;

				// Shape 내부에 포함되는지 판정
				const FVector LocalPoint = ShapeTransform.InverseTransformPosition(VoxelWorldPos);

				bool bInside = false;

				if (const USphereComponent* Sphere = Cast<USphereComponent>(ShapeComponent))
				{
					const float Radius = Sphere->GetUnscaledSphereRadius();
					bInside = LocalPoint.SizeSquared() <= FMath::Square(Radius);
				}
				else if (const UBoxComponent* Box = Cast<UBoxComponent>(ShapeComponent))
				{
					const FVector Extent = Box->GetUnscaledBoxExtent();
					bInside = FMath::Abs(LocalPoint.X) <= Extent.X &&
							  FMath::Abs(LocalPoint.Y) <= Extent.Y &&
							  FMath::Abs(LocalPoint.Z) <= Extent.Z;
				}
				else
				{
					// TODO: UCapsuleComponent 등 확장 가능
					continue;
				}

				if (!bInside) continue;

				const float OldDensity = VoxelArray[Index].Density;
				const float NewDensity = FMath::Clamp(OldDensity + Strength, -1.0f, 1.0f);

				if (!FMath::IsNearlyEqual(OldDensity, NewDensity, KINDA_SMALL_NUMBER))
				{
					VoxelArray[Index].Density = NewDensity;
					bModified = true;
				}
			}

	return bModified;
}

void UChunkData::SerializeToBytes(TArray<uint8>& OutBytes) const
{
}

void UChunkData::DeserializeFromBytes(const TArray<uint8>& InBytes)
{
}
