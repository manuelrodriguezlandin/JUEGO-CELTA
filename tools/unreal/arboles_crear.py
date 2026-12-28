"""The trees and shrubs of the valley, by script, until Fab's Megaplants (0095; docs/tareas-pc.md 10): no more cones.

One mesh per species of game/Fuentes/Terreno/terreno.json without a mesh of its own, /Game/Castro/Arboles/SM_Arbol_<key>:
a trunk with its branches and a crown of clumps of leaves (cards cut out by the texture of a spray of leaves), with three
LOD: near 180 triangles of crown, far 14. The normals are those of the whole crown, so that the light models it as one
mass. tools/unreal/terreno_nivel.py takes them after the ones of /Game/Vegetacion (the final ones), scaled to the height
of each plant. Run with tools/unreal/cabanas.ps1 -Solo Arboles (then terreno.ps1).

The pure part has no Unreal in it: "python tools/unreal/arboles_crear.py CARPETA" writes the FBX and the texture there and
checks them. Always the same trees. Species, sizes and habit: data/suelo_vegetacion.json; the shapes and the colours are
the studio's, [RECONSTRUCCION]. The leaves come and fall with the day of the year (MPC_Estacion, that ALethesSky keeps;
the dates of each species in game/Fuentes/Terreno/estaciones_arboles.json): in winter the same cards show the twigs.
"""
import json
import math
import os
import random
import struct
import sys
import zlib

FOLDER = "/Game/Castro/Arboles"
HEIGHT = 1000.0          # cm of every mesh; the level scales it
SCREENS = [1.0, 0.22, 0.07]
LEAVES = "T_Hojas"
RODS = "T_Varas"
TWIGS = {"": (72, 61, 52), "abedul": (84, 62, 56), "aliso": (70, 56, 54), "sauce": (92, 84, 52), "avellano": (82, 68, 50), "xesta": (70, 84, 40)}  # bare
SEASON = "MPC_Estacion"
DAY = "DiaDelAno"

# habit; crown: radius and lowest leaves as shares of the height; stems; trunk radius (share); leaf and bark in sRGB.
FOLLOWERS = ("tojo", "xesta", "brezo", "brecina", "helecho", "zarza")  # the scrub that ALethesMountain grows and burns (monte_crear.py)
SPECIES = {
    "roble": dict(crown=0.40, low=0.24, stems=1, trunk=0.034, clumps=34, leaf=(92, 104, 48), bark=(92, 82, 70)),
    "aliso": dict(crown=0.21, low=0.16, stems=1, trunk=0.018, clumps=30, leaf=(66, 88, 46), bark=(74, 66, 58)),
    "fresno": dict(crown=0.27, low=0.28, stems=1, trunk=0.021, clumps=28, leaf=(112, 126, 64), bark=(120, 114, 100)),
    "abedul": dict(crown=0.19, low=0.22, stems=1, trunk=0.015, clumps=26, leaf=(122, 134, 68), bark=(190, 186, 176)),
    "serbal": dict(crown=0.28, low=0.24, stems=1, trunk=0.018, clumps=24, leaf=(98, 114, 58), bark=(112, 106, 96)),
    "manzano": dict(crown=0.42, low=0.26, stems=1, trunk=0.026, clumps=26, leaf=(110, 122, 70), bark=(98, 88, 76)),
    "peral": dict(crown=0.30, low=0.24, stems=1, trunk=0.022, clumps=26, leaf=(106, 116, 66), bark=(94, 86, 76)),
    "avellano": dict(crown=0.44, low=0.06, stems=5, trunk=0.012, clumps=28, leaf=(110, 124, 58), bark=(108, 92, 72)),
    "sauce": dict(crown=0.46, low=0.05, stems=4, trunk=0.014, clumps=28, leaf=(126, 138, 92), bark=(110, 102, 84)),
    "sauco": dict(crown=0.44, low=0.08, stems=4, trunk=0.014, clumps=26, leaf=(86, 106, 54), bark=(124, 112, 92)),
    "espino": dict(crown=0.46, low=0.12, stems=2, trunk=0.020, clumps=28, leaf=(98, 112, 60), bark=(100, 92, 80)),
    "zarza": dict(crown=0.95, low=-0.10, stems=0, trunk=0.0, clumps=22, leaf=(80, 90, 50), bark=(90, 60, 50)),
    "helecho": dict(crown=0.80, low=-0.05, stems=0, trunk=0.0, clumps=16, leaf=(120, 110, 56), bark=(110, 84, 50)),
    # The low scrub, evergreen, in flower in its season; instead of the reserve mats, that near the eyes are round lumps.
    "tojo": dict(crown=0.62, low=-0.10, stems=0, trunk=0.0, clumps=30, leaf=(66, 84, 42), bark=(90, 70, 50)),
    "brezo": dict(crown=0.52, low=-0.10, stems=0, trunk=0.0, clumps=28, leaf=(74, 82, 48), bark=(90, 66, 52)),
    "brecina": dict(crown=0.90, low=-0.15, stems=0, trunk=0.0, clumps=20, leaf=(82, 80, 50), bark=(90, 66, 52)),
    # The broom (retama, Cytisus scoparius and striatus): a sheaf of thin green rods from the foot, upright, taller than
    # wide, so that from afar it is not a ball like the gorse (Iria, demo-arte.md 3.4); its own texture, RODS.
    "xesta": dict(crown=0.34, low=0.0, stems=0, trunk=0.0, clumps=30, leaf=(74, 96, 42), bark=(90, 80, 52), rods=True),
    "roble_tocon": dict(crown=0.0, low=0.0, stems=1, trunk=0.42, clumps=0, leaf=(92, 104, 48), bark=(104, 90, 72)),
}


def unit(v):
    long = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / long for c in v)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def add(a, b, by=1.0):
    return tuple(p + q * by for p, q in zip(a, b))


class Mesh:
    """Triangles of two materials (0 bark, 1 leaves), each corner with its normal and its UV."""

    def __init__(self):
        self.points, self.faces = [], []

    def quad(self, material, corners, normals, uvs):
        first = len(self.points)
        self.points += corners
        for order in ((0, 1, 2), (0, 2, 3)):
            self.faces.append((material, [first + k for k in order], [normals[k] for k in order], [uvs[k] for k in order]))

    def tube(self, path, radii, sides, cap=False):
        rings = []
        for k, centre in enumerate(path):
            ahead = unit(add(path[min(k + 1, len(path) - 1)], path[max(k - 1, 0)], -1.0))
            side = unit(cross(ahead, (0.0, 1.0, 0.0) if abs(ahead[1]) < 0.9 else (1.0, 0.0, 0.0)))
            other = cross(ahead, side)
            rings.append([(add(add((0.0, 0.0, 0.0), side, math.cos(a)), other, math.sin(a)), centre, radii[k])
                          for a in (2 * math.pi * s / sides for s in range(sides))])
        for k in range(len(rings) - 1):
            for s in range(sides):
                four = [rings[k][s], rings[k][(s + 1) % sides], rings[k + 1][(s + 1) % sides], rings[k + 1][s]]
                self.quad(0, [add(c, n, r) for n, c, r in four], [n for n, _c, _r in four], [(s / sides, k), ((s + 1) / sides, k), ((s + 1) / sides, k + 1), (s / sides, k + 1)])
        if cap:
            top = path[-1]
            for s in range(sides):
                a, b = rings[-1][s], rings[-1][(s + 1) % sides]
                self.quad(0, [top, add(top, a[0], a[2]), add(top, b[0], b[2]), top], [(0.0, 0.0, 1.0)] * 4, [(0.5, 0.5)] * 4)


def grow(key, lod):
    spec = SPECIES[key]
    draw = random.Random("%s/%d" % (key, lod if spec["clumps"] == 0 else 0))
    mesh = Mesh()
    sides = (7, 5, 3)[lod]
    if spec["clumps"] == 0:  # a stump
        radius = spec["trunk"] * HEIGHT
        mesh.tube([(0.0, 0.0, -150.0), (0.0, 0.0, 250.0), (20.0, 0.0, HEIGHT)], [radius * 1.5, radius * 1.05, radius], (12, 8, 6)[lod], cap=True)
        return mesh
    if spec.get("rods"):
        return sheaf(spec, mesh, draw, lod)
    low, wide = spec["low"] * HEIGHT, spec["crown"] * HEIGHT
    high = (HEIGHT - low) / 2.0
    middle = (0.0, 0.0, low + high)
    # The clumps: spread by the golden angle over the crown, some inside, uneven. The same ones in every LOD: the far
    # ones take one of each two or five, larger.
    clumps = []
    total = spec["clumps"]
    for k in range(total):
        up = 1.0 - 2.0 * (k + 0.5) / total
        turn = k * 2.399963 + draw.uniform(-0.35, 0.35)
        flat = math.sqrt(1.0 - up * up)
        out = draw.uniform(0.52, 0.80) if k % 4 else draw.uniform(0.10, 0.40)
        # Fuller below the middle than an egg: a crown grown in the open.
        full = 1.0 if up < 0.2 else 1.0 - 0.22 * (up - 0.2)
        clumps.append((middle[0] + math.cos(turn) * flat * wide * out * full, middle[1] + math.sin(turn) * flat * wide * out * full, middle[2] + up * high * out, out))
    if spec["stems"]:
        for stem in range(spec["stems"]):
            turn = 2 * math.pi * stem / spec["stems"] + draw.uniform(-0.4, 0.4)
            lean = 0.0 if spec["stems"] == 1 else 0.55 * wide
            top = low + high * (1.25 if spec["stems"] == 1 else 0.9)
            pieces = (6, 3, 2)[lod]
            path, radii = [], []
            for k in range(pieces + 1):
                share = k / pieces
                sway = 0.018 * HEIGHT * math.sin(share * 5.0 + stem)
                path.append((math.cos(turn) * lean * share + sway, math.sin(turn) * lean * share - sway * 0.7, -30.0 + (top + 30.0) * share))
                radii.append(spec["trunk"] * HEIGHT * ((1.35 if k == 0 else 1.0) * (1.0 - 0.82 * share)))
            mesh.tube(path, radii, sides)
            if lod < 2:
                for k, (x, y, z, out) in enumerate(clumps):
                    if k % spec["stems"] != stem or k % (1 if lod == 0 else 2) or out < 0.5:
                        continue
                    share = max(0.25, min(0.85, (z - 0.35 * high) / top))
                    at = share * pieces
                    near = path[int(at)]
                    start = add(near, add(path[min(int(at) + 1, pieces)], near, -1.0), at - int(at))
                    bend = add(add(start, (x, y, z), 1.0), (0.0, 0.0, 0.05 * HEIGHT))
                    thick = spec["trunk"] * HEIGHT * 0.30
                    mesh.tube([start, tuple(c / 2.0 for c in bend), (x, y, z)], [thick, thick * 0.6, thick * 0.2], 3)
    step, cards, larger = ((1, 3, 1.0), (2, 2, 1.35), (4, 2, 1.75))[lod]
    size = 2.75 * (wide * wide * high) ** (1.0 / 3.0) / total ** 0.42 * larger
    for k, (x, y, z, out) in enumerate(clumps):
        if k % step:
            continue
        turn = draw.uniform(0, math.pi)
        tone = max(0, min(3, int(4.0 * (0.25 + 0.45 * out * out + 0.35 * (z - low) / (2 * high)))))
        for card in range(cards):
            # Leaning cards, turned round the clump: from below and from above there is always one to see.
            face = unit((math.cos(turn + card * math.pi / cards), math.sin(turn + card * math.pi / cards), draw.uniform(-0.75, 0.75)))
            side = unit(cross(face, (0.0, 0.0, 1.0)))
            rise = cross(side, face)
            half = size * draw.uniform(0.85, 1.15) / 2.0
            bare = 0
            if spec["stems"]:
                # In winter only one card of each clump shows its twigs, a fan outwards from the end of its branch: with
                # all of them the bare crowns were opaque balls. The whole part of V says so (1: no twigs; -1 in the material, the import turns V over).
                bare = 0 if card == 0 else 1
                if card == 0:
                    rise = unit(((x - middle[0]) / wide, (y - middle[1]) / wide, (z - middle[2]) / high * 0.7 + 0.45))
                    side = unit(cross(rise, (math.cos(turn), math.sin(turn), 0.3)))
            corners = [add(add((x, y, z), side, a * half), rise, b * half) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            normals = [unit(((c[0] - middle[0]) / wide, (c[1] - middle[1]) / wide, (c[2] - middle[2]) / high * 0.8 + 0.35)) for c in corners]
            spin = draw.randrange(4) * (1 if bare or not spec["stems"] else 0)
            square = [(0.01, 0.01), (0.99, 0.01), (0.99, 0.99), (0.01, 0.99)]
            # The whole part of U is the tone (0 the inside, 3 the top): the texture repeats, the material reads it.
            mesh.quad(1, corners, normals, [(square[(s + spin) % 4][0] + tone, square[(s + spin) % 4][1] + bare) for s in range(4)])
    return mesh


def sheaf(spec, mesh, draw, lod):
    """Upright cards fanned out from the foot, each bent once outwards; the far LOD take one of each two or four, wider."""
    step, larger, bends = ((1, 1.0, 3), (2, 1.35, 2), (4, 1.8, 1))[lod]
    wide, total = spec["crown"] * HEIGHT, spec["clumps"]
    for k in range(total):
        out = math.sqrt((k + 0.5) / total)  # 0 the middle, 1 the outermost
        turn, long = k * 2.399963 + draw.uniform(-0.3, 0.3), HEIGHT * (1.04 - 0.34 * out * out) * draw.uniform(0.86, 1.06)
        spin, tone = draw.uniform(-0.9, 0.9), min(3, 1 + int(3.0 * draw.random()))
        half = 0.23 * HEIGHT * larger * draw.uniform(0.85, 1.15)
        if k % step:
            continue
        way = (math.cos(turn), math.sin(turn), 0.0)
        around = (-math.sin(turn), math.cos(turn), 0.0)
        side = add(tuple(c * math.cos(spin) for c in around), way, math.sin(spin))
        at, rows = add((0.0, 0.0, -20.0), way, 0.16 * wide * out), []
        for bend in range(bends + 1):
            share = bend / float(bends)
            rows.append((at, share))
            lean = math.radians(3.0 + 17.0 * out + 15.0 * out * share)
            at = add(add(at, way, math.sin(lean) * long / bends), (0.0, 0.0, 1.0), math.cos(lean) * long / bends)
        for (low, v0), (high, v1) in zip(rows, rows[1:]):
            corners = [add(low, side, -half), add(low, side, half), add(high, side, half), add(high, side, -half)]
            normals = [unit((c[0] / wide, c[1] / wide, 0.55 + 0.5 * c[2] / HEIGHT)) for c in corners]
            mesh.quad(1, corners, normals, [(0.01 + tone, v0), (0.99 + tone, v0), (0.99 + tone, v1), (0.01 + tone, v1)])
    return mesh


def write_fbx(mesh, path, name, names=("Corteza", "Hojas")):
    """An ASCII FBX 7.4 with one mesh and the slots it uses of those names."""
    used = sorted(set(face[0] for face in mesh.faces))
    slots = [names[k] for k in used]

    def numbers(values, form="%.3f"):
        texts = [form % v for v in values]
        return "*%d {\n\t\t\ta: %s\n\t\t}" % (len(texts), ",\n".join(",".join(texts[i:i + 60]) for i in range(0, len(texts), 60)))

    index, normals, uvs, materials = [], [], [], []
    for material, corners, normal, uv in mesh.faces:
        index += [corners[0], corners[1], -corners[2] - 1]
        for n in normal:
            normals += n
        for t in uv:
            uvs += t
        materials.append(used.index(material))
    layer = "\t\tLayerElement%s: 0 {\n\t\t\tVersion: 101\n\t\t\tName: \"\"\n\t\t\tMappingInformationType: \"%s\"\n\t\t\tReferenceInformationType: \"%s\"\n\t\t\t%s: %s\n\t\t}\n"
    body = [
        "; FBX 7.4.0 project file\nFBXHeaderExtension:  {\n\tFBXHeaderVersion: 1003\n\tFBXVersion: 7400\n}\n",
        "GlobalSettings:  {\n\tVersion: 1000\n\tProperties70:  {\n",
        "".join("\t\tP: \"%s\", \"int\", \"Integer\", \"\",%d\n" % pair for pair in (("UpAxis", 2), ("UpAxisSign", 1), ("FrontAxis", 1), ("FrontAxisSign", -1), ("CoordAxis", 0), ("CoordAxisSign", 1))),
        "\t\tP: \"UnitScaleFactor\", \"double\", \"Number\", \"\",1\n\t}\n}\n",
        "Definitions:  {\n\tVersion: 100\n\tCount: %d\n\tObjectType: \"Geometry\" {\n\t\tCount: 1\n\t}\n\tObjectType: \"Model\" {\n\t\tCount: 1\n\t}\n\tObjectType: \"Material\" {\n\t\tCount: %d\n\t}\n}\n" % (2 + len(slots), len(slots)),
        "Objects:  {\n\tGeometry: 1000, \"Geometry::%s\", \"Mesh\" {\n\t\tVertices: %s\n\t\tPolygonVertexIndex: %s\n\t\tGeometryVersion: 124\n" % (name, numbers([c for p in mesh.points for c in p]), numbers(index, "%d")),
        layer % ("Normal", "ByPolygonVertex", "Direct", "Normals", numbers(normals, "%.4f")),
        layer % ("UV", "ByPolygonVertex", "Direct", "UV", numbers(uvs, "%.4f")),
        layer % ("Material", "ByPolygon", "IndexToDirect", "Materials", numbers(materials, "%d")),
        "\t\tLayer: 0 {\n\t\t\tVersion: 100\n" + "".join("\t\t\tLayerElement:  {\n\t\t\t\tType: \"LayerElement%s\"\n\t\t\t\tTypedIndex: 0\n\t\t\t}\n" % k for k in ("Normal", "UV", "Material")) + "\t\t}\n\t}\n",
        "\tModel: 2000, \"Model::%s\", \"Mesh\" {\n\t\tVersion: 232\n\t}\n" % name,
        "".join("\tMaterial: %d, \"Material::%s\", \"\" {\n\t\tVersion: 102\n\t\tShadingModel: \"lambert\"\n\t}\n" % (3000 + k, slot) for k, slot in enumerate(slots)),
        "}\nConnections:  {\n\tC: \"OO\",2000,0\n\tC: \"OO\",1000,2000\n",
        "".join("\tC: \"OO\",%d,2000\n" % (3000 + k) for k in range(len(slots))), "}\n"]
    with open(path, "w", encoding="ascii", newline="\n") as f:
        f.write("".join(body))


def write_png(path, size, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    raw = b"".join(b"\0" + bytes(pixels[y * size * 4:(y + 1) * size * 4]) for y in range(size))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def write_leaves(path, size=512):
    """A spray of leaves seen from the side. R: its light and shade (the species gives the colour); G: the bare twigs;
    B: the turn of each leaf in coming out (0 the first); A: the leaves."""
    draw = random.Random("hojas")
    pixels = bytearray(b"\xa0\x00\x80\x00" * (size * size))
    middle = size / 2.0

    def leaf(cx, cy, turn, long, wide, grey, order):
        c, s = math.cos(turn), math.sin(turn)
        reach = int(long) + 1
        for y in range(max(0, int(cy) - reach), min(size, int(cy) + reach + 1)):
            for x in range(max(0, int(cx) - reach), min(size, int(cx) + reach + 1)):
                u, v = (x - cx) * c + (y - cy) * s, -(x - cx) * s + (y - cy) * c
                share = u / long
                if abs(share) < 1.0 and abs(v) < wide * (1.0 - share * share) * (1.0 - 0.25 * share):
                    at = (y * size + x) * 4
                    pixels[at] = max(0, min(255, int(grey * (1.12 if abs(v) < 0.8 else 1.0 - 0.10 * (v > 0)))))
                    pixels[at + 2] = order
                    pixels[at + 3] = 255

    def twig(x, y, turn, long, thick, fork=0.06):
        steps = int(long)
        for step in range(steps):
            turn += draw.uniform(-0.05, 0.05)
            x, y = x + math.cos(turn), y + math.sin(turn)
            wide = max(0.7, thick * (1.0 - step / float(steps)))
            for v in range(int(y - wide), int(y + wide) + 1):
                for u in range(int(x - wide), int(x + wide) + 1):
                    if 4 <= u < size - 4 and 4 <= v < size - 4:
                        pixels[(v * size + u) * 4 + 1] = 255
            if thick > 0.7 and step > 12 and draw.random() < fork:
                twig(x, y, turn + draw.choice((-1, 1)) * draw.uniform(0.45, 0.95), (long - step) * draw.uniform(0.35, 0.75), thick * 0.55, fork)

    twigs = []
    for k in range(17):
        turn = 2 * math.pi * k / 17 + draw.uniform(-0.2, 0.2)
        far = middle * draw.uniform(0.74, 0.96)
        twigs.append((turn, far))
        twig(middle, middle, turn, far, 1.6)
    # The bare twigs are drawn apart from the leaves: a fan from the middle of the foot, forking (grow() turns it outwards).
    for k in range(1, len(pixels), 4):
        pixels[k] = 0
    for k in range(7):
        share = (k + 0.5) / 7 * 2.0 - 1.0
        twig(middle + 10 * share, size - 6, -math.pi / 2 + 0.80 * share + draw.uniform(-0.08, 0.08), size * draw.uniform(0.78, 0.95) * (1.0 - 0.16 * share * share), 2.6, 0.026)
    leaves = []
    for turn, far in twigs:
        for k in range(80):
            out = far * (0.12 + 0.88 * (k + draw.random()) / 80)
            side = draw.choice((-1, 1))
            off = draw.uniform(2, 22 + 30 * out / middle)
            leaves.append((out, middle + math.cos(turn) * out - math.sin(turn) * off * side, middle + math.sin(turn) * out + math.cos(turn) * off * side,
                           turn + side * draw.uniform(0.3, 1.2), draw.uniform(10, 18)))
    for out, x, y, turn, long in sorted(leaves):  # the outer ones over the inner, darker ones
        if math.hypot(x - middle, y - middle) < middle - long - 3:
            leaf(x, y, turn, long, long * draw.uniform(0.36, 0.50), 118 + 92 * out / middle + draw.uniform(-22, 26), draw.randrange(8, 248))
    write_png(path, size, pixels)
    return [sum(1 for k in range(plane, len(pixels), 4) if pixels[k]) / float(size * size) for plane in (3, 1)]


def write_rods(path, size=512):
    """A sheaf of the rods of the broom, from the foot of the picture up: the planes of write_leaves. The rods are green
    all the year (A, with B at the top so that they never turn to flower); the small leaves along them are what flowers."""
    draw = random.Random("varas")
    pixels = bytearray(b"\x90\x00\xa0\x00" * (size * size))

    def dot(x, y, radius, grey, order):
        for v in range(int(y - radius), int(y + radius) + 1):
            for u in range(int(x - radius), int(x + radius) + 1):
                if 3 <= u < size - 3 and 3 <= v < size and (u - x) ** 2 + (v - y) ** 2 <= radius * radius:
                    at = (v * size + u) * 4
                    pixels[at], pixels[at + 2], pixels[at + 3] = max(0, min(255, int(grey))), order, 255

    def rod(x, y, turn, long, thick):
        curl, grey = draw.uniform(-0.0016, 0.0016), draw.uniform(-16, 16)
        for step in range(int(long)):
            turn += curl
            x, y = x + math.sin(turn), y - math.cos(turn)
            share, up = step / float(long), 1.0 - y / size
            dot(x, y, max(0.75, thick * (1.0 - 0.75 * share)), 112 + 88 * up + grey, 255)
            if up > 0.30 and draw.random() < 0.04 + 0.11 * up:
                away = draw.choice((-1, 1)) * draw.uniform(2.0, 5.5)
                dot(x + away * math.cos(turn), y + away * math.sin(turn), draw.uniform(1.6, 3.3), 132 + 84 * up + draw.uniform(-24, 24), draw.randrange(8, 246))
            if thick > 1.2 and step > 0.18 * long and draw.random() < 0.021:
                rod(x, y, turn + draw.choice((-1, 1)) * draw.uniform(0.14, 0.34), (long - step) * draw.uniform(0.6, 0.98), thick * 0.62)

    for k in range(13):
        share = (k + 0.5) / 13 * 2.0 - 1.0
        rod(size * (0.5 + 0.17 * share + draw.uniform(-0.02, 0.02)), size - 1, 0.36 * share + draw.uniform(-0.06, 0.06), size * draw.uniform(0.78, 0.97) * (1.0 - 0.10 * share * share), 2.1)
    write_png(path, size, pixels)
    return sum(1 for k in range(3, len(pixels), 4) if pixels[k]) / float(size * size)


def seasons():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "game", "Fuentes", "Terreno", "estaciones_arboles.json")
    with open(path, encoding="utf-8") as f:
        return json.load(f)["especies"]


def write_all(folder):
    os.makedirs(folder, exist_ok=True)
    counts = {}
    for key in SPECIES:
        for lod in range(3):
            mesh = grow(key, lod)
            write_fbx(mesh, os.path.join(folder, "SM_Arbol_%s_LOD%d.fbx" % (key, lod)), "SM_Arbol_" + key)
            counts.setdefault(key, []).append(len(mesh.faces))
    return counts, write_leaves(os.path.join(folder, LEAVES + ".png")) + [write_rods(os.path.join(folder, RODS + ".png"))]


def season_collection():
    """MPC_Estacion, with the day of the year (ALethesSky::KeepSeason): the leaves and the ground read it."""
    import unreal
    if unreal.EditorAssetLibrary.does_asset_exist(FOLDER + "/" + SEASON):
        return unreal.load_asset(FOLDER + "/" + SEASON)
    season = unreal.AssetToolsHelpers.get_asset_tools().create_asset(SEASON, FOLDER, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    day = unreal.CollectionScalarParameter()
    day.set_editor_property("parameter_name", DAY)
    day.set_editor_property("default_value", 79.0)
    season.set_editor_property("scalar_parameters", [day])
    unreal.EditorAssetLibrary.save_loaded_asset(season, False)
    return season


def make(kit, pieces=True):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals). Returns how many meshes. pieces False:
    only the materials again, on the meshes already imported (a minute)."""
    import unreal
    folder = os.path.join(kit["GAME_DIR"], "Saved", "Arboles")
    if pieces:
        write_all(folder)
    library = unreal.EditorAssetLibrary
    library.make_directory(FOLDER)
    textures = {}
    for sheet in (LEAVES, RODS):
        if not pieces:
            textures[sheet] = unreal.load_asset(FOLDER + "/" + sheet)
            continue
        texture = textures[sheet] = kit["import_texture"](os.path.join(folder, sheet + ".png"), FOLDER, sheet, True)
        for name, value in (("do_scale_mips_for_alpha_coverage", True), ("alpha_coverage_thresholds", unreal.Vector4(0.0, 0.0, 0.0, 0.35)),
                            ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP), ("never_stream", False)):
            try:
                texture.set_editor_property(name, value)
            except Exception as error:  # noqa: BLE001
                kit["warn"]("%s: %s not set (%s)" % (sheet, name, error))
        texture.set_editor_property("srgb", False)
        library.save_loaded_asset(texture, False)
    season = season_collection()
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    import monte_crear
    mel = unreal.MaterialEditingLibrary
    connect, parameter, expression = kit["connect"], kit["parameter"], kit["expression"]

    def colour(material, name, x, y):
        node = expression(material, unreal.MaterialExpressionVectorParameter, x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", unreal.LinearColor(0.1, 0.12, 0.04, 1.0))
        return node

    def number(material, name, value, x, y):
        node = expression(material, unreal.MaterialExpressionScalarParameter, x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", value)
        return node

    def custom(material, code, inputs, kind, x, y):
        node = expression(material, unreal.MaterialExpressionCustom, x, y)
        node.set_editor_property("code", code)
        node.set_editor_property("output_type", kind)
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        node.set_editor_property("inputs", pins)
        return node

    def finish(material, base, rough):
        value = expression(material, unreal.MaterialExpressionConstant, -300, 300)
        value.set_editor_property("r", rough)
        dull = expression(material, unreal.MaterialExpressionConstant, -300, 380)
        dull.set_editor_property("r", 0.12)
        for node, what in ((base, unreal.MaterialProperty.MP_BASE_COLOR), (value, unreal.MaterialProperty.MP_ROUGHNESS), (dull, unreal.MaterialProperty.MP_SPECULAR)):
            if not mel.connect_material_property(node, "", what):
                raise kit["Failure"]("arboles: el material no se conecta")
        kit["allow_use"](material, "MATUSAGE_INSTANCED_STATIC_MESHES")
        mel.recompile_material(material)
        library.save_loaded_asset(material, False)

    three = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    # Leaves: the grey of the texture x the colour of the species, lighter towards the top and the outside, no two alike.
    leaves = kit["new_material"]("M_Lethes_Hojas", FOLDER)
    leaves.set_editor_property("two_sided", True)
    leaves.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    leaves.set_editor_property("opacity_mask_clip_value", 0.33)
    leaves.set_editor_property("tangent_space_normal", False)  # and so not turned over on the back of a card
    sample = expression(leaves, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0)
    sample.set_editor_property("parameter_name", "Dibujo")
    sample.set_editor_property("texture", textures[LEAVES])
    try:
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    except Exception as error:  # noqa: BLE001
        kit["warn"]("T_Hojas: sampler type (%s)" % error)
    today = expression(leaves, unreal.MaterialExpressionCollectionParameter, -900, 900)
    today.set_editor_property("collection", season)
    today.set_editor_property("parameter_name", DAY)
    # How much leaf there is and how dry it is, some days sooner or later in each tree; then what the card shows.
    code = """float day = Today + (Chance - 0.5) * 16.0;
float grown = smoothstep(Brota, Llena, day);
float gone = smoothstep(Amarillea, Pelado, day);
// Queda: the evergreens keep it all; of the oaks, twice that share keep a third of their dead leaves till the buds open.
float kept = Queda > 0.5 ? Queda : 0.35 * step(frac(Chance * 13.7), Queda * 2.0);
float leafy = max(grown * (1.0 - gone), kept);
float dry = max(smoothstep(Amarillea - 30.0, Amarillea + 8.0, day), 1.0 - grown);
float leaf = Spray.a * step(Spray.b, leafy * 1.05 - 0.02);
float speck = frac(sin(dot(floor(UV * 90.0), float2(12.9898, 78.233))) * 43758.5453);
leaf = lerp(leaf, step(0.22 + 0.62 * speck, leaf), Varas); // far off the thin rods run together: as much let through as there is air
"""
    shade = code + """float tone = 0.78 + 0.16 * floor(UV.x);
float grey = pow(Spray.r, 4.4);
float3 green = Verde * lerp(float3(0.86, 0.94, 0.80), float3(1.22, 1.06, 0.92), Chance) * lerp(1.35, 1.0, grown);
float3 dead = Seca * lerp(0.8, 1.2, Chance);
float turning = Queda > 0.9 ? dry : Queda > 0.5 ? dry * step(0.5, grown) : dry;
float3 colour = lerp(green, dead, turning);
colour = lerp(colour, dot(colour, float3(0.3, 0.59, 0.11)) * float3(1.08, 1.0, 0.86), Queda > 0.5 ? 0.0 : lerp(0.60, 0.30 * dry, step(0.5, grown))); // a dull ochre, never orange (Iria)
colour *= grey * 1.75;
float away = abs(frac((Today - FlorDia) / 365.0 + 0.5) - 0.5) * 365.0;
float open = Flores * (1.0 - smoothstep(FlorMedia * 0.55, FlorMedia, away + (Chance - 0.5) * 20.0)) * (0.35 + 0.35 * floor(UV.x));
colour = lerp(colour, Flor * (0.5 + 0.9 * grey), step(Spray.b + (speck - 0.5) * 0.34 * Varas, open));
colour = lerp(Ramas * 0.6, colour, saturate(leaf * 2.0)) * tone;
return lerp(colour, float3(0.013, 0.012, 0.011) * (0.6 + grey), %s);""" % monte_crear.CHARRED
    pins = {"Spray": (sample, "RGBA"), "Chance": (expression(leaves, unreal.MaterialExpressionPerInstanceRandom, -900, 300), ""), "Today": (today, ""),
            "UV": (expression(leaves, unreal.MaterialExpressionTextureCoordinate, -900, 400), ""), "Burnt": (monte_crear.follow(kit, leaves, -2600, 1600), "")}
    for k, (name, value) in enumerate((("Brota", 100.0), ("Llena", 140.0), ("Amarillea", 295.0), ("Pelado", 335.0), ("Queda", 0.0), ("Varas", 0.0))):
        pins[name] = (number(leaves, name, value, -900, 1000 + 90 * k), "")
    colours = dict(pins)
    for k, (name, value) in enumerate((("FlorDia", 50.0), ("FlorMedia", 60.0), ("Flores", 0.0))):
        colours[name] = (number(leaves, name, value, -1200, 1000 + 90 * k), "")
    colours["Flor"] = (colour(leaves, "ColorFlor", -1200, 780), "")
    for k, name in enumerate(("Verde", "Seca", "Ramas")):
        colours[name] = (colour(leaves, "Color" + name, -1200, 180 + 200 * k), "")
    mixed = custom(leaves, shade, tuple(colours), three, -500, 0)
    for name, (node, output) in colours.items():
        connect(node, output, mixed, name)
    # Far away the twigs of the texture run together (some 20 % of it): a fixed pattern on the card lets as much through.
    # And before one's nose they open, a hole in the leaves instead of a wall of them.
    pins["P"] = (expression(leaves, unreal.MaterialExpressionWorldPosition, -900, 480), "")
    pins["Eyes"] = (expression(leaves, unreal.MaterialExpressionCameraPositionWS, -900, 560), "")
    cut = custom(leaves, code + """float chance = frac(sin(dot(floor(UV * 60.0), float2(12.9898, 78.233))) * 43758.5453);
return max(leaf, step(chance * 0.85 + 0.10, Spray.g) * step(-0.005, UV.y)) * step(frac(chance * 7.31) * 0.98 + 0.01, smoothstep(90.0, 230.0, distance(P, Eyes))) * step(0.55 * %s, frac(chance * 3.77));""" % monte_crear.CHARRED, tuple(pins), unreal.CustomMaterialOutputType.CMOT_FLOAT1, -500, 250)
    for name, (node, output) in pins.items():
        connect(node, output, cut, name)
    mel.connect_material_property(cut, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    mel.connect_material_property(expression(leaves, unreal.MaterialExpressionVertexNormalWS, -500, 500), "", unreal.MaterialProperty.MP_NORMAL)
    finish(leaves, mixed, 0.9)
    bark = kit["new_material"]("M_Lethes_Corteza", FOLDER)
    chance = expression(bark, unreal.MaterialExpressionPerInstanceRandom, -900, 300)
    mixed = custom(bark, "return lerp(Colour * lerp(0.8, 1.15, Chance), float3(0.013, 0.012, 0.011), %s);" % monte_crear.CHARRED, ("Colour", "Chance", "Burnt"), three, -500, 0)
    connect(monte_crear.follow(kit, bark, -2600, 1600), "", mixed, "Burnt")
    connect(colour(bark, "ColorCorteza", -900, 0), "", mixed, "Colour")
    connect(chance, "", mixed, "Chance")
    finish(bark, mixed, 0.95)

    done = 0
    dates = seasons()
    for key, spec in SPECIES.items():
        instances = {}
        flower = dates.get(key, {}).get("flor")
        when = dates.get(key, dates["roble"])
        for slot, master, paints in (("Hojas", leaves, {"ColorVerde": spec["leaf"], "ColorSeca": when["seca"], "ColorRamas": TWIGS.get(key, TWIGS[""]), "ColorFlor": flower["color"] if flower else spec["leaf"]}), ("Corteza", bark, {"ColorCorteza": spec["bark"]})):
            instance = kit["new_instance"]("MI_%s_%s" % (slot, key), FOLDER, master)
            for name, rgb in paints.items():
                mel.set_material_instance_vector_parameter_value(instance, name, unreal.LinearColor(*[(c / 255.0) ** 2.2 for c in rgb], 1.0))
            if slot == "Hojas":
                if spec.get("rods"):
                    mel.set_material_instance_texture_parameter_value(instance, "Dibujo", textures[RODS])
                    mel.set_material_instance_scalar_parameter_value(instance, "Varas", 1.0)
                for name, value in list(zip(("Brota", "Llena", "Amarillea", "Pelado"), when["dias"])) + [("Queda", when["queda"])] + ([("FlorDia", flower["dia"]), ("FlorMedia", flower["media"]), ("Flores", flower["parte"])] if flower else []):
                    mel.set_material_instance_scalar_parameter_value(instance, name, float(value))
            if key in FOLLOWERS and not mel.set_material_instance_static_switch_parameter_value(instance, "SigueMonte", True):
                kit["warn"]("%s: SigueMonte not set" % key)
            library.save_loaded_asset(instance, False)
            instances[slot] = instance
        name = "SM_Arbol_" + key
        if not pieces:
            mesh = unreal.load_asset(FOLDER + "/" + name)
            kit["assign_slots"](mesh, instances)
            library.save_loaded_asset(mesh, False)
            done += 1
            continue
        mesh = kit["import_fbx"](os.path.join(folder, name + "_LOD0.fbx"), FOLDER, name)
        kit["assign_slots"](mesh, instances)
        for lod in (1, 2):
            other = kit["import_fbx"](os.path.join(folder, "%s_LOD%d.fbx" % (name, lod)), kit["TEMP"], "%s_LOD%d" % (name, lod))
            kit["assign_slots"](other, instances)
            kit["copy_lod"](mesh, lod, other)
        kit["set_screen_sizes"](mesh, SCREENS)
        box = kit["mesh_bounds"](mesh)
        kit["log"]("%s: %d LOD, caja %s" % (name, kit["lod_count"](mesh), str(box)))
        problems = kit["lod_slot_problems"](mesh, [{"slots": ["Corteza"] * (spec["stems"] > 0) + ["Hojas"] * (spec["clumps"] > 0)}] * 3)
        if kit["lod_count"](mesh) != 3 or problems:
            raise kit["Failure"]("%s: %d LOD; %s" % (name, kit["lod_count"](mesh), "; ".join(problems or [])))
        library.save_loaded_asset(mesh, False)
        done += 1
    library.delete_directory(kit["TEMP"])
    library.save_directory(FOLDER, True, True)
    return done


if __name__ == "__main__":
    COUNTS, COVER = write_all(sys.argv[1] if len(sys.argv) > 1 else "arboles")
    for KEY, FACES in COUNTS.items():
        print("%-12s %s triangulos" % (KEY, FACES))
        for LOD in range(3):
            TOP = max(p[2] for p in grow(KEY, LOD).points)
            assert 0.8 * HEIGHT < TOP < 1.35 * HEIGHT, (KEY, LOD, TOP)
    print("hojas: %.0f %% de la textura; ramillas: %.0f %%; varas: %.0f %%" % tuple(100 * c for c in COVER))
    assert set(seasons()) == set(k for k, v in SPECIES.items() if v["clumps"])
