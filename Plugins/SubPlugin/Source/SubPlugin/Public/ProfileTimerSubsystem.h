// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProfileTimerSubsystem.generated.h"
#define PROFILE_BEGIN(Label) \
	if (UProfileTimerSubsystem* Timer = UProfileTimerSubsystem::Get()) \
		Timer->_BeginProfile(Label);

#define PROFILE_END(Label) \
	if (UProfileTimerSubsystem* Timer = UProfileTimerSubsystem::Get()) \
		Timer->_EndProfile(Label);

// 스코프 기반 프로파일링
#define PROFILE_SCOPE(Label) \
	FScopedProfileTimer PREPROCESSOR_JOIN(ProfileTimer_, __LINE__)(Label);

#define PROFILE_SCOPE_TIME(LabelStr) \
	const double __StartTime = FPlatformTime::Seconds(); \
	ON_SCOPE_EXIT \
		{ \
			/* FString이 char* 와 TCHAR* 를 모두 받아 자동 변환해줍니다. */ \
			const FString __LabelAsFString = (LabelStr); \
			const double __EndTime = FPlatformTime::Seconds(); \
			const double __Elapsed = (__EndTime - __StartTime); \
			const double __Ms = __Elapsed * 1000.0; \
			/* FString의 TCHAR* 변환 연산자(*)를 사용해 UE_LOG에 전달합니다. */ \
			UE_LOG(LogTemp, Log, TEXT("%s: %.2f ms"), *__LabelAsFString, __Ms); \
		};
/*
#define PROFILE_BEGIN(Label) \
if (UWorld* World = GEngine->GetWorldFromContextObjectChecked(this)) \
	if (UGameInstance* GI = World->GetGameInstance()) \
		if (UProfileTimerSubsystem* Subsystem = GI->GetSubsystem<UProfileTimerSubsystem>()) \
			Subsystem->_BeginProfile(Label);

#define PROFILE_END(Label) \
if (UWorld* World = GEngine->GetWorldFromContextObjectChecked(this)) \
	if (UGameInstance* GI = World->GetGameInstance()) \
		if (UProfileTimerSubsystem* Subsystem = GI->GetSubsystem<UProfileTimerSubsystem>()) \
			Subsystem->_EndProfile(Label);
			*/

USTRUCT()
struct FProfileTimerData
{
	GENERATED_BODY()

	double StartTime = 0.0;
	float LastResult = 0.0f;
	float MinTime = -1.0f;
	float MaxTime = -1.0f;
	double AccumulatedTime = 0.0;
	int32 SampleCount = 0;
	float AverageTime_1Sec = 0.0f;

	void Update(float NewResult)
	{
		LastResult = NewResult;
		if (MinTime < 0.0f)
		{
			MinTime = MaxTime = NewResult;
		}
		else
		{
			MinTime = FMath::Min(MinTime, NewResult);
			MaxTime = FMath::Max(MaxTime, NewResult);
		}
	}
};

UCLASS()
class SUBPLUGIN_API UProfileTimerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 타이머 시작
	void _BeginProfile(const FString& Label);

	// 타이머 종료 및 결과 반환 (ms)
	float _EndProfile(const FString& Label);
	static UProfileTimerSubsystem* Get();

	virtual void Deinitialize() override
	{
		CachedSubsystem = nullptr;
	}

protected:
	// 초기화 시 자동 호출
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 매 프레임 호출할 Tick (FTicker 기반)
	bool Tick(float DeltaTime);

	// 평균 계산 및 Draw 호출
	void UpdateAndDraw();

private:
	TMap<FString, FProfileTimerData> Timers;
	double TimeSinceLastAverage = 0.0;
	const float AverageInterval = 1.0f; // 1초 간격
private:
	static inline UProfileTimerSubsystem* CachedSubsystem = nullptr;
};

// RAII 기반 스코프 타이머
class FScopedProfileTimer
{
public:
	explicit FScopedProfileTimer(const FString& InLabel)
		: Label(InLabel)
	{
		if (UProfileTimerSubsystem* Timer = UProfileTimerSubsystem::Get())
		{
			Timer->_BeginProfile(Label);
		}
	}

	~FScopedProfileTimer()
	{
		if (UProfileTimerSubsystem* Timer = UProfileTimerSubsystem::Get())
		{
			Timer->_EndProfile(Label);
		}
	}

private:
	FString Label;
};
