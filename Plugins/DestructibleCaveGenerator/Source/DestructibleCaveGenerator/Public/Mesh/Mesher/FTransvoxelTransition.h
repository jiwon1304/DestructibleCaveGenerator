// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TransvoxelRegular.h"

/**
 * Transition Block을 만드는 클래스입니다.
 * 내부에서는 +z 방향이 full-res -> half-res 방향이기 때문에 BlockDirection을 해당 방향으로 해야
 * world coordinate에서 정확한 방향이 나옵니다.
 * z값이 [0, FullResolutionStep]인 cell들만 transition cell이 되고,
 * [FullResolutionStep, Chunksize]에서는 regular cell입니다.
 *
 * 내부 동작 과정
 * ChunkData를 받음
 * evaluate하고 
 *
 *
 * 
 */
class FTransvoxelTransition : public FTransvoxelRegular
{
protected:
	// 6 --- 7 --- 8		B --------- C
	// |	  |		|		|			|
	// 3 --- 4 --- 5		|			|
	// |	  |  	|		|			|
	// 0 --- 1 --- 2		9 --------- A
	//
	// y
	// |
	// + -- x
	// assume transition direction is +z
	struct FTransitionCell
	{
		union
		{
			struct
			{
				FVoxelVector3i FullResIndices[9];
				FVoxelVector3i HalfResIndices[4];
			};
			FVoxelVector3i i[13]; // index
		};
		
		union
		{
			struct
			{
				Real FullResSamples[9];
				Real HalfResSamples[4];
			};
			Real f[13]; // float
		};

		FRegularCell ToRegularCell() const
		{
			FRegularCell Cell;
			Cell.i[0] = i[0x0];
			Cell.i[1] = i[0x2];
			Cell.i[2] = i[0x6];
			Cell.i[3] = i[0x8];
			Cell.i[4] = i[0x9];
			Cell.i[5] = i[0xA];
			Cell.i[6] = i[0xB];
			Cell.i[7] = i[0xC];

			Cell.f[0] = f[0x0];
			Cell.f[1] = f[0x2];
			Cell.f[2] = f[0x6];
			Cell.f[3] = f[0x8];
			Cell.f[4] = f[0x9];
			Cell.f[5] = f[0xA];
			Cell.f[6] = f[0xB];
			Cell.f[7] = f[0xC];

			return Cell;
		}
	};
public:
	enum class EWorldZMapping : uint8
	{
		WorldX_Plus, // world +X == local +Z
		WorldY_Plus, // world +Y == local +Z
		WorldZ_Plus, // world +Z == local +Z (기본)
		WorldX_Minus, // world -X == local +Z
		WorldY_Minus, // world -Y == local +Z
		WorldZ_Minus  // world -Z == local +Z
	} Direction;

	/** Full-resolution face에서 sampling하는 간격입니다. */
	
	FVector corner_pos(const FVoxelVector3i& IJK)
	{
		switch (Direction)
		{
		case EWorldZMapping::WorldX_Plus: // world +X == local +Z
			return FVector(
				Bounds.Min.X + CubeSize * IJK.Z,
				Bounds.Min.Y + CubeSize * IJK.Y,
				Bounds.Min.Z + CubeSize * IJK.X);
		case EWorldZMapping::WorldY_Plus: // world +Y == local +Z
			return FVector(
				Bounds.Min.X + CubeSize * IJK.X,
				Bounds.Min.Y + CubeSize * IJK.Z,
				Bounds.Min.Z + CubeSize * IJK.Y);
		case EWorldZMapping::WorldZ_Plus: // world +Z == local +Z
			return FVector(
				Bounds.Min.X + CubeSize * IJK.X,
				Bounds.Min.Y + CubeSize * IJK.Y,
				Bounds.Min.Z + CubeSize * IJK.Z);
		case EWorldZMapping::WorldX_Minus: // world -X == local +Z
			return FVector(
				Bounds.Max.X - CubeSize * IJK.Z,
				Bounds.Min.Y + CubeSize * IJK.Y,
				Bounds.Min.Z + CubeSize * IJK.X);
		case EWorldZMapping::WorldY_Minus: // world -Y == local +Z
			return FVector(
				Bounds.Min.X + CubeSize * IJK.X,
				Bounds.Max.Y - CubeSize * IJK.Z,
				Bounds.Min.Z + CubeSize * IJK.Y);
		case EWorldZMapping::WorldZ_Minus: // world -Z == local +Z
			return FVector(
				Bounds.Min.X + CubeSize * IJK.X,
				Bounds.Min.Y + CubeSize * IJK.Y,
				Bounds.Max.Z - CubeSize * IJK.Z);
		default:
			return FVector(
				Bounds.Min.X + CubeSize * IJK.X,
				Bounds.Min.Y + CubeSize * IJK.Y,
				Bounds.Min.Z + CubeSize * IJK.Z);
		}
	}
	
	void initialize_cell(FTransitionCell& Cell, const FVoxelVector3i& Idx);
	void shift_cell_z(FRegularCell& Cell, int XIdx);
	void shift_cell_z(FTransitionCell& Cell, int XIdx);
	bool polygonize_cell(FTransitionCell& Cell, int VertIndexArray[]);
	void generate_parallel();
	void generate_basic();
	FMeshShapeGenerator& Generate() override;
	void initialize_cell_values_grid(FRegularCell& Cell, bool Shift);
	void initialize_cell_values_nohash(FRegularCell& Cell, bool Shift);

private:
	int32 FullResStep = 1;
};
