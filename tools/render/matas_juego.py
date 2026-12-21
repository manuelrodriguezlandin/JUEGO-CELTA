"""Our own game-ready shrubs of the monte for Unreal, kept in reserve in case Fab has no such Atlantic
species (U1, criterion 3; demo-unreal.md 4.6): tojo (Ulex europaeus), xesta (Cytisus scoparius) and brezo
(Erica australis), each in three variants: alta (left alone some years), pastada (grazed into a low cushion)
and quemada (after the February burn: charred stems, no leaf).

Same pipeline and contract as tools/render/cabanas_juego.py (it reuses its mesh builders, materials and FBX
writer): one FBX per piece and LOD in game/Fuentes/Vegetacion, 1 unit = 1 cm, pivot on the ground, a material
slot per surface, UV0 in metres, colour attribute "Canales" (R occlusion, G mud = 0, B variation) and
manifiesto.json, imported by tools/unreal/cabanas_importar.py with the huts. G is 0 (no mud on the plants).
* LOD0 and LOD1 are meshes; LOD2 is an impostor: three crossed vertical cards with a baked side view
  (<piece>_impostor.png: colour and coverage) and its flower mask (<piece>_impostor_flor.png).
* The flower is a channel: the flowers are their own slot (flor_tojo, flor_xesta, flor_brezo) and UV1.u
  gives each flower its order of opening (0-1), so the material's "Avance" (here, the share of bloom of
  the month, biblia 3.2) shows from none to all of them on the same mesh. On the impostor, the mask.
Everything is reconstruction: the forms and sizes of today's plants (biblia visual 3.1-3.2, paleoambiente.md
2.5); nothing copied from anyone.

  /tmp/blendenv/bin/python tools/render/matas_juego.py             # FBX, impostors and manifest (about 1 min)
  /tmp/blendenv/bin/python tools/render/matas_juego.py --previa    # and docs/capturas/render/matas-juego.jpg
  /tmp/blendenv/bin/python tools/render/matas_juego.py --comprobar
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys
import zlib

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cabanas_juego as cj  # noqa: E402

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Vegetacion")
PREVIEW = os.path.join(ROOT, "docs", "capturas", "render", "matas-juego.jpg")
IMPOSTOR_PX = 256

PLANT_SLOTS = {
    "tallo": ("tallo leñoso pardo de las matas", (0.075, 0.055, 0.04), 0.85),
    "carbon": ("tallo quemado: carbón negro y ceniza", (0.018, 0.016, 0.015), 0.9),
    "hoja_tojo": ("brote espinoso del tojo, verde oscuro y azulado", (0.035, 0.065, 0.025), 0.8),
    "hoja_xesta": ("ramillas verdes de la xesta, casi sin hoja", (0.06, 0.11, 0.03), 0.75),
    "hoja_brezo": ("hojitas de aguja del brezo, verde oliva oscuro", (0.045, 0.06, 0.03), 0.85),
    "flor_tojo": ("flor del tojo, amarilla fuerte", (0.75, 0.52, 0.03), 0.7),
    "flor_xesta": ("flor de la xesta, amarilla limón", (0.80, 0.66, 0.06), 0.7),
    "flor_brezo": ("flor del brezo, rosa morado", (0.42, 0.13, 0.30), 0.7),
}
cj.SLOTS.update(PLANT_SLOTS)

# species -> (foliage slot, flower slot, heights of alta/pastada in m, crown radius of alta/pastada in m, notes)
SPECIES = {
    "Tojo": dict(hoja="hoja_tojo", flor="flor_tojo", sci="Ulex europaeus", alta=(1.8, 0.9), pastada=(0.45, 0.6),
                 ficha="Tojo (Ulex europaeus; con U. gallii y U. minor en el monte): mata espinosa y densa. Flor amarilla "
                       "en dos picos: U. europaeus de noviembre a mayo, con el máximo a finales del invierno, y U. gallii de agosto "
                       "a noviembre (biblia §3.2; Iria, 21-12)."),
    "Xesta": dict(hoja="hoja_xesta", flor="flor_xesta", sci="Cytisus scoparius", alta=(2.1, 0.8), pastada=(0.6, 0.55),
                  ficha="Xesta (Cytisus scoparius): mata erguida de ramillas verdes, casi sin hoja. Flor amarilla de abril "
                        "a junio (biblia §3.2); leguminosa de los carbones de Castrolandín."),
    "Brezo": dict(hoja="hoja_brezo", flor="flor_brezo", sci="Erica australis", alta=(1.3, 0.6), pastada=(0.35, 0.45),
                  ficha="Brezo o urce (Erica australis; con E. umbellata y E. cinerea): mata leñosa de hojitas de aguja. "
                        "Flor rosa morada en primavera y verano (biblia §3.2); el de la cubierta del año 1."),
}
# Share of the flowers open each month (January first): the material's Avance on the flower slot
# (biblia 3.2, Iria 21-12). Tojo has two peaks: U. europaeus from November to May (most at the end of the
# winter) and U. gallii from August to November. [RECONSTRUCCION] the shares; the months, botany of today.
BLOOM = {
    "Tojo": [0.8, 1.0, 1.0, 0.8, 0.4, 0.05, 0.05, 0.4, 0.7, 0.7, 0.6, 0.6],
    "Xesta": [0.0, 0.0, 0.1, 0.5, 1.0, 0.6, 0.1, 0.0, 0.0, 0.0, 0.0, 0.0],
    "Brezo": [0.0, 0.05, 0.3, 0.8, 1.0, 0.7, 0.5, 0.4, 0.2, 0.05, 0.0, 0.0],
}
# Years until a burnt plant flowers again (it regrows from the stool; then it is shown as Pastada).
REGROWTH_YEARS = {"Tojo": [1, 2], "Xesta": [1, 2], "Brezo": [1, 2]}

VARIANTS = {
    "Alta": "alta: el monte sin quemar ni pastar unos años (biblia §3.1: matorral de 0,5 a 2,5 m)",
    "Pastada": "baja pastada: el ganado la ramonea y queda en cojín bajo y apretado (el monte del castro, muy pisado)",
    "Quemada": "quemada: tras la quema de febrero, tallos negros sin hoja ni flor; no florece hasta que rebrota "
               "de la cepa, al año o a los dos (paleoambiente.md §2.5; monte.md §3.6)",
}


# ------------------------------------------------------------------------------------- the plants
def stem_tree(rng, height, radius, n_stems, depth, lean=0.35, upright=0.85):
    """Woody stems from the base: each a polyline that forks; returns [(points, radii, tips)]."""
    out = []
    for k in range(n_stems):
        a = 2 * math.pi * k / n_stems + rng.normal(0, 0.3)
        tilt = rng.uniform(0.15, lean)
        d = np.array([math.sin(tilt) * math.cos(a), math.sin(tilt) * math.sin(a), math.cos(tilt) * upright])
        d /= np.linalg.norm(d)
        start = np.array([rng.normal(0, radius * 0.08), rng.normal(0, radius * 0.08), -0.03])
        grow(out, rng, start, d, height * rng.uniform(0.75, 1.05), 0.012 + 0.008 * height, depth, radius)
    return out


def grow(out, rng, p, d, length, r, depth, spread):
    n = 4
    pts, rad = [p], [r]
    for i in range(1, n + 1):
        d = d + rng.normal(0, 0.12, 3)
        d[2] = abs(d[2]) + 0.15
        d /= np.linalg.norm(d)
        pts.append(pts[-1] + d * length / n)
        rad.append(r * (1 - 0.7 * i / n))
    out.append((pts, rad, depth == 0))
    if depth > 0:
        for j in range(rng.integers(2, 4)):
            q = pts[rng.integers(2, n + 1)]
            nd = d + rng.normal(0, 0.55, 3)
            nd[2] = abs(nd[2]) + 0.2
            grow(out, rng, q, nd / np.linalg.norm(nd), length * rng.uniform(0.45, 0.65), r * 0.6, depth - 1, spread)


def crown_points(rng, height, radius, n, flat=1.0):
    """Points on the surface of the crown (a squashed half-ellipsoid), for foliage masses and flowers."""
    pts = []
    while len(pts) < n:
        v = rng.normal(0, 1, 3)
        v[2] = abs(v[2])
        v /= np.linalg.norm(v)
        s = rng.uniform(0.75, 1.0)
        pts.append(np.array([v[0] * radius * s, v[1] * radius * s, 0.12 * height + v[2] * height * 0.88 * s * flat]))
    return pts


def flower_order(rng):
    return float(rng.uniform(0.02, 0.98))


def add_flowers(m, rng, slot, pts, size, lod, burnt):
    """Small flower clusters on the crown; UV1.u = the order in which each opens."""
    if burnt:
        return
    for p in pts:
        order = flower_order(rng)
        before = len(m.f)
        cj.blob(m, p, (size, size, size * 0.8), slot, rng, sub=0, rough=0.4, col=(0.0, 0.0, order), flat_bottom=False)
        for fi in range(before, len(m.f)):
            m.uv1[fi] = [(order, 0.5)] * len(m.f[fi])


def masses(m, rng, slot, H, R, n, size, lod, rough=0.45, flat=1.0):
    """Foliage masses on the crown, kept inside the plant's height and radius; returns [(centre, size)]."""
    out = []
    for p in crown_points(rng, H - size * R, R * (1 - size), n, flat=flat):
        sz = size * R * rng.uniform(0.75, 1.15)
        cj.blob(m, p, (sz, sz, sz * 0.85), slot, rng, sub=1 if lod == 0 else 0, rough=rough,
                col=(0.2 + 0.4 * (1 - p[2] / H), 0.0, rng.uniform(0.2, 0.8)), flat_bottom=False)
        out.append((p, sz))
    return out


def on_surface(rng, ms, n, H):
    """Points on the outer side of the foliage masses (for flowers and shoots), with their outward direction."""
    out = []
    for _ in range(n):
        c, sz = ms[rng.integers(len(ms))]
        out_dir = np.array([c[0], c[1], max(c[2] - 0.35 * H, 0.0)])
        out_dir = out_dir / (np.linalg.norm(out_dir) + 1e-9)
        d = rng.normal(0, 1, 3) + out_dir * 1.5
        d /= np.linalg.norm(d)
        out.append((c + d * sz * 0.95, d))
    return out


def shoots(m, rng, slot, pts, length, radius, lod):
    for p, d in pts:
        d = d + rng.normal(0, 0.3, 3)
        d /= np.linalg.norm(d)
        L = length * rng.uniform(0.6, 1.2)
        cj.tube(m, [p - d * L * 0.3, p + d * L * 0.7], [radius, radius * 0.1], 3, slot,
                col=(0.15, 0.0, rng.uniform(0.2, 0.8)), caps=False)


def gorse(lod, rng, variant):
    """Tojo: many stems from the stool, a dense crown of spiny green shoots in lumps, yellow flowers in the
    surface. Pastada: a tight cushion. Quemada: the black stems only."""
    sp = SPECIES["Tojo"]
    m = cj.Mesh()
    H, R = sp["pastada"] if variant == "Pastada" else sp["alta"]
    burnt = variant == "Quemada"
    if burnt:
        H, R = sp["alta"][0] * 0.75, sp["alta"][1] * 0.8
    stems = stem_tree(rng, H * 0.85, R, ((16, 7) if burnt else (9, 5))[lod], (2, 1)[lod],
                      lean=0.5 if variant == "Pastada" else 0.4)
    for pts, rad, tip in stems:
        if lod == 1 and tip and not burnt:
            continue
        cj.tube(m, pts, rad, (4, 3)[lod], "carbon" if burnt else "tallo",
                col=(0.6, 0.0, rng.uniform(0.2, 0.8)), caps=False)
    if burnt:
        return m
    ms = masses(m, rng, sp["hoja"], H, R, (46, 14)[lod], 0.32 if variant == "Alta" else 0.38, lod)
    # the spiny green shoots that make it read as tojo and not as a round bush
    shoots(m, rng, sp["hoja"], on_surface(rng, ms, (360, 70)[lod], H), 0.16, 0.012, lod)
    add_flowers(m, rng, sp["flor"], [p for p, _d in on_surface(rng, ms, (160, 40)[lod], H)], (0.03, 0.05)[lod], lod,
                False)
    return m


def broom(lod, rng, variant):
    """Xesta: an erect fan of long, thin green twigs from the stool, almost leafless; yellow flowers along
    the upper twigs. Pastada: short and bushy. Quemada: charred upright stems."""
    sp = SPECIES["Xesta"]
    m = cj.Mesh()
    H, R = sp["pastada"] if variant == "Pastada" else sp["alta"]
    burnt = variant == "Quemada"
    if burnt:
        H, R = sp["alta"][0] * 0.7, sp["alta"][1] * 0.7
    n = (60, 22)[lod] if not burnt else (24, 12)[lod]
    tops = []
    for k in range(n):
        a = rng.uniform(0, 2 * math.pi)
        spread = rng.uniform(0.1, 1.0) * R
        h = H * rng.uniform(0.65, 1.0)
        base = np.array([rng.normal(0, 0.05), rng.normal(0, 0.05), -0.03])
        top = np.array([spread * math.cos(a), spread * math.sin(a), h])
        mid = base + (top - base) * 0.5 + np.array([0, 0, 0.05]) + rng.normal(0, 0.04, 3)
        woody = burnt or k < n // 4
        slot = "carbon" if burnt else ("tallo" if woody else sp["hoja"])
        cj.tube(m, [base, base + (mid - base) * 0.5, mid, top], [0.012, 0.009, 0.006, 0.002] if woody else
                [0.008, 0.006, 0.004, 0.0015], 3, slot, col=(0.3, 0.0, rng.uniform(0.2, 0.8)),
                caps=False)
        if not woody:
            tops.append((mid, top))
    if not burnt:
        # little side twigs in the upper half (LOD0 only) and the flowers along them
        flowers = []
        for mid, top in tops:
            for t in rng.uniform(0.35, 1.0, (6, 2)[lod]):
                p = mid + (top - mid) * t
                flowers.append(p + rng.normal(0, 0.02, 3))
            if lod == 0:
                for _ in range(2):
                    t = rng.uniform(0.3, 0.8)
                    p = mid + (top - mid) * t
                    d = rng.normal(0, 1, 3)
                    d[2] = abs(d[2]) + 0.8
                    d /= np.linalg.norm(d)
                    cj.tube(m, [p, p + d * rng.uniform(0.15, 0.3)], [0.004, 0.0015], 3, sp["hoja"],
                            col=(0.2, 0.0, 0.5), caps=False)
        add_flowers(m, rng, sp["flor"], flowers, (0.018, 0.03)[lod], lod, False)
    return m


def heath(lod, rng, variant):
    """Brezo: twisted woody stems from a stool, needle-leaved shoots in small dense masses, pink-purple
    flower spikes at the tips. Pastada: a low mat. Quemada: black stool and stems."""
    sp = SPECIES["Brezo"]
    m = cj.Mesh()
    H, R = sp["pastada"] if variant == "Pastada" else sp["alta"]
    burnt = variant == "Quemada"
    if burnt:
        H, R = sp["alta"][0] * 0.6, sp["alta"][1] * 0.8
    stems = stem_tree(rng, H * 0.9, R, ((12, 6) if burnt else (7, 4))[lod], (2, 1)[lod], lean=0.45)
    tips = []
    for pts, rad, tip in stems:
        cj.tube(m, pts, [r * 0.8 for r in rad], (4, 3)[lod], "carbon" if burnt else "tallo",
                col=(0.6, 0.0, rng.uniform(0.2, 0.8)), caps=False)
        if tip:
            tips.append(pts[-1])
    if burnt:
        return m
    ms = masses(m, rng, sp["hoja"], H, R, (90, 24)[lod], 0.17, lod, rough=0.6, flat=0.9)
    # fine needle-leaved shoots
    shoots(m, rng, sp["hoja"], on_surface(rng, ms, (300, 60)[lod], H), 0.08, 0.006, lod)
    # flower spikes: little bells in short spikes on the upper side of the masses
    fl = []
    for p, d in on_surface(rng, ms, (70, 20)[lod], H):
        if p[2] > 0.4 * H:
            for k in range((4, 1)[lod]):
                fl.append(p + d * 0.02 * k + rng.normal(0, 0.006, 3))
    add_flowers(m, rng, sp["flor"], fl, (0.02, 0.035)[lod], lod, False)
    return m


BUILDERS = {"Tojo": gorse, "Xesta": broom, "Brezo": heath}


def impostor_mesh(width, height):
    """Three vertical cards crossing at 60 degrees, UV0 the whole texture on each; one face each, for a
    two-sided material (two coplanar faces would flicker)."""
    m = cj.Mesh()
    for k in range(3):
        a = math.pi * k / 3
        dx, dy = math.cos(a) * width / 2, math.sin(a) * width / 2
        quad = [(-dx, -dy, 0.0), (dx, dy, 0.0), (dx, dy, height), (-dx, -dy, height)]
        uv = [(0, 0), (1, 0), (1, 1), (0, 1)]
        ids = [m.vert(q, (0.3, 0.0, 0.5)) for q in quad]
        m.face(ids, "impostor", uv)          # one face per card: the material is two-sided
    return m


cj.SLOTS["impostor"] = ("tarjetas del impostor: textura horneada (color y cobertura) y máscara de flor",
                        (0.06, 0.07, 0.04), 0.9)


def pieces():
    out = []
    for sname, sp in SPECIES.items():
        for vname, vtext in VARIANTS.items():
            out.append(dict(name="SM_%s_%s" % (sname, vname), species=sname, variant=vname,
                            ficha="%s Variante %s." % (sp["ficha"], vtext), cientifico=sp["sci"]))
    return out


def build_all():
    built = []
    for p in pieces():
        rng_seed = cj.seed_of(p["name"])
        meshes = [BUILDERS[p["species"]](lod, np.random.default_rng(rng_seed), p["variant"]) for lod in (0, 1)]
        # the branching can overshoot: bring LOD0 to the height of the variant, and LOD1 to the same scale
        sp = SPECIES[p["species"]]
        target = {"Alta": sp["alta"][0], "Pastada": sp["pastada"][0], "Quemada": sp["alta"][0] * 0.7}[p["variant"]]
        top = max(v[2] for v in meshes[0].v)
        k = min(1.0, target / top)
        for mm in meshes:
            mm.v = [[v[0] * k, v[1] * k, v[2] * k] for v in mm.v]
            for face, uv in zip(range(len(mm.uv0)), mm.uv0):
                mm.uv0[face] = [(a * k, b * k) for a, b in uv]
        built.append((p, meshes))
    return built


# ---------------------------------------------------------------------------------- the impostors
def bake_impostor(name, mesh, mats, out_dir):
    """Side view of LOD0, orthographic, transparent background: colour + alpha; then the flowers alone
    (everything else held out) for the mask. Returns the card size (width, height) in metres."""
    import bpy
    sc = cj.reset_scene()
    mats = cj.materials()
    ob = cj.to_blender(name, mesh, mats)
    lo, hi = mesh.bounds()
    width = 2 * max(abs(lo[0]), abs(hi[0]), abs(lo[1]), abs(hi[1])) * 1.04
    height = hi[2] * 1.04
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = max(width, height)
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    co.location = (0, -10, height / 2)
    co.rotation_euler = (math.pi / 2, 0, 0)
    sc.camera = co
    sc.render.resolution_x = int(IMPOSTOR_PX * width / max(width, height))
    sc.render.resolution_y = int(IMPOSTOR_PX * height / max(width, height))
    sc.render.film_transparent = True
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 16
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 4
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    world = bpy.data.worlds.new("w")
    sc.world = world
    try:
        world.use_nodes = True
    except Exception:  # noqa: BLE001
        pass
    world.node_tree.nodes["Background"].inputs[0].default_value = (1, 1, 1, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 1.6
    colour = os.path.join(out_dir, name + "_impostor.png")
    sc.render.filepath = colour
    bpy.ops.render.render(write_still=True)
    # flower mask: flowers emit white, the rest is held out (it still hides the flowers behind it)
    flower_slots = [s for s in ob.data.materials.keys() if s.startswith("flor_")]
    mask = os.path.join(out_dir, name + "_impostor_flor.png")
    if flower_slots:
        hold = bpy.data.materials.new("hold")
        hold.node_tree.nodes.clear()
        out = hold.node_tree.nodes.new("ShaderNodeOutputMaterial")
        h = hold.node_tree.nodes.new("ShaderNodeHoldout")
        hold.node_tree.links.new(h.outputs[0], out.inputs[0])
        white = bpy.data.materials.new("white")
        white.node_tree.nodes.clear()
        out = white.node_tree.nodes.new("ShaderNodeOutputMaterial")
        e = white.node_tree.nodes.new("ShaderNodeEmission")
        e.inputs[1].default_value = 1.0
        white.node_tree.links.new(e.outputs[0], out.inputs[0])
        for i, mt in enumerate(ob.data.materials):
            ob.data.materials[i] = white if mt.name in flower_slots else hold
        sc.render.filepath = mask
        bpy.ops.render.render(write_still=True)
    else:
        from PIL import Image
        Image.new("RGBA", (sc.render.resolution_x, sc.render.resolution_y), (0, 0, 0, 0)).save(mask)
    pack_mask(colour, mask)
    return width, height


def pack_mask(colour, mask):
    """The flower mask as one 8-bit grey channel (its alpha), the colour PNG trimmed of nothing."""
    from PIL import Image
    a = Image.open(mask).convert("RGBA").split()[3]
    a.save(mask, optimize=True)
    Image.open(colour).convert("RGBA").save(colour, optimize=True)


# --------------------------------------------------------------------------------------- export
def write_all(built):
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    man = {
        "que": "Matas del monte propias, de reserva por si Fab no tiene las especies atlánticas (U1, criterio 3). "
               "Generado por tools/render/matas_juego.py.",
        "certeza": "reconstruccion",
        "fuentes": "docs/arte/biblia-visual.md 3.1-3.2; docs/historia/paleoambiente.md 2.5; data/suelo_vegetacion.json",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; pivote en el suelo, en la cepa.",
        "canales": {"UV_Metros": "UV0, metros de la superficie (en el impostor, la textura entera en cada tarjeta)",
                    "UV_Avance": "UV1: en las flores, u = orden en que abre cada una (0-1): el parámetro Avance del "
                                 "material es la parte de la floración del mes (biblia 3.2); en lo demás, 0",
                    "Canales": "color de vértice lineal: R oclusión, G barro salpicado (0 en las matas), B variación, A = 1"},
        "impostor": "LOD2: tres tarjetas cruzadas (una cara cada una: material a dos caras) con <pieza>_impostor.png (color y cobertura en alfa) y "
                    "<pieza>_impostor_flor.png (máscara de la flor, gris); material M_Lethes_Impostor",
        "slots": {s: cj.SLOTS[s][0] for s in list(PLANT_SLOTS) + ["impostor"]},
        "lod_pantalla": [1.0, 0.3, 0.08],
        "floracion": "floracion_mes de cada pieza: la parte de las flores abiertas cada mes (enero primero), el Avance "
                     "de su slot de flor y la Floracion de su impostor. El tojo tiene dos picos: U. europaeus de "
                     "noviembre a mayo y U. gallii de agosto a noviembre (Iria, 21-12). La quemada, 0 todo el año.",
        "piezas": [],
    }
    for p, meshes in built:
        name = p["name"]
        # impostor first (it resets the scene)
        w, h = bake_impostor(name, meshes[0], None, OUT_DIR)
        imp = impostor_mesh(w, h)
        cj.reset_scene()
        mats = cj.materials()
        entry = {"nombre": name, "obra": "vegetacion", "especie": p["species"].lower(), "cientifico": p["cientifico"],
                 "variante": p["variant"].lower(), "ficha": p["ficha"], "tareas": [], "capa": None,
                 "floracion_mes": [0.0] * 12 if p["variant"] == "Quemada" else BLOOM[p["species"]],
                 **({"rebrote_anios": REGROWTH_YEARS[p["species"]],
                     "rebrote": "Sin ninguna flor hasta que rebrota de la cepa (%d-%d años); entonces se cambia por la "
                                "variante pastada" % tuple(REGROWTH_YEARS[p["species"]])}
                    if p["variant"] == "Quemada" else {}),
                 "impostor": {"color": name + "_impostor.png", "flor": name + "_impostor_flor.png",
                              "ancho_cm": round(w * 100, 1), "alto_cm": round(h * 100, 1)},
                 "lods": []}
        for lod, m in enumerate(meshes + [imp]):
            ob = cj.to_blender("%s_LOD%d" % (name, lod), m, mats)
            fname = "%s_LOD%d.fbx" % (name, lod)
            me = ob.data
            me.calc_loop_triangles()
            co = np.array([v.co[:] for v in me.vertices])
            lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
            cj.export_fbx(ob, os.path.join(OUT_DIR, fname))
            entry["lods"].append({
                "archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
                "slots": [mt.name for mt in me.materials],
                "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]],
                "caja_unreal_cm": [[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                                   [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)]]})
            bpy.data.objects.remove(ob)
        man["piezas"].append(entry)
        print(name, [l["triangulos"] for l in entry["lods"]])
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return man


# ---------------------------------------------------------------------------------- the preview
def preview(built, res, samples, threads):
    """Check sheet: rows tojo, xesta, brezo; columns alta, pastada, quemada (LOD0, in flower), then the alta
    in LOD1 and as impostor, in flower and without flower."""
    import bpy
    from bpy_extras.object_utils import world_to_camera_view
    import mathutils
    sc = cj.reset_scene()
    mats = cj.materials()
    by = {p["name"]: (p, meshes) for p, meshes in built}
    labels = []
    xs = [0.0, 2.4, 4.8, 7.6, 10.0, 12.4]
    for row, sname in enumerate(SPECIES):
        y = -row * 4.4
        for col, vname in enumerate(VARIANTS):
            p, meshes = by["SM_%s_%s" % (sname, vname)]
            ob = cj.to_blender(p["name"] + "_p", meshes[0], mats)
            ob.location = (xs[col], y, 0)
            if row == 0:
                labels.append((vname.lower(), (xs[col], y + 1.0, 0)))
        p, meshes = by["SM_%s_Alta" % sname]
        ob = cj.to_blender(p["name"] + "_l1", meshes[1], mats)
        ob.location = (xs[3], y, 0)
        # LOD0 without flower: the flower faces dropped (what Avance = 0 does in Unreal)
        m0 = meshes[0]
        nf = cj.Mesh()
        nf.v, nf.col = m0.v, m0.col
        keep = [i for i, s in enumerate(m0.slot) if not s.startswith("flor_")]
        nf.f = [m0.f[i] for i in keep]
        nf.slot = [m0.slot[i] for i in keep]
        nf.uv0 = [m0.uv0[i] for i in keep]
        nf.uv1 = [m0.uv1[i] for i in keep]
        ob = cj.to_blender(p["name"] + "_sf", nf, mats)
        ob.location = (xs[5], y, 0)
        # impostor with its texture
        img = bpy.data.images.load(os.path.join(OUT_DIR, p["name"] + "_impostor.png"))
        im = bpy.data.materials.new("imp_" + sname)
        nt = im.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        tex = nt.nodes.new("ShaderNodeTexImage")
        tex.image = img
        nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
        nt.links.new(tex.outputs["Alpha"], bsdf.inputs["Alpha"])
        ent = json.load(open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8"))
        info = [e for e in ent["piezas"] if e["nombre"] == p["name"]][0]["impostor"]
        imp = impostor_mesh(info["ancho_cm"] / 100, info["alto_cm"] / 100)
        ob = cj.to_blender(p["name"] + "_imp", imp, {"impostor": im})
        ob.location = (xs[4], y, 0)
        labels.append((sname.lower(), (-1.3, y, 0)))
    for text, x in (("LOD1", xs[3]), ("impostor", xs[4]), ("sin flor", xs[5])):
        labels.append((text, (x, 1.0, 0)))
    bpy.ops.mesh.primitive_plane_add(size=80, location=(6, -3, -0.002))
    g = bpy.context.active_object
    gm = bpy.data.materials.new("suelo")
    gm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.08, 0.075, 0.05, 1)
    g.data.materials.append(gm)
    world = bpy.data.worlds.new("cielo")
    sc.world = world
    try:
        world.use_nodes = True
    except Exception:  # noqa: BLE001
        pass
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.42, 0.46, 0.52, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.8
    sun = bpy.data.lights.new("sol", "SUN")
    sun.energy = 2.6
    so = bpy.data.objects.new("sol", sun)
    so.rotation_euler = (math.radians(50), 0, math.radians(-30))
    sc.collection.objects.link(so)
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = 16.5
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    target = np.array([5.6, -4.6, 0.6])
    pos = target + np.array([0.0, -30.0, 17.0])
    d = target - pos
    co.location = pos
    co.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0, math.atan2(d[1], d[0]) - math.pi / 2)
    sc.camera = co
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.transparent_max_bounces = 48      # six cards in a row would go black at the default 8
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    w, h = res
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = 0.0
    bpy.context.view_layer.update()
    marks = []
    for text, p in labels:
        q = world_to_camera_view(sc, co, mathutils.Vector(p))
        marks.append((text, int(q.x * w), int((1 - q.y) * h) - int(0.06 * h)))
    tmp = os.path.join(OUT_DIR, "_previa.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    cj.label(tmp, PREVIEW, w, h, marks,
             "Castrolandín, año 1 (300 a. C.): matas del monte propias para Unreal, de reserva (tojo Ulex europaeus, xesta "
             "Cytisus scoparius, brezo Erica australis): alta y baja pastada en flor, quemada sin flor (LOD0), y la alta en LOD1, "
             "como impostor y sin flor. Forma y tamaño: reconstrucción (biblia §3.1–3.2); materiales provisionales por canal.")
    os.remove(tmp)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--previa", action="store_true")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    a = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if a.comprobar:
        return 0 if cj.comprobar() else 1
    built = build_all()
    write_all(built)
    if not cj.comprobar():
        return 1
    if a.previa:
        w, h = (int(x) for x in a.res.split("x"))
        preview(built, (w, h), a.samples, a.threads)
        print("previa:", PREVIEW)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
