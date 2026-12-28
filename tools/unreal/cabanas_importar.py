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

The objects of daily life (game/Fuentes/Objetos, tools/render/objetos_juego.py: quern, loom, pottery, sickle,
axe, baskets and hides) come like the huts, into /Game/Castro/Objetos; the tools held in the hand have no
collision and their pivot is the grip ("pivote" in the manifest). The hand tools of the first person
(game/Fuentes/Herramientas, tools/render/herramientas_juego.py; docs/tareas-pc.md 3.31) come the same way into
/Game/Castro/Herramientas, without collision; every "agarres" of their manifest must end up as a static mesh socket
(the FBX brings SOCKET_<name> empties; any socket missing after the import is made from "unreal" of the manifest).
The insides of the huts (game/Fuentes/Interiores, tools/render/interiores_juego.py; docs/tareas-pc.md 3.32) come the
same way into /Game/Castro/Interiores (collision only on the bench, "colision" of the manifest); where each piece and
object goes is the "distribucion" of their manifest, which this script does not place.

The livestock (game/Fuentes/Animales, tools/render/animales_juego.py; docs/tareas-pc.md 3.20) are skeletal meshes:
for every skeleton of its manifest ("esqueletos") the first mesh is imported as /Game/Castro/Animales/SK_<name>
and makes the skeleton (SK_<name>_Skeleton) and its physics asset; the other meshes of that skeleton (the ram
with the sheep) reuse it; LOD1 and LOD2 come in with SkeletalMeshEditorSubsystem.import_lod; then every
animation A_<skeleton>_<name> is imported on that skeleton (in place, no root motion; "bucle" sets Loop). Their
material is M_Lethes_Animal (used with skeletal meshes): mix(Color, ColorClaro, B) * (1 - 0.65 R), mud by G; one
instance per coat of the manifest (MI_<species>_Capa<n>, the first one on the mesh) and MI_animal_<slot> for
horn, hoof and the wet parts. The verdict line adds "Animales: ...". Checks: box (3 cm), LOD count, slots and
the length of every animation (half a frame).

The heaps by steps (game/Fuentes/Montones, tools/render/montones_juego.py) come like the huts, into
/Game/Castro/Montones; their manifest also has "escalones" (which piece for how many loads of the core), checked
here and counted in the verdict line. The fields (game/Fuentes/Campos, tools/render/campos_juego.py;
docs/tareas-pc.md 3.22) come into /Game/Castro/Campos: crop tiles, soil, sheaves, boundaries and the parcels;
their slots listed in "maestro_cultivo" get MI_<slot> of M_Lethes_Cultivo (two-sided: Madurez, Lluvia, Cubierta,
ColorVerde, ColorMaduro, ColorSeco, ColorSuelo, Aspereza), and no field piece has collision ("colision": false).

The sites of the huts (game/Fuentes/Solares, tools/render/solares_juego.py; docs/tareas-pc.md 3.30) come like the huts
into /Game/Castro/Solares, with M_Lethes_Fantasma (the hut that is not there yet) and the furrow of the wall as a decal;
the footprints of a theft (game/Fuentes/Huellas, 3.29) are only textures and decal materials, in /Game/Castro/Huellas.

Only stable names of the Python API (5.x); every call that changed between versions has a fallback,
and what is missing is written to the log rather than guessed. ASCII only in what it writes.
"""
import json
import os
import sys
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game"))
# (source folder, destination): the huts (cabanas_juego.py) and the shrubs of the monte (matas_juego.py)
SETS = ((os.path.join(GAME_DIR, "Fuentes", "Cabanas"), "/Game/Castro/Cabanas"),
        (os.path.join(GAME_DIR, "Fuentes", "Vegetacion"), "/Game/Castro/Vegetacion"),
        (os.path.join(GAME_DIR, "Fuentes", "AltoDoCastro"), "/Game/Castro/AltoDoCastro"),
        (os.path.join(GAME_DIR, "Fuentes", "Objetos"), "/Game/Castro/Objetos"),
        (os.path.join(GAME_DIR, "Fuentes", "Herramientas"), "/Game/Castro/Herramientas"),
        (os.path.join(GAME_DIR, "Fuentes", "Interiores"), "/Game/Castro/Interiores"),
        (os.path.join(GAME_DIR, "Fuentes", "Montones"), "/Game/Castro/Montones"),
        (os.path.join(GAME_DIR, "Fuentes", "Campos"), "/Game/Castro/Campos"),
        (os.path.join(GAME_DIR, "Fuentes", "Solares"), "/Game/Castro/Solares"))
PRINTS = (os.path.join(GAME_DIR, "Fuentes", "Huellas"), "/Game/Castro/Huellas")
ANIMALS = (os.path.join(GAME_DIR, "Fuentes", "Animales"), "/Game/Castro/Animales")
SOURCE_DIR, DEST = SETS[0]
MANIFEST = os.path.join(SOURCE_DIR, "manifiesto.json")
TEMP = DEST + "/_LOD"
MATERIALS = "/Game/Castro/Materiales"
MASTER = "M_Lethes_Canales"
IMPOSTOR = "M_Lethes_Impostor"
ANIMAL = "M_Lethes_Animal"
CROP = "M_Lethes_Cultivo"
INSIDE = "M_Lethes_Interior"
GHOST = "M_Lethes_Fantasma"
PRINT = "M_Lethes_Huella"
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
    # tools/render/animales_juego.py SLOTS (roughness; the colours of the animals come from the manifest)
    "pelo": ((0.06, 0.03, 0.015), 0.85), "lana": ((0.075, 0.045, 0.028), 0.95), "cuerno": ((0.30, 0.26, 0.20), 0.55),
    "pezuna": ((0.03, 0.025, 0.02), 0.6), "mucosa": ((0.02, 0.015, 0.012), 0.3),
    # tools/render/objetos_juego.py OBJ_SLOTS
    "ceramica": ((0.035, 0.030, 0.025), 0.6), "barro_cocido": ((0.22, 0.12, 0.06), 0.9),
    "hierro": ((0.035, 0.033, 0.032), 0.5), "cesteria": ((0.27, 0.175, 0.085), 0.85),
    # tools/render/herramientas_juego.py (bronze hilt and sheath fittings of the dagger)
    "bronce": ((0.30, 0.20, 0.08), 0.45),
    "cuero": ((0.105, 0.048, 0.022), 0.7), "madera_mango": ((0.20, 0.11, 0.05), 0.6), "piel": ((0.12, 0.08, 0.05), 0.95), "lana_tejida": ((0.30, 0.25, 0.17), 0.95),
    # tools/render/interiores_juego.py INT_SLOTS ("brasas" also needs its emissive: docs/tareas-pc.md 3.32)
    "suelo": ((0.115, 0.085, 0.06), 0.9), "ceniza": ((0.30, 0.29, 0.27), 1.0), "brasas": ((0.02, 0.015, 0.012), 0.8),
    "helecho": ((0.16, 0.095, 0.045), 0.95), "lana_manta": ((0.075, 0.062, 0.05), 0.95),
    "hollin": ((0.012, 0.010, 0.009), 0.4), "carne": ((0.09, 0.035, 0.02), 0.55), "hierbas": ((0.10, 0.10, 0.05), 0.9),
    "cuerda": ((0.13, 0.10, 0.065), 0.9),
    # tools/render/solares_juego.py (the game gives "cordel" the colour of the state of the site: LethesSites.cpp)
    "cordel": ((0.32, 0.25, 0.15), 0.9), "ramo": ((0.06, 0.11, 0.03), 0.75),
    # tools/render/campos_juego.py CROP_SLOTS (roughness; the colours come from "maestro_cultivo" of the manifest)
    "tierra_labor": ((0.11, 0.08, 0.055), 0.95), "maleza": ((0.05, 0.08, 0.03), 0.85),
    "flor_haba": ((0.62, 0.62, 0.58), 0.6), "flor_guisante": ((0.58, 0.52, 0.62), 0.6),
    # tools/render/montones_juego.py (the pale end grain of the woodpile) and escenas_juego.py (the grain of the full basket)
    "testa": ((0.58, 0.43, 0.25), 0.85), "grano": ((0.36, 0.26, 0.12), 0.8),
}
# The slots of the insides of the huts that need more than the master (docs/tareas-pc.md 3.32), M_Lethes_Interior:
# "joven" is the slot with Edad 0 (the first year), SLOT_LOOK with Edad 1 (colour, roughness, share of the soot R);
# "brillo", the glow of the embers (the game sets it by the state of the light); "g", the colour of G (ash).
INSIDE_LOOK = {
    "suelo": {"joven": ((0.115, 0.085, 0.06), 0.95, 0.35), "g": (0.30, 0.29, 0.27)},
    "hollin": {"joven": ((0.085, 0.06, 0.042), 0.95, 0.35)},
    "brasas": {"brillo": 2.0, "g": (0.30, 0.29, 0.27)},
    "helecho": {}, "lana_manta": {},
}
EMBER = (1.0, 0.24, 0.035)
FLOWER_COLOUR = {"tojo": (0.75, 0.52, 0.03), "xesta": (0.80, 0.66, 0.06), "brezo": (0.42, 0.13, 0.30)}
NO_COLLISION = ("_Cubierta", "_Puerta", "_Hogar", "Monton_Brezo", "Abrigo_Ramas", "SM_Tojo", "SM_Xesta", "SM_Brezo",
                "SM_Hoz", "SM_Hacha", "SM_Molino_Mano", "SM_Cuenco", "SM_Olla", "SM_Piel_Lecho", "SM_Herr_",
                "SM_Solar_", "SM_Fantasma_")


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


def allow_use(material, usage):
    """Usage flag of a base material, saved with it: the game cannot add it by itself and draws the default grey."""
    value = getattr(unreal.MaterialUsage, usage)
    mel = unreal.MaterialEditingLibrary
    if hasattr(mel, "set_base_material_usage"):
        mel.set_base_material_usage(material, value)
    else:
        mel.set_material_usage(material, value)


# The grain of each surface, from UV0 (metres; on a post or a branch V goes along it): how many ridges in a metre across
# and along, how much they change the colour and how deep they look. A colour below 0: not a grain but a weave of withies,
# that many uprights in a metre round it and that many rows in a metre up.
GRAIN = {
    "madera_mango": (70.0, 4.0, 0.45, 0.25),
    "madera": (55.0, 3.0, 0.55, 0.5), "corteza": (46.0, 5.0, 0.45, 0.9), "varas": (70.0, 5.0, 0.6, 0.4), "barro": (11.0, 13.0, 0.4, 0.5),
    "cubierta": (85.0, 5.0, 1.0, 0.9), "paja_vieja": (85.0, 5.0, 0.9, 0.9), "piedra": (42.0, 38.0, 0.35, 0.6), "tierra": (17.0, 15.0, 0.6, 0.7),
    "ramaje": (60.0, 8.0, 0.5, 0.7), "cesped": (45.0, 30.0, 0.9, 0.9), "cesteria": (21.0, 105.0, -0.9, 0.9), "cuerda": (90.0, 40.0, 0.5, 0.5),
    "lana_tejida": (170.0, 150.0, 0.35, 0.3), "piel": (90.0, 30.0, 0.5, 0.4), "cuero": (30.0, 26.0, 0.3, 0.2),
    "pelo": (26.0, 75.0, 0.45, 0.25), "lana": (34.0, 38.0, 0.75, 1.0),
}
GRAIN_CODE = """
#define CELL(I) frac(sin(dot((I) - 289.0 * floor((I) / 289.0), float2(12.9898, 78.233))) * 4375.8545)
float seen = saturate(1.5 - max(fwidth(UV.x) * Grano.x, fwidth(UV.y) * Grano.y));
float h[3];
if (Grano.z < 0.0)
{
    for (int w = 0; w < 3; ++w)
    {
        float2 q = UV * Grano.xy + float2(w == 1, w == 2) * 0.12;
        float row = floor(q.y);
        float over = 0.5 + 0.5 * sin(3.14159265 * (q.x + row)); // over one upright and under the next, the other way in the next row
        float round = sqrt(saturate(1.0 - pow(2.0 * (q.y - row) - 1.0, 2.0)));
        h[w] = round * (0.45 + 0.55 * over) * (0.82 + 0.36 * CELL(float2(row, floor(q.x * 0.21))));
    }
    float2 bent = float2(h[0] - h[1], h[0] - h[2]) * Grano.w * seen * 1.6;
    return float4(bent, 1.0, lerp(0.72, 0.30 + 1.05 * h[0], seen * -Grano.z));
}
for (int k = 0; k < 3; ++k)
{
    float2 q = UV * Grano.xy + float2(k == 1, k == 2) * 0.35;
    float sum = 0.0;
    float share = 0.6;
    for (int o = 0; o < 2; ++o)
    {
        float2 i = floor(q);
        float2 f = q - i;
        f = f * f * (3.0 - 2.0 * f);
        sum += share * lerp(lerp(CELL(i), CELL(i + float2(1, 0)), f.x), lerp(CELL(i + float2(0, 1)), CELL(i + float2(1, 1)), f.x), f.y);
        q = q * 2.17 + 17.3;
        share = 0.4;
    }
    h[k] = sum;
}
float2 slope = float2(h[0] - h[1], h[0] - h[2]) * Grano.w * seen * 1.6;
return float4(slope, 1.0, 1.0 + (h[0] - 0.5) * Grano.z * lerp(0.25, 1.0, seen));
"""


def add_grain(material, x, y):
    """The grain of GRAIN on a master: connects its normal and returns the factor for the colour."""
    mel = unreal.MaterialEditingLibrary
    node = expression(material, unreal.MaterialExpressionCustom, x, y)
    node.set_editor_property("code", GRAIN_CODE.strip())
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    rows = []
    for name in ("UV", "Grano"):
        row = unreal.CustomInput()
        row.set_editor_property("input_name", name)
        rows.append(row)
    node.set_editor_property("inputs", rows)
    connect(expression(material, unreal.MaterialExpressionTextureCoordinate, x - 300, y), "", node, "UV")
    how = parameter(material, unreal.MaterialExpressionVectorParameter, "Grano", unreal.LinearColor(20.0, 20.0, 0.0, 0.0), x - 300, y + 150)
    connect(how, "RGBA", node, "Grano")
    masks = []
    for channels in ("rgb", "a"):
        mask = expression(material, unreal.MaterialExpressionComponentMask, x + 250, y + 100 * len(masks))
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(node, "", mask, "")
        masks.append(mask)
    normal = expression(material, unreal.MaterialExpressionNormalize, x + 450, y)
    connect(masks[0], "", normal, "VectorInput")
    if not mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL):
        raise Failure("the grain has no normal")
    return masks[1]


def set_grain(instance, slot):
    if slot in GRAIN:
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(instance, "Grano", unreal.LinearColor(*GRAIN[slot]))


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
    grained = expression(material, unreal.MaterialExpressionMultiply, -900, -120)
    connect(k, "", grained, "A")
    connect(add_grain(material, -1700, 700), "", grained, "B")
    connect(grained, "", tinted, "B")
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
    allow_use(material, "MATUSAGE_INSTANCED_STATIC_MESHES")
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def soil_detail(material, soil):
    """The colour of the soil of the fields times a photo over its own average ("SueloFoto", "SueloMedia"), by the place
    in the world, 3 m a tile: plain white until fab_montar.py puts there the ploughed soil of Fab. It fades with the
    distance: from afar its copies drew rows, like the furrows of a mouldboard plough (none yet; Iria). Returns the node."""
    photo = expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -1700, -1000)
    photo.set_editor_property("parameter_name", "SueloFoto")
    photo.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    photo.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    average = parameter(material, unreal.MaterialExpressionVectorParameter, "SueloMedia", unreal.LinearColor(1.0, 1.0, 1.0, 1.0), -1700, -800)
    place = expression(material, unreal.MaterialExpressionWorldPosition, -2100, -1000)
    turned, total = (expression(material, unreal.MaterialExpressionCustom, x, -1000) for x in (-1900, -1300))
    for node, code, kind, sources in (
            (turned, "return float2(P.x * 0.83 - P.y * 0.56, P.x * 0.56 + P.y * 0.83) / 300.0;", "CMOT_FLOAT2",
             (("P", place, ""),)),
            (total, "return Suelo * lerp(min(Foto / max(Media, 0.002), 2.5), 1.0, 0.85 * smoothstep(1500.0, 6000.0, distance(P, Ojos)));", "CMOT_FLOAT3",
             (("Suelo", soil, ""), ("Foto", photo, "RGB"), ("Media", average, ""),
              ("P", place, ""), ("Ojos", expression(material, unreal.MaterialExpressionCameraPositionWS, -1700, -650), "")))):
        node.set_editor_property("code", code)
        node.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, kind))
        pins = []
        for pin_name, _source, _out in sources:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", pin_name)
            pins.append(pin)
        node.set_editor_property("inputs", pins)
        for pin_name, source, out in sources:
            connect(source, out, node, pin_name)
    connect(turned, "", photo, "UVs")
    return total


def refresh_crops():
    """M_Lethes_Cultivo again with its instances under it, their colours kept (the crops need no new import)."""
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    kept = []
    for data in registry.get_assets_by_path(unreal.Name(MATERIALS), False):
        if str(data.asset_class_path.asset_name) == "MaterialInstanceConstant":
            instance = data.get_asset()
            parent = instance.get_editor_property("parent")
            if (parent is not None and parent.get_name() == CROP) or str(data.asset_name) == "MI_tierra_labor":
                kept.append(instance)
    master = make_crop_master()
    for instance in kept:
        unreal.MaterialEditingLibrary.set_material_instance_parent(instance, master)
        unreal.EditorAssetLibrary.save_loaded_asset(instance, False)
    return len(kept)


def make_crop_master():
    """Two-sided, opaque: the crops of tools/render/campos_juego.py (manifest "maestro_cultivo"). Colour by Madurez
    (green, ripe, dry; the ear ripens before the stem, UV1 = (part, height)), the soil colour mixed in by Cubierta,
    occlusion by R, mud by G, variation by B, and Lluvia (darker, glossier)."""
    path = MATERIALS + "/" + CROP
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(CROP, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("two_sided", True)

    def param(cls, name, default, x, y):
        e = expression(material, cls, x, y)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("default_value", default)
        return e

    def op(cls, x, y, a=None, b=None, const_b=None):
        e = expression(material, cls, x, y)
        if const_b is not None:
            e.set_editor_property("const_b", const_b)
        if a is not None:
            connect(a[0], a[1], e, "A")
        if b is not None:
            connect(b[0], b[1], e, "B")
        return e

    def lerp(x, y, a, b, alpha, const_a=None, const_b=None):
        e = expression(material, unreal.MaterialExpressionLinearInterpolate, x, y)
        if const_a is not None:
            e.set_editor_property("const_a", const_a)
        if const_b is not None:
            e.set_editor_property("const_b", const_b)
        if a is not None:
            connect(a, "", e, "A")
        if b is not None:
            connect(b, "", e, "B")
        connect(alpha[0], alpha[1], e, "Alpha")
        return e

    def sat(x, y, a):
        e = expression(material, unreal.MaterialExpressionSaturate, x, y)
        connect(a, "", e, "")
        return e
    lc = unreal.LinearColor
    green = param(unreal.MaterialExpressionVectorParameter, "ColorVerde", lc(0.05, 0.09, 0.03, 1), -1800, -600)
    ripe = param(unreal.MaterialExpressionVectorParameter, "ColorMaduro", lc(0.45, 0.33, 0.14, 1), -1800, -450)
    dry = param(unreal.MaterialExpressionVectorParameter, "ColorSeco", lc(0.32, 0.27, 0.18, 1), -1800, -300)
    soil = param(unreal.MaterialExpressionVectorParameter, "ColorSuelo", lc(0.11, 0.08, 0.055, 1), -1800, -150)
    madurez = param(unreal.MaterialExpressionScalarParameter, "Madurez", 0.25, -2200, 100)
    rain = param(unreal.MaterialExpressionScalarParameter, "Lluvia", 0.0, -2200, 250)
    cover = param(unreal.MaterialExpressionScalarParameter, "Cubierta", 1.0, -2200, 400)
    rough = param(unreal.MaterialExpressionScalarParameter, "Aspereza", 0.8, -2200, 550)
    vc = expression(material, unreal.MaterialExpressionVertexColor, -2200, 700)
    uv1 = expression(material, unreal.MaterialExpressionTextureCoordinate, -2300, 900)
    uv1.set_editor_property("coordinate_index", 1)

    def uv_channel(channel, y):
        # TextureCoordinate has a single unnamed output: a mask takes each coordinate
        e = expression(material, unreal.MaterialExpressionComponentMask, -2100, y)
        for name in ("r", "g", "b", "a"):
            e.set_editor_property(name, name == channel)
        connect(uv1, "", e, "")
        return e
    # t = saturate(Madurez * 1.3 + 0.25 u + 0.2 v + 0.3 B - 0.65)
    k1 = op(unreal.MaterialExpressionMultiply, -1900, 100, (madurez, ""), const_b=1.3)
    k2 = op(unreal.MaterialExpressionMultiply, -1900, 900, (uv_channel("r", 900), ""), const_b=0.25)
    k3 = op(unreal.MaterialExpressionMultiply, -1900, 1000, (uv_channel("g", 1000), ""), const_b=0.2)
    k4 = op(unreal.MaterialExpressionMultiply, -1900, 700, (vc, "B"), const_b=0.3)
    s1 = op(unreal.MaterialExpressionAdd, -1700, 300, (k1, ""), (k2, ""))
    s2 = op(unreal.MaterialExpressionAdd, -1700, 600, (k3, ""), (k4, ""))
    s3 = op(unreal.MaterialExpressionAdd, -1550, 400, (s1, ""), (s2, ""))
    t = sat(-1300, 400, op(unreal.MaterialExpressionSubtract, -1400, 400, (s3, ""), const_b=0.65))
    a1 = sat(-1000, 200, op(unreal.MaterialExpressionMultiply, -1150, 200, (t, ""), const_b=1.0 / 0.6))
    a2 = sat(-1000, 500, op(unreal.MaterialExpressionMultiply, -1100, 500,
                            (op(unreal.MaterialExpressionSubtract, -1200, 500, (t, ""), const_b=0.6), ""), const_b=2.5))
    step = sat(-1000, 650, op(unreal.MaterialExpressionMultiply, -1100, 650,
                              (op(unreal.MaterialExpressionSubtract, -1200, 650, (t, ""), const_b=0.6), ""), const_b=1000.0))
    c1 = lerp(-800, -500, green, ripe, (a1, ""))
    c2 = lerp(-800, -300, ripe, dry, (a2, ""))
    crop = lerp(-600, -400, c1, c2, (step, ""))
    # cover = Cubierta * lerp(0.5, 1, B); colour = lerp(ColorSuelo, crop, cover)
    vary = lerp(-800, 800, None, None, (vc, "B"), const_a=0.5, const_b=1.0)
    cov = op(unreal.MaterialExpressionMultiply, -600, 700, (cover, ""), (vary, ""))
    col = lerp(-400, -300, soil_detail(material, soil), crop, (cov, ""))
    ao = lerp(-400, 0, None, None, (vc, "R"), const_a=1.0, const_b=0.4)
    wet = lerp(-400, 150, None, None, (rain, ""), const_a=1.0, const_b=0.65)
    shade = op(unreal.MaterialExpressionMultiply, -250, 50, (ao, ""), (wet, ""))
    lit = op(unreal.MaterialExpressionMultiply, -150, -200, (col, ""), (shade, ""))
    mud = expression(material, unreal.MaterialExpressionConstant3Vector, -150, 0)
    mud.set_editor_property("constant", unreal.LinearColor(MUD[0], MUD[1], MUD[2], 1.0))
    base = lerp(0, -100, lit, mud, (vc, "G"))
    gloss = lerp(0, 300, rough, None, (rain, ""), const_b=0.35)
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(gloss, "", unreal.MaterialProperty.MP_ROUGHNESS)
    allow_use(material, "MATUSAGE_INSTANCED_STATIC_MESHES")
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def crop_instance(master, slot, colours, rough):
    """MI_<slot> of M_Lethes_Cultivo with the three colours of its species; the soil (tierra_labor) with Cubierta 0
    and its colour as ColorSuelo (the game makes one dynamic instance per parcel with the colours of the crop sown)."""
    name = "MI_" + slot
    path = MATERIALS + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mi = tools.create_asset(name, MATERIALS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    for param, key in (("ColorVerde", "verde"), ("ColorMaduro", "maduro"), ("ColorSeco", "seco")):
        c = colours[key]
        mel.set_material_instance_vector_parameter_value(mi, param, unreal.LinearColor(c[0], c[1], c[2], 1.0))
    if slot == "tierra_labor":
        c = colours["verde"]
        mel.set_material_instance_vector_parameter_value(mi, "ColorSuelo", unreal.LinearColor(c[0], c[1], c[2], 1.0))
        mel.set_material_instance_scalar_parameter_value(mi, "Cubierta", 0.0)
    mel.set_material_instance_scalar_parameter_value(mi, "Aspereza", rough)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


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
    set_grain(mi, slot)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


def refresh_instances(master, done):
    """The MI_<slot> of the master that this run does not make: remaking the master (make_master) leaves those of the
    folders not imported without it, and the game draws them with the engine's grey checks (-Solo, 26-12-2026)."""
    mended = []
    names = [str(p).split("/")[-1].split(".")[0] for p in unreal.EditorAssetLibrary.list_assets(MATERIALS, False, False)]
    for slot in [name[3:] for name in names if name.startswith("MI_") and not name.startswith("MI_animal_")]:
        path = MATERIALS + "/MI_" + slot
        if slot in done or slot in INSIDE_LOOK or not unreal.EditorAssetLibrary.does_asset_exist(path):
            continue
        mi = unreal.load_asset(path)
        parent = mi.get_editor_property("parent") if mi is not None else None
        if parent is None or parent.get_name() == MASTER:
            make_instance(master, slot)
            mended.append(slot)
    log("materials of the other folders with the new master: " + (", ".join(mended) or "none"))


def make_inside_master():
    """Two-sided, opaque: the vertex channels as in the master, with Edad (0-1) between the first year and the smoked
    hut (colour, roughness and how much the soot R darkens) and the embers: emissive = B^2 x orange x Brillo."""
    path = MATERIALS + "/" + INSIDE
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(INSIDE, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("two_sided", True)

    def param(cls, name, default, y):
        e = expression(material, cls, -1600, y)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("default_value", default)
        return e

    def join(cls, x, y, a, b, alpha=None):
        e = expression(material, cls, x, y)
        for source, pin in ((a, "A"), (b, "B")):
            if isinstance(source, float):
                e.set_editor_property("const_" + pin.lower(), source)
            else:
                connect(source[0], source[1], e, pin)
        if alpha is not None:
            connect(alpha[0], alpha[1], e, "Alpha")
        return (e, "")
    scalar, vector = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter
    lerp, times = unreal.MaterialExpressionLinearInterpolate, unreal.MaterialExpressionMultiply
    colour = unreal.LinearColor
    vc = expression(material, unreal.MaterialExpressionVertexColor, -1600, 900)
    age = (param(scalar, "Edad", 0.0, 0), "")
    tint = join(lerp, -1200, -300, (param(vector, "ColorJoven", colour(0.2, 0.15, 0.1, 1.0), -450), ""),
                (param(vector, "Color", colour(0.2, 0.15, 0.1, 1.0), -250), ""), age)
    rough = join(lerp, -1200, 150, (param(scalar, "AsperezaJoven", 0.9, 150), ""), (param(scalar, "Aspereza", 0.9, 300), ""), age)
    soot = join(times, -1000, 500, (vc, "R"), join(lerp, -1200, 450, (param(scalar, "HollinJoven", 1.0, 450), ""), 1.0, age))
    shade = join(times, -600, 500, join(lerp, -800, 500, 1.0, 0.4, soot), join(lerp, -800, 650, 0.85, 1.15, (vc, "B")))
    base = join(lerp, -200, 0, join(times, -400, 0, tint, shade),
                (param(vector, "ColorG", colour(MUD[0], MUD[1], MUD[2], 1.0), 600), ""), (vc, "G"))
    ember = expression(material, unreal.MaterialExpressionConstant3Vector, -800, 1000)
    ember.set_editor_property("constant", colour(EMBER[0], EMBER[1], EMBER[2], 1.0))
    # Encendido is 0 in every slot but the embers: the game gives Brillo to the whole piece.
    lit = join(times, -1000, 850, (param(scalar, "Encendido", 0.0, 750), ""), (param(scalar, "Brillo", 2.0, 1100), ""))
    glow = join(times, -400, 950, join(times, -600, 1000, (ember, ""), join(times, -1000, 1000, (vc, "B"), (vc, "B"))), lit)
    mel.connect_material_property(base[0], "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough[0], "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(glow[0], "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def inside_instance(master, slot):
    mi = make_instance(master, slot)
    look = INSIDE_LOOK[slot]
    (r, g, b), rough = SLOT_LOOK[slot]
    young, young_rough, soot = look.get("joven", ((r, g, b), rough, 1.0))
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_vector_parameter_value(mi, "ColorJoven", unreal.LinearColor(young[0], young[1], young[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "AsperezaJoven", young_rough)
    mel.set_material_instance_scalar_parameter_value(mi, "HollinJoven", soot)
    if "g" in look:
        ash = look["g"]
        mel.set_material_instance_vector_parameter_value(mi, "ColorG", unreal.LinearColor(ash[0], ash[1], ash[2], 1.0))
    if "brillo" in look:
        mel.set_material_instance_scalar_parameter_value(mi, "Encendido", 1.0)
        mel.set_material_instance_scalar_parameter_value(mi, "Brillo", look["brillo"])
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


def srgb(text):
    """A "#rrggbb" of a manifest as the linear colour of a material."""
    values = [int(text[i:i + 2], 16) / 255.0 for i in (1, 3, 5)]
    r, g, b = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in values]
    return unreal.LinearColor(r, g, b, 1.0)


def new_material(name, folder=MATERIALS):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def new_instance(name, folder, master):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.MaterialInstanceConstant,
                                                                 unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, master)
    return mi


def parameter(material, cls, name, default, x, y):
    e = expression(material, cls, x, y)
    e.set_editor_property("parameter_name", name)
    if default is not None:
        e.set_editor_property("default_value", default)
    return e


def binary(material, cls, x, y, a, b, alpha=None):
    """An expression with inputs A and B (and Alpha): each one (expression, output) or a number."""
    e = expression(material, cls, x, y)
    for source, pin in ((a, "A"), (b, "B")):
        if isinstance(source, float):
            e.set_editor_property("const_" + pin.lower(), source)
        else:
            connect(source[0], source[1], e, pin)
    if alpha is not None:
        connect(alpha[0], alpha[1], e, "Alpha")
    return (e, "")


def make_ghost(ghost):
    """The hut that is not there yet (manifest of Solares, "fantasma"): a veil with its edge by Fresnel and, where the
    hut cannot go, bars at 45 degrees 25 cm apart; one instance per state."""
    material = new_material(GHOST)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    scalar, vector = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter
    lerp, times = unreal.MaterialExpressionLinearInterpolate, unreal.MaterialExpressionMultiply
    grey = unreal.LinearColor(0.8, 0.7, 0.5, 1.0)
    rim = expression(material, unreal.MaterialExpressionFresnel, -1200, 300)
    rim.set_editor_property("exponent", 2.5)
    rim.set_editor_property("base_reflect_fraction", 0.0)
    tint = binary(material, lerp, -700, -200, (parameter(material, vector, "ColorBase", grey, -1200, -300), ""),
                  (parameter(material, vector, "ColorBorde", grey, -1200, -50), ""), (rim, ""))
    veil = binary(material, lerp, -700, 200, (parameter(material, scalar, "Opacidad", 0.3, -1200, 150), ""),
                  (parameter(material, scalar, "OpacidadBorde", 0.75, -1200, 220), ""), (rim, ""))
    # The bars: frac((x + y + z) / (25 * 1.73)), half of them full.
    where = expression(material, unreal.MaterialExpressionWorldPosition, -1700, 600)
    axis = expression(material, unreal.MaterialExpressionConstant3Vector, -1700, 750)
    axis.set_editor_property("constant", unreal.LinearColor(0.0231, 0.0231, 0.0231, 0.0))
    along = expression(material, unreal.MaterialExpressionDotProduct, -1500, 650)
    connect(where, "", along, "A")
    connect(axis, "", along, "B")
    turn = expression(material, unreal.MaterialExpressionFrac, -1350, 650)
    connect(along, "", turn, "")
    half = binary(material, unreal.MaterialExpressionSubtract, -1200, 650, (turn, ""), 0.5)
    sharp = binary(material, times, -1050, 650, half, 40.0)
    bar = expression(material, unreal.MaterialExpressionSaturate, -900, 650)
    connect(sharp[0], "", bar, "")
    bars = binary(material, lerp, -750, 600, 0.35, 1.0, (bar, ""))
    striped = binary(material, lerp, -550, 500, 1.0, bars, (parameter(material, scalar, "Rayado", 0.0, -900, 800), ""))
    opacity = binary(material, times, -350, 300, veil, striped)
    # The light of the level changes with the hour: undone, the veil looks the same by day and in the evening.
    colour = tint
    if hasattr(unreal, "MaterialExpressionEyeAdaptationInverse"):
        eye = expression(material, unreal.MaterialExpressionEyeAdaptationInverse, -500, -200)
        for pin in ("LightValueInput", "Light Value", ""):
            if mel.connect_material_expressions(tint[0], "", eye, pin):
                colour = (eye, "")
                break
        else:
            warn("%s: without the inverse of the exposure (no input of it takes the colour)" % GHOST)
    mel.connect_material_property(colour[0], "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(opacity[0], "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    for state, name in (("se_puede", "MI_Fantasma_SePuede"), ("no_se_puede", "MI_Fantasma_NoSePuede")):
        look = ghost["estados"][state]
        mi = new_instance(name, MATERIALS, material)
        mel.set_material_instance_vector_parameter_value(mi, "ColorBase", srgb(look["color_base"]))
        mel.set_material_instance_vector_parameter_value(mi, "ColorBorde", srgb(look["color_borde"]))
        for param, key in (("Opacidad", "opacidad"), ("OpacidadBorde", "opacidad_borde"), ("Rayado", "rayado")):
            mel.set_material_instance_scalar_parameter_value(mi, param, float(look[key]))
        unreal.EditorAssetLibrary.save_loaded_asset(mi, False)


def make_decal_master(name, textured):
    """A decal laid on the ground (DBuffer): colour with its alpha and, if textured, the normal (DirectX, as it is)
    and the ORM (R occlusion over the colour, G roughness)."""
    material = new_material(name)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    sample = unreal.MaterialExpressionTextureSampleParameter2D
    base = parameter(material, sample, "Color", None, -900, -200)
    if textured:
        normal = parameter(material, sample, "Normal", None, -900, 100)
        normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        normal.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"))
        orm = parameter(material, sample, "ORM", None, -900, 400)
        orm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        orm.set_editor_property("texture", PRINT_MASK[0])
        lit = binary(material, unreal.MaterialExpressionMultiply, -500, -200, (base, "RGB"), (orm, "R"))
        mel.connect_material_property(lit[0], "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
        mel.connect_material_property(orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        rough = expression(material, unreal.MaterialExpressionConstant, -500, 100)
        rough.set_editor_property("r", 0.95)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(base, "A", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


PRINT_MASK = [None]  # a masks texture for the default of ORM (its sampler takes no other kind)


def import_map(path, folder, name, kind):
    """kind: BC (sRGB with alpha), N (normal map, green as it is) or ORM (linear masks)."""
    task = unreal.AssetImportTask()
    for key, value in (("filename", path), ("destination_path", folder), ("destination_name", name),
                       ("replace_existing", True), ("automated", True), ("save", False)):
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(folder + "/" + name)
    if tex is None:
        raise Failure("%s: the import gave no texture" % os.path.basename(path))
    settings = unreal.TextureCompressionSettings
    tex.set_editor_property("compression_settings", {"BC": settings.TC_DEFAULT, "N": settings.TC_NORMALMAP,
                                                     "ORM": settings.TC_MASKS}[kind])
    tex.set_editor_property("srgb", kind == "BC")
    unreal.EditorAssetLibrary.save_loaded_asset(tex, False)
    return tex


def import_furrows(source_dir, dest, textures):
    """The furrow of the wall as a decal, for the slope (manifest of Solares, "pintar"."texturas")."""
    master = make_decal_master("M_Lethes_Surco", False)
    made = 0
    for name, info in textures.items():
        if "calco_cm" not in info:
            continue  # a texture of the painting of fields and pastures (make_paint)
        tex = import_map(os.path.join(source_dir, info["archivo"]), dest, name, "BC")
        mi = new_instance("MI" + name[1:], dest, master)
        unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, "Color", tex)
        unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
        made += 1
    return made


# The veil over the fields, pastures and woods (LethesZones.cpp makes Mascara, one texel per 2 m cell of the relief:
# R site + 1, G kind + 1 (0: nothing marked), B how marked it is, A the parcel). UV is the decal's: U to the east and
# V to the south over the whole crop. How much ground a pixel takes stands for the distance to the camera.
PAINT_CODE = """
float2 Size;
Mascara.GetDimensions(Size.x, Size.y);
float2 At = UV * Size;
float2 Gx = ddx(At);
float2 Gy = ddy(At);
float PixelCm = max(min(length(Gx), length(Gy)) * 200.0, 0.05);
int2 Cell = int2(floor(At));
float4 M = Mascara.Load(int3(Cell, 0));
if (M.r < 0.002) return float4(0, 0, 0, 0);
int Site = int(round(M.r * 255.0));
int Kind = int(round(M.g * 255.0)) - 1;
float Marked = M.b;
float2 T = At - floor(At);
uint Turn = (uint(Cell.x) * 73856093u ^ uint(Cell.y) * 19349663u) >> 7 & 3u;
float2 Rt = T;
float2 Rx = Gx;
float2 Ry = Gy;
if (Turn == 1u) { Rt = float2(T.y, 1.0 - T.x); Rx = float2(Gx.y, -Gx.x); Ry = float2(Gy.y, -Gy.x); }
if (Turn == 2u) { Rt = 1.0 - T; Rx = -Gx; Ry = -Gy; }
if (Turn == 3u) { Rt = float2(1.0 - T.y, T.x); Rx = float2(-Gx.y, Gx.x); Ry = float2(-Gy.y, Gy.x); }
float Mark = 0.5;
float3 Colour = ColorOtra;
if (Kind == 0) { Mark = Campo.SampleGrad(CampoSampler, Rt, Rx, Ry).a; Colour = ColorCampo; }
if (Kind == 1) { Mark = Pasto.SampleGrad(PastoSampler, Rt, Rx, Ry).a; Colour = ColorPasto; }
float Lit = Site == int(round(Encima)) ? 1.0 : 0.0;
float Veil = Marked * Opacidad * lerp(0.6, 1.5, Mark) + 0.05 + 0.16 * Lit;
float Grid = Losa.SampleGrad(LosaSampler, T, Gx, Gy).a * OpacidadLosa * saturate((9.4 - PixelCm) / 4.7) * (Marked > 0.0 ? 1.0 : 0.4);
float Wide = clamp(PixelCm * 3.5, 25.0, 390.0);
float Level = log2(max(64.0 * PixelCm / Wide, 1.0));
float Solid = saturate((PixelCm - 10.0) / 40.0); // from afar the stitches of the edge are only a line
int Steps = Wide > 190.0 ? 2 : 1;
const int2 Next[4] = { int2(-1, 0), int2(1, 0), int2(0, -1), int2(0, 1) };
float Edge = 0.0;
for (int J = 0; J < 4 * Steps; ++J)
{
    int I = J & 3;
    int Far = J >> 2;
    float4 N = Mascara.Load(int3(Cell + Next[I] * (Far + 1), 0));
    float Away = ((I == 0 ? T.x : I == 1 ? 1.0 - T.x : I == 2 ? T.y : 1.0 - T.y) + Far) * 200.0;
    if (Away < Wide && any(abs(N.rga - M.rga) > 0.002))
    {
        float Along = (I < 2 ? At.y : At.x) * 200.0;
        Edge = max(Edge, lerp(Borde.SampleLevel(BordeSampler, float2(Along / (Wide * 8.0), Away / Wide), Level).a, 1.0, Solid));
    }
}
Edge *= Lit > 0.0 ? 0.95 : lerp(0.6, 0.85, Marked);
float A = saturate(max(max(Veil, Grid), Edge));
return float4(lerp(Colour, float3(1.0, 0.96, 0.86), 0.35 * Edge), A);
"""


# The people until they have their clothes (docs/arte/biblia-visual.md 2.1 and 2.2): the engine's mannequin dressed by
# height, in centimetres of its own body at rest (it stands 180 cm tall, looks along +Y and holds its arms out along X).
# LethesFundido (1 seen, 0 gone) drops pixels in an ordered pattern: the far trips of ALethesPerson fade with it.
PEOPLE_CODE = """
float3 B = Cuerpo / max(Talla, 0.1);
float Side = abs(B.x);
float Cloth = step(Bajo, B.z) * step(B.z, 149.0) * (1.0 - step(36.0, Side));
float Hair = max(step(175.5, B.z), step(163.0, B.z) * step(B.y, 1.0)); // under the cap of pelo_crear.py, that is the hair
float Belt = step(100.0, B.z) * step(B.z, 104.0) * (1.0 - step(24.0, Side));
float Cloak = Manto * step(112.0, B.z) * step(B.z, 152.0) * (1.0 - step(30.0, Side));
float Weave = 0.9 + 0.1 * frac(sin(dot(floor(B * 1.7), float3(12.9898, 78.233, 37.719))) * 43758.5453);
float3 Colour = Piel;
Colour = lerp(Colour, Lana * Weave, Cloth);
Colour = lerp(Colour, LanaEncima * Weave, Cloak);
Colour = lerp(Colour, float3(0.03, 0.018, 0.01), Belt * Cloth * (1.0 - Cloak));
// A plain face on the smooth one of the mannequin, until the real ones (its eyes at 168 cm, its mouth at 160.6). What
// makes each one hers: Ojos (how far apart, how large, how much lid), Cejas (thickness, height, arch), Boca (width, height,
// lips), Nariz (width, length, cheeks), Vejez (0 to 1: the lines), Barba (shaved some days ago, moustache).
float Face = step(4.0, B.y) * step(155.0, B.z);
float2 Eye = float2(Side - 3.1 * Ojos.x, B.z - 168.0) / Ojos.y;
float Old = saturate(Vejez);
float Socket = exp(-dot(Eye / float2(2.3, 1.5), Eye / float2(2.3, 1.5)));
float Upper = 0.62 * Ojos.z * (1.0 - 0.18 * Old);
float Open = 1.0 - smoothstep(0.8, 1.05, length(Eye / float2(1.45, Eye.y > 0.0 ? Upper : 0.60)));
float Iris = 1.0 - smoothstep(0.50, 0.62, length(float2(Eye.x, Eye.y - 0.08)));
float Pupil = 1.0 - smoothstep(0.18, 0.26, length(float2(Eye.x, Eye.y - 0.08)));
float Lid = exp(-pow((Eye.y - Upper + 0.22 * Eye.x * Eye.x) / 0.16, 2.0)) * step(abs(Eye.x), 1.6);
float Out = Side - 2.9 * Ojos.x;
float Brow = (1.0 - smoothstep(0.55, 1.1, abs(B.z - 170.1 - Cejas.y + Cejas.z * Out * Out) / (0.5 * Cejas.x))) * smoothstep(1.0 - 0.9 * saturate(Cejas.x - 1.0), 1.6 - 0.8 * saturate(Cejas.x - 1.0), Side) * (1.0 - smoothstep(4.4, 5.2, Side));
float Tip = 163.1 - Nariz.y;
float Nose = exp(-pow((Side - 1.25 * Nariz.x) / 0.5, 2.0)) * smoothstep(Tip - 0.5, Tip + 0.5, B.z) * (1.0 - smoothstep(164.6, 168.5, B.z));
float Nostril = exp(-pow((Side - 0.75 * Nariz.x) / 0.32, 2.0) - pow((B.z - Tip) / 0.24, 2.0));
float Mouth = B.z - 160.6 - Boca.y;
float Lips = 1.0 - smoothstep(0.75, 1.05, length(float2(B.x / (2.35 * Boca.x), Mouth / (0.72 * Boca.z * (1.0 - 0.3 * Old)))));
float Line = exp(-pow((Mouth - 0.1 + 0.02 * B.x * B.x * (Boca.x - 0.9)) / 0.13, 2.0)) * (1.0 - smoothstep(2.0, 2.5, Side / Boca.x));
// The lines of the age: crow's feet, brow, bags, and from the nose to the corners of the mouth.
float2 Corner = float2(Side - 3.1 * Ojos.x - 1.7 * Ojos.y, B.z - 167.9);
float Feet = pow(0.5 + 0.5 * cos(atan2(Corner.y, max(Corner.x, 0.01)) * 9.0), 5.0) * step(0.0, Corner.x) * smoothstep(0.15, 0.5, Corner.x) * (1.0 - smoothstep(1.1, 2.2, Corner.x)) * step(abs(Corner.y), 1.3);
float Fore = pow(0.5 + 0.5 * cos((B.z - 172.2 + 0.05 * Side * Side + 0.12 * sin(B.x * 1.7)) * 5.4), 7.0) * smoothstep(171.2, 171.8, B.z) * (1.0 - smoothstep(174.6, 175.4, B.z)) * (1.0 - smoothstep(2.6, 4.6, Side));
float Bag = exp(-pow((Eye.y + 1.25 - 0.18 * Eye.x * Eye.x) / 0.22, 2.0)) * (1.0 - smoothstep(1.0, 1.8, abs(Eye.x)));
float Fold = exp(-pow((Side - 1.9 - 0.42 * (Tip + 0.6 - B.z)) / 0.24, 2.0)) * smoothstep(159.8, 160.8, B.z) * (1.0 - smoothstep(Tip - 0.2, Tip + 0.8, B.z));
float Lines = saturate(max(max(Feet, Fore * 0.8), max(Bag * 0.6, Fold)) * smoothstep(0.12, 0.75, Old));
float3 Skin = Piel * (1.0 - 0.42 * Socket) * (1.0 - 0.28 * Nose) * (1.0 - 0.45 * Nostril);
Skin *= 0.95 + 0.10 * frac(sin(dot(floor(B * 2.6), float3(12.9898, 78.233, 37.719))) * 43758.5453);
Skin = lerp(Skin, Skin * float3(1.12, 0.82, 0.78), Nariz.z * exp(-pow((Side - 4.4) / 1.8, 2.0) - pow((B.z - 164.0) / 1.9, 2.0)));
Skin *= 1.0 - 0.42 * Lines;
Skin *= 1.0 - 0.22 * Old * step(0.93, frac(sin(dot(floor(B * 1.3 + 7.0), float3(39.3468, 11.135, 83.155))) * 24634.6345)); // the spots of the sun
float Jaw = (1.0 - smoothstep(161.4, 163.0, B.z + 0.35 * max(3.0 - Side, 0.0) - 0.45 * max(Side - 4.0, 0.0))) * (1.0 - Lips);
// Not even (Barba.z: 0, badly shaved, some places longer; 1, the down of a young man, in patches).
float2 Spot = float2(B.x + 0.35 * B.y, B.z) + 7.0 * Boca.x + 3.0 * Nariz.x;
float Patch = 0.5 + 0.25 * sin(Spot.x * 1.9 + 1.3 * sin(Spot.y * 1.6)) + 0.25 * sin(Spot.y * 2.7 + 1.7 * sin(Spot.x * 1.2));
float Stubble = 0.75 + 0.5 * frac(sin(dot(floor(B * 6.0), float3(12.9898, 78.233, 37.719))) * 43758.5453);
float Longer = lerp(lerp(0.45, 1.6, Patch), smoothstep(0.42, 0.78, Patch), saturate(Barba.z));
Skin = lerp(Skin, lerp(Piel, Pelo, 0.6), saturate(Barba.x * Longer * Stubble) * Jaw);
float Moustache = (1.0 - smoothstep(0.55, 0.85, abs(B.z - (0.5 * (Tip + 161.3 + Boca.y)) + 0.10 * Side * Side - 0.1))) * (1.0 - smoothstep(2.6, 3.3, Side));
Skin = lerp(Skin, Piel * float3(0.80, 0.50, 0.46), Lips * 0.85);
Skin = lerp(Skin, Pelo * 1.15, Barba.y * Moustache * 0.92);
Skin = lerp(Skin, lerp(float3(0.36, 0.32, 0.28), float3(0.34, 0.24, 0.20), Old), Open); // reddened by the smoke with the years
Skin = lerp(Skin, Iris3, Open * Iris);
Skin = lerp(Skin, float3(0.022, 0.013, 0.008), max(Open * Pupil, 0.8 * max(Lid, Line)));
Skin = lerp(Skin, Pelo, 0.85 * Brow);
Colour = lerp(Colour, Skin, Face);
Colour = lerp(Colour, Pelo, Hair);
Colour = lerp(Colour, Colour * float3(0.55, 0.45, 0.36), 1.0 - smoothstep(4.0, 26.0, B.z)); // the mud of the feet
uint2 At = uint2(Parameters.SvPosition.xy);
const float Pattern[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
// The shoe (Calzado): one low piece of leather gathered round the ankle and tied with a strap (Iria, indumentaria 2.6).
float Mouth2 = 10.6 + 0.35 * sin(B.x * 5.0) + 0.5 * step(4.0, B.y);
float Shoe = Calzado * step(B.z, Mouth2);
float Gather = 0.82 + 0.18 * sin((B.x * 2.4 + B.y * 1.5) * 1.6) * smoothstep(5.0, 9.5, B.z);
float3 Hide = float3(0.066, 0.036, 0.018) * Gather * (0.85 + 0.3 * frac(sin(dot(floor(B * 1.1), float3(12.9898, 78.233, 37.719))) * 43758.5453));
Hide = lerp(Hide, float3(0.03, 0.017, 0.009), smoothstep(0.9, 0.5, abs(B.z - 9.3)));
Colour = lerp(Colour, Hide, Shoe);
float Seen = LethesFundido >= 0.999 ? 1.0 : step((Pattern[(At.x & 3u) + 4u * (At.y & 3u)] + 0.5) / 16.0, LethesFundido);
return float4(Colour, Seen);
"""


def make_people():
    """M_Lethes_Gente in /Game/Castro/Gente: one instance per person at run time (ALethesPerson::Dress)."""
    folder = "/Game/Castro/Gente"
    unreal.EditorAssetLibrary.make_directory(folder)
    material = new_material("M_Lethes_Gente", folder)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    allow_use(material, "MATUSAGE_SKELETAL_MESH")
    rest = expression(material, unreal.MaterialExpressionPreSkinnedPosition, -1300, 0)
    across = expression(material, unreal.MaterialExpressionVertexInterpolator, -1000, 0)
    connect(rest, "", across, "")
    scalar, vector = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter
    colour = unreal.LinearColor
    inputs = [("Cuerpo", across)]
    for row, (cls, name, value) in enumerate((
            (vector, "Piel", colour(0.35, 0.2, 0.13, 1.0)), (vector, "Pelo", colour(0.03, 0.02, 0.012, 1.0)),
            (vector, "Lana", colour(0.07, 0.04, 0.025, 1.0)), (vector, "LanaEncima", colour(0.024, 0.018, 0.014, 1.0)),
            (vector, "Ojos", colour(1.0, 1.0, 1.0, 1.0)), (vector, "Cejas", colour(1.0, 0.0, 0.07, 1.0)),
            (vector, "Boca", colour(1.0, 0.0, 1.0, 1.0)), (vector, "Nariz", colour(1.0, 0.0, 1.0, 1.0)),
            (vector, "Barba", colour(0.0, 0.0, 0.0, 1.0)), (vector, "Iris3", colour(0.045, 0.026, 0.014, 1.0)), (scalar, "Vejez", 0.0), (scalar, "Calzado", 0.0),
            (scalar, "Bajo", 48.0), (scalar, "Manto", 1.0), (scalar, "Talla", 1.0), (scalar, "LethesFundido", 1.0))):
        inputs.append((name, parameter(material, cls, name, value, -1000, 150 + 180 * row)))
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    rows = []
    for name, _source in inputs:
        row = unreal.CustomInput()
        row.set_editor_property("input_name", name)
        rows.append(row)
    custom.set_editor_property("inputs", rows)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", PEOPLE_CODE.strip())
    for name, source in inputs:
        connect(source, "", custom, name)
    for prop, channels in ((unreal.MaterialProperty.MP_BASE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY_MASK, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    rough = expression(material, unreal.MaterialExpressionConstant, -200, 400)
    rough.set_editor_property("r", 0.92)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)


# The clouds: a dome round the camera (ALethesSky), its cover from the weather of the core. Value noise in five octaves
# on a flat layer seen in perspective; near the horizon a clear sky keeps its haze and a covered one closes.
CLOUDS_CODE = """
float3 D = normalize(Punto - Ojo);
float2 Q = D.xy / (max(D.z, 0.0) + 0.13) * 1.5 + Deriva.xy;
float V = 0.0;
float A = 0.5;
for (int O = 0; O < 5; ++O)
{
    float2 I = floor(Q);
    float2 F = Q - I;
    F = F * F * (3.0 - 2.0 * F);
    I = I - 289.0 * floor(I / 289.0);
    float2 J = I + 1.0;
    J = J - 289.0 * floor(J / 289.0); // the next cell wraps too, or a seam shows where the count starts
    float2 K = float2(12.9898, 78.233);
    float4 H = frac(sin(float4(dot(I, K), dot(float2(J.x, I.y), K), dot(float2(I.x, J.y), K), dot(J, K))) * 4375.8545);
    V += A * lerp(lerp(H.x, H.y, F.x), lerp(H.z, H.w, F.x), F.y);
    A *= 0.5;
    Q = float2(1.6 * Q.x + 1.2 * Q.y, 1.6 * Q.y - 1.2 * Q.x) + 7.3;
}
V /= 0.96875;
float Closed = saturate(Cubierto * 5.0 - 4.0);
float Edge = lerp(0.78, 0.22, Cubierto);
float C = max(smoothstep(Edge, Edge + 0.2, V), Closed);
float Thick = lerp(smoothstep(Edge, Edge + 0.4, V), smoothstep(0.25, 0.75, V), Closed);
float Glow = pow(saturate(dot(D, HaciaSol.xyz)), 6.0) * (1.0 - Thick);
float3 Colour = lerp(Color, ColorBajo, Thick) + ColorSol * Glow;
float Low = lerp(smoothstep(0.0, 0.16, D.z), smoothstep(-0.06, 0.02, D.z), Closed);
return float4(Colour, C * Low * lerp(0.85, 1.0, Closed));
"""


# The rain: streaks on an upright cylinder round the camera, by angle and height; Columnas is whole, so it has no seam.
RAIN_CODE = """
float3 R = Punto - Ojo;
float X = (atan2(R.y, R.x) / 6.2831853 + 0.5) * Columnas + R.z * Inclina;
float Cell = floor(X);
float Id = Cell - Columnas * floor(Cell / Columnas);
float Own = frac(sin(Id * 12.9898 + 4.1) * 4375.8545);
float Y = Punto.z / Largo + Caida * (0.85 + 0.3 * Own) + Own * 17.0;
float Row = floor(Y);
float Drop = frac(sin(dot(float2(Id, Row - 511.0 * floor(Row / 511.0)), float2(39.3468, 11.135))) * 4375.8545);
float Across = abs(X - Cell - 0.2 - 0.6 * Drop);
float Along = Y - Row;
float Wide = max(Grueso, fwidth(X) * 0.6);
float Streak = saturate(1.0 - Across / Wide) * smoothstep(0.0, 0.1, Along) * (1.0 - smoothstep(0.25, 0.5, Along));
float Ends = 1.0 - smoothstep(0.6, 0.95, abs(R.z) / max(length(R.xy) * 3.0, 1.0));
return float4(Color, Streak * step(Drop, Densidad) * Opacidad * Ends * min(Grueso / Wide * 1.6, 1.0));
"""


SMOKE_CODE = """
float2 P = UV * 2.0 - 1.0;
float R = length(P);
float2 Q = P * 1.7 + Semilla * float2(37.0, 91.0);
float Sum = 0.0;
float Share = 0.5;
for (int Octave = 0; Octave < 4; ++Octave)
{
    float2 I = floor(Q);
    float2 F = frac(Q);
    F = F * F * (3.0 - 2.0 * F);
    float A = frac(sin(dot(I, float2(12.9898, 78.233))) * 4375.8545);
    float B = frac(sin(dot(I + float2(1.0, 0.0), float2(12.9898, 78.233))) * 4375.8545);
    float C = frac(sin(dot(I + float2(0.0, 1.0), float2(12.9898, 78.233))) * 4375.8545);
    float D = frac(sin(dot(I + float2(1.0, 1.0), float2(12.9898, 78.233))) * 4375.8545);
    Sum += Share * lerp(lerp(A, B, F.x), lerp(C, D, F.x), F.y);
    Q = Q * 2.03 + 11.7;
    Share *= 0.5;
}
float Body = saturate(1.0 - R - 0.25 * (1.0 - Sum));
return float4(Color * (0.8 + 0.4 * Sum), saturate(smoothstep(0.0, 0.75, Body) * (0.35 + 1.1 * Sum) * Opaco));
"""


def make_smoke(folder):
    """M_Lethes_Humo (ALethesSmoke): a soft card, with its opacity and its seed in the data of each instance."""
    material = new_material("M_Lethes_Humo", folder)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    mel.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    inputs = [("UV", expression(material, unreal.MaterialExpressionTextureCoordinate, -1000, 0)),
              ("Color", parameter(material, unreal.MaterialExpressionVectorParameter, "Color", unreal.LinearColor(0.5, 0.53, 0.58, 1.0), -1000, 150))]
    for index, name in enumerate(("Opaco", "Semilla")):
        data = expression(material, unreal.MaterialExpressionPerInstanceCustomData, -1300, 350 + 200 * index)
        data.set_editor_property("data_index", index)
        across = expression(material, unreal.MaterialExpressionVertexInterpolator, -1000, 350 + 200 * index)
        connect(data, "", across, "")
        inputs.append((name, across))
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    rows = []
    for key, _source in inputs:
        row = unreal.CustomInput()
        row.set_editor_property("input_name", key)
        rows.append(row)
    custom.set_editor_property("inputs", rows)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", SMOKE_CODE.strip())
    for key, source in inputs:
        connect(source, "", custom, key)
    for prop, channels in ((unreal.MaterialProperty.MP_EMISSIVE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)


def make_unlit(name, folder, code, params):
    """A translucent material with its colour and opacity from HLSL, with no fog of its own (the dome is beyond it)."""
    material = new_material(name, folder)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("use_translucency_vertex_fog", False)
    scalar, vector = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter
    inputs = [("Punto", expression(material, unreal.MaterialExpressionWorldPosition, -1000, 0), ""),
              ("Ojo", expression(material, unreal.MaterialExpressionCameraPositionWS, -1000, 120), "")]
    for row, (key, value) in enumerate(params):
        colour = not isinstance(value, float)
        e = parameter(material, vector if colour else scalar, key, unreal.LinearColor(*value) if colour else value, -1000, 260 + 180 * row)
        inputs.append((key, e, ""))
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    rows = []
    for key, _source, _out in inputs:
        row = unreal.CustomInput()
        row.set_editor_property("input_name", key)
        rows.append(row)
    custom.set_editor_property("inputs", rows)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", code.strip())
    for key, source, out in inputs:
        connect(source, out, custom, key)
    for prop, channels in ((unreal.MaterialProperty.MP_EMISSIVE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)


def make_sky():
    """M_Lethes_Nubes and M_Lethes_Lluvia in /Game/Cielo (ALethesSky, docs/tareas-pc.md 3.35)."""
    folder = "/Game/Cielo"
    unreal.EditorAssetLibrary.make_directory(folder)
    make_unlit("M_Lethes_Nubes", folder, CLOUDS_CODE, (
        ("Cubierto", 0.4), ("Deriva", (0.0, 0.0, 0.0, 0.0)), ("HaciaSol", (0.0, 0.0, 1.0, 0.0)), ("Color", (1.0, 1.0, 1.0, 1.0)),
        ("ColorBajo", (0.4, 0.42, 0.46, 1.0)), ("ColorSol", (0.5, 0.45, 0.35, 1.0))))
    make_smoke(folder)
    make_unlit("M_Lethes_Lluvia", folder, RAIN_CODE, (
        ("Columnas", 200.0), ("Largo", 90.0), ("Grueso", 0.03), ("Inclina", 0.0), ("Caida", 0.0), ("Densidad", 0.5), ("Opacidad", 0.3),
        ("Color", (0.5, 0.52, 0.55, 1.0))))


def make_gestures():
    """The animations of game/Datos/gestos.json, by script (gestos_crear.py, docs/tareas-pc.md 3.36)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import gestos_crear
    return gestos_crear.make()


def make_trees(pieces=True):
    """The trees and shrubs of the valley, by script, until Fab's (arboles_crear.py)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import arboles_crear
    return arboles_crear.make(globals(), pieces)


def make_mountain():
    """The burnt ground and the flames of the mountain (monte_crear.py, docs/tareas-pc.md 3.40)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import monte_crear
    return monte_crear.make(globals())


def make_turf():
    """The grass, the dead leaves and the heather at one's feet (suelo_crear.py)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import suelo_crear
    return suelo_crear.make(globals())


def make_clothes():
    """The provisional clothes of the people on the mannequin's skeleton (ropa_crear.py, docs/tareas-pc.md 3.37)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import ropa_crear
    return ropa_crear.make(globals())


def make_fleece():
    """The raw wool of whoever spins (copo_crear.py)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import copo_crear
    return copo_crear.make(globals())


def make_hair():
    """The hair, the beards and the bands of the brow (pelo_crear.py)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import pelo_crear
    return pelo_crear.make(globals())


def make_hairstyles(pieces=True):
    """Our own hairstyles, beards and bands (pelo_poner.py; game/Fuentes/Personas/Pelo, tareas-pc 10.6)."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import pelo_poner
    return pelo_poner.make(globals(), pieces)


def make_fab():
    """What of Fab is downloaded, on the scene (fab_montar.py, game/Fuentes/Fab/montaje.json): returns its FAB line."""
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import fab_montar
    return fab_montar.make(globals())


def make_paint(source_dir, dest, paint):
    """M_Lethes_Pintar (manifest of Solares, "pintar"; docs/tareas-pc.md 3.30): the veil of the zones as one decal over
    the relief, so that it lies on the ground whatever its shape."""
    material = new_material("M_Lethes_Pintar", dest)
    mel = unreal.MaterialEditingLibrary
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    maps = {name: import_map(os.path.join(source_dir, "T_Pintar_%s.png" % name), dest, "T_Pintar_" + name, "ORM")
            for name in ("Campo", "Pasto", "Losa", "Borde")}
    inputs = [("UV", expression(material, unreal.MaterialExpressionTextureCoordinate, -900, -600))]
    for row, name in enumerate(["Mascara"] + sorted(maps)):
        e = expression(material, unreal.MaterialExpressionTextureObjectParameter, -900, -450 + row * 220)
        e.set_editor_property("parameter_name", name)
        e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        e.set_editor_property("texture", maps.get(name, maps["Losa"]))
        inputs.append((name, e))
    scalar, vector = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter
    kinds = paint["tipos"]
    for row, (name, colour) in enumerate((("ColorCampo", kinds["campo"]["color"]), ("ColorPasto", kinds["pasto"]["color"]),
                                          ("ColorOtra", "#e8dbbb"))):
        inputs.append((name, parameter(material, vector, name, srgb(colour), -1300, -450 + row * 200)))
    for row, (name, value) in enumerate((("Encima", 0.0), ("Opacidad", 0.33), ("OpacidadLosa", 0.4))):
        inputs.append((name, parameter(material, scalar, name, value, -1300, 250 + row * 100)))
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    rows = []
    for name, _source in inputs:
        row = unreal.CustomInput()
        row.set_editor_property("input_name", name)
        rows.append(row)
    custom.set_editor_property("inputs", rows)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", PAINT_CODE.strip())
    for name, source in inputs:
        connect(source, "", custom, name)
    for prop, channels in ((unreal.MaterialProperty.MP_BASE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    rough = expression(material, unreal.MaterialExpressionConstant, -200, 400)
    rough.set_editor_property("r", 0.95)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)


def import_prints(source_dir, dest):
    """The footprints in the mud (game/Fuentes/Huellas, tools/render/huellas_juego.py; docs/tareas-pc.md 3.29): the
    maps BC, N and ORM of each print and step, and MI_Huella_<species>_<step> and MI_Rastro_Tira_<step>."""
    with open(os.path.join(source_dir, "manifiesto.json"), encoding="utf-8") as f:
        manifest = json.load(f)
    unreal.EditorAssetLibrary.make_directory(dest)
    stems = [p["texturas"][step].split("_{")[0] for p in manifest["piezas"] + [manifest["tira"]] for step in p["texturas"]]
    maps = {}
    for stem in stems:
        for kind in ("ORM", "BC", "N"):
            name = "%s_%s" % (stem, kind)
            maps[name] = import_map(os.path.join(source_dir, name + ".png"), dest, name, kind)
    PRINT_MASK[0] = maps[stems[0] + "_ORM"]
    master = make_decal_master(PRINT, True)
    mel = unreal.MaterialEditingLibrary
    for stem in stems:
        mi = new_instance("MI" + stem[1:], dest, master)
        for param, kind in (("Color", "BC"), ("Normal", "N"), ("ORM", "ORM")):
            mel.set_material_instance_texture_parameter_value(mi, param, maps["%s_%s" % (stem, kind)])
        unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    unreal.EditorAssetLibrary.save_directory(dest, True, True)
    return len(stems)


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
    allow_use(material, "MATUSAGE_INSTANCED_STATIC_MESHES")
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


def lod_slot_problems(mesh, lods):
    """Each LOD must draw with the slots its FBX has (a section in another slot is a wrong material seen from afar)."""
    sms = subsystem("StaticMeshEditorSubsystem")
    if sms is None or not hasattr(sms, "get_lod_material_slot"):
        return ["%s: material slots of the LODs not readable" % mesh.get_name()]
    names = [slot_base(str(sm.get_editor_property("material_slot_name")))
             for sm in mesh.get_editor_property("static_materials")]
    out = []
    for index, lod in enumerate(lods):
        slots = [sms.get_lod_material_slot(mesh, index, section) for section in range(mesh.get_num_sections(index))]
        have = set(names[s] if 0 <= s < len(names) else "?" for s in slots)
        if have != set(lod["slots"]):
            out.append("%s LOD%d: pinta con %s, se esperaban %s" % (
                mesh.get_name(), index, sorted(have), sorted(set(lod["slots"]))))
    return out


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


def unreal_box(lod):
    """The box of a piece in Unreal's frame; a manifest with only Blender's ("caja_cm") has the Y flipped."""
    if "caja_unreal_cm" in lod:
        return lod["caja_unreal_cm"]
    lo, hi = lod["caja_cm"]
    return [[lo[0], -hi[1], lo[2]], [hi[0], -lo[1], hi[2]]]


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
    # The materials go in BEFORE the LODs: set_lod_from_static_mesh matches the slots by their material, and with
    # none assigned they are all the same default one (every section of the LOD would fall into the first slot).
    assign_slots(mesh, instances)
    for index, lod in enumerate(lods[1:], start=1):
        temp_name = "%s_LOD%d" % (name, index)
        temp = import_fbx(os.path.join(source_dir, lod["archivo"]), temp_dir, temp_name)
        assign_slots(temp, instances)
        copy_lod(mesh, index, temp)
        unreal.EditorAssetLibrary.delete_asset(temp_dir + "/" + temp_name)
    if unreal.EditorAssetLibrary.does_directory_exist(temp_dir):
        unreal.EditorAssetLibrary.delete_directory(temp_dir)
    sizes = set_screen_sizes(mesh, screen_sizes[:len(lods)])
    slots = assign_slots(mesh, instances)
    collision = set_collision(mesh, piece.get("colision", True) and not any(tag in name for tag in NO_COLLISION))
    problems = []
    sockets = ensure_sockets(mesh, piece.get("agarres", []), problems)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    n = lod_count(mesh)
    if n != len(lods):
        problems.append("%s: %d LOD, se esperaban %d" % (name, n, len(lods)))
    bounds = check_bounds(mesh, unreal_box(lods[0]))
    if bounds:
        problems.append(bounds)
    problems.extend(lod_slot_problems(mesh, lods))
    want = set(s for lod in lods for s in lod["slots"])
    have = set(slot_base(s) for s in slots)
    if want != have:
        problems.append("%s: slots %s, se esperaban %s" % (name, sorted(have), sorted(want)))
    log("%s: %d LOD, slots %s, pantalla %s, colision %s%s" % (name, n, ",".join(sorted(have)), sizes, collision,
                                                         (", sockets %s" % sockets) if sockets else ""))
    return problems


def ensure_sockets(mesh, grips, problems):
    """The grips of a hand tool as static mesh sockets: the FBX importer makes them from the SOCKET_ empties; the
    ones that did not come in are made here from "unreal" of the manifest (location in cm, roll/pitch/yaw)."""
    if not grips:
        return ""
    made = 0
    for grip in grips:
        name = grip["socket"]
        try:
            if mesh.find_socket(name) is not None:
                continue
            socket = unreal.new_object(unreal.StaticMeshSocket, outer=mesh)
            socket.set_editor_property("socket_name", name)
            x, y, z = grip["unreal"]["ubicacion_cm"]
            roll, pitch, yaw = grip["unreal"]["rotacion"]
            socket.set_editor_property("relative_location", unreal.Vector(x, y, z))
            socket.set_editor_property("relative_rotation", unreal.Rotator(roll, pitch, yaw))
            mesh.add_socket(socket)
            made += 1
        except Exception as error:  # noqa: BLE001
            problems.append("%s: no se pudo crear el socket %s (%s)" % (mesh.get_name(), name, error))
    missing = [g["socket"] for g in grips if mesh.find_socket(g["socket"]) is None]
    if missing:
        problems.append("%s: faltan los sockets %s" % (mesh.get_name(), ", ".join(missing)))
    return "%d (%d hechos desde el manifiesto)" % (len(grips), made)


# ------------------------------------------------------------------------------------------ animals
def make_animal_master():
    """Opaque, used with skeletal meshes: mix(Color, ColorClaro, B) * (1 - 0.65 R), then mud by G."""
    path = MATERIALS + "/" + ANIMAL
    mel = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)  # in place: the coats and their meshes keep it
        mel.delete_all_material_expressions(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ANIMAL, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    try:
        material.set_editor_property("used_with_skeletal_mesh", True)
    except Exception as error:  # noqa: BLE001
        warn("%s: used_with_skeletal_mesh not set (%s)" % (ANIMAL, error))
    colour = expression(material, unreal.MaterialExpressionVectorParameter, -1400, -300)
    colour.set_editor_property("parameter_name", "Color")
    colour.set_editor_property("default_value", unreal.LinearColor(0.06, 0.03, 0.015, 1.0))
    pale = expression(material, unreal.MaterialExpressionVectorParameter, -1400, -100)
    pale.set_editor_property("parameter_name", "ColorClaro")
    pale.set_editor_property("default_value", unreal.LinearColor(0.3, 0.25, 0.18, 1.0))
    rough = expression(material, unreal.MaterialExpressionScalarParameter, -400, 250)
    rough.set_editor_property("parameter_name", "Aspereza")
    rough.set_editor_property("default_value", 0.85)
    vc = expression(material, unreal.MaterialExpressionVertexColor, -1600, 150)
    light = expression(material, unreal.MaterialExpressionLinearInterpolate, -1150, -200)
    connect(colour, "", light, "A")
    connect(pale, "", light, "B")
    connect(vc, "B", light, "Alpha")
    dark = expression(material, unreal.MaterialExpressionLinearInterpolate, -1150, 50)
    dark.set_editor_property("const_a", 1.0)
    dark.set_editor_property("const_b", 0.35)
    connect(vc, "R", dark, "Alpha")
    tinted = expression(material, unreal.MaterialExpressionMultiply, -900, -100)
    connect(light, "", tinted, "A")
    grained = expression(material, unreal.MaterialExpressionMultiply, -1000, 50)
    connect(dark, "", grained, "A")
    connect(add_grain(material, -1700, 500), "", grained, "B")
    connect(grained, "", tinted, "B")
    mud = expression(material, unreal.MaterialExpressionConstant3Vector, -900, 100)
    mud.set_editor_property("constant", unreal.LinearColor(MUD[0], MUD[1], MUD[2], 1.0))
    base = expression(material, unreal.MaterialExpressionLinearInterpolate, -650, -50)
    connect(tinted, "", base, "A")
    connect(mud, "", base, "B")
    connect(vc, "G", base, "Alpha")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    allow_use(material, "MATUSAGE_SKELETAL_MESH")
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def coat_grain(skeleton):
    return "lana" if "oveja" in skeleton.lower() else "pelo"


def animal_instance(master, dest, name, colour, pale, rough, grain=""):
    if unreal.EditorAssetLibrary.does_asset_exist(dest + "/" + name):
        unreal.EditorAssetLibrary.delete_asset(dest + "/" + name)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mi = tools.create_asset(name, dest, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    mel.set_material_instance_vector_parameter_value(mi, "ColorClaro", unreal.LinearColor(pale[0], pale[1], pale[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Aspereza", rough)
    set_grain(mi, grain)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


def refresh_coats():
    """The master of the animals again and the grain of their coats, in place, without importing a mesh (-Solo Pelaje)."""
    make_animal_master()
    with open(os.path.join(ANIMALS[0], "manifiesto.json"), encoding="utf-8") as f:
        skeletons = json.load(f)["esqueletos"]
    done = 0
    for sk in skeletons:
        for k in range(len(sk["capas"])):
            path = "%s/MI_%s_Capa%d" % (ANIMALS[1], sk["nombre"], k)
            coat = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
            if coat is None:
                raise Failure("no existe %s: primero cabanas.ps1 -Solo Animales" % path)
            set_grain(coat, coat_grain(sk["nombre"]))
            unreal.EditorAssetLibrary.save_loaded_asset(coat, False)
            done += 1
    return done


def set_options(data, what, pairs):
    for name, value in pairs:
        try:
            data.set_editor_property(name, value)
        except Exception as error:  # noqa: BLE001
            warn("%s option %s not set (%s)" % (what, name, error))


def skeletal_options(skeleton):
    ui = unreal.FbxImportUI()
    set_options(ui, "skeletal", (("import_mesh", True), ("import_as_skeletal", True), ("import_materials", False),
                                 ("import_textures", False), ("import_animations", False),
                                 ("create_physics_asset", skeleton is None),
                                 ("automated_import_should_detect_type", False),
                                 ("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)))
    if skeleton is not None:
        set_options(ui, "skeletal", (("skeleton", skeleton),))
    data = ui.get_editor_property("skeletal_mesh_import_data")
    set_options(data, "skeletal", (("import_uniform_scale", 1.0), ("convert_scene", True), ("convert_scene_unit", False),
                                   ("import_morph_targets", False), ("use_t0_as_ref_pose", False),
                                   ("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE),
                                   ("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)))
    return ui


def animation_options(skeleton):
    ui = unreal.FbxImportUI()
    set_options(ui, "animation", (("import_mesh", False), ("import_as_skeletal", True), ("import_materials", False),
                                  ("import_textures", False), ("import_animations", True), ("skeleton", skeleton),
                                  ("automated_import_should_detect_type", False),
                                  ("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)))
    data = ui.get_editor_property("anim_sequence_import_data")
    set_options(data, "animation", (("import_uniform_scale", 1.0), ("convert_scene", True), ("convert_scene_unit", False),
                                    ("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME),
                                    ("import_bone_tracks", True), ("remove_redundant_keys", False)))
    return ui


def run_import(path, folder, name, options):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    try:
        return [str(p) for p in task.get_editor_property("imported_object_paths")]
    except Exception:  # noqa: BLE001
        return []


def import_skeletal(path, folder, name, skeleton):
    run_import(path, folder, name, skeletal_options(skeleton))
    mesh = unreal.load_asset(folder + "/" + name)
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise Failure("%s: the import gave no SkeletalMesh %s/%s" % (os.path.basename(path), folder, name))
    return mesh


def skeleton_of(mesh):
    for get in (lambda: mesh.get_editor_property("skeleton"), lambda: mesh.skeleton):
        try:
            sk = get()
            if sk is not None:
                return sk
        except Exception:  # noqa: BLE001
            continue
    raise Failure("%s: no skeleton after the import" % mesh.get_name())


def skeletal_lod(mesh, index, path):
    attempts = []
    sms = subsystem("SkeletalMeshEditorSubsystem")
    if sms is not None and hasattr(sms, "import_lod"):
        attempts.append(("SkeletalMeshEditorSubsystem.import_lod", lambda: sms.import_lod(mesh, index, path)))
    lib = getattr(unreal, "EditorSkeletalMeshLibrary", None)
    if lib is not None and hasattr(lib, "import_lod"):
        attempts.append(("EditorSkeletalMeshLibrary.import_lod", lambda: lib.import_lod(mesh, index, path)))
    for label, call in attempts:
        try:
            got = call()
        except Exception as error:  # noqa: BLE001
            warn("LOD%d of %s: %s failed (%s)" % (index, mesh.get_name(), label, error))
            continue
        if isinstance(got, int) and got != index:
            warn("LOD%d of %s: %s returned %d" % (index, mesh.get_name(), label, got))
            continue
        log("LOD%d of %s: %s" % (index, mesh.get_name(), label))
        return
    raise Failure("LOD%d of %s: no method worked (see the warnings above)" % (index, mesh.get_name()))


def skeletal_lod_count(mesh):
    sms = subsystem("SkeletalMeshEditorSubsystem")
    for obj in (sms, getattr(unreal, "EditorSkeletalMeshLibrary", None)):
        if obj is not None and hasattr(obj, "get_lod_count"):
            try:
                return int(obj.get_lod_count(mesh))
            except Exception:  # noqa: BLE001
                continue
    try:
        return len(mesh.get_editor_property("lod_info"))
    except Exception:  # noqa: BLE001
        return -1


def skeletal_screen_sizes(mesh, sizes):
    try:
        infos = list(mesh.get_editor_property("lod_info"))
        for info, size in zip(infos, sizes):
            screen = info.get_editor_property("screen_size")
            screen.set_editor_property("default", size)
            info.set_editor_property("screen_size", screen)
        mesh.set_editor_property("lod_info", infos)
        return "si"
    except Exception as error:  # noqa: BLE001
        warn("%s: LOD screen sizes left automatic (%s)" % (mesh.get_name(), error))
        return "auto"


def skeletal_slots(mesh, instances):
    try:
        materials = list(mesh.get_editor_property("materials"))
    except Exception as error:  # noqa: BLE001
        raise Failure("%s: materials not readable (%s)" % (mesh.get_name(), error))
    names = []
    for sm in materials:
        name = str(sm.get_editor_property("material_slot_name"))
        names.append(name)
        mi = instances.get(slot_base(name))
        if mi is None:
            warn("%s: slot %s is not one of the manifest" % (mesh.get_name(), name))
            continue
        sm.set_editor_property("material_interface", mi)
    mesh.set_editor_property("materials", materials)
    return names


def skeletal_bounds(mesh):
    for get in ("get_imported_bounds", "get_bounds"):
        if hasattr(mesh, get):
            try:
                b = getattr(mesh, get)()
                o, e = b.origin, b.box_extent
                return [(o.x - e.x, o.x + e.x), (o.y - e.y, o.y + e.y), (o.z - e.z, o.z + e.z)]
            except Exception:  # noqa: BLE001
                continue
    return None


def import_animation(path, folder, name, skeleton):
    paths = run_import(path, folder, name, animation_options(skeleton))
    anim = unreal.load_asset(folder + "/" + name)
    if not isinstance(anim, unreal.AnimSequence):  # the FBX importer may add the take name to the asset name
        for p in paths + [str(a) for a in unreal.EditorAssetLibrary.list_assets(folder, False, False)]:
            if p.split("/")[-1].split(".")[0].startswith(name):
                candidate = unreal.load_asset(p.split(".")[0])
                if isinstance(candidate, unreal.AnimSequence):
                    anim = candidate
                    break
    if not isinstance(anim, unreal.AnimSequence):
        raise Failure("%s: the import gave no AnimSequence %s/%s" % (os.path.basename(path), folder, name))
    return anim


def anim_length(anim):
    for get in (lambda: anim.get_play_length(), lambda: unreal.AnimationLibrary.get_sequence_length(anim),
                lambda: anim.get_editor_property("sequence_length")):
        try:
            return float(get())
        except Exception:  # noqa: BLE001
            continue
    return None


def import_animals(source_dir, dest):
    """Returns (problems, meshes, skeletons, animations)."""
    with open(os.path.join(source_dir, "manifiesto.json"), encoding="utf-8") as f:
        manifest = json.load(f)
    unreal.EditorAssetLibrary.make_directory(dest)
    master = make_animal_master()
    fixed = {}
    for slot, look in manifest["fijos"].items():
        fixed[slot] = animal_instance(master, MATERIALS, "MI_animal_" + slot, look["Color"], look["ColorClaro"],
                                      SLOT_LOOK.get(slot, ((0, 0, 0), 0.6))[1])
    problems = []
    meshes = anims = 0
    sizes = manifest.get("lod_pantalla", [1.0, 0.3, 0.1])
    fps = manifest.get("fps", 30)
    for sk in manifest["esqueletos"]:
        coats = [animal_instance(master, dest, "MI_%s_Capa%d" % (sk["nombre"], k), c["Color"], c["ColorClaro"],
                                 0.9, coat_grain(sk["nombre"])) for k, c in enumerate(sk["capas"])]
        instances = dict(fixed)
        instances["pelo"] = instances["lana"] = coats[0]
        skeleton = None
        for piece in [p for p in manifest["piezas"] if p["esqueleto"] == sk["nombre"]]:
            name = piece["nombre"]
            try:
                lods = piece["lods"]
                mesh = import_skeletal(os.path.join(source_dir, lods[0]["archivo"]), dest, name, skeleton)
                if skeleton is None:
                    skeleton = skeleton_of(mesh)
                for index, lod in enumerate(lods[1:], start=1):
                    skeletal_lod(mesh, index, os.path.join(source_dir, lod["archivo"]))
                screen = skeletal_screen_sizes(mesh, sizes[:len(lods)])
                slots = skeletal_slots(mesh, instances)
                unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
                n = skeletal_lod_count(mesh)
                if n != len(lods):
                    problems.append("%s: %d LOD, se esperaban %d" % (name, n, len(lods)))
                got = skeletal_bounds(mesh)
                lo, hi = lods[0]["caja_unreal_cm"]
                if got is None:
                    warn("%s: bounds not readable" % name)
                elif any(abs(got[k][0] - lo[k]) > 3.0 or abs(got[k][1] - hi[k]) > 3.0 for k in range(3)):
                    problems.append("%s: caja %s cm, esperada %s" % (
                        name, [(round(a), round(b)) for a, b in got], [(round(a), round(b)) for a, b in zip(lo, hi)]))
                want = set(s for lod in lods for s in lod["slots"])
                have = set(slot_base(s) for s in slots)
                if want != have:
                    problems.append("%s: slots %s, se esperaban %s" % (name, sorted(have), sorted(want)))
                meshes += 1
                log("%s: %d LOD, slots %s, pantalla %s, esqueleto %s" % (name, n, ",".join(sorted(have)), screen,
                                                                        skeleton.get_name()))
            except Failure as error:
                problems.append(str(error))
            except Exception:  # noqa: BLE001
                problems.append("%s: excepcion de Python:\n%s" % (name, traceback.format_exc()))
        if skeleton is None:
            problems.append("%s: sin esqueleto, no se importan sus animaciones" % sk["nombre"])
            continue
        for a in sk["animaciones"]:
            try:
                anim = import_animation(os.path.join(source_dir, a["archivo"]), dest, a["nombre"], skeleton)
                if a.get("bucle"):
                    try:
                        anim.set_editor_property("loop", True)
                    except Exception as error:  # noqa: BLE001
                        warn("%s: loop not set (%s)" % (a["nombre"], error))
                unreal.EditorAssetLibrary.save_loaded_asset(anim, False)
                length = anim_length(anim)
                if length is None:
                    warn("%s: length not readable" % a["nombre"])
                elif abs(length - a["segundos"]) > 0.5 / fps:
                    problems.append("%s: dura %.3f s, se esperaban %.3f" % (a["nombre"], length, a["segundos"]))
                anims += 1
            except Failure as error:
                problems.append(str(error))
            except Exception:  # noqa: BLE001
                problems.append("%s: excepcion de Python:\n%s" % (a["nombre"], traceback.format_exc()))
    unreal.EditorAssetLibrary.save_directory(dest, True, True)
    return problems, meshes, len(manifest["esqueletos"]), anims


def main():
    sets = [(src, dest) for src, dest in SETS if os.path.isfile(os.path.join(src, "manifiesto.json"))]
    # cabanas.ps1 -Solo Campos,Animales: only those folders of game/Fuentes (all of them takes 10 to 25 minutes).
    only = [name for name in os.environ.get("LETHES_SOLO", "").split(",") if name]
    if only:
        known = [os.path.basename(src) for src, _dest in sets] + [os.path.basename(ANIMALS[0]), os.path.basename(PRINTS[0]), "Materiales", "Pintar", "Gente", "Cielo", "Gestos", "Arboles", "Suelo", "Pelaje", "Ropa", "Pelo", "Peinados", "PeinadosMaterial", "Copo", "Fab", "Monte", "ArbolesMaterial"]
        lost = [name for name in only if name not in known]
        if lost:
            raise Failure("-Solo: no hay carpeta %s (hay %s)" % (", ".join(lost), ", ".join(known)))
        sets = [(src, dest) for src, dest in sets if os.path.basename(src) in only]
    with_animals = not only or os.path.basename(ANIMALS[0]) in only
    with_prints = not only or os.path.basename(PRINTS[0]) in only
    scripted = {
        "Gestos": lambda: "%d gestos en /Game/Castro/Gestos" % make_gestures(),
        "Arboles": lambda: "%d arboles y arbustos en /Game/Castro/Arboles" % make_trees(),
        "ArbolesMaterial": lambda: "los materiales de %d arboles y arbustos" % make_trees(False),
        "Monte": make_mountain,
        "Ropa": make_clothes,
        "Pelo": lambda: "%d cortes de pelo en /Game/Castro/Pelo" % make_hair(),
        "Peinados": make_hairstyles,
        "PeinadosMaterial": lambda: make_hairstyles(False),
        "Copo": make_fleece,
        "Pelaje": lambda: "el pelaje de %d capas de animales" % refresh_coats(),
        "Suelo": lambda: "%d matas del suelo en /Game/Castro/Suelo" % make_turf(),
        "Cielo": lambda: make_sky() or "las nubes, la lluvia y el humo en /Game/Cielo",
        # After the full import (the MI_<slot> of the huts must be there); cabanas.ps1 runs terreno.ps1 next.
        "Fab": lambda: "fab montado; " + make_fab(),
        "Gente": lambda: make_people() or "el material de la gente en /Game/Castro/Gente/M_Lethes_Gente",
    }
    if only and all(name in scripted for name in only):  # several of them in one go of the editor
        unreal.log("CABANAS: OK " + "; ".join(scripted[name]() for name in only))
        return
    if only == ["Pintar"]:
        # Only the veil of the zones, in a minute: nothing else is touched.
        source_dir, dest = next((src, to) for src, to in SETS if os.path.basename(src) == "Solares")
        with open(os.path.join(source_dir, "manifiesto.json"), encoding="utf-8") as f:
            make_paint(source_dir, dest, json.load(f)["pintar"])
        unreal.EditorAssetLibrary.save_directory(dest, True, True)
        unreal.log("CABANAS: OK la veladura de las zonas en %s/M_Lethes_Pintar" % dest)
        return
    if not sets and not with_animals and not with_prints and "Materiales" not in only:
        raise Failure("no hay manifiesto en game/Fuentes: genera las piezas con tools/render/cabanas_juego.py")
    unreal.EditorAssetLibrary.make_directory(MATERIALS)
    master = make_master()
    impostor_master = None
    crop_master = None
    inside_master = None
    problems = []
    done = total = 0
    extras = []
    instances = {}
    for source_dir, dest in sets:
        with open(os.path.join(source_dir, "manifiesto.json"), encoding="utf-8") as f:
            manifest = json.load(f)
        unreal.EditorAssetLibrary.make_directory(dest)
        crops = manifest.get("maestro_cultivo", {}).get("colores_cultivo", {})
        if crops and crop_master is None:
            crop_master = make_crop_master()
        for slot, colours in crops.items():
            instances[slot] = crop_instance(crop_master, slot, colours, SLOT_LOOK.get(slot, ((0, 0, 0), 0.8))[1])
        # A piece may use a slot of another folder that the manifest does not describe again (the ghost huts).
        used = [slot for piece in manifest["piezas"] for lod in piece["lods"] for slot in lod["slots"]]
        for slot in list(manifest["slots"]) + sorted(set(used) - set(manifest["slots"])):
            if slot in INSIDE_LOOK and slot not in instances:
                if inside_master is None:
                    inside_master = make_inside_master()
                instances[slot] = inside_instance(inside_master, slot)
            if slot != "impostor" and slot not in instances:
                instances[slot] = make_instance(master, slot)
        if any("impostor" in p for p in manifest["piezas"]) and impostor_master is None:
            impostor_master = make_impostor_master()
        if "fantasma" in manifest:
            make_ghost(manifest["fantasma"])
            make_paint(source_dir, dest, manifest["pintar"])
            extras.append("Solares: cabana fantasma, la veladura de las zonas y %d surcos" % import_furrows(source_dir, dest, manifest["pintar"]["texturas"]))
        if "colocacion" in manifest:
            names = set(p["nombre"] for p in manifest["piezas"])
            lost = sorted(set(c["pieza"] for c in manifest["colocacion"]) - names)
            if lost:
                problems.append("%s: colocacion con piezas que no estan: %s" % (dest, ", ".join(lost)))
            extras.append("%s: %d colocaciones y %d humos" % (dest.split("/")[-1], len(manifest["colocacion"]),
                                                             len(manifest.get("humos", []))))
        if "escalones" in manifest:
            names = set(p["nombre"] for p in manifest["piezas"])
            lost = sorted(set(e["pieza"] for m in manifest["escalones"].values() for e in m["piezas"]) - names)
            if lost:
                problems.append("%s: escalones con piezas que no estan: %s" % (dest, ", ".join(lost)))
            extras.append("Montones: %d escalones" % sum(len(m["piezas"]) for m in manifest["escalones"].values()))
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
    if only:
        refresh_instances(master, instances)
    if with_animals and os.path.isfile(os.path.join(ANIMALS[0], "manifiesto.json")):
        found, meshes, skeletons, anims = import_animals(*ANIMALS)
        problems += found
        done += meshes
        extras.append("Animales: %d mallas con esqueleto, %d esqueletos y %d animaciones" % (meshes, skeletons, anims))
    if with_prints and os.path.isfile(os.path.join(PRINTS[0], "manifiesto.json")):
        extras.append("Huellas: %d calcas" % import_prints(*PRINTS))
    if not only:
        make_people()
        make_sky()
        make_gestures()
        make_mountain()
        make_trees()
        make_fleece()
        try:     # a full import remakes MI_<slot> from the plain master: Fab goes on again, never stopping the import
            extras.append(make_fab())
        except Exception:  # noqa: BLE001
            warn("Fab not mounted:\n%s" % traceback.format_exc())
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
