

#include "Core/ChunkManager/ChunkManagerScheduler.h"

#include "Chunk/TerrainChunk.h"
#include "Core/TerrainManager.h"
#include "Core/Scheduler/ChunkScheduler.h"
#include "Mesh/LODCalculator.h"
#include "Utils/ChunkUtils.h"
#include "Engine/World.h"

void UChunkManagerScheduler::Initialize(ATerrainManager* InManager)
{
	Super::Initialize(InManager);

	ChunkScheduler = NewObject<UChunkScheduler>(this);
	ChunkScheduler->SetTerrainManger(OwnerManager);

	TimeBudgetState.Initialize(TimeBudgetConfig);

	FillDistance = RenderDistance+1;
}

void UChunkManagerScheduler::UpdateChunks(const FVector& ReferenceLocation)
{
	TimeBudgetState.BeginFrame();

	UpdateCameraInfo();
	
	//앞으로 이동
	//1프레임 지연되는 대신 Wait하는 병목이 사라지고 RenderThread와 시간차가 줄어들어 Flicker 감소
	ChunkScheduler->ProcessGenQueue();
	
	const UNoiseGenerator* NoiseGenerator = OwnerManager->NoiseGenerator;
	check(NoiseGenerator);

	/*TSet<FIntVector> RequiredChunks = GetRequiredChunks(ReferenceLocation, RenderDistance);
	TSet<FIntVector> FillChunks = GetRequiredChunks(ReferenceLocation, FillDistance);*/

	TArray<ATerrainChunk*> ChunksToGenerateMesh;
	TArray<ATerrainChunk*> ChunksToUpdateMesh;

	LoadAndUnloadChunks(NoiseGenerator, ChunksToGenerateMesh, ChunksToUpdateMesh,ReferenceLocation);
	ChunkScheduler->PrepareExistingChunks(ChunksToUpdateMesh, ReferenceLocation);
	ChunkScheduler->PrepareNewChunks(ChunksToGenerateMesh, ReferenceLocation);

	
	FillChunks(NoiseGenerator);
	
	if (bLogTimeBudget)TimeBudgetState.LogSectionTimes();

#if DCG_MAX_LOD_LEVEL != 0
	if (OwnerManager->bUseLOD)
	{
	    for (auto Pair : ActiveChunks)
	    {
    		FIntVector Coord = Pair.Key;
    		ATerrainChunk* Chunk = Pair.Value;

    		int32 Level, Face;
    		OwnerManager->LODCalculator->CalculateLOD(ReferenceCoord, Coord, Level, Face);
    		Chunk->UpdateLOD(Level, Face);
	    }
	}
	else
	{
		for (auto Pair : ActiveChunks)
		{
			FIntVector Coord = Pair.Key;
			ATerrainChunk* Chunk = Pair.Value;

			Chunk->UpdateLOD(0, -1);
		}
	}
#endif
}

void UChunkManagerScheduler::Release()
{
	ShutdownAsyncTasks();
	if (IsValid(ChunkScheduler))
	{
		ChunkScheduler->Release();
		ChunkScheduler = nullptr;
	}
	Super::Release();
}

void UChunkManagerScheduler::Reset()
{
	// 모든 비동기 태스크 대기 및 해제
	ShutdownAsyncTasks();

	Super::Reset();


	// 청크 재생성용 Queue 초기화
	ChunksToFill.Reset();
	FillingChunks.Reset();
	PendingChunkFillTasks.Reset();
	PrepareMeshTasks.Empty();

	// 저장 대상 청크도 초기화
	{
		FScopeLock Lock(&ChunkCoordsToSaveLock);
		ChunkCoordsToSave.Reset();
	}
	// 스케줄러도 초기화
	if (ChunkScheduler)
	{
		ChunkScheduler->Reset(); // 없으면 별도 구현 필요
	}
}

void UChunkManagerScheduler::LoadAndUnloadChunks(const UNoiseGenerator* Generator,
                                                 TArray<ATerrainChunk*>& ChunksToGenerateMesh, TArray<ATerrainChunk*>& ChunksToUpdateMesh,
                                                 const FVector& ReferenceLocation)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::LoadAndUnloadChunks);

	const FIntVector CenterChunk = WorldToChunkCoord(ReferenceLocation);
	const int32 MaxDistance = FMath::Max(RenderDistance, FillDistance);

	//----------------------------------------
	// 1. Unload (기존 방식 유지)
	//----------------------------------------
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(LoadAndUnloadChunks_Unload);
		TArray<FIntVector> ActiveChunkCoordArray;
		ActiveChunks.GetKeys(ActiveChunkCoordArray);
		bool bUnloadedExist = false;
		TimeBudgetState.BeginSection(ETimeBudgetSection::ChunkManager_UnloadChunks);
		for (const FIntVector& Coord : ActiveChunkCoordArray)
		{
			if (TimeBudgetState.ShouldContinue(ETimeBudgetSection::ChunkManager_UnloadChunks)){
				const int32 Dist = FMath::Max3(FMath::Abs(Coord.X - CenterChunk.X),
				                               FMath::Abs(Coord.Y - CenterChunk.Y),
				                               FMath::Abs(Coord.Z - CenterChunk.Z));
				if (Dist > RenderDistance)
				{
					UnloadChunk(Coord);
					bUnloadedExist = true;
				}
			}else
			{
				break;
			}
		}
		/*{
			FScopeLock Lock1(&ChunkDataMapLock);
			FScopeLock Lock2(&ChunkCoordsToSaveLock);
			for (auto ChunkData:ChunkDataMap)
			{
				if (TimeBudgetState.ShouldContinue(ETimeBudgetSection::ChunkManager_UnloadChunks))
				{
					int32 Dist = FChunkUtils::GetChunkCoordDistance(ChunkData.Key,CenterChunk);
					if (Dist>FillDistance)
					{
						if (!ChunkCoordsToSave.Contains(ChunkData.Key))
						{
							if (ChunkDataMap.Contains(ChunkData.Key))
							{
								ChunkDataMap.Remove(ChunkData.Key);
							}
						}
					}
				}else
				{
					break;
				}
			}

		}*/
		TimeBudgetState.EndSection(ETimeBudgetSection::ChunkManager_UnloadChunks);
	}

	//----------------------------------------
	// 2. 중심부터 거리 기반 순회 → Load / Fill / Update 분기
	//----------------------------------------
	TArray<FIntVector> Shell;
	TimeBudgetState.BeginSection(ETimeBudgetSection::ChunkManager_LoadChunks);
	TimeBudgetState.PauseSection(ETimeBudgetSection::ChunkManager_LoadChunks);
	for (int32 d = 0; d <= MaxDistance; ++d)
	{
		FChunkUtils::GenerateCubeShellOffsets(d, Shell); // 중심부터 거리순으로 Offsets 생성

		for (const FIntVector& Offset : Shell)
		{
			FIntVector Coord = CenterChunk + Offset;

			const bool bInLoadRange = d <= RenderDistance;
			const bool bInFillRange = d <= FillDistance;

			const bool bActive = ActiveChunks.Contains(Coord);
			bool bHasData = false;
			{
				FScopeLock Lock(&ChunkDataMapLock);
				bHasData = ChunkDataMap.Contains(Coord);
			}

			if (bInLoadRange)
			{
				if (!bActive)
				{
					if (bHasData)
					{
						// 시간 제한 체크
						if (TimeBudgetState.ShouldContinue(ETimeBudgetSection::ChunkManager_LoadChunks))
						{
							TimeBudgetState.ResumeSection(ETimeBudgetSection::ChunkManager_LoadChunks);

							FScopeLock ScopeLock(&ActiveChunksLock);
							if (ATerrainChunk* NewChunk = LoadChunk(Coord))
							{
								NewChunk->ChunkCoordinate = Coord;
								ActiveChunks.Add(Coord, NewChunk);

								const FVector WorldLocation = ChunkToWorldLocation(Coord);
								NewChunk->ResetAndActivate(Coord, WorldLocation, FVector(VoxelSize));
								//NewChunk->CurrentLOD = 0;
								NewChunk->SetActive(true);
								NewChunk->SetChunkState(ETerrainChunkState::NeedsPrepare);
								NewChunk->bUseChunkState = true;
								ChunksToGenerateMesh.Add(NewChunk);
							}
							TimeBudgetState.PauseSection(ETimeBudgetSection::ChunkManager_LoadChunks);
						}
					}
					else if (bInFillRange && !FillingChunks.Contains(Coord))
					{
						ChunksToFill.Add(Coord);
					}
				}
				else
				{
					ATerrainChunk* Chunk = ActiveChunks[Coord];
					if (Chunk->GetChunkState() == ETerrainChunkState::Modified)
					{
						Chunk->SetChunkState(ETerrainChunkState::NeedsPrepare);
						ChunksToUpdateMesh.Add(Chunk);
					}
				}
			}
			else if (bInFillRange && !bHasData && !FillingChunks.Contains(Coord))
			{
				ChunksToFill.Add(Coord);
			}
		}
	}
	TimeBudgetState.EndSection(ETimeBudgetSection::ChunkManager_LoadChunks);

}

void UChunkManagerScheduler::FillChunks(const UNoiseGenerator* Generator)
{
	if (!ChunksToFill.IsEmpty())
	{
		LaunchChunkDataTasks(/*ChunksToFill, */Generator);
	}
	ProcessPendingChunkFillTasks();

	ChunksToFill.Empty();
}

void UChunkManagerScheduler::LaunchChunkDataTasks(const UNoiseGenerator* Generator)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::LaunchChunkDataTasks)

using FChunkTask = UE::Tasks::TTask<FChunkFillResult>;
	int32 MaxConcurrentChunkTasks = FPlatformMisc::NumberOfCoresIncludingHyperthreads() * 2;
	int32 RemainingCapacity = MaxConcurrentChunkTasks - PendingChunkFillTasks.Num();
	if (RemainingCapacity <= 0)
		return;
	int32 NumTasksToLaunch = FMath::Min(RemainingCapacity, ChunksToFill.Num());
	int32 NumLaunched = 0;
	
	// 1. 비동기 Task 생성
	for (const FIntVector& Coord : ChunksToFill)
	{
		{
			FScopeLock Lock(&ChunkDataMapLock);
			if (FillingChunks.Contains(Coord) || ChunkDataMap.Contains(Coord))
			{
				continue;
			}
		}
		//ChunkActor->SetChunkState(ETerrainChunkState::Filling);
		FChunkTask Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [Generator,Coord]()-> FChunkFillResult
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(FillNoise_Task);
			if (!Generator)return {};
			TSharedPtr<FChunkData> NewChunkData = MakeShared<FChunkData>();
			Generator->FillChunkData(NewChunkData, Coord);
			return FChunkFillResult(NewChunkData, Coord);
		}, LowLevelTasks::ETaskPriority::BackgroundNormal);

		PendingChunkFillTasks.Add(MoveTemp(Task));
		FillingChunks.Add(Coord);
		if (++NumLaunched >= NumTasksToLaunch)
			break;
	}
}

void UChunkManagerScheduler::ProcessPendingChunkFillTasks()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkManager::ProcessPendingChunkFillTasks)
	if (PendingChunkFillTasks.IsEmpty()) return;

	//TArray<FChunkFillResult> CompletedResults;
	for (int32 i = PendingChunkFillTasks.Num() - 1; i >= 0; --i)
	{
		auto& Task = PendingChunkFillTasks[i];
		if (Task.IsCompleted())
		{
			FChunkFillResult Result = Task.GetResult();
			{
				FScopeLock ScopeLock(&ChunkDataMapLock);
				ChunkDataMap.Add(Result.ChunkCoord, Result.GeneratedData);
			}
			//CompletedResults.Add(Task.GetResult());
			PendingChunkFillTasks.RemoveAt(i);
			FillingChunks.Remove(Result.ChunkCoord);
		}
	}
}

/**
 * 실행 중인 모든 비동기 Task가 완료될 때까지 기다리고,
 * Task가 할당한 동적 메모리를 해제합니다.
 */
void UChunkManagerScheduler::ShutdownAsyncTasks()
{
	UE_LOG(LogDCG, Log, TEXT("Shutting down asynchronous tasks..."));
	
	// 'Chunk Data Fill' Task 정리
	if (PendingChunkFillTasks.Num() > 0)
	{
		UE_LOG(LogDCG, Log, TEXT("Waiting for %d pending chunk data fill tasks..."), PendingChunkFillTasks.Num());
		for (UE::Tasks::TTask<FChunkFillResult>& Task : PendingChunkFillTasks)
		{
			if (Task.IsValid() && !Task.IsCompleted())
			{
				Task.Wait(); // Task가 완료될 때까지 대기합니다.
			}
            
			// Task 완료 후, Task가 할당한 메모리를 반드시 해제합니다.
			if (Task.IsValid())
			{
				FChunkFillResult Result = Task.GetResult();
				if (Result.GeneratedData)
				{
					Result.GeneratedData.Reset();
				}
			}
		}
	}
	PendingChunkFillTasks.Empty();
	FillingChunks.Empty();

	// 'Prepare Mesh' Task 정리
	if (!PrepareMeshTasks.IsEmpty())
	{
		UE_LOG(LogDCG, Log, TEXT("Waiting for pending mesh preparation tasks..."));
		UE::Tasks::TTask<ATerrainChunk*> PrepareTask;
		while (PrepareMeshTasks.Dequeue(PrepareTask))
		{
			if (PrepareTask.IsValid() && !PrepareTask.IsCompleted())
			{
				PrepareTask.Wait(); // Task 완료 대기
			}
			// 결과물인 ATerrainChunk*는 UObject이므로 GC가 관리합니다. delete하지 않습니다.
		}
	}
}

void UChunkManagerScheduler::UpdateCameraInfo() const
{
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		const FVector CamLoc = PlayerController->PlayerCameraManager->GetCameraLocation();
		const FVector CamForward = PlayerController->PlayerCameraManager->GetActorForwardVector();
		//ChunkManager->ChunkScheduler->UpdateCameraInfo(CamLoc, CamForward);
		ChunkScheduler->UpdateCameraViewProjection(GetWorld());
	}
}
