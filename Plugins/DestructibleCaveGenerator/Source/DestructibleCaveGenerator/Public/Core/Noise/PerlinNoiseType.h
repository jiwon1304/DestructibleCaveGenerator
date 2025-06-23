// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NoiseType.h"
#include "UObject/Object.h"
#include "PerlinNoiseType.generated.h"

/**
 * 
 */

UCLASS(BlueprintType)
class DESTRUCTIBLECAVEGENERATOR_API UPerlinNoiseType : public UObject, public INoiseType
{
	GENERATED_BODY()
public:
	UPerlinNoiseType();
	// 노이즈 시드
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
	int32 Seed = 0;

	// 랜덤 스트림
	mutable FRandomStream SeedStream;

	// 해당 함수는 인터페이스의 순수 가상 함수 구현
	virtual float GetNoise(const FVector& WorldPosition, const FNoiseSettings& Settings) const override;
};