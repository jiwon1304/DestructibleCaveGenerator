// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "Destruct/TerrainDestructComponent.h"

#include "Components/SphereComponent.h"
#include "Core/ChunkManager.h"
#include "Core/ModifierManager.h"
#include "Core/TerrainManager.h"
#include "Core/TerrainSubsystem.h"


UTerrainDestructComponent::UTerrainDestructComponent()
{
	// if (bAutoApplyOnBeginPlay)
	// {
	// 	ApplyDestruction();
	// }
	PrimaryComponentTick.bCanEverTick = true; // Tick 활성화
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickInterval = 0.05f; // 0.2초마다 Tick (5 FPS)

	//bTickApplyEnabled = true;
	// 기본 컴포넌트를 SphereComponent로 생성 (에디터에서 변경 가능)
	ShapeComponent = CreateDefaultSubobject<USphereComponent>(TEXT("ShapeComponent"));
	static_cast<USphereComponent*>(ShapeComponent)->SetSphereRadius(300.f);
	ShapeComponent->SetupAttachment(this); // 부모는 SceneComponent
	
	ShapeComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShapeComponent->SetGenerateOverlapEvents(false);
	ShapeComponent->SetHiddenInGame(true);
	ShapeComponent->bHiddenInGame = true;
	ShapeComponent->SetVisibility(false, true);
}

void UTerrainDestructComponent::BeginPlay()
{
	Super::BeginPlay();

	/*if (bAutoApplyOnBeginPlay)
	{
		ApplyDestruction();
	}*/
}

void UTerrainDestructComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	//DrawDebugSphere(GetWorld(), ShapeComponent->GetComponentLocation(), static_cast<USphereComponent*>(ShapeComponent)->GetScaledSphereRadius(), 16, FColor::Red, false, 5.0f);

	/*if (bTickApplyEnabled)
	{
		ApplyDestruction();
	}*/
	if (ChunkManager)
	{
		ChunkManager->GetChunkCoordsInRange(CoordsInFillDistance,GetComponentLocation(),FillDistance);
		for (FIntVector& It:CoordsInFillDistance)
			ChunkManager->AddToFillQueue(It);
	}
}

int32 UTerrainDestructComponent::ApplyDestruction()
{
	if (!ShapeComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainDestructActor: ShapeComponent is missing"));
		return 0;
	}


	if (!ModifierManager)
	{
		if (UWorld* World = GetWorld())
		{
			UTerrainSubsystem* TerrainSubsystem = World->GetSubsystem<UTerrainSubsystem>();
			if (TerrainSubsystem && TerrainSubsystem->GetTerrainManager())
			{
				ModifierManager = TerrainSubsystem->GetTerrainManager()->ModifierManager;
				ChunkManager = TerrainSubsystem->GetTerrainManager()->ChunkManager;
			}
		}
	}
	if (ModifierManager)
	{
		return ModifierManager->DigWithShape(ShapeComponent, Strength);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATerrainDestructActor: Failed to find ModifierManager"));
	}
	return 0;
}
void UTerrainDestructComponent::OnRegister()
{
	Super::OnRegister();

	if (ShapeComponent && ShapeComponent->GetAttachParent() != this)
	{
		ShapeComponent->SetupAttachment(this);
	}
}