using UnrealBuildTool;

public class Darkatos : ModuleRules
{
	public Darkatos(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false; // cada .cpp por si: nomes iguais em arquivos diferentes não se chocam
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "JsonUtilities", "RenderCore", "RHI" });
	}
}
