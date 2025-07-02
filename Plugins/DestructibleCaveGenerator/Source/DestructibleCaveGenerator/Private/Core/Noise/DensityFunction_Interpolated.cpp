// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/DensityFunction_Interpolated.h"
#include "Math/UnrealMathUtility.h"

UDensityFunction_Interpolated::UDensityFunction_Interpolated()
{
    From = nullptr;
    To = nullptr;
    AlphaFunc = nullptr;
    AlphaConst = 0.5f;
}

float UDensityFunction_Interpolated::Evaluate(const FDensityContext& Context) const
{
    if (!From || !To)
    {
        // 입력이 없으면 0 반환
        return 0.f;
    }
    float FromValue = From->Evaluate(Context);
    float ToValue = To->Evaluate(Context);

    float Alpha = AlphaFunc ? AlphaFunc->Evaluate(Context) : AlphaConst;
    // 0~1로 클램프
    Alpha = FMath::Clamp(Alpha, 0.f, 1.f);

    return FMath::Lerp(FromValue, ToValue, Alpha);
}