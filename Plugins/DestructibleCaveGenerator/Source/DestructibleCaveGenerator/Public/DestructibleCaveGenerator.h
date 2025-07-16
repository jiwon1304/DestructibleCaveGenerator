// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#pragma once

#include "Modules/ModuleManager.h"

class FDestructibleCaveGeneratorModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
