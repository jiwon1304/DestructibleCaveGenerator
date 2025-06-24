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

UCLASS(Abstract, BlueprintType, EditInlineNew)
class DESTRUCTIBLECAVEGENERATOR_API UNoiseTypeBase : public UObject, public INoiseType
{
	GENERATED_BODY()
public:
	// 인터페이스 함수 구현 (가상함수 오버라이드)
	virtual float GetNoise(const FVector& WorldPosition, const FNoiseSettings& Settings) const override { return 0.f; }
};