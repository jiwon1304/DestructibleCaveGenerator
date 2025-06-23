// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Noise/SimplexNoiseType.h"

USimplexNoiseType::USimplexNoiseType()
{
	SeedStream.Initialize(Seed);
}

float USimplexNoiseType::GetNoise(const FVector& Position, const FNoiseSettings& Settings) const
{
	return 0.f;
}
