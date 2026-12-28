using UnrealBuildTool;
using System.Collections.Generic;

public class WorkshopTycoonEditorTarget : TargetRules
{
    public WorkshopTycoonEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V4;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("WorkshopTycoon");
    }
}
