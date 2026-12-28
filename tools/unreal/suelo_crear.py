"""The grass, the dead leaves and the low heather at one's feet (ALethesTurf) and the colours of the ground by season.

Four meshes in /Game/Castro/Suelo, a tuft each, with two LOD (near, all its blades; far, a few wide ones): SM_Suelo_Hierba,
SM_Suelo_Hojas, SM_Suelo_Brezo and, on the bare earth, SM_Suelo_Piedras. No textures and nothing cut out by alpha: the blades are triangles, so that the laptop
does not paint the same pixel many times. Their material (M_Lethes_Suelo) takes the colour of the ground under them, that of
its layer in game/Fuentes/Terreno/colores_juego.json on the day of the year; the ground itself (terreno_nivel.py) takes the
same lines (tone_code). Run with tools/unreal/cabanas.ps1 -Solo Suelo, after terreno.ps1 (which makes the noise of the
ground, T_RuidoSuelo).

"python tools/unreal/suelo_crear.py CARPETA" writes the FBX there and checks them, without Unreal. UV of the meshes: U, the
tone of each blade (0 to 1); V, how high (0 the ground, 1 the tip). Shapes and colours: the studio's, [RECONSTRUCCION].
"""
import json
import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import arboles_crear  # noqa: E402 - the mesh and the FBX of the trees

FOLDER = "/Game/Castro/Suelo"
COLOURS = os.path.join(HERE, "..", "..", "game", "Fuentes", "Terreno", "colores_juego.json")
NOISE = "/Game/Terreno/Capas/T_RuidoSuelo"
HEIGHTS = {"Hierba": 30.0, "Hojas": 6.0, "Brezo": 26.0, "Piedras": 4.0}  # cm at scale 1 (LethesTurfRules::HeightCm)
LAYERS = {"Hierba": "hierba", "Hojas": "hojarasca", "Brezo": "brezal", "Piedras": "roca"}
PATCHY = ("brezal", "hojarasca")  # low scrub and moss grow in patches: the two tones by clumps, not mixed


def linear(rgb):
    return "float3(%s)" % ", ".join("%.5f" % ((c / 255.0) ** 2.2) for c in rgb)


def tone_code(layer, colours):
    """HLSL: float3 <layer>_a and <layer>_b, the two tones of a layer on the day Today."""
    keys = colours.get("estaciones", {}).get(layer)
    if not keys:
        first, second = colours["capas"][layer]
        return ["float3 %s_a = %s;" % (layer, linear(first)), "float3 %s_b = %s;" % (layer, linear(second))]
    rows = ["float %s_d = Today < %d.0 ? Today + 365.0 : Today;" % (layer, keys[0][0])]
    for k, side in ((1, "a"), (2, "b")):
        rows.append("float3 %s_%s = %s;" % (layer, side, linear(keys[0][k])))
        for at in range(1, len(keys) + 1):
            before, after = keys[at - 1], keys[at % len(keys)]
            until = after[0] + (365 if at == len(keys) else 0)
            rows.append("%s_%s = lerp(%s_%s, %s, saturate((%s_d - %d.0) / %d.0));" % (
                layer, side, layer, side, linear(after[k]), layer, before[0], until - before[0]))
    return rows


# How the two tones mix from place to place and how the light of the ground varies (Near, Wide: T_RuidoSuelo at 26 and 97 m).
# Under the grass the ground is dark near the eyes, where its blades are drawn (Reach: ALethesTurf), and as always farther.
UNDER = "lerp(0.55, 1.0, smoothstep(2000.0, 3000.0, distance(P.xy, Eyes.xy)))"
MIX = ["float t = saturate(0.15 + 0.7 * (0.45 * Near.r + 0.55 * Wide.g) + 0.5 * (Near.b - 0.5));",
       "float clumps = saturate((Near.b * 0.7 + Wide.b * 0.3 - 0.36) * 4.0);"]
SHADE = "(0.80 + 0.40 * Wide.r) * (0.86 + 0.28 * Near.g)"
NEAR_UV = "return float2(P.x * 0.83 - P.y * 0.56, P.x * 0.56 + P.y * 0.83) / 2600.0;"
WIDE_UV = "return P.yx / 9700.0;"


def mixed(layer):
    return "lerp(%s_a, %s_b, %s)" % (layer, layer, "clumps" if layer in PATCHY else "t")


def read_colours():
    with open(COLOURS, encoding="utf-8") as f:
        return json.load(f)


# ---------------------------------------------------------------------------------------------- meshes
def blade(mesh, root, way, long, wide, bend, tone, height, pieces, start=0.0):
    """A blade: a strip that leans that way and ends in a point. V is its height over the height of the mesh."""
    side = (-math.sin(way), math.cos(way), 0.0)
    rows = []
    for k in range(pieces + 1):
        share = k / float(pieces)
        out = bend * long * share * share
        z = math.sqrt(max(long * long - (bend * long) ** 2, 0.0)) * share * (1.0 - 0.15 * bend * share)
        rows.append((root[0] + math.cos(way) * out, root[1] + math.sin(way) * out, root[2] + z, wide * (1.0 - share) ** 0.7 / 2.0))
    up = (0.0, 0.0, 1.0)
    for k in range(pieces):
        a, b = rows[k], rows[k + 1]
        v0, v1 = (max(start, min(1.0, row[2] / height)) for row in (a, b))
        four = [(a[0] - side[0] * a[3], a[1] - side[1] * a[3], a[2]), (a[0] + side[0] * a[3], a[1] + side[1] * a[3], a[2]),
                (b[0] + side[0] * b[3], b[1] + side[1] * b[3], b[2]), (b[0] - side[0] * b[3], b[1] - side[1] * b[3], b[2])]
        if k < pieces - 1:
            mesh.quad(0, four, [up] * 4, [(tone, v0), (tone, v0), (tone, v1), (tone, v1)])
        else:
            first = len(mesh.points)
            mesh.points += four[:3]
            mesh.faces.append((0, [first, first + 1, first + 2], [up] * 3, [(tone, v0), (tone, v0), (tone, v1)]))


def grass(lod):
    draw, mesh = random.Random("hierba%d" % lod), arboles_crear.Mesh()
    count, wide, pieces = ((40, 1.35, 2), (13, 3.6, 1))[lod]
    for k in range(count):
        turn, out = k * 2.399963, 34.0 * math.sqrt((k + 0.5) / count)
        root = (math.cos(turn) * out, math.sin(turn) * out, -2.0)
        long = 30.0 * (draw.uniform(0.45, 1.0) if k % 3 else draw.uniform(0.75, 1.1))
        blade(mesh, root, draw.uniform(0, 2 * math.pi), long, wide * draw.uniform(0.7, 1.3), draw.uniform(0.15, 0.75), draw.random(), HEIGHTS["Hierba"], pieces)
    return mesh


def leaves(lod):
    """Dead leaves of oak lying one over another, and a few blades of grass and moss between them."""
    draw, mesh = random.Random("hojas%d" % lod), arboles_crear.Mesh()
    count, large = ((34, 0.85), (11, 1.5))[lod]
    up = (0.0, 0.0, 1.0)
    for k in range(count):
        turn, out = k * 2.399963 + draw.uniform(-0.3, 0.3), 36.0 * math.sqrt((k + 0.5) / count)
        x, y, z = math.cos(turn) * out, math.sin(turn) * out, draw.uniform(0.4, 1.8)
        way, long, half = draw.uniform(0, 2 * math.pi), draw.uniform(3.2, 5.2) * large, draw.uniform(1.6, 2.6) * large
        c, s, curl, tone = math.cos(way), math.sin(way), draw.uniform(0.2, 1.6), draw.random()
        if lod or k % 3:  # most of them, plain: the laptop draws thousands of these tufts
            spots = [(-long, 0.0, 0.0), (-long * 0.1, -half, curl), (long, 0.0, curl * 0.4), (long * 0.2, half, curl)]
            mesh.quad(0, [(x + a * c - b * s, y + a * s + b * c, z + d) for a, b, d in spots], [up] * 4, [(tone, 0.12 + 0.12 * d) for _a, _b, d in spots])
            continue
        # Of oak (Quercus robur): narrow at the stalk, widest past the middle, with round lobes; two of them each side.
        edge = [(-1.0, 0.0), (-0.45, 0.62), (-0.18, 0.30), (0.35, 1.0), (0.55, 0.55), (1.0, 0.18)]
        for turned in (-1, 1):
            first = len(mesh.points)
            spots = [(long * a, turned * half * b, curl * (0.3 + 0.7 * b) if turned > 0 else curl * b * 0.6) for a, b in edge] + [(long * 0.2, 0.0, 0.0)]
            mesh.points += [(x + a * c - b * s, y + a * s + b * c, z + d) for a, b, d in spots]
            for t in range(5):
                three = (first + 6, first + t, first + t + 1)
                mesh.faces.append((0, list(three), [up] * 3, [(tone, 0.12 + 0.12 * spots[k - first][2]) for k in three]))
    for k in range((6, 2)[lod]):
        root = (draw.uniform(-30, 30), draw.uniform(-30, 30), -1.0)
        blade(mesh, root, draw.uniform(0, 2 * math.pi), draw.uniform(6, 11), (0.6, 1.6)[lod], draw.uniform(0.3, 0.7), draw.random(), HEIGHTS["Hojas"], 1, start=0.5)
    return mesh


def heather(lod):
    """Low sprigs, bushy at the top; the flower is in the tone of the upper half."""
    draw, mesh = random.Random("brezo%d" % lod), arboles_crear.Mesh()
    count = (30, 9)[lod]
    for k in range(count):
        turn, out = k * 2.399963, 38.0 * math.sqrt((k + 0.5) / count)
        root, tall, tone = (math.cos(turn) * out, math.sin(turn) * out, -2.0), draw.uniform(12, 26), draw.random()
        for leaf in range((4, 2)[lod]):
            way = 2 * math.pi * leaf / (4, 2)[lod] + draw.uniform(-0.4, 0.4)
            blade(mesh, root, way, tall * draw.uniform(0.7, 1.05), (1.15, 3.6)[lod], draw.uniform(0.2, 0.8), (tone + 0.07 * leaf) % 1.0, HEIGHTS["Brezo"], 1)
    return mesh


def pebbles(lod):
    """Small stones half in the earth: a squashed cap of uneven sides each, smooth."""
    draw, mesh = random.Random("piedras"), arboles_crear.Mesh()
    sides = (7, 4)[lod]
    for k in range(9):
        turn, out = k * 2.399963 + draw.uniform(-0.5, 0.5), 38.0 * math.sqrt((k + 0.5) / 9)
        x, y, size, tone = math.cos(turn) * out, math.sin(turn) * out, 0.9 + 3.4 * draw.random() ** 2.5, draw.random()
        ring = [(x + math.cos(a) * size * w, y + math.sin(a) * size * w, -0.6) for a, w in ((2 * math.pi * i / sides + draw.uniform(-0.3, 0.3), draw.uniform(0.8, 1.35)) for i in range(sides))]
        top = (x + draw.uniform(-0.3, 0.3) * size, y + draw.uniform(-0.3, 0.3) * size, size * draw.uniform(0.45, 0.85))
        if lod and k % 2:
            continue
        middle = (x, y, -0.6 - 0.3 * size)
        shoulder = [tuple(p + (q - p) * draw.uniform(0.28, 0.42) for p, q in zip(low, top))[:2] + (top[2] * draw.uniform(0.72, 0.95),) for low in ring]
        look = lambda p: arboles_crear.unit(arboles_crear.add(p, middle, -1.0))  # noqa: B023, E731
        for i in range(sides):
            a, b, c, d = ring[i], ring[(i + 1) % sides], shoulder[(i + 1) % sides], shoulder[i]
            mesh.quad(0, [a, b, c, d], [look(p) for p in (a, b, c, d)], [(tone, 0.1), (tone, 0.1), (tone, 0.5), (tone, 0.5)])
            first = len(mesh.points)
            mesh.points += [d, c, top]
            mesh.faces.append((0, [first, first + 1, first + 2], [look(d), look(c), look(top)], [(tone, 0.5), (tone, 0.5), (tone, 0.6)]))
    return mesh


MESHES = {"Hierba": grass, "Hojas": leaves, "Brezo": heather, "Piedras": pebbles}


def write_all(folder):
    os.makedirs(folder, exist_ok=True)
    counts = {}
    for name, grow in MESHES.items():
        for lod in (0, 1):
            mesh = grow(lod)
            mesh.faces = [(m, corners, normals, [(u, 1.0 - v) for u, v in uvs]) for m, corners, normals, uvs in mesh.faces]  # Unreal turns V over
            arboles_crear.write_fbx(mesh, os.path.join(folder, "SM_Suelo_%s_LOD%d.fbx" % (name, lod)), "SM_Suelo_" + name, ("Suelo",))
            counts.setdefault(name, []).append(len(mesh.faces))
    return counts


# ---------------------------------------------------------------------------------------------- editor
def make(kit):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals). Returns how many meshes."""
    import unreal
    library, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
    expression, connect, parameter = kit["expression"], kit["connect"], kit["parameter"]
    noise = unreal.load_asset(NOISE) if library.does_asset_exist(NOISE) else None
    if noise is None:
        raise kit["Failure"]("suelo: falta %s (primero terreno.ps1)" % NOISE)
    folder = os.path.join(kit["GAME_DIR"], "Saved", "Suelo")
    write_all(folder)
    library.make_directory(FOLDER)
    colours, season = read_colours(), arboles_crear.season_collection()
    done = 0
    for name, layer in LAYERS.items():
        material = kit["new_material"]("M_Lethes_Suelo_" + name, FOLDER)
        material.set_editor_property("two_sided", True)
        material.set_editor_property("tangent_space_normal", False)

        def custom(code, inputs, kind, x, y):
            node = expression(material, unreal.MaterialExpressionCustom, x, y)  # noqa: B023
            node.set_editor_property("code", code)
            node.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, kind))
            pins = []
            for pin_name in inputs:
                pin = unreal.CustomInput()
                pin.set_editor_property("input_name", pin_name)
                pins.append(pin)
            node.set_editor_property("inputs", pins)
            for pin_name, (source, output) in inputs.items():
                connect(source, output, node, pin_name)
            return node

        place = (expression(material, unreal.MaterialExpressionWorldPosition, -1700, 0), "")
        reads = {}
        for k, (key, code) in enumerate((("Near", NEAR_UV), ("Wide", WIDE_UV))):
            sample = expression(material, unreal.MaterialExpressionTextureSample, -1100, 250 * k)
            sample.set_editor_property("texture", noise)
            sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            connect(custom(code, {"P": place}, "CMOT_FLOAT2", -1400, 250 * k), "", sample, "UVs")
            reads[key] = (sample, "RGB")
        today = expression(material, unreal.MaterialExpressionCollectionParameter, -1100, 520)
        today.set_editor_property("collection", season)
        today.set_editor_property("parameter_name", arboles_crear.DAY)
        uv = (expression(material, unreal.MaterialExpressionTextureCoordinate, -1100, 640), "")
        chance = (expression(material, unreal.MaterialExpressionPerInstanceRandom, -1100, 760), "")
        # At its foot a blade is as dark as the ground between the others; the tip takes the light.
        code = MIX + tone_code(layer, colours) + [
            "float3 low = %s * %s;" % (mixed(layer), SHADE),
            "float own = frac(UV.x * 7.13 + Chance);",
            {"hierba": "low = lerp(low, lerp(hierba_a * 0.8, hierba_b * 1.2, own), 0.75);",
             "hojarasca": "low = hojarasca_a * lerp(0.75, 1.7, own) * %s;" % SHADE,
             "brezal": "low = lerp(low, lerp(brezal_a, brezal_b, own), 0.6);",
             "roca": "low = lerp(roca_a, roca_b * 1.2, own) * 1.35;"}[layer],
            "return low * lerp(%s, saturate(UV.y)) * (0.86 + 0.28 * own);" % {"hierba": "0.34, 1.5", "hojarasca": "0.6, 1.6", "brezal": "0.4, 1.5", "roca": "0.8, 1.3"}[layer]]
        base = custom("\n".join(code), dict(reads, Today=(today, ""), UV=uv, Chance=chance), "CMOT_FLOAT3", -500, 0)
        up = expression(material, unreal.MaterialExpressionVertexNormalWS, -500, 300)  # of the ground, for the blades
        # Laid down on the ground towards the end of their reach, each one a little sooner or later; and the wind.
        tall = expression(material, unreal.MaterialExpressionPerInstanceCustomData, -1100, 880)
        tall.set_editor_property("data_index", 0)
        inputs = {"P": place, "Eyes": (expression(material, unreal.MaterialExpressionCameraPositionWS, -1100, 960), ""), "UV": uv, "Chance": chance, "Tall": (tall, ""),
                  "T": (expression(material, unreal.MaterialExpressionTime, -1100, 1040), ""),
                  "Reach": (parameter(material, unreal.MaterialExpressionScalarParameter, "Alcance", 3600.0, -1100, 1120), ""),
                  "Wind": (parameter(material, unreal.MaterialExpressionScalarParameter, "Viento", 0.3, -1100, 1200), "")}
        move = custom("""float far = distance(P.xy, Eyes.xy) + (Chance - 0.5) * Reach * 0.25;
float gone = smoothstep(Reach * 0.68, Reach * 0.86, far);
float high = saturate(UV.y);
float gust = sin(T * 1.7 + P.x * 0.006 + P.y * 0.0043) + 0.5 * sin(T * 3.9 + P.y * 0.021 + Chance * 6.0);
float sway = gust * high * high * Tall * 0.13 * Wind * %s;
return float3(sway * 0.82, sway * -0.57, -(high * Tall + 4.0) * gone);""" % ("1.0" if layer in ("hierba", "brezal") else "0.0"), inputs, "CMOT_FLOAT3", -500, 700)
        rough, dull = (expression(material, unreal.MaterialExpressionConstant, -300, y) for y in (420, 500))
        rough.set_editor_property("r", 0.92)
        dull.set_editor_property("r", 0.15)
        for node, what in ((base, "MP_BASE_COLOR"), (up, "MP_NORMAL"), (rough, "MP_ROUGHNESS"), (dull, "MP_SPECULAR"), (move, "MP_WORLD_POSITION_OFFSET")):
            if not mel.connect_material_property(node, "", getattr(unreal.MaterialProperty, what)):
                raise kit["Failure"]("suelo: %s no se conecta" % what)
        kit["allow_use"](material, "MATUSAGE_INSTANCED_STATIC_MESHES")
        mel.recompile_material(material)
        library.save_loaded_asset(material, False)

        piece = "SM_Suelo_" + name
        mesh = kit["import_fbx"](os.path.join(folder, piece + "_LOD0.fbx"), FOLDER, piece)
        kit["assign_slots"](mesh, {"Suelo": material})
        other = kit["import_fbx"](os.path.join(folder, piece + "_LOD1.fbx"), kit["TEMP"], piece + "_LOD1")
        kit["assign_slots"](other, {"Suelo": material})
        kit["copy_lod"](mesh, 1, other)
        kit["set_screen_sizes"](mesh, [1.0, 0.1])
        if kit["lod_count"](mesh) != 2:
            raise kit["Failure"]("%s: %d LOD" % (piece, kit["lod_count"](mesh)))
        library.save_loaded_asset(mesh, False)
        done += 1
    library.delete_directory(kit["TEMP"])
    library.save_directory(FOLDER, True, True)
    return done


if __name__ == "__main__":
    for NAME, FACES in write_all(sys.argv[1] if len(sys.argv) > 1 else "suelo").items():
        TOP = max(p[2] for p in MESHES[NAME](0).points)
        print("%-7s %s triangulos, %.1f cm" % (NAME, FACES, TOP))
        assert 0.6 * HEIGHTS[NAME] < TOP < 1.4 * HEIGHTS[NAME], (NAME, TOP)
    for LAYER in read_colours()["capas"]:
        assert len(tone_code(LAYER, read_colours())) >= 2
