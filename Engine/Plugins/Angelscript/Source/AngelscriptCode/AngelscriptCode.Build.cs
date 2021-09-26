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
				"AssetRegistry"
			});

			if (Target.bBuildEditor)
			{
				PublicDependencyModuleNames.AddRange(new string[] 
				{
					"UnrealEd",
				});
			}

            var PluginPath = "../Plugins/Angelscript";

			/* Link to Angelscript */
			PublicIncludePaths.Add(PluginPath + "/ThirdParty/include");
			PublicIncludePaths.Add(PluginPath + "/ThirdParty/source");


			const bool bIncludeAngelscriptLibraryInUE = true;
			if (bIncludeAngelscriptLibraryInUE)
			{
				// Include all angelscript library code inside the Unreal module, instead
				// of relying on the library to be built externally and then linked.
				PublicDefinitions.Add("ANGELSCRIPT_INCLUDE_LIBRARY_IN_UE=1");
			}
			else
			{
				if (Target.Platform == UnrealTargetPlatform.PS4)
				{
					PublicDefinitions.Add("AS_PS4=1");
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript-ps4.a");
				}
				else if (Target.Platform.ToString() == "PS5")
				{
					PublicDefinitions.Add("AS_PS4=1");
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript-ps5.a");
				}
				else if (Target.Platform.ToString() == "XSX")
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/angelscript-xsx.lib");
				}
				else if (Target.Platform == UnrealTargetPlatform.Linux)
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript.a");
				}
				else if (Target.Platform == UnrealTargetPlatform.Android)
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript_android.a");
				}
				else if (Target.Platform == UnrealTargetPlatform.IOS)
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript_ios.a");
				}
				else if (Target.Platform == UnrealTargetPlatform.Mac)
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/libangelscript_macos.a");
				}
				else
				{
					PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/angelscript64.lib");
					//PublicAdditionalLibraries.Add(PluginPath + "/ThirdParty/lib/angelscript64d.lib");
				}
			}

			/* Make sure we have a macro for debuggame */
			if (Target.Configuration == UnrealTargetConfiguration.DebugGame)
				PublicDefinitions.Add("UE_BUILD_DEBUGGAME=1");
			else
				PublicDefinitions.Add("UE_BUILD_DEBUGGAME=0");
		}
	}
}
