// Copyright 2025 J2K2. All Rights Reserved.

#include "Mesh/Mesher/TransvoxelTransition.h"
#include "Core/DCGMacros.h"
#include "ThirdParty/Transvoxel/Transvoxel.h"
#include "Async/ParallelFor.h"

void FTransvoxelTransition::initialize_cell(FTransitionCell& Cell, const FVoxelVector3i& Idx)
{
	// FullResIndices - 3x3 grid (0-8)
	Cell.i[0] = FVoxelVector3i(Idx.X + 0, Idx.Y + 0, Idx.Z);
	Cell.i[1] = FVoxelVector3i(Idx.X + 1, Idx.Y + 0, Idx.Z);
	Cell.i[2] = FVoxelVector3i(Idx.X + 2, Idx.Y + 0, Idx.Z);

	Cell.i[3] = FVoxelVector3i(Idx.X + 0, Idx.Y + 1, Idx.Z);
	Cell.i[4] = FVoxelVector3i(Idx.X + 1, Idx.Y + 1, Idx.Z);
	Cell.i[5] = FVoxelVector3i(Idx.X + 2, Idx.Y + 1, Idx.Z);

	Cell.i[6] = FVoxelVector3i(Idx.X + 0, Idx.Y + 2, Idx.Z);
	Cell.i[7] = FVoxelVector3i(Idx.X + 1, Idx.Y + 2, Idx.Z);
	Cell.i[8] = FVoxelVector3i(Idx.X + 2, Idx.Y + 2, Idx.Z);

	// HalfResIndices - corners of the larger cell (9, A, B, C in diagram)

	// Corner 9 (bottom left)
	Cell.i[0x9] = FVoxelVector3i(Idx.X, Idx.Y, Idx.Z + 1);
	// Corner A (bottom right)
	Cell.i[0xA] = FVoxelVector3i(Idx.X + 2, Idx.Y, Idx.Z + 1);
	// Corner B (top left)
	Cell.i[0xB] = FVoxelVector3i(Idx.X, Idx.Y + 2, Idx.Z + 1);
	// Corner C (top right)
	Cell.i[0xC] = FVoxelVector3i(Idx.X + 2, Idx.Y + 2, Idx.Z + 1);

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
	// Cell.f[9] = corner_value(Cell.i[9]);
	// Cell.f[10] = corner_value(Cell.i[10]);
	// Cell.f[11] = corner_value(Cell.i[11]);
	// Cell.f[12] = corner_value(Cell.i[12]);
	
	Cell.f[0x9] = Cell.f[0x0];
	Cell.f[0xA] = Cell.f[0x2];
	Cell.f[0xB] = Cell.f[0x6];
	Cell.f[0xC] = Cell.f[0x8];

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	Cell.n[0] = corner_normal(Cell.i[0]);
	Cell.n[1] = corner_normal(Cell.i[1]);
	Cell.n[2] = corner_normal(Cell.i[2]);
	Cell.n[3] = corner_normal(Cell.i[3]);
	Cell.n[4] = corner_normal(Cell.i[4]);
	Cell.n[5] = corner_normal(Cell.i[5]);
	Cell.n[6] = corner_normal(Cell.i[6]);
	Cell.n[7] = corner_normal(Cell.i[7]);
	Cell.n[8] = corner_normal(Cell.i[8]);
	
	Cell.n[0x9] = Cell.n[0x0];
	Cell.n[0xA] = Cell.n[0x2];
	Cell.n[0xB] = Cell.n[0x6];
	Cell.n[0xC] = Cell.n[0x8];
#endif
}

void FTransvoxelTransition::shift_cell_x_Transition(FTransitionCell& Cell, int XIdx)
{
	Cell.f[0x0]	= Cell.f[0x2];
	Cell.f[0x6]	= Cell.f[0x8];
	Cell.f[0x9] = Cell.f[0xA];
	Cell.f[0xB] = Cell.f[0xC];

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	Cell.n[0x0]	= Cell.n[0x2];
	Cell.n[0x6]	= Cell.n[0x8];
	Cell.n[0x9] = Cell.n[0xA];
	Cell.n[0xB] = Cell.n[0xC];
#endif

	Cell.i[0].X 	= XIdx;
	Cell.i[1].X 	= XIdx + 1;
	Cell.i[2].X 	= XIdx + 2;
	Cell.i[3].X 	= XIdx;
	Cell.i[4].X 	= XIdx + 1; 
	Cell.i[5].X 	= XIdx + 2;
	Cell.i[6].X 	= XIdx;
	Cell.i[7].X 	= XIdx + 1;
	Cell.i[8].X 	= XIdx + 2;
	Cell.i[9].X 	= XIdx;
	Cell.i[0xA].X 	= XIdx + 2;
	Cell.i[0xB].X 	= XIdx;
	Cell.i[0xC].X 	= XIdx + 2;

	initialize_cell_values(Cell, true);
}


bool FTransvoxelTransition::polygonize_cell_Transition(FTransitionCell& Cell, int VertIndexArray[])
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

#ifndef VOXEL_USE_GRADIENT_AS_NORMAL
		VertIndexArray[v] = edge_vertex_id(CornerPos0, CornerPos1, CornerValue0, CornerValue1);
#else
		FVoxelVector3f CornerNormal0 = Cell.n[CornerIndex0];
		FVoxelVector3f CornerNormal1 = Cell.n[CornerIndex1];

		// if (0x9 <= CornerIndex0 && 0x9 <= CornerIndex1) // CornerPos0.Z != 0 && CornerPos1.Z != 0 -> on duplicated corner
		// {
		// 	VertIndexArray[v] = edge_vertex_id_duplicated_face(CornerPos0, CornerPos1,
		// 														CornerValue0, CornerValue1,
		// 														CornerNormal0, CornerNormal1,
		// 														CornerIndex0, CornerIndex1);
		// }
		// // 하나가 duplicate face에 존재할 경우
		// else
		// {
			VertIndexArray[v] = edge_vertex_id(CornerPos0, CornerPos1, CornerValue0, CornerValue1,
				CornerNormal0, CornerNormal1);
		// }
#endif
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
	int vertTArray[12];
	// Transition Cell (Full-res to Duplicate)
	{
		int ZIdx = 0;
		FTransitionCell TCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += 2)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			FTransvoxelTransition::initialize_cell(TCell, Idx);
			FTransvoxelTransition::polygonize_cell_Transition(TCell, vertTArray);
			for (int XIdx = 2; XIdx <= CellMaxDimensions.X; XIdx += 2)
			{
				FTransvoxelTransition::shift_cell_x_Transition(TCell, XIdx);
				FTransvoxelTransition::polygonize_cell_Transition(TCell, vertTArray);
			}
		}
	}

	// Duplicate to Half-res
	{
		int ZIdx = 1;
		FRegularCell RCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += 2)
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
			for (int XIdx = 2; XIdx <= CellMaxDimensions.X; XIdx += 2)
			{
				FTransvoxelTransition::shift_cell_x_half_z(RCell, XIdx);
				FTransvoxelRegular::polygonize_cell(RCell, vertTArray);
			}
		}
	}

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
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += 2)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(0, yi, ZIdx);
			FTransvoxelTransition::initialize_cell(TCell, Idx);
			FTransvoxelTransition::polygonize_cell_Transition(TCell, vertTArray);
			for (int XIdx = 2; XIdx <= CellMaxDimensions.X; XIdx += 2)
			{
				FTransvoxelTransition::shift_cell_x_Transition(TCell, XIdx);
				FTransvoxelTransition::polygonize_cell_Transition(TCell, vertTArray);
			}
		}
	}

	// Duplicate to Half-res
	{
		int ZIdx = 1;
		FRegularCell RCell;
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += 2)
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
			for (int XIdx = 2; XIdx <= CellMaxDimensions.X; XIdx += 2)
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

	FullResStep = Step;
	HalfResStep = 2 * FullResStep;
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

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Cell.n[1] 		= corner_normal(Cell.i[1]);
		Cell.n[2] 		= corner_normal(Cell.i[2]);
		Cell.n[3] 		= corner_normal(Cell.i[3]);
		Cell.n[4] 		= corner_normal(Cell.i[4]); 
		Cell.n[5] 		= corner_normal(Cell.i[5]);
		Cell.n[7] 		= corner_normal(Cell.i[7]);
		Cell.n[8] 		= corner_normal(Cell.i[8]);
		Cell.n[0xA] 	= Cell.n[0x2];
		Cell.n[0xC] 	= Cell.n[0x8];
#endif
	}
	else
	{
		for (int i = 0; i < 9; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			Cell.n[i] = corner_normal(Cell.i[i]);
#endif
		}
		Cell.f[0x9] = Cell.f[0x0];
		Cell.f[0xA] = Cell.f[0x2];
		Cell.f[0xB] = Cell.f[0x6];
		Cell.f[0xC] = Cell.f[0x8];

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Cell.n[0x9] = Cell.n[0x0];
		Cell.n[0xA] = Cell.n[0x2];
		Cell.n[0xB] = Cell.n[0x6];
		Cell.n[0xC] = Cell.n[0x8];
#endif
	}
}

void FTransvoxelTransition::SetDimensions()
{
	int NX = (int)(Bounds.Width() / Step);
	int NY = (int)(Bounds.Height() / Step);
	int NZ = HalfResStep; // will not be used

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	CellMaxDimensions = FVoxelVector3i(NX-1, NY-1, NZ-1);
	CellMinDimensions = FVoxelVector3i::Zero();
#else
	// x, y : +
	if (bExtraVoxel)
	{
		CellMaxDimensions = FVoxelVector3i(NX, NY, NZ);
		CellMinDimensions = FVoxelVector3i(-FullResStep,-FullResStep,-FullResStep);
	}
	else
	{
		CellMaxDimensions = FVoxelVector3i(NX-HalfResStep, NY-HalfResStep, NZ-HalfResStep); // ?? FullRes해야할듯
		CellMinDimensions = FVoxelVector3i::Zero();
	}
#endif
}

void FTransvoxelTransition::initialize_cell_half_z(FRegularCell& Cell, const FVoxelVector3i& Idx)
{
	Cell.i[0] = FVoxelVector3i(Idx.X + 0, Idx.Y + 0, Idx.Z + 0);
	Cell.i[1] = FVoxelVector3i(Idx.X + 2, Idx.Y + 0, Idx.Z + 0);
	Cell.i[2] = FVoxelVector3i(Idx.X + 0, Idx.Y + 2, Idx.Z + 0);
	Cell.i[3] = FVoxelVector3i(Idx.X + 2, Idx.Y + 2, Idx.Z + 0);
	Cell.i[4] = FVoxelVector3i(Idx.X + 0, Idx.Y + 0, Idx.Z + 1 );
	Cell.i[5] = FVoxelVector3i(Idx.X + 2, Idx.Y + 0, Idx.Z + 1 );
	Cell.i[6] = FVoxelVector3i(Idx.X + 0, Idx.Y + 2, Idx.Z + 1 );
	Cell.i[7] = FVoxelVector3i(Idx.X + 2, Idx.Y + 2, Idx.Z + 1 );
	
	initialize_cell_values_half_z(Cell, false);
}

void FTransvoxelTransition::shift_cell_x_half_z(FRegularCell& Cell, int XIdx)
{
	Cell.f[0] = Cell.f[1];
	Cell.f[2] = Cell.f[3];
	Cell.f[4] = Cell.f[5];
	Cell.f[6] = Cell.f[7];

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	Cell.n[0] = Cell.n[1];
	Cell.n[2] = Cell.n[3];
	Cell.n[4] = Cell.n[5];
	Cell.n[6] = Cell.n[7];
#endif

	Cell.i[0].X = XIdx;			Cell.i[2].X = XIdx;			Cell.i[4].X = XIdx;			Cell.i[6].X = XIdx;
	Cell.i[1].X = XIdx+2;		Cell.i[3].X = XIdx+2;		Cell.i[5].X = XIdx+2;		Cell.i[7].X = XIdx+2;

	initialize_cell_values_half_z(Cell, true);
}

void FTransvoxelTransition::initialize_cell_values_half_z(FRegularCell& Cell, bool Shift)
{
	// 버텍스 위치와 샘플링 위치가 다름
	const FVoxelVector3i SamplingOffset = FVoxelVector3i(0,0,-1); 
	// const FVoxelVector3i SamplingOffset = FVoxelVector3i(0,0,0); 
	if (Shift)
	{
		Cell.f[1] = corner_value(Cell.i[1] + SamplingOffset);
		Cell.f[3] = corner_value(Cell.i[3] + SamplingOffset);
		Cell.f[5] = corner_value(Cell.i[5]);
		Cell.f[7] = corner_value(Cell.i[7]);

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Cell.n[1] = corner_normal(Cell.i[1] + SamplingOffset);
		Cell.n[3] = corner_normal(Cell.i[3] + SamplingOffset);
		Cell.n[5] = corner_normal(Cell.i[5]);
		Cell.n[7] = corner_normal(Cell.i[7]);
#endif
	}
	else
	{
		for (int i = 0; i < 4; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i] + SamplingOffset);
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			Cell.n[i] = corner_normal(Cell.i[i] + SamplingOffset);
#endif
		}
		for (int i = 4; i < 8; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			Cell.n[i] = corner_normal(Cell.i[i]);
#endif
		}
	}
}

void FTransvoxelTransition::initialize_cell_values(FVoxelCell& Cell, bool Shift)
{
	if (Shift)
	{
		Cell.f[1] = corner_value(Cell.i[1]);
		Cell.f[3] = corner_value(Cell.i[3]);
		Cell.f[5] = corner_value(Cell.i[5]);
		Cell.f[7] = corner_value(Cell.i[7]);

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		Cell.n[1] = corner_normal(Cell.i[1]);
		Cell.n[3] = corner_normal(Cell.i[3]);
		Cell.n[5] = corner_normal(Cell.i[5]);
		Cell.n[7] = corner_normal(Cell.i[7]);
#endif
	}
	else
	{
		for (int i = 0; i < 8; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			Cell.n[i] = corner_normal(Cell.i[i]);
#endif
		}
	}
}

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
int FTransvoxelTransition::edge_vertex_id(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2,
	double F1, double F2,
	FVoxelVector3f N1, FVoxelVector3f N2)
{
	int64 hash = edge_hash(Idx1, Idx2);

	int foundvid = FindVertexID(hash);
	if (foundvid != IndexConstants::InvalidID)
	{
		return foundvid;
	}
	
	FVoxelVector3i pa = FVoxelVector3i::Zero(), pb = FVoxelVector3i::Zero();
	corner_pos(Idx1, pa);
	corner_pos(Idx2, pb);
	FVoxelVector Pos = FVoxelVector::Zero();
	find_iso(pa, pb, F1, F2, Pos);

	// === N1, N2 interpolate at Pos ===
	FVoxelVector pa_f(pa.X, pa.Y, pa.Z);
	FVoxelVector pb_f(pb.X, pb.Y, pb.Z);
	
	// Avoid division by zero
	double denom = (pb_f - pa_f).Size();
	double t = denom > 0.0 ? (Pos - pa_f).Size() / denom : 0.0;

	FVoxelVector3f Norm = FMath::Lerp(N1, N2, t).GetSafeNormal();
	
	return AppendOrFindVertexID(hash, Pos, Norm);
}

int FTransvoxelTransition::edge_vertex_id_duplicated_face(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1,
	double F2, FVoxelVector3f N1, FVoxelVector3f N2, int CornerIdx1, int CornerIdx2)
{
	int64 hash = edge_hash(Idx1, Idx2);

	int foundvid = FindVertexID(hash);
	if (foundvid != IndexConstants::InvalidID)
	{
		return foundvid;
	}
	
	FVoxelVector3i pa = FVoxelVector3i::Zero(), pb = FVoxelVector3i::Zero();
	corner_pos(Idx1, pa);
	corner_pos(Idx2, pb);
	FVoxelVector Pos = FVoxelVector::Zero();
	find_iso(pa, pb, F1, F2, Pos);

	// === N1, N2 interpolate at Pos ===
	FVoxelVector pa_f(pa.X, pa.Y, pa.Z);
	FVoxelVector pb_f(pb.X, pb.Y, pb.Z);
	
	// Avoid division by zero
	double denom = (pb_f - pa_f).Size();
	double t = denom > 0.0 ? (Pos - pa_f).Size() / denom : 0.0;

	FVoxelVector3f Norm = FMath::Lerp(N1, N2, t).GetSafeNormal();

	// secondary vertex일 경우
	// if (CornerIdx1 <= 0x8)
	// {
	// 	// CornerIdx1가 normal을 가져오는 곳
	// 	Pos = Pos + static_cast<FVoxelVector>(GetOffset(Pos, Norm));
	// }
	// else
	// {
		// Pos = Pos + static_cast<FVoxelVector>(GetOffset(Pos, Norm));
	// }
	//
	return AppendOrFindVertexID(hash, Pos, Norm);
}

/**
 * 
 * @param Coord 
 * @param Normal FullRes face's normal
 * @return 
 */
FVoxelMesher::FVoxelVector3f FTransvoxelTransition::GetOffset(const FVoxelVector& Coord, const FVoxelVector3f& Normal) const
{
	// Voxel-Based Terrain for Real-Time Virtual Simulations p55

	FVoxelVector3f Delta;
	switch (Direction)
	{
	case WorldX_Plus:
		Delta = FVoxelVector3f(1, 0, 0);
		break;
	case WorldY_Plus:
		Delta = FVoxelVector3f(0, 1, 0);
		break;
	case WorldZ_Plus:
		Delta = FVoxelVector3f(0, 0, 1);
		break;
	case WorldX_Minus:
		Delta = FVoxelVector3f(-1, 0, 0);
		break;
	case WorldY_Minus:
		Delta = FVoxelVector3f(0, -1, 0);
		break;
	case WorldZ_Minus:
		Delta = FVoxelVector3f(0, 0, -1);
		break;
	}
	Delta *= 0.25;
	
	float Nx = Normal.X, Ny = Normal.Y, Nz = Normal.Z;
	UE::Geometry::FMatrix3f Mat ={
		1 - Nx * Nx,	-Nx * Ny,		-Nz * Nx,
		-Nx * Ny,		1 - Ny * Ny,	-Ny * Nz,
		-Nz * Nx,		-Ny * Nz,		1 - Nz * Nz };

	FVoxelVector3f Result = Mat * Delta;

	return Result;
}

#else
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
#endif
