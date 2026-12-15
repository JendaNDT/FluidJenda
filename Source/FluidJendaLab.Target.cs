using UnrealBuildTool;

public class FluidJendaLabTarget : TargetRules
{
    public FluidJendaLabTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("FluidJendaLab");
    }
}
