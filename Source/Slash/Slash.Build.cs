// Fill out your copyright notice in the Description page of Project Settings.

using System.IO;
using UnrealBuildTool;
using UnrealBuildTool.Rules;

public class Slash : ModuleRules
{
	public Slash(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core",
                                                            "CoreUObject",
                                                            "Engine",
                                                            "InputCore",
                                                            "HairStrandsCore",
                                                            "Niagara",
                                                            "GeometryCollectionEngine",
                                                            "UMG",
                                                            "AIModule",
                                                            "Json",
                                                            "JsonUtilities",
                                                            "NavigationSystem",
                                                            "AudioCapture",
			                                                "AudioMixer",
                                                            "AudioExtensions",
                                                            "Voice",
                                                            "AudioCaptureCore",
                                                            "MoviePlayer",
                                                            "Slate",
                                                            "SlateCore" });

        // --- 3. INTEGRASI VOSK DIMULAI DI SINI ---

        // Kita mundur satu langkah (..) dari folder 'slash' untuk mencari folder 'ThirdParty'
        string VoskPath = Path.Combine(ModuleDirectory, "..", "ThirdParty", "Vosk");

        // Cek apakah folder Vosk benar-benar ada (untuk safety)
        if (Directory.Exists(VoskPath))
        {
            // A. Beritahu compiler di mana file Header (.h) berada
            PublicIncludePaths.Add(Path.Combine(VoskPath, "include"));

            // B. Beritahu Linker di mana file Library (.lib) berada
            PublicAdditionalLibraries.Add(Path.Combine(VoskPath, "lib", "libvosk.lib"));

            // C. Copy file DLL ke folder Binaries saat compile agar game bisa jalan
            // Kita menggunakan $(BinaryOutputDir) agar otomatis masuk ke folder Binaries/Win64
            string VoskDll = Path.Combine(VoskPath, "lib", "libvosk.dll");
            RuntimeDependencies.Add("$(BinaryOutputDir)/libvosk.dll", VoskDll);
        }
        else
        {
            // Jika error ini muncul saat compile, berarti struktur folder ThirdParty Anda masih salah
            System.Console.WriteLine("ERROR: Folder Vosk tidak ditemukan di: " + VoskPath);
        }

        PrivateDependencyModuleNames.AddRange(new string[] { });

        PublicIncludePaths.AddRange(
            new string[] {
                Path.Combine(ModuleDirectory, "../../Content"), // Path ke folder Content
                Path.Combine(ModuleDirectory, "../../Content/VoiceSDK") // Path spesifik ke folder VoiceSDK
            }
        );

        // Uncomment if you are using Slate UI
        // PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        // Uncomment if you are using online features
        // PrivateDependencyModuleNames.Add("OnlineSubsystem");

        // To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
    }
}
