using UnrealBuildTool;

public class FluidJendaLabEditorTarget : TargetRules
{
    public FluidJendaLabEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("FluidJendaLab");
    }
}
