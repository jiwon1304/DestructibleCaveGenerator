// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/NoiseGenerator.h" // For FNoiseSettings
#include "DensityFunctionBlueprintLibrary.generated.h"

class UDensityFunction;
class UDensityFunction_Noise;
class UDensityFunction_ShiftedNoise;
class UDensityFunction_Add;
class UDensityFunction_Min;
class UDensityFunction_Max;
class UDensityFunction_Clamp;
class UDensityFunction_Constant;

/**
 * A library of functions for creating and combining DensityFunction objects in Blueprints.
 * These nodes are intended to be used within the 'ConstructCave' function of a BlueprintableCavePreset.
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UDensityFunctionBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	//~ Begin Density Function Creation Nodes

	UFUNCTION(BlueprintPure, Category = "Density Function|Makers", meta = (DisplayName = "Make Noise Function"))
	static UDensityFunction* MakeNoise(UObject* Outer, TSubclassOf<UNoiseSampler> NoiseSamplerClass, float XScale = 1.0f, float YScale = 1.0f, float ZScale = 1.0f);

	UFUNCTION(BlueprintPure, Category = "Density Function|Makers", meta = (DisplayName = "Make Constant Function"))
	static UDensityFunction* MakeConstant(UObject* Outer, float Value);

	//~ End Density Function Creation Nodes


	//~ Begin Density Function Combination Nodes

	UFUNCTION(BlueprintPure, Category = "Density Function|Combiners", meta = (DisplayName = "Add (Density)", CompactNodeTitle = "+"))
	static UDensityFunction* Add(UObject* Outer, UDensityFunction* InputA, UDensityFunction* InputB);

	UFUNCTION(BlueprintPure, Category = "Density Function|Combiners", meta = (DisplayName = "Min (Density)", CompactNodeTitle = "MIN"))
	static UDensityFunction* Min(UObject* Outer, UDensityFunction* InputA, UDensityFunction* InputB);

	UFUNCTION(BlueprintPure, Category = "Density Function|Combiners", meta = (DisplayName = "Max (Density)", CompactNodeTitle = "MAX"))
	static UDensityFunction* Max(UObject* Outer, UDensityFunction* InputA, UDensityFunction* InputB);

	//~ End Density Function Combination Nodes


	//~ Begin Density Function Modifier Nodes

	UFUNCTION(BlueprintPure, Category = "Density Function|Modifiers", meta = (DisplayName = "Clamp (Density)"))
	static UDensityFunction* Clamp(UObject* Outer, UDensityFunction* Source, float Min, float Max);

	//~ End Density Function Modifier Nodes

    // Add more functions for other DensityFunction types here...

};