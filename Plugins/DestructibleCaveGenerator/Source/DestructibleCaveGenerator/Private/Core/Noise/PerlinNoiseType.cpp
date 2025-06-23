// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Noise/PerlinNoiseType.h"

UPerlinNoiseType::UPerlinNoiseType()
{
	SeedStream.Initialize(Seed);
}

float UPerlinNoiseType::GetNoise(const FVector& WorldPosition, const FNoiseSettings& Settings) const
{
	float Amplitude = Settings.Amplitude;
	float Frequency = Settings.Scale;
	float NoiseValue = 0.0f;
	float MaxValue = 0.0f;
	float Persistence = Settings.Persistence;
	float Lacunarity = Settings.Lacunarity;

	FVector Pos = WorldPosition + Settings.Offset;

	for (int32 Octave = 0; Octave < Settings.Octaves; ++Octave)
	{
		// FMath::PerlinNoise3D는 [-1,1] 반환
		float Sample = FMath::PerlinNoise3D(Pos * Frequency + FVector(SeedStream.FRand(), SeedStream.FRand(), SeedStream.FRand()));
		NoiseValue += Sample * Amplitude;

		MaxValue += Amplitude;
		Amplitude *= Persistence;
		Frequency *= Lacunarity;
	}

	// Normalize to [-1,1]
	if (MaxValue > 0.0f)
	{
		NoiseValue /= MaxValue;
	}
	return NoiseValue;
}
