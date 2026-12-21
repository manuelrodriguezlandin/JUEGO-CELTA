#!/usr/bin/env python3
"""Checks the Unreal project in game/ without Unreal (ADR 0045).

What the cloud can check before the first build on the PC:
- Lethes.uproject and every .uplugin are valid JSON with the fields of the
  descriptor format (FileVersion 3, Modules with Name/Type/LoadingPhase);
- every module listed has its folder and its <Name>.Build.cs with a class of the
  same name, and every target lists existing modules;
- the external module GalSimCore points at the repository (sim/include/galsim/c_api.h
  six folders up) and at the library paths of the CMake presets "unreal" and "windows";
- the headers with UCLASS/USTRUCT/UENUM include their .generated.h last, and the
  project's own includes exist;
- c_api.h is only included by the plugin, never by the game module;
- the plugins of Lethes.uproject are in game/Plugins or are engine plugins on the list below, and the
  ones the editor scripts need (Python, editor scripting) are enabled;
- the maps of Config/DefaultEngine.ini exist in Content/ or a script of tools/unreal builds them;
- the scripts of tools/unreal compile (Python) and the PowerShell ones are pure ASCII (Windows
  PowerShell 5.1 reads a file without BOM as ANSI);
- the bed table of LethesAmbienceComponent.cpp is BEDS and BED_GAINS of tools/unreal/sonido_primera.py,
  in the order of EGalSimBed (sonido.md 17.3).

Standard library only. Exit code 0 if everything is right; each problem is printed.
"""
from __future__ import annotations

import ast
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME = ROOT / "game"
MODULE_TYPES = {"Runtime", "RuntimeNoCommandlet", "Developer", "Editor", "EditorNoCommandlet", "Program",
                "ServerOnly", "ClientOnly", "UncookedOnly"}
LOADING_PHASES = {"EarliestPossible", "PostConfigInit", "PostSplashScreen", "PreEarlyLoadingScreen",
                  "PreLoadingScreen", "PreDefault", "Default", "PostDefault", "PostEngineInit", "None"}

# Engine plugins the project enables, and why. Adding one here is a decision: say what uses it.
ENGINE_PLUGINS = {
    "PythonScriptPlugin": "editor Python, tools/unreal/*.py",
    "EditorScriptingUtilities": "EditorAssetLibrary and friends, tools/unreal/primera_nivel.py",
    "ProceduralMeshComponent": "get_section_from_static_mesh, checks the side of the relief's faces",
}
REQUIRED_PLUGINS = ("PythonScriptPlugin", "EditorScriptingUtilities")
TOOLS_UNREAL = ROOT / "tools" / "unreal"

problems: list[str] = []


def problem(text: str) -> None:
    problems.append(text)


def load_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        problem(f"{path.relative_to(ROOT)}: no es JSON válido ({error})")
        return {}


def check_modules(descriptor: dict, where: Path, source: Path) -> list[str]:
    names = []
    modules = descriptor.get("Modules")
    if not isinstance(modules, list) or not modules:
        problem(f"{where.relative_to(ROOT)}: falta la lista Modules")
        return names
    for module in modules:
        name = module.get("Name")
        if not isinstance(name, str) or not name:
            problem(f"{where.relative_to(ROOT)}: módulo sin Name")
            continue
        names.append(name)
        if module.get("Type") not in MODULE_TYPES:
            problem(f"{where.relative_to(ROOT)}: {name} con Type desconocido {module.get('Type')!r}")
        if module.get("LoadingPhase", "Default") not in LOADING_PHASES:
            problem(f"{where.relative_to(ROOT)}: {name} con LoadingPhase desconocida")
        build = source / name / f"{name}.Build.cs"
        if not build.is_file():
            problem(f"falta {build.relative_to(ROOT)}")
            continue
        text = build.read_text(encoding="utf-8")
        if not re.search(rf"public\s+class\s+{name}\s*:\s*ModuleRules", text):
            problem(f"{build.relative_to(ROOT)}: la clase no se llama {name}")
    return names


def build_cs_files() -> dict[str, Path]:
    found = {}
    for path in GAME.rglob("*.Build.cs"):
        found[path.name[: -len(".Build.cs")]] = path
    return found


def check_cpp(all_modules: dict[str, Path]) -> None:
    sources = [p for p in GAME.rglob("*") if p.suffix in {".h", ".cpp"}]
    own_headers = {p.name for p in sources if p.suffix == ".h"}
    for path in sources:
        text = path.read_text(encoding="utf-8")
        rel = path.relative_to(ROOT)
        includes = re.findall(r'^\s*#include\s+"([^"]+)"', text, flags=re.M)
        if re.search(r"^\s*(UCLASS|USTRUCT|UENUM)\(", text, flags=re.M):
            generated = f"{path.stem}.generated.h"
            if not includes or includes[-1] != generated:
                problem(f"{rel}: el último #include debe ser \"{generated}\"")
        for include in includes:
            if include.endswith(".generated.h"):
                continue
            if include.startswith("galsim/"):
                if not (ROOT / "sim" / "include" / include).is_file():
                    problem(f"{rel}: incluye {include}, que no existe en sim/include")
                if "Source/Lethes/" in path.as_posix():
                    problem(f"{rel}: el módulo de juego no debe incluir la interfaz C (solo GalSimRuntime)")
            elif include.startswith("GalSim") or include.startswith("Lethes"):
                if Path(include).name not in own_headers:
                    problem(f"{rel}: incluye {include}, que no está en game/")
        if path.suffix == ".cpp":
            own = f"{path.stem}.h"
            if own in own_headers and (not includes or includes[0] != own):
                problem(f"{rel}: el primer #include debe ser su cabecera \"{own}\" (IWYU de Unreal)")
        # Non-ASCII text inside TEXT() literals breaks with some code pages.
        for literal in re.findall(r'TEXT\("((?:[^"\\]|\\.)*)"\)', text):
            if any(ord(c) > 127 for c in literal):
                problem(f"{rel}: TEXT(\"{literal}\") con caracteres no ASCII")


def check_ambience() -> None:
    """The bed table of the sound component is BED_GAINS of sonido_primera.py (sonido.md 17.3)."""
    component = GAME / "Source" / "Lethes" / "LethesAmbienceComponent.cpp"
    script = TOOLS_UNREAL / "sonido_primera.py"
    if not component.is_file() or not script.is_file():
        return
    tree = ast.parse(script.read_text(encoding="utf-8"))
    values = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
            if node.targets[0].id in {"BEDS", "BED_GAINS"}:
                values[node.targets[0].id] = ast.literal_eval(node.value)
    beds, gains = values.get("BEDS"), values.get("BED_GAINS")
    if beds is None or gains is None:
        problem("sonido_primera.py: no encuentro BEDS ni BED_GAINS")
        return
    text = component.read_text(encoding="utf-8")
    names = re.search(r"BedNames\[\d+\]\s*=\s*\{([^}]*)\}", text)
    if names is None or re.findall(r'TEXT\("([^"]+)"\)', names.group(1)) != list(beds):
        problem(f"{component.relative_to(ROOT)}: BedNames no es BEDS de sonido_primera.py ({list(beds)})")
    rows = re.findall(r'\{TEXT\("([a-z_]+)"\),\s*\{([^}]*)\}\}', text)
    table = {state: [float(v.strip().rstrip("f")) for v in cells.split(",")] for state, cells in rows}
    expected = {state: [float(bed_gains.get(bed, 0.0)) for bed in beds] for state, bed_gains in gains.items()}
    order = ["calma", "viento", "orballo", "orballo_viento", "lluvia", "lluvia_viento", "temporal"]
    if [state for state, _ in rows] != order or table != expected:
        problem(f"{component.relative_to(ROOT)}: la tabla de lechos no es BED_GAINS de sonido_primera.py "
                f"en el orden de EGalSimBed ({order})")


def check_maps() -> None:
    """Every /Game/... map of DefaultEngine.ini exists in Content/ or a tools/unreal script makes it."""
    ini = GAME / "Config" / "DefaultEngine.ini"
    if not ini.is_file():
        return
    scripts = " ".join(p.read_text(encoding="utf-8") for p in sorted(TOOLS_UNREAL.glob("*.py")))
    for key, value in re.findall(r"^\s*(EditorStartupMap|GameDefaultMap)\s*=\s*(\S+)", ini.read_text(encoding="utf-8"),
                                 re.MULTILINE):
        package = value.split(".")[0]
        if not package.startswith("/Game/"):
            continue
        umap = GAME / "Content" / (package[len("/Game/"):] + ".umap")
        if not umap.is_file() and f'"{package}"' not in scripts:
            problem(f"DefaultEngine.ini: {key}={value} no existe ni lo crea ningún script de tools/unreal")


def check_tools() -> None:
    for script in sorted(TOOLS_UNREAL.glob("*.py")):
        try:
            compile(script.read_text(encoding="utf-8"), str(script), "exec")
        except SyntaxError as error:
            problem(f"{script.relative_to(ROOT)}: no compila ({error})")
    for script in sorted(TOOLS_UNREAL.glob("*.ps1")):
        data = script.read_bytes()
        if any(b > 127 for b in data):
            problem(f"{script.relative_to(ROOT)}: caracteres no ASCII (PowerShell 5.1 los lee mal)")


def check_terrain() -> None:
    """The bake of tools/unreal/terreno_horneado.py that terreno_nivel.py places (docs/tareas-pc.md 3.15)."""
    bake_dir = GAME / "Fuentes" / "Terreno"
    bake = bake_dir / "terreno.json"
    if not (TOOLS_UNREAL / "terreno_nivel.py").is_file():
        return
    if not bake.is_file():
        problem("falta game/Fuentes/Terreno/terreno.json: python3 tools/unreal/terreno_horneado.py")
        return
    doc = load_json(bake)
    if doc is None:
        return
    for layer in doc.get("capas", []):
        if layer.get("textura") not in ("capas_a", "capas_b") or layer.get("canal") not in tuple("RGBA"):
            problem(f"terreno.json: capa {layer.get('capa')} sin textura o canal válidos")
    for name in ("capas_a.png", "capas_b.png"):
        if not (bake_dir / name).is_file():
            problem(f"falta game/Fuentes/Terreno/{name}")
    shapes = {"arbol", "arbusto", "mata", "helecho", "tocon"}  # STAND_INS of terreno_nivel.py
    for key, group in doc.get("plantas", {}).get("especies", {}).items():
        if group.get("forma") not in shapes:
            problem(f"terreno.json: {key} tiene forma {group.get('forma')} sin sustituto en terreno_nivel.py")
        if len(group.get("instancias", [])) % 5:
            problem(f"terreno.json: las instancias de {key} no van de 5 en 5")


def main() -> int:
    uproject = GAME / "Lethes.uproject"
    if not uproject.is_file():
        print("No hay game/Lethes.uproject")
        return 1
    project = load_json(uproject)
    if project.get("FileVersion") != 3:
        problem("Lethes.uproject: FileVersion debe ser 3")
    if not isinstance(project.get("EngineAssociation"), str):
        problem("Lethes.uproject: falta EngineAssociation")
    game_modules = check_modules(project, uproject, GAME / "Source")

    plugin_modules = []
    plugin_names = set()
    for uplugin in sorted((GAME / "Plugins").glob("*/*.uplugin")):
        plugin = load_json(uplugin)
        plugin_names.add(uplugin.stem)
        if plugin.get("FileVersion") != 3:
            problem(f"{uplugin.relative_to(ROOT)}: FileVersion debe ser 3")
        for field in ("FriendlyName", "VersionName"):
            if not isinstance(plugin.get(field), str):
                problem(f"{uplugin.relative_to(ROOT)}: falta {field}")
        plugin_modules += check_modules(plugin, uplugin, uplugin.parent / "Source")
    enabled = set()
    for entry in project.get("Plugins", []):
        name = entry.get("Name")
        if entry.get("Enabled"):
            enabled.add(name)
        if name not in plugin_names and name not in ENGINE_PLUGINS:
            problem(f"Lethes.uproject: el plugin {name} no está en game/Plugins ni en ENGINE_PLUGINS")
    for name in REQUIRED_PLUGINS:
        if name not in enabled:
            problem(f"Lethes.uproject: falta activar {name} (lo necesitan los scripts de tools/unreal)")
    check_maps()
    check_tools()
    check_terrain()

    modules = build_cs_files()
    for target in (GAME / "Source").glob("*.Target.cs"):
        text = target.read_text(encoding="utf-8")
        name = target.name[: -len(".Target.cs")]
        if not re.search(rf"public\s+class\s+{name}Target\s*:\s*TargetRules", text):
            problem(f"{target.relative_to(ROOT)}: la clase debe llamarse {name}Target")
        for extra in re.findall(r'ExtraModuleNames\.Add\("([^"]+)"\)', text):
            if extra not in game_modules:
                problem(f"{target.relative_to(ROOT)}: {extra} no está en Lethes.uproject")
    for name, build in modules.items():
        text = build.read_text(encoding="utf-8")
        for dependency in re.findall(r'"([A-Za-z0-9]+)"', " ".join(re.findall(r"DependencyModuleNames\.AddRange\(([^;]+)\);", text))):
            if dependency in {"Core", "CoreUObject", "Engine", "InputCore", "Projects", "Json"}:
                continue
            if dependency not in modules:
                problem(f"{build.relative_to(ROOT)}: depende de {dependency}, que no existe en game/")

    core = modules.get("GalSimCore")
    if core is None:
        problem("falta el módulo externo GalSimCore")
    else:
        text = core.read_text(encoding="utf-8")
        if "ModuleType.External" not in text:
            problem("GalSimCore.Build.cs debe ser ModuleType.External")
        ups = len(re.findall(r'"\.\."', re.search(r"RepoRoot = Path\.GetFullPath\(([^;]+)\);", text).group(1)))
        repo = core.parent
        for _ in range(ups):
            repo = repo.parent
        if not (repo / "sim" / "include" / "galsim" / "c_api.h").is_file():
            problem(f"GalSimCore.Build.cs: {ups} niveles arriba no está la raíz del repositorio")
        for preset in ("unreal", "windows"):
            if f'"build", "{preset}", "sim", "Release"' not in text:
                problem(f"GalSimCore.Build.cs: no busca la biblioteca del preset {preset}")
        # El núcleo y el puente del bloque 3 (galsim/c_game.h, ADR 0045, P1034).
        for library in ("galsim_core.lib", "galsim_text.lib"):
            if f'"{library}"' not in text:
                problem(f"GalSimCore.Build.cs: no enlaza {library}")
        presets = load_json(ROOT / "CMakePresets.json")
        names = {p.get("name") for p in presets.get("configurePresets", [])}
        for preset in ("unreal", "windows"):
            if preset not in names:
                problem(f"CMakePresets.json: falta el preset {preset}")

    check_cpp(modules)
    check_ambience()

    if problems:
        for text in problems:
            print("ERROR:", text)
        return 1
    print(f"game/ correcto: módulos de juego {game_modules}, de plugin {plugin_modules}, "
          f"{len(modules)} Build.cs")
    return 0


if __name__ == "__main__":
    sys.exit(main())
