// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/DCGMacros.h"
#include "TimeBudgetSystem.generated.h"
/**
 * Enum representing distinct task categories used in time budgeting.
 */
UENUM(BlueprintType)
enum class ETimeBudgetSection : uint8
{
	ChunkManager_UnloadChunks UMETA(DisplayName = "Unload Chunks", ToolTip = "Time spent unloading chunks to pool from memory to reduce memory usage."),

	ChunkManager_LoadChunks UMETA(DisplayName = "Load Chunks", ToolTip = "Time allocated for loading new chunks from pool including registration."),

	Scheduler_RenderFrustum UMETA(DisplayName = "Render Frustum", ToolTip = "Update or generate mesh for chunks visible in the current camera view (frustum)."),

	Scheduler_RenderNonFrustum UMETA(DisplayName = "Render Non-Frustum", ToolTip = "Prepare chunks not currently visible."),

	Scheduler_BackgroundLow UMETA(DisplayName = "Background Low Cost", ToolTip = "Prepare and generate mesh for new chunks. Generate small mesh first."),

	Scheduler_BackgroundHigh UMETA(DisplayName = "Background High Priority", ToolTip = "Prepare and generate mesh for new chunks. Generate close mesh first."),

	Max UMETA(Hidden)
};

/**
 * Configuration struct for assigning budget per frame to different systems.
 */
USTRUCT(BlueprintType)
struct FTimeBudgetConfig
{
	GENERATED_BODY()

	// 총 사용 가능한 시간(ms)
	/**
	 * Total time budget per frame in milliseconds. Ignored if bUseFixedTimes is true.
	 * If set to 0, all time limits are disabled.
	 */
	UPROPERTY(EditAnywhere, Category = "Budget", meta=(ToolTip="Total frame time budget in milliseconds. Ignored if bUseFixedTimes is true. If 0, disables all time limits.",EditCondition ="!bUseFixedTimes"))
	float TotalBudgetMS = 8.0f;
	
	/**
	 * Whether to interpret SectionWeights as fixed milliseconds.
	 * If true, each value in SectionWeights is interpreted as absolute time in milliseconds.
	 * If false, values are interpreted as relative weights, and TotalBudgetMS is distributed proportionally.
	 */
	UPROPERTY(EditAnywhere, Category = "Budget", meta=(ToolTip="If true, SectionWeights values are fixed milliseconds. If false, they are proportional weights distributed from TotalBudgetMS."))
	bool bUseFixedTimes = false;
	
	// 각 섹션별 가중치 (전체 합은 1.0으로 가정)
	/**
	 * Proportional weights or fixed time values (ms) for each section, depending on bUseFixedTimes.
	 * If a section's value is 0, its time limit is considered unlimited.
	 */
	UPROPERTY(EditAnywhere, Category = "Budget", meta=(ToolTip="Weight or time value (ms) per section. If a value is 0, that section has no time limit."))
	TMap<ETimeBudgetSection, float> SectionWeights;

	FTimeBudgetConfig()
	{
		SectionWeights.Add(ETimeBudgetSection::ChunkManager_UnloadChunks,1.0f);
		SectionWeights.Add(ETimeBudgetSection::ChunkManager_LoadChunks,1.0f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_RenderFrustum, 3.0f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_RenderNonFrustum, 1.0f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_BackgroundLow, 0.5f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_BackgroundHigh, 0.5f);
	}
};
/**
 * Runtime tracking of how much time each system has spent during a frame.
 */
USTRUCT(BlueprintType)
struct FTimeBudgetState
{
	GENERATED_BODY()

private:
	TMap<ETimeBudgetSection, double> StartTimes;
	TMap<ETimeBudgetSection, float> TimeSpent;
	TMap<ETimeBudgetSection, float> TimeLimits;
	double FrameStartTime = 0.0;

public:
	void Initialize(const FTimeBudgetConfig& Config)
	{
		TimeLimits.Empty();
		TimeSpent.Empty();
		StartTimes.Empty();
		FrameStartTime = FPlatformTime::Seconds();

		const int32 SectionCount = static_cast<int32>(ETimeBudgetSection::Max);
		if (Config.SectionWeights.Num() != SectionCount)
		{
			UE_LOG(LogDCG, Warning, TEXT("FTimeBudgetState::Initialize - SectionWeights size mismatch. Expected %d, got %d"), SectionCount, Config.SectionWeights.Num());
			return;
		}
		if (Config.bUseFixedTimes)
		{
			for (auto Index : Config.SectionWeights)
			{
				TimeLimits.Add(Index.Key, Index.Value);
				TimeSpent.Add(Index.Key, 0.f);
			}
		}
		else
		{
			// 총 가중치 합산
			float TotalWeight = 0.f;
			for (auto Index : Config.SectionWeights)
			{
				TotalWeight += Index.Value;
			}
			if (TotalWeight <= 0.f)
			{
				UE_LOG(LogDCG, Warning, TEXT("FTimeBudgetState::Initialize - Total weight is zero or negative"));
				return;
			}

			// 비례 기반 타임 리밋 계산
			for (auto Index : Config.SectionWeights)
			{
				ETimeBudgetSection Section = Index.Key;
				float Weight = Index.Value;
				float Ratio = Weight / TotalWeight;
				float TimeLimitMS = Config.TotalBudgetMS * Ratio;

				TimeLimits.Add(Section, TimeLimitMS);
				TimeSpent.Add(Section, 0.f);
			}
		}
		
	}

	void BeginSection(ETimeBudgetSection Section)
	{
		StartTimes.Add(Section, FPlatformTime::Seconds());
	}

	void EndSection(ETimeBudgetSection Section)
	{
		double Now = FPlatformTime::Seconds();
		if (double* StartPtr = StartTimes.Find(Section))
		{
			float ElapsedMS = static_cast<float>((Now - *StartPtr) * 1000.0);
			TimeSpent.FindOrAdd(Section) = ElapsedMS;
			StartTimes.Remove(Section);
		}
	}

	bool ShouldContinue(ETimeBudgetSection Section) const
	{
		const double* StartTime = StartTimes.Find(Section);
		const float* Limit = TimeLimits.Find(Section);
		if (!Limit||*Limit<=0)return true;
		if (StartTime && Limit)
		{
			double Now = FPlatformTime::Seconds();
			float Elapsed = static_cast<float>((Now - *StartTime) * 1000.0);
			return Elapsed < *Limit;
		}
		return false;
	}

	float GetRemainingMS(ETimeBudgetSection Section) const
	{
		const float* Spent = TimeSpent.Find(Section);
		const float* Limit = TimeLimits.Find(Section);
		if (Spent && Limit)
		{
			return *Limit - *Spent;
		}
		return 0.0f;
	}
	void LogSectionTimes() const
	{
		UE_LOG(LogDCG, Log, TEXT("[TimeBudget] --- Frame Time Budget ---"));
		for (int32 i = 0; i < static_cast<int32>(ETimeBudgetSection::Max); ++i)
		{
			ETimeBudgetSection Section = static_cast<ETimeBudgetSection>(i);

			const float* Spent = TimeSpent.Find(Section);
			const float* Limit = TimeLimits.Find(Section);

			FString SectionName = StaticEnum<ETimeBudgetSection>()->GetNameStringByValue(i);
			if (Spent && Limit)
			{
				UE_LOG(LogDCG, Log, TEXT("  [%s] Spent: %.2f ms / Limit: %.2f ms"), *SectionName, *Spent, *Limit);
			}
			else
			{
				UE_LOG(LogDCG, Warning, TEXT("  [%s] No data (Spent or Limit missing)"), *SectionName);
			}
		}
	}
};
