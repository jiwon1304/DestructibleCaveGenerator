// Copyright 2025 J2K2. All Rights Reserved.
#pragma once

#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "Containers/MpscQueue.h"
class FGameThreadDispatcher
{
private:
	using FTaskId = uint64;

	std::atomic<FTaskId> NextTaskId{1};
	FTaskId CompletedId = 0;

	struct FQueuedTask
	{
		FTaskId Id;
		TFunction<void()> Function;
		FEvent* CompletionEvent = nullptr;
	};
	TMpscQueue<FQueuedTask> Tasks;

public:
	struct FTaskHandle
	{
		FTaskId Id;
		FEvent* Event;
	};

	enum class ECounterMode
	{
		Count,
		Time
	};

	ECounterMode CounterMode = ECounterMode::Count;

	/** Limit of tasks processed in game thread tick */
	uint32 NumTaskToProcess = 2;

	/** Time limit to process task in game thread tick (in seconds). */
	double TimeToProcesss = 0.04;

	/** 게임 쓰레드에서 호출해야 함 */
	void Process()
	{
		check(IsInGameThread());

		if (CounterMode == ECounterMode::Count)
		{
			uint32 TasksLeftToProcess = NumTaskToProcess;
			while (TasksLeftToProcess > 0 && !Tasks.IsEmpty())
			{
				FQueuedTask Task;
				if (Tasks.Dequeue(Task))
				{
					Task.Function(); // 반드시 게임 쓰레드에서 실행
					CompletedId++;
					if (Task.CompletionEvent)
					{
						Task.CompletionEvent->Trigger(); // 신호만 보내고 반환은 Wait에서
					}
				}
				--TasksLeftToProcess;
			}
		}
		else if (CounterMode == ECounterMode::Time)
		{
			double StartTime = FPlatformTime::Seconds();
			while (!Tasks.IsEmpty())
			{
				FQueuedTask Task;
				if (Tasks.Dequeue(Task))
				{
					Task.Function(); // 반드시 게임 쓰레드에서 실행
					CompletedId++;
					if (Task.CompletionEvent)
					{
						Task.CompletionEvent->Trigger(); // 신호만 보내고 반환은 Wait에서
					}
				}
				double Elapsed = FPlatformTime::Seconds() - StartTime;
				if (Elapsed >= TimeToProcesss)
				{
					break;
				}
			}
		}
	}

	/** 함수 객체 등록 */
	FTaskHandle Enqueue(TFunction<void()>&& Task)
	{
		FTaskId NewId = NextTaskId.fetch_add(1);
		FEvent* Event = FPlatformProcess::GetSynchEventFromPool(false); // manual reset
		Tasks.Enqueue(FQueuedTask{NewId, MoveTemp(Task), Event});
		return {NewId, Event};
	}

	/**
	 * 반드시 Wait 후 이벤트를 반환해야 안전!
	 * Unreal 엔진 공식 패턴 참고:
	 * https://github.com/EpicGames/UnrealEngine/blob/release/Engine/Source/Runtime/Core/Public/HAL/Event.h
	 */
	void Wait(FTaskHandle& Handle)
	{
		if (!IsTaskCompleted(Handle.Id))
		{
			Handle.Event->Wait(); // 신호 올 때까지 대기
		}
		FPlatformProcess::ReturnSynchEventToPool(Handle.Event); // 반드시 Wait 후 반환
		Handle.Event = nullptr;
	}
	
	void Wait(FTaskHandle& Handle, const FTimespan& WaitTime, const bool bIgnoreThreadIdleStats = false)
	{
		if (!IsTaskCompleted(Handle.Id) && Handle.Event)
		{
			Handle.Event->Wait(WaitTime, bIgnoreThreadIdleStats); // 신호 올 때까지 대기
		}
		FPlatformProcess::ReturnSynchEventToPool(Handle.Event); // 반드시 Wait 후 반환
		Handle.Event = nullptr;
	}

	FORCEINLINE bool IsTaskCompleted(FTaskId Id) const
	{
		return Id <= CompletedId;
	}

	void Clear()
	{
		while (!Tasks.IsEmpty())
		{
			FQueuedTask Dummy;
			Tasks.Dequeue(Dummy);
			if (Dummy.CompletionEvent)
			{
				Dummy.CompletionEvent->Trigger();
				FPlatformProcess::ReturnSynchEventToPool(Dummy.CompletionEvent);
			}
		}
	}
};