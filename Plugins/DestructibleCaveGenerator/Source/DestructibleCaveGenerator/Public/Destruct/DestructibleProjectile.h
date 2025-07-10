// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DestructibleProjectile.generated.h"

class UTerrainDestructComponent;
class USphereComponent;
class UProjectileMovementComponent;

UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API ADestructibleProjectile : public AActor
{
	GENERATED_BODY()

public:
	ADestructibleProjectile();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool DestroyOnOverlap=true;
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USphereComponent* Collision;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* VisualMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UTerrainDestructComponent* DestructComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UProjectileMovementComponent* ProjectileMovement;
	
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	UFUNCTION()
	void OnProjectileOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
						 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
						 bool bFromSweep, const FHitResult& SweepResult);
};
