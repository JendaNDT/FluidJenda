using UnrealBuildTool;

public class FluidJendaCore : ModuleRules
{
    public FluidJendaCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.Add("Core");
    }
}
