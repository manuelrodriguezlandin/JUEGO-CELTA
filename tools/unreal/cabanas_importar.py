"""Unreal editor script: import the huts and camp pieces of the year 1 (game/Fuentes/Cabanas) with their LODs.

Run it through tools/unreal/cabanas.ps1 (docs/tareas-pc.md 3.12), which launches
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -AllowCommandletRendering -script=<this file>

The FBX files and game/Fuentes/Cabanas/manifiesto.json are written in the cloud by
tools/render/cabanas_juego.py (Blender): one FBX per piece and LOD, 1 unit = 1 cm, one material slot per
surface (madera, corteza, varas, barro, cubierta, piedra, tierra, ramaje), UV0 in metres of the real
surface, UV1 = how far the wall is built (u, from the door) and the colour attribute "Canales"
(R occlusion and soot, G mud splashed up, B variation).

What it does (it can be run again: it replaces what it made the time before):
1. a master material /Game/Castro/Cabanas/M_Lethes_Canales (two-sided off, masked): colour and roughness
   parameters, the vertex channels as above and "Avance" (0-1): the pixels with UV1.u above it are
   clipped, so a wall half woven or half daubed is the same mesh with another number. One instance per
   slot (MI_<slot>) with the preview colour of the manifest. They are placeholders: on the PC the
   instances get library textures (Megascans or Poly Haven, licence in docs/licencias.md) and keep
   their names, so the meshes do not change;
2. every piece: LOD0 imported as /Game/Castro/Cabanas/SM_<piece>, LOD1 and LOD2 imported apart and
   copied into its LOD slots (StaticMeshEditorSubsystem or EditorStaticMeshLibrary
   .set_lod_from_static_mesh), then deleted; the screen sizes of the manifest; the instance of each slot
   by slot name; collision: complex as simple for the walls and posts (people go round them and in by
   the door), none on the roof, the door, the hearth, the heaps of heather and the brush of the pen;
3. checks every piece: its bounds against "caja_unreal_cm" of the manifest (2 cm; Unreal flips the Y of
   a Blender FBX), its LOD count and its slots; then writes one line: "CABANAS: OK ..." or
   "CABANAS: ERROR ...".

Only stable names of the Python API (5.x); every call that changed between versions has a fallback,
and what is missing is written to the log rather than guessed. ASCII only in what it writes.
"""
import json
import os
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game"))
SOURCE_DIR = os.path.join(GAME_DIR, "Fuentes", "Cabanas")
MANIFEST = os.path.join(SOURCE_DIR, "manifiesto.json")
DEST = "/Game/Castro/Cabanas"
TEMP = DEST + "/_LOD"
MASTER = "M_Lethes_Canales"
BOUNDS_TOLERANCE_CM = 2.0
MUD = (0.10, 0.075, 0.05)
# Slot -> preview colour (linear) and roughness: the same as tools/render/cabanas_juego.py SLOTS.
SLOT_LOOK = {
    "madera": ((0.30, 0.21, 0.12), 0.8), "corteza": ((0.075, 0.06, 0.045), 0.9),
    "varas": ((0.20, 0.13, 0.07), 0.85), "barro": ((0.19, 0.14, 0.095), 0.95),
    "cubierta": ((0.085, 0.06, 0.042), 0.95), "piedra": ((0.14, 0.135, 0.12), 0.8),
    "tierra": ((0.15, 0.105, 0.065), 1.0), "ramaje": ((0.10, 0.08, 0.05), 0.95),
}
NO_COLLISION = ("_Cubierta", "_Puerta", "_Hogar", "Monton_Brezo", "Abrigo_Ramas")


class Failure(Exception):
    pass


def log(text):
    unreal.log("Cabanas: " + text)


def warn(text):
    unreal.log_warning("Cabanas: " + text)


def subsystem(name):
    cls = getattr(unreal, name, None)
    if cls is None:
        return None
    try:
        return unreal.get_editor_subsystem(cls)
    except Exception:  # noqa: BLE001
        return None


def first_working(what, attempts):
    for label, call in attempts:
        try:
            result = call()
        except Exception as error:  # noqa: BLE001 - report and try the next one
            warn("%s: %s failed (%s)" % (what, label, error))
            continue
        if result is None or result is not False:
            log("%s: %s" % (what, label))
            return result if result is not None else True
        warn("%s: %s returned %r" % (what, label, result))
    raise Failure("%s: no method worked (see the warnings above)" % what)


def ascii(text):
    return text.encode("ascii", "replace").decode("ascii")


# ----------------------------------------------------------------------------------------- material
def expression(material, cls, x, y):
    return unreal.MaterialEditingLibrary.create_material_expression(material, cls, x, y)


def connect(a, out, b, inp):
    if not unreal.MaterialEditingLibrary.connect_material_expressions(a, out, b, inp):
        raise Failure("material: connection %s -> %s failed" % (out or "out", inp or "in"))


def make_master():
    path = DEST + "/" + MASTER
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(MASTER, DEST, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("opacity_mask_clip_value", 0.5)
    colour = expression(material, unreal.MaterialExpressionVectorParameter, -1400, -300)
    colour.set_editor_property("parameter_name", "Color")
    colour.set_editor_property("default_value", unreal.LinearColor(0.2, 0.15, 0.1, 1.0))
    rough = expression(material, unreal.MaterialExpressionScalarParameter, -400, 200)
    rough.set_editor_property("parameter_name", "Aspereza")
    rough.set_editor_property("default_value", 0.9)
    progress = expression(material, unreal.MaterialExpressionScalarParameter, -900, 500)
    progress.set_editor_property("parameter_name", "Avance")
    progress.set_editor_property("default_value", 1.0)
    vc = expression(material, unreal.MaterialExpressionVertexColor, -1600, 0)
    # (1 - 0.6 R)
    ao = expression(material, unreal.MaterialExpressionLinearInterpolate, -1200, -100)
    ao.set_editor_property("const_a", 1.0)
    ao.set_editor_property("const_b", 0.4)
    connect(vc, "R", ao, "Alpha")
    # (0.85 + 0.3 B)
    var = expression(material, unreal.MaterialExpressionLinearInterpolate, -1200, 50)
    var.set_editor_property("const_a", 0.85)
    var.set_editor_property("const_b", 1.15)
    connect(vc, "B", var, "Alpha")
    k = expression(material, unreal.MaterialExpressionMultiply, -1000, -50)
    connect(ao, "", k, "A")
    connect(var, "", k, "B")
    tinted = expression(material, unreal.MaterialExpressionMultiply, -800, -200)
    connect(colour, "", tinted, "A")
    connect(k, "", tinted, "B")
    mud = expression(material, unreal.MaterialExpressionConstant3Vector, -800, 0)
    mud.set_editor_property("constant", unreal.LinearColor(MUD[0], MUD[1], MUD[2], 1.0))
    base = expression(material, unreal.MaterialExpressionLinearInterpolate, -600, -100)
    connect(tinted, "", base, "A")
    connect(mud, "", base, "B")
    connect(vc, "G", base, "Alpha")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    # opacity mask = 0.5 + Avance - UV1.u  (visible while u < Avance)
    uv1 = expression(material, unreal.MaterialExpressionTextureCoordinate, -1100, 400)
    uv1.set_editor_property("coordinate_index", 1)
    u = expression(material, unreal.MaterialExpressionComponentMask, -950, 400)
    for channel, on in (("r", True), ("g", False), ("b", False), ("a", False)):
        u.set_editor_property(channel, on)
    connect(uv1, "", u, "")
    diff = expression(material, unreal.MaterialExpressionSubtract, -750, 450)
    connect(progress, "", diff, "A")
    connect(u, "", diff, "B")
    mask = expression(material, unreal.MaterialExpressionAdd, -550, 450)
    mask.set_editor_property("const_b", 0.5)
    connect(diff, "", mask, "A")
    mel.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def make_instance(master, slot):
    name = "MI_" + slot
    path = DEST + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mi = tools.create_asset(name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    rgb, rough = SLOT_LOOK.get(slot, ((0.2, 0.15, 0.1), 0.9))
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Aspereza", rough)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


# ------------------------------------------------------------------------------------------- import
def fbx_options():
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = ui.get_editor_property("static_mesh_import_data")
    for name, value in (("combine_meshes", True), ("import_uniform_scale", 1.0), ("convert_scene", True),
                        ("convert_scene_unit", False), ("generate_lightmap_u_vs", True), ("auto_generate_collision", False),
                        ("remove_degenerates", True),
                        ("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE),
                        ("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)):
        try:
            data.set_editor_property(name, value)
        except Exception as error:  # noqa: BLE001
            warn("import option %s not set (%s)" % (name, error))
    return ui


def import_fbx(path, folder, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", fbx_options())
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(folder + "/" + name)
    if not isinstance(mesh, unreal.StaticMesh):
        raise Failure("%s: the import gave no StaticMesh %s/%s" % (os.path.basename(path), folder, name))
    return mesh


def copy_lod(dest, index, src):
    sms = subsystem("StaticMeshEditorSubsystem")
    attempts = []
    if sms is not None and hasattr(sms, "set_lod_from_static_mesh"):
        attempts.append(("StaticMeshEditorSubsystem.set_lod_from_static_mesh",
                         lambda: sms.set_lod_from_static_mesh(dest, index, src, 0, True)))
    lib = getattr(unreal, "EditorStaticMeshLibrary", None)
    if lib is not None and hasattr(lib, "set_lod_from_static_mesh"):
        attempts.append(("EditorStaticMeshLibrary.set_lod_from_static_mesh",
                         lambda: lib.set_lod_from_static_mesh(dest, index, src, 0, True)))
    result = first_working("LOD%d of %s" % (index, dest.get_name()), attempts)
    if isinstance(result, int) and result != index:
        raise Failure("LOD%d of %s: the editor put it at %d" % (index, dest.get_name(), result))


def lod_count(mesh):
    sms = subsystem("StaticMeshEditorSubsystem")
    for obj in (sms, getattr(unreal, "EditorStaticMeshLibrary", None)):
        if obj is not None and hasattr(obj, "get_lod_count"):
            try:
                return int(obj.get_lod_count(mesh))
            except Exception:  # noqa: BLE001
                continue
    try:
        return int(mesh.get_num_lods())
    except Exception:  # noqa: BLE001
        return -1


def set_screen_sizes(mesh, sizes):
    sms = subsystem("StaticMeshEditorSubsystem")
    if sms is not None and hasattr(sms, "set_lod_screen_sizes"):
        try:
            sms.set_lod_screen_sizes(mesh, sizes)
            return "si"
        except Exception as error:  # noqa: BLE001
            warn("%s: set_lod_screen_sizes failed (%s)" % (mesh.get_name(), error))
    try:
        mesh.set_editor_property("auto_compute_lod_screen_size", False)
        models = mesh.get_editor_property("source_models")
        for model, size in zip(models, sizes):
            screen = model.get_editor_property("screen_size")
            screen.set_editor_property("default", size)
            model.set_editor_property("screen_size", screen)
        mesh.set_editor_property("source_models", models)
        return "si"
    except Exception as error:  # noqa: BLE001
        warn("%s: LOD screen sizes left automatic (%s)" % (mesh.get_name(), error))
        return "auto"


def assign_slots(mesh, instances):
    """Material of every slot by its name; returns the slot names found."""
    names = []
    try:
        materials = list(mesh.get_editor_property("static_materials"))
    except Exception as error:  # noqa: BLE001
        raise Failure("%s: static_materials not readable (%s)" % (mesh.get_name(), error))
    for i, sm in enumerate(materials):
        name = str(sm.get_editor_property("material_slot_name"))
        names.append(name)
        base = name.split(".")[0].split("_")[0]
        mi = instances.get(base)
        if mi is None:
            warn("%s: slot %s is not one of the manifest" % (mesh.get_name(), name))
            continue
        mesh.set_material(i, mi)
    return names


def set_collision(mesh, complex_as_simple):
    try:
        body = mesh.get_editor_property("body_setup")
        if body is None:
            return "sin body_setup"
        flag = unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if complex_as_simple \
            else unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX
        body.set_editor_property("collision_trace_flag", flag)
        if not complex_as_simple:
            sms = subsystem("StaticMeshEditorSubsystem")
            if sms is not None and hasattr(sms, "remove_collisions"):
                sms.remove_collisions(mesh)
        return "compleja" if complex_as_simple else "ninguna"
    except Exception as error:  # noqa: BLE001
        warn("%s: collision not set (%s)" % (mesh.get_name(), error))
        return "?"


def mesh_bounds(mesh):
    box = mesh.get_bounding_box()
    return [(box.min.x, box.max.x), (box.min.y, box.max.y), (box.min.z, box.max.z)]


def check_bounds(mesh, expected):
    got = mesh_bounds(mesh)
    lo, hi = expected
    bad = [k for k in range(3) if abs(got[k][0] - lo[k]) > BOUNDS_TOLERANCE_CM or abs(got[k][1] - hi[k]) > BOUNDS_TOLERANCE_CM]
    if not bad:
        return None
    flipped = all(abs(got[1][0] + hi[1]) <= BOUNDS_TOLERANCE_CM and abs(got[1][1] + lo[1]) <= BOUNDS_TOLERANCE_CM
                  for _ in (0,))
    hint = " (la Y sale sin invertir: puerta y lado abierto, al reves)" if flipped and bad == [1] else ""
    return "%s: caja %s cm, esperada %s%s" % (
        mesh.get_name(), [(round(a), round(b)) for a, b in got], [(round(a), round(b)) for a, b in zip(lo, hi)], hint)


def import_piece(piece, instances, screen_sizes):
    name = piece["nombre"]
    lods = piece["lods"]
    mesh = import_fbx(os.path.join(SOURCE_DIR, lods[0]["archivo"]), DEST, name)
    for index, lod in enumerate(lods[1:], start=1):
        temp_name = "%s_LOD%d" % (name, index)
        temp = import_fbx(os.path.join(SOURCE_DIR, lod["archivo"]), TEMP, temp_name)
        copy_lod(mesh, index, temp)
        unreal.EditorAssetLibrary.delete_asset(TEMP + "/" + temp_name)
    sizes = set_screen_sizes(mesh, screen_sizes[:len(lods)])
    slots = assign_slots(mesh, instances)
    collision = set_collision(mesh, not any(tag in name for tag in NO_COLLISION))
    unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    problems = []
    n = lod_count(mesh)
    if n != len(lods):
        problems.append("%s: %d LOD, se esperaban %d" % (name, n, len(lods)))
    bounds = check_bounds(mesh, lods[0]["caja_unreal_cm"])
    if bounds:
        problems.append(bounds)
    want = set(lods[0]["slots"])
    have = set(s.split(".")[0].split("_")[0] for s in slots)
    if want != have:
        problems.append("%s: slots %s, se esperaban %s" % (name, sorted(have), sorted(want)))
    log("%s: %d LOD, slots %s, pantalla %s, colision %s" % (name, n, ",".join(sorted(have)), sizes, collision))
    return problems


def main():
    if not os.path.isfile(MANIFEST):
        raise Failure("no existe %s: genera las piezas con tools/render/cabanas_juego.py" % MANIFEST)
    with open(MANIFEST, encoding="utf-8") as f:
        manifest = json.load(f)
    unreal.EditorAssetLibrary.make_directory(DEST)
    master = make_master()
    instances = {slot: make_instance(master, slot) for slot in manifest["slots"]}
    problems = []
    done = 0
    for piece in manifest["piezas"]:
        try:
            problems += import_piece(piece, instances, manifest.get("lod_pantalla", [1.0, 0.35, 0.12]))
            done += 1
        except Failure as error:
            problems.append(str(error))
        except Exception:  # noqa: BLE001 - one broken piece does not stop the others
            problems.append("%s: excepcion de Python:\n%s" % (piece["nombre"], traceback.format_exc()))
    if unreal.EditorAssetLibrary.does_directory_exist(TEMP):
        unreal.EditorAssetLibrary.delete_directory(TEMP)
    unreal.EditorAssetLibrary.save_directory(DEST, True, True)
    if problems:
        raise Failure("%d de %d piezas importadas; %s" % (done, len(manifest["piezas"]), "; ".join(problems)))
    unreal.log("CABANAS: OK %d piezas en %s, cada una con %s LOD y los materiales MI_<slot> de %s" % (
        done, DEST, "/".join(str(len(p["lods"])) for p in manifest["piezas"][:1]), MASTER))


def run():
    try:
        main()
    except Failure as error:
        unreal.log_error("CABANAS: ERROR " + ascii(str(error)))
    except Exception:  # noqa: BLE001 - always end with the verdict line
        unreal.log_error("CABANAS: ERROR excepcion de Python:\n%s" % traceback.format_exc())
    if os.environ.get("LETHES_SALIR") == "1":
        unreal.SystemLibrary.quit_editor()


run()
