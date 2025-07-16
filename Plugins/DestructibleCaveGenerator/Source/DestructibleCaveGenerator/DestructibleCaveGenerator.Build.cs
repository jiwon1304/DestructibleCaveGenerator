// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
using UnrealBuildTool;
using System.IO;

public class DestructibleCaveGenerator : ModuleRules
{
	public DestructibleCaveGenerator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// FastNoiseLite ThirdParty 라이브러리 경로 추가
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
				"PhysicsCore"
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
				"SubPlugin", "Niagara",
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
