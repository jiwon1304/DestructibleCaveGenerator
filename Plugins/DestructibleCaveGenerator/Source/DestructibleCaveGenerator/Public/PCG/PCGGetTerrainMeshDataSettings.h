// Copyright 2025 J2K2. All Rights Reserved.

#pragma once

#include "Elements/PCGDataFromActor.h"
#include "PCGGetTerrainMeshDataSettings.generated.h"

UCLASS(BlueprintType)
class UPCGGetTerrainMeshDataSettings : public UPCGDataFromActorSettings
{
	GENERATED_BODY()

public:
	//~Begin UPCGSettings interface
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override;
	virtual FText GetDefaultNodeTitle() const override;
#endif
	
protected:
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;

	//~End UPCGSettings interface

	//~Begin UPCGDataFromActorSettings interface
public:
	virtual EPCGDataType GetDataFilter() const override { return EPCGDataType::Spatial; }

protected:
#if WITH_EDITOR
	virtual bool DisplayModeSettings() const override { return false; }
#endif
	//~End UPCGDataFromActorSettings

};