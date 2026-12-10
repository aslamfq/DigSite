// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

using UnrealBuildTool;

public class DigSiteEditorTarget : TargetRules
{
	public DigSiteEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("DigSite");
	}
}
