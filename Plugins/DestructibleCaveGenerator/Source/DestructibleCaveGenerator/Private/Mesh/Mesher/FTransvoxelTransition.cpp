// Fill out your copyright notice in the Description page of Project Settings.


#include "Mesh/Mesher/FTransvoxelTransition.h"

void FTransvoxelTransition::initialize_cell(FTransitionCell& Cell, const FVoxelVector3i& Idx)
{
	// FullResIndices - 3x3 grid (0-8)
	Cell.FullResIndices[0] = FVoxelVector3i(Idx.X + 0,             Idx.Y + 0,            Idx.Z);
	Cell.FullResIndices[1] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + 0,            Idx.Z);
	Cell.FullResIndices[2] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + 0,            Idx.Z);

	Cell.FullResIndices[3] = FVoxelVector3i(Idx.X + 0,             Idx.Y + FullResStep,   Idx.Z);
	Cell.FullResIndices[4] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + FullResStep,   Idx.Z);
	Cell.FullResIndices[5] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + FullResStep,   Idx.Z);

	Cell.FullResIndices[6] = FVoxelVector3i(Idx.X + 0,             Idx.Y + FullResStep*2, Idx.Z);
	Cell.FullResIndices[7] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + FullResStep*2, Idx.Z);
	Cell.FullResIndices[8] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + FullResStep*2, Idx.Z);

	// HalfResIndices - corners of the larger cell (9, A, B, C in diagram)
	const int32 HalfResStep = FullResStep * 2; // Half resolution = double the step

	// Corner 9 (bottom left)
	Cell.HalfResIndices[0] = FVoxelVector3i(Idx.X,
									   Idx.Y,
									   Idx.Z);
	// Corner A (bottom right)
	Cell.HalfResIndices[1] = FVoxelVector3i(Idx.X + HalfResStep,
										Idx.Y,
										Idx.Z);
	// Corner B (top left)
	Cell.HalfResIndices[2] = FVoxelVector3i(Idx.X,
									   Idx.Y + HalfResStep,
									   Idx.Z);
	// Corner C (top right)
	Cell.HalfResIndices[3] = FVoxelVector3i(Idx.X + HalfResStep,
									   Idx.Y + HalfResStep,
									   Idx.Z);

	// Full resolution samples
	Cell.FullResSamples[0] = corner_value_grid(Cell.FullResIndices[0]);
	Cell.FullResSamples[1] = corner_value_grid(Cell.FullResIndices[1]);
	Cell.FullResSamples[2] = corner_value_grid(Cell.FullResIndices[2]);
	Cell.FullResSamples[3] = corner_value_grid(Cell.FullResIndices[3]);
	Cell.FullResSamples[4] = corner_value_grid(Cell.FullResIndices[4]);
	Cell.FullResSamples[5] = corner_value_grid(Cell.FullResIndices[5]);
	Cell.FullResSamples[6] = corner_value_grid(Cell.FullResIndices[6]);
	Cell.FullResSamples[7] = corner_value_grid(Cell.FullResIndices[7]);
	Cell.FullResSamples[8] = corner_value_grid(Cell.FullResIndices[8]);

	// Half resolution samples
	Cell.HalfResSamples[0] = corner_value_grid(Cell.HalfResIndices[0]);
	Cell.HalfResSamples[1] = corner_value_grid(Cell.HalfResIndices[1]);
	Cell.HalfResSamples[2] = corner_value_grid(Cell.HalfResIndices[2]);
	Cell.HalfResSamples[3] = corner_value_grid(Cell.HalfResIndices[3]);

	// if (bEnableValueCaching)
	// {
		// initialize_cell_values_grid(Cell, false);
	// }
	// else
	// {
		// initialize_cell_values_nohash(Cell, false);
	// }
}

void FTransvoxelTransition::shift_cell_x(FRegularCell& Cell, int XIdx)
{
}

bool FTransvoxelTransition::polygonize_cell(FRegularCell& Cell, int VertIndexArray[])
{
	return false;
}

void FTransvoxelTransition::generate_parallel()
{
}

void FTransvoxelTransition::generate_basic()
{
}

UE::Geometry::FMeshShapeGenerator& FTransvoxelTransition::Generate()
{
	return FTransvoxelRegular::Generate();
}

void FTransvoxelTransition::initialize_cell_values_grid(FRegularCell& Cell, bool Shift)
{
}

void FTransvoxelTransition::initialize_cell_values_nohash(FRegularCell& Cell, bool Shift)
{
}
