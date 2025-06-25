// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/NoiseGenerator.h"
#include "NoiseTextureTestActor.generated.h"

/**
 * FastNoiseLite의 GenerateNoisePreview 함수를 테스트하기 위한 Actor 클래스
 * 에디터에서 다양한 노이즈 설정을 조정하고 CallInEditor 함수로 결과를 확인할 수 있습니다.
 */
UCLASS()
class ANoiseTextureTestActor : public AActor
{
	GENERATED_BODY()

public:
	ANoiseTextureTestActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise")
	FNoiseSettings NoiseSettings; // 변경: EFastNoiseType 관련 멤버 제거, NoiseSettings만 사용

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise|Preview")
	int32 ImageWidth = 512;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise|Preview")
	int32 ImageHeight = 512;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise|Preview")
	int32 SampleValuesToShow = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Noise|Preview")
	bool bShowDetailedStats = false;

	UFUNCTION(CallInEditor, Category="Noise|Test")
	void TestNoiseGeneration();

protected:
	void CalculateAndLogStatistics(const TArray<float>& NoiseData);
	void LogSampleValues(const TArray<float>& NoiseData);

	FNoiseSettings CreateNoiseSettings() const; // 필요 시, NoiseSettings 복사/변환용
};