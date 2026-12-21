using UnrealBuildTool;

public class ProjectEstivalEditor : ModuleRules
{
	public ProjectEstivalEditor(ReadOnlyTargetRules target) : base(target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange([
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"GraphEditor",
			"PropertyEditor",
			"AssetDefinition",
			"ProjectEstival"
		]);
	}
}
