"""Unreal editor script: dress /Game/Maps/Primera with the ground, plants, places, huts and banks (U1; 0081).

Run it through tools/unreal/terreno.ps1 (docs/tareas-pc.md 3.15), after primera.ps1 (the level and the
relief) and cabanas.ps1 (the huts and Xoan's reserve mats). Everything it places comes ready from the cloud in
game/Fuentes/Terreno (tools/unreal/terreno_horneado.py, from data/suelo_vegetacion.json and
data/lugares_terreno.json), so the editor only imports and places:

1. opens /Game/Maps/Primera and removes what it placed last time (tag LethesTerreno);
2. ground layers: imports capas_a.png and capas_b.png (linear, no sRGB, clamped) and builds
   /Game/Terreno/Capas/M_RelieveCapas: the world position gives the texture coordinates of the bake,
   each channel is the weight of a layer and each layer has its preview colour (a placeholder until the
   library material of "material_biblioteca" is chosen on the PC); the relief actor (SM_Castrolandin)
   gets it;
3. plants: one actor with a HierarchicalInstancedStaticMesh per species (and variant, e.g. the stumps of
   the oak), its instances as baked. The mesh is the first of "mallas" that exists: the Fab one
   (/Game/Vegetacion/<species>/SM_<key>, licence in docs/licencias.md), then Xoan's reserve mat
   (/Game/Castro/Vegetacion, tareas-pc 3.14); otherwise an engine shape of its height in its preview colour, and the
   actor's label ends in "_SUSTITUTO" so nobody takes it for the real plant;
4. places: a TargetPoint per site at its work point ("Sitio_<id>") and per agenda place ("Lugar_<id>");
   the paths are in the ground (layer tierra_pisada, 1.5 m around each path) and get a TargetPoint at
   each bend ("Camino_<id>") for the walking of U2;
5. huts: on every building plot (solar) the finished hut of game/Fuentes/Cabanas (D5 pieces, from
   cabanas.ps1), moved a little and turned a little from the plan (Iria: not a grid). They are an editor
   preview of the layout, hidden in the game: in the game the huts are the core's works (their plot, door
   and stage), which the game layer draws;
6. the banks between the plots of Alto do Castro (earth "taludes"): a stretched cube per edge, in one
   instanced actor with an earth colour; and the parapet and the huts of the mother castro, where
   game/Fuentes/AltoDoCastro/manifiesto.json puts them;
6b. a NavMeshBoundsVolume of 300 x 300 m round the croa ("Navegacion_Croa"): there the people of the game
   go round the huts (ALethesPerson; elsewhere they follow the paths). The mesh is built while the game
   runs (Config/DefaultEngine.ini, RuntimeGeneration=Dynamic), so nothing is built here;
6c. the granite rocks of the bake ("rocas": boulders, slabs and broken rock), one instanced actor per group and
   mesh, with the Fab meshes of game/Fuentes/Fab/montaje.json or a flattened engine sphere ("_SUSTITUTO");
7. saves the level and the assets and writes one line: "TERRENO: OK ..." or "TERRENO: ERROR ...".

Fab (decision 0095, tools/unreal/fab_montar.py): every ground layer with its Megascans surface downloaded samples
it (colour, normal, roughness, at the scale of montaje.json and with its UVs turned and warped so that it does not
repeat), the others keep their two shades; every species and rock group takes the meshes found (up to four
variants, the instances shared out among them) before Xoan's own. Nothing of Fab is needed to run.

Only stable names of the Python API (5.x); every call that changed between versions has a fallback,
and what is missing is written to the log rather than guessed. ASCII only in what it writes.
"""
import json
import math
import os
import sys
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import fab_montar  # noqa: E402 - what of Fab is downloaded (tools/unreal/fab_montar.py, game/Fuentes/Fab/montaje.json)
GAME_DIR = os.path.normpath(os.path.join(HERE, "..", ".."))
GAME_DIR = os.path.join(GAME_DIR, "game")
BAKE_DIR = os.path.join(GAME_DIR, "Fuentes", "Terreno")
BAKE = os.path.join(BAKE_DIR, "terreno.json")
ALTO = os.path.join(GAME_DIR, "Fuentes", "AltoDoCastro", "manifiesto.json")
ALTO_DIR = "/Game/Castro/AltoDoCastro"
# Cull distance per plant shape in m (0 = none), hand-written data next to the bake.
CULL = os.path.join(BAKE_DIR, "corte_plantas.json")
# The studio's own plants (tools/unreal/arboles_crear.py), after the ones of the bake ("mallas").
OWN = "/Game/Castro/Arboles/SM_Arbol_%s"
OWN_FIRST = ("tojo", "brezo", "xesta")  # before the reserve mats of Xoan (/Game/Castro), after the final ones (/Game/Vegetacion)
LEVEL = "/Game/Maps/Primera"
LEVEL_FILE = os.path.join(GAME_DIR, "Content", "Maps", "Primera.umap")
LAYER_DIR = "/Game/Terreno/Capas"
MATERIAL = "M_RelieveCapas"
STAND_IN_DIR = "/Game/Terreno/Sustitutos"
HUT_DIR = "/Game/Castro/Cabanas"
HUT_PIECES = ("Postes", "Entramado", "Barro", "Cubierta", "Puerta", "Hogar")
RELIEF_MESH = "SM_Castrolandin"
TAG = "LethesTerreno"
BANK_COLOUR = (96, 74, 52)
# The navigation round the croa (tareas-pc 3.22): centre and size in cm; the volume's brush is a 200 uu cube.
NAV_CENTRE_CM = (0.0, 0.0, 24260.0)
NAV_SIZE_CM = (30000.0, 30000.0, 8000.0)
# The real meshes placed this run (plants of Fab or Xoan, hut pieces), for the Nanite and LOD part of the verdict.
PLACED_MESHES = []
# The ground layers that sample a Fab surface this run (layer_material), for the verdict.
LAYER_FAB = []
LAYER_SEASONS = []   # and which of them take their tone from the day of the year
ROCK_STAND_IN = ("/Engine/BasicShapes/Sphere", (150, 148, 140))   # grey flattened sphere: no rock of Fab downloaded
NAV_BRUSH_CM = 200.0
# Engine shapes for a plant without its mesh: (asset, width / height, pivot at the centre).
STAND_INS = {
    "arbol": ("/Engine/BasicShapes/Cone", 0.45),
    "arbusto": ("/Engine/BasicShapes/Cone", 0.8),
    "mata": ("/Engine/BasicShapes/Sphere", 1.6),
    "helecho": ("/Engine/BasicShapes/Sphere", 1.4),
    "tocon": ("/Engine/BasicShapes/Cylinder", 0.9),
}


class Failure(Exception):
    pass


def log(text):
    unreal.log("Terreno: " + text)


def warn(text):
    unreal.log_warning("Terreno: " + text)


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
        if result:
            log("%s: %s" % (what, label))
            return result
        warn("%s: %s returned %r" % (what, label, result))
    raise Failure("%s: no method worked (see the warnings above)" % what)


def actor_subsystem():
    actors = subsystem("EditorActorSubsystem")
    if actors is not None:
        return actors
    if hasattr(unreal, "EditorLevelLibrary"):
        return unreal.EditorLevelLibrary
    raise Failure("neither EditorActorSubsystem nor EditorLevelLibrary: enable EditorScriptingUtilities")


def editor_world():
    ues = subsystem("UnrealEditorSubsystem")
    attempts = []
    if ues is not None:
        attempts.append(("UnrealEditorSubsystem.get_editor_world", ues.get_editor_world))
    if hasattr(unreal, "EditorLevelLibrary"):
        attempts.append(("EditorLevelLibrary.get_editor_world", unreal.EditorLevelLibrary.get_editor_world))
    return first_working("editor world", attempts)


def open_level():
    if not os.path.isfile(LEVEL_FILE):
        raise Failure("no existe %s: primero primera.ps1" % LEVEL)
    les = subsystem("LevelEditorSubsystem")
    utils = getattr(unreal, "EditorLoadingAndSavingUtils", None)
    attempts = []
    if utils is not None:
        attempts.append(("EditorLoadingAndSavingUtils.load_map", lambda: utils.load_map(LEVEL)))
    if les is not None:
        attempts.append(("LevelEditorSubsystem.load_level", lambda: les.load_level(LEVEL)))
    first_working("open " + LEVEL, attempts)


def has_tag(actor, tag=TAG):
    try:
        return any(str(t) == tag for t in actor.get_editor_property("tags"))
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


def spawn(actors, cls, location, label, rotation=(0.0, 0.0, 0.0)):
    pitch, yaw, roll = rotation
    actor = actors.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    if actor is None:
        raise Failure("could not spawn %s" % cls.__name__)
    actor.set_actor_label(label)
    actor.set_editor_property("tags", [unreal.Name(TAG)])
    return actor


def asset_exists(path):
    try:
        return unreal.EditorAssetLibrary.does_asset_exist(path)
    except Exception:  # noqa: BLE001
        return False


# --- pure geometry (checked in the cloud with a stand-in unreal module) ----------------------------

def stand_in_scale(forma, height_cm):
    """Scale of an engine shape (100 cm across, pivot at its centre) for a plant of this height, and the
    lift of its centre above the ground."""
    _, ratio = STAND_INS.get(forma, STAND_INS["mata"])
    height = max(height_cm, 10.0)
    if forma in ("mata", "helecho"):
        width = height * ratio
        return (width / 100.0, width / 100.0, height / 100.0), height * 0.4
    width = height * ratio
    return (width / 100.0, width / 100.0, height / 100.0), height * 0.5


def bank_transform(stretch, height_cm, width_cm):
    """Location, rotation (pitch, yaw, roll) and scale of the cube of one bank stretch: half buried, so
    that the earth comes out of the slope and not off it."""
    x, y, z, length, yaw10, pitch10 = stretch
    location = (float(x), float(y), float(z) + height_cm * 0.25)
    return location, (pitch10 / 10.0, yaw10 / 10.0, 0.0), (length / 100.0 + width_cm / 200.0, width_cm / 100.0, height_cm / 100.0)


def plot_transform(plot):
    """Where the preview hut of a plot stands: the plot centre with its small shift, its door (+X of the
    pieces) turned to the yaw of the bake (south-east +-20 deg, or down the slope; terreno_horneado.door_yaw)."""
    x, y, z = plot["punto"]
    dx, dy = plot["desvio_cm"]
    return (float(x + dx), float(y + dy), float(z)), (0.0, float(plot["giro_deg"]), 0.0)


def instances(flat):
    for i in range(0, len(flat) - 4, 5):
        yield flat[i:i + 5]


# --- editor work ----------------------------------------------------------------------------------

def import_texture(name, path):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", LAYER_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(LAYER_DIR + "/" + name)
    if texture is None:
        raise Failure("no se importo %s" % path)
    for prop, value in (("srgb", False), ("filter", unreal.TextureFilter.TF_BILINEAR),
                        ("address_x", unreal.TextureAddress.TA_CLAMP), ("address_y", unreal.TextureAddress.TA_CLAMP),
                        ("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP),
                        ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)):
        try:
            texture.set_editor_property(prop, value)
        except Exception as error:  # noqa: BLE001
            warn("%s: cannot set %s (%s)" % (name, prop, error))
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    return texture


def ground_noise():
    """T_RuidoSuelo: three smooth noises that repeat (R, G, B), written here and imported with mips."""
    import random
    import struct
    import zlib
    size = 256
    planes = []
    for plane in range(3):
        draw = random.Random("suelo%d" % plane)
        total = [0.0] * (size * size)
        for cells, weight in ((4, 0.40), (8, 0.28), (16, 0.18), (64, 0.14)):
            knots = [[draw.random() for _ in range(cells)] for _ in range(cells)]
            wide = size // cells
            ease = [(k / float(wide)) ** 2 * (3.0 - 2.0 * k / float(wide)) for k in range(wide)]
            for y in range(size):
                top, low, fy = knots[y // wide], knots[(y // wide + 1) % cells], ease[y % wide]
                for x in range(size):
                    cx, fx = x // wide, ease[x % wide]
                    nx = (cx + 1) % cells
                    a = top[cx] + (top[nx] - top[cx]) * fx
                    b = low[cx] + (low[nx] - low[cx]) * fx
                    total[y * size + x] += weight * (a + (b - a) * fy)
        least, most = min(total), max(total)
        planes.append([int(255.0 * (v - least) / (most - least)) for v in total])
    raw = b"".join(b"\0" + bytes(planes[k][y * size + x] for x in range(size) for k in range(3)) for y in range(size))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    path = os.path.join(GAME_DIR, "Saved", "T_RuidoSuelo.png")
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
    texture = import_texture("T_RuidoSuelo", path)
    for prop, value in (("address_x", unreal.TextureAddress.TA_WRAP), ("address_y", unreal.TextureAddress.TA_WRAP),
                        ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)):
        texture.set_editor_property(prop, value)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    return texture


def fab_layer_code(layer, index):
    """The UV of one ground layer with a Fab surface: turned by its own angle and warped by the wide noise (97 m)
    a third of a tile, so that the copies of the 2 x 2 m scan drift against each other and its grid does not show from
    the gestor's camera. Not by the near noise: its grain of 40 cm drew the grass and the earth in swirls."""
    angle = 0.7 * index + 0.3
    return ("float2 at = P.xy / 100.0 + (Wide.xy - 0.5) * %.3f;\n"
            "return float2(%.5f * at.x - %.5f * at.y, %.5f * at.x + %.5f * at.y) / %.4f;" % (
                0.33 * layer["repeticion_m"], math.cos(angle), math.sin(angle), math.sin(angle), math.cos(angle),
                layer["repeticion_m"]))


def layer_material(bake, textures, fab=None):
    """Base colour = the sum over the layers of weight x colour, the weights read from the bake through the
    world position (u = (X/100 - x0) / W, v = (ynorth + Y/100) / W), and the colour of each layer between its two
    shades of colores_juego.json (on that day of the year: suelo_crear.tone_code) by a noise, with a fine one for the ground at one's feet. The noise also moves the reading of the weights some 3 m, so that the
    edge between two layers is not that of the squares of 4 m of the bake."""
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import arboles_crear
    import suelo_crear as ground
    shades = ground.read_colours()
    path = LAYER_DIR + "/" + MATERIAL
    if asset_exists(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(MATERIAL, LAYER_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("two_sided", True)
    grid = bake["rejilla"]
    width_m = grid["celdas"] * grid["paso_m"]
    pos = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -2000, 0)
    three = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    two = unreal.CustomMaterialOutputType.CMOT_FLOAT2

    def custom(code, inputs, kind, x, y):
        node = mel.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
        node.set_editor_property("code", code)
        node.set_editor_property("output_type", kind)
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        node.set_editor_property("inputs", pins)
        for name, source in inputs.items():
            links.append(mel.connect_material_expressions(source[0], source[1], node, name))
        return node

    links = []

    def read(texture, uvs, x, y):
        sample = mel.create_material_expression(material, unreal.MaterialExpressionTextureSample, x, y)
        sample.set_editor_property("texture", texture)
        try:
            sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        except Exception as error:  # noqa: BLE001
            warn("sampler type of %s (%s)" % (texture.get_name(), error))
        links.append(mel.connect_material_expressions(uvs, "", sample, "UVs"))
        return sample

    noise = ground_noise()
    near = read(noise, custom(ground.NEAR_UV, {"P": (pos, "")}, two, -1700, 400), -1400, 400)
    wide = read(noise, custom(ground.WIDE_UV, {"P": (pos, "")}, two, -1700, 700), -1400, 700)
    fine = read(noise, custom("return P.xy / 310.0;", {"P": (pos, "")}, two, -1700, 1000), -1400, 1000)
    grain = read(noise, custom("return float2(P.x * 0.6 + P.y * 0.8, P.y * 0.6 - P.x * 0.8) / 74.0;", {"P": (pos, "")}, two, -1700, 1300), -1400, 1300)
    where = custom("float2 at = P.xy / 100.0 + (Near.xy - 0.5) * 9.0;\nreturn float2((at.x - %.4f) / %.4f, (%.4f + at.y) / %.4f);"
                   % (grid["x0_m"], width_m, grid["y_norte_m"], width_m), {"P": (pos, ""), "Near": (near, "RGB")}, two, -1150, 0)
    samples = dict((name, read(texture, where, -900, -300 + 400 * i)) for i, (name, texture) in enumerate(sorted(textures.items())))
    today = mel.create_material_expression(material, unreal.MaterialExpressionCollectionParameter, -900, 900)
    today.set_editor_property("collection", arboles_crear.season_collection())
    today.set_editor_property("parameter_name", arboles_crear.DAY)
    fab = dict((k, v) for k, v in (fab or {}).items() if v)
    with_normals = os.environ.get("LETHES_FAB_NORMALES", "1") != "0"   # 0: lighter for the laptop if it crawls
    fab_inputs = {}
    for i, layer in enumerate(bake["capas"]):
        look = fab.get(layer["capa"])
        if not look:
            continue
        tag = "F%d" % i
        uvs = custom(fab_layer_code(look, i), {"P": (pos, ""), "Wide": (wide, "RGB")}, two, -1700, 1300 + 500 * i)
        for role, pin in (("base", "C"), ("normal", "N"), ("packed", "R")):
            if role not in look["texturas"] or (role == "normal" and not with_normals):
                continue
            path, channel_index = look["texturas"][role]
            texture = unreal.load_asset(path)
            if texture is None:
                warn("Fab texture %s not found" % path)
                continue
            sample = mel.create_material_expression(material, unreal.MaterialExpressionTextureSample, -1400, 1300 + 500 * i + 150 * (len(fab_inputs) % 3))
            sample.set_editor_property("texture", texture)
            kind = fab_montar.sampler_for(texture.get_editor_property("compression_settings"), texture.get_editor_property("srgb"))
            sample.set_editor_property("sampler_type", getattr(unreal.MaterialSamplerType, kind))
            try:   # shared samplers: seven layers of three textures go past the 16 samplers of DirectX 11
                sample.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
            except Exception as error:  # noqa: BLE001
                warn("shared sampler for %s (%s)" % (path, error))
            links.append(mel.connect_material_expressions(uvs, "", sample, "UVs"))
            fab_inputs[tag + pin] = (sample, "RGB" if pin != "R" else "RGBA"[channel_index if channel_index is not None else 0])
    for sample in samples.values():
        try:
            sample.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS)
        except Exception:  # noqa: BLE001
            pass
    code = ground.MIX + ["float3 sum = 0;", "float3 got = 0;", "float2 bend = 0;", "float rough = 0;", "float all = 0.0001;", "float w;",
                         "float under = %s;" % ground.UNDER, "float close = 1.0 - smoothstep(600.0, 2200.0, distance(P, Eyes));",
                         "float3 photo;", "float far = 0.85 * smoothstep(1500.0, 6000.0, distance(P, Eyes));"]   # from afar the copies of a photo draw rows
    channel = {"R": "r", "G": "g", "B": "b", "A": "a"}
    for i, layer in enumerate(bake["capas"]):
        # The square of the weight: the layer that wins shows itself, without a wide blur between two.
        name, tag = layer["capa"], "F%d" % i
        code.append("w = %s.%s; w *= w; all += w;" % (layer["textura"], channel[layer["canal"]]))
        shade = "under" if name in ("hierba", "brezal") else "1.0"
        average = fab_montar.average_colour(fab[name]["texturas"]["base"][0]) if tag + "C" in fab_inputs else None
        if tag + "C" not in fab_inputs:
            code += ground.tone_code(name, shades)
            code.append("sum += w * %s * %s; rough += w * 0.95;" % (ground.mixed(name), shade))
            continue
        code.append("photo = %sC;" % tag if average is None else "photo = lerp(%sC, float3(%.5f, %.5f, %.5f), far);" % ((tag,) + average))
        if name in shades.get("estaciones", {}) and average:
            # What lives keeps its tone of the day of the year (colores_juego.json, seen by Iria): the scan gives the
            # detail, its colour over its own average; and the grass at one's feet, of the same tones, goes with it.
            code += ground.tone_code(name, shades)
            code.append("got += w * %s * min(photo / float3(%.5f, %.5f, %.5f), 2.5) * %s;" % ((ground.mixed(name),) + average + (shade,)))
            LAYER_SEASONS.append(name)
        else:
            code.append("got += w * photo * float3(%.4f, %.4f, %.4f) * (0.85 + 0.3 * t) * %s;" % (tuple(fab[name]["tinte"]) + (shade,)))
        if tag + "N" in fab_inputs:
            code.append("bend += w * (1.0 - far) * %sN.xy;" % tag)
        code.append(("rough += w * %sR;" % tag) if tag + "R" in fab_inputs else "rough += w * 0.95;")
    colour_code = code + ["return (sum * (0.72 + 0.56 * (0.6 * Fine.r + 0.4 * Fine.b)) * (1.0 + close * (0.9 * (Grain.g - 0.5) + 0.7 * (Grain.b - 0.5) * Fine.g)) + got) / all * %s;" % ground.SHADE]
    inputs = {"Near": (near, "RGB"), "Wide": (wide, "RGB"), "Fine": (fine, "RGB"), "Today": (today, ""), "Grain": (grain, "RGB"), "P": (pos, ""),
              "Eyes": (mel.create_material_expression(material, unreal.MaterialExpressionCameraPositionWS, -900, 1000), "")}
    inputs.update((name, (sample, "RGBA")) for name, sample in samples.items())
    inputs.update(fab_inputs)
    total = custom("\n".join(colour_code), inputs, three, -500, 0)
    links.append(mel.connect_material_property(total, "", unreal.MaterialProperty.MP_BASE_COLOR))
    one = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    rough = custom("\n".join(code + ["return rough / all;"]), inputs, one, -500, 400)
    links.append(mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS))
    if any(k.endswith("N") for k in fab_inputs):
        # The scans' normals bend the relief's own (world space; the UVs are the world X and Y, so the tangent X is
        # east and Y south: an approximation that is good on the gentle slopes of the croa and the fields).
        normal_inputs = dict(inputs)
        normal_inputs["VN"] = (mel.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -800, 800), "")
        bent = custom("\n".join(code + ["return normalize(VN + float3(bend / all, 0.0));"]), normal_inputs, three, -500, 800)
        material.set_editor_property("tangent_space_normal", False)
        links.append(mel.connect_material_property(bent, "", unreal.MaterialProperty.MP_NORMAL))
    LAYER_FAB[:] = sorted(layer["capa"] for i, layer in enumerate(bake["capas"]) if "F%dC" % i in fab_inputs)
    if not all(links):
        raise Failure("una conexion del material de capas fallo (%d de %d)" % (sum(1 for k in links if k), len(links)))
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def relief_actor(actors):
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, unreal.StaticMeshActor):
            continue
        try:
            mesh = actor.static_mesh_component.get_editor_property("static_mesh")
        except Exception:  # noqa: BLE001
            continue
        if mesh is not None and mesh.get_name() == RELIEF_MESH:
            return actor
    raise Failure("no hay actor con %s en el nivel: primero primera.ps1" % RELIEF_MESH)


def allow_use(material, usage):
    """Usage flag of a base material, saved with it: the game cannot add it by itself and draws the default grey."""
    value = getattr(unreal.MaterialUsage, usage)
    mel = unreal.MaterialEditingLibrary
    if hasattr(mel, "set_base_material_usage"):
        mel.set_base_material_usage(material, value)
    else:
        mel.set_material_usage(material, value)


def colour_material(name, rgb):
    """A plain instance-free material of one colour (stand-ins and banks): MAT_<name>."""
    path = STAND_IN_DIR + "/M_" + name
    if asset_exists(path):
        material = unreal.load_asset(path)     # one of an earlier run may lack the usage flag
        allow_use(material, "MATUSAGE_INSTANCED_STATIC_MESHES")
        unreal.MaterialEditingLibrary.recompile_material(material)
        unreal.EditorAssetLibrary.save_loaded_asset(material, False)
        return material
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset("M_" + name, STAND_IN_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    colour = mel.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 0)
    r, g, b = (c / 255.0 for c in rgb)
    colour.set_editor_property("constant", unreal.LinearColor(r ** 2.2, g ** 2.2, b ** 2.2, 1.0))
    mel.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
    allow_use(material, "MATUSAGE_INSTANCED_STATIC_MESHES")
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def add_instanced(actor, mesh, material):
    """A HierarchicalInstancedStaticMeshComponent on an empty actor: the subobject subsystem (5.1+), then
    the older add_component of the actor."""
    def by_subobjects():
        sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        handles = sds.k2_gather_subobject_data_for_instance(actor)
        params = unreal.AddNewSubobjectParams(parent_handle=handles[0],
                                              new_class=unreal.HierarchicalInstancedStaticMeshComponent)
        handle, fail = sds.add_new_subobject(params)
        if not fail.is_empty():
            raise Failure(str(fail))
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        return unreal.SubobjectDataBlueprintFunctionLibrary.get_object(data)

    def by_add_component():
        return actor.add_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent, False,
                                            unreal.Transform(), False)

    component = first_working("instanced component", [("SubobjectDataSubsystem", by_subobjects),
                                                      ("add_component_by_class", by_add_component)])
    component.set_static_mesh(mesh)
    if material is not None:
        component.set_material(0, material)
    try:
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    except Exception as error:  # noqa: BLE001
        warn("collision of %s (%s)" % (actor.get_actor_label(), error))
    return component


def add_transforms(component, transforms):
    """Adds in blocks (world space), with add_instances (5.x) or one by one."""
    for start in range(0, len(transforms), 5000):
        block = transforms[start:start + 5000]
        try:
            component.add_instances(block, False, True)
        except Exception:  # noqa: BLE001 - older signature
            for t in block:
                component.add_instance(t)


def draw_path(mesh):
    """How a mesh is drawn without Nanite (decision 0090: the laptop runs -dx11 and r.Nanite 0).

    Returns (nanite, lods): Nanite on or off and the number of LODs. A Nanite mesh is drawn from its fallback
    mesh where Nanite is off (one coarse mesh, no LOD chain); a mesh without Nanite uses its LODs. Nothing here
    changes the mesh: everything stays ready for Nanite on the PC (0090 point 3).
    """
    nanite = False
    try:
        nanite = bool(mesh.get_editor_property("nanite_settings").get_editor_property("enabled"))
    except Exception:  # noqa: BLE001 - engines without Nanite
        pass
    lods = 0
    try:
        lods = int(mesh.get_num_lods())
    except Exception:  # noqa: BLE001
        try:
            lods = int(unreal.EditorStaticMeshLibrary.get_lod_count(mesh))
        except Exception:  # noqa: BLE001
            lods = 0
    return nanite, lods


def draw_paths_line(meshes):
    """One part of the verdict: how many real meshes have Nanite, and the ones with a single LOD and no Nanite."""
    with_nanite, single = [], []
    for name, mesh in meshes:
        nanite, lods = draw_path(mesh)
        log("%s: Nanite %s, %d LOD" % (name, "ON" if nanite else "off", lods))
        if nanite:
            with_nanite.append(name)
        elif lods <= 1:
            single.append(name)
    return "sin Nanite: %d con Nanite (malla de reserva), %d sin LOD (%s)" % (
        len(with_nanite), len(single), ", ".join(single) or "ninguna")


def instanced_group(actors, label, mesh, material, transforms, metres, first_lod=0):
    """One actor with a HISM of these instances, cut (dissolved) at this distance if not 0. first_lod ("lod_desde" of
    montaje.json): the trees made for Nanite have hundreds of thousands of triangles in their first LODs (0090)."""
    actor = spawn(actors, unreal.Actor, (0.0, 0.0, 0.0), label)
    component = add_instanced(actor, mesh, material)
    if first_lod and not draw_path(mesh)[0]:
        component.set_editor_property("override_min_lod", True)
        component.set_editor_property("min_lod", first_lod)
    if metres > 0:
        # Fade starts at 80 % so the cut is a dissolve, not a pop (needs the material's dither on real meshes).
        try:
            component.set_cull_distances(int(metres * 80), int(metres * 100))
        except Exception as error:  # noqa: BLE001
            warn("cull distance of %s (%s)" % (label, error))
    add_transforms(component, transforms)


def share_out(rows, variants):
    """The instances shared out among the variants of a mesh, by their place in the bake (always the same)."""
    return [[row for k, row in enumerate(rows) if k % variants == v] for v in range(variants)]


def place_plants(actors, bake, cull, fab=None):
    placed, stand_ins, groups = 0, [], 0
    fab = fab or {}
    for key, group in sorted(bake["plantas"]["especies"].items()):
        found_fab = (fab.get(key) or {}).get("mallas", [])
        given = group.get("mallas", []) + [OWN % key]
        if key in OWN_FIRST:
            given.sort(key=lambda path: (not path.startswith("/Game/Vegetacion/"), path != OWN % key))
        found = found_fab + [path for path in given if asset_exists(path)]
        real = bool(found)
        rows = list(instances(group["instancias"]))
        variants = found_fab if found_fab else found[:1]
        if not real:
            shape, _ = STAND_INS.get(group["forma"], STAND_INS["mata"])
            mesh, material = unreal.load_asset(shape), colour_material("Planta_" + key, group["color_previa"])
            stand_ins.append(key)
            transforms = []
            for x, y, z, height, yaw in rows:
                scale, lift = stand_in_scale(group["forma"], height)
                transforms.append(unreal.Transform(unreal.Vector(x, y, z + lift), unreal.Rotator(0.0, 0.0, yaw), unreal.Vector(*scale)))
            instanced_group(actors, "Veg_" + key + "_SUSTITUTO", mesh, material, transforms, cull.get(group["forma"], 0))
            placed += len(transforms)
            groups += 1
            continue
        for v, (mesh_path, part) in enumerate(zip(variants, share_out(rows, len(variants)))):
            mesh = unreal.load_asset(mesh_path)
            PLACED_MESHES.append((key if len(variants) == 1 else "%s_%d" % (key, v + 1), mesh))
            bounds = mesh.get_bounding_box()
            mesh_height = max(bounds.max.z - bounds.min.z, 1.0)
            transforms = []
            for x, y, z, height, yaw in part:
                k = height / mesh_height
                transforms.append(unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(0.0, 0.0, yaw), unreal.Vector(k, k, k)))
            label = "Veg_" + key + ("_Fab" if found_fab else "") + ("" if len(variants) == 1 else "_%d" % (v + 1))
            instanced_group(actors, label, mesh, None, transforms, cull.get(group["forma"], 0),
                            (fab.get(key) or {}).get("lod_desde", 0) if found_fab else 0)
            placed += len(transforms)
            groups += 1
    return placed, groups, stand_ins


def rock_transform(row, mesh_size):
    """A rock of the bake ([X, Y, Z, size_cm, yaw]) on a mesh of this size (cm): sunk a fifth into the ground, so
    that it comes out of the slope and does not sit on it."""
    x, y, z, size, yaw = row
    k = size / max(mesh_size, 1.0)
    return (float(x), float(y), float(z) - size * 0.2), float(yaw), k


def place_rocks(actors, bake, cull, fab=None):
    """The granite of the bake (boulders, slabs, broken rock) with the Fab meshes found, or a flattened grey sphere."""
    placed, stand_ins = 0, []
    fab = fab or {}
    metres = cull.get("roca", 0)
    for name, group in sorted(bake.get("rocas", {}).get("grupos", {}).items()):
        rows = list(instances(group["instancias"]))
        meshes = (fab.get(name) or {}).get("mallas", [])
        if not meshes:
            shape, rgb = ROCK_STAND_IN
            mesh, material = unreal.load_asset(shape), colour_material("Roca", rgb)
            flat = 0.35 if name == "losa" else 0.6
            transforms = [unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(0.0, 0.0, yaw),
                                           unreal.Vector(k, k * 0.8, k * flat))
                          for (x, y, z), yaw, k in (rock_transform(row, 100.0) for row in rows)]
            instanced_group(actors, "Rocas_%s_SUSTITUTO" % name, mesh, material, transforms, metres)
            stand_ins.append(name)
            placed += len(transforms)
            continue
        for v, (mesh_path, part) in enumerate(zip(meshes, share_out(rows, len(meshes)))):
            mesh = unreal.load_asset(mesh_path)
            PLACED_MESHES.append(("roca %s %d" % (name, v + 1), mesh))
            bounds = mesh.get_bounding_box()
            size = max(bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y, 1.0)
            transforms = [unreal.Transform(unreal.Vector(*at), unreal.Rotator(0.0, 0.0, yaw), unreal.Vector(k, k, k))
                          for at, yaw, k in (rock_transform(row, size) for row in part)]
            own = fab[name].get("materiales", [])
            own = own[v] if v < len(own) and asset_exists(own[v]) else None
            instanced_group(actors, "Rocas_%s_Fab_%d" % (name, v + 1), mesh, unreal.load_asset(own) if own else None, transforms, metres)
            placed += len(transforms)
    return placed, stand_ins


def place_points(actors, bake):
    n = 0
    for site in bake["sitios"]:
        label = ("Sitio_" + site["sitio"]) if site["sitio"] else ("Lugar_" + site["lugar"])
        spawn(actors, unreal.TargetPoint, site["punto_trabajo"], label)
        n += 1
    bends = 0
    for path in bake["caminos"]:
        for i, p in enumerate(path["puntos"]):
            spawn(actors, unreal.TargetPoint, p, "Camino_%s_%02d" % (path["id"], i))
            bends += 1
    return n, bends


def place_huts(actors, bake):
    meshes = []
    for piece in HUT_PIECES:
        path = "%s/SM_Vivienda_D5_%s" % (HUT_DIR, piece)
        if not asset_exists(path):
            warn("no existe %s: primero cabanas.ps1 (las cabanas no se ponen)" % path)
            return 0, False
        meshes.append(unreal.load_asset(path))
    PLACED_MESHES.extend(("cabana " + piece, mesh) for piece, mesh in zip(HUT_PIECES, meshes))
    placed = 0
    for plot in bake["solares"]:
        location, rotation = plot_transform(plot)
        for piece, mesh in zip(HUT_PIECES, meshes):
            actor = spawn(actors, unreal.StaticMeshActor, location, "Cabana_%s_%s" % (plot["solar"], piece), rotation)
            actor.static_mesh_component.set_static_mesh(mesh)
            try:
                actor.set_actor_hidden_in_game(True)   # an editor preview: the game draws the core's works
            except Exception:  # noqa: BLE001
                actor.set_editor_property("hidden", True)
        placed += 1
    return placed, True


def place_banks(actors, bake):
    banks = bake["lindes_alto"]
    mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
    actor = spawn(actors, unreal.Actor, (0.0, 0.0, 0.0), "Lindes_AltoDoCastro")
    component = add_instanced(actor, mesh, colour_material("Talud", BANK_COLOUR))
    transforms = []
    for stretch in banks["tramos"]:
        location, (pitch, yaw, roll), scale = bank_transform(stretch, banks["alto_cm"], banks["ancho_cm"])
        transforms.append(unreal.Transform(unreal.Vector(*location), unreal.Rotator(roll, pitch, yaw), unreal.Vector(*scale)))
    add_transforms(component, transforms)
    return len(transforms)


def place_alto(actors):
    """The mother castro (parapet and huts) where the "colocacion" of its manifest puts each piece; the smokes
    are drawn by the game (ALethesSmoke)."""
    with open(ALTO, encoding="utf-8") as f:
        rows = json.load(f)["colocacion"]
    placed = 0
    for row in rows:
        path = "%s/%s" % (ALTO_DIR, row["pieza"])
        if not asset_exists(path):
            warn("no existe %s: primero cabanas.ps1 (Alto do Castro, sin esa pieza)" % path)
            continue
        mesh = unreal.load_asset(path)
        actor = spawn(actors, unreal.StaticMeshActor, (row["x_cm"], row["y_cm"], row["z_cm"]),
                      "Alto_%s" % row.get("casa", "Parapeto"), (0.0, row["yaw"], 0.0))
        actor.static_mesh_component.set_static_mesh(mesh)
        if all(mesh is not known for _, known in PLACED_MESHES):
            PLACED_MESHES.append((row["pieza"], mesh))
        placed += 1
    return placed, len(rows)


def place_navigation(actors):
    """The NavMeshBoundsVolume round the croa; returns its size in metres as text, or why it is missing.
    Never fails the run: without it the people follow the paths of the data (ALethesPerson)."""
    try:
        volume = spawn(actors, unreal.NavMeshBoundsVolume, NAV_CENTRE_CM, "Navegacion_Croa")
        volume.set_actor_scale3d(unreal.Vector(*(size / NAV_BRUSH_CM for size in NAV_SIZE_CM)))
        bounds = volume.get_actor_bounds(False)
        extent = bounds[1]
        if extent.x < 1.0 or extent.y < 1.0:
            warn("Navegacion_Croa without a shape (the brush of the volume is empty): no navigation mesh")
            return "sin forma"
        return "%d x %d x %d m" % (round(extent.x / 50.0), round(extent.y / 50.0), round(extent.z / 50.0))
    except Exception as error:  # noqa: BLE001
        warn("no NavMeshBoundsVolume: %s" % error)
        return "sin volumen"


def main():
    if not os.path.isfile(BAKE):
        raise Failure("no existe %s: python3 tools/unreal/terreno_horneado.py" % BAKE)
    with open(BAKE, encoding="utf-8") as f:
        bake = json.load(f)
    del PLACED_MESHES[:]
    actors = actor_subsystem()
    open_level()
    clear_previous(actors)
    textures = {name: import_texture("T_" + name.capitalize(), os.path.join(BAKE_DIR, name + ".png"))
                for name in ("capas_a", "capas_b")}
    try:
        fab = fab_montar.resolve()
    except Exception:  # noqa: BLE001 - without Fab the level is dressed as before
        warn("Fab: could not look for what is downloaded:\n%s" % traceback.format_exc())
        fab = {}
    material = layer_material(bake, textures, fab.get("capas"))
    relief = relief_actor(actors)
    relief.static_mesh_component.set_material(0, material)
    if not os.path.isfile(CULL):
        raise Failure("no existe %s" % CULL)
    with open(CULL, encoding="utf-8") as f:
        cull = json.load(f)["corte_m"]
    plants, groups, stand_ins = place_plants(actors, bake, cull, fab.get("especies"))
    rocks, rock_stand_ins = place_rocks(actors, bake, cull, fab.get("rocas"))
    cull_line = ", ".join("%s %s" % (k, ("%d m" % v) if v else "sin corte") for k, v in sorted(cull.items()))
    points, bends = place_points(actors, bake)
    huts, huts_ok = place_huts(actors, bake)
    banks = place_banks(actors, bake)
    alto, alto_rows = place_alto(actors)
    navigation = place_navigation(actors)
    world = editor_world()
    saved = first_working("save " + LEVEL, [
        ("EditorLoadingAndSavingUtils.save_map", lambda: unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL)),
        ("LevelEditorSubsystem.save_current_level", lambda: subsystem("LevelEditorSubsystem").save_current_level())])
    unreal.EditorAssetLibrary.save_directory(LAYER_DIR, True, True)
    unreal.EditorAssetLibrary.save_directory(STAND_IN_DIR, True, True)
    problems = [] if huts_ok else ["cabanas sin importar (cabanas.ps1)"]
    if alto < alto_rows:
        problems.append("Alto do Castro sin importar (cabanas.ps1)")
    fab_line = ("Fab: capas %s; especies %s; rocas %s" % (
        ", ".join(LAYER_FAB) or "ninguna",
        ", ".join(k for k, v in sorted(fab.get("especies", {}).items()) if v) or "ninguna",
        ", ".join(k for k, v in sorted(fab.get("rocas", {}).items()) if v) or "ninguna")) if fab else "Fab: sin mirar"
    summary = ("capas %d en %s; plantas %d en %d grupos (sustitutos: %s); rocas %d (sustitutos: %s); sitios y lugares %d, "
               "recodos de camino %d; corte de plantas: %s; cabanas de vista previa %d; lindes %d tramos; Alto do Castro %d de %d "
               "piezas; navegacion %s; %s; %s; guardado %s" % (
                   len(bake["capas"]), MATERIAL, plants, groups, ", ".join(stand_ins) or "ninguno", rocks,
                   ", ".join(rock_stand_ins) or "ninguno", points, bends, cull_line, huts, banks, alto, alto_rows,
                   navigation, fab_line, draw_paths_line(PLACED_MESHES), bool(saved)))
    if problems:
        raise Failure(summary + "; " + "; ".join(problems))
    unreal.log("TERRENO: OK " + summary)


def run():
    try:
        main()
    except Failure as error:
        unreal.log_error("TERRENO: ERROR %s" % error)
    except Exception:  # noqa: BLE001 - always end with the verdict line
        unreal.log_error("TERRENO: ERROR excepcion de Python:\n%s" % traceback.format_exc())
    if os.environ.get("LETHES_SALIR") == "1":
        unreal.SystemLibrary.quit_editor()


if __name__ != "terreno_nivel_prueba":
    run()
