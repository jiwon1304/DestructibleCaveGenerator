// Fill out your copyright notice in the Description page of Project Settings.


#include "PCG/PCGRegisterActorToChunkSettings.h"
#include "Data/PCGPointData.h"
#include "PCGContext.h"
#include "Chunk/TerrainChunk.h"
#include "PCG/TerrainChunkPCG.h"
#include "PCG/TerrainManagerPCG.h"

UE_DISABLE_OPTIMIZATION

FPCGElementPtr UPCGRegisterActorToChunkSettings::CreateElement() const
{
	return MakeShared<FPCGRegisterActorToChunkElement>();
}

bool FPCGRegisterActorToChunkElement::ExecuteInternal(FPCGContext* Context) const
{
	using AttributeType = FPCGMetadataAttribute<FSoftObjectPath>;
	ATerrainChunkPCG* Chunk = nullptr;
	ATerrainManagerPCG* Manager = nullptr;
	
	// Pin 이름 정의
	static const FName SpawnedActorName = "SpawnedActors";
	static const FName ChunkActorName = "ChunkActor";

	// 각 Pin의 데이터 가져오기
	TArray<FPCGTaggedData> SpawnedActorInputs = Context->InputData.GetInputsByPin(SpawnedActorName);
	TArray<FPCGTaggedData> ChunkActorInput = Context->InputData.GetInputsByPin(ChunkActorName);

	// Chunk Actor를 먼저 가져오기
	const UPCGPointData* ChunkPointData = Cast<UPCGPointData>(ChunkActorInput[0].Data);
	if (!ChunkPointData) return false;

	if (const FPCGMetadataAttributeBase* ChunkRefAttribute = ChunkPointData->Metadata->GetConstAttribute("ActorReference"))
	{
		const AttributeType* ChunkSoftPathAttribute = static_cast<const AttributeType*>(ChunkRefAttribute);
		FSoftObjectPath ChunkPath = ChunkSoftPathAttribute->GetValue(0);

		// 5. Actor 로드
		Chunk = Cast<ATerrainChunkPCG>(ChunkPath.TryLoad());
		if (!Chunk)
		{
			UE_LOG(LogDCG, Error, TEXT("Chunk class should be TerrainChunkPCG. You can change from ChunkManager."))
			return false;
		}
		Manager = Cast<ATerrainManagerPCG>(Chunk->Manager);
		if (!Manager)
		{
			UE_LOG(LogDCG, Error, TEXT("ChunkManager should be TerrainManagerPCG. Spawn ATerrainChunkManager or inherit from it."))
			return false;
		}
		// UE_LOG(LogDCG, Warning, TEXT("Chunk : %s"), *Chunk->GetName())
	}

	// static mesh spawner로 생성된 액터 가져오기
	for (const FPCGTaggedData& Input : SpawnedActorInputs)
	{
		const UPCGPointData* ActorPointData = Cast<UPCGPointData>(Input.Data);
		if (!ActorPointData) continue;

		if (const FPCGMetadataAttributeBase* ActorRefAttribute = ActorPointData->Metadata->GetConstAttribute("ActorReference"))
		{
			const AttributeType* ActorSoftPathAttribute = static_cast<const AttributeType*>(ActorRefAttribute);
			
			// point 하나당 하나의 actor가 들어옴
			for (int32 i = 0; i < ActorPointData->GetNumPoints(); ++i)
			{
				// 4. SoftObjectPath 값 얻기
				FSoftObjectPath ActorPath = ActorSoftPathAttribute->GetValue(i);

				// 5. Actor 로드
				AActor* Actor = Cast<AActor>(ActorPath.TryLoad());
				if (Actor)
				{
					// UE_LOG(LogDCG, Warning, TEXT("Actor : %s"), *Actor->GetName())
					// 원하는 actor 로직 처리
					Manager->RegisterActorToChunk(Chunk->ChunkCoordinate, Actor);
				}
			}
		}
	}

	return true;
}
