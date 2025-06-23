// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Core/NoiseGenerator.h"
#include "UObject/Interface.h"
#include "NoiseType.generated.h"

// This class does not need to be modified.
UINTERFACE(BlueprintType)
class UNoiseType : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class DESTRUCTIBLECAVEGENERATOR_API INoiseType
{
	GENERATED_BODY()
	
public:
	virtual float GetNoise(const FVector& WorldPosition, const FNoiseSettings& Settings) const = 0;
};
