// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TransvoxelRegular.h"

/**
 * 
 */
template <typename T>
class DESTRUCTIBLECAVEGENERATOR_API FTransvoxelMetaData : public FTransvoxelRegular
{
public:
	bool bInterpolateMetaData = false;
	bool bNormalizeMetaData = false;
	TFunction<T(FVoxelVector3i)> ImplicitMetaData = nullptr;

	TArray<T> MetaDatas;
	TArray<int> MetaDataParentVertex;

protected:
	struct FIndexedVertexMetaData
	{
		int32 Index;
		FVector3d Position;
		FVector3f Normal;
		T MetaData;
	};

	struct FVoxelCellMetaData
	{
		// TODO we do not actually need to store i, we just need the min-corner!
		FVoxelVector3i i[8];    // indices of corners of cell
		FVoxelVector3f n[8];
		T m[8];
		Real f[8];				// field values at corners
	};

	
	template<typename T>
	auto NormalizeIfSupported(const T& MetaData) -> decltype(MetaData.GetSafeNormal())
	{
		return MetaData.GetSafeNormal();
	}

	template<typename T>
	T NormalizeIfSupported(const T& MetaData, ...)
	{
		return MetaData;
	}

	template<typename T>
	T InterpolateMetaData(const T& M1, const T& M2, float t)
	{
		if (bInterpolateMetaData)
		{
			T MetaData = FMath::Lerp(M1, M2, t);
			if (bNormalizeMetaData)
			{
				MetaData = NormalizeIfSupported(MetaData);
			}
			return MetaData;
		}
		else
		{
			return t < 0.5 ? M1 : M2;
		}
	}

	/**
	 * Hides FVoxelMesher::VertexSectionLists
	 */
	TArray<TArray<FIndexedVertexMetaData>> VertexMetaDataSectionLists;
	
	inline int AppendMetaData(const T& MetaData, int ParentVertex)
	{
		MetaDatas.Add(MetaData);
		MetaDataParentVertex.Add(ParentVertex);
		return MetaDatas.Num() - 1;
	}

	int append_vertex(FVoxelVector V, FVoxelVector3f N, T M, int64 CellHash);

	int AppendOrFindVertexID(int64 hash, FVoxelVector Pos, FVoxelVector3f Normal, T MetaData);

	/*virtual*/ int edge_vertex_id_with_material(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2,
	                           FVoxelVector3f N1, FVoxelVector3f N2, T M1, T M2);


	virtual double corner_value(const FVoxelVector3i& Idx)
	{
		FVoxelVector3i V = corner_pos(Idx);
		return Implicit(V);
	}

	virtual FVoxelVector3f corner_normal(const FVoxelVector3i& Idx)
	{
		FVoxelVector3i V = corner_pos(Idx);
		return ImplicitGradient(V);
	}

	T corner_meta(const FVoxelVector3i& Idx)
	{
		FVoxelVector3i V = corner_pos(Idx);
		return ImplicitMetaData(V);
		
	}
	// 부모 클래스들의 initialize_cell_values 함수를 숨기지 않겠다고 선언
	using FTransvoxelRegular::initialize_cell_values;
	void initialize_cell_values(FVoxelCellMetaData& Cell, bool Shift);

	/**
	 * Reset internal mesh-assembly data structures
	 */
	virtual void ResetMesh()
	{
		VertexSectionLocks.SetNum((int32)NumVertexSections);
		VertexMetaDataSectionLists.Reset();
		VertexMetaDataSectionLists.SetNum((int32)NumVertexSections);
		VertexCounter = 0;

		TriangleSectionLocks.SetNum((int32)NumTriangleSections);
		TriangleSectionLists.Reset();
		TriangleSectionLists.SetNum((int32)NumTriangleSections);
	}
	
	/**
	 * Populate FMeshShapeGenerator data structures from accumulated
	 * vertex/triangle sets
	 * remove vertices outside of bounds (inside of margin)
	 */
	virtual void BuildMesh() override;

	/** FTransvoxelRegular */
	// 부모 클래스들의 initialize_cell 함수를 숨기지 않겠다고 선언
	using FTransvoxelRegular::initialize_cell;
	void initialize_cell(FVoxelCellMetaData& Cell, const FVoxelVector3i& Idx)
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
	using FTransvoxelRegular::shift_cell_x;
	void shift_cell_x(FVoxelCellMetaData& Cell, int XIdx)
	{
		Cell.f[0] = Cell.f[1];
		Cell.f[2] = Cell.f[3];
		Cell.f[4] = Cell.f[5];
		Cell.f[6] = Cell.f[7];

		Cell.n[0] = Cell.n[1];
		Cell.n[2] = Cell.n[3];
		Cell.n[4] = Cell.n[5];
		Cell.n[6] = Cell.n[7];

		Cell.m[0] = Cell.m[1];
		Cell.m[2] = Cell.m[3];
		Cell.m[4] = Cell.m[5];
		Cell.m[6] = Cell.m[7];


		Cell.i[0].X = XIdx;			Cell.i[2].X = XIdx;			Cell.i[4].X = XIdx;			Cell.i[6].X = XIdx;
		Cell.i[1].X = XIdx+1;		Cell.i[3].X = XIdx+1;		Cell.i[5].X = XIdx+1;		Cell.i[7].X = XIdx+1;

		initialize_cell_values(Cell, true);

	}
	using FTransvoxelRegular::polygonize_cell;
	bool polygonize_cell(FVoxelCellMetaData& Cell, int VertIndexArray[]);

	/**
*  processing z-slabs of cells in parallel
*/
	virtual void generate_parallel() override
	{
		parallel_mesh_access = true;

		// [TODO] maybe shouldn't alway use Z axis here?
		ParallelFor(CellMaxDimensions.Z - CellMinDimensions.Z + 1, [this](int32 ZIdx)
		{
			ZIdx += CellMinDimensions.Z;
			FVoxelCellMetaData Cell;
			int vertTArray[12];
			for (int yi = CellMinDimensions.Y; yi <= CellMaxDimensions.Y; ++yi)
			{
				if (CancelF())
				{
					return;
				}
				// compute full cell at x=0, then slide along x row, which saves half of value computes
				FVoxelVector3i Idx(CellMinDimensions.X, yi, ZIdx);
				initialize_cell(Cell, Idx);
				polygonize_cell(Cell, vertTArray);
				for (int XIdx = CellMinDimensions.X + 1; XIdx <= CellMaxDimensions.X; ++XIdx)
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
	virtual void generate_basic() override
	{
		FVoxelCellMetaData Cell;
		int vertTArray[12];

		// when bExtraVoxel is true, sampling zIdx = 0 will get voxel at z = -1
		// also, CellDimensions.Z has ChunkSize + 2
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

};

template <typename T>
int FTransvoxelMetaData<T>::append_vertex(FVoxelVector V, FVoxelVector3f N, T M, int64 CellHash)
{
	int SectionIndex = GetVertexSectionIndex(CellHash);
	int32 NewIndex = VertexCounter++;

	if (parallel_mesh_access)
	{
		FScopeLock Lock(&VertexSectionLocks[SectionIndex]);
		VertexMetaDataSectionLists[SectionIndex].Add(FIndexedVertexMetaData{ NewIndex, V, N, M});
	}
	else
	{
		VertexMetaDataSectionLists[SectionIndex].Add(FIndexedVertexMetaData{ NewIndex, V, N, M});
	}

	return NewIndex;
}

template <typename T>
int FTransvoxelMetaData<T>::AppendOrFindVertexID(int64 hash, FVoxelVector Pos, FVoxelVector3f Normal, T MetaData)
{
	int32 SectionIndex = (int32)(hash % (NumEdgeVertexSections - 1));
	FScopeLock Lock(&EdgeVertexSectionLocks[SectionIndex]);
	int* FoundVID = EdgeVertexSections[SectionIndex].Find(hash);
	if (FoundVID != nullptr)
	{
		return *FoundVID;
	}
	int NewVID = append_vertex(Pos, Normal, MetaData, hash);
	EdgeVertexSections[SectionIndex].Add(hash, NewVID);
	return NewVID;
}

template <typename T>
int FTransvoxelMetaData<T>::edge_vertex_id_with_material(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2,
	FVoxelVector3f N1, FVoxelVector3f N2, T M1, T M2)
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

	// === N1, N2 interpolate at Pos ===
	FVoxelVector pa_f(pa.X, pa.Y, pa.Z);
	FVoxelVector pb_f(pb.X, pb.Y, pb.Z);

	// Avoid division by zero
	double denom = (pb_f - pa_f).Size();
	double t = denom > 0.0 ? (Pos - pa_f).Size() / denom : 0.0;

	FVoxelVector3f Norm = FMath::Lerp(N1, N2, t).GetSafeNormal();

	T MetaData;
	/**
	 * Be aware!
	 * typename T should be numeric for bInterpolateMetaData
	 * also, should be Vector for bNormalizeMetaData
	 * (if you want)
	 */
	MetaData = InterpolateMetaData(M1, M2, t);
	
	return AppendOrFindVertexID(hash, Pos, Norm, MetaData);
}

template <typename T>
void FTransvoxelMetaData<T>::initialize_cell_values(FVoxelCellMetaData& Cell, bool Shift)
{
	if (Shift)
	{
		Cell.f[1] = corner_value(Cell.i[1]);
		Cell.f[3] = corner_value(Cell.i[3]);
		Cell.f[5] = corner_value(Cell.i[5]);
		Cell.f[7] = corner_value(Cell.i[7]);

		Cell.n[1] = corner_normal(Cell.i[1]);
		Cell.n[3] = corner_normal(Cell.i[3]);
		Cell.n[5] = corner_normal(Cell.i[5]);
		Cell.n[7] = corner_normal(Cell.i[7]);

		Cell.m[1] = corner_meta(Cell.i[1]);
		Cell.m[3] = corner_meta(Cell.i[3]);
		Cell.m[5] = corner_meta(Cell.i[5]);
		Cell.m[7] = corner_meta(Cell.i[7]);
	}
	else
	{
		for (int i = 0; i < 8; ++i)
		{
			Cell.f[i] = corner_value(Cell.i[i]);
			Cell.n[i] = corner_normal(Cell.i[i]);
			Cell.m[i] = corner_meta(Cell.i[i]);
		}
	}
}

template <typename T>
void FTransvoxelMetaData<T>::BuildMesh()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Geometry_MCMesh_BuildMesh);

	int32 NumVertices = VertexCounter;
	TArray<FVector3d> VertexBuffer;
	TArray<FVector3f> NormalBuffer;
	TArray<T> MetaDataBuffer;
	VertexBuffer.SetNum(NumVertices);
	NormalBuffer.SetNum(NumVertices);
	MetaDataBuffer.SetNum(NumVertices);
	for (const TArray<FIndexedVertexMetaData>& VertexList : VertexMetaDataSectionLists)
	{
		for (FIndexedVertexMetaData Vtx : VertexList)
		{
			VertexBuffer[Vtx.Index] = Vtx.Position;
			NormalBuffer[Vtx.Index] = Vtx.Normal;
			MetaDataBuffer[Vtx.Index] = Vtx.MetaData;
		}
	}

	// 1. Bounds 안에 있는 vertex만 필터링, remap 생성
	TMap<int32, int32> OldToNewIndex;
	TArray<FVector3d> FilteredVertices;
	TArray<FVector3f> FilteredNormals;
	TArray<T> FilteredMetaData;
	for (int32 k = 0; k < NumVertices; ++k)
	{
		UE::Geometry::FVector3i RoundDown =
		{ FMath::FloorToInt32(VertexBuffer[k].X),
			FMath::FloorToInt32(VertexBuffer[k].Y),
			FMath::FloorToInt32(VertexBuffer[k].Z)
		};
		if (Bounds.Contains(static_cast<UE::Geometry::FVector3i>(RoundDown)))
		{
			int32 NewIndex = FilteredVertices.Num();
			FilteredVertices.Add(VertexBuffer[k]);
			FilteredNormals.Add(NormalBuffer[k]);
			FilteredMetaData.Add(MetaDataBuffer[k]);
			OldToNewIndex.Add(k, NewIndex);
		}
	}
		
	// 2. Output: vertex, normal, triangle 모두 remapped index로만 추가
	constexpr float BlendBias = 0.5f;
	constexpr float BlendExponent = 1.0f;
	for (int32 i = 0; i < FilteredVertices.Num(); ++i)
	{
		int32 vid = AppendVertex(FilteredVertices[i]);
		AppendNormal(FilteredNormals[i], vid);
		AppendMetaData(FilteredMetaData[i], vid);

		// // --- Triplanar Mapping ---
		// const FVector3d& Pos = FilteredVertices[i];
		// const FVector3f& Normal = FilteredNormals[i];
		//
		// // 각 축에 대해 투영된 UV 계산
		// FVector2f UvX(Pos.Y, Pos.Z); // X축 투영
		// FVector2f UvY(Pos.X, Pos.Z); // Y축 투영
		// FVector2f UvZ(Pos.X, Pos.Y); // Z축 투영
		//
		// // Normal의 절댓값을 사용해 축별 가중치 계산
		// // 모든 축이 같은 가중치를 가지면 AbsNormal의 xyz가 모두 같을 때 일 때 동일한 uv가 발생.
		// FVector3f AbsNormal = Normal.GetAbs();
		// float Exponent = 1.3f;
		// FVector3f Weights = FVector3f(
		// 	FMath::Pow(AbsNormal.X, Exponent * 0.5f),
		// 	FMath::Pow(AbsNormal.Y, Exponent),
		// 	FMath::Pow(AbsNormal.Z, Exponent * Exponent)
		// );
		// float Sum = Weights.X + Weights.Y + Weights.Z;
		// Weights /= Sum;
	 //    	
		// // Triplanar UV 혼합
		// FVector2f TriplanarUV =
		// 	UvX * Weights.X +
		// 	UvY * Weights.Y +
		// 	UvZ * Weights.Z;
		//
		// TriplanarUV /= CHUNK_SIZE;
		//
		// // 필요시 스케일/오프셋 적용 가능
		// AppendUV(TriplanarUV, vid);
	}

	for (const TArray<FVoxelIndex3i>& TriangleList : TriangleSectionLists)
	{
		for (FVoxelIndex3i Tri : TriangleList)
		{
			int32* NewA = OldToNewIndex.Find(Tri.A);
			int32* NewB = OldToNewIndex.Find(Tri.B);
			int32* NewC = OldToNewIndex.Find(Tri.C);
			if (NewA && NewB && NewC)
			{
				AppendTriangle(*NewA, *NewB, *NewC);
			}
			// Bounds를 벗어난 vertex가 포함된 triangle은 skip
		}
	}
}

template <typename T>
bool FTransvoxelMetaData<T>::polygonize_cell(FVoxelCellMetaData& Cell, int VertIndexArray[])
{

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

		FVoxelVector3f CornerNormal0 = Cell.n[CornerIndex0];
		FVoxelVector3f CornerNormal1 = Cell.n[CornerIndex1];

		T CornerMeta0 = Cell.m[CornerIndex0];
		T CornerMeta1 = Cell.m[CornerIndex1];

		VertIndexArray[v] = edge_vertex_id_with_material(Idx0, Idx1, CornerValue0, CornerValue1,
		                                   CornerNormal0, CornerNormal1,
		                                   CornerMeta0, CornerMeta1);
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
