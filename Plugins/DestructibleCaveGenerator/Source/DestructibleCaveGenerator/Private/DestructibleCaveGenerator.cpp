// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "DestructibleCaveGenerator.h"
#include "Core/Noise/DensityFunction.h"

#if WITH_EDITOR
#include "Editor/DensityFunctionDetailsCustomization.h"
#include "PropertyEditorModule.h"
#endif

#define LOCTEXT_NAMESPACE "FDestructibleCaveGeneratorModule"

void FDestructibleCaveGeneratorModule::StartupModule()
{
#if WITH_EDITOR
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomClassLayout(
		UDensityFunction::StaticClass()->GetFName(),
		FOnGetDetailCustomizationInstance::CreateStatic(&FDensityFunctionDetailsCustomization::MakeInstance)
	);
	PropertyModule.NotifyCustomizationModuleChanged();
#endif
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FDestructibleCaveGeneratorModule::ShutdownModule()
{
#if WITH_EDITOR
	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.UnregisterCustomClassLayout(UDensityFunction::StaticClass()->GetFName());
	}
#endif
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FDestructibleCaveGeneratorModule, DestructibleCaveGenerator)