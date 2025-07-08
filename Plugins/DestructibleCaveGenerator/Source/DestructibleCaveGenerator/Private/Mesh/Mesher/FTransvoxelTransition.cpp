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
	// Cell.HalfResSamples[0] = corner_value_grid(Cell.HalfResIndices[0]);
	// Cell.HalfResSamples[1] = corner_value_grid(Cell.HalfResIndices[1]);
	// Cell.HalfResSamples[2] = corner_value_grid(Cell.HalfResIndices[2]);
	// Cell.HalfResSamples[3] = corner_value_grid(Cell.HalfResIndices[3]);

	Cell.HalfResSamples[0] = Cell.FullResSamples[0];
	Cell.HalfResSamples[1] = Cell.FullResSamples[2];
	Cell.HalfResSamples[2] = Cell.FullResSamples[6];
	Cell.HalfResSamples[3] = Cell.FullResSamples[8];

	ensure(Cell.HalfResSamples[2] == Cell.f[0xB]);
	
	// initialize_cell_values_nohash(Cell, false);
}

void FTransvoxelTransition::shift_cell_z(FRegularCell& Cell, int XIdx)
{
	Cell.f[0] = Cell.f[4];
	Cell.f[1] = Cell.f[5];
	Cell.f[2] = Cell.f[6];
	Cell.f[3] = Cell.f[7];

	Cell.i[0].X = XIdx; 
	Cell.i[1].X = XIdx; 
	Cell.i[2].X = XIdx; 
	Cell.i[3].X = XIdx;
	Cell.i[4].X = XIdx + FullResStep; 
	Cell.i[5].X = XIdx + FullResStep;
	Cell.i[6].X = XIdx + FullResStep;
	Cell.i[7].X = XIdx + FullResStep;

	initialize_cell_values_nohash(Cell, true);
}

void FTransvoxelTransition::shift_cell_z(FTransitionCell& Cell, int XIdx)
{
}

bool FTransvoxelTransition::polygonize_cell(FTransitionCell& Cell, int VertIndexArray[])
{
	int CellIndex = 0, Shift = 1;
	for (int i = 0; i < 9; ++i)
	{
		if (Cell.f[i] < IsoValue)
		{
			CellIndex |= Shift;
		}
		Shift <<= 1;
	}

	const unsigned char CellClass = transitionCellClass[CellIndex];
	if (CellClass == 0x0)
	{
		return false;
	}

	const TransitionCellData CellData = transitionCellData[CellClass];
	
	int VertexCount = CellData.GetVertexCount();
	int IndexCount = CellData.GetTriangleCount() * 3;
	const unsigned short* VertexData = regularVertexData[CellIndex];
	for (int v = 0; v < VertexCount; ++v)
	{
		const uint16 EdgeCode = VertexData[v];
		int CornerIndex0 = VertexData[v] & 0x0F;
		int CornerIndex1 = (VertexData[v] >> 4) & 0x0F;

		FVoxelVector3i CornerPos0 = Cell.i[CornerIndex0];
		FVoxelVector3i CornerPos1 = Cell.i[CornerIndex1];

		double CornerValue0 = Cell.f[CornerIndex0];
		double CornerValue1 = Cell.f[CornerIndex1];

		VertIndexArray[v] = edge_vertex_id(CornerPos0, CornerPos1, CornerValue0, CornerValue1);
	}

	int64 CellHash = corner_hash(Cell.i[0]);
	
	// now iterate through the set of triangles in TriTable for this cube,
	// and emit triangles using the vertices we found.
	int tri_count = 0;
	for (int i = 0; i < IndexCount; i += 3)
	{
		
		int ta = CellData.vertexIndex[i];
		int tb = CellData.vertexIndex[i + 1];
		int tc = CellData.vertexIndex[i + 2];
		int a = VertIndexArray[ta], b = VertIndexArray[tb], c = VertIndexArray[tc];

		// if a corner is within tolerance of isovalue, then some triangles
		// will be degenerate, and we can skip them w/o resulting in cracks (right?)
		// !! this should never happen anymore...artifact of old hashtable impl
		if (!ensure(a != b && a != c && b != c))
		{
			continue;
		}

		append_triangle(a, b, c, CellHash);
		tri_count++;
	}

	return (tri_count > 0);
	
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
