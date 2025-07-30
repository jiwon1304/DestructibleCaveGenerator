// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TransvoxelRegular.h"

/**
 * Transition Block을 만드는 클래스입니다.
 * 내부에서는 +z 방향이 full-res -> half-res 방향이기 때문에 BlockDirection을 해당 방향으로 해야
 * world coordinate에서 정확한 방향이 나옵니다.
 * transition cell로 이루어진 하나의 layer만 나옵니다.
 * normal을 위해서 [-1, 2] 까지 샘플링합니다.
 *
 *
 *	z ----->
 *	-1			0			1			2							4
 *
 *	Full		Full		Dup			Half						Half
 *
 *	(Normal)	Vertex		Vertex		Vertex						(Normal)
 *
 */
class FTransvoxelTransition : public FTransvoxelRegular
{
protected:
	//               HalfResStep
	//	   B --------------------------- C
 	//	  /|						    /|
	//	 / |						   / |
	//	6 ------------ 7 ------------ 8  |
	//	|  |		   |			  |  |
	//	|  |		   |			  |  |
	//	|  |		   |			  |  |
	//	|  |		   |			  |  |
	//	3 ------------ 4 ------------ 5  |
	//	|  |		   |			  |	 |
	//	|  9 --------  | ------------ |- A
	//	| /			   |			  | / Full-Res
	//	|/			   |			  |/
	//	0 ------------ 1 ------------ 2 
	//     Full-Res        Full-Res
	// y
	// | 
	// |   z 
	// | /
	// *------ x
	// assume transition direction is +z
	struct FTransitionCell
	{
		FVoxelVector3i i[13]; // index
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
		FVoxelVector3f n[13];
#endif
		Real f[13]; // float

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

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			Cell.f[0] = f[0x0];
			Cell.f[1] = f[0x2];
			Cell.f[2] = f[0x6];
			Cell.f[3] = f[0x8];
			Cell.f[4] = f[0x9];
			Cell.f[5] = f[0xA];
			Cell.f[6] = f[0xB];
			Cell.f[7] = f[0xC];
#endif
			return Cell;
		}

		FTransitionCell() 
		{
			std::memset(i, 0, sizeof(i));
			std::memset(f, 0, sizeof(f));
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
			std::memset(n, 0, sizeof(n));
#endif
		}
	};

public:
	enum EWorldZMapping : uint8
	{
		/** Smaller x has transition face. Chunks with lower resolution are at -X direction */
		WorldX_Plus, // world +X == local +Z

		/** Smaller y has transition face. Chunks with lower resolution are at +Y direction */
		WorldY_Plus, // world +Y == local +Z

		/** Smaller z has transition face. Chunks with lower resolution are at +Z direction */
		WorldZ_Plus, // world +Z == local +Z (기본)

		/** Larger x has transition face. Chunks with lower resolution are at +X direction */
		WorldX_Minus, // world -X == local +Z

		/** Larger y has transition face. Chunks with lower resolution are at -Y direction */
		WorldY_Minus, // world -Y == local +Z

		/** Larger z has transition face. Chunks with lower resolution are at -Z direction */
		WorldZ_Minus  // world -Z == local +Z
	} Direction = EWorldZMapping::WorldX_Plus;

	// 부모 클래스의 initialize_cell 함수를 숨기지 않고 계속 사용하겠다고 선언
	using FTransvoxelRegular::initialize_cell; 
	/** Full-resolution face에서 sampling하는 간격입니다. */

	void initialize_cell(FTransitionCell& Cell, const FVoxelVector3i& Idx);

	// Shift by HalfResStep
	void shift_cell_x_Transition(FTransitionCell& Cell, int XIdx);
	bool polygonize_cell_Transition(FTransitionCell& Cell, int VertIndexArray[]);
	virtual void generate_parallel() override;
	virtual void generate_basic() override;
	virtual FMeshShapeGenerator& Generate() override;
	void initialize_cell_values(FTransitionCell& Cell, bool Shift);

	virtual void SetDimensions() override;

	
	
private:
	int32 FullResStep;;
	int32 HalfResStep;

	void initialize_cell_half_z(FRegularCell& Cell, const FVoxelVector3i& Idx);
	void shift_cell_x_half_z(FRegularCell& Cell, int XIdx);
	void initialize_cell_values_half_z(FRegularCell& Cell, bool Shift);

	virtual void initialize_cell_values(FVoxelCell& Cell, bool Shift) override;
	virtual double corner_value(const FVoxelVector3i& Idx) override
	{
		FVoxelVector3i V = corner_pos(Idx);
		return Implicit(V);
	}

	virtual void corner_pos(const FVoxelVector3i& IJK, FVoxelVector3i& Pos)
	{
		Pos = corner_pos(IJK);
	}
	virtual FVoxelVector3i corner_pos(const FVoxelVector3i& IJK)
	{
		// return FVoxelVector3i(Bounds.Min.X + CubeSize * IJK.X,
			// Bounds.Min.Y + CubeSize * IJK.Y,
			// Bounds.Min.Z + CubeSize * IJK.Z);

		switch (Direction)
		{
		case EWorldZMapping::WorldX_Plus: // world +X == local +Z
			return FVoxelVector3i(
				Bounds.Min.Z + FullResStep * IJK.Z,
				Bounds.Min.X + FullResStep * IJK.X,
				Bounds.Min.Y + FullResStep * IJK.Y);
		case EWorldZMapping::WorldY_Plus: // world +Y == local +Z
			return FVoxelVector3i(
				Bounds.Min.Y + FullResStep * IJK.Y,
				Bounds.Min.Z + FullResStep * IJK.Z,
				Bounds.Min.X + FullResStep * IJK.X);
		case EWorldZMapping::WorldZ_Plus: // world +Z == local +Z
			return FVoxelVector3i(
				Bounds.Min.X + FullResStep * IJK.X,
				Bounds.Min.Y + FullResStep * IJK.Y,
				Bounds.Min.Z + FullResStep * IJK.Z);
		case EWorldZMapping::WorldX_Minus: // world -X == local +Z
			return FVoxelVector3i(
				Bounds.Max.Z - FullResStep * IJK.Z,
				Bounds.Min.Y + FullResStep * IJK.Y,
				Bounds.Min.X + FullResStep * IJK.X);
		case EWorldZMapping::WorldY_Minus: // world -Y == local +Z
			return FVoxelVector3i(
				Bounds.Min.X + FullResStep * IJK.X,
				Bounds.Max.Z - FullResStep * IJK.Z,
				Bounds.Min.Y + FullResStep * IJK.Y);
		case EWorldZMapping::WorldZ_Minus: // world -Z == local +Z
			return FVoxelVector3i(
				Bounds.Min.Y + FullResStep * IJK.Y,
				Bounds.Min.X + FullResStep * IJK.X,
				Bounds.Max.Z - FullResStep * IJK.Z);
		default:
			return FVoxelVector3i(
				Bounds.Min.X + FullResStep * IJK.X,
				Bounds.Min.Y + FullResStep * IJK.Y,
				Bounds.Min.Z + FullResStep * IJK.Z);
		}
	}

#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	virtual int edge_vertex_id(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2,
		FVoxelVector3f N1, FVoxelVector3f N2) override;
#else
	int edge_vertex_id(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2) override;
#endif
	
#ifdef VOXEL_USE_GRADIENT_AS_NORMAL
	virtual int edge_vertex_id_duplicated_face(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2,
	                                           FVoxelVector3f N1, FVoxelVector3f N2, int CornerIdx1, int CornerIdx2);
#else
	int edge_vertex_id_duplicated_face(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2) override;
#endif

	FVoxelVector3f GetOffset(const FVoxelVector& Coord, const FVoxelVector3f& Normal) const;
};
