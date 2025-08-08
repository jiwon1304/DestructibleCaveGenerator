// // Fill out your copyright notice in the Description page of Project Settings.
//
// #include "PCG/PCGGetTerrainMeshDataSettings.h"
//
// #include "PCGContext.h"
// #include "Data/PCGDynamicMeshData.h"
// #include "Data/PCGGetDataFunctionRegistry.h"
// #include "Helpers/PCGGeometryHelpers.h"
// #include "Helpers/PCGHelpers.h"
//
// #include "Elements/PCGGetDynamicMeshData.h"
// #include "Elements/PCGPointOperationElementBase.h"
//
// #include "GeometryScript/SceneUtilityFunctions.h"
// #include "DynamicMeshActor.h"
// // #include "ConversionUtils/SceneComponentToDynamicMesh.h"
// #include "Materials/MaterialInterface.h"
//
// UE_DISABLE_OPTIMIZATION
//
// #define LOCTEXT_NAMESPACE "PCGGetTerrainMeshDataElement"
//
// #if WITH_EDITOR
// FName UPCGGetTerrainMeshDataSettings::GetDefaultNodeName() const
// {
// 	return FName(TEXT("GetTerrainMeshData"));
// }
//
// FText UPCGGetTerrainMeshDataSettings::GetDefaultNodeTitle() const
// {
// 	return LOCTEXT("NodeTitle", "Get Terrain Mesh Data");
// }
// #endif // WITH_EDITOR
//
// TArray<FPCGPinProperties> UPCGGetTerrainMeshDataSettings::OutputPinProperties() const
// { 
// 	TArray<FPCGPinProperties> PinProperties;
// 	PinProperties.Emplace(PCGPinConstants::DefaultOutputLabel, EPCGDataType::DynamicMesh);
//
// 	return PinProperties;
// }
//
// bool PCGGetTerrainMeshData::GetTerrainMeshDataFromActor(FPCGContext* InContext,
// 	const FPCGGetDataFunctionRegistryParams& InParams, AActor* InActor, FPCGGetDataFunctionRegistryOutput& Output)
// {
// 	// Request Dynamic Mesh Data filter explicitly, otherwise it would consume too many actors/components.
// 	if (InParams.DataTypeFilter != EPCGDataType::DynamicMesh)
// 	{
// 		return false;
// 	}
// 	
// 	check(InActor);
//
// 	// Early out if the actor gets rejected by the component selector
// 	if (InParams.ComponentSelector && !InParams.ComponentSelector->FilterActor(InActor))
// 	{
// 		return false;
// 	}
// 	
// 	if (ADynamicMeshActor* DynMeshActor = Cast<ADynamicMeshActor>(InActor))
// 	{
// 		UDynamicMeshComponent* Component = DynMeshActor->GetDynamicMeshComponent();
// 		if (!Component || !Component->GetDynamicMesh())
// 		{
// 			return false;
// 		}
// 		
// 		auto NameTagsToStringTags = [](const FName& InName) { return InName.ToString(); };
// 		TSet<FString> ActorTags;
// 		Algo::Transform(InActor->Tags, ActorTags, NameTagsToStringTags);
// 		
// 		UPCGDynamicMeshData* Data = FPCGContext::NewObject_AnyThread<UPCGDynamicMeshData>(InContext);
// 		Data->Initialize(Component->GetDynamicMesh(), /*bCanTakeOwnership=*/false, Component->GetMaterials());
//
// 		FPCGTaggedData& TaggedData = Output.Collection.TaggedData.Emplace_GetRef();
// 		TaggedData.Data = Data;
// 		TaggedData.Tags = ActorTags;
// 		return true;
// 	}
// 	else
// 	{
// 		return false;
// 	}
// }
//
//
// bool PCGGetTerrainMeshData::GetTerrainMeshDataFromComponent(FPCGContext* InContext, const FPCGGetDataFunctionRegistryParams& InParams, UActorComponent* InActorComponent, FPCGGetDataFunctionRegistryOutput& Output)
// {
// 	check(InActorComponent);
//
// 	// Request Dynamic Mesh Data filter explicitly, otherwise it would consume too many actors/components.
// 	if (InParams.DataTypeFilter != EPCGDataType::DynamicMesh)
// 	{
// 		return false;
// 	}
//
// 	if (InParams.bIgnorePCGGeneratedComponents && InActorComponent->ComponentTags.Contains(PCGHelpers::DefaultPCGTag))
// 	{
// 		return false;
// 	}
// 	
// 	// Check if it is a scene component and try to extract it.
// 	if (USceneComponent* SceneComponent = Cast<USceneComponent>(InActorComponent))
// 	{
// 		UPCGDynamicMeshData* OutputData = FPCGContext::NewObject_AnyThread<UPCGDynamicMeshData>(InContext);
// 		UDynamicMesh* NewDynamicMesh = OutputData->GetMutableDynamicMesh();
// 		check(NewDynamicMesh);
//
// 		const UPCGGetDynamicMeshDataSettings* Settings = InContext ? InContext->GetInputSettings<UPCGGetDynamicMeshDataSettings>() : nullptr;
// 		
// 		// Adaptation of UGeometryScriptLibrary_SceneUtilityFunctions::CopyMeshFromComponent, since we don't have access to the Material list with this one.
// 		FTransform Transform;
// 		FText ErrorMessage;
// 		UE::Conversion::FToMeshOptions Options{};
// 		if (Settings)
// 		{
// 			Options.bWantNormals = Settings->Options.bWantNormals;
// 			Options.bWantTangents = Settings->Options.bWantTangents;
// 			Options.bWantInstanceColors = Settings->Options.bWantInstanceColors;
// 			// Options.LODType = PCGGeometryHelpers::SafeConversionLODType(Settings->Options.RequestedLOD.LODType);
// 			Options.LODIndex = Settings->Options.RequestedLOD.LODIndex;
// 		}
//
// 		TArray<UMaterialInterface*> ComponentMaterialList;
// 		TArray<UMaterialInterface*> AssetMaterialList;
//
// 		const bool bSuccess = UE::Conversion::SceneComponentToDynamicMesh(SceneComponent, Options, /*bTransformToWorld=*/false, NewDynamicMesh->GetMeshRef(), Transform, ErrorMessage, &ComponentMaterialList, &AssetMaterialList);
// 		if (bSuccess)
// 		{
// 			OutputData->SetMaterials(!ComponentMaterialList.IsEmpty() ? ComponentMaterialList : AssetMaterialList);
// 			
// 			auto NameTagsToStringTags = [](const FName& InName) { return InName.ToString(); };
//
// 			FPCGTaggedData& TaggedData = Output.Collection.TaggedData.Emplace_GetRef();
// 			TaggedData.Data = OutputData;
// 			
// 			Algo::Transform(SceneComponent->ComponentTags, TaggedData.Tags, NameTagsToStringTags);
//
// 			if (InParams.bAddActorTags && SceneComponent->GetOwner())
// 			{
// 				TSet<FString> ActorTags;
// 				Algo::Transform(SceneComponent->GetOwner()->Tags, ActorTags, NameTagsToStringTags);
// 				TaggedData.Tags.Append(ActorTags);
// 			}
// 		}
// 		else
// 		{
// 			// If it fails, we still return true so we don't falloff on default getter behavior. 
// 			PCGLog::LogErrorOnGraph(ErrorMessage, InContext);
// 		}
//
// 		return true;
// 	}
// 	else
// 	{
// 		return false;
// 	}
// }
//
// FPCGElementPtr UPCGGetTerrainMeshDataSettings::CreateElement() const
// {
// 	return MakeShared<FPCGGetTerrainMeshDataElement>();
// }
//
// bool FPCGGetTerrainMeshDataElement::ExecuteInternal(FPCGContext* InContext) const
// {
// 	return true;
// 	// TRACE_CPUPROFILER_EVENT_SCOPE(FPCGNormalToDensityElement::Execute);
// 	//
// 	// ContextType* Context = static_cast<ContextType*>(InContext);
// 	//
// 	// const UPCGNormalToDensitySettings* Settings = Context->GetInputSettings<UPCGNormalToDensitySettings>();
// 	// check(Settings);
// 	//
// 	// const FVector Normal = Settings->Normal.GetSafeNormal();
// 	// const double Offset = Settings->Offset;
// 	// const double Strength = Settings->Strength;
// 	// const PCGNormalToDensityMode DensityMode = Settings->DensityMode;
// 	//
// 	// const double InvStrength = 1.0/FMath::Max(0.0001, Strength);
// 	//
// 	// const auto CalcValue = [Normal, Offset, InvStrength](const FPCGPoint& InPoint)
// 	// {
// 	// 	const FVector Up = InPoint.Transform.GetUnitAxis(EAxis::Z);
// 	// 	return FMath::Pow(FMath::Clamp(Up.Dot(Normal) + Offset, 0.0, 1.0), InvStrength);
// 	// };
// 	//
// 	// switch (DensityMode)
// 	// {
// 	// 	case PCGNormalToDensityMode::Set:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)
// 	// 		{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density = CalcValue(InPoint);
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Minimum:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density = FMath::Min(InPoint.Density, CalcValue(InPoint));
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Maximum:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density = FMath::Max(InPoint.Density, CalcValue(InPoint));
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Add:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density += CalcValue(InPoint);
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Subtract:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density -= CalcValue(InPoint);
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Multiply:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density *= CalcValue(InPoint);
// 	//
// 	// 			return true;
// 	// 		});
// 	//
// 	// 	case PCGNormalToDensityMode::Divide:
// 	// 		return ExecutePointOperation(Context, [CalcValue](const FPCGPoint& InPoint, FPCGPoint& OutPoint)->bool{
// 	// 			OutPoint = InPoint;
// 	//
// 	// 			OutPoint.Density = UKismetMathLibrary::SafeDivide(OutPoint.Density, CalcValue(InPoint));
// 	//
// 	// 			return true;
// 	// 		});
// 	// }
// 	//
// 	// return true;
// }
//
// #undef LOCTEXT_NAMESPACE

// Copyright 2025 J2K2. All Rights Reserved.

// MyPCGDataFromMeshData.cpp
#include "PCG/PCGGetTerrainMeshDataSettings.h"

#include "PCGContext.h"
#include "Data/PCGDynamicMeshData.h"
#include "Data/PCGGetDataFunctionRegistry.h"
#include "Helpers/PCGGeometryHelpers.h"
#include "Helpers/PCGHelpers.h"

#include "Elements/PCGGetDynamicMeshData.h"
#include "Elements/PCGPointOperationElementBase.h"

#include "GeometryScript/SceneUtilityFunctions.h"
#include "DynamicMeshActor.h"
// #include "ConversionUtils/SceneComponentToDynamicMesh.h"
#include "Core/TerrainManager.h"
#include "Core/TerrainSubsystem.h"
#include "Core/Noise/TerrainData.h"
#include "Data/PCGPointData.h"
#include "Materials/MaterialInterface.h"

#include "Mesh/MeshData.h"

UE_DISABLE_OPTIMIZATION

class FMyPCGDataFromMeshDataElement : public FPCGDataFromActorElement
{
protected:
    virtual void ProcessActor(FPCGContext* InContext, const UPCGDataFromActorSettings* Settings, AActor* FoundActor) const override
    {
        // 1. Find mesh data
        static const FName MeshDataPropName("LODMeshCache"); // 실제 Property 이름으로 변경
        FProperty* MeshDataProp = FoundActor->GetClass()->FindPropertyByName(MeshDataPropName);
        if (!MeshDataProp)
            return;

        // 2. get mesh data pointer with property system
        void* MeshDataPtr = MeshDataProp->ContainerPtrToValuePtr<void>(FoundActor);
        FStructProperty* StructProp = CastField<FStructProperty>(MeshDataProp);
        if (!StructProp || StructProp->Struct != FChunkStaticMeshData::StaticStruct())
            return;

        // collect name of materials
        TArray<FName> MaterialNames;
        UTerrainSubsystem* Subsystem = FoundActor->GetWorld()->GetSubsystem<UTerrainSubsystem>();
        if (Subsystem)
        {
            ATerrainManager* Manager = Subsystem->GetTerrainManager();
            if (Manager)
            {
                UNoiseGenerator* NoiseGenerator = Manager->NoiseGenerator;
                TArray<FTerrainData*> TerrainDatas = NoiseGenerator->TerrainDatas;
                for (FTerrainData* Data : TerrainDatas)
                {
                    if (Data)
                    {
                        MaterialNames.Add(Data->RowName);
                    }
                }
            }
        }
        
        // cast to actual data type
        FChunkStaticMeshData* MeshData = static_cast<FChunkStaticMeshData*>(MeshDataPtr);
        FMeshMaterialData* MaxDensityMesh = &MeshData->MaxDensityMesh;

        UPCGPointData* PointData = FPCGContext::NewObject_AnyThread<UPCGPointData>(InContext);

        UPCGMetadata* Metadata = PointData->MutableMetadata();
        FPCGMetadataAttribute<FName>* MaterialAttr = Metadata->FindOrCreateAttribute<FName>(TEXT("MaterialRowName"), FName(NAME_None), /*bAllowsInterpolation=*/false, /*bOverrideParent=*/false);

        // get points
        TArray<FPCGPoint>& Points = PointData->GetMutablePoints();
        Points.Reserve(MaxDensityMesh->Vertices.Num());

        for(int32 i = 0; i < MaxDensityMesh->Vertices.Num(); ++i)
        {
            const FVector& Position = MaxDensityMesh->Vertices[i];
            FVector Normal = MaxDensityMesh->Normals.IsValidIndex(i) ? MaxDensityMesh->Normals[i] : FVector::UpVector;
            FRotator Rotation = FRotationMatrix::MakeFromZ(Normal).Rotator();

            FPCGPoint Point;
            Point.Transform = FTransform(Rotation, Position);

            Point.Seed = PCGHelpers::ComputeSeedFromPosition(Position);
            Point.MetadataEntry = Metadata->AddEntry();
            if(MaxDensityMesh->Materials.IsValidIndex(i))
            {
                int Row = MaxDensityMesh->Materials[i];
                check(MaterialNames.IsValidIndex(Row))
                {
                    FName MaterialName = MaterialNames[Row];
                    MaterialAttr->SetValue(Point.MetadataEntry, MaterialName);
                }
            }
            Points.Add(Point);
        }

        // 4. Output에 저장
        FPCGDataFromActorContext* Context = static_cast<FPCGDataFromActorContext*>(InContext);
        FPCGTaggedData& TaggedData = Context->OutputData.TaggedData.Emplace_GetRef();
        TaggedData.Data = PointData;
    }
};

#define LOCTEXT_NAMESPACE "PCGGetTerrainMeshDataElement"

#if WITH_EDITOR
FName UPCGGetTerrainMeshDataSettings::GetDefaultNodeName() const
{
	return FName(TEXT("GetTerrainMeshData"));
}

FText UPCGGetTerrainMeshDataSettings::GetDefaultNodeTitle() const
{
	return LOCTEXT("NodeTitle", "Get Terrain Mesh Data");
}
#endif // WITH_EDITOR

TArray<FPCGPinProperties> UPCGGetTerrainMeshDataSettings::OutputPinProperties() const
{ 
	TArray<FPCGPinProperties> PinProperties;
	PinProperties.Emplace(PCGPinConstants::DefaultOutputLabel, EPCGDataType::Point);

	return PinProperties;
}

FPCGElementPtr UPCGGetTerrainMeshDataSettings::CreateElement() const
{
    return MakeShared<FMyPCGDataFromMeshDataElement>();
}
