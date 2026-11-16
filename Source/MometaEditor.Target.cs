using UnrealBuildTool;
using System.Collections.Generic;

public class MometaEditorTarget : TargetRules
{
	public MometaEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		// V7 与 UnrealEditor 默认设置对齐，消除共享产物的设置冲突（Launcher 引擎不支持 Unique 环境）
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Mometa");
	}
}
