"""Unreal editor script: import the huts and camp pieces of the year 1 (game/Fuentes/Cabanas), the shrubs of
the monte (game/Fuentes/Vegetacion, tools/render/matas_juego.py) and Alto do Castro (game/Fuentes/AltoDoCastro,
tools/render/alto_juego.py: its parapet and its old houses) with their LODs.

Alto do Castro comes the same way; its manifest also carries "colocacion" (where each piece goes in the level
Primera, in cm), "humos" (the smoke points for Niagara) and the lines of the ditches, which are cut into the
year-1 relief, not meshes. This script only imports and checks them (the count of placements and smokes goes to
the verdict line); placing them is the level's job (docs/tareas-pc.md 3.16).

The shrubs come the same way, with two differences: their last LOD is an impostor (three crossed cards) whose
slot "impostor" gets MI_<piece>_Impostor of M_Lethes_Impostor (two-sided, masked: the baked side view, its
flower mask and "Floracion"), and their flowers are their own slots, whose "Avance" is the share of bloom.
The master material and the MI_<slot> instances live in /Game/Castro/Materiales.

Run it through tools/unreal/cabanas.ps1 (docs/tareas-pc.md 3.13), which launches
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
# (source folder, destination): the huts (cabanas_juego.py) and the shrubs of the monte (matas_juego.py)
SETS = ((os.path.join(GAME_DIR, "Fuentes", "Cabanas"), "/Game/Castro/Cabanas"),
        (os.path.join(GAME_DIR, "Fuentes", "Vegetacion"), "/Game/Castro/Vegetacion"),
        (os.path.join(GAME_DIR, "Fuentes", "AltoDoCastro"), "/Game/Castro/AltoDoCastro"))
SOURCE_DIR, DEST = SETS[0]
MANIFEST = os.path.join(SOURCE_DIR, "manifiesto.json")
TEMP = DEST + "/_LOD"
MATERIALS = "/Game/Castro/Materiales"
MASTER = "M_Lethes_Canales"
IMPOSTOR = "M_Lethes_Impostor"
BOUNDS_TOLERANCE_CM = 2.0
MUD = (0.10, 0.075, 0.05)
# Slot -> preview colour (linear) and roughness: the same as tools/render/cabanas_juego.py SLOTS.
SLOT_LOOK = {
    "madera": ((0.30, 0.21, 0.12), 0.8), "corteza": ((0.075, 0.06, 0.045), 0.9),
    "varas": ((0.20, 0.13, 0.07), 0.85), "barro": ((0.19, 0.14, 0.095), 0.95),
    "cubierta": ((0.085, 0.06, 0.042), 0.95), "piedra": ((0.14, 0.135, 0.12), 0.8),
    "tierra": ((0.15, 0.105, 0.065), 1.0), "ramaje": ((0.10, 0.08, 0.05), 0.95),
    # tools/render/matas_juego.py PLANT_SLOTS
    "tallo": ((0.075, 0.055, 0.04), 0.85), "carbon": ((0.018, 0.016, 0.015), 0.9),
    "hoja_tojo": ((0.035, 0.065, 0.025), 0.8), "hoja_xesta": ((0.06, 0.11, 0.03), 0.75),
    "hoja_brezo": ((0.045, 0.06, 0.03), 0.85), "flor_tojo": ((0.75, 0.52, 0.03), 0.7),
    "flor_xesta": ((0.80, 0.66, 0.06), 0.7), "flor_brezo": ((0.42, 0.13, 0.30), 0.7),
    # tools/render/alto_juego.py ALTO_SLOTS
    "cesped": ((0.085, 0.083, 0.04), 0.95), "paja_vieja": ((0.12, 0.11, 0.092), 0.95),
}
FLOWER_COLOUR = {"tojo": (0.75, 0.52, 0.03), "xesta": (0.80, 0.66, 0.06), "brezo": (0.42, 0.13, 0.30)}
NO_COLLISION = ("_Cubierta", "_Puerta", "_Hogar", "Monton_Brezo", "Abrigo_Ramas", "SM_Tojo", "SM_Xesta", "SM_Brezo")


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
    path = MATERIALS + "/" + MASTER
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(MASTER, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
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
    path = MATERIALS + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mi = tools.create_asset(name, MATERIALS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    rgb, rough = SLOT_LOOK.get(slot, ((0.2, 0.15, 0.1), 0.9))
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Aspereza", rough)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


def make_impostor_master():
    """Two-sided, masked: base colour and coverage from the baked side view, the flower mask lifting it to the
    flower colour by Floracion (0-1, the share of bloom of the month)."""
    path = MATERIALS + "/" + IMPOSTOR
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(IMPOSTOR, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("opacity_mask_clip_value", 0.4)
    colour = expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -1000, -200)
    colour.set_editor_property("parameter_name", "Textura")
    mask = expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -1000, 200)
    mask.set_editor_property("parameter_name", "MascaraFlor")
    flower = expression(material, unreal.MaterialExpressionVectorParameter, -700, 0)
    flower.set_editor_property("parameter_name", "ColorFlor")
    bloom = expression(material, unreal.MaterialExpressionScalarParameter, -700, 350)
    bloom.set_editor_property("parameter_name", "Floracion")
    bloom.set_editor_property("default_value", 1.0)
    k = expression(material, unreal.MaterialExpressionMultiply, -500, 250)
    connect(mask, "R", k, "A")
    connect(bloom, "", k, "B")
    base = expression(material, unreal.MaterialExpressionLinearInterpolate, -300, -100)
    connect(colour, "RGB", base, "A")
    connect(flower, "", base, "B")
    connect(k, "", base, "Alpha")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(colour, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    rough = expression(material, unreal.MaterialExpressionConstant, -300, 150)
    rough.set_editor_property("r", 0.9)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def import_texture(path, folder, name, srgb):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(folder + "/" + name)
    if tex is None:
        raise Failure("%s: the import gave no texture" % os.path.basename(path))
    try:
        tex.set_editor_property("srgb", srgb)
        if not srgb:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
        unreal.EditorAssetLibrary.save_loaded_asset(tex, False)
    except Exception as error:  # noqa: BLE001
        warn("%s: texture settings not set (%s)" % (name, error))
    return tex


def impostor_instance(piece, source_dir, dest, master):
    info = piece["impostor"]
    name = piece["nombre"]
    colour = import_texture(os.path.join(source_dir, info["color"]), dest, "T_%s_Impostor" % name[3:], True)
    mask = import_texture(os.path.join(source_dir, info["flor"]), dest, "T_%s_ImpostorFlor" % name[3:], False)
    mi_name = "MI_%s_Impostor" % name[3:]
    if unreal.EditorAssetLibrary.does_asset_exist(dest + "/" + mi_name):
        unreal.EditorAssetLibrary.delete_asset(dest + "/" + mi_name)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mi = tools.create_asset(mi_name, dest, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    mel.set_material_instance_texture_parameter_value(mi, "Textura", colour)
    mel.set_material_instance_texture_parameter_value(mi, "MascaraFlor", mask)
    rgb = FLOWER_COLOUR.get(piece.get("especie"), (0.5, 0.5, 0.5))
    mel.set_material_instance_vector_parameter_value(mi, "ColorFlor", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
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


def slot_base(name):
    """The manifest's slot from the imported slot name: as it is, or without a ".001" or "_001" suffix."""
    import re
    return re.sub(r"[._]\d+$", "", name)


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
        mi = instances.get(slot_base(name))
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


def import_piece(piece, instances, screen_sizes, source_dir=None, dest=None, impostor_master=None):
    source_dir = source_dir or SOURCE_DIR
    dest = dest or DEST
    temp_dir = dest + "/_LOD"
    name = piece["nombre"]
    lods = piece["lods"]
    if "impostor" in piece and impostor_master is not None:
        instances = dict(instances)
        instances["impostor"] = impostor_instance(piece, source_dir, dest, impostor_master)
    mesh = import_fbx(os.path.join(source_dir, lods[0]["archivo"]), dest, name)
    for index, lod in enumerate(lods[1:], start=1):
        temp_name = "%s_LOD%d" % (name, index)
        temp = import_fbx(os.path.join(source_dir, lod["archivo"]), temp_dir, temp_name)
        copy_lod(mesh, index, temp)
        unreal.EditorAssetLibrary.delete_asset(temp_dir + "/" + temp_name)
    if unreal.EditorAssetLibrary.does_directory_exist(temp_dir):
        unreal.EditorAssetLibrary.delete_directory(temp_dir)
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
    want = set(s for lod in lods for s in lod["slots"])
    have = set(slot_base(s) for s in slots)
    if want != have:
        problems.append("%s: slots %s, se esperaban %s" % (name, sorted(have), sorted(want)))
    log("%s: %d LOD, slots %s, pantalla %s, colision %s" % (name, n, ",".join(sorted(have)), sizes, collision))
    return problems


def main():
    sets = [(src, dest) for src, dest in SETS if os.path.isfile(os.path.join(src, "manifiesto.json"))]
    if not sets:
        raise Failure("no hay manifiesto en game/Fuentes: genera las piezas con tools/render/cabanas_juego.py")
    unreal.EditorAssetLibrary.make_directory(MATERIALS)
    master = make_master()
    impostor_master = None
    problems = []
    done = total = 0
    extras = []
    instances = {}
    for source_dir, dest in sets:
        with open(os.path.join(source_dir, "manifiesto.json"), encoding="utf-8") as f:
            manifest = json.load(f)
        unreal.EditorAssetLibrary.make_directory(dest)
        for slot in manifest["slots"]:
            if slot != "impostor" and slot not in instances:
                instances[slot] = make_instance(master, slot)
        if any("impostor" in p for p in manifest["piezas"]) and impostor_master is None:
            impostor_master = make_impostor_master()
        if "colocacion" in manifest:
            names = set(p["nombre"] for p in manifest["piezas"])
            lost = sorted(set(c["pieza"] for c in manifest["colocacion"]) - names)
            if lost:
                problems.append("%s: colocacion con piezas que no estan: %s" % (dest, ", ".join(lost)))
            extras.append("%s: %d colocaciones y %d humos" % (dest.split("/")[-1], len(manifest["colocacion"]),
                                                             len(manifest.get("humos", []))))
        for piece in manifest["piezas"]:
            total += 1
            try:
                problems += import_piece(piece, instances, manifest.get("lod_pantalla", [1.0, 0.35, 0.12]),
                                         source_dir, dest, impostor_master)
                done += 1
            except Failure as error:
                problems.append(str(error))
            except Exception:  # noqa: BLE001 - one broken piece does not stop the others
                problems.append("%s: excepcion de Python:\n%s" % (piece["nombre"], traceback.format_exc()))
        unreal.EditorAssetLibrary.save_directory(dest, True, True)
    unreal.EditorAssetLibrary.save_directory(MATERIALS, True, True)
    if problems:
        raise Failure("%d de %d piezas importadas; %s" % (done, total, "; ".join(problems)))
    unreal.log("CABANAS: OK %d piezas en %s, cada una con sus LOD, materiales MI_<slot> de %s y, en las matas, "
               "impostor con %s%s" % (done, ", ".join(d for _s, d in sets), MASTER, IMPOSTOR,
                                       "; " + "; ".join(extras) if extras else ""))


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
