// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CavePreset.generated.h"

UENUM(BlueprintType)
enum class ECaveType : uint8
{
    Cheese      UMETA(DisplayName = "Cheese"),
    Spaghetti   UMETA(DisplayName = "Spaghetti"),
    Noodle      UMETA(DisplayName = "Noodle"),
    Pillar      UMETA(DisplayName = "Pillar")
};

UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UCavePreset : public UObject
{
    GENERATED_BODY()

public:
    // 동굴 타입
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
    ECaveType CaveType;

    // Z축 높이 범위
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
    float MinZ = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
    float MaxZ = 256.0f;

    // 동굴 크기 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
    float CaveSize = 1.0f;

    // 동굴 빈도 파라미터
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
    float CaveFrequency = 1.0f;

    // DensityFunction 조합 메서드 (구현은 .cpp)
    UFUNCTION(BlueprintCallable, Category = "Cave")
    virtual class UDensityFunction* CreateDensityFunction();
};