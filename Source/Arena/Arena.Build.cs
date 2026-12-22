using UnrealBuildTool;

public class Arena : ModuleRules
{
    public Arena(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "DeveloperSettings" });
        RuntimeDependencies.Add("$(ProjectDir)/Zombies.csv", StagedFileType.NonUFS);
    }
}
