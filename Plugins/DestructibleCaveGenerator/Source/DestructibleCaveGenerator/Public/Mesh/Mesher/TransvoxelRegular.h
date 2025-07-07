// Fill out your copyright notice in the Description page of Project Settings.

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
	  |    y
	  |  / 
	  |/_____ x
	*/
	// struct FRegularCell
	// {
	// 	FVector3i i[8];    // indices of corners of cell
	// 	double f[8];      // field values at corners
	// };
	using FRegularCell = FGridCell;
	
	void initialize_cell(FRegularCell& Cell, const FVoxelVector3i& Idx);
	void shift_cell_x(FRegularCell& Cell, int XIdx) override;
	bool polygonize_cell(FRegularCell& Cell, int VertIndexArray[]) override;
	void generate_parallel() override;
	void generate_basic() override;
	void initialize_cell_values_grid(FRegularCell& Cell, bool Shift) override;
	void initialize_cell_values_nohash(FRegularCell& Cell, bool Shift) override;

private:
	int Step = 1;
};
