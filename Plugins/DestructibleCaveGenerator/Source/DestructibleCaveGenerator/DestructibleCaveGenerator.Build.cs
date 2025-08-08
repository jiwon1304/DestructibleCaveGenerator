// Copyright 2025 J2K2. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class DestructibleCaveGenerator : ModuleRules
{
	public DestructibleCaveGenerator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;
		PublicIncludePaths.AddRange(
			new string[] {
				Path.Combine(ModuleDirectory, "../ThirdParty")
			}
		);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
		);
			
		
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RHI",
			"RenderCore",
			"Renderer",
			"TraceLog",
			"PhysicsCore",
			"InputCore",
			"PCG",
			"GeometryCore",
			"GeometryFramework",
			"DynamicMesh",
			"ProceduralMeshComponent",
			"Niagara"
		});

		// FastNoiseLite 구현을 위한 매크로 정의
		PublicDefinitions.Add("FNL_IMPL=1");
			
		
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
		});
		
		//Editor 전용 모듈은 에디터 타겟에서만
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new[]
			{
				"ModelingComponents",
				"GeometryScriptingCore",
				"PCGGeometryScriptInterop"
			});
		}
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
		);
	}
}