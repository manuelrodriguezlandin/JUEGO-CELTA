// The galsim simulation core as an external ("ThirdParty") module (ADR 0045).
//
// Chosen path: link the static library galsim_core.lib that CMake builds from
// sim/ with the preset "unreal" (or "windows"): Release, x64, dynamic CRT (/MD),
// the same runtime Unreal uses. Unreal only sees the C interface
// (sim/include/galsim/c_api.h and c_frontend.h); no C++ of the core crosses the
// boundary. Build it first, from the repository root, in the Developer
// PowerShell of the same Visual Studio that Unreal uses:
//     cmake --preset unreal
//     cmake --build --preset unreal --target galsim_core
// The other path (a DLL with the same C interface) is described in
// docs/decisiones/0045-unreal-esqueleto-y-enlace-del-nucleo.md.
//
// Also stages the game data (data/*.json, read by the core at runtime) next to
// the executable, in Binaries/Win64/GalSimData. UGalSimSubsystem looks there
// first and then in ../data from the project (the repository checkout).
using System;
using System.IO;
using UnrealBuildTool;

public class GalSimCore : ModuleRules
{
	public GalSimCore(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;

		// game/Plugins/GalSim/Source/ThirdParty/GalSimCore -> repository root.
		string RepoRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "..", "..", ".."));
		string Override = Environment.GetEnvironmentVariable("GALSIM_ROOT");
		if (!string.IsNullOrEmpty(Override))
		{
			RepoRoot = Path.GetFullPath(Override);
		}

		PublicSystemIncludePaths.Add(Path.Combine(RepoRoot, "sim", "include"));

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// The preset "unreal" first, then "windows" (the CI one, VS 2022).
			string[] Candidates =
			{
				Path.Combine(RepoRoot, "build", "unreal", "sim", "Release", "galsim_core.lib"),
				Path.Combine(RepoRoot, "build", "windows", "sim", "Release", "galsim_core.lib"),
			};
			string Library = Candidates[0];
			foreach (string Candidate in Candidates)
			{
				if (File.Exists(Candidate))
				{
					Library = Candidate;
					break;
				}
			}
			if (!File.Exists(Library))
			{
				// Not an exception: generating the project files must still work.
				// The link then fails with LNK1181 naming this path.
				Console.WriteLine("GalSimCore: warning: " + Library + " is missing. Run, from " + RepoRoot +
					": cmake --preset unreal && cmake --build --preset unreal --target galsim_core");
			}
			PublicAdditionalLibraries.Add(Library);
		}

		// Game data, copied next to the binaries at build time and staged with
		// the packaged game (two-argument form: target path, source path).
		// [TO VERIFY on the first build: that UBT copies them into
		// Binaries/Win64/GalSimData; if not, the subsystem still finds ../data.]
		string DataDir = Path.Combine(RepoRoot, "data");
		if (Directory.Exists(DataDir))
		{
			foreach (string DataFile in Directory.GetFiles(DataDir, "*.json", SearchOption.TopDirectoryOnly))
			{
				RuntimeDependencies.Add("$(TargetOutputDir)/GalSimData/" + Path.GetFileName(DataFile), DataFile,
					StagedFileType.NonUFS);
			}
		}
	}
}
