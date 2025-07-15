// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TimeBudgetSystem.generated.h"
UENUM(BlueprintType)
enum class ETimeBudgetSection : uint8
{
	/*MeshGeneration     UMETA(DisplayName = "Mesh Generation"),
	LODUpdate          UMETA(DisplayName = "LOD Update"),
	AsyncPrepare       UMETA(DisplayName = "Async Prepare"),*/

	ChunkManager_UnloadChunks UMETA(DisplayName = "Unload Chunks"),
	ChunkManager_LoadChunks UMETA(DisplayName = "Load Chunks"),
	
	//Scheduler_NewChunkPrepare  UMETA(DisplayName = "Prepare New Chunks"),
	//Scheduler_ExistingChunk    UMETA(DisplayName = "Prepare Existing Chunks"),
	//Scheduler_PhysicsGen       UMETA(DisplayName = "Physics Upload"),

	Scheduler_RenderFrustum    UMETA(DisplayName = "Render Frustum"),
	Scheduler_RenderNonFrustum UMETA(DisplayName = "Render Non-Frustum"),
	Scheduler_BackgroundLow    UMETA(DisplayName = "Background Low Cost"),
	Scheduler_BackgroundHigh   UMETA(DisplayName = "Background High Priority"),

	Max                        UMETA(Hidden)
};
USTRUCT(BlueprintType)
struct FTimeBudgetConfig
{
	GENERATED_BODY()

	// 총 사용 가능한 시간(ms)
	UPROPERTY(EditAnywhere, Category = "Budget")
	float TotalBudgetMS = 4.0f;

	// 각 섹션별 가중치 (전체 합은 1.0으로 가정)
	UPROPERTY(EditAnywhere, Category = "Budget")
	TMap<ETimeBudgetSection, float> SectionWeights;

	FTimeBudgetConfig()
	{
		/*SectionWeights.Add(ETimeBudgetSection::MeshGeneration, 0.0f);
		SectionWeights.Add(ETimeBudgetSection::LODUpdate, 0.0f);
		SectionWeights.Add(ETimeBudgetSection::AsyncPrepare, 0.0f);*/
		SectionWeights.Add(ETimeBudgetSection::ChunkManager_UnloadChunks,1.0f);
		SectionWeights.Add(ETimeBudgetSection::ChunkManager_LoadChunks,1.0f);
		//SectionWeights.Add(ETimeBudgetSection::Scheduler_NewChunkPrepare, 1.0f);
		//SectionWeights.Add(ETimeBudgetSection::Scheduler_ExistingChunk, 1.0f);
		//SectionWeights.Add(ETimeBudgetSection::Scheduler_PhysicsGen, 0.5f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_RenderFrustum, 2.0f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_RenderNonFrustum, 1.0f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_BackgroundLow, 0.5f);
		SectionWeights.Add(ETimeBudgetSection::Scheduler_BackgroundHigh, 0.5f);
	}
};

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
			UE_LOG(LogTemp, Warning, TEXT("FTimeBudgetState::Initialize - SectionWeights size mismatch. Expected %d, got %d"), SectionCount, Config.SectionWeights.Num());
			return;
		}

		// 총 가중치 합산
		float TotalWeight = 0.f;
		for (auto Index : Config.SectionWeights)
		{
			TotalWeight += Index.Value;
		}
		if (TotalWeight <= 0.f)
		{
			UE_LOG(LogTemp, Warning, TEXT("FTimeBudgetState::Initialize - Total weight is zero or negative"));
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
		UE_LOG(LogTemp, Log, TEXT("[TimeBudget] --- Frame Time Budget ---"));
		for (int32 i = 0; i < static_cast<int32>(ETimeBudgetSection::Max); ++i)
		{
			ETimeBudgetSection Section = static_cast<ETimeBudgetSection>(i);

			const float* Spent = TimeSpent.Find(Section);
			const float* Limit = TimeLimits.Find(Section);

			FString SectionName = StaticEnum<ETimeBudgetSection>()->GetNameStringByValue(i);
			if (Spent && Limit)
			{
				UE_LOG(LogTemp, Log, TEXT("  [%s] Spent: %.2f ms / Limit: %.2f ms"), *SectionName, *Spent, *Limit);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("  [%s] No data (Spent or Limit missing)"), *SectionName);
			}
		}
	}
};
