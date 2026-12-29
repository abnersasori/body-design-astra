using UnrealBuildTool;
public class AnatomyAstraTarget : TargetRules
{
	public AnatomyAstraTarget(TargetInfo Target) : base(Target) { Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest; IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("BodyDesign"); }
}
