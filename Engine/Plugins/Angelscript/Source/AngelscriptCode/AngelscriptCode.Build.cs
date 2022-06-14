using System.IO;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptCode : ModuleRules
	{
		public AngelscriptCode(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
			bUseUnity = false;

			/* Link to libraries used in core angelscript code */
			PublicDependencyModuleNames.AddRange(new string[]
			{
				"ApplicationCore",
				"Core",
				"CoreUObject",
				"Engine",
				"EngineSettings",
				"DeveloperSettings",
				"Json",
				"JsonUtilities",
				"GameplayTags",
			});

			/* Link to libraries used in bindings */
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"AIModule",
				"NavigationSystem",
				"NetCore",
				"Landscape",
				"Networking",
				"Sockets",
				"InputCore",
				"SlateCore",
				"Slate",
				"UMG",
				"TraceLog",
				"AssetRegistry",
				"Projects"
			});

			if (Target.bBuildEditor)
			{
				PublicDependencyModuleNames.AddRange(new string[] 
				{
					"UnrealEd",
					"EditorSubsystem",
				});
			}

            var PluginPath = "../Plugins/Angelscript";

			/* Link to Angelscript */
			PublicIncludePaths.Add(PluginPath + "/ThirdParty/include");
			PublicIncludePaths.Add(PluginPath + "/ThirdParty/source");

			// Include all angelscript library code inside the Unreal module, instead
			// of relying on the library to be built externally and then linked.
			PublicDefinitions.Add("ANGELSCRIPT_INCLUDE_LIBRARY_IN_UE=1");

			/* Make sure we have a macro for debuggame */
			if (Target.Configuration == UnrealTargetConfiguration.DebugGame)
				PublicDefinitions.Add("UE_BUILD_DEBUGGAME=1");
			else
				PublicDefinitions.Add("UE_BUILD_DEBUGGAME=0");
		}
	}
}
