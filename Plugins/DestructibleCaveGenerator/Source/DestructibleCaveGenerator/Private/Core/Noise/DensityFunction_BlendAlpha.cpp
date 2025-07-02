// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_BlendAlpha.h"

UDensityFunction_BlendAlpha::UDensityFunction_BlendAlpha()
{
    Input = nullptr;
    From = nullptr;
    To = nullptr;
    Alpha = 0.5f;
}

float UDensityFunction_BlendAlpha::Evaluate(const FDensityContext& Context) const
{
    if (!Input || !From || !To)
    {
        return 0.0f;
    }
    // Minecraft의 알파 블렌딩: Input이 0이면 From, 1이면 To, 그 사이면 선형 보간
    float inputValue = Input->Evaluate(Context);
    float fromValue = From->Evaluate(Context);
    float toValue = To->Evaluate(Context);
    float alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
    return FMath::Lerp(fromValue, toValue, inputValue * alpha);
}