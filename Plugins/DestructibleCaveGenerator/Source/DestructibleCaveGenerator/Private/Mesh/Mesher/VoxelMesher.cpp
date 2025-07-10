// Fill out your copyright notice in the Description page of Project Settings.

#include "Mesh/Mesher/VoxelMesher.h"

int FVoxelMesher::edge_vertex_id(const FVoxelVector3i& Idx1, const FVoxelVector3i& Idx2, double F1, double F2)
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
