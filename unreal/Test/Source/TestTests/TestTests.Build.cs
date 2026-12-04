// Test module for the Crust Bucket flight model. Editor module "TestTests".

using UnrealBuildTool;

public class TestTests : ModuleRules
{
	public TestTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"Test",
			"AssetRegistry",
			"UnrealEd",
			"EnhancedInput",
			"InputCore",
			"UMG",
			"Slate",
			"SlateCore"
		});
	}
}
