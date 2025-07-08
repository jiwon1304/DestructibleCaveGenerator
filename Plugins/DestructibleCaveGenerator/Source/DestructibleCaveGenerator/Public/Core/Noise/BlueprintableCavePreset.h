// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Noise/CavePreset.h"
#include "BlueprintableCavePreset.generated.h"

class UDensityFunction;

/**
 * A base class for CavePresets that can be created and implemented in Blueprints.
 * Users can override the ConstructCave function in a child Blueprint to create
 * a custom cave generation graph using DensityFunction nodes.
 */
UCLASS(Blueprintable, Abstract)
class DESTRUCTIBLECAVEGENERATOR_API UBlueprintableCavePreset : public UCavePreset
{
	GENERATED_BODY()

public:
	/**
	 * This is the main function to be overridden in Blueprints.
	 * Connect DensityFunction nodes here to define the final cave shape.
	 * @return The root DensityFunction of the constructed graph.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Cave Construction")
	UDensityFunction* ConstructCave() const;

	virtual UDensityFunction* GetDensityFunction(const FVector& Position) const;

private:
	// Cache the constructed density function to avoid reconstructing it on every call.
	UPROPERTY(Transient)
	mutable TObjectPtr<UDensityFunction> CachedDensityFunction;
};
