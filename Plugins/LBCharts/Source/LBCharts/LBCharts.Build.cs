// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LBCharts : ModuleRules
{
	public LBCharts(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "UMG" });
		PrivateDependencyModuleNames.AddRange(new[] { "Engine", "InputCore", "Slate", "SlateCore" });
	}
}
