using System.IO;
using UnrealBuildTool;

namespace UnrealBuildTool.Rules
{
	public class AngelscriptEnhancedInput : ModuleRules
	{
		public AngelscriptEnhancedInput(ReadOnlyTargetRules Target) : base(Target)
		{
			PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

			PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",

				"EnhancedInput",
			});

			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"InputCore",
			});
		}
	}
}
