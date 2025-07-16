// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#pragma once

#include "CoreMinimal.h"
#include "CaveArrayBase.h"
#include "ThirdParty/libmorton/morton.h"

/**
 * morton code를 이용한 3D 공간 데이터 저장.
 * *** 2의 배수여야 합니다 ***
 * CHUNK_SIZE = 16일 때 margin을 포함하여 19^3개의 element를 저장함
 * float32를 저장한다고 하면 대략 27KB를 저장하게 되는데, 이는 L1 cache size보다 작은 수준임
 * 따라서 굳이 morton code를 써서 계산(sse 사용)하는 것 보다 그냥 linear하게 저장하고 계산 비용을 줄이는게
 * 더 좋은 선택일 것임.
 * 만약 CHUNK_SIZE = 32이라면 대략 167KB일텐데, 이때는 속도를 확인해야할 것임.
 */
template <typename ElementType, int32 Size, int32 Margin>
class TMortonArray32 : public TCaveArrayBase<ElementType, Size, Margin, TMortonArray32<ElementType, Size, Margin>>
{
public:
	using Super = TCaveArrayBase<ElementType, Size, Margin, TMortonArray32<ElementType, Size, Margin>>;
	static_assert(Super::PaddedSize % 2 == 0, "PaddedSize (Size + Margin * 2) must be a multiple of 2.");

	static uint32 EncodeFunc(uint_fast16_t x, uint_fast16_t y, uint_fast16_t z)
	{
		return libmorton::morton3D_32_encode(x, y, z);
	}
	static void DecodeFunc(uint32 morton, uint_fast32_t& x, uint_fast32_t& y, uint_fast32_t& z)
	{
		libmorton::morton3D_32_decode(morton, x, y, z);
	}
};