// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ProjectEstival : ModuleRules
{
	public ProjectEstival(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		
		AddEngineThirdPartyPrivateStaticDependencies(Target, new string[]
		{
			"libcurl",
			"nghttp2",
			"OpenSSL",
			"zlib"
		});

		PublicDependencyModuleNames.AddRange(new string[] {
			//Core default
			"Core",
			"CoreUObject",
			"Engine",
			"HTTP",
			"Json",
			"CommonUI",
			"CommonInput",

			//Other
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"DeveloperSettings"
		});

		// AssetTools depends on UnrealEd, which only exists for Editor targets -
		// pulling it in unconditionally breaks Shipping/Game builds (e.g. the Jenkins BuildCookRun)
		if (Target.Type == TargetType.Editor)
		{
			PublicDependencyModuleNames.Add("AssetTools");

			// DevTools/CameraPresets authoring tool (editor-only code, guarded by WITH_EDITOR): DataTableEditorUtils + ScopedTransaction
			PrivateDependencyModuleNames.Add("UnrealEd");
		}

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"FMODStudio",
			"DeveloperConsole",
			"RHI"
		});

		PublicIncludePaths.AddRange(new string[] {
			"ProjectEstival",
			"ProjectEstival/Variant_Strategy",
			"ProjectEstival/Variant_Strategy/UI",
			"ProjectEstival/Variant_TwinStick",
			"ProjectEstival/Variant_TwinStick/AI",
			"ProjectEstival/Variant_TwinStick/Gameplay",
			"ProjectEstival/Variant_TwinStick/UI"
		});
		
		PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "OnlineSubsystemUtils", "ApplicationCore" });

		// Uncomment if you are using Slate UI
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
