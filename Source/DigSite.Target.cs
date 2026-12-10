// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

using UnrealBuildTool;

public class DigSiteTarget : TargetRules
{
	public DigSiteTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("DigSite");
	}
}
