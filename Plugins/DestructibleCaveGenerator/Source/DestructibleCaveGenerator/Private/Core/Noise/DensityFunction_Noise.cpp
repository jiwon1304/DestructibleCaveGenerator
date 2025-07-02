// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Noise.h"

UDensityFunction_Noise::UDensityFunction_Noise()
{
	NoiseSampler = nullptr;
}

float UDensityFunction_Noise::Evaluate(const FDensityContext& Context) const
{
	if (!NoiseSampler)
	{
		// NoiseSampler가 없으면 0 반환
		return 0.f;
	}
	// Context에서 좌표 추출
	float X = Context.BlockX;
	float Y = Context.BlockY;
	float Z = Context.BlockZ;

	return NoiseSampler->Sample3D(X * XScale, Y * YScale, Z * ZScale);
}