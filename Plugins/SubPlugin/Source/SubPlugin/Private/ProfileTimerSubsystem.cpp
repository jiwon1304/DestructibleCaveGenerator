// Copyright J2K2. All Rights Reserved.


#include "ProfileTimerSubsystem.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"
#include "Misc/OutputDeviceDebug.h"
// ProfileTimerSubsystem.h
UProfileTimerSubsystem* UProfileTimerSubsystem::Get()
{
	if (CachedSubsystem)
		return CachedSubsystem;
 
	if (GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (UWorld* World = Context.World())
			{
				if (UGameInstance* GI = World->GetGameInstance())
				{
					CachedSubsystem = GI->GetSubsystem<UProfileTimerSubsystem>();
					return CachedSubsystem;
				}
			}
		}
	}
	return nullptr;
}
void UProfileTimerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Warning, TEXT("Profile Timer"));
	// FTicker를 통한 매 프레임 Tick 설정
	/*FTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UProfileTimerSubsystem::Tick), 0.0f);*/
}

void UProfileTimerSubsystem::_BeginProfile(const FString& Label)
{
	FScopeLock Lock(&CriticalSection);
	FProfileTimerData& Timer = Timers.FindOrAdd(Label);
	Timer.StartTime = FPlatformTime::Seconds();
}

float UProfileTimerSubsystem::_EndProfile(const FString& Label)
{
	FProfileTimerData* TimerPtr = Timers.Find(Label);
	if (!TimerPtr || TimerPtr->StartTime == 0.0)
	{
		return -1.0f;
	}

	FProfileTimerData& Timer = *TimerPtr;
	const double Elapsed = FPlatformTime::Seconds() - Timer.StartTime;
	const float ElapsedMs = static_cast<float>(Elapsed * 1000.0);

	Timer.Update(ElapsedMs);
	Timer.AccumulatedTime += ElapsedMs;
	Timer.SampleCount++;
	Timer.StartTime = 0.0;

	//TODO:
	//Ticker 등으로 빼기
	UpdateAndDraw();
	return ElapsedMs;
}
bool UProfileTimerSubsystem::Tick(float DeltaTime)
{
	TimeSinceLastAverage += DeltaTime;
	UE_LOG(LogTemp, Warning, TEXT("UProfileTimerSubsystem::Tick"));
	if (TimeSinceLastAverage >= AverageInterval)
	{
		UpdateAndDraw();
		TimeSinceLastAverage = 0.0;
	}

	return true; // 계속 호출되도록
}

void UProfileTimerSubsystem::UpdateAndDraw()
{
	// 멀티쓰레드 환경에서 아래의 for문을 돌면서 Timers를 수정하는 경우가 있음.
	auto TimerDup = Timers;
	for (auto& Elem : TimerDup)
	{
		FProfileTimerData& Data = Elem.Value;
		if (Data.SampleCount > 0)
		{
			Data.AverageTime_1Sec = static_cast<float>(Data.AccumulatedTime / Data.SampleCount);
			Data.SampleCount = 0;
			Data.AccumulatedTime = 0.0;
		}

		if (GEngine)
		{
			const uint64 Key = GetTypeHash(Elem.Key);
			FString Msg = FString::Printf(TEXT("%s: %.2f ms (Avg: %.2f, Min: %.2f, Max: %.2f)"),
				*Elem.Key,
				Data.LastResult,
				Data.AverageTime_1Sec,
				Data.MinTime,
				Data.MaxTime);

			GEngine->AddOnScreenDebugMessage(Key, 500.f, FColor::Green, Msg);
		}
	}
}