using UnrealBuildTool;

public class Darkatos : ModuleRules
{
	public Darkatos(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false; // cada .cpp por si: nomes iguais em arquivos diferentes não se chocam
		PublicIncludePaths.Add(ModuleDirectory);
		CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off; // a pasta Regras segue os nomes curtos do original
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "PhysicsCore", "ProceduralMeshComponent" });
		if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.AddRange(new string[] { "hid.lib", "cfgmgr32.lib" }); // controles que não são de Xbox
		PrivateDependencyModuleNames.AddRange(new string[] { "Chaos", "ChaosCore", "Json", "RenderCore", "RHI", "Slate", "SlateCore", "ApplicationCore", "AudioMixer", "Niagara", "AssetRegistry" });
		if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "AnimationCore", "MeshDescription", "StaticMeshDescription", "SkeletalMeshDescription" }); // DKMusculo põe a musculatura nos modelos
	}
}
