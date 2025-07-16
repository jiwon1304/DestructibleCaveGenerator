// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "IDetailCustomization.h"

class IDetailLayoutBuilder;

class FDensityFunctionDetailsCustomization : public IDetailCustomization
{
public:
    /** Makes a new instance of this detail layout class for a specific detail view requesting it */
    static TSharedRef<IDetailCustomization> MakeInstance();

    /** IDetailCustomization interface */
    virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};

#endif // WITH_EDITOR
