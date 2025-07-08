// Copyright J2K2. All Rights Reserved.

#include "Core/Noise/BlueprintableCavePreset.h"
#include "Core/Noise/DensityFunction.h"

UDensityFunction* UBlueprintableCavePreset::ConstructCave_Implementation() const
{
	// This is the default C++ implementation. 
	// It's expected to be overridden in the child Blueprint.
	// Returning nullptr will result in no cave being generated.
	return nullptr;
}

UDensityFunction* UBlueprintableCavePreset::GetDensityFunction(const FVector& Position) const
{
	// Check if the density function graph has already been constructed.
	if (!CachedDensityFunction)
	{
		// If not, call the Blueprint-implemented function to construct it.
		CachedDensityFunction = ConstructCave();
	}

	// Return the cached root of the density function graph.
	return CachedDensityFunction;
}
