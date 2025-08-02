// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "PCGRegisterActorToChunkSettings.generated.h"

/**
 * 
 */
UCLASS()
class DESTRUCTIBLECAVEGENERATOR_API UPCGRegisterActorToChunkSettings : public UPCGSettings
{
    GENERATED_BODY()
public:
    //~Begin UPCGSettings interface
#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return FName(TEXT("RegisterActorToChunk")); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("PCGRegisterActorToChunkSettings", "NodeTitle", "Register actor to chunk"); }
    virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Generic; }
#endif

protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override
    {
        // 두 개의 입력 핀 정의
        TArray<FPCGPinProperties> Pins;
        Pins.Emplace(FName(TEXT("SpawnedActors")), EPCGDataType::Point, /*bAllowMultipleConnections=*/true, /*bAllowMultipleData=*/true);
        Pins.Emplace(FName(TEXT("ChunkActor")), EPCGDataType::Point, /*bAllowMultipleConnections=*/true, /*bAllowMultipleData=*/true);
        return Pins;
    }
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override { return DefaultPointOutputPinProperties(); }
    virtual FPCGElementPtr CreateElement() const override;
    //~End UPCGSettings interface
};


class FPCGRegisterActorToChunkElement : public IPCGElement
{
public:
    virtual bool ExecuteInternal(FPCGContext* Context) const override;
};