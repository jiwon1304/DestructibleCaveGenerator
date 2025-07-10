// Fill out your copyright notice in the Description page of Project Settings.

#include "Mesh/Mesher/FTransvoxelTransition.h"
#include "ThirdParty/Transvoxel/Transvoxel.h"

void FTransvoxelTransition::initialize_cell(FTransitionCell& Cell, const FVoxelVector3i& Idx)
{
	// FullResIndices - 3x3 grid (0-8)
	Cell.i[0] = FVoxelVector3i(Idx.X + 0,             Idx.Y + 0,            Idx.Z);
	Cell.i[1] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + 0,            Idx.Z);
	Cell.i[2] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + 0,            Idx.Z);

	Cell.i[3] = FVoxelVector3i(Idx.X + 0,             Idx.Y + FullResStep,   Idx.Z);
	Cell.i[4] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + FullResStep,   Idx.Z);
	Cell.i[5] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + FullResStep,   Idx.Z);

	Cell.i[6] = FVoxelVector3i(Idx.X + 0,             Idx.Y + FullResStep*2, Idx.Z);
	Cell.i[7] = FVoxelVector3i(Idx.X + FullResStep,   Idx.Y + FullResStep*2, Idx.Z);
	Cell.i[8] = FVoxelVector3i(Idx.X + FullResStep*2, Idx.Y + FullResStep*2, Idx.Z);

	// HalfResIndices - corners of the larger cell (9, A, B, C in diagram)

	// Corner 9 (bottom left)
	Cell.i[0x9] = FVoxelVector3i(Idx.X, Idx.Y, Idx.Z + FullResStep);
	// Corner A (bottom right)
	Cell.i[0xA] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y, Idx.Z + FullResStep);
	// Corner B (top left)
	Cell.i[0xB] = FVoxelVector3i(Idx.X, Idx.Y + HalfResStep, Idx.Z + FullResStep);
	// Corner C (top right)
	Cell.i[0xC] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y + HalfResStep, Idx.Z + FullResStep);

	// Full resolution samples
	Cell.f[0] = corner_value(Cell.i[0]);
	Cell.f[1] = corner_value(Cell.i[1]);
	Cell.f[2] = corner_value(Cell.i[2]);
	Cell.f[3] = corner_value(Cell.i[3]);
	Cell.f[4] = corner_value(Cell.i[4]);
	Cell.f[5] = corner_value(Cell.i[5]);
	Cell.f[6] = corner_value(Cell.i[6]);
	Cell.f[7] = corner_value(Cell.i[7]);
	Cell.f[8] = corner_value(Cell.i[8]);
	Cell.f[8] = corner_value(Cell.i[8]);
	
	Cell.f[0x9] = Cell.f[0x0];
	Cell.f[0xA] = Cell.f[0x2];
	Cell.f[0xB] = Cell.f[0x6];
	Cell.f[0xC] = Cell.f[0x8];
}

void FTransvoxelTransition::shift_cell_x(FTransitionCell& Cell, int XIdx)
{
	Cell.f[0x0]	= Cell.f[0x2];
	Cell.f[0x6]	= Cell.f[0x8];
	Cell.f[0x9] = Cell.f[0xA];
	Cell.f[0xB] = Cell.f[0xC];

	Cell.i[0].X 	= XIdx;
	Cell.i[1].X 	= XIdx + FullResStep;
	Cell.i[2].X 	= XIdx + HalfResStep;
	Cell.i[3].X 	= XIdx;
	Cell.i[4].X 	= XIdx + FullResStep; 
	Cell.i[5].X 	= XIdx + HalfResStep;
	Cell.i[6].X 	= XIdx;
	Cell.i[7].X 	= XIdx + FullResStep;
	Cell.i[8].X 	= XIdx + HalfResStep;
	Cell.i[9].X 	= XIdx;
	Cell.i[0xA].X 	= XIdx + HalfResStep;
	Cell.i[0xB].X 	= XIdx;
	Cell.i[0xC].X 	= XIdx + HalfResStep;

	initialize_cell_values(Cell, true);
}


bool FTransvoxelTransition::polygonize_cell(FTransitionCell& Cell, int VertIndexArray[])
{
	static const uint16_t TransitionBit[9] = {
		0x01, 0x02, 0x04, 0x80, 0x100, 0x08, 0x40, 0x20, 0x10
	};
	int CellIndex = 0;
	for (int s = 0; s < 9; ++s) {
		if (Cell.f[s] < IsoValue) {
			CellIndex += TransitionBit[s];
		}
	}

	const unsigned char CellClass = transitionCellClass[CellIndex] & 0x7F;
	bool bReverseOrder = transitionCellClass[CellIndex] & 0x80;
	
	if (CellClass == 0x0)
	{
		return false;
	}

	const TransitionCellData& CellData = transitionCellData[CellClass];
	
	int VertexCount = CellData.GetVertexCount();
	int IndexCount = CellData.GetTriangleCount() * 3;
	const unsigned short* VertexData = transitionVertexData[CellIndex];
	for (int v = 0; v < VertexCount; ++v)
	{
		const uint16 EdgeCode = VertexData[v];
		int CornerIndex0 = (VertexData[v] >> 4) & 0x0F;
		int CornerIndex1 = VertexData[v] & 0x0F;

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

		if (!bReverseOrder)
		{
			append_triangle(a, b, c, CellHash);
		}
		else
		{
			append_triangle(a, c, b, CellHash);
		}
		tri_count++;
	}

	return (tri_count > 0);
	
}

void FTransvoxelTransition::generate_parallel()
{
}

void FTransvoxelTransition::generate_basic()
{
	int vertTArray[12];
		
	// extra cell for Normal
	if (bExtraVoxel)
	{
		int ZIdx = -FullResStep;
		FRegularCell RCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += FullResStep)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			FTransvoxelRegular::initialize_cell(RCell, Idx);
			FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			for (int XIdx = FullResStep; XIdx <= CellMaxDimensions.X; XIdx += FullResStep)
			{
				FTransvoxelRegular::shift_cell_x(RCell, XIdx);
				FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			}
		}
	}

	// Transition Cell (Full-res to Duplicate)
	{
		int ZIdx = 0;
		FTransitionCell TCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += HalfResStep)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			FTransvoxelTransition::initialize_cell(TCell, Idx);
			FTransvoxelTransition::polygonize_cell(TCell, vertTArray);
			for (int XIdx = HalfResStep; XIdx <= CellMaxDimensions.X; XIdx += HalfResStep)
			{
				FTransvoxelTransition::shift_cell_x(TCell, XIdx);
				FTransvoxelTransition::polygonize_cell(TCell, vertTArray);
			}
		}
	}

	// Duplicate to Half-res
	{
		int ZIdx = FullResStep;
		FRegularCell RCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += HalfResStep)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			// FTransvoxelRegular::initialize_cell(RCell, Idx);
			FTransvoxelTransition::initialize_cell_half_z(RCell, Idx);
			FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			for (int XIdx = HalfResStep; XIdx <= CellMaxDimensions.X; XIdx += HalfResStep)
			{
				FTransvoxelTransition::shift_cell_x_half_z(RCell, XIdx);
				FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			}
		}
	}

	// extra cell for Normal
	if (bExtraVoxel)
	{
		int ZIdx = HalfResStep;
		FRegularCell RCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += FullResStep)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			FTransvoxelRegular::initialize_cell(RCell, Idx);
			FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			for (int XIdx = FullResStep; XIdx <= CellMaxDimensions.X; XIdx += FullResStep)
			{
				FTransvoxelRegular::shift_cell_x(RCell, XIdx);
				FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			}
		}
	}
	
}

UE::Geometry::FMeshShapeGenerator& FTransvoxelTransition::Generate()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Geometry_TVTMesh_Generate);

	SetDimensions();
		
	InitHashTables();
	ResetMesh();

	if (bParallelCompute) 
	{
		generate_parallel();
	} 
	else 
	{
		generate_basic();
	}

	// finalize mesh
	BuildMesh();

	return *this;
}

void FTransvoxelTransition::initialize_cell_values(FTransitionCell& Cell, bool Shift)
{
	if (Shift)
	{
		Cell.f[1] 		= corner_value(Cell.i[1]);
		Cell.f[2] 		= corner_value(Cell.i[2]);
		Cell.f[3] 		= corner_value(Cell.i[3]);
		Cell.f[4] 		= corner_value(Cell.i[4]); 
		Cell.f[5] 		= corner_value(Cell.i[5]);
		Cell.f[7] 		= corner_value(Cell.i[7]);
		Cell.f[8] 		= corner_value(Cell.i[8]);
		Cell.f[0xA] 	= Cell.f[0x2];
		Cell.f[0xC] 	= Cell.f[0x8];
	}
	else
	{
		for (int i = 0; i < 9; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
		}
		Cell.f[0x9] = Cell.f[0x0];
		Cell.f[0xA] = Cell.f[0x2];
		Cell.f[0xB] = Cell.f[0x6];
		Cell.f[0xC] = Cell.f[0x8];
	}
}

void FTransvoxelTransition::SetDimensions()
{
	int NX = (int)(Bounds.Width() / CubeSize);
	int NY = (int)(Bounds.Height() / CubeSize);
	int NZ = HalfResStep; // will not be used

	// x, y : +
	if (bExtraVoxel)
	{
		CellMaxDimensions = FVoxelVector3i(NX, NY, NZ);
		CellMinDimensions = FVoxelVector3i(-FullResStep,-FullResStep,-FullResStep);
	}
	else
	{
		CellMaxDimensions = FVoxelVector3i(NX-HalfResStep, NY-HalfResStep, NZ-HalfResStep);
		CellMinDimensions = FVoxelVector3i::Zero();
	}
}

void FTransvoxelTransition::initialize_cell_half_z(FRegularCell& Cell, const FVoxelVector3i& Idx)
{
	Cell.i[0] = FVoxelVector3i(Idx.X + 0          , Idx.Y + 0          , Idx.Z + 0           );
	Cell.i[1] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y + 0          , Idx.Z + 0           );
	Cell.i[2] = FVoxelVector3i(Idx.X + 0          , Idx.Y + HalfResStep, Idx.Z + 0           );
	Cell.i[3] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y + HalfResStep, Idx.Z + 0           );
	Cell.i[4] = FVoxelVector3i(Idx.X + 0          , Idx.Y + 0          , Idx.Z + FullResStep );
	Cell.i[5] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y + 0          , Idx.Z + FullResStep );
	Cell.i[6] = FVoxelVector3i(Idx.X + 0          , Idx.Y + HalfResStep, Idx.Z + FullResStep );
	Cell.i[7] = FVoxelVector3i(Idx.X + HalfResStep, Idx.Y + HalfResStep, Idx.Z + FullResStep );
	
	FTransvoxelRegular::initialize_cell_values(Cell, false);
}

void FTransvoxelTransition::shift_cell_x_half_z(FRegularCell& Cell, int XIdx)
{
	Cell.f[0] = Cell.f[1];
	Cell.f[2] = Cell.f[3];
	Cell.f[4] = Cell.f[5];
	Cell.f[6] = Cell.f[7];

	Cell.i[0].X = XIdx;			Cell.i[2].X = XIdx;			Cell.i[4].X = XIdx;			Cell.i[6].X = XIdx;
	Cell.i[1].X = XIdx+HalfResStep;	Cell.i[3].X = XIdx+HalfResStep;	Cell.i[5].X = XIdx+HalfResStep;	Cell.i[7].X = XIdx+HalfResStep;

	initialize_cell_values(Cell, true);
}

void FTransvoxelTransition::initialize_cell_values(FGridCell& Cell, bool Shift)
{
	if (Shift)
	{
		Cell.f[1] = corner_value(Cell.i[1]);
		Cell.f[3] = corner_value(Cell.i[3]);
		Cell.f[5] = corner_value(Cell.i[5]);
		Cell.f[7] = corner_value(Cell.i[7]);
	}
	else
	{
		for (int i = 0; i < 8; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
		}
	}
}

int FTransvoxelTransition::edge_vertex_id(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2)
{
	int64 hash = edge_hash(Idx1, Idx2);

	int foundvid = FindVertexID(hash);
	if (foundvid != IndexConstants::InvalidID)
	{
		return foundvid;
	}

	// ok this is a bit messy. We do not want to lock the entire hash table 
	// while we do find_iso. However it is possible that during this time we
	// are unlocked we have re-entered with the same edge. So when we
	// re-acquire the lock we need to check again that we have not already
	// computed this edge, otherwise we will end up with duplicate vertices!

	FVoxelVector3i pa = FVoxelVector3i::Zero(), pb = FVoxelVector3i::Zero();
	corner_pos(Idx1, pa);
	corner_pos(Idx2, pb);
	FVoxelVector Pos = FVoxelVector::Zero();
	find_iso(pa, pb, F1, F2, Pos);

	return AppendOrFindVertexID(hash, Pos);
}
