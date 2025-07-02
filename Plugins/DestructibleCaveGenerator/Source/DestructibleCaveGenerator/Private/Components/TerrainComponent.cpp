// Copyright J2K2. All Rights Reserved.

#include "Components/TerrainComponent.h"

UTerrainComponent::UTerrainComponent()
{
}

void UTerrainComponent::DigTerrain(const FVector& Location, float Radius)
{
}

void UTerrainComponent::AddTerrain(const FVector& Location, float Radius)
{
}

void UTerrainComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UTerrainComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}
