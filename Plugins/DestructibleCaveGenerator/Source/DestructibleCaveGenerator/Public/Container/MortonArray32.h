#pragma once

#include "CoreMinimal.h"
#include "CaveArrayBase.h"
#include "ThirdParty/libmorton/morton.h"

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