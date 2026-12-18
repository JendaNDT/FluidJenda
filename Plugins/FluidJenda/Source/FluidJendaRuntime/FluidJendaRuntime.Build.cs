using UnrealBuildTool;

public class FluidJendaRuntime : ModuleRules
{
    public FluidJendaRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FluidJendaCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Niagara", "RHI" });
    }
}
