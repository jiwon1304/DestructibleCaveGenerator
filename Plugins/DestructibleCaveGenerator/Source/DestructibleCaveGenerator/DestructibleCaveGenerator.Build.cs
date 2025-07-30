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
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"ProceduralMeshComponent",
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
				"PCGGeometryScriptInterop",
				"ModelingComponents",
				// ... add other public dependencies that you statically link with here ...
			}
		);

		// FastNoiseLite 구현을 위한 매크로 정의
		PublicDefinitions.Add("FNL_IMPL=1");
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore", 
				//"SubPlugin", 
				"Niagara",
				"GeometryScriptingCore",
				// ... add private dependencies that you statically link with here ...
			}
		);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
		);
	}
}