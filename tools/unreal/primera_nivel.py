"""Unreal editor script: build the level /Game/Maps/Primera without the editor window.

Run it through tools/unreal/primera.ps1 (docs/tareas-pc.md 3.6), which launches one of:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>      (commandlet)
  UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript=<this file> -nullrhi  (editor without window;
                                                                              LETHES_SALIR=1 quits)
What it does, in order (it can be run again: it replaces what it made the time before):
1. opens /Game/Maps/Primera, or creates it empty, and removes the actors it placed last time (tag
   LethesPrimera);
2. writes the relief of Castrolandin as an OBJ (tools/unreal/relieve_castrolandin.py: 505 x 505
   vertices every 4 m, 1 uu = 1 cm, Z = real altitude, origin at the centre of the croa) and imports
   it as the StaticMesh /Game/Terreno/Relieve/SM_Castrolandin. OBJ has no fixed axes or units, so the
   script measures the bounds of the import, works out the importer's convention and, if it is not
   the one assumed, writes the file again and re-imports it (at most three imports; the convention
   is kept in game/Saved/Terreno/importador.json for the next run). The Landscape is not used: the
   editor's Python has no supported call that creates one from a heightmap (docs/tareas-pc.md 3.5);
3. a two-sided material (grass on the flat, bare ground on the slopes) and complex collision;
4. sun (DirectionalLight), SkyAtmosphere, SkyLight (real-time capture) and ExponentialHeightFog;
5. the GalSimTestActor on the croa (the game mode only spawns one when the level has none) and a
   PlayerStart where the actor puts the camera;
6. a vertical ray at Castrolandin and Alto do Castro against the altitudes of the heightmap;
7. saves the level and the assets, and writes one line: "PRIMERA: OK ..." or "PRIMERA: ERROR ...".

Only stable names of the Python API (4.27-5.x); every call that changed between versions has a
fallback, and what is missing is written to the log rather than guessed.
"""
import json
import math
import os
import sys
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relieve_castrolandin as rc  # noqa: E402

GAME_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game"))
SAVED_DIR = os.path.join(GAME_DIR, "Saved", "Terreno")
CACHE = os.path.join(SAVED_DIR, "importador.json")
LEVEL = "/Game/Maps/Primera"
LEVEL_FILE = os.path.join(GAME_DIR, "Content", "Maps", "Primera.umap")
MESH_DIR = "/Game/Terreno/Relieve"
MATERIAL_NAME = "M_Relieve"
MATERIAL_FILE = os.path.join(GAME_DIR, "Content", "Terreno", "Relieve", MATERIAL_NAME + ".uasset")
TAG = "LethesPrimera"
ACTOR_RADIUS_M = 100.0     # the test actor draws people and works up to ~90 m from its origin
ACTOR_CLEARANCE_CM = 10.0
VIEW_OFFSET_CM = (-7000.0, -7000.0, 6000.0)   # where GalSimTestActor puts the camera (bPlaceViewer)
RAY_TOLERANCE_CM = 100.0
MAX_IMPORTS = 3


class Failure(Exception):
    pass


def log(text):
    unreal.log("Primera: " + text)


def warn(text):
    unreal.log_warning("Primera: " + text)


def subsystem(name):
    cls = getattr(unreal, name, None)
    if cls is None:
        return None
    try:
        return unreal.get_editor_subsystem(cls)
    except Exception:  # noqa: BLE001 - an editor without this subsystem
        return None


def first_working(what, attempts):
    """Run (label, callable) in order until one returns something true; log each failure."""
    for label, call in attempts:
        try:
            result = call()
        except Exception as error:  # noqa: BLE001 - report and try the next one
            warn("%s: %s failed (%s)" % (what, label, error))
            continue
        if result:
            log("%s: %s" % (what, label))
            return result
        warn("%s: %s returned %r" % (what, label, result))
    raise Failure("%s: no method worked (see the warnings above)" % what)


def editor_world():
    ues = subsystem("UnrealEditorSubsystem")
    attempts = []
    if ues is not None:
        attempts.append(("UnrealEditorSubsystem.get_editor_world", ues.get_editor_world))
    if hasattr(unreal, "EditorLevelLibrary"):
        attempts.append(("EditorLevelLibrary.get_editor_world", unreal.EditorLevelLibrary.get_editor_world))
    return first_working("editor world", attempts)


def actor_subsystem():
    actors = subsystem("EditorActorSubsystem")
    if actors is not None:
        return actors
    if hasattr(unreal, "EditorLevelLibrary"):
        return unreal.EditorLevelLibrary   # same method names (deprecated in 5.0)
    raise Failure("neither EditorActorSubsystem nor EditorLevelLibrary: enable EditorScriptingUtilities")


def open_level():
    les = subsystem("LevelEditorSubsystem")
    utils = getattr(unreal, "EditorLoadingAndSavingUtils", None)
    attempts = []
    if os.path.isfile(LEVEL_FILE):
        if utils is not None:
            attempts.append(("EditorLoadingAndSavingUtils.load_map", lambda: utils.load_map(LEVEL)))
        if les is not None:
            attempts.append(("LevelEditorSubsystem.load_level", lambda: les.load_level(LEVEL)))
        first_working("open " + LEVEL, attempts)
    else:
        if utils is not None:
            attempts.append(("EditorLoadingAndSavingUtils.new_blank_map", lambda: utils.new_blank_map(False)))
        if les is not None:
            attempts.append(("LevelEditorSubsystem.new_level", lambda: les.new_level(LEVEL)))
        first_working("create " + LEVEL, attempts)
    return editor_world()


def has_tag(actor):
    try:
        return any(str(t) == TAG for t in actor.get_editor_property("tags"))
    except Exception:  # noqa: BLE001
        return False


def clear_previous(actors):
    removed = 0
    for actor in list(actors.get_all_level_actors()):
        if has_tag(actor):
            actors.destroy_actor(actor)
            removed += 1
    if removed:
        log("removed %d actors of the previous run" % removed)


def spawn(actors, cls, location, label, pitch=0.0, yaw=0.0):
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if actor is None:
        raise Failure("could not spawn %s" % cls.__name__)
    actor.set_actor_label(label)
    actor.set_editor_property("tags", [unreal.Name(TAG)])
    return actor


def try_set(obj, name, value, what):
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as error:  # noqa: BLE001
        warn("%s: cannot set %s (%s)" % (what, name, error))
        return False


def make_movable(component, what):
    try:
        component.set_mobility(unreal.ComponentMobility.MOVABLE)
    except Exception as error:  # noqa: BLE001
        warn("%s: cannot make it movable (%s)" % (what, error))


# --- relief -------------------------------------------------------------------------------------

def load_mapping():
    try:
        with open(CACHE, encoding="utf-8") as f:
            mapping = rc.Mapping.from_json(json.load(f))
        log("importer convention from %s: %s" % (CACHE, mapping.describe()))
        return mapping
    except (OSError, ValueError, KeyError):
        return rc.DEFAULT_MAPPING


def store_mapping(mapping):
    with open(CACHE, "w", encoding="utf-8") as f:
        json.dump(mapping.to_json(), f, indent=2)


def import_obj(path):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", MESH_DIR)
    task.set_editor_property("destination_name", rc.MESH_NAME)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = []
    try:
        paths = [str(p) for p in task.get_editor_property("imported_object_paths")]
    except Exception as error:  # noqa: BLE001
        warn("imported_object_paths not available (%s)" % error)
    meshes = [m for m in (unreal.load_asset(p) for p in paths) if isinstance(m, unreal.StaticMesh)]
    if not meshes:
        # Some importers do not fill the list: look in the folder, preferring the expected name.
        for p in unreal.EditorAssetLibrary.list_assets(MESH_DIR, True, False):
            asset = unreal.load_asset(str(p))
            if isinstance(asset, unreal.StaticMesh):
                meshes.append(asset)
        meshes.sort(key=lambda m: m.get_name() != rc.MESH_NAME)
    if not meshes:
        raise Failure("the import of %s produced no StaticMesh (paths: %s)" % (path, paths))
    if len(meshes) > 1:
        warn("the import gave %d meshes; using %s" % (len(meshes), meshes[0].get_path_name()))
    return meshes[0]


def mesh_bounds(mesh):
    """[(min, max)] per Unreal axis, in the mesh's own space."""
    if hasattr(mesh, "get_bounding_box"):
        box = mesh.get_bounding_box()
        lo, hi = box.min, box.max
    else:
        b = mesh.get_bounds()
        lo = unreal.Vector(b.origin.x - b.box_extent.x, b.origin.y - b.box_extent.y, b.origin.z - b.box_extent.z)
        hi = unreal.Vector(b.origin.x + b.box_extent.x, b.origin.y + b.box_extent.y, b.origin.z + b.box_extent.z)
    return [(lo.x, hi.x), (lo.y, hi.y), (lo.z, hi.z)]


def mean_normal(mesh):
    """Mean of Unreal's own normals of the mesh (x, y, z), or None if it cannot be read.

    The OBJ has no normals, so the importer computes them from the triangles as Unreal draws them:
    their side is the side Unreal shows. Read with ProceduralMeshLibrary.get_section_from_static_mesh
    (out parameters: vertices, triangles, normals, uvs, tangents).
    """
    lib = getattr(unreal, "ProceduralMeshLibrary", None)
    if lib is None or not hasattr(lib, "get_section_from_static_mesh"):
        warn("ProceduralMeshLibrary is not available: the side of the faces is not checked")
        return None
    try:
        out = lib.get_section_from_static_mesh(mesh, 0, 0)
        normals = list(out[2])
    except Exception as error:  # noqa: BLE001
        warn("get_section_from_static_mesh failed (%s): the side of the faces is not checked" % error)
        return None
    first = normals[0] if normals else None
    if not isinstance(first, unreal.Vector) or abs((first.x ** 2 + first.y ** 2 + first.z ** 2) ** 0.5 - 1.0) > 0.1:
        warn("get_section_from_static_mesh gave no usable normals: the side of the faces is not checked")
        return None
    sample = normals[::max(1, len(normals) // 5000)]
    mean = tuple(sum(getattr(n, axis) for n in sample) / len(sample) for axis in "xyz")
    log("mean normal of the import (%d of %d normals): (%.2f, %.2f, %.2f)" % ((len(sample), len(normals)) + mean))
    if sum(m * m for m in mean) ** 0.5 < 0.5:
        raise Failure("the normals of the import point every way (mean %r)" % (mean,))
    return mean


def configure_mesh(mesh):
    """Complex collision as simple, so the camera pawn and the ground traces follow the relief."""
    body = None
    try:
        body = mesh.get_editor_property("body_setup")
    except Exception as error:  # noqa: BLE001
        warn("body_setup not readable (%s)" % error)
    if body is None:
        sme = subsystem("StaticMeshEditorSubsystem")
        lib = sme if sme is not None else getattr(unreal, "EditorStaticMeshLibrary", None)
        if lib is not None:
            try:
                lib.add_simple_collisions(mesh, unreal.ScriptingCollisionShapeType.BOX)
                body = mesh.get_editor_property("body_setup")
            except Exception as error:  # noqa: BLE001
                warn("could not create collision (%s)" % error)
    if body is None:
        warn("the relief has no collision: people stay at the height of the croa")
        return False
    ok = try_set(body, "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE, "collision")
    try_set(body, "double_sided_geometry", True, "collision")
    unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    return ok


def import_relief(relief):
    os.makedirs(SAVED_DIR, exist_ok=True)
    obj = os.path.join(SAVED_DIR, rc.MESH_NAME + ".obj")
    expected = relief.expected_bounds()
    mapping = load_mapping()
    for attempt in range(1, MAX_IMPORTS + 1):
        file_bounds, n_file = relief.write_obj(obj, mapping)
        log("import %d: %s (%d bytes), written for: %s" % (attempt, obj, os.path.getsize(obj), mapping.describe()))
        mesh = import_obj(obj)
        observed = mesh_bounds(mesh)
        log("import %d: %s bounds %s, expected %s" % (attempt, mesh.get_path_name(),
                                                      [tuple(round(v) for v in b) for b in observed],
                                                      [tuple(round(v) for v in b) for b in expected]))
        detected = mapping
        if not rc.bounds_match(observed, expected):
            detected = rc.detect_mapping(file_bounds, observed, mapping.kappa)
            if detected is None:
                raise Failure("the bounds of the import fit no axis convention: the importer moved the "
                              "pivot or cut the mesh (bounds %s)" % observed)
        mean = mean_normal(mesh)
        kappa = rc.kappa_from_normals(detected, n_file, mean) if mean is not None else None
        if kappa is not None and kappa != detected.kappa:
            detected = rc.Mapping(detected.axis, detected.sign, detected.scale, kappa)
        if detected is not mapping and not (detected.same_axes(mapping) and detected.kappa == mapping.kappa):
            log("the importer reads OBJ as: %s; writing the file again" % detected.describe())
            mapping = detected
            continue
        store_mapping(mapping)
        return mesh, mapping, kappa is not None
    raise Failure("the relief is still wrong after %d imports" % MAX_IMPORTS)


def make_material():
    """Two-sided, so the relief is lit from above even if the side of the faces could not be checked."""
    path = MESH_DIR + "/" + MATERIAL_NAME
    if os.path.isfile(MATERIAL_FILE):   # on disk: the asset registry may not have scanned yet
        return unreal.load_asset(path)
    try:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(MATERIAL_NAME, MESH_DIR, unreal.Material, unreal.MaterialFactoryNew())
        mel = unreal.MaterialEditingLibrary
        try_set(material, "two_sided", True, "material")
        grass = mel.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -900, -200)
        grass.set_editor_property("constant", unreal.LinearColor(0.075, 0.09, 0.035, 1.0))
        rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 200)
        rough.set_editor_property("r", 0.9)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        try:
            ground = mel.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -900, -400)
            ground.set_editor_property("constant", unreal.LinearColor(0.16, 0.13, 0.09, 1.0))
            normal = mel.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -1100, 0)
            mask = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, -900, 0)
            for channel, on in (("r", False), ("g", False), ("b", True), ("a", False)):
                mask.set_editor_property(channel, on)
            power = mel.create_material_expression(material, unreal.MaterialExpressionPower, -700, 0)
            power.set_editor_property("const_exponent", 6.0)
            lerp = mel.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -500, -200)
            links = (mel.connect_material_expressions(normal, "", mask, ""),
                     mel.connect_material_expressions(mask, "", power, "Base"),
                     mel.connect_material_expressions(ground, "", lerp, "A"),
                     mel.connect_material_expressions(grass, "", lerp, "B"),
                     mel.connect_material_expressions(power, "", lerp, "Alpha"),
                     mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_BASE_COLOR))
            if not all(links):
                raise Failure("a connection of the slope blend failed %r" % (links,))
        except Exception as error:  # noqa: BLE001
            warn("slope blend not built (%s): plain grass colour" % error)
            mel.connect_material_property(grass, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.recompile_material(material)
        unreal.EditorAssetLibrary.save_loaded_asset(material, False)
        return material
    except Exception as error:  # noqa: BLE001
        warn("material not created (%s): the relief keeps the default material" % error)
        return None


# --- level ----------------------------------------------------------------------------------------

def place_lights(actors):
    sun = spawn(actors, unreal.DirectionalLight, (0.0, 0.0, 60000.0), "Lethes_Sol", pitch=-35.0, yaw=-45.0)
    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if light is not None:
        make_movable(light, "sun")
        try_set(light, "atmosphere_sun_light", True, "sun")
    spawn(actors, unreal.SkyAtmosphere, (0.0, 0.0, 0.0), "Lethes_Atmosfera")
    sky = spawn(actors, unreal.SkyLight, (0.0, 0.0, 30000.0), "Lethes_LuzCielo")
    sky_light = sky.get_component_by_class(unreal.SkyLightComponent)
    if sky_light is not None:
        make_movable(sky_light, "sky light")
        try_set(sky_light, "real_time_capture", True, "sky light")
    # Fog from the valley floor (the lowest point of the crop is ~151 m).
    spawn(actors, unreal.ExponentialHeightFog, (0.0, 0.0, 15000.0), "Lethes_Niebla")


def place_relief(actors, mesh, material):
    actor = spawn(actors, unreal.StaticMeshActor, (0.0, 0.0, 0.0), "Lethes_Relieve_Castrolandin")
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    if material is not None:
        component.set_material(0, material)
    return actor


def place_actor(actors, z_cm):
    cls = getattr(unreal, "GalSimTestActor", None)
    if cls is None:
        try:
            cls = unreal.load_class(None, "/Script/Lethes.GalSimTestActor")
        except Exception:  # noqa: BLE001
            cls = None
    if cls is None:
        raise Failure("GalSimTestActor not found: compile LethesEditor first (Build.bat)")
    spawn(actors, cls, (0.0, 0.0, z_cm), "Lethes_GalSim")
    view = (VIEW_OFFSET_CM[0], VIEW_OFFSET_CM[1], z_cm + VIEW_OFFSET_CM[2])
    horizontal = (VIEW_OFFSET_CM[0] ** 2 + VIEW_OFFSET_CM[1] ** 2) ** 0.5
    pitch = -math.degrees(math.atan2(VIEW_OFFSET_CM[2], horizontal))
    yaw = math.degrees(math.atan2(-VIEW_OFFSET_CM[1], -VIEW_OFFSET_CM[0]))
    spawn(actors, unreal.PlayerStart, view, "Lethes_Inicio", pitch=pitch, yaw=yaw)


def check_rays(world, relief):
    """Vertical rays at the castros. Returns (problems, report)."""
    problems, report = [], []
    for key, site in relief.meta["sites"].items():
        x, y, _ = site["unreal_cm"]
        expected = relief.height_at_cm(x, y)
        try:
            hit = unreal.SystemLibrary.line_trace_single(
                world, unreal.Vector(x, y, 100000.0), unreal.Vector(x, y, -10000.0),
                unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True,
                unreal.LinearColor(1, 0, 0, 1), unreal.LinearColor(0, 1, 0, 1), 0.0)
        except Exception as error:  # noqa: BLE001
            warn("ray at %s not possible (%s)" % (key, error))
            report.append("%s sin rayo" % key)
            continue
        if hit is None:
            warn("the ray at %s hit nothing (collision not built in this mode?)" % key)
            report.append("%s sin impacto" % key)
            continue
        fields = hit.to_tuple()
        where = next((f for f in fields[3:7] if isinstance(f, unreal.Vector)), None)
        if where is None:
            warn("HitResult.to_tuple() has an unknown layout: %r" % (fields[:8],))
            report.append("%s sin lectura" % key)
            continue
        diff = where.z - expected
        log("%s: ray %.0f cm, mesh %.0f cm, MDT05 %.0f cm (diff %.0f cm)" % (key, where.z, expected,
                                                                           site["z_mdt05_m"] * 100.0, diff))
        report.append("%s %.0f cm" % (key, where.z))
        if abs(diff) > RAY_TOLERANCE_CM:
            problems.append("%s: the ray hits at %.0f cm, the relief is at %.0f cm" % (key, where.z, expected))
    return problems, report


def save_level(world):
    les = subsystem("LevelEditorSubsystem")
    utils = getattr(unreal, "EditorLoadingAndSavingUtils", None)
    attempts = []
    if utils is not None:
        attempts.append(("EditorLoadingAndSavingUtils.save_map", lambda: utils.save_map(world, LEVEL)))
    if les is not None:
        attempts.append(("LevelEditorSubsystem.save_current_level", les.save_current_level))
    first_working("save " + LEVEL, attempts)
    if not os.path.isfile(LEVEL_FILE):
        raise Failure("the level was saved but %s does not exist" % LEVEL_FILE)


def main():
    try:
        log("start (Unreal %s)" % unreal.SystemLibrary.get_engine_version())
    except Exception:  # noqa: BLE001
        log("start")
    relief = rc.Relief()
    actors = actor_subsystem()
    open_level()
    clear_previous(actors)

    mesh, mapping, faces_checked = import_relief(relief)
    collision = configure_mesh(mesh)
    material = make_material()

    world = editor_world()
    place_lights(actors)
    place_relief(actors, mesh, material)
    actor_z = relief.max_height_cm(ACTOR_RADIUS_M) + ACTOR_CLEARANCE_CM
    place_actor(actors, actor_z)
    problems, rays = check_rays(world, relief)
    save_level(world)
    unreal.EditorAssetLibrary.save_directory(MESH_DIR, True, True)
    if problems:
        raise Failure("; ".join(problems))
    unreal.log("PRIMERA: OK nivel %s guardado; relieve %d x %d vertices cada %d m (%s); caras %s; colision %s; "
               "GalSimTestActor en Z %.0f cm (croa %.0f cm); rayos: %s" % (
                   LEVEL, relief.n, relief.n, relief.sample * relief.pixel_cm / 100, mapping.describe(),
                   "comprobadas" if faces_checked else "SIN COMPROBAR (material a dos caras)",
                   "compleja" if collision else "NINGUNA", actor_z,
                   relief.meta["sites"]["castrolandin"]["unreal_cm"][2], ", ".join(rays)))


def run():
    try:
        main()
    except Failure as error:
        unreal.log_error("PRIMERA: ERROR %s" % error)
    except Exception:  # noqa: BLE001 - always end with the verdict line
        unreal.log_error("PRIMERA: ERROR excepcion de Python:\n%s" % traceback.format_exc())
    if os.environ.get("LETHES_SALIR") == "1":
        unreal.SystemLibrary.quit_editor()


run()
