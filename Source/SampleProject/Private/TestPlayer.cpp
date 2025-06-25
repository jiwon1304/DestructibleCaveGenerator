// Fill out your copyright notice in the Description page of Project Settings.


#include "TestPlayer.h"


//#include "ProfileTimerSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
// Sets default values
ATestPlayer::ATestPlayer()
{

 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 충돌 비활성화
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 중력 무시
	GetCharacterMovement()->GravityScale = 0.0f;

	// 비행 모드로 설정 (중력 없이 자유 이동)
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);

	// 속도 조정 (옵션)
	GetCharacterMovement()->MaxFlySpeed = 1200.f;

	
	PointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PointLight"));
	PointLight->SetupAttachment(RootComponent);
	PointLight->SetIntensity(5000.f);
	PointLight->SetVisibility(false); // 기본 OFF

	SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
	SpotLight->SetupAttachment(RootComponent);
	SpotLight->SetIntensity(5000.f);
	SpotLight->SetInnerConeAngle(20.f);
	SpotLight->SetOuterConeAngle(45.f);
	SpotLight->SetVisibility(true); // 기본 ON

	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	GetCharacterMovement()->BrakingFrictionFactor = 0.f;


}

// Called when the game starts or when spawned
void ATestPlayer::BeginPlay()
{
	Super::BeginPlay();
	PointLight->SetVisibility(!bUseSpotLight);
	SpotLight->SetVisibility(bUseSpotLight);
	
}

void ATestPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// 이동 누적 처리
	FVector MoveDir = FVector::ZeroVector;
	//PROFILE_BEGIN("T")
	/*{
		int n=1000;
		TArray<float> Points;
		for (int i=0;i<n;i++)
		{
			Points.Add(i);
		}
		for (int i=0;i<n;i++)
		{
			for (int j=0;j<n;j++)
			{
				if (Points[i]>Points[j])
				{
					int t = Points[i];
					Points[i] = Points[j];
					Points[j] = t;
				}
			}
		}
	}*/
	if (Controller)
	{
		// Pitch 포함된 정방향
		const FRotator ControlRot = Controller->GetControlRotation();
		const FVector Forward = ControlRot.Vector();
		const FVector Right = FRotationMatrix(ControlRot).GetScaledAxis(EAxis::Y);

		MoveDir += Forward * InputForward;
		MoveDir += Right * InputRight;
	}
	if (!MoveDir.IsNearlyZero())
	{
		MoveDir = MoveDir.GetSafeNormal();
		const float Speed = 1200.f;
		AddActorWorldOffset(MoveDir * Speed * DeltaTime, true);
	}
	FRotator CamRot = Controller->GetControlRotation();
	SpotLight->SetWorldRotation(CamRot);
	
	//PROFILE_END("T")
}

// Called to bind functionality to input
void ATestPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindKey(EKeys::L, IE_Pressed, this, &ATestPlayer::ToggleLightType);
	PlayerInputComponent->BindAxis("MoveForward", this, &ATestPlayer::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &ATestPlayer::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &ATestPlayer::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &ATestPlayer::LookUp);


}

void ATestPlayer::ToggleLightType()
{
	bUseSpotLight = !bUseSpotLight;

	SpotLight->SetVisibility(bUseSpotLight);
	PointLight->SetVisibility(!bUseSpotLight);
}
void ATestPlayer::MoveForward(float Value)
{
	InputForward = Value;
}

void ATestPlayer::MoveRight(float Value)
{
	InputRight = Value;
}

void ATestPlayer::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void ATestPlayer::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}