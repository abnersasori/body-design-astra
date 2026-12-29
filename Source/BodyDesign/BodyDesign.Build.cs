using UnrealBuildTool;
public class BodyDesign : ModuleRules
{
	public BodyDesign(ReadOnlyTargetRules Target) : base(Target) { PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true;
        PrivateDependencyModuleNames.AddRange(new string[]{"OpenCVHelper","OpenCV"});
        OptimizeCode = CodeOptimization.Always; PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Json", "RenderCore", "RHI", "Slate", "SlateCore", "InputCore", "ProceduralMeshComponent", "ApplicationCore", "ImageWrapper", "ImageCore", "AudioMixer" }); }
}
