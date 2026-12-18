// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TPSShooting_YH : ModuleRules
{
	public TPSShooting_YH(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"AIModule", 
			"NavigationSystem"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"TPSShooting_YH",
			"TPSShooting_YH/Variant_Platforming",
			"TPSShooting_YH/Variant_Platforming/Animation",
			"TPSShooting_YH/Variant_Combat",
			"TPSShooting_YH/Variant_Combat/AI",
			"TPSShooting_YH/Variant_Combat/Animation",
			"TPSShooting_YH/Variant_Combat/Gameplay",
			"TPSShooting_YH/Variant_Combat/Interfaces",
			"TPSShooting_YH/Variant_Combat/UI",
			"TPSShooting_YH/Variant_SideScrolling",
			"TPSShooting_YH/Variant_SideScrolling/AI",
			"TPSShooting_YH/Variant_SideScrolling/Gameplay",
			"TPSShooting_YH/Variant_SideScrolling/Interfaces",
			"TPSShooting_YH/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
