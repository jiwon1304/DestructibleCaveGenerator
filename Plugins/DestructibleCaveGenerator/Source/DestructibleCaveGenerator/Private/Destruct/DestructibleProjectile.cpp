// Copyright 2025 J2K2. All Rights Reserved.

#include "Destruct/DestructibleProjectile.h"

#include "Components/SphereComponent.h"
#include "Destruct/TerrainDestructComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ADestructibleProjectile::ADestructibleProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	RootComponent = Collision;
	Collision->InitSphereRadius(3.f);
	Collision->SetCollisionProfileName("BlockAll");
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap); // 필요한 채널에만 Overlap
	Collision->SetGenerateOverlapEvents(true);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ADestructibleProjectile::OnProjectileOverlap);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(Collision);
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh)
	{
		VisualMesh->SetStaticMesh(SphereMesh);
	}

	// 메시 스케일을 Collision과 일치시키기 (정확히 반지름 차이 만큼)
	const float SphereRadius = Collision->GetUnscaledSphereRadius(); // 예: 50.f
	const float DefaultMeshRadius = 10.f; // UE 기본 Sphere 메시의 반지름
	const float ScaleFactor = SphereRadius / DefaultMeshRadius;
	VisualMesh->SetRelativeScale3D(FVector(ScaleFactor));
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DestructComponent = CreateDefaultSubobject<UTerrainDestructComponent>(TEXT("DestructComponent"));
	DestructComponent->SetupAttachment(Collision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1000.f;
	ProjectileMovement->MaxSpeed = 1000.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->ProjectileGravityScale = 0.f;


}

void ADestructibleProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(10.f);
	SetActorTickInterval(0.2f);

}

void ADestructibleProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (DestructComponent&&!DestroyOnOverlap)
	{
		if (DestructComponent->ApplyDestruction())
		{
			//if (DestroyOnOverlap)Destroy();
		}
	}
}

void ADestructibleProjectile::OnProjectileOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
						 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
						 bool bFromSweep, const FHitResult& SweepResult)
{
	if (DestructComponent&&DestroyOnOverlap)
	{
		DestructComponent->ApplyDestruction();
	}
	if (DestroyOnOverlap)Destroy();
}
