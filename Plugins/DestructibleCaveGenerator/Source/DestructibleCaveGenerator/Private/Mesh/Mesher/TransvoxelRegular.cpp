// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "Mesh/Mesher/TransvoxelRegular.h"

#include "Core/Macros.h"

DCG_DISABLE_OPTIMIZATION

void FTransvoxelRegular::initialize_cell(FRegularCell& Cell, const FVoxelVector3i& Idx)
{
	Cell.i[0] = FVoxelVector3i(Idx.X + 0   , Idx.Y + 0   , Idx.Z + 0   );
	Cell.i[1] = FVoxelVector3i(Idx.X + 1, Idx.Y + 0   , Idx.Z + 0   );
	Cell.i[2] = FVoxelVector3i(Idx.X + 0   , Idx.Y + 1, Idx.Z + 0   );
	Cell.i[3] = FVoxelVector3i(Idx.X + 1, Idx.Y + 1, Idx.Z + 0   );
	Cell.i[4] = FVoxelVector3i(Idx.X + 0   , Idx.Y + 0   , Idx.Z + 1);
	Cell.i[5] = FVoxelVector3i(Idx.X + 1, Idx.Y + 0   , Idx.Z + 1);
	Cell.i[6] = FVoxelVector3i(Idx.X + 0   , Idx.Y + 1, Idx.Z + 1);
	Cell.i[7] = FVoxelVector3i(Idx.X + 1, Idx.Y + 1, Idx.Z + 1);
	
	initialize_cell_values(Cell, false);
}

void FTransvoxelRegular::shift_cell_x(FRegularCell& Cell, int XIdx)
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
	Cell.i[1].X = XIdx+1;		Cell.i[3].X = XIdx+1;		Cell.i[5].X = XIdx+1;		Cell.i[7].X = XIdx+1;

	initialize_cell_values(Cell, true);

}

bool FTransvoxelRegular::polygonize_cell(FRegularCell& Cell, int VertIndexArray[])
{
	// int CellIndex = 0, Shift = 1;
	// for (int i = 0; i < 8; ++i)
	// {
	// 	if (Cell.f[i] < IsoValue)
	// 	{
	// 		CellIndex |= Shift;
	// 	}
	// 	Shift <<= 1;
	// }

	uint8 corner[8];
	for (int32 i = 0; i < 8; ++i)
	{
		corner[i] = Cell.f[i] < IsoValue ? 0xFF : 0x00;
	}

	unsigned long CaseCode = ((corner[0] >> 7) & 0x01)
							 | ((corner[1] >> 6) & 0x02)
							 | ((corner[2] >> 5) & 0x04)
							 | ((corner[3] >> 4) & 0x08)
							 | ((corner[4] >> 3) & 0x10)
							 | ((corner[5] >> 2) & 0x20)
							 | ((corner[6] >> 1) & 0x40)
							 | (corner[7] & 0x80);
	
	const unsigned char CellClass = regularCellClass[CaseCode];
	if (CellClass == 0)
	{
		return false;
	}

	const RegularCellData CellData = regularCellData[CellClass];
	int VertexCount = CellData.GetVertexCount();
	int IndexCount = CellData.GetTriangleCount() * 3;

	const unsigned short* VertexData = regularVertexData[CaseCode];
	for (int v = 0; v < VertexCount; ++v)
	{
		const uint16 EdgeCode = VertexData[v];
		int CornerIndex0 = (VertexData[v] >> 4) & 0x0F;
		int CornerIndex1 = VertexData[v] & 0x0F;

		FVoxelVector3i Idx0 = Cell.i[CornerIndex0];
		FVoxelVector3i Idx1 = Cell.i[CornerIndex1];

		double CornerValue0 = Cell.f[CornerIndex0];
		double CornerValue1 = Cell.f[CornerIndex1];

#ifndef VOXEL_USE_GRADIENT_AS_NORMAL
		VertIndexArray[v] = edge_vertex_id(CornerPos0, CornerPos1, CornerValue0, CornerValue1);
#else
		FVoxelVector3f CornerNormal0 = Cell.n[CornerIndex0];
		FVoxelVector3f CornerNormal1 = Cell.n[CornerIndex1];
		VertIndexArray[v] = edge_vertex_id(Idx0, Idx1, CornerValue0, CornerValue1,
			CornerNormal0, CornerNormal1);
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

		append_triangle(a, b, c, CellHash);
		tri_count++;
	}

	return (tri_count > 0);
}

void FTransvoxelRegular::generate_parallel()
{
	parallel_mesh_access = true;

	int NumZ = (CellMaxDimensions.Z - CellMinDimensions.Z) / Step + 1;
	ParallelFor(NumZ, [this](int32 ZIter)
	{
		int32 ZIdx = CellMinDimensions.Z + ZIter * Step;
		FVoxelCell Cell;
		int vertTArray[12];
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; yi += Step)
		{
			if (CancelF())
			{
				return;
			}
			// compute full cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(CellMinDimensions.X, yi, ZIdx);
			initialize_cell(Cell, Idx);
			polygonize_cell(Cell, vertTArray);
			for (int XIdx = CellMinDimensions.X + 1; XIdx <= CellMaxDimensions.X; XIdx += Step)
			{
				shift_cell_x(Cell, XIdx);
				polygonize_cell(Cell, vertTArray);
			}
		}
	});


	parallel_mesh_access = false;
}

	
/**
*  fully sequential version, no threading
*/
void FTransvoxelRegular::generate_basic()
{
	FRegularCell Cell;
	int vertTArray[15];

	for (int ZIdx = CellMinDimensions.Z; ZIdx <= CellMaxDimensions.Z; ++ZIdx)
	{
		for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; ++yi)
		{
			if (CancelF())
			{
				return;
			}
			// compute full Cell at x=0, then slide along x row, which saves half of value computes
			FVoxelVector3i Idx(CellMinDimensions.X, yi, ZIdx);
			initialize_cell(Cell, Idx);
			polygonize_cell(Cell, vertTArray);
			for (int XIdx = CellMinDimensions.X + 1; XIdx <= CellMaxDimensions.X; ++XIdx)
			{
				shift_cell_x(Cell, XIdx);
				polygonize_cell(Cell, vertTArray);
			}

		}
	}
}


// override가 없으니 위의 함수를 호출하는 함수를 그대로 적음.
UE::Geometry::FMeshShapeGenerator& FTransvoxelRegular::Generate()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Geometry_TVRMesh_Generate);

	if (!ensure(Validate()))
	{
		return *this;
	}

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

void FTransvoxelRegular::initialize_cell_values(FRegularCell& Cell, bool Shift)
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

void FTransvoxelRegular::SetDimensions()
{
	int NX = (Bounds.Width() / Step);
	int NY = (Bounds.Height() / Step);
	int NZ = (Bounds.Depth() / Step);

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	CellMaxDimensions = FVoxelVector3i(NX-1, NY-1, NZ-1);
	CellMinDimensions = FVoxelVector3i::Zero();
#else
	if (bExtraVoxel)
	{
		CellMaxDimensions = FVoxelVector3i(NX, NY, NZ);
		CellMinDimensions = FVoxelVector3i(-Step,-Step,-Step);
	}
	else
	{
		CellMaxDimensions = FVoxelVector3i(NX-Step, NY-Step, NZ-Step);
		CellMinDimensions = FVoxelVector3i::Zero();
	}
#endif
}