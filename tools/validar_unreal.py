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
  in the order of EGalSimBed (sonido.md 17.3);
- the hut pieces of LethesHut.cpp (U1) are pieces of game/Fuentes/Cabanas/manifiesto.json for their work
  and tasks of data/construccion.json, and every layer of the manifest has its row;
- the animal kinds of LethesAnimal.cpp (U2) are the meshes of game/Fuentes/Animales/manifiesto.json with
  its skeleton, sizes, number of coats, walking speed and animations (only a note while the manifest is
  not in this branch);
- game/Datos/campos.json: every crop of the food with its season, its pieces of each stage and its colours;
- game/Datos/gestos.json (U2-U3): every activity of data/actividades.json has its gesture, every gesture
  named is defined, "estar", "trabajar" and the twelve of U3a are there, the tasks and slots of the
  overrides exist (P1322: "por_sitio" by site of data/zonas.json or place), the minimum ages carry the
  gesture done below them (P1323), the cases are the four LethesGestures.cpp reads, and the objects are
  pieces of game/Fuentes/Objetos or game/Fuentes/Herramientas (when their manifests are here);
- the hand tools of the first person (U4a, docs/tareas-pc.md 3.31): every piece of
  game/Fuentes/Herramientas/manifiesto.json has its three FBX, no collision and at least one grip with a
  unique socket name, its position and its frame (unit X and Z axes, perpendicular) and the Unreal location
  (Y flipped) and rotator;
- the insides of the huts (U4a-U4, docs/tareas-pc.md 3.32): every piece of
  game/Fuentes/Interiores/manifiesto.json has its three FBX and a state (ambos, dia, noche), the two
  states are described, and every row of the layout points at a piece of Interiores, Objetos or Herramientas, inside
  the hut, with the Unreal location (Y flipped);
- the sites of the huts (LethesSites.cpp) and the footprints of a theft (LethesTracks.cpp) against the manifests
  of game/Fuentes/Solares and Huellas (docs/tareas-pc.md 3.29 and 3.30);
- the fade of the people (P1036, P1319): the fixed name of the material parameter in LethesPerson.cpp is
  the one docs/tareas-pc.md asks Xoan for;
- the provisional clothes (docs/tareas-pc.md 3.37): every garment of game/Fuentes/Ropa/manifiesto.json has its FBX,
  slots with a material, three LOD shares and the joints the fit needs (tools/unreal/ropa_ajuste.py); a tunic and its
  cloak keep the budget per person; the garments and material parameters of LethesPersonClothes.cpp exist;
- the Fab mounting (decision 0095): game/Fuentes/Fab/montaje.json against fichas.json, the bake and the hut slots
  (tools/unreal/fab_montar.py check and self_test), and cabanas.ps1 -Solo Fab chained to terreno.ps1;
- the cast of the 36 MetaHumans (game/Fuentes/Personas/reparto.json) against Iria's rules (metahuman_gente.check);
- our own hair (demo-arte 2.4): every hairstyle, beard and band that a person of the cast wears
  (tools/unreal/pelo_poner.pieces_for) has its three LOD FBX in game/Fuentes/Personas/Pelo, within the budget, and
  the textures; metahuman_gente.py puts them on (pelo_poner.put_on) and cabanas.ps1 -Solo Peinados imports them;
- the interface kit (U2-U3, docs/tareas-pc.md 3.26): every piece of game/Fuentes/Interfaz/manifiesto.json
  has its PNG at the size of the manifest and its SVG source, sane 9-slice margins (in px and as the
  fractions FSlateBrush takes), the import settings without mips, the seven sectors of the wheel with
  their icons, the three lights of the larder each with its own shape, and the speed icons.

Standard library only. Exit code 0 if everything is right; each problem is printed.
"""
from __future__ import annotations

import ast
import json
import re
import struct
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
    "EnhancedInput": "the camera of the gestor, ALethesCameraPawn (on by default since UE 5.1; listed to be sure)",
    "AndroidFileServer": "off: on by default, it writes a security token in DefaultEngine.ini, and the repository is public",
    "GeometryScripting": "the skin weights and the skeletal meshes of the clothes and the hair, tools/unreal/ropa_crear.py and pelo_crear.py (only in the editor)",
}
REQUIRED_PLUGINS = ("PythonScriptPlugin", "EditorScriptingUtilities")
TOOLS_UNREAL = ROOT / "tools" / "unreal"

problems: list[str] = []
notes: list[str] = []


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


CABANAS = GAME / "Fuentes" / "Cabanas" / "manifiesto.json"
HUT_ROW = re.compile(r'\{TEXT\("(\w+)"\), (\d+), TEXT\("(\w+)"\), TEXT\("(\w+)"\), (?:nullptr|TEXT\("(\w+)"\)), '
                     r'(true|false), (true|false), (-?[\d.]+)f\}')


def construction_tasks() -> dict[str, list[str]]:
    """The tasks of each work of data/construccion.json, in order."""
    data = load_json(ROOT / "data" / "construccion.json")
    return {r["id"]: list(r.get("tareas", [])) for r in data.get("registros", []) if r.get("tipo") == "obra"}


def check_huts() -> None:
    """LethesHut.cpp HutPieces against Xoan's manifest and the tasks of the core (U1, ADR 0045)."""
    source = GAME / "Source" / "Lethes" / "LethesHut.cpp"
    if not source.is_file():
        return
    rows = HUT_ROW.findall(source.read_text(encoding="utf-8"))
    if not rows:
        problem("LethesHut.cpp: no se lee la tabla HutPieces (una fila por línea con la forma de siempre)")
        return
    if not CABANAS.is_file():
        problem(f"{CABANAS.relative_to(ROOT)}: no existe (la tabla de las cabañas la necesita)")
        return
    pieces = {p["nombre"]: p for p in load_json(CABANAS).get("piezas", [])}
    tasks = construction_tasks()
    shown = set()
    for work, diameter, mesh, task, until, _advance, _roof, pile in rows:
        shown.add(mesh)
        piece = pieces.get(mesh)
        if piece is None:
            problem(f"LethesHut.cpp: {mesh} no es una pieza de {CABANAS.relative_to(ROOT)}")
            continue
        if work not in tasks:
            problem(f"LethesHut.cpp: {mesh}: la obra {work} no está en data/construccion.json")
            continue
        for name in (task, until):
            if name and name not in tasks[work]:
                problem(f"LethesHut.cpp: {mesh}: la tarea {name} no es de la obra {work} (construccion.json)")
        is_pile = float(pile) != 0.0
        if not is_pile and piece.get("obra") != work:
            problem(f"LethesHut.cpp: {mesh} es de la obra {piece.get('obra')} en el manifiesto, no de {work}")
        if task not in piece.get("tareas", []):
            problem(f"LethesHut.cpp: {mesh} aparece con {task}, que no está en sus «tareas» del manifiesto")
        size = re.search(r"_D(\d+)_", mesh)
        if size and int(diameter) != int(size.group(1)) * 10:
            problem(f"LethesHut.cpp: {mesh} con diámetro {diameter} dm (su nombre dice D{size.group(1)})")
    for name, piece in pieces.items():
        base = piece.get("variante_de")
        if base:
            # the same layer with another seed: LethesHut.cpp loads <base>_V<n> by the work id
            if base not in shown:
                problem(f"LethesHut.cpp: {name} es variante de {base}, que no está en la tabla")
            elif not re.fullmatch(re.escape(base) + r"_V[1-9]", name):
                problem(f"{CABANAS.relative_to(ROOT)}: la variante {name} no se llama {base}_V<n>")
            continue
        if piece.get("capa") and name not in shown:
            problem(f"LethesHut.cpp: falta la capa {name} ({piece.get('capa')}) del manifiesto de las cabañas")
    variants = {}
    for name, piece in pieces.items():
        if piece.get("variante_de"):
            variants[piece["variante_de"]] = variants.get(piece["variante_de"], 0) + 1
    want = re.search(r"constexpr int32 MeshVariants = (\d+);", source.read_text(encoding="utf-8"))
    for base, n in variants.items():
        if want is None or int(want.group(1)) != n + 1:
            problem(f"LethesHut.cpp: MeshVariants debe ser {n + 1} ({base} y sus {n} variantes del manifiesto)")


ANIMALES = GAME / "Fuentes" / "Animales" / "manifiesto.json"
ANIMAL_ROW = re.compile(r'\{(\d), TEXT\("(\w+)"\), TEXT\("(\w+)"\), ([\d.]+)f, ([\d.]+)f, (\d+), ([\d.]+)f, TEXT\("(\w+)"\)\}')
SPECIES_OF_SKELETON = {"Vaca": 0, "Oveja": 1, "Cabra": 2, "Cerdo": 3}  # GALSIM_SPECIES: cattle, sheep, goats, pigs


def check_animals() -> None:
    """LethesAnimal.cpp AnimalKinds against Xoan's manifest of the livestock (U2, docs/tareas-pc.md 3.20)."""
    source = GAME / "Source" / "Lethes" / "LethesAnimal.cpp"
    if not source.is_file():
        return
    rows = ANIMAL_ROW.findall(source.read_text(encoding="utf-8"))
    if not rows:
        problem("LethesAnimal.cpp: no se lee la tabla AnimalKinds (una fila por línea con la forma de siempre)")
        return
    if not ANIMALES.is_file():
        notes.append(f"{ANIMALES.relative_to(ROOT)} no está en esta rama: la tabla de los animales no se comprueba")
        return
    manifest = load_json(ANIMALES)
    pieces = {p["nombre"]: p for p in manifest.get("piezas", [])}
    skeletons = {s["nombre"]: s for s in manifest.get("esqueletos", [])}
    seen = set()
    for species, mesh, skeleton, size_min, size_max, coats, walk, graze in rows:
        seen.add(mesh)
        piece = pieces.get(mesh)
        bone = skeletons.get(skeleton)
        if piece is None or bone is None:
            problem(f"LethesAnimal.cpp: {mesh} ({skeleton}) no está en el manifiesto de los animales")
            continue
        if piece.get("esqueleto") != skeleton:
            problem(f"LethesAnimal.cpp: {mesh} es del esqueleto {piece.get('esqueleto')}, no de {skeleton}")
        if SPECIES_OF_SKELETON.get(skeleton) != int(species):
            problem(f"LethesAnimal.cpp: {mesh} con la especie {species} (el esqueleto {skeleton} es la {SPECIES_OF_SKELETON.get(skeleton)})")
        scale = piece.get("escala_juego", [1.0, 1.0])
        if abs(float(size_min) - scale[0]) > 1e-6 or abs(float(size_max) - scale[1]) > 1e-6:
            problem(f"LethesAnimal.cpp: {mesh} con tamaños {size_min}-{size_max}; el manifiesto dice {scale}")
        if int(coats) != len(bone.get("capas", [])):
            problem(f"LethesAnimal.cpp: {mesh} con {coats} capas; el manifiesto tiene {len(bone.get('capas', []))}")
        animations = {a["nombre"]: a for a in bone.get("animaciones", [])}
        for name in ("Estar", "Andar", graze, "Tumbado"):
            if f"A_{skeleton}_{name}" not in animations:
                problem(f"LethesAnimal.cpp: {mesh} usa A_{skeleton}_{name}, que no está en el manifiesto")
        speed = animations.get(f"A_{skeleton}_Andar", {}).get("velocidad_cm_s")
        if speed is None or abs(float(walk) - float(speed)) > 0.05:
            problem(f"LethesAnimal.cpp: {mesh} anda a {walk} cm/s; A_{skeleton}_Andar dice {speed}")
    for name in pieces:
        if name not in seen:
            problem(f"LethesAnimal.cpp: falta la malla {name} del manifiesto de los animales")


GESTOS = GAME / "Datos" / "gestos.json"
OBJETOS = GAME / "Fuentes" / "Objetos" / "manifiesto.json"
# demo-unreal.md §3, U2 criterion 3: at least these twelve by U3a, besides "estar" and the generic "trabajar".
GESTURES_U3A = ("moler", "acarrear", "cavar", "segar", "cuidar_ganado", "cortar_lena", "amasar_barro", "poner_postes",
                "cuidar_nino", "comer", "sentarse_fuego", "dormir")


HERRAMIENTAS = GAME / "Fuentes" / "Herramientas" / "manifiesto.json"


def check_hand_tools() -> None:
    """The hand tools of the first person (tools/render/herramientas_juego.py) and their grip sockets."""
    if not HERRAMIENTAS.is_file():
        notes.append(f"{HERRAMIENTAS.relative_to(ROOT)} no está en esta rama: las herramientas de mano no se comprueban")
        return
    man = load_json(HERRAMIENTAS)
    where = HERRAMIENTAS.relative_to(ROOT)
    for piece in man.get("piezas", []):
        name = piece.get("nombre", "?")
        if piece.get("colision") is not False:
            problem(f"{where}: {name} debe ir sin colisión («colision»: false)")
        lods = piece.get("lods", [])
        if len(lods) != 3:
            problem(f"{where}: {name} tiene {len(lods)} LOD, no 3")
        for lod in lods:
            if not (HERRAMIENTAS.parent / lod.get("archivo", "")).is_file():
                problem(f"{where}: falta {lod.get('archivo')}")
        grips = piece.get("agarres", [])
        names = [g.get("socket") for g in grips]
        if not grips or len(set(names)) != len(names):
            problem(f"{where}: {name} sin agarres o con sockets repetidos")
        for g in grips:
            x, z = g.get("eje_x", [0, 0, 0]), g.get("eje_z", [0, 0, 0])
            norm = lambda v: sum(c * c for c in v) ** 0.5  # noqa: E731
            if abs(norm(x) - 1) > 0.01 or abs(norm(z) - 1) > 0.01 or abs(sum(a * b for a, b in zip(x, z))) > 0.01:
                problem(f"{where}: {name}, socket {g.get('socket')}: eje_x y eje_z deben ser unitarios y perpendiculares")
            pos, ue = g.get("pos_cm", []), g.get("unreal", {})
            loc = ue.get("ubicacion_cm", [])
            if len(pos) != 3 or len(loc) != 3 or loc != [pos[0], -pos[1], pos[2]] or len(ue.get("rotacion", [])) != 3:
                problem(f"{where}: {name}, socket {g.get('socket')}: «unreal» no casa con pos_cm (Y invertida)")


INTERIORES = GAME / "Fuentes" / "Interiores" / "manifiesto.json"


def good_state(state) -> bool:
    """«ambos» or some of dia, velada, noche joined with + (the light states of the insides)."""
    if state == "ambos":
        return True
    parts = str(state).split("+")
    return bool(parts) and len(set(parts)) == len(parts) and set(parts) <= {"dia", "velada", "noche"}


def check_interiors() -> None:
    """The insides of the huts (tools/render/interiores_juego.py): three FBX per piece, the layout pointing at pieces
    that exist (Interiores or Objetos), inside the hut, and «unreal» matching pos_cm with the Y flipped."""
    if not INTERIORES.is_file():
        notes.append(f"{INTERIORES.relative_to(ROOT)} no está en esta rama: los interiores no se comprueban")
        return
    man = load_json(INTERIORES)
    where = INTERIORES.relative_to(ROOT)
    pieces = {p.get("nombre"): p for p in man.get("piezas", [])}
    for name, piece in pieces.items():
        lods = piece.get("lods", [])
        if len(lods) != 3:
            problem(f"{where}: {name} tiene {len(lods)} LOD, no 3")
        for lod in lods:
            if not (INTERIORES.parent / lod.get("archivo", "")).is_file():
                problem(f"{where}: falta {lod.get('archivo')}")
        if not good_state(piece.get("estado")):
            problem(f"{where}: {name}: «estado» debe ser ambos o dia, velada y noche unidos con +")
    objects = {p["nombre"] for p in load_json(OBJETOS).get("piezas", [])} if OBJETOS.is_file() else set()
    tools = {p["nombre"] for p in load_json(HERRAMIENTAS).get("piezas", [])} if HERRAMIENTAS.is_file() else set()
    states = man.get("estados", {})
    if not {"dia", "noche"} <= set(states) or not set(states) <= {"dia", "velada", "noche"}:
        problem(f"{where}: «estados» debe tener dia y noche (y velada, si acaso)")
    for size, rows in man.get("distribucion", {}).items():
        radius = int(size.lstrip("D")) * 50
        for row in rows:
            name, kind = row.get("pieza"), row.get("set")
            known = {"Interiores": pieces, "Objetos": objects, "Herramientas": tools}.get(kind)
            if known is None or (known and name not in known):
                problem(f"{where}: distribución {size}: {name} no es una pieza de {kind}")
            pos, ue = row.get("pos_cm", []), row.get("unreal", {})
            if len(pos) != 3 or ue.get("ubicacion_cm") != [pos[0], -pos[1], pos[2]]:
                problem(f"{where}: distribución {size}: {name}: «unreal» no casa con pos_cm (Y invertida)")
            elif (pos[0] ** 2 + pos[1] ** 2) ** 0.5 > radius:
                problem(f"{where}: distribución {size}: {name} cae fuera de la cabaña")
            if not good_state(row.get("estado")):
                problem(f"{where}: distribución {size}: {name}: «estado» debe ser ambos o dia, velada y noche con +")


CAMPOS = GAME / "Fuentes" / "Campos" / "manifiesto.json"
CAMPOS_ANO = GAME / "Datos" / "campos.json"


def check_fields() -> None:
    """The year of the fields (docs/tareas-pc.md 3.24): every crop of the food has its season and, in the manifest of
    Campos, its piece of each stage and its colours."""
    if not CAMPOS.is_file():
        return
    where = CAMPOS_ANO.relative_to(ROOT)
    if not CAMPOS_ANO.is_file():
        problem(f"{where}: no existe (el aspecto de los campos a lo largo del año)")
        return
    year, manifest = load_json(CAMPOS_ANO), load_json(CAMPOS)
    names = re.search(r"kCropNames = \{([^}]*)\}", (ROOT / "sim" / "include" / "galsim" / "food.hpp").read_text(encoding="utf-8"))
    crops = re.findall(r'"(\w+)"', names.group(1)) if names else []
    if sorted(crops) != sorted(year.get("cultivos", {})):
        problem(f"{where}: «cultivos» no son los de la comida del núcleo ({crops})")
    if any(season not in ("invierno", "primavera") for season in year.get("cultivos", {}).values()):
        problem(f"{where}: un cultivo es de «invierno» o de «primavera»")
    food = {r.get("id"): r.get("valor") for r in load_json(ROOT / "data" / "comida.json").get("registros", [])}
    person = food.get("superficie_invierno_persona", 0) + food.get("superficie_primavera_persona", 0)
    if abs(year.get("ha_persona", 0) - person) > 0.005:
        problem(f"{where}: ha_persona {year.get('ha_persona')} no es lo que siembra una persona en comida.json ({person:.2f})")
    stages = {(p.get("especie"), p.get("estado")) for p in manifest.get("piezas", []) if p.get("obra") in ("cultivo", "campo_suelo")}
    want = {(None, "cavada"), (None, "sembrada")} | {(c, s) for c in crops for s in ("brote", "crecido", "maduro", "segado", "rastrojo")}
    for species, stage in sorted(want - stages, key=str):
        problem(f"{CAMPOS.relative_to(ROOT)}: falta la pieza de {species or 'la tierra'} en {stage}")
    colours = manifest.get("maestro_cultivo", {}).get("colores_cultivo", {})
    for crop in crops:
        if f"cultivo_{crop}" not in colours:
            problem(f"{CAMPOS.relative_to(ROOT)}: sin los colores de {crop}")


def check_gestures() -> None:
    """The activity -> gesture table of the game layer (U2-U3)."""
    if not GESTOS.is_file():
        problem(f"{GESTOS.relative_to(ROOT)}: no existe (la tabla actividad → gesto)")
        return
    table = load_json(GESTOS)
    where = GESTOS.relative_to(ROOT)
    if table.get("esquema") != "gestos" or not table.get("certeza") or not table.get("fuentes"):
        problem(f"{where}: faltan esquema «gestos», certeza o fuentes")
    gestures = [g.get("id") for g in table.get("gestos", [])]
    if len(set(gestures)) != len(gestures):
        problem(f"{where}: gestos repetidos")
    defined = set(gestures)
    for needed in ("estar", "trabajar") + GESTURES_U3A:
        if needed not in defined:
            problem(f"{where}: falta el gesto {needed}")
    agenda = load_json(ROOT / "data" / "actividades.json").get("registros", [])
    activities = [r["id"] for r in agenda if r.get("tipo") == "actividad"]
    slots = {r["id"] for r in agenda if r.get("tipo") == "franja"}
    # FLethesGestures::SlotIds: the slot of the clock by its code.
    by_code = {r.get("codigo"): r["id"] for r in agenda if r.get("tipo") == "franja"}
    if by_code != {0: "manana", 1: "tarde", 2: "velada"}:
        problem(f"data/actividades.json: las franjas ya no son manana, tarde y velada (LethesGestures.cpp, SlotIds)")
    tasks = {r["id"] for r in load_json(ROOT / "data" / "construccion.json").get("registros", []) if r.get("tipo") == "tarea"}
    listed = [a.get("actividad") for a in table.get("actividades", [])]
    for activity in activities:
        if listed.count(activity) != 1:
            problem(f"{where}: la actividad {activity} de data/actividades.json aparece {listed.count(activity)} veces")
    for activity in listed:
        if activity not in activities:
            problem(f"{where}: {activity} no es una actividad de data/actividades.json")
    pieces = None
    if OBJETOS.is_file():
        pieces = {p["nombre"] for p in load_json(OBJETOS).get("piezas", [])}
        if HERRAMIENTAS.is_file():
            pieces |= {p["nombre"] for p in load_json(HERRAMIENTAS).get("piezas", [])}
    else:
        notes.append(f"{OBJETOS.relative_to(ROOT)} no está en esta rama: los objetos de los gestos no se comprueban")
    for gesture in table.get("gestos", []):
        for thing in [gesture.get("objeto")] + list(gesture.get("variantes_objeto", {}).values()):
            if thing and pieces is not None and thing not in pieces:
                problem(f"{where}: el gesto {gesture.get('id')} lleva {thing}, que no es una pieza de los objetos")
    # P1322: «por_sitio» by site of data/zonas.json or place of data/actividades.json (FLethesGestures::GestureOf).
    sites = {r["id"] for r in load_json(ROOT / "data" / "zonas.json").get("registros", []) if r.get("tipo") == "sitio"}
    places = {r["id"] for r in agenda if r.get("tipo") == "lugar"}
    # P1323: a minimum age by gesture, and what is done below it (Iria, 22-12-2026).
    for gesture in table.get("gestos", []):
        has_age, has_younger = "edad_minima" in gesture, "menor" in gesture
        if has_age != has_younger:
            problem(f"{where}: el gesto {gesture.get('id')} lleva edad_minima sin menor o al revés")
        if has_age and has_younger:
            age = gesture["edad_minima"]
            if not isinstance(age, int) or isinstance(age, bool) or not 1 <= age <= 18:
                problem(f"{where}: el gesto {gesture.get('id')}: edad_minima {age!r} no es un entero de 1 a 18")
            if gesture["menor"] not in defined or gesture["menor"] == gesture.get("id"):
                problem(f"{where}: el gesto {gesture.get('id')}: menor {gesture['menor']!r} no es otro gesto de «gestos»")
            elif "edad_minima" in next(g for g in table["gestos"] if g.get("id") == gesture["menor"]):
                problem(f"{where}: el gesto {gesture.get('id')}: su menor {gesture['menor']} también tiene edad mínima")
    for row in table.get("actividades", []):
        if "camino" in row and not any(g.get("id") == row["camino"] and g.get("cm_por_segundo", 0) > 0 for g in table["gestos"]):
            problem(f"{where}: {row.get('actividad')}: camino {row['camino']!r} no es un gesto con cm_por_segundo")
        names = [row.get("gesto")] + list(row.get("por_tarea", {}).values()) + list(row.get("por_franja", {}).values())
        names += list(row.get("por_sitio", {}).values())
        for key in row.get("por_sitio", {}):
            if key not in sites and key not in places:
                problem(f"{where}: {row.get('actividad')}: {key} no es un sitio de data/zonas.json ni un lugar de data/actividades.json")
        thing = row.get("objeto")
        if thing and pieces is not None and thing not in pieces:
            problem(f"{where}: {row.get('actividad')} lleva {thing}, que no es una pieza de los objetos")
        for name in names:
            if name not in defined:
                problem(f"{where}: {row.get('actividad')} usa el gesto {name}, que no está en «gestos»")
        for task in row.get("por_tarea", {}):
            if task not in tasks:
                problem(f"{where}: {row.get('actividad')}: {task} no es una tarea de data/construccion.json")
        for slot in row.get("por_franja", {}):
            if slot not in slots:
                problem(f"{where}: {row.get('actividad')}: {slot} no es una franja de data/actividades.json")
    # The cases FLethesGestures reads (LethesGestures.cpp), each once and with its fields.
    known = {"en_cama": (), "noche": ("excepto",), "cuidar_sin_criatura": ("actividad",),
             "comer": ("franja", "lugar", "parte_inicial")}
    cases = [case.get("caso") for case in table.get("casos", [])]
    for name in known:
        if cases.count(name) != 1:
            problem(f"{where}: el caso {name} aparece {cases.count(name)} veces (LethesGestures.cpp lo lee)")
    for case in table.get("casos", []):
        name = case.get("caso")
        if case.get("gesto") not in defined:
            problem(f"{where}: el caso {name} usa el gesto {case.get('gesto')}, que no está en «gestos»")
        if name not in known:
            problem(f"{where}: el caso {name} no lo lee LethesGestures.cpp")
            continue
        for field in known[name]:
            if field not in case:
                problem(f"{where}: al caso {name} le falta {field}")
        for activity in case.get("excepto", []) + ([case["actividad"]] if "actividad" in case else []):
            if activity not in activities:
                problem(f"{where}: el caso {name}: {activity} no es una actividad de data/actividades.json")
        if "franja" in case and case["franja"] not in slots:
            problem(f"{where}: el caso {name}: {case['franja']} no es una franja de data/actividades.json")
        if "lugar" in case and case["lugar"] not in places:
            problem(f"{where}: el caso {name}: {case['lugar']} no es un lugar de data/actividades.json")
        share = case.get("parte_inicial", 0.5)
        if not isinstance(share, (int, float)) or isinstance(share, bool) or not 0 < share < 1:
            problem(f"{where}: el caso {name}: parte_inicial {share!r} no está entre 0 y 1")


SOLARES = GAME / "Fuentes" / "Solares" / "manifiesto.json"
HUELLAS = GAME / "Fuentes" / "Huellas" / "manifiesto.json"
SITE_ROW = re.compile(r'\{TEXT\("(SM_Solar_Remate_\w+)"\), 0x([0-9a-f]{6})\},')
PRINT_ROW = re.compile(r'\{TEXT\("(\w+)"\), ([\d.]+), [\d.]+, [\d.]+\},')


def check_sites_and_tracks() -> None:
    """The looks of LethesSites.cpp are «estados_solar» of Solares (docs/tareas-pc.md 3.30) and the prints of
    LethesTracks.cpp, the pieces of Huellas with their «calca_cm» (3.29)."""
    code = GAME / "Source" / "Lethes" / "LethesSites.cpp"
    if SOLARES.is_file() and code.is_file():
        states = load_json(SOLARES).get("estados_solar", {})
        want = [(states[s]["remate"], states[s]["color_cordel"].lstrip("#")) for s in ("bueno", "sirve", "malo")]
        if SITE_ROW.findall(code.read_text(encoding="utf-8")) != want:
            problem(f"LethesSites.cpp: la tabla Looks no es «estados_solar» del manifiesto de los solares ({want})")
    code = GAME / "Source" / "Lethes" / "LethesTracks.cpp"
    if HUELLAS.is_file() and code.is_file():
        want = [(p["nombre"], p["calca_cm"][0]) for p in load_json(HUELLAS).get("piezas", [])]
        if [(n, float(c)) for n, c in PRINT_ROW.findall(code.read_text(encoding="utf-8"))] != want:
            problem(f"LethesTracks.cpp: la tabla Kinds no son las piezas del manifiesto de las huellas ({want})")


FADE = re.compile(r'const FName ALethesPerson::FadeParameter\(TEXT\("(\w+)"\)\);')


def check_fade() -> None:
    """The material parameter of the people's fade has one fixed name, written in the PC tasks for Xoan."""
    source = (GAME / "Source" / "Lethes" / "LethesPerson.cpp").read_text(encoding="utf-8")
    found = FADE.search(source)
    if found is None:
        problem("LethesPerson.cpp: no define FadeParameter con un nombre fijo (P1036)")
        return
    tasks = (ROOT / "docs" / "tareas-pc.md").read_text(encoding="utf-8")
    if f"`{found.group(1)}`" not in tasks:
        problem(f"docs/tareas-pc.md: no pide a Xoán el parámetro `{found.group(1)}` del fundido de la gente (P1036)")


ROPA = GAME / "Fuentes" / "Ropa" / "manifiesto.json"
CLOTHES_CPP = GAME / "Source" / "Lethes" / "LethesPersonClothes.cpp"


def check_clothes() -> None:
    """The provisional clothes (tools/render/ropa_maniqui.py -> tools/unreal/ropa_crear.py -> LethesPersonClothes.cpp)."""
    if not ROPA.is_file():
        notes.append(f"{ROPA.relative_to(ROOT)} no está en esta rama: la ropa provisional no se comprueba")
        return
    man = load_json(ROPA)
    where = ROPA.relative_to(ROOT)
    sys.path.insert(0, str(TOOLS_UNREAL))
    import ropa_ajuste  # noqa: PLC0415 - plain Python, shared with the editor
    for key, body in man.get("cuerpos", {}).items():
        lost = [j for j in ropa_ajuste.JOINTS if len(body.get("articulaciones", {}).get(j, [])) != 3]
        if lost or not body.get("mallas"):
            problem(f"{where}: el cuerpo {key} no tiene mallas o le faltan articulaciones {lost}")
    if len(man.get("lod", {}).get("porcentaje", [])) != 3 or man.get("lod", {}).get("nanite") is not False:
        problem(f"{where}: «lod» debe dar tres porcentajes y «nanite»: false (0090)")
    pieces = {}
    for piece in man.get("piezas", []):
        name = piece.get("nombre", "?")
        pieces[name] = piece
        if not (ROPA.parent / piece.get("fbx", "")).is_file():
            problem(f"{where}: falta {piece.get('fbx')}")
        if piece.get("asset") != f"SKM_Ropa_{name}":
            problem(f"{where}: {name} debe dar el asset SKM_Ropa_{name} (LethesPersonClothes.cpp lo carga así)")
        if piece.get("cuerpo") not in man.get("cuerpos", {}):
            problem(f"{where}: {name} va sobre un cuerpo que no está en «cuerpos»")
        for slot in piece.get("slots", []):
            if slot not in man.get("materiales", {}):
                problem(f"{where}: {name}, la ranura {slot} no tiene material en «materiales»")
        tris = piece.get("triangulos", [])
        if len(tris) != 3 or not tris[0] > tris[1] > tris[2] > 0:
            problem(f"{where}: {name} debe dar los triángulos de sus tres LOD, de más a menos")
    budget = man.get("presupuesto", {}).get("por_persona_lod0", 0)
    for under, over in (("Tunica_H", "Sayo_H"), ("Vestido_M", "Manto_M")):
        if under in pieces and over in pieces:
            total = pieces[under]["triangulos"][0] + pieces[over]["triangulos"][0]
            if total > budget:
                problem(f"{where}: {under} + {over} son {total} triángulos, más que el tope por persona {budget}")
    source = CLOTHES_CPP.read_text(encoding="utf-8") if CLOTHES_CPP.is_file() else ""
    for name in re.findall(r'const TCHAR\* const \w+ = TEXT\("(\w+)"\);', source):
        if name not in pieces:
            problem(f"LethesPersonClothes.cpp: la prenda {name} no está en {where}")
    creator = (TOOLS_UNREAL / "ropa_crear.py").read_text(encoding="utf-8")
    wear = source.split("bool ALethesPerson::PutOnClothes")[0]   # the garments' material; Dress paints the body
    for parameter in set(re.findall(r'Set(?:Scalar|Vector)ParameterValue\(TEXT\("(\w+)"\)', wear)):
        if f'"{parameter}"' not in creator:
            problem(f"LethesPersonClothes.cpp: el parámetro {parameter} no está en M_Lethes_Ropa (ropa_crear.py)")


def check_maps() -> None:
    """Every /Game/... map of DefaultEngine.ini exists in Content/ or a tools/unreal script makes it."""
    ini = GAME / "Config" / "DefaultEngine.ini"
    if not ini.is_file():
        return
    if "SecurityToken" in ini.read_text(encoding="utf-8"):
        problem("DefaultEngine.ini: lleva lo que añade el editor (AndroidFileServer, con una clave): apártalo con "
                "git stash o git checkout antes de subir; el repositorio es público")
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
    for key, group in doc.get("rocas", {}).get("grupos", {}).items():
        if group.get("forma") != "roca" or len(group.get("instancias", [])) % 5:
            problem(f"terreno.json: el grupo de rocas {key} debe tener forma roca e instancias de 5 en 5")
    cull_doc = load_json(bake_dir / "corte_plantas.json") if (bake_dir / "corte_plantas.json").is_file() else None
    if cull_doc is None:
        problem("falta o no se lee game/Fuentes/Terreno/corte_plantas.json")
    else:
        cull = cull_doc.get("corte_m", {})
        if set(cull) != shapes | {"roca"}:
            problem(f"corte_plantas.json: las formas deben ser {sorted(shapes | {'roca'})}")
        for shape, metres in cull.items():
            if not isinstance(metres, int) or isinstance(metres, bool) or not 0 <= metres <= 5000:
                problem(f"corte_plantas.json: {shape} debe ser un entero de 0 a 5000 m")
    seasons = bake_dir / "estaciones_arboles.json"
    for key, tree in (load_json(seasons).get("especies", {}) if seasons.is_file() else {"": {}}).items():
        days = tree.get("dias", [])
        if len(days) != 4 or days != sorted(days) or not all(1 <= d <= 365 for d in days) or not 0 <= tree.get("queda", -1) <= 1 or len(tree.get("seca", [])) != 3:
            problem(f"estaciones_arboles.json: {key or 'falta o no se lee'}: cuatro días del año en orden, «queda» de 0 a 1 y el color «seca»")
        flower = tree.get("flor")
        if flower is not None and not (1 <= flower.get("dia", 0) <= 365 and 0 < flower.get("media", 0) <= 182 and 0 < flower.get("parte", 0) <= 1 and len(flower.get("color", [])) == 3):
            problem(f"estaciones_arboles.json: {key}: la flor lleva «dia», «media», «parte» (0 a 1) y «color»")
    colours = bake_dir / "colores_juego.json"
    shades = load_json(colours).get("capas", {}) if colours.is_file() else {}
    if set(shades) != {layer.get("capa") for layer in doc.get("capas", [])}:
        problem("colores_juego.json: debe tener dos tonos para cada capa de terreno.json")
    for layer, pair in shades.items():
        if len(pair) != 2 or any(len(tone) != 3 or not all(isinstance(c, int) and 0 <= c <= 255 for c in tone) for tone in pair):
            problem(f"colores_juego.json: {layer} son dos tonos sRGB de 0 a 255")
    for layer, keys in (load_json(colours).get("estaciones", {}) if colours.is_file() else {}).items():
        days = [key[0] for key in keys]
        tones = [tone for key in keys for tone in key[1:]]
        if layer not in shades or len(keys) < 2 or days != sorted(set(days)) or not all(1 <= day <= 365 for day in days) or \
                len(tones) != 2 * len(keys) or any(len(tone) != 3 or not all(isinstance(c, int) and 0 <= c <= 255 for c in tone) for tone in tones):
            problem(f"colores_juego.json: estaciones de {layer}: dos o más [día, tono, tono], con los días del año en orden")


FAB = GAME / "Fuentes" / "Fab"


def check_fab() -> None:
    """game/Fuentes/Fab/montaje.json against fichas.json, the bake and the hut slots (tools/unreal/fab_montar.py, the
    same check as its --comprobar): every number exists and every layer, species, slot and rock group is covered."""
    if not (FAB / "montaje.json").is_file():
        notes.append("game/Fuentes/Fab/montaje.json no está en esta rama: el montaje de Fab no se comprueba")
        return
    sys.path.insert(0, str(TOOLS_UNREAL))
    import fab_montar  # noqa: PLC0415 - plain Python, shared with the editor
    montaje, fichas = load_json(FAB / "montaje.json"), load_json(FAB / "fichas.json").get("fichas", [])
    bake = load_json(GAME / "Fuentes" / "Terreno" / "terreno.json")
    huts = load_json(GAME / "Fuentes" / "Cabanas" / "manifiesto.json").get("slots", {})
    insides = load_json(GAME / "Fuentes" / "Interiores" / "manifiesto.json").get("slots", {})
    for text in fab_montar.check(montaje, fichas, bake, list(huts), list(insides)):
        problem("game/Fuentes/Fab/montaje.json: " + text)
    for text in fab_montar.self_test():
        problem("tools/unreal/fab_montar.py, parte pura: " + text)
    ps1 = (TOOLS_UNREAL / "cabanas.ps1").read_text(encoding="utf-8")
    if '"Fab"' not in (TOOLS_UNREAL / "cabanas_importar.py").read_text(encoding="utf-8") or "terreno.ps1" not in ps1:
        problem("cabanas.ps1 -Solo Fab: cabanas_importar.py debe conocer «Fab» y cabanas.ps1 lanzar terreno.ps1 después")


def check_people() -> None:
    """game/Fuentes/Personas/reparto.json (the 36 MetaHumans, demo-arte 2.7) against Iria's rules (metahuman_gente.check)."""
    reparto = GAME / "Fuentes" / "Personas" / "reparto.json"
    if not reparto.is_file():
        notes.append("game/Fuentes/Personas/reparto.json no está en esta rama: el reparto de MetaHuman no se comprueba")
        return
    sys.path.insert(0, str(TOOLS_UNREAL))
    import metahuman_gente  # noqa: PLC0415 - plain Python, shared with the editor
    for text in metahuman_gente.check(load_json(reparto)):
        problem("game/Fuentes/Personas/reparto.json: " + text)


def check_hair() -> None:
    """Our own hairstyles, beards and bands (tools/render/pelo_juego.py -> tools/unreal/pelo_poner.py)."""
    reparto = GAME / "Fuentes" / "Personas" / "reparto.json"
    manifest = GAME / "Fuentes" / "Personas" / "Pelo" / "manifiesto.json"
    if not reparto.is_file():
        return
    if not manifest.is_file():
        problem(f"falta {manifest.relative_to(ROOT)}: los peinados propios del reparto (tools/render/pelo_juego.py)")
        return
    sys.path.insert(0, str(TOOLS_UNREAL))
    import pelo_poner  # noqa: PLC0415 - plain Python, shared with the editor
    for text in pelo_poner.check(load_json(reparto), load_json(manifest)):
        problem(f"{manifest.relative_to(ROOT)}: {text}")
    if "pelo_poner.put_on(" not in (TOOLS_UNREAL / "metahuman_gente.py").read_text(encoding="utf-8"):
        problem("tools/unreal/metahuman_gente.py: debe poner el pelo propio tras quitar el de serie (pelo_poner.put_on)")
    if '"Peinados"' not in (TOOLS_UNREAL / "cabanas_importar.py").read_text(encoding="utf-8"):
        problem("tools/unreal/cabanas_importar.py: falta -Solo Peinados (pelo_poner.make)")


INTERFAZ = GAME / "Fuentes" / "Interfaz" / "manifiesto.json"


def png_size(path: Path):
    with open(path, "rb") as handle:
        head = handle.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    return struct.unpack(">II", head[16:24])


def check_ui_kit() -> None:
    """The interface kit of tools/render/interfaz_kit.py (U2-U3, docs/tareas-pc.md 3.26)."""
    if not INTERFAZ.is_file():
        return
    doc = load_json(INTERFAZ)
    if doc is None:
        return
    where = INTERFAZ.parent
    imp = doc.get("importar", {})
    if imp.get("MipGenSettings") != "NoMipmaps" or not str(imp.get("CompressionSettings", "")).startswith("UserInterface2D"):
        problem("Interfaz/manifiesto.json: las texturas de interfaz van sin mips y con compresión UserInterface2D")
    scale = doc.get("escala_png")
    pieces = {}
    for piece in doc.get("piezas", []):
        name = piece.get("nombre", "?")
        pieces[name] = piece
        size = piece.get("tamano", [0, 0])
        if piece.get("png") != [v * scale for v in size]:
            problem(f"Interfaz: {name} no está a {scale}× ({piece.get('png')} para {size})")
        for key in ("archivo", "archivo_1x"):
            if key not in piece:
                continue
            path = where / piece[key]
            if not path.is_file():
                problem(f"Interfaz: falta {piece[key]}")
                continue
            want = tuple(piece["png"]) if key == "archivo" else tuple(size)
            if png_size(path) != want:
                problem(f"Interfaz: {piece[key]} mide {png_size(path)} y el manifiesto dice {want}")
        if not (where / piece.get("svg", "")).is_file():
            problem(f"Interfaz: {name} sin su fuente SVG ({piece.get('svg')})")
        draw = piece.get("dibujo")
        if draw not in ("caja", "borde", "imagen", "mosaico", "cursor"):
            problem(f"Interfaz: {name} con «dibujo» desconocido: {draw}")
        if draw in ("caja", "borde"):
            m = piece.get("margen")
            if not m:
                problem(f"Interfaz: {name} es de 9 cortes y no tiene «margen»")
                continue
            w, h = size
            if min(m.values()) < 0 or m["izq"] + m["der"] >= w or m["arr"] + m["aba"] > h:
                problem(f"Interfaz: {name} tiene márgenes imposibles {m} para {size}")
            uv = [m["izq"] / w, m["arr"] / h, m["der"] / w, m["aba"] / h]
            if any(abs(a - b) > 1e-3 for a, b in zip(uv, piece.get("margen_uv", []))) or len(piece.get("margen_uv", [])) != 4:
                problem(f"Interfaz: {name}: «margen_uv» no casa con «margen»")
        if draw == "cursor" and "punto_caliente" not in piece:
            problem(f"Interfaz: {name} sin punto caliente")
    sectors = doc.get("rueda", {}).get("sectores", [])
    if len(sectors) != 7:
        problem(f"Interfaz: la rueda tiene {len(sectors)} sectores y deben ser 7 (P194, P351)")
    for k, sector in enumerate(sectors):
        if abs(sector.get("angulo", -1) - 360 * k / 7) > 1e-3:
            problem(f"Interfaz: el sector {k} de la rueda no está a {360 * k / 7:.2f}°")
        if sector.get("icono") not in pieces:
            problem(f"Interfaz: falta el icono {sector.get('icono')} de la rueda")
    for state in ("normal", "encima", "pulsado", "apagado"):
        if f"rueda_sector_{state}" not in pieces:
            problem(f"Interfaz: falta rueda_sector_{state}")
    for size in (16, 28):
        shapes = {}
        for color in ("verde", "ambar", "rojo"):
            light = pieces.get(f"semaforo_{color}_{size}")
            if light is None:
                problem(f"Interfaz: falta semaforo_{color}_{size}")
            else:
                shapes[color] = light.get("forma")
        if len(set(shapes.values())) != len(shapes):
            problem(f"Interfaz: el semáforo de {size} repite forma ({shapes}); cada color necesita la suya")
    for icon in ("ic_pausa", "ic_v1", "ic_v2", "ic_v3", "ic_v4"):
        if icon not in pieces:
            problem(f"Interfaz: falta el icono {icon} de las velocidades")
    for state in ("vacia", "a_medias", "hecha", "hoy"):
        box = pieces.get(f"casilla_{state}")
        if box is None:
            problem(f"Interfaz: falta casilla_{state} (las tareas de la obra en la ficha)")
        elif box.get("estado") != state or box.get("dibujo") != "imagen" or not box.get("regla"):
            problem(f"Interfaz: casilla_{state} sin su «estado», «regla» o como imagen")
    check_portraits()


RETRATOS = GAME / "Fuentes" / "Retratos" / "manifiesto.json"


def check_portraits() -> None:
    """The provisional portraits of the cards (tools/render/retratos_ficha.py): every band of age, from 0 with no
    gap, with portraits of both sexes; each PNG at its size; the caption says they are a reconstruction."""
    if not RETRATOS.is_file():
        return
    doc = load_json(RETRATOS)
    if doc is None:
        return
    if "[RECONSTRUCCIÓN]" not in doc.get("pie", "") or not doc.get("eleccion"):
        problem("Retratos/manifiesto.json: falta el pie con [RECONSTRUCCIÓN] o la regla de «eleccion»")
    size = tuple(doc.get("png", [0, 0]))
    bands = doc.get("bandas", [])
    expect = 0
    for band in bands:
        if band.get("edad_min") != expect:
            problem(f"Retratos: la banda {band.get('banda')} no empieza en {expect} (bandas sin hueco desde 0)")
        expect = band.get("edad_max", 0) + 1
        for sex in ("F", "M"):
            got = [r for r in doc.get("retratos", []) if r.get("banda") == band.get("banda") and r.get("sexo") == sex]
            if len(got) != band.get("cuantos"):
                problem(f"Retratos: {band.get('banda')} {sex} tiene {len(got)} retratos y «cuantos» dice {band.get('cuantos')}")
    for face in doc.get("retratos", []):
        path = RETRATOS.parent / face.get("archivo", "")
        if not path.is_file():
            problem(f"Retratos: falta {face.get('archivo')}")
        elif png_size(path) != size:
            problem(f"Retratos: {face.get('archivo')} mide {png_size(path)} y el manifiesto dice {size}")


UI_PIECE_ROW = re.compile(r'\{TEXT\("(\w+)"\), (\d+), (\d+), EDraw::(\w+), (\d+), (\d+), (\d+), (\d+)\},')
UI_COLOR_ROW = re.compile(r'\{TEXT\("(\w+)"\), 0x([0-9a-f]{6})\},')
UI_FAMILY_ROW = re.compile(r'\{TEXT\("(boton_\w+)"\), 0x([0-9a-f]{6}), 0x([0-9a-f]{6}), (\d+), (-?\d+), (-?\d+)\},')
UI_PIECE_PREFIXES = ("ic_", "ob_", "semaforo_", "aviso_", "panel_", "cristal_", "rueda_", "ficha_", "medidor_", "barra_",
                     "sogueado_", "pestana_", "mascara_", "granulado_", "papel_", "marco_", "sombra_", "sello_",
                     "casilla_", "tarjeta_", "cola_", "toca_", "resalta_", "porque_")
UI_SOURCES = ("LethesUi.cpp", "LethesHudWidget.cpp", "LethesLifeWidget.cpp", "LethesHud.cpp",
              "LethesSitesWidget.cpp", "LethesZonesWidget.cpp", "LethesCardWidget.cpp")
UI_LABELS = GAME / "Datos" / "interfaz.json"
UI_WHEEL_ACTIONS = {"seguir", "hablar", "otra", "subir", "llevas", "dormir", "ir"}


def check_ui_code() -> None:
    """The interface in C++ (U2-U3, ADR 0045 «La interfaz del gestor») against Xoan's kit and game/Datos/interfaz.json:
    the tables of LethesUi.cpp (pieces with their size, drawing and 9-slice margins; palette; button families; fonts),
    every piece the widgets name, the labels they ask for, the wheel and the bottom buttons."""
    folder = GAME / "Source" / "Lethes"
    ui = folder / "LethesUi.cpp"
    if not ui.is_file() or not INTERFAZ.is_file():
        return
    doc = load_json(INTERFAZ)
    if doc is None:
        return
    pieces = {p["nombre"]: p for p in doc.get("piezas", []) if p.get("dibujo") != "cursor"}
    text = ui.read_text(encoding="utf-8")
    table = {}
    for name, w, h, draw, left, top, right, bottom in UI_PIECE_ROW.findall(text):
        table[name] = (int(w), int(h), draw, [int(left), int(top), int(right), int(bottom)])
    want_draw = {"imagen": "Image", "caja": "Box", "borde": "Border"}
    pending = []  # pieces of the kit marked «pendiente_cpp» (the decision card, 0098) not yet in the tables
    for name, piece in pieces.items():
        row = table.get(name)
        if row is None:
            if piece.get("pendiente_cpp"):
                pending.append(name)
            else:
                problem(f"LethesUi.cpp: falta la pieza {name} del manifiesto de la interfaz en la tabla Pieces")
            continue
        draw = piece.get("dibujo")
        expect = ("TileBoth" if name == "papel_grano" or piece.get("mosaico") == "ambos" else "TileX") if draw == "mosaico" else want_draw.get(draw)
        margin = piece.get("margen", {"izq": 0, "arr": 0, "der": 0, "aba": 0})
        if (row[0], row[1]) != tuple(piece.get("tamano", [0, 0])) or row[2] != expect or \
                row[3] != [margin["izq"], margin["arr"], margin["der"], margin["aba"]]:
            problem(f"LethesUi.cpp: la fila de {name} no es la del manifiesto ({piece.get('tamano')}, {draw}, {margin})")
    for name in table:
        if name not in pieces:
            problem(f"LethesUi.cpp: la pieza {name} de la tabla no está en el manifiesto de la interfaz")
    colors = dict(UI_COLOR_ROW.findall(text))
    if {k: "#" + v for k, v in colors.items()} != {k: v.lower() for k, v in doc.get("paleta", {}).items()}:
        problem("LethesUi.cpp: la tabla Palette no es la «paleta» del manifiesto de la interfaz")
    families = {}
    for piece in doc.get("piezas", []):
        if piece.get("estado") and piece["nombre"].startswith("boton_"):
            families.setdefault(piece["nombre"].rsplit("_", 1)[0], {})[piece["estado"]] = piece
    rows = {r[0]: r[1:] for r in UI_FAMILY_ROW.findall(text)}
    for family, states in families.items():
        normal, off, pressed = states.get("normal", {}), states.get("apagado", {}), states.get("pulsado", {})
        on_color = (normal.get("color_texto") or normal.get("color_icono") or "").lstrip("#")
        # A family without «apagado» (boton_como) is never off: its row gives the colour on twice.
        off_color = (off.get("color_texto") or off.get("color_icono") or "").lstrip("#") or on_color
        shift = pressed.get("desplazar_texto") or [0, 0]
        want = (on_color, off_color, str(normal.get("relleno") or 0), str(shift[0]), str(shift[1]))
        if family not in rows and all(p.get("pendiente_cpp") for p in states.values()):
            pending.append(family)
            continue
        if rows.get(family) != want:
            problem(f"LethesUi.cpp: la familia {family} de ButtonFamilies no es la del manifiesto {want}")
    if pending:
        notes.append(f"LethesUi.cpp: {len(pending)} piezas o familias del kit aún sin fila (pendiente_cpp, tarjetas 0098; "
                     f"filas en docs/arte/tarjetas-unreal.md §7): {', '.join(sorted(pending)[:6])}…")
    importer = (TOOLS_UNREAL / "interfaz_importar.py").read_text(encoding="utf-8")
    font_files = re.search(r"FONT_FILES = \(([^)]*)\)", importer)
    faces = re.search(r"FontFaces\[\] = \{([^}]*)\}", text)
    if font_files is None or faces is None or [Path(f).stem.replace("-", "_") for f in re.findall(r'"([^"]+)"', font_files.group(1))] != \
            re.findall(r'TEXT\("(\w+)"\)', faces.group(1)):
        problem("LethesUi.cpp: FontFaces no son las fuentes que importa tools/unreal/interfaz_importar.py (FONT_FILES)")

    # Every piece and family the widgets name, and every label they ask for.
    labels_doc = load_json(UI_LABELS) if UI_LABELS.is_file() else None
    if labels_doc is None:
        problem(f"{UI_LABELS.relative_to(ROOT)}: no existe o no se lee (los rótulos de la interfaz)")
        return
    labels = labels_doc.get("rotulos", {})
    asked = set()
    for name in UI_SOURCES:
        path = folder / name
        if not path.is_file():
            continue
        source = path.read_text(encoding="utf-8")
        for literal in re.findall(r'TEXT\("([\w-]+)"\)', source):
            if literal.startswith(UI_PIECE_PREFIXES) and literal not in table and literal not in families and \
                    literal not in doc.get("paleta", {}) and literal not in labels:  # «tarjeta_parado» is a label
                problem(f"{name}: la pieza {literal} no está en el kit (LethesUi.cpp, manifiesto de la interfaz)")
        asked.update(re.findall(r'Label(?:String)?\(TEXT\("([\w-]+)"\)\)', source))
        # Labels named through a helper: Button(<family>, <label>...), Item(<label>...), and the lists of keys.
        asked.update(re.findall(r'Button\(TEXT\("boton_\w+"\), TEXT\("([\w-]+)"\)', source))
        asked.update(re.findall(r'\bItem\(TEXT\("([\w-]+)"\)', source))
        asked.update(re.findall(r', TEXT\("(llega_u4|sin_codice)"\)', source))
        for block in re.findall(r'(?:SpeedLabels\[5\]|Meanings\[3\]) = \{([^}]*)\}', source):
            asked.update(re.findall(r'TEXT\("([\w-]+)"\)', block))
        for block in re.findall(r'AddTabs\(\*\w+, \{([^}]*)\}\)', source):
            asked.update(re.findall(r'FName\(TEXT\("([\w-]+)"\)\)', block))
        for block in re.findall(r'for \(const TCHAR\* (?:Topic|Key|Verb) : \{([^}]*)\}\)', source):
            asked.update(re.findall(r'TEXT\("([\w-]+)"\)', block))
    for key in sorted(asked):
        if key not in labels:
            problem(f"{UI_LABELS.relative_to(ROOT)}: falta el rótulo «{key}» que pide la interfaz")
    sectors = doc.get("rueda", {}).get("sectores", [])
    wheel = labels_doc.get("rueda", [])
    if [(s.get("texto"), s.get("tecla"), s.get("icono")) for s in sectors] != [(s.get("texto"), s.get("tecla"), s.get("icono")) for s in wheel]:
        problem(f"{UI_LABELS.relative_to(ROOT)}: la «rueda» no es la del manifiesto de la interfaz (texto, tecla e icono, en orden)")
    for sector in wheel:
        if sector.get("accion") not in UI_WHEEL_ACTIONS:
            problem(f"{UI_LABELS.relative_to(ROOT)}: la rueda tiene una acción desconocida {sector.get('accion')!r}")
    ids = [b.get("id") for b in labels_doc.get("botones", [])]
    for need in ("castro", "asamblea", "zonas", "cronica"):
        if need not in ids or not next(b for b in labels_doc["botones"] if b.get("id") == need).get("demo"):
            problem(f"{UI_LABELS.relative_to(ROOT)}: el botón «{need}» debe estar y encendido (LethesHudWidget lo abre)")
    for button in labels_doc.get("botones", []):
        if button.get("icono") not in pieces:
            problem(f"{UI_LABELS.relative_to(ROOT)}: el botón {button.get('id')} lleva el icono {button.get('icono')}, que no es del kit")
        if not button.get("demo") and not button.get("porque"):
            problem(f"{UI_LABELS.relative_to(ROOT)}: el botón apagado {button.get('id')} no dice «porque»")
    hut = (folder / "LethesHut.cpp").read_text(encoding="utf-8") if (folder / "LethesHut.cpp").is_file() else ""
    varied = re.search(r"VariedPieces\[\] = \{([^}]*)\}", hut)
    if CABANAS.is_file() and varied is not None:
        bases = sorted({p["variante_de"] for p in load_json(CABANAS).get("piezas", []) if p.get("variante_de")})
        if sorted(re.findall(r'TEXT\("(\w+)"\)', varied.group(1))) != bases:
            problem(f"LethesHut.cpp: VariedPieces no son las piezas con «variante_de» del manifiesto de las cabañas ({bases})")


def check_map() -> None:
    """The map of the person of Una vida (menus.md 20.3; tools/unreal/mapa_persona.py, LethesMapWidget.cpp)."""
    folder = GAME / "Fuentes" / "Mapa"
    manifest = folder / "manifiesto.json"
    if not manifest.is_file():
        problem("Fuentes/Mapa/manifiesto.json: no existe (tools/unreal/mapa_persona.py)")
        return
    data = load_json(manifest)
    views = data.get("vistas", {})
    if set(views) != {"castro", "alrededores"}:
        problem("Fuentes/Mapa/manifiesto.json: las vistas son «castro» y «alrededores» (LethesMapWidget.cpp)")
    for name, view in views.items():
        if not all(isinstance(view.get(key), (int, float)) for key in ("oeste_m", "norte_m", "lado_m")) or view["lado_m"] <= 0:
            problem(f"Fuentes/Mapa/manifiesto.json: la vista {name} no dice qué metros cubre")
    for file in [data.get("piel", ""), *(view.get("archivo", "") for view in views.values())]:
        if not file or not (folder / file).is_file():
            problem(f"Fuentes/Mapa: falta {file or 'un archivo'}")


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
    if "AndroidFileServer" in enabled or not any(e.get("Name") == "AndroidFileServer" for e in project.get("Plugins", [])):
        problem("Lethes.uproject: AndroidFileServer debe ir desactivado (escribe una clave en DefaultEngine.ini)")
    for name in REQUIRED_PLUGINS:
        if name not in enabled:
            problem(f"Lethes.uproject: falta activar {name} (lo necesitan los scripts de tools/unreal)")
    check_maps()
    check_tools()
    check_terrain()
    check_fab()
    check_people()
    check_hair()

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
            if dependency in {"Core", "CoreUObject", "Engine", "InputCore", "Projects", "Json", "EnhancedInput",
                              "NavigationSystem", "AssetRegistry", "UMG", "Slate", "SlateCore", "ImageCore"}:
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
    check_huts()
    check_animals()
    check_gestures()
    check_hand_tools()
    check_interiors()
    check_fields()
    check_sites_and_tracks()
    check_fade()
    check_clothes()
    check_ui_kit()
    check_ui_code()
    check_map()

    if problems:
        for text in problems:
            print("ERROR:", text)
        return 1
    for text in notes:
        print("AVISO:", text)
    print(f"game/ correcto: módulos de juego {game_modules}, de plugin {plugin_modules}, "
          f"{len(modules)} Build.cs")
    return 0


if __name__ == "__main__":
    sys.exit(main())
