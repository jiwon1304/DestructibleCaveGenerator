// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_BlendOffset.h"

UDensityFunction_BlendOffset::UDensityFunction_BlendOffset()
{
    Input = nullptr;
    From = nullptr;
    To = nullptr;
    Offset = 0.0f;
}

float UDensityFunction_BlendOffset::Evaluate(const FDensityContext& Context) const
{
    if (!Input || !From || !To)
    {
        return 0.0f;
    }
    // Minecraft 오프셋 블렌딩: Input이 Offset 이하이면 From, Offset 이상이면 To, 그 사이면 선형 보간
    float inputValue = Input->Evaluate(Context);
    float fromValue = From->Evaluate(Context);
    float toValue = To->Evaluate(Context);
    float offset = Offset;
    float t = FMath::Clamp((inputValue - offset), 0.0f, 1.0f);
    return FMath::Lerp(fromValue, toValue, t);
}