// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "VoxelMesher.h"
#include "Generators/MarchingCubes.h"
#include "ThirdParty/Transvoxel/Transvoxel.h"


/**
 * vertex reuse를 사용하지 않고 FMarchingCubes의 hashmap을 이용하고 있음.
 */
class FTransvoxelRegular : public FVoxelMesher
{
public:
	FMeshShapeGenerator& Generate() override;

protected:
	/*
	   6 ------- 7
	  /|        /|
	 / |       / |
	4 ------- 5  |
	|  |      |  |
	|  2------|--3
	| /       | /
	0 ------- 1
	
	좌표계 방향
	z
	| 
	|   y 
	| /
	*------ x
	*/
	// struct FRegularCell
	// {
	// 	FVector3i i[8];    // indices of corners of cell
	// 	double f[8];      // field values at corners
	// };
	using FRegularCell = FVoxelCell;

	virtual void initialize_cell(FRegularCell& Cell, const FVoxelVector3i& Idx) override;
	void shift_cell_x(FRegularCell& Cell, int XIdx) override;
	bool polygonize_cell(FRegularCell& Cell, int VertIndexArray[]) override;
	void generate_parallel() override;
	void generate_basic() override;
	void initialize_cell_values(FRegularCell& Cell, bool Shift) override;
	void SetDimensions() override;

public:
	enum EBorderPosition
	{
		XPlus = 0,
		YPlus = 1,
		ZPlus = 2,
		XMinus = 3,
		YMinus = 4,
		ZMinus = 5
	};

	void SetBoundForBorder(EBorderPosition BorderPosition)
	{
		/**
		 * Only for TransvoxelRegular! (Not for TransvoxelTransition)
		 */
		UE::Geometry::FVector3i TransitionMin, TransitionMax;

		switch (BorderPosition)
		{
		case 0: // XMinus (x == 0 ~ Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(Step, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 1: // YMinus (y == 0 ~ Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, Step, DCG_CHUNK_SIZE);
			break;
		case 2: // ZMinus (z == 0 ~ Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, Step);
			break;
		case 3: // XMPlus (x == CHUNK_SIZE - Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(DCG_CHUNK_SIZE - Step, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 4: // YPlus (y == CHUNK_SIZE - Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(0, DCG_CHUNK_SIZE - Step, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 5: // ZMPlus (z == CHUNK_SIZE - Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(0, 0, DCG_CHUNK_SIZE - Step);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		}
		Bounds = FVoxelAxisAlignedBox3i(TransitionMin, TransitionMax);
	}
	
	void SetBoundWithoutBorder(EBorderPosition BorderPosition)
	{
		/**
		 * Only for TransvoxelRegular! (Not for TransvoxelTransition)
		 */
		UE::Geometry::FVector3i TransitionMin, TransitionMax;

		switch (BorderPosition)
		{
		case 0: // XMinus (x == Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(Step, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 1: // YMinus (y == Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(0, Step, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 2: // ZMinus (z == Step ~ CHUNK_SIZE)
			TransitionMin = UE::Geometry::FVector3i(0, 0, Step);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 3: // XPlus (x == 0 ~ CHUNK_SIZE - Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE - Step, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE);
			break;
		case 4: // YPlus (y == 0 ~ CHUNK_SIZE - Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE - Step, DCG_CHUNK_SIZE);
			break;
		case 5: // ZPlus (z == 0 ~ CHUNK_SIZE - Step)
			TransitionMin = UE::Geometry::FVector3i(0, 0, 0);
			TransitionMax = UE::Geometry::FVector3i(DCG_CHUNK_SIZE, DCG_CHUNK_SIZE, DCG_CHUNK_SIZE - Step);
			break;
		}
		Bounds = FVoxelAxisAlignedBox3i(TransitionMin, TransitionMax);
	}
};
