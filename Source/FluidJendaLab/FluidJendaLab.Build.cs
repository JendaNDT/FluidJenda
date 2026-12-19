using UnrealBuildTool;

public class FluidJendaLab : ModuleRules
{
    public FluidJendaLab(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FluidJendaCore", "FluidJendaRuntime" });
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "ProceduralMeshComponent" });
    }
}
