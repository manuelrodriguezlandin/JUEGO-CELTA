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
4. the comarca to the horizon (docs/tareas-pc.md 3.7): tools/unreal/relieve_lejano.py writes the
   rings around the crop for the convention learnt in 2 and it is imported once as
   /Game/Terreno/Relieve/SM_Comarca; its slots get M_Relieve (land, "Tierra") and M_Mar (sea, "Mar"),
   and it has no collision (nobody walks out of the crop and the ground rays stay on the fine
   relief). If the importer still splits it (UE 5.9 made "Tierra" and "Mar" from the old "g"
   groups), every mesh gets its actor and the bounds are checked on their union. Nanite is turned
   off on both reliefs: with it, complex collision comes from the simplified fallback mesh and the
   rays met the croa 5.4 m low (PC, 19-12). A failure here still saves the level, but the verdict
   is ERROR;
5. sun (DirectionalLight), SkyAtmosphere, SkyLight (real-time capture) and ExponentialHeightFog,
   thin enough to see 60 km (density 0.004, height falloff 0.1, grey-blue inscattering and a warm
   glow towards the sun);
6. the GalSimTestActor on the croa (the game mode only spawns one when the level has none) and a
   PlayerStart where the actor puts the camera: 212 m to the north-west, 40 m up, about 10.7
   degrees down so the horizon is in the first frame;
6b. the U1a weather beds (tools/unreal/sonido_primera.py, sonido.md section 17): imports
   docs/audio/u1a/*.ogg and places one 2D AmbientSound per bed at the volume of LETHES_TIEMPO
   (primera.ps1 -Tiempo). A failure here never stops the level: the verdict says "sonido NO (...)";
7. a vertical ray at Castrolandin and Alto do Castro against the altitudes of the heightmap (the
   log says which actor, component and mesh each ray hit);
8. saves the level and the assets, and writes one line: "PRIMERA: OK ..." or "PRIMERA: ERROR ...".

Which relief (environment variable LETHES_RELIEVE, primera.ps1 -Relieve): "actual" (default), the
MDT05 of today with the finished defences and modern tracks; "ano1", the year-1 relief of
tools/unreal/relieve_ano1.py (docs/arte/relieve-ano-1.md). The mesh keeps its name (SM_Castrolandin):
the last run decides which one the level has, and the actor's ReliefNote says it on screen.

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
import relieve_lejano as rl  # noqa: E402
import sonido_primera as sp  # noqa: E402

GAME_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game"))
SAVED_DIR = os.path.join(GAME_DIR, "Saved", "Terreno")
CACHE = os.path.join(SAVED_DIR, "importador.json")
LEVEL = "/Game/Maps/Primera"
LEVEL_FILE = os.path.join(GAME_DIR, "Content", "Maps", "Primera.umap")
MESH_DIR = "/Game/Terreno/Relieve"
MATERIAL_NAME = "M_Relieve"
MATERIAL_FILE = os.path.join(GAME_DIR, "Content", "Terreno", "Relieve", MATERIAL_NAME + ".uasset")
SEA_MATERIAL_NAME = "M_Mar"
SEA_MATERIAL_FILE = os.path.join(GAME_DIR, "Content", "Terreno", "Relieve", SEA_MATERIAL_NAME + ".uasset")
FAR_BOUNDS_TOLERANCE_CM = 50.0
TAG = "LethesPrimera"
ACTOR_RADIUS_M = 100.0     # the test actor draws people and works up to ~90 m from its origin
ACTOR_CLEARANCE_CM = 10.0
VIEW_OFFSET_CM = (-15000.0, -15000.0, 4000.0)  # = GalSimTestActor::ViewerOffsetCm (bPlaceViewer)
# The fog of docs/tareas-pc.md 3.7 (Xoan): ~10-18 % at 2 km, ~50 % at 10 km, ~90 % at 25 km.
FOG = (("fog_density", 0.004), ("fog_height_falloff", 0.1), ("start_distance", 0.0), ("fog_max_opacity", 1.0),
       ("directional_inscattering_exponent", 8.0), ("directional_inscattering_start_distance", 200000.0))
FOG_INSCATTERING = (0.45, 0.50, 0.55)        # grey of the sky at the horizon (to adjust by eye)
FOG_SUN_INSCATTERING = (0.25, 0.20, 0.13)    # soft warm glow towards the sun
RAY_TOLERANCE_CM = 100.0
MAX_IMPORTS = 3
# LETHES_RELIEVE -> (relief variant of relieve_castrolandin.Relief, ReliefNote shown on screen)
RELIEFS = {"actual": (None, "relieve actual"), "ano1": ("ano1", "relieve del a\u00f1o 1, reconstrucci\u00f3n")}
RELIEF_ALIASES = {"": "actual", "hoy": "actual", "mdt05": "actual", "a\u00f1o1": "ano1", "1": "ano1", "300": "ano1"}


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


def import_obj(path, name=rc.MESH_NAME, many=False):
    """Import an OBJ; the StaticMesh (many=False) or every StaticMesh it gave (many=True)."""
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", MESH_DIR)
    task.set_editor_property("destination_name", name)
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
            # Not the other relief of this folder nor what an old split import left; expected name first.
            others = ({rc.MESH_NAME, rl.MESH_NAME} | set(rl.GROUPS)) - {name}
            if isinstance(asset, unreal.StaticMesh) and asset.get_name() not in others:
                meshes.append(asset)
        meshes.sort(key=lambda m: m.get_name() != name)
    if not meshes:
        raise Failure("the import of %s produced no StaticMesh (paths: %s)" % (path, paths))
    if many:
        if len(meshes) > 1:
            warn("the import gave %d meshes (%s): all of them are used" % (
                len(meshes), ", ".join(m.get_name() for m in meshes)))
        return meshes
    if len(meshes) > 1:
        warn("the import gave %d meshes; using %s" % (len(meshes), meshes[0].get_path_name()))
    return meshes[0]


def union_bounds(meshes):
    boxes = [mesh_bounds(m) for m in meshes]
    return [(min(b[k][0] for b in boxes), max(b[k][1] for b in boxes)) for k in range(3)]


def nanite_off(mesh, what):
    """Turn Nanite off on an imported mesh; returns "no", "quitado" or "?" for the verdict line.

    With Nanite, complex collision (the ground rays, people's feet) is built from the simplified
    fallback mesh, not from the triangles of the relief: on the croa a summit comes out metres low.
    """
    try:
        settings = mesh.get_editor_property("nanite_settings")
    except Exception as error:  # noqa: BLE001 - engines without Nanite
        log("%s: no nanite_settings (%s)" % (what, error))
        return "no"
    try:
        was = bool(settings.get_editor_property("enabled"))
    except Exception as error:  # noqa: BLE001
        warn("%s: nanite_settings.enabled not readable (%s)" % (what, error))
        return "?"
    log("%s: Nanite %s after the import" % (what, "ON" if was else "off"))
    if not was:
        return "no"
    try:
        settings.set_editor_property("enabled", False)
        mesh.set_editor_property("nanite_settings", settings)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    except Exception as error:  # noqa: BLE001
        warn("%s: Nanite could not be turned off (%s)" % (what, error))
        return "SIGUE"
    return "quitado"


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


def make_sea_material():
    """M_Mar: flat dark sea, two-sided like M_Relieve (it is only seen far away, through the fog)."""
    path = MESH_DIR + "/" + SEA_MATERIAL_NAME
    if os.path.isfile(SEA_MATERIAL_FILE):
        return unreal.load_asset(path)
    try:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(SEA_MATERIAL_NAME, MESH_DIR, unreal.Material, unreal.MaterialFactoryNew())
        mel = unreal.MaterialEditingLibrary
        try_set(material, "two_sided", True, "sea material")
        colour = mel.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -500, -200)
        colour.set_editor_property("constant", unreal.LinearColor(0.02, 0.035, 0.045, 1.0))
        rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -500, 200)
        rough.set_editor_property("r", 0.25)
        links = (mel.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR),
                 mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS))
        if not all(links):
            warn("a connection of M_Mar failed %r" % (links,))
        mel.recompile_material(material)
        unreal.EditorAssetLibrary.save_loaded_asset(material, False)
        return material
    except Exception as error:  # noqa: BLE001
        warn("M_Mar not created (%s): the sea gets the land material" % error)
        return None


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


# --- comarca (far relief) ------------------------------------------------------------------------

def import_comarca(relief, mapping):
    """SM_Comarca, written for the convention the fine relief has just confirmed: one import."""
    ring = rl.Ring(relief=relief)
    obj = os.path.join(SAVED_DIR, rl.MESH_NAME + ".obj")
    ring.write_obj(obj, mapping)
    log("comarca: %s (%d bytes, %d triangles), written for: %s" % (obj, os.path.getsize(obj), len(ring.tris),
                                                                  mapping.describe()))
    meshes = import_obj(obj, rl.MESH_NAME, many=True)
    for mesh in meshes:
        log("comarca: %s bounds %s" % (mesh.get_path_name(), [tuple(round(v) for v in b) for b in mesh_bounds(mesh)]))
    # The importer may split the OBJ (one mesh per group or per material): the ring is their union.
    observed = union_bounds(meshes)
    expected = ring.expected_bounds()
    log("comarca: %d mesh(es), bounds %s, expected %s" % (len(meshes),
                                                       [tuple(round(v) for v in b) for b in observed],
                                                       [tuple(round(v) for v in b) for b in expected]))
    if not rc.bounds_match(observed, expected, FAR_BOUNDS_TOLERANCE_CM):
        raise Failure("comarca: the import does not have the bounds of the ring (the importer moved the "
                      "pivot or read the file with another convention): %s" % observed)
    return meshes, ring


def no_collision_asset(mesh):
    """No collision data for SM_Comarca: complex collision on 178 000 triangles is only cooking time."""
    nanite_off(mesh, "comarca " + mesh.get_name())
    try:
        body = mesh.get_editor_property("body_setup")
        if body is not None:
            try_set(body, "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX, "comarca")
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    except Exception as error:  # noqa: BLE001
        warn("comarca: collision of the asset not changed (%s); the actor has none anyway" % error)


def slot_names(mesh, component):
    """Material slot names of the import, in slot order ([] if they cannot be read)."""
    try:
        names = [str(n) for n in component.get_material_slot_names()]
        if names:
            return names
    except Exception as error:  # noqa: BLE001
        warn("get_material_slot_names failed (%s)" % error)
    try:
        return [str(m.get_editor_property("material_slot_name")) for m in mesh.get_editor_property("static_materials")]
    except Exception as error:  # noqa: BLE001
        warn("static_materials not readable (%s)" % error)
    return []


def is_sea_slot(name):
    """The OBJ groups are "Tierra" and "Mar"; the importer may decorate the name (Mar_1, M_Mar...)."""
    low = name.lower()
    return any(part == "mar" for part in low.replace("-", "_").replace(".", "_").split("_")) or low == "mar"


def assign_far_materials(mesh, component, land, sea):
    """Land slots -> M_Relieve, sea slot -> M_Mar. Returns a short report for the verdict line."""
    names = slot_names(mesh, component)
    log("comarca: material slots %s" % names)
    if len(names) <= 1:
        warn("comarca: the importer made %d slot(s): the sea gets the land material" % len(names))
        if land is not None:
            component.set_material(0, land)
        return "una ranura (mar con M_Relieve)"
    sea_slots = [i for i, n in enumerate(names) if is_sea_slot(n)]
    if not sea_slots:
        # write_obj writes the land group first and the sea second.
        warn("comarca: no slot is called Mar; taking the second one as the sea")
        sea_slots = [1]
    for i in range(len(names)):
        material = sea if (i in sea_slots and sea is not None) else land
        if material is not None:
            component.set_material(i, material)
    return "ranuras %s, mar en %s" % ("/".join(names), ",".join(str(i) for i in sea_slots))


def no_collision(component, what):
    """NoCollision on the component; True if it took (read back when the engine lets us)."""
    ok = True
    try:
        component.set_collision_profile_name("NoCollision")
    except Exception as error:  # noqa: BLE001
        warn("%s: set_collision_profile_name failed (%s)" % (what, error))
    try:
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    except Exception as error:  # noqa: BLE001
        warn("%s: set_collision_enabled failed (%s)" % (what, error))
        ok = False
    try:
        now = component.get_collision_enabled()
        if now != unreal.CollisionEnabled.NO_COLLISION:
            warn("%s: collision is still %s" % (what, now))
            ok = False
    except Exception:  # noqa: BLE001 - not readable in this version: trust the setter
        pass
    return ok


def place_comarca(actors, meshes, land, sea):
    """One actor per mesh of the import (normally one); a mesh called Mar is all sea."""
    reports, collision = [], "sin colision"
    for k, mesh in enumerate(meshes):
        label = "Lethes_Relieve_Comarca" + ("" if k == 0 else "_" + mesh.get_name())
        actor = spawn(actors, unreal.StaticMeshActor, (0.0, 0.0, 0.0), label)
        component = actor.get_component_by_class(unreal.StaticMeshComponent)
        component.set_static_mesh(mesh)
        if len(meshes) > 1 and is_sea_slot(mesh.get_name()):
            for i in range(max(1, len(slot_names(mesh, component)))):
                if sea is not None:
                    component.set_material(i, sea)
            reports.append("%s mar" % mesh.get_name())
        else:
            reports.append(assign_far_materials(mesh, component, land, sea))
        if not no_collision(component, "comarca " + mesh.get_name()):
            collision = "colision SIN QUITAR"
    return "; ".join(reports) if len(meshes) == 1 else "%d mallas: %s" % (len(meshes), ", ".join(reports)), collision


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
    fog = spawn(actors, unreal.ExponentialHeightFog, (0.0, 0.0, 15000.0), "Lethes_Niebla")
    return configure_fog(fog)


def set_first(obj, names, value, what):
    """Set the first property of `names` that exists (they were renamed between versions)."""
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return True
        except Exception:  # noqa: BLE001 - try the next name
            continue
    warn("%s: none of %s could be set" % (what, names))
    return False


def configure_fog(fog):
    component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if component is None:
        warn("fog: no ExponentialHeightFogComponent; default fog (too thick for the comarca)")
        return "niebla POR DEFECTO"
    done = [name for name, value in FOG if try_set(component, name, value, "fog")]
    colour = set_first(component, ("fog_inscattering_luminance", "fog_inscattering_color"),
                       unreal.LinearColor(*(FOG_INSCATTERING + (1.0,))), "fog")
    sun = set_first(component, ("directional_inscattering_luminance", "directional_inscattering_color"),
                    unreal.LinearColor(*(FOG_SUN_INSCATTERING + (1.0,))), "fog")
    if len(done) < len(FOG) or not colour or not sun:
        return "niebla A MEDIAS (%d de %d)" % (len(done) + colour + sun, len(FOG) + 2)
    return "niebla 0.004/0.1"


def place_relief(actors, mesh, material):
    actor = spawn(actors, unreal.StaticMeshActor, (0.0, 0.0, 0.0), "Lethes_Relieve_Castrolandin")
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    if material is not None:
        component.set_material(0, material)
    return actor


def relief_choice():
    """(key, variant, note) from LETHES_RELIEVE; an unknown value is an error, not a silent default."""
    key = os.environ.get("LETHES_RELIEVE", "").strip().lower()
    key = RELIEF_ALIASES.get(key, key)
    if key not in RELIEFS:
        raise Failure("LETHES_RELIEVE=%r: use one of %s" % (key, ", ".join(sorted(RELIEFS))))
    return (key,) + RELIEFS[key]


def place_actor(actors, z_cm, relief_note):
    cls = getattr(unreal, "GalSimTestActor", None)
    if cls is None:
        try:
            cls = unreal.load_class(None, "/Script/Lethes.GalSimTestActor")
        except Exception:  # noqa: BLE001
            cls = None
    if cls is None:
        raise Failure("GalSimTestActor not found: compile LethesEditor first (Build.bat)")
    actor = spawn(actors, cls, (0.0, 0.0, z_cm), "Lethes_GalSim")
    try_set(actor, "viewer_offset_cm", unreal.Vector(*VIEW_OFFSET_CM), "GalSimTestActor")
    try_set(actor, "relief_note", relief_note, "GalSimTestActor")
    view = (VIEW_OFFSET_CM[0], VIEW_OFFSET_CM[1], z_cm + VIEW_OFFSET_CM[2])
    horizontal = (VIEW_OFFSET_CM[0] ** 2 + VIEW_OFFSET_CM[1] ** 2) ** 0.5
    pitch = -math.degrees(math.atan2(VIEW_OFFSET_CM[2], horizontal))
    yaw = math.degrees(math.atan2(-VIEW_OFFSET_CM[1], -VIEW_OFFSET_CM[0]))
    spawn(actors, unreal.PlayerStart, view, "Lethes_Inicio", pitch=pitch, yaw=yaw)
    return pitch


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
        log("%s: ray %.0f cm, mesh %.0f cm, MDT05 %.0f cm (diff %.0f cm), hit %s" % (
            key, where.z, expected, site["z_mdt05_m"] * 100.0, diff, hit_what(hit, fields)))
        report.append("%s %.0f cm" % (key, where.z))
        if abs(diff) > RAY_TOLERANCE_CM:
            problems.append("%s: the ray hits at %.0f cm, the relief is at %.0f cm" % (key, where.z, expected))
    return problems, report


def hit_what(hit, fields):
    """"actor label / component / mesh" of a HitResult, or "?" (to tell which surface the ray met)."""
    actor = component = None
    for name in ("actor", "hit_actor"):
        try:
            actor = hit.get_editor_property(name) or actor
        except Exception:  # noqa: BLE001
            pass
    for name in ("component", "hit_component"):
        try:
            component = hit.get_editor_property(name) or component
        except Exception:  # noqa: BLE001
            pass
    for f in fields:
        if actor is None and isinstance(f, unreal.Actor):
            actor = f
        if component is None and isinstance(f, unreal.ActorComponent):
            component = f
    parts = []
    try:
        parts.append(actor.get_actor_label() if actor is not None else "?")
    except Exception:  # noqa: BLE001
        parts.append(str(actor))
    if component is not None:
        try:
            parts.append(component.get_name())
            mesh = component.get_editor_property("static_mesh")
            if mesh is not None:
                parts.append(mesh.get_name())
        except Exception:  # noqa: BLE001
            pass
    return " / ".join(parts)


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
    relief_key, variant, relief_note = relief_choice()
    relief = rc.Relief(variant=variant)
    log("relief: %s (%s)" % (relief_key, relief_note))
    actors = actor_subsystem()
    open_level()
    clear_previous(actors)

    mesh, mapping, faces_checked = import_relief(relief)
    nanite = nanite_off(mesh, rc.MESH_NAME)
    collision = configure_mesh(mesh)
    material = make_material()
    far, far_error, sea, problems_before = None, None, None, []
    try:
        far, ring = import_comarca(relief, mapping)
        for part in far:
            no_collision_asset(part)
        sea = make_sea_material()
    except Failure as error:
        far_error = str(error)
    except Exception:  # noqa: BLE001 - keep the fine relief and the level; report at the end
        far_error = "comarca: excepcion de Python:\n%s" % traceback.format_exc()

    world = editor_world()
    fog = place_lights(actors)
    place_relief(actors, mesh, material)
    far_report = "comarca NO"
    if far is not None:
        slots, far_collision = place_comarca(actors, far, material, sea)
        far_report = "comarca %d triangulos (%s; %s)" % (len(ring.tris), slots, far_collision)
        if far_collision != "sin colision":
            problems_before.append("comarca: the far relief keeps its collision")
    actor_z = relief.max_height_cm(ACTOR_RADIUS_M) + ACTOR_CLEARANCE_CM
    pitch = place_actor(actors, actor_z, relief_note)
    try:
        sound = sp.place(actors, (0.0, 0.0, actor_z))
    except Exception as error:  # noqa: BLE001 - the level does not depend on the sound
        sound = "sonido NO (%s)" % error
        warn(sound)
    problems, rays = check_rays(world, relief)
    problems = problems_before + problems
    save_level(world)
    unreal.EditorAssetLibrary.save_directory(MESH_DIR, True, True)
    if far_error:
        problems.append(far_error + " (el nivel se ha guardado con el relieve fino)")
    if problems:
        raise Failure("; ".join(problems))
    unreal.log("PRIMERA: OK nivel %s guardado; relieve %s, %d x %d vertices cada %d m (%s); caras %s; colision %s (Nanite %s); "
               "%s; %s; %s; camara %.1f grados; GalSimTestActor en Z %.0f cm (croa %.0f cm); rayos: %s" % (
                   LEVEL, relief_key, relief.n, relief.n, relief.sample * relief.pixel_cm / 100, mapping.describe(),
                   "comprobadas" if faces_checked else "SIN COMPROBAR (material a dos caras)",
                   "compleja" if collision else "NINGUNA", nanite, far_report, fog, sound, pitch, actor_z,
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
