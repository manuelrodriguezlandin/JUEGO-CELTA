"""Heaps by steps for Unreal (docs/diseno/referencias-distancias.md 4.1, row 1: "the woodpile, the stone heap ... grow
and shrink by steps with the core's number"): firewood, stone, earth and heather in five sizes each.

The core counts the castro's woodpile and its heap of stone and clay in loads of 25 kg (ZonesSystem: CastroZones::wood
and ::stone, kLoadKg; data/construccion.json: brezo in loads of 25 kg, barro in baskets of 25 kg). Each step is built
to the volume of its loads (bulk volume per load below, reconstruction), so a step looks as big as what it holds. The
manifest's "escalones" tells the game which piece to show for an amount: the largest step whose "desde" is not above
it; nothing below the first; above the last, as many of the last as needed, side by side.

Same contract as the huts (tools/render/cabanas_juego.py, whose builders and slots it reuses): one FBX per piece and
LOD, 1 unit = 1 cm, Z up, pivot on the ground at the centre, slots madera, corteza, piedra, tierra, cubierta, varas and
ramaje (the same MI_<slot> of the huts). Everything is reconstruction: oak split with the axe (no saw), unworked
granite of the hill, heather bound in sheaves. Writes game/Fuentes/Montones/ and, with --previa,
docs/capturas/render/montones-juego.jpg.

  python tools/render/montones_juego.py [--previa] [--comprobar]
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cabanas_juego as cj  # noqa: E402

# The end grain of the billets, pale where the axe cut it (0100, 69 a: the woodpile must read at 60 m; Xoan 28-12).
cj.SLOTS.setdefault("testa", ("testa de la leña: la madera clara del corte de hacha (roble recién hendido)",
                              (0.58, 0.43, 0.25), 0.85))

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Montones")
PREVIEW = os.path.join(ROOT, "docs", "capturas", "render", "montones-juego.jpg")
LODS = cj.LODS

# kind -> (name, m3 of one load of 25 kg (bulk), loads of each step, "desde" of each step, what the core reads)
KINDS = {
    "Lena": ("leña de roble hendida, apilada", 0.055, (2, 6, 15, 30, 60), (1, 4, 10, 22, 45),
             "ZonesSystem: CastroZones::wood (la leñera del castro, en cargas); la capa de juego la reparte entre las "
             "casas o la pone junto a la croa"),
    "Piedra": ("piedra del cerro sin labrar", 0.016, (4, 12, 30, 60, 120), (1, 8, 20, 45, 90),
               "ZonesSystem: CastroZones::stone (piedra y barro, en cargas), la parte de piedra"),
    "Tierra": ("tierra y xabre sueltos (y el barro sacado)", 0.019, (4, 12, 30, 60, 120), (1, 8, 20, 45, 90),
               "ConstructionSystem: lo sacado de los agujeros y la zanja (barro en cestos de 25 kg); y la parte de "
               "barro del montón"),
    "Brezo": ("brezo cortado en haces para la cubierta", 0.3, (1, 3, 8, 16, 32), (1, 2, 5, 12, 24),
              "ConstructionSystem: el material brezo de la obra (cargas de 25 kg, unos 6 haces cada una)"),
}
DENSITY_NOTE = ("Volumen aparente por carga de 25 kg (reconstrucción): leña de roble apilada 0,055 m³ (unos 450 kg/m³ "
                "con huecos); piedra suelta 0,016 m³ (granito 2,65 t/m³ con un 40 % de huecos); tierra suelta 0,019 m³ "
                "(unos 1,3 t/m³); brezo en haces 0,3 m³ (unos 80 kg/m³).")


def billet(m, rng, x, y0, y1, z, r_, lod):
    """A split oak billet along Y, both ends chopped with the axe (blunt, off-centre points; no saw cut)."""
    sides = (5, 3, 3)[lod]
    tip = lambda: (rng.normal(0, 0.35 * r_), rng.normal(0, 0.35 * r_))  # noqa: E731
    t0, t1 = tip(), tip()
    cut = rng.uniform(0.05, 0.09)
    pts = [(x + t0[0], y0, z + t0[1]), (x, y0 + cut, z), (x, y1 - cut, z), (x + t1[0], y1, z + t1[1])]
    before = len(m.f)
    cj.tube(m, pts, [r_ * 0.6, r_, r_, r_ * 0.6], sides, "madera", col=(0.2, 0.1, rng.uniform(0.2, 0.8)), jitter=0.12,
            rng=rng)
    if rng.uniform() < 0.5:
        for f in range(sides, 2 * sides, 2):
            m.slot[before + f] = "corteza"
    # The chopped ends (first and last segments and the caps) in the pale end grain, so the pile reads from afar.
    for f in list(range(sides)) + list(range(2 * sides, 3 * sides + 2)):
        m.slot[before + f] = "testa"


def woodpile(lod, rng, L, H, rows, stakes):
    """A stack of billets L long and H high, `rows` stacks deep (0.6 m each), between pairs of stakes; L = 0: a few
    billets thrown on the ground."""
    m = cj.Mesh()
    depth = 0.6
    if L == 0:
        for _ in range((10, 6, 3)[lod]):
            a = rng.uniform(0, 2 * math.pi)
            x, y = rng.normal(0, 0.25, 2)
            r_ = rng.uniform(0.045, 0.07)
            c, s = math.cos(a), math.sin(a)
            p0, p1 = np.array([x - c * 0.3, y - s * 0.3, r_]), np.array([x + c * 0.3, y + s * 0.3, r_ + rng.uniform(0, 0.08)])
            cj.tube(m, [p0, p1], [r_, r_ * 0.95], (5, 3, 3)[lod], "madera", col=(0.2, 0.2, rng.uniform(0.2, 0.8)))
            m.slot[-1] = m.slot[-2] = "testa"
        return m
    size = (0.12, 0.2, 0.3)[lod]
    for row in range(rows):
        yc = (row - (rows - 1) / 2) * (depth + 0.05)
        y0, y1 = yc - depth / 2, yc + depth / 2
        if stakes:
            for x in (-L / 2 - 0.06, L / 2 + 0.06):
                for y in (y0, y1):
                    cj.tube(m, [(x, y, -0.3), (x, y, H + 0.15)], 0.04, (6, 4, 4)[lod], "corteza", col=(0.1, 0.2, 0.5))
        cj.tube(m, [(-L / 2 - 0.15, yc - 0.12, 0.04), (L / 2 + 0.15, yc - 0.14, 0.04)], 0.045, 5, "corteza",
                col=(0.2, 0.4, 0.5))
        cj.tube(m, [(-L / 2 - 0.15, yc + 0.12, 0.04), (L / 2 + 0.15, yc + 0.1, 0.04)], 0.045, 5, "corteza",
                col=(0.2, 0.4, 0.5))
        if lod == 2:
            box = [(-L / 2, y0, 0.08), (L / 2, y0, 0.08), (L / 2, y1, 0.08), (-L / 2, y1, 0.08),
                   (-L / 2, y0, H), (L / 2, y0, H), (L / 2, y1, H), (-L / 2, y1, H)]
            ids = [m.vert(p, (0.3, 0.1, 0.5)) for p in box]
            for q, pick in (((0, 1, 5, 4), (0, 2)), ((1, 2, 6, 5), (1, 2)), ((2, 3, 7, 6), (0, 2)), ((3, 0, 4, 7), (1, 2)),
                            ((4, 5, 6, 7), (0, 1))):
                # the two faces across Y are the ends of the billets: end grain (what reads at 60 m)
                m.face([ids[i] for i in q], "testa" if q in ((0, 1, 5, 4), (2, 3, 7, 6)) else "madera",
                       [(box[i][pick[0]], box[i][pick[1]]) for i in q])
            continue
        nrow = max(1, int(H / size))
        n = max(1, int(L / size))
        for r in range(nrow):
            for k in range(n):
                x = -L / 2 + size * (k + 0.5) + (0.25 * size if r % 2 else 0.0)
                if x > L / 2:
                    continue
                billet(m, rng, x, y0 + rng.normal(0, 0.02), y1 + rng.normal(0, 0.02), 0.1 + size * (r + 0.5),
                       size * rng.uniform(0.42, 0.55), lod)
    if lod < 2 and L >= 1.8:
        cj.faggot(m, np.array([L / 2 + 0.35, 0.0, 0.55]), np.array([0.25, 0.1, 1.0]), lod, rng)
    return m


def dome(V, k):
    """Radius and height of a dome z = H (1 - (r/R)^2)^0.8 of volume V with H = k R (volume about 0.53 pi R^2 H)."""
    R = (V / (0.53 * math.pi * k)) ** (1 / 3)
    return R, k * R


def stone_pile(lod, rng, V):
    m = cj.Mesh()
    R, H = dome(V, 0.42)
    cj.lump_cap(m, R, H * 0.8, (4, 2, 2)[lod], (20, 12, 8)[lod], "piedra", rng,
                lambda t: (0.6 - 0.3 * t, 0.2 * t, 0.5), noise=0.18)
    n = int((min(70, 14 + 30 * R), min(30, 6 + 12 * R), 0)[lod])
    for _ in range(n):
        a = rng.uniform(0, 2 * math.pi)
        r = R * math.sqrt(rng.uniform(0, 1))
        base = H * 0.8 * max(0.0, 1 - (r / R) ** 2) ** 0.8
        col = (0.3, 0.1, rng.uniform(0.2, 0.8))
        if rng.uniform() < 0.55:
            L = rng.uniform(0.25, 0.55)
            size = (L, L * rng.uniform(0.5, 0.8), rng.uniform(0.05, 0.12))
            cj.stone_block(m, (r * math.cos(a), r * math.sin(a), base + size[2] / 2), size, rng, col,
                           heading=a + math.pi / 2, tilt=rng.uniform(0.1, 0.5) * (r / R))
        else:
            sz = rng.uniform(0.15, 0.34)
            size = (sz * rng.uniform(1.0, 1.6), sz, sz * rng.uniform(0.6, 0.9))
            cj.stone_block(m, (r * math.cos(a), r * math.sin(a), base + size[2] * 0.35), size, rng, col)
    return m


def earth_pile(lod, rng, V):
    m = cj.Mesh()
    R, H = dome(V, 0.5)
    cj.lump_cap(m, R, H, (8, 4, 2)[lod], (32, 16, 8)[lod], "tierra", rng, lambda t: (0.2, 0.0, 0.3 + 0.4 * t), noise=0.12)
    if lod < 2:      # a few stones of xabre and clods on the slope
        for _ in range(int((8 + 6 * R, 3 + 2 * R)[lod])):
            a = rng.uniform(0, 2 * math.pi)
            r = R * rng.uniform(0.5, 1.0)
            z = H * max(0.0, 1 - (r / R) ** 2) ** 0.8
            cj.blob(m, (r * math.cos(a), r * math.sin(a), z), (0.07, 0.05, 0.04), "tierra", rng, sub=0, rough=0.3,
                    col=(0.3, 0.0, rng.uniform(0.2, 0.8)))
    return m


def heather_pile(lod, rng, V, loads):
    """Sheaves stacked crosswise; a dome of heather carries the colour where the sheaves are not drawn."""
    m = cj.Mesh()
    R, H = dome(V, 0.75)
    if loads > 1 or lod == 2:
        cj.lump_cap(m, R * 0.9, H * 0.85 if loads > 1 else 0.12, (6, 3, 2)[lod], (28, 14, 8)[lod], "cubierta", rng,
                    lambda t: (0.6 - 0.3 * t, 0.0, 0.3 + 0.4 * t), noise=0.3)
        if lod < 2 and loads > 1:   # stems poking out of the stack, so the core reads as heather and not as a tent
            pd = []
            for _ in range(int(min(220, 30 * loads) * (1.0, 0.35)[lod])):
                a = rng.uniform(0, 2 * math.pi)
                r = R * 0.9 * math.sqrt(rng.uniform(0, 1))
                z = H * 0.85 * max(0.0, 1 - (r / (R * 0.9)) ** 2) ** 0.8
                pd.append(((r * math.cos(a), r * math.sin(a), z), (math.cos(a), math.sin(a), rng.uniform(-0.2, 0.6))))
            cj.twigs(m, pd, lod, rng, slot="cubierta", per=1.0 / (1.0, 0.35)[lod])
    n = int((min(26, 6 * loads), min(10, 3 * loads), 0)[lod])
    for k in range(n):
        a = rng.uniform(0, 2 * math.pi)
        r = R * math.sqrt(rng.uniform(0, 0.9))
        zc = (H * 0.85 * max(0.0, 1 - (r / (R * 0.9)) ** 2) ** 0.8 if loads > 1 else 0.0) + 0.1 + 0.15 * (k % 3) * (loads == 1)
        heading = rng.normal(0.0, 0.5) + (math.pi if k % 2 else 0.0)
        d = np.array([math.cos(heading), math.sin(heading), rng.normal(0.05, 0.08)])
        cj.heather_sheaf(m, np.array([r * math.cos(a), r * math.sin(a), zc]), d, min(lod, 1), rng,
                         length=rng.uniform(0.85, 1.1))
    return m


def catalogue():
    out = []
    for kind, (what, per, loads, since, _src) in KINDS.items():
        for k, (n, d) in enumerate(zip(loads, since)):
            V = n * per
            name = "SM_%s_E%d" % (kind, k + 1)
            if kind == "Lena":
                shapes = [(0, 0, 1, False), (0.9, 0.6, 1, False), (1.8, 0.75, 1, True), (2.7, 1.0, 1, True),
                          (2.8, 1.0, 2, True)]
                L, Hh, rows, stakes = shapes[k]
                build = (lambda lod, rng, L=L, Hh=Hh, rows=rows, stakes=stakes: woodpile(lod, rng, L, Hh, rows, stakes))
                shape = ("unos tarugos tirados en el suelo" if L == 0 else
                         "pila de %.1f m de largo y %.2f m de alto%s%s" % (L, Hh, " en dos filas" if rows > 1 else "",
                                                                          " entre estacas" if stakes else ""))
            elif kind == "Piedra":
                build = (lambda lod, rng, V=V: stone_pile(lod, rng, V))
                shape = "montón de lajas y bloques angulosos (%.2f m³)" % V
            elif kind == "Tierra":
                build = (lambda lod, rng, V=V: earth_pile(lod, rng, V))
                shape = "montón de tierra suelta (%.2f m³)" % V
            else:
                build = (lambda lod, rng, V=V, n=n: heather_pile(lod, rng, V, n))
                shape = "haces de brezo (%d)%s" % (6 * n, " cruzados en un montón" if n > 1 else " sueltos")
            out.append(dict(name=name, build=build, kind=kind, step=k + 1, loads=n, since=d,
                            ficha="%s, escalón %d: %s, para unas %d cargas de 25 kg." % (what.capitalize(), k + 1, shape, n)))
    return out


def build_all():
    out = []
    for p in catalogue():
        meshes = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]
        out.append((p, meshes))
    return out


def write_all(built):
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = cj.materials()
    used = sorted(set(s for _p, ms in built for m in ms for s in m.slot), key=list(cj.SLOTS).index)
    manifest = {
        "que": "Montones por escalones para Unreal: leña, piedra, tierra y brezo en 5 tamaños, que la capa de juego "
               "elige por la cantidad del núcleo (referencias-distancias.md §4.1). Generado por "
               "tools/render/montones_juego.py.",
        "certeza": "reconstruccion",
        "fuentes": "sim/include/galsim/zones.hpp (CastroZones::wood y ::stone, kLoadKg = 25); data/construccion.json "
                   "(brezo y barro, cargas y cestos de 25 kg); docs/arte/biblia-visual.md 4.1",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Unreal invierte la Y (caja_unreal_cm); pivote "
                    "en el suelo, en el centro; las pilas de leña, a lo largo de X.",
        "canales": {"UV_Metros": "UV0, metros de la superficie", "UV_Avance": "sin uso (0)",
                    "Canales": "color de vértice lineal: R oclusión, G barro salpicado, B variación"},
        "slots": {s: cj.SLOTS[s][0] for s in used},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "volumen": DENSITY_NOTE,
        "regla": "Para una cantidad C (en cargas), la pieza del mayor escalón con desde <= C; nada si C < desde del "
                 "primero; por encima del último, ceil(C / cargas del último) piezas del último, juntas. Al pasar de "
                 "escalón, cambiar la pieza al amanecer (no a mitad de la vista) o con un fundido corto.",
        "escalones": {},
        "piezas": [],
    }
    for kind, (what, per, loads, since, src) in KINDS.items():
        manifest["escalones"][kind.lower()] = {
            "que": what, "lee": src, "m3_por_carga": per,
            "piezas": [{"pieza": "SM_%s_E%d" % (kind, k + 1), "desde": d, "cargas": n} for k, (n, d) in
                       enumerate(zip(loads, since))]}
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": "monton", "ficha": p["ficha"], "certeza": "reconstruccion", "tareas": [],
                 "capa": None, "escalon": p["step"], "cargas": p["loads"], "desde": p["since"],
                 "colision": p["kind"] in ("Lena", "Piedra") and p["step"] >= 3, "lods": []}
        for lod, m in zip(LODS, meshes):
            ob = cj.to_blender("%s_LOD%d" % (p["name"], lod), m, mats)
            fname = "%s_LOD%d.fbx" % (p["name"], lod)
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
        manifest["piezas"].append(entry)
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


def preview(built, samples, threads, render=True):
    """Four rows (wood, stone, earth, heather), the five steps left to right, with a person of 1.60 m."""
    import bpy
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view
    import creatures
    sc = cj.reset_scene()
    mats = cj.materials()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = 2400, 1350
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.2
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.32, 0.34, 0.37, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.0
    sun.angle = math.radians(4)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(50), 0, math.radians(-30))
    gm = bpy.data.meshes.new("ground")
    gm.from_pydata([(-40, -40, 0), (40, -40, 0), (40, 40, 0), (-40, 40, 0)], [], [(0, 1, 2, 3)])
    gmat = bpy.data.materials.new("ground")
    gmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.12, 0.10, 0.075, 1)
    gm.materials.append(gmat)
    sc.collection.objects.link(bpy.data.objects.new("ground", gm))
    marks = []
    xs = [0.0, 3.6, 7.6, 12.2, 17.2]
    rows = {"Lena": 0.0, "Piedra": -4.5, "Tierra": -9.0, "Brezo": -14.0}
    for p, meshes in built:
        ob = cj.to_blender(p["name"], meshes[0], mats)
        x, y = xs[p["step"] - 1], rows[p["kind"]]
        ob.location = (x, y, 0)
        if p["kind"] == "Lena" and p["step"] == 1:
            marks.append(("", None))
        top = max(v[2] for v in meshes[0].v)
        marks.append(("%d carga%s" % (p["loads"], "" if p["loads"] == 1 else "s"), Vector((x, y - 1.6, 0.0))))
        if p["step"] == 1:
            marks.append(({"Lena": "leña", "Piedra": "piedra", "Tierra": "tierra", "Brezo": "brezo"}[p["kind"]],
                          Vector((-2.4, y, 0.3))))
        del top
    v, f, _mi, col = creatures.person(5, "F", 30, pose="stand")
    v = np.asarray(v, float)
    v *= 1.60 / v[:, 2].max()
    pm = bpy.data.meshes.new("person")
    pm.from_pydata([tuple(q + (21.0, -2.0, 0)) for q in v], [], [tuple(q) for q in f])
    ca = pm.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
    ca.data.foreach_set("color", [c for rgb in np.asarray(col) for c in (*rgb[:3], 1.0)])
    pmat = bpy.data.materials.new("person")
    at = pmat.node_tree.nodes.new("ShaderNodeAttribute")
    at.attribute_name = "Col"
    pmat.node_tree.links.new(at.outputs["Color"], pmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    pm.materials.append(pmat)
    sc.collection.objects.link(bpy.data.objects.new("person", pm))
    marks.append(("persona de 1,60 m", Vector((21.0, -2.0, 1.75))))
    cam = bpy.data.cameras.new("cam")
    cam.lens = 48
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector((9.5, -40.0, 17.0))
    target = Vector((9.0, -7.5, -0.5))
    co.rotation_euler = (target - co.location).to_track_quat("-Z", "Y").to_euler()
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "montones_previa.png")
    sc.render.filepath = tmp
    if render:
        bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    out = []
    for label, p in marks:
        if p is None:
            continue
        uv = world_to_camera_view(sc, co, p)
        out.append((label, uv.x, 1 - uv.y))
    return tmp, out


def sheet(src, marks):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()
    img = Image.open(src).convert("RGB")
    W, H = img.size
    out = Image.new("RGB", (W, H + 140 + 170), (22, 20, 18))
    out.paste(img, (0, 140))
    d = ImageDraw.Draw(out)
    d.text((40, 24), "Montones por escalones · leña, piedra, tierra y brezo", font=font("Caladea-Bold", 52), fill=(236, 228, 214))
    d.text((40, 88), "Cada escalón, del volumen de sus cargas de 25 kg; la capa de juego elige el escalón por la cifra del núcleo. "
                     "Blender en la nube, no Unreal.", font=font("Caladea-Italic", 28), fill=(196, 186, 168))
    lab = font("Inter-SemiBold", 24)
    for text, x, y in marks:
        px, py = x * W, 140 + y * H - 16
        tw = d.textlength(text, font=lab)
        px = min(max(px, tw / 2 + 16), W - tw / 2 - 16)      # never cut by the edge
        d.rectangle((px - tw / 2 - 6, py - 3, px + tw / 2 + 6, py + 29), fill=(22, 20, 18))
        d.text((px - tw / 2, py), text, font=lab, fill=(232, 222, 204))
    notes = ["Todo reconstrucción: leña de roble hendida a hacha (sin sierra), granito del cerro sin labrar (lajas y bloques, no cantos "
             "rodados), tierra y xabre de los agujeros, brezo atado en haces.",
             "Volúmenes por carga: leña apilada 0,055 m³, piedra suelta 0,016 m³, tierra suelta 0,019 m³, brezo en haces 0,3 m³ "
             "(densidades aparentes de referencia, sin dato castreño)."]
    y = 140 + H + 30
    for line in notes:
        d.text((40, y), line, font=font("Inter-Regular", 23), fill=(190, 180, 162))
        y += 44
    out.save(PREVIEW, quality=88)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--previa", action="store_true")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--solo-pie", action="store_true", help="only the captions, on the last render (LAMINA_TMP)")
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if args.solo_pie:
        src, marks = preview(build_all(), args.samples, args.threads, render=False)
        sheet(src, marks)
        print("lámina:", PREVIEW)
        return 0
    if args.comprobar:
        return 0 if cj.comprobar() else 1
    built = build_all()
    write_all(built)
    ok = cj.comprobar()
    if args.previa:
        src, marks = preview(built, args.samples, args.threads)
        sheet(src, marks)
        print("lámina:", PREVIEW)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
