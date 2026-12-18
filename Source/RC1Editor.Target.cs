using UnrealBuildTool;

public class RC1EditorTarget : TargetRules
{
	public RC1EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("RC1");
		// VS 2026's toolset is not supported by UE 5.6; use the VS 2022 Build Tools compiler.
		WindowsPlatform.Compiler = WindowsCompiler.VisualStudio2022;
		WindowsPlatform.CompilerVersion = "14.44.35207";
	}
}
