// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NoiseType.h"
#include "UObject/Object.h"
#include "SimplexNoiseType.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API USimplexNoiseType : public UObject, public INoiseType
{
	GENERATED_BODY()

public:
	USimplexNoiseType();
	
	// 노이즈 시드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
	int32 Seed = 0;

	// 랜덤 스트림
	mutable FRandomStream SeedStream;
	
	virtual float GetNoise(const FVector& Position, const FNoiseSettings& Settings) const override;
};