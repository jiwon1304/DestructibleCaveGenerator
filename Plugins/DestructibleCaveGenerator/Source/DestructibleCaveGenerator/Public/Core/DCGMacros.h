// Copyright 2025 J2K2. All Rights Reserved.
// 관련 매크로
#pragma once
#include "Logging/LogMacros.h"

// #define DCG_DISABLE_OPTIMIZATION UE_DISABLE_OPTIMIZATION
// #define DCG_DISABLE_OPTIMIZATION

#define DCG_CHUNK_SIZE 32
// for calculating vertex normal.
// either using gradient or triangle normal
#define DCG_CHUNK_MARGIN 1 
#define DCG_CHUNK_DENSITY_MIN -1.f
#define DCG_CHUNK_DENSITY_MAX 1.f

/**
 * 2^MAX_LOD_LEVEL should be less than CHUNK_SIZE / 2
 * therefore, CHUNK_SIZE = 16 -> MAX_LOD_LEVEL should be <= 2
 * if LOD_LEVEL is 0, LOD calculation will be disabled
 */
#define DCG_MAX_LOD_LEVEL 0

DECLARE_LOG_CATEGORY_EXTERN(LogDCG, Display, All);

using FChunkVector = UE::Math::TIntVector3<int32>;
#define DCG_INVALID_CHUNKVECTOR FChunkVector(-INT32_MAX);

// DEBUGS

// #define DCG_IGNORE_Z_DISTANCE

// #define DCG_ENABLE_LOD