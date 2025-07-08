// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Scheduler/ChunkScheduler.h"

#include "ProfileTimerSubsystem.h"
#include "Chunk/TerrainChunk.h"
#include "Core/ChunkManager.h"
#include "Core/TerrainManager.h"
#include "Core/Scheduler/TimeBudgetSystem.h"
#include "Kismet/GameplayStatics.h"


#define PREPARE_TASK

void UChunkScheduler::SetTerrainManger(ATerrainManager* InManager)
{
	TerrainManager = InManager;
	ChunkManager=InManager->ChunkManager; 
}

void UChunkScheduler::PrepareNewChunks(TArray<ATerrainChunk*>& ChunksToGenerateMesh, const FVector& PlayerLocation)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::PrepareNewChunks);
	PROFILE_BEGIN("PrepareNewChunks")
	// 0. 완료된 Task 처리
#ifdef PREPARE_TASK
	TArray<UE::Tasks::TTask<ATerrainChunk*>> CompletedTasks;
	TArray<UE::Tasks::TTask<ATerrainChunk*>> TempQueue;
	UE::Tasks::TTask<ATerrainChunk*> TaskDone;
	while (NewMeshTasks.Dequeue(TaskDone))
	{
		if (TaskDone.IsCompleted())
		{
			CompletedTasks.Add(MoveTemp(TaskDone));
		}
		else
		{
			TempQueue.Add(MoveTemp(TaskDone));
		}
	}
	// 다시 미완성된 태스크들을 큐에 삽입
	for (auto& Task : TempQueue)
		NewMeshTasks.Enqueue(MoveTemp(Task));
	{
		FScopeLock LockRender(&RenderQueueLock);
		FScopeLock LockBackground(&BackgroundQueueLock);
		// 1.확실히 Completed된 상태 Gen큐에 삽입
		for (UE::Tasks::TTask<ATerrainChunk*>& Task : CompletedTasks)
		{
			if (ATerrainChunk* ChunkDone = Task.GetResult())
			{
				const float Priority = EvaluatePriority(ChunkDone);
				const double Cost = EstimateCost(ChunkDone);
				if (GenQueue_RenderMap.Contains(ChunkDone))
					continue;

				if (!GenQueue_BackgroundMap.Contains(ChunkDone))
				{
					GenQueue_BackgroundMap.Add(ChunkDone, {ChunkDone, Priority, Cost});
				}
			}
		}
	}
	//2. Prepare 태스크로 처리
	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
	{
		//Chunk->SetActorRelativeScale3D(FVector(ChunkManager->VoxelSize));
		UE::Tasks::TTask<ATerrainChunk*> Task =
			UE::Tasks::Launch(UE_SOURCE_LOCATION,
			                  [ChunkManager = this->ChunkManager, Chunk]
			                  {
				                  if (FChunkData* ChunkData = ChunkManager->GetChunkData(Chunk->ChunkCoordinate))
				                  {
					                  Chunk->PrepareMesh(0, ChunkData);
					                  return Chunk;
				                  }
				                  return static_cast<ATerrainChunk*>(nullptr);
			                  });
		NewMeshTasks.Enqueue(MoveTemp(Task));
	}
#else
	if (ChunksToGenerateMesh.IsEmpty() || !ChunkManager)
		return;
	const FVector Scale = FVector(ChunkManager->VoxelSize);
	for (ATerrainChunk* Chunk : ChunksToGenerateMesh)
	{
		if (Chunk && !IsChunkDestroyed(Chunk))
		{
			Chunk->SetActorRelativeScale3D(Scale);
		}
	}

	ParallelFor(ChunksToGenerateMesh.Num(), [&](int32 Index)
	{
		ATerrainChunk* Chunk = ChunksToGenerateMesh[Index];
		if (!Chunk || IsChunkDestroyed(Chunk))
			return;
		
		FChunkData ChunkData;
		if (!ChunkManager->GetChunkData(Chunk->ChunkCoordinate, ChunkData))
			return;

		Chunk->PrepareMesh(0, ChunkData);

		const float Priority = EvaluatePriority(Chunk);
		const double Cost = EstimateCost(Chunk);

		/*{
			FScopeLock LockRender(&RenderQueueLock);
			if (GenQueue_RenderMap.Contains(Chunk))
				return;
		}*/

		{
			FScopeLock LockBackground(&BackgroundQueueLock);
			if (!GenQueue_BackgroundMap.Contains(Chunk))
			{
				GenQueue_BackgroundMap.Add(Chunk, {Chunk, Priority, Cost});
			}
		}
	});
#endif
	PROFILE_END("PrepareNewChunks")
}

void UChunkScheduler::PrepareExistingChunks(TArray<ATerrainChunk*>& ChunksToUpdateMesh, const FVector& PlayerLocation)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::PrepareExistingChunks);
	if (ChunksToUpdateMesh.IsEmpty() || !ChunkManager)
		return;
	PROFILE_BEGIN("PrepareExistingChunks")
	ParallelFor(ChunksToUpdateMesh.Num(), [&](const int32 Index)
	{
		ATerrainChunk* Chunk = ChunksToUpdateMesh[Index];
		if (!Chunk || IsChunkDestroyed(Chunk)) return;

		const float Priority = EvaluatePriority(Chunk);
		const double Cost = EstimateCost(Chunk);

		if (NeedsPhysicsInteraction(Chunk, PlayerLocation))
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(PrepareExistingChunks-NeedsPhysicsInteraction)
			PROFILE_BEGIN("PrepareExistingChunks-NeedsPhysicsInteraction")
			if (FChunkData* ChunkData = ChunkManager->GetChunkData(Chunk->ChunkCoordinate))
			{
				Chunk->PrepareMesh(0, ChunkData);
				{
					FScopeLock LockA(&RenderQueueLock);
					GenQueue_RenderMap.Remove(Chunk);
				}
				{
					FScopeLock LockB(&BackgroundQueueLock);
					GenQueue_BackgroundMap.Remove(Chunk);
				}
				{
					FScopeLock LockC(&PhysicsQueueLock);
					if (!GenQueue_PhysicsMap.Contains(Chunk))
					{
						GenQueue_PhysicsMap.Add(Chunk, {Chunk, Priority, Cost});
					}
				}
			}
			PROFILE_END("PrepareExistingChunks-NeedsPhysicsInteraction")
		}
		else
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(PrepareExistingChunks-Else)
			PROFILE_BEGIN("PrepareExistingChunks-Else")
			if (FChunkData* ChunkData = ChunkManager->GetChunkData(Chunk->ChunkCoordinate))
			{
				Chunk->PrepareMesh(0, ChunkData);
				{
					FScopeLock LockA(&BackgroundQueueLock);
					GenQueue_BackgroundMap.Remove(Chunk);
				}
				{
					FScopeLock LockB(&RenderQueueLock);
					if (!GenQueue_RenderMap.Contains(Chunk))
					{
						GenQueue_RenderMap.Add(Chunk, {Chunk, Priority, Cost});
					}
				}
			}
			PROFILE_END("PrepareExistingChunks-Else")
		}
		//Prepare를 경우에 따라 전부 태스크로 하는 가능성
		/*else
		{
			UE::Tasks::TTask<ATerrainChunk*> Task = UE::Tasks::Launch(
				UE_SOURCE_LOCATION, [this, Chunk]() -> ATerrainChunk*
				{
					FChunkData ChunkData;
					if (ChunkManager->GetChunkData(Chunk->ChunkCoordinate, ChunkData))
					{
						Chunk->PrepareMesh(0, ChunkData);
						return Chunk;
					}
					return nullptr;
				});

			UE::Tasks::Launch(UE_SOURCE_LOCATION, [Task = MoveTemp(Task), this, Priority, Cost]() mutable
			{
				ATerrainChunk* Result = Task.GetResult();
				if (Result)
				{
					FScopeLock Lock(&RenderQueueLock);
					GenQueue_Render.Add({Result, Priority, Cost});
				}
				return Result;
			});
		}*/
	});

	PROFILE_BEGIN("GenQueue_Physics")
	for (auto It = GenQueue_PhysicsMap.CreateIterator(); It; ++It)
	{
		FChunkTask& Task = It.Value();
		if (Task.Chunk && !IsChunkDestroyed(Task.Chunk))
		{
			//Task.Chunk->ProceduralMesh->bUseAsyncCooking = false;
			//Task.Chunk->GenerateMesh();
			Task.Chunk->UploadMesh();
			//Task.Chunk->ProceduralMesh->bUseAsyncCooking = true;
		}
		It.RemoveCurrent();
	}
	PROFILE_END("PrepareExistingChunks")
	PROFILE_END("GenQueue_Physics")
}


void UChunkScheduler::ProcessGenQueue()
{
	//추후 정렬은 여기서 할 수도
	ProcessGenQueue_Render();
	ProcessGenQueue_Background();
}

/*void UChunkScheduler::UpdateCameraInfo(const FVector& InCameraLocation, const FVector& InCameraForward)
{
	CachedCameraLocation = InCameraLocation;
	CachedCameraForward = InCameraForward;
}*/

/*void UChunkScheduler::UpdateCameraViewProjection(UWorld* WorldContext)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::UpdateCameraViewProjection);
	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0);
	if (!PC || !PC->PlayerCameraManager) return;

	// View 정보
	const FVector ViewLocation = PC->PlayerCameraManager->GetCameraLocation();
	const FRotator ViewRotation = PC->PlayerCameraManager->GetCameraRotation();

	CachedCameraLocation = ViewLocation;
	CachedCameraForward = ViewRotation.Vector();
	if (ChunkManager)
	{
		CachedCameraChunkCoord = ChunkManager->WorldToChunkCoord(CachedCameraLocation);
	}
	// 1. View Matrix 계산
	const FMatrix ViewMatrix = FInverseRotationMatrix(ViewRotation) * FTranslationMatrix(-ViewLocation);

	// 2. Projection Matrix 계산
	// GetCameraCacheView()를 통해 FMinimalViewInfo를 가져오는 것이 올바른 방법입니다.
	const FMinimalViewInfo ViewInfo = PC->PlayerCameraManager->GetCameraCacheView();
	const FMatrix ProjectionMatrix = ViewInfo.CalculateProjectionMatrix();

	// 3. View-Projection Matrix 결합
	const FMatrix ViewProjectionMatrix = ViewMatrix * ProjectionMatrix;

	// 4. 결합된 행렬로 FConvexVolume (프러스텀) 생성
	GetViewFrustumBounds(ViewFrustum, ViewProjectionMatrix, true);
	/#1#/ View Matrix (right-handed coordinate)
	const FMatrix ViewMatrix = FInverseRotationMatrix(ViewRotation) * FTranslationMatrix(-ViewLocation);

	// Projection Matrix: FMinimalViewInfo 기반 구성
	FMinimalViewInfo POV = PC->PlayerCameraManager->GetCameraCacheView();
	const FMatrix ProjectionMatrix = POV.CalculateProjectionMatrix();

	ViewProjectionMatrix = ViewMatrix * ProjectionMatrix;#1#
}*/
void UChunkScheduler::UpdateCameraViewProjection(UWorld* WorldContext)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::UpdateCameraViewProjection);
	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0);
	if (!PC || !PC->PlayerCameraManager) return;

	// 1. View 정보 가져오기 (이전과 동일)
	const FVector ViewLocation = PC->PlayerCameraManager->GetCameraLocation();
	const FRotator ViewRotation = PC->PlayerCameraManager->GetCameraRotation();
    
	// --- 뷰 행렬 생성 방식 변경 ---
    
	// 2. 카메라의 Up 벡터와 Forward 벡터를 명확하게 구합니다.
	const FVector ForwardVector = ViewRotation.Vector();
	const FVector UpVector = ViewRotation.Quaternion().GetUpVector(); // 쿼터니언에서 Up 벡터를 얻는 것이 가장 안정적입니다.

	// 3. FLookAtMatrix를 사용하여 뷰 행렬 생성 (가장 중요!)
	// 파라미터: (카메라 위치, 바라볼 지점, 카메라의 Up 방향)
	const FMatrix ViewMatrix = FLookAtMatrix(ViewLocation, ViewLocation + ForwardVector, UpVector);
    
	// --- 이하 로직은 동일 ---
    
	// 4. Projection Matrix 계산
	const FMinimalViewInfo ViewInfo = PC->PlayerCameraManager->GetCameraCacheView();
	const FMatrix ProjectionMatrix = ViewInfo.CalculateProjectionMatrix();

	// 5. View-Projection Matrix 결합
	const FMatrix ViewProjectionMatrix = ViewMatrix * ProjectionMatrix;

	// 6. 결합된 행렬로 FConvexVolume (프러스텀) 생성
	GetViewFrustumBounds(ViewFrustum, ViewProjectionMatrix, true);

	// 캐싱하는 변수들도 업데이트
	CachedCameraLocation = ViewLocation;
	CachedCameraForward = ForwardVector;
	if (ChunkManager)
	{
		CachedCameraChunkCoord = ChunkManager->WorldToChunkCoord(CachedCameraLocation);
	}
	//디버깅용
	/*
	const FVector Forward = ViewRotation.Vector();
	const FVector Up = ViewRotation.Quaternion().GetUpVector();
	const FVector Right = ViewRotation.Quaternion().GetRightVector();
	const float ArrowLength = 200.f; // 화살표 길이
	// Forward 벡터 (빨간색)
	DrawDebugDirectionalArrow(GetWorld(), ViewLocation, ViewLocation + Forward * ArrowLength, 50.f, FColor::Red, false, -1.f, 0, 5.f);
	// Up 벡터 (녹색)
	DrawDebugDirectionalArrow(GetWorld(), ViewLocation, ViewLocation + Up * ArrowLength, 50.f, FColor::Green, false, -1.f, 0, 5.f);
	// Right 벡터 (파란색)
	DrawDebugDirectionalArrow(GetWorld(), ViewLocation, ViewLocation + Right * ArrowLength, 50.f, FColor::Blue, false, -1.f, 0, 5.f);
*/
}
int32 UChunkScheduler::GetChunkCoordDistance(const FIntVector& A, const FIntVector& B) const
{
	return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y) + FMath::Abs(A.Z - B.Z); // Manhattan
}

int32 UChunkScheduler::GetDistanceFromCamera(const ATerrainChunk* Chunk) const
{
	if (!Chunk) return INT32_MAX;
	return GetChunkCoordDistance(Chunk->ChunkCoordinate, CachedCameraChunkCoord);
}

void UChunkScheduler::ProcessGenQueue_Render()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::ProcessGenQueue_Render);
	//FScopeLock Lock(&RenderQueueLock);
	PROFILE_BEGIN("ProcessGenQueue_Render")
	double StartTime = FPlatformTime::Seconds();
	//const double MaxDuration_Stage1 = 0.002; // 프러스텀 우선 2ms
	//const double MaxDuration_Stage2 = 0.001; // 나머지 2ms

	TMap<ATerrainChunk*, FChunkTask> FrustumMap;
	TMap<ATerrainChunk*, FChunkTask> NonFrustumMap;
	{
		FScopeLock Lock(&RenderQueueLock);
		for (auto It = GenQueue_RenderMap.CreateIterator(); It; ++It)
		{
			FChunkTask& Task = It.Value();
			if (!Task.Chunk || IsChunkDestroyed(Task.Chunk))
			{
				It.RemoveCurrent();
				continue;
			}

			if (EstimateCost(Task.Chunk) == 0)
			{
				//Task.Chunk->ClearMesh();
				Task.Chunk->ClearMesh();
				It.RemoveCurrent();
				continue;
			}

			if (IsInViewFrustum(Task.Chunk))
				FrustumMap.Add(Task.Chunk, Task);
			else
				NonFrustumMap.Add(Task.Chunk, Task);

			It.RemoveCurrent();
		}
	}
	auto SortByDistance = [this](const FChunkTask& A, const FChunkTask& B)
	{
		return GetDistanceFromCamera(A.Chunk) < GetDistanceFromCamera(B.Chunk);
	};

	TArray<FChunkTask> SortedFrustumChunks;
	FrustumMap.GenerateValueArray(SortedFrustumChunks);
	SortedFrustumChunks.Sort(SortByDistance);

	TArray<FChunkTask> SortedNonFrustumChunks;
	NonFrustumMap.GenerateValueArray(SortedNonFrustumChunks);
	SortedNonFrustumChunks.Sort(SortByDistance);


	//double Elapsed = FPlatformTime::Seconds() - StartTime;
	TArray<FChunkTask> RemainingFrustumChunks;
	TArray<FChunkTask> RemainingNonFrustumChunks;
	TerrainManager->TimeBudgetState.BeginSection(ETimeBudgetSection::Scheduler_RenderFrustum);
	for (FChunkTask& Task : SortedFrustumChunks)
	{
		//if (Elapsed >= MaxDuration_Stage1)
		if (!TerrainManager->TimeBudgetState.ShouldContinue(ETimeBudgetSection::Scheduler_RenderFrustum))
		{
			RemainingFrustumChunks.Add(Task);
			continue;
		}
		if (Task.Chunk && !IsChunkDestroyed(Task.Chunk))
			Task.Chunk->UploadMesh(/*true*/);

		//Elapsed = FPlatformTime::Seconds() - StartTime;
	}
	TerrainManager->TimeBudgetState.EndSection(ETimeBudgetSection::Scheduler_RenderFrustum);

	TerrainManager->TimeBudgetState.BeginSection(ETimeBudgetSection::Scheduler_RenderNonFrustum);
	for (FChunkTask& Task : SortedNonFrustumChunks)
	{
		//if (Elapsed >= (MaxDuration_Stage1 + MaxDuration_Stage2))
		if (!TerrainManager->TimeBudgetState.ShouldContinue(ETimeBudgetSection::Scheduler_RenderNonFrustum))
		{
			RemainingNonFrustumChunks.Add(Task);
			continue;
		}
		if (Task.Chunk && !IsChunkDestroyed(Task.Chunk))
			Task.Chunk->UploadMesh();

		//Elapsed = FPlatformTime::Seconds() - StartTime;
	}
	TerrainManager->TimeBudgetState.EndSection(ETimeBudgetSection::Scheduler_RenderNonFrustum);
	{
		FScopeLock Lock(&RenderQueueLock);
		for (const FChunkTask& Task : RemainingFrustumChunks)
		{
			GenQueue_RenderMap.Add(Task.Chunk, Task);
		}
		for (const FChunkTask& Task : RemainingNonFrustumChunks)
		{
			GenQueue_RenderMap.Add(Task.Chunk, Task);
		}
	}
	PROFILE_END("ProcessGenQueue_Render")
}


void UChunkScheduler::ProcessGenQueue_Background()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UChunkScheduler::ProcessGenQueue_Background);

	//FScopeLock Lock(&BackgroundQueueLock);
	PROFILE_BEGIN("ProcessGenQueue_Background")
	//const double MaxDuration_Stage1 = 0.001; // 용량 적은 청크
	//const double MaxDuration_Stage2 = 0.002; // 나머지 청크

	TArray<FChunkTask> AllTasks;
	GenQueue_BackgroundMap.GenerateValueArray(AllTasks);

	AllTasks.Sort([](const FChunkTask& A, const FChunkTask& B)
	{
		return A.EstimatedCost < B.EstimatedCost;
	});

	//double StartTime = FPlatformTime::Seconds();
	TerrainManager->TimeBudgetState.BeginSection(ETimeBudgetSection::Scheduler_BackgroundLow);
	for (int32 i = 0; i < AllTasks.Num(); ++i)
	{
		FChunkTask& Task = AllTasks[i];
		if (!TerrainManager->TimeBudgetState.ShouldContinue(ETimeBudgetSection::Scheduler_BackgroundLow))
			break;
		if (!IsChunkDestroyed(Task.Chunk))
		{
			if (Task.EstimatedCost == 0) Task.Chunk->ClearMesh();
			else
			Task.Chunk->UploadMesh();
		}
		GenQueue_BackgroundMap.Remove(Task.Chunk);
	}
	TerrainManager->TimeBudgetState.EndSection(ETimeBudgetSection::Scheduler_BackgroundLow);


	AllTasks.Sort([](const FChunkTask& A, const FChunkTask& B)
	{
		return A.Priority < B.Priority;
	});

	//StartTime = FPlatformTime::Seconds();
	TerrainManager->TimeBudgetState.BeginSection(ETimeBudgetSection::Scheduler_BackgroundHigh);
	for (int32 i = 0; i < AllTasks.Num(); ++i)
	{
		FChunkTask& Task = AllTasks[i];
		if (!TerrainManager->TimeBudgetState.ShouldContinue(ETimeBudgetSection::Scheduler_BackgroundHigh))
			break;
		if (!IsChunkDestroyed(Task.Chunk))
		{
			if (Task.EstimatedCost == 0) Task.Chunk->ClearMesh();
			else Task.Chunk->UploadMesh();
		}
		FScopeLock Lock(&BackgroundQueueLock);
		GenQueue_BackgroundMap.Remove(Task.Chunk);
	}
	TerrainManager->TimeBudgetState.EndSection(ETimeBudgetSection::Scheduler_BackgroundHigh);
	PROFILE_END("ProcessGenQueue_Background")
}


/*const float VIEW_ANGLE_THRESHOLD = 0.5f; // 약 60도
// 시야 밖이라도 렌더링을 준비해야 하는 근접 거리
const float CLOSE_DISTANCE_THRESHOLD = 1500.f; // VoxelSize 100 기준 약 1.5 청크 거리*/
float UChunkScheduler::EvaluatePriority(ATerrainChunk* Chunk) const
{
	if (!Chunk) return FLT_MAX;
	return GetDistanceFromCamera(Chunk);
	/*
	const FVector ChunkLocation = Chunk->GetActorLocation();
	const FVector ToChunk = ChunkLocation - CachedCameraLocation;
	*/

	// 1. 거리 점수 (기본 점수)
	/*const float DistanceScore = ToChunk.Size();
	return DistanceScore;*/
	/*// 2. 시야각 보너스 (정면일수록 큰 값을 빼서 우선순위를 높임)
	const float Dot = FVector::DotProduct(CachedCameraForward, ToChunk.GetSafeNormal());
    
	// Dot 값이 0~1 사이일 때 (정면 방향일 때) 보너스를 줌
	// 보너스는 거리의 일정 비율로 적용하여, 먼 곳에서도 시야 보너스가 의미있게 만듦
	const float AngleBonus = FMath::Max(0.f, Dot) * (DistanceScore * 0.5f); // 정면일수록 거리의 50%만큼 보너스

	// 최종 우선순위 = 거리 - 시야각 보너스
	float FinalPriority = DistanceScore - AngleBonus;
    
	return FinalPriority;*/
}

bool UChunkScheduler::IsInViewFrustum(ATerrainChunk* Chunk) const
{
	if (!Chunk)
	{
		return false;
	}
	if (!Chunk || !ChunkManager)
	{
		return false;
	}

	// 1. 박스의 반경(Extent) 계산
	// ChunkManager->VoxelSize: 복셀 하나의 크기
	// CHUNK_SIZE: 한 청크에 들어가는 복셀 개수 (예: 32)
	const float HalfSize = CHUNK_SIZE * ChunkManager->VoxelSize * 0.5f;
	const FVector BoxExtent(HalfSize);

	// 2. 박스의 중심(Center) 좌표 계산
	// ChunkToWorldLocation이 청크의 최소점(Min Corner)을 반환한다고 가정
	const FVector BoxMinCorner = ChunkManager->ChunkToWorldLocation(Chunk->ChunkCoordinate);
	const FVector BoxCenter = BoxMinCorner + BoxExtent; // 중심점 = 최소점 + 반경

	// 3. 정확한 중심점과 반경으로 교차 검사
	return ViewFrustum.IntersectBox(BoxCenter, BoxExtent);
	
	/*FVector Origin = ChunkManager->ChunkToWorldLocation(Chunk->ChunkCoordinate);
	FVector Extent = FVector(CHUNK_SIZE * ChunkManager->VoxelSize);
	// 엔진의 최적화된 교차 검사 함수 사용
	return ViewFrustum.IntersectBox(Origin, Extent);*/
}

//필요한가?
/*
bool UChunkScheduler::ShouldBeInRenderQueue(ATerrainChunk* Chunk) const
{
	if (!Chunk) return false;

	const FVector ChunkLocation = Chunk->GetActorLocation();
	const FVector ToChunk = ChunkLocation - CachedCameraLocation;
	const float DistanceSquared = ToChunk.SizeSquared();

	// 1. 매우 가까운 거리에 있는가? (뒤를 도는 즉시 보여야 함)
	if (DistanceSquared < FMath::Square(CLOSE_DISTANCE_THRESHOLD))
	{
		return true;
	}

	// 2. 시야각 내에 있는가?
	const float Dot = FVector::DotProduct(CachedCameraForward, ToChunk.GetSafeNormal());
	if (Dot > VIEW_ANGLE_THRESHOLD)
	{
		return true;
	}

	return false;
}
*/


bool UChunkScheduler::NeedsPhysicsInteraction(ATerrainChunk* Chunk, const FVector& PlayerLocation) const
{
	if (!Chunk) return false;
	return GetDistanceFromCamera(Chunk) <= 1;
	/*const float PhysicsRange = 1000.f; // example threshold
	return FVector::DistSquared(Chunk->GetActorLocation(), PlayerLocation) < FMath::Square(PhysicsRange);*/
}

double UChunkScheduler::EstimateCost(ATerrainChunk* Chunk) const
{
	return Chunk ? static_cast<double>(Chunk->GetVerticesNum()) : DBL_MAX;
}

bool UChunkScheduler::IsChunkDestroyed(ATerrainChunk* Chunk) const
{
	return !IsValid(Chunk)/* || Chunk->kill()*/;
}
