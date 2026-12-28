"""What is seen in the scene when the core moves it (decision 0100, 69 a; docs/diseno/dominar-el-castro.md, week 1;
P1830-P1833): the art pieces of the scenes of the mock-up cronica-eco.png, all own and made by script.

  SM_Haz_Lena            the bundle of firewood carried on the back, back from the wood zone (3 LOD)
  SM_Cesto_Espalda_Lleno the back basket full of grain, covered with a cloth and tied, the grain showing at one side:
                         what goes from house to house when one lends, pays back or trades (P1832)

Both go on the back like SM_Cesto_Espalda (ALethesPerson::PlaceTool, OnBack): pivot at the foot of the load, the
carrier's side at -X. They are written into game/Fuentes/Objetos and merged into its manifest ("generador"), so the
import of the objects (tools/unreal/cabanas_importar.py) takes them with the rest; tools/render/objetos_juego.py keeps
them when it rewrites the manifest.

The pale end grain of the woodpile (slot "testa") is in tools/render/montones_juego.py, and the gestures of the
assembly, the cold and the party after a theft in tools/unreal/gestos_crear.py (poses as numbers) and
game/Datos/gestos.json. --lamina draws everything on one sheet with blocking figures solved by gestos_crear.solve
(not Unreal, not the mannequin: the pose, its weight and its props), and the woodpile seen from 60 m.

Needs Blender as a Python module (/tmp/blendenv, tools/render/README.md). Usage:
  python tools/render/escenas_juego.py                     # FBX + manifest (a few seconds)
  python tools/render/escenas_juego.py --comprobar         # re-read the FBX of the objects
  python tools/render/escenas_juego.py --lamina [--prueba] # docs/capturas/render/escenas-se-ve.png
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
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "unreal"))
import cabanas_juego as cj  # noqa: E402
import objetos_juego as oj  # noqa: E402
import montones_juego as mj  # noqa: E402  (registers the slot "testa")
import gestos_crear as gc  # noqa: E402

ROOT = cj.ROOT
OUT_DIR = oj.OUT_DIR
SHEET = os.path.join(ROOT, "docs", "capturas", "render", "escenas-se-ve.png")
GENERATOR = "tools/render/escenas_juego.py"
cj.SLOTS.update({
    "grano": ("grano de cebada o escanda limpio (el que se presta o se da)", (0.36, 0.26, 0.12), 0.8),
    "cuerda": ("cordel retorcido de fibra vegetal o tira de cuero", (0.13, 0.10, 0.065), 0.9),
    "abedul": ("corteza de abedul, blanca grisácea con lenticelas oscuras", (0.55, 0.53, 0.48), 0.85),
})
LODS = cj.LODS
ON_BACK = "pie de la carga, a la espalda como SM_Cesto_Espalda (ALethesPerson::PlaceTool: OnBack, giro de 180°); el lado de quien lo lleva, −X"


def ring_frame(axis):
    axis = np.asarray(axis, float)
    axis /= np.linalg.norm(axis)
    a, b = cj.frame_of(axis)
    return axis, a, b


# ------------------------------------------------------------------------------------------- the bundle of wood
def haz_lena(lod, rng):
    """About 1 m of wood from the monte: branches and thin trunks 2-9 cm thick, oak with some birch (pale bark), a few
    crooked tips, cut with the axe at both ends (pale end grain, "testa"), tied with two withies (vencejo, "varas": two
    turns and a twisted knot) and a carrying cord looped on the -X side,
    like the straps of the back basket. Leaning 12 degrees away from the back. About 20-25 kg (a load of the core)."""
    m = cj.Mesh()
    tilt = math.radians(12)
    axis = np.array([math.sin(tilt), 0.0, math.cos(tilt)])
    across = np.array([math.cos(tilt), 0.0, -math.sin(tilt)])   # +X side, away from the back
    side = np.array([0.0, 1.0, 0.0])
    base = np.array([0.03, 0.0, 0.0])
    L, R = 1.0, 0.12
    if lod == 2:
        cj.tube(m, [base, base + axis * L * 0.5, base + axis * L], [R, R * 1.03, R * 0.97], 7, "corteza",
                col=(0.15, 0.0, 0.5))
        m.slot[-1] = m.slot[-2] = "testa"
    else:
        # branches and thin trunks of several thicknesses from the monte (Iria, 28-12): oak mostly, some birch with
        # its pale bark, a crooked tip here and there; cut with the axe at the ends, not split billets
        n = (15, 8)[lod]
        sides = (6, 4)[lod]
        for k in range(n):
            rr = R * 0.86 * math.sqrt((k + 0.5) / n)
            ang = k * 2.39996 + rng.normal(0, 0.1)
            off = across * rr * math.cos(ang) + side * rr * math.sin(ang)
            r_ = float(rng.choice([0.012, 0.018, 0.026, 0.035, 0.045])) * rng.uniform(0.9, 1.1) * (1.0 if lod == 0 else 1.15)
            ln = L + rng.uniform(-0.18, 0.12) + (0.1 if r_ < 0.02 else 0.0)
            p0 = base + off + axis * rng.uniform(-0.05, 0.05)
            p1 = base + off * 1.06 + axis * ln + rng.normal(0, 0.008, 3)
            pts = [p0 + (p1 - p0) * t for t in (0.0, 0.35, 0.7, 1.0)]
            pts[1] = pts[1] + rng.normal(0, 0.012, 3)
            pts[2] = pts[2] + rng.normal(0, 0.015, 3)
            if r_ < 0.022 and rng.uniform() < 0.6:     # thin branch: a crooked tip
                pts[3] = pts[3] + (across * rng.normal(0, 1) + side * rng.normal(0, 1)) * 0.05
            birch = rng.uniform() < 0.25
            cj.tube(m, pts, [r_, r_ * 0.95, r_ * 0.85, r_ * (0.55 if r_ < 0.022 else 0.8)], sides,
                    "abedul" if birch else "corteza", col=(0.15, 0.0, rng.uniform(0.2, 0.8)))
            m.slot[-1] = m.slot[-2] = "testa"
    for s in (0.22, 0.72):     # the two withies
        c = base + axis * L * s
        seg = (14, 10, 8)[lod]
        pts = [c + (across * math.cos(t) + side * math.sin(t)) * (R + 0.012) for t in np.linspace(0, 2 * math.pi, seg + 1)]
        cj.tube(m, pts, 0.009, (5, 3, 3)[lod], "varas", col=(0.2, 0.0, 0.5), caps=False)
        if lod < 2:            # the second turn of the withy, a little offset
            pts2 = [p + axis * 0.018 + across * 0.004 for p in pts]
            cj.tube(m, pts2, 0.008, (5, 3)[lod], "varas", col=(0.2, 0.0, 0.5), caps=False)
        if lod == 0:           # the twisted knot where the withy is closed: three short turned segments
            knot = c + across * (R + 0.022)
            for j in range(3):
                q = knot + axis * (0.012 * j - 0.012)
                cj.tube(m, [q - side * 0.02 - axis * 0.01, q + across * 0.012, q + side * 0.02 + axis * 0.01], 0.008, 4,
                        "varas", col=(0.2, 0.0, 0.5))
            cj.tube(m, [knot, knot + across * 0.03 + axis * 0.06], 0.007, 4, "varas", col=(0.2, 0.0, 0.5))  # the end tucked
    if lod < 2:                # the carrying strap, two loops on the carrier's side (Iria 28-12: "a la espalda, con correa: vale")
        for s in (-1, 1):
            top = base + axis * L * 0.72 - across * (R + 0.012) + side * s * 0.07
            bot = base + axis * L * 0.22 - across * (R + 0.012) + side * s * 0.07
            mid = 0.5 * (top + bot) - across * 0.09
            cj.tube(m, [top, top - across * 0.05 - axis * 0.03, mid, bot - across * 0.04, bot], 0.008, (5, 3)[lod], "cuerda",
                    col=(0.3, 0.0, 0.5), caps=False)
    return m


# ---------------------------------------------------------------------------------------- the full back basket
def polar_sheet(m, pos, nu, na, slot, flip=False, col=(0.0, 0.0, 0.5)):
    """A sheet over the disc u in [0, 1], a in [0, 2 pi): pos(u, a) -> point; centre fan, quads outside."""
    centre = m.vert(pos(0.0, 0.0), col)
    rings = [[m.vert(pos(i / nu, 2 * math.pi * j / na), col) for j in range(na)] for i in range(1, nu + 1)]

    def uv(v):
        x, y, z = m.v[v]
        return (x + 0.5 * z, y + 0.5 * z)
    for j in range(na):
        j1 = (j + 1) % na
        tri = [centre, rings[0][j], rings[0][j1]]
        tri = tri[::-1] if flip else tri
        m.face(tri, slot, [uv(v) for v in tri])
        for i in range(nu - 1):
            q = [rings[i][j], rings[i + 1][j], rings[i + 1][j1], rings[i][j1]]
            q = q[::-1] if flip else q
            m.face(q, slot, [uv(v) for v in q])


def cesto_lleno(lod, rng):
    """SM_Cesto_Espalda with grain heaped to the mouth, a woollen cloth over it hanging 10 cm down the sides and tied
    with a cord under the rim; the cloth is pulled back at one side (+X+Y) so the grain shows. Some 40-45 kg of grain
    would fill it: the scene carries one per 20 kg (P1832), so it is shown full for any amount."""
    m = oj.basket("espalda")(lod, rng)
    h, rim, sq = 0.55, 0.215, 0.8
    ph = rng.uniform(0, 2 * math.pi, 3)
    nu, na = (7, 4, 2)[lod], (40, 22, 12)[lod]
    gap_at, gap_w = math.radians(35), 0.6

    def gap(a):
        d = abs(math.atan2(math.sin(a - gap_at), math.cos(a - gap_at))) / gap_w
        return 1.0 if d >= 1 else d * d * (3 - 2 * d)

    def grain(u, a):
        bump = 0.004 * math.sin(9 * a + ph[0]) * math.sin(7 * u) if lod == 0 else 0.0
        r = rim * 0.97 * u
        return (r * math.cos(a), r * math.sin(a) * sq, h - 0.012 + 0.065 * max(0.0, 1 - u * u) ** 0.8 + bump)
    polar_sheet(m, grain, nu, na, "grano", col=(0.0, 0.0, 0.5))

    def cloth(off):
        def at(u, a):
            reach = 0.34 + 0.96 * gap(a)            # how far the cloth goes from the middle, 1.3 = hanging 10 cm
            w = u * reach
            fold = 0.012 * math.sin(7 * a + ph[1]) * min(w, 1.0) + 0.006 * math.sin(13 * a + ph[2]) * min(w, 1.0)
            if w <= 1.0:
                r = rim * 1.02 * w + fold * 0.5
                z = h + 0.077 * max(0.0, 1 - w * w) ** 0.8 + fold * 0.4
                if reach < 1.0 and w > reach - 0.12:   # the edge pulled back rolls up a little
                    z += 0.015
            else:
                r = rim * (1.07 + fold * 2)
                z = h - (w - 1.0) / 0.3 * 0.10
            r += off
            return (r * math.cos(a), r * math.sin(a) * sq, z + off)
        return at
    polar_sheet(m, cloth(0.0), nu + (3, 2, 1)[lod], na, "lana_tejida", col=(0.0, 0.0, 0.6))
    polar_sheet(m, cloth(-0.004), nu + (3, 2, 1)[lod], na, "lana_tejida", flip=True, col=(0.2, 0.0, 0.5))
    if lod < 2:                # the cord under the rim, not where the cloth is pulled back
        arc = [a for a in np.linspace(gap_at + gap_w, gap_at + 2 * math.pi - gap_w, (28, 16)[lod])]
        pts = [(rim * 1.1 * math.cos(a), rim * 1.1 * math.sin(a) * sq, h - 0.045) for a in arc]
        cj.tube(m, pts, 0.006, 3, "cuerda", col=(0.3, 0.0, 0.5))
    return m


def catalogue():
    return [
        oj.piece("SM_Haz_Lena", haz_lena, "lena",
                 "Haz de leña para la espalda, 1 m y 24 cm de grueso (unos 20-25 kg, una carga del núcleo): ramas de "
                 "3-8 cm y algún tarugo hendido, cortados con hacha (testa clara), atados con dos vencejos y un cordel "
                 "en dos lazadas en el lado de quien lo lleva (−X). Inclinado 12° hacia fuera. La vuelta de la zona de "
                 "leña (0100, 69 a).",
                 "reconstrucción: haz y atadura (vencejo o cuerda, pendiente de Iria); leña de roble y lo que dé el monte",
                 pivote=ON_BACK),
        oj.piece("SM_Cesto_Espalda_Lleno", cesto_lleno, "cesto",
                 "SM_Cesto_Espalda lleno de grano, tapado con un paño de lana que cuelga 10 cm y atado bajo el borde; "
                 "el paño, recogido en un lado (+X+Y) para que se vea el grano. Lo que va de casa a casa (P1832: "
                 "préstamo, devolución, trueque, simiente; uno por cada 20 kg).",
                 "reconstrucción: cesto, paño y cordel (cesto, saco o vasija, pendiente de Iria)", pivote=ON_BACK),
    ]


# ---------------------------------------------------------------------------------------------------- export
def write_pieces():
    import bpy
    built = [(p, [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]) for p in catalogue()]
    path = os.path.join(OUT_DIR, "manifiesto.json")
    with open(path, encoding="utf-8") as f:
        man = json.load(f)
    cj.reset_scene()
    mats = cj.materials()
    names = {p["name"] for p, _ in built}
    pieces = [q for q in man["piezas"] if q["nombre"] not in names]
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["kind"], "ficha": p["ficha"], "certeza": p["certeza"],
                 "pivote": p["pivote"], "generador": GENERATOR, "tareas": [], "capa": None, "lods": []}
        for lod, mesh in zip(LODS, meshes):
            for s in set(mesh.slot):
                man["slots"].setdefault(s, cj.SLOTS[s][0])
            ob = cj.to_blender("%s_LOD%d" % (p["name"], lod), mesh, mats)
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
        pieces.append(entry)
    man["piezas"] = pieces
    with open(path, "w", encoding="utf-8") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return built


# ------------------------------------------------------------------------------------------------------ sheet
CLAY = (0.42, 0.40, 0.37)
BONES = [("pelvis", "spine_02", 13.0), ("spine_02", "spine_05", 14.0), ("spine_05", "neck_02", 6.0),
         ("upperarm_l", "lowerarm_l", 4.6), ("lowerarm_l", "hand_l", 3.8), ("upperarm_r", "lowerarm_r", 4.6),
         ("lowerarm_r", "hand_r", 3.8), ("thigh_l", "calf_l", 7.0), ("calf_l", "foot_l", 5.0), ("thigh_r", "calf_r", 7.0),
         ("calf_r", "foot_r", 5.0), ("foot_l", "ball_l", 4.0), ("foot_r", "ball_r", 4.0), ("clavicle_l", "upperarm_l", 5.0),
         ("clavicle_r", "upperarm_r", 5.0), ("thigh_l", "thigh_r", 9.0)]


def body_mesh(gesture, moment, mirror=False):
    """A blocking figure of a gesture at a moment: capsules on the bones of the solved pose (mannequin space, cm)."""
    seconds, base, keys = gc.GESTURES[gesture]
    pose = gc.pose_at(base, keys, moment, gesture not in gc.LINEAR)
    body = gc.solve(gc.check_rest(), pose)
    m = cj.Mesh()
    k = -1.0 if mirror else 1.0

    def at(bone, off=(0.0, 0.0, 0.0)):
        p, q = body[bone]
        v = gc.add(p, gc.rotate(q, off))
        return np.array([k * v[0], v[1], v[2]]) / 100.0
    for a, b, r in BONES:
        cj.tube(m, [at(a), at(b)], r / 100.0, 8, "barro", col=(0.0, 0.0, 0.5))
        for end in (a, b):
            cj.blob(m, at(end), (r / 100.0,) * 3, "barro", np.random.default_rng(1), sub=1, rough=0.0,
                    col=(0.0, 0.0, 0.5), flat_bottom=False)
    cj.blob(m, at("head", (0, 3, 10)), (0.09, 0.1, 0.115), "barro", np.random.default_rng(2), sub=2, rough=0.0,
            col=(0.0, 0.0, 0.5), flat_bottom=False)
    cj.blob(m, at("head", (0, 11, 9)), (0.02, 0.03, 0.02), "barro", np.random.default_rng(3), sub=1, rough=0.0,
            col=(0.0, 0.0, 0.5), flat_bottom=False)     # the nose: where she looks
    for s in "lr":
        cj.blob(m, at("hand_" + s, (0, 0, 0)) + (at("hand_" + s) - at("lowerarm_" + s)) * 0.35, (0.04, 0.04, 0.04), "barro",
                np.random.default_rng(4), sub=1, rough=0.0, col=(0.0, 0.0, 0.5), flat_bottom=False)
    return m, at


def preview(built, samples, threads, res):
    import bpy
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view
    sc = cj.reset_scene()
    mats = cj.materials()
    clay = bpy.data.materials.new("clay")
    clay.use_nodes = True
    clay.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*CLAY, 1)
    clay.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.7
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.3
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.32, 0.34, 0.37, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.2
    sun.angle = math.radians(4)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(50), 0, math.radians(35))
    gm = bpy.data.meshes.new("ground")
    gm.from_pydata([(-40, -40, 0), (40, -40, 0), (40, 40, 0), (-40, 40, 0)], [], [(0, 1, 2, 3)])
    gmat = bpy.data.materials.new("ground")
    gmat.use_nodes = True
    gmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.11, 0.095, 0.07, 1)
    gm.materials.append(gmat)
    sc.collection.objects.link(bpy.data.objects.new("ground", gm))
    marks = []
    meshes = {p["name"]: ms for p, ms in built}

    def put(mesh, name, loc, yaw=0.0, mat=None, scale=1.0):
        ob = cj.to_blender(name, mesh, mats)
        if mat is not None:      # the clay of the figures in place of "barro"
            for i, mt in enumerate(ob.data.materials):
                if mt.name.startswith("barro"):
                    ob.data.materials[i] = mat
        ob.location = loc
        ob.rotation_euler[2] = math.radians(yaw)
        ob.scale = (scale,) * 3
        return ob

    def figure(gesture, moment, x, y, yaw, label, mirror=False, load=None, staff=False, sub=None):
        mesh, at = body_mesh(gesture, moment, mirror)
        if staff:                # the staff (SM_Herr_Palo, 1.6 m): through the right hand, its foot ahead on the ground
            hand = at("hand_r") + (at("hand_r") - at("lowerarm_r")) * 0.35
            foot = np.array([hand[0], hand[1] + 0.22, 0.0])
            d = hand - foot
            top = foot + d / np.linalg.norm(d) * 1.6
            cj.tube(mesh, [foot, top], 0.016, 6, "madera", col=(0.0, 0.0, 0.5))
        # mannequin space looks to +Y; the figures look to +X of Blender before the yaw (rotate by -90)
        ob = put(mesh, "f_" + label, (x, y, 0), yaw - 90, clay)
        if load:                 # on the back like PlaceTool: the foot 36 cm behind and 78 cm up (x 1.1 for 180 cm)
            share = 180.0 / 163.0
            lo = put(meshes[load][0], load + "_" + label, (0, 0, 0))
            lo.parent = ob
            lo.location = (0.0, -0.36 * share, 0.78 * share)
            lo.rotation_euler = (0, 0, math.radians(-90))
            lo.scale = (share,) * 3
        marks.append((label, sub, ob, max(v[2] for v in mesh.v) + 0.12))
        return ob

    # back row: the pieces
    BACK = 3.4
    for name, x, sub in (("SM_Haz_Lena", -5.4, "haz de leña para la espalda, 3 LOD"),
                         ("SM_Cesto_Espalda_Lleno", -4.2, "cesto de espalda lleno, tapado con un paño, 3 LOD"),
                         ("SM_Cesto_Espalda", -3.1, "el cesto de espalda de antes, vacío (para comparar)")):
        mesh = meshes[name][0] if name in meshes else oj.basket("espalda")(0, np.random.default_rng(cj.seed_of(name)))
        ob = put(mesh, name, (x, BACK, 0), -60)
        marks.append((name, sub, ob, 1.15 if "Haz" in name else 0.75))
    for k, (step, x) in enumerate(((2, -1.2), (3, 1.3))):
        mesh = mj.woodpile(0, np.random.default_rng(cj.seed_of("SM_Lena_E%d" % step)), *((0.9, 0.6, 1, False), (1.8, 0.75, 1, True))[k])
        ob = put(mesh, "lena%d" % step, (x, BACK, 0), 0)
        marks.append(("SM_Lena_E%d" % step, "leñera con la testa clara (slot testa), LOD0", ob, 1.05))
    # front row: the gestures
    cx, cy = -4.4, -0.4      # the ring: the one who speaks and three who listen
    figure("hablar_manos", 0.22, cx, cy, -70, "hablar_manos", sub="asamblea: habla con las manos y mira el corro")
    for i, (a, mir, mo) in enumerate(((20, False, 0.0), (95, True, 0.6), (165, False, 0.4))):
        r = 1.0
        ang = math.radians(a)
        fx, fy = cx + r * math.cos(ang), cy + r * math.sin(ang)
        yaw = math.degrees(math.atan2(cy - fy, cx - fx))
        figure("escuchar", mo, fx, fy, yaw, "escuchar", mirror=mir,
               sub="asamblea: escucha con el peso en una pierna" if i == 0 else None)
    figure("encogido", 0.0, -2.4, -0.2, -70, "encogido", sub="frío: encogido, brazos cruzados")
    figure("manos_fuego", 0.0, -1.35, 0.0, -20, "manos_fuego", sub="frío: en cuclillas, las palmas al fuego")
    hearth = cj.Mesh()     # a clay plate flush with the ground and a border of flat slabs (Iria, 28-12), not a camp ring
    rng = np.random.default_rng(7)
    cj.blob(hearth, (0, 0, 0.0), (0.30, 0.30, 0.012), "barro", rng, sub=1, rough=0.05)
    for t in np.linspace(0, 2 * math.pi, 11)[:-1]:
        cj.blob(hearth, (0.34 * math.cos(t), 0.34 * math.sin(t), 0.004), (0.07, 0.07, 0.015), "piedra", rng, sub=1,
                rough=0.2)
    fire_at = (-1.35 + 0.72 * math.cos(math.radians(-20)), 0.72 * math.sin(math.radians(-20)), 0)
    put(hearth, "hogar", fire_at)
    embers = cj.Mesh()
    cj.blob(embers, (0, 0, 0.012), (0.15, 0.15, 0.025), "barro", rng, sub=1)
    em = bpy.data.materials.new("barro_brasas")
    em.use_nodes = True
    em.node_tree.nodes["Principled BSDF"].inputs["Emission Color"].default_value = (1.0, 0.35, 0.08, 1)
    em.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 6.0
    put(embers, "brasas", fire_at, mat=em)
    figure("andar_palo", 0.0, 0.5, 0.2, 0, "andar_palo", staff=True,
           sub="la partida del robo: andar deprisa con el palo (dos momentos; 148 cm/s)")
    figure("andar_palo", 0.125, 1.45, 0.2, 0, "andar_palo", staff=True)
    figure("acarrear", 0.0, 3.0, 0.3, 60, "acarrear", load="SM_Haz_Lena", sub="acarrear con SM_Haz_Lena: la vuelta de la leña")
    figure("acarrear", 0.5, 4.3, 0.3, 120, "acarrear", load="SM_Cesto_Espalda_Lleno",
           sub="acarrear con SM_Cesto_Espalda_Lleno: lo prestado, de casa a casa")
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = 11.4
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    target = Vector((-0.45, 1.2, 0.75))
    co.location = target + Vector((0.0, -16.0, 6.5))
    co.rotation_euler = (target - co.location).to_track_quat("-Z", "Y").to_euler()
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "escenas_previa.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    out = []
    for label, sub, ob, top in marks:
        p = ob.matrix_world.translation.copy()
        p.z = top
        uv = world_to_camera_view(sc, co, p)
        out.append((label, sub, uv.x, 1 - uv.y))
    return tmp, out


def far_view(samples, threads, testa):
    """SM_Lena_E3 next to a hut-sized block, from the camera of the manager (60 m, -25 degrees, 50 degrees wide) at
    1280 x 720: with the end grain pale (testa) or as before (the end grain in the colour of the wood)."""
    import bpy
    from mathutils import Vector
    sc = cj.reset_scene()
    saved = cj.SLOTS["testa"]
    if not testa:
        cj.SLOTS["testa"] = (saved[0], cj.SLOTS["madera"][1], saved[2])
    mats = cj.materials()
    cj.SLOTS["testa"] = saved
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.3
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.36, 0.38, 0.41, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.7
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.0
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(55), 0, math.radians(-30))
    gm = bpy.data.meshes.new("ground")
    gm.from_pydata([(-80, -80, 0), (80, -80, 0), (80, 80, 0), (-80, 80, 0)], [], [(0, 1, 2, 3)])
    gmat = bpy.data.materials.new("ground")
    gmat.use_nodes = True
    gmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.075, 0.075, 0.04, 1)
    gm.materials.append(gmat)
    sc.collection.objects.link(bpy.data.objects.new("ground", gm))
    for lod in (2,):              # what the game draws there: 1.8 m at 60 m is a screen size of 0.03 (< 0.12)
        mesh = mj.woodpile(lod, np.random.default_rng(cj.seed_of("SM_Lena_E3")), 1.8, 0.75, 1, True)
        ob = cj.to_blender("lena", mesh, mats)
        ob.rotation_euler[2] = math.radians(-20)
    cam = bpy.data.cameras.new("cam")
    cam.angle = math.radians(50)
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    target = Vector((0.0, 1.5, 0.4))
    d = Vector((0.35, -1.0, 0.0)).normalized()
    co.location = target - d * 60 * math.cos(math.radians(25)) + Vector((0, 0, 60 * math.sin(math.radians(25))))
    co.rotation_euler = (target - co.location).to_track_quat("-Z", "Y").to_euler()
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "escenas_lejos_%d.png" % testa)
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    from bpy_extras.object_utils import world_to_camera_view
    uv = world_to_camera_view(sc, co, Vector((0.0, 0.0, 0.4)))
    return tmp, (uv.x, 1 - uv.y)


IRIA = [
    "Haz de leña: ramas y troncos finos de varios gruesos, roble con algo de abedul; vencejo de dos vueltas. Hecho.",
    "Lo prestado: cesto tapado, paño de lino o lana cruda; lo lleva la casa que pide. Vale.",
    "La partida del robo: la mayoría con lanza, alguno con palo y una o dos jabalinas (para el portátil).",
    "La asamblea: de pie, en corro; quien habla da un paso dentro; una o dos mujeres entre los cabezas, sin destacar.",
    "El frío: dentro, en el banco o en el suelo frente al hogar; fuera, en cuclillas. Hogar: placa de barro con lajas. Hecho.",
]


def sheet(src, marks, far_old, far_new):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()

    img = Image.open(src).convert("RGB")
    W, H = img.size
    top, side = 150, 0
    far_h = 470
    out = Image.new("RGB", (W, top + H + far_h + 380), (22, 20, 18))
    out.paste(img, (0, top))
    d = ImageDraw.Draw(out)
    d.text((40, 24), "Lo que se ve en la escena cuando pasa (0100, 69 a) · las piezas de arte de la semana 1",
           font=font("Caladea-Bold", 50), fill=(236, 228, 214))
    d.text((40, 90), "Mallas propias por guion (3 LOD) y gestos como números (gestos_crear.py). Las figuras son de bloqueo: "
                     "la pose resuelta en el cuerpo de prueba, no el maniquí de Unreal ni la ropa.",
           font=font("Caladea-Italic", 28), fill=(196, 186, 168))
    lab, small = font("Inter-Bold", 24), font("Inter-Regular", 22)
    legend = []
    for text, sub, x, y in marks:
        if not sub:              # a second figure of the same gesture: no tag of its own
            continue
        legend.append((text, sub))
        n = str(len(legend))
        px, py = x * W, top + y * H - 26
        d.ellipse((px - 18, py - 18, px + 18, py + 18), fill=(255, 190, 120), outline=(22, 20, 18), width=3)
        d.text((px - d.textlength(n, font=lab) / 2, py - 15), n, font=lab, fill=(22, 20, 18))
    out = out.crop((0, 0, W, top + H + far_h + 380 + 46 * ((len(legend) + 1) // 2)))
    shifted = Image.new("RGB", out.size, (22, 20, 18))
    shifted.paste(out.crop((0, 0, W, top + H)), (0, 0))
    d = ImageDraw.Draw(shifted)
    for i, (text, sub) in enumerate(legend):
        lx, ly = 40 + (i % 2) * (W // 2), top + H + 16 + (i // 2) * 46
        d.ellipse((lx, ly, lx + 32, ly + 32), fill=(255, 190, 120))
        n = str(i + 1)
        d.text((lx + 16 - d.textlength(n, font=lab) / 2, ly + 2), n, font=lab, fill=(22, 20, 18))
        d.text((lx + 46, ly + 2), text, font=lab, fill=(232, 222, 204))
        d.text((lx + 56 + d.textlength(text, font=lab), ly + 4), "· " + sub, font=small, fill=(196, 186, 168))
    out = shifted
    H += 16 + 46 * ((len(legend) + 1) // 2)
    y0 = top + H + 20
    d.text((40, y0), "La leñera desde la cámara del gestor (60 m, −25°, 50° de campo, 1280 × 720; recorte a ×5, sin suavizar)",
           font=font("Inter-SemiBold", 26), fill=(232, 222, 204))
    for k, (path, title) in enumerate(((far_old, "Antes: la testa del color de la madera"),
                                       (far_new, "Ahora: testa clara (slot testa)"))):
        im = Image.open(path[0]).convert("RGB")
        w, h = im.size
        cxp, cyp = int(path[1][0] * w), int(path[1][1] * h)
        crop = im.crop((cxp - 78, cyp - 42, cxp + 78, cyp + 42)).resize((780, 420), Image.NEAREST)
        x = 40 + k * 820
        out.paste(crop, (x, y0 + 44))
        d.rectangle((x, y0 + 44 + 420 - 34, x + 780, y0 + 44 + 420), fill=(22, 20, 18))
        d.text((x + 12, y0 + 44 + 420 - 30), title, font=font("Inter-SemiBold", 21), fill=(232, 222, 204))
    nx = 40 + 2 * 820
    notes_far = ["SM_Lena_E3 (30 cargas), en el LOD2", "(el que toca a 60 m: tamaño en", "pantalla 0,03), 1,8 m de largo.",
                 "", "Sin testa clara es una mancha", "del color de la tierra; con ella,", "la cara de los tarugos se lee",
                 "como leña apilada.", "", "La testa es madera recién cortada;", "con los años agrisa (pendiente:",
                 "un parámetro de edad en el PC)."]
    for i, line in enumerate(notes_far):
        d.text((nx, y0 + 50 + i * 34), line, font=font("Inter-Regular", 22), fill=(200, 190, 172))
    y = y0 + far_h + 20
    d.text((40, y), "[IRIA 28-12]", font=font("Inter-Bold", 26), fill=(255, 190, 120))
    for i, q in enumerate(IRIA):
        d.text((170, y + i * 36), q, font=font("Inter-Regular", 22), fill=(220, 210, 192))
    y += len(IRIA) * 36 + 20
    for line in ("RECONSTRUCCIÓN: todo lo de esta lámina (el haz y sus ataduras, el cesto lleno y el paño, los gestos); la leña "
                 "de la leñera es roble hendido con hacha, sin sierra; el haz, ramas del monte. Lo que lleva cada uno a la espalda va como SM_Cesto_Espalda.",
                 "Los gestos no tienen aún actividad que los pida: los elige la capa de Antía (asamblea P1830, frío P1833, "
                 "lo prestado P1832, la partida del robo). Material propio, sin compras; licencias en docs/licencias.md."):
        d.text((40, y), line, font=font("Inter-Regular", 21), fill=(180, 170, 152))
        y += 32
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    out.save(SHEET, optimize=True)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--prueba", action="store_true", help="the sheet at 800 x 450 and 8 samples")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if args.comprobar:
        return 0 if cj.comprobar() else 1
    built = write_pieces()
    ok = cj.comprobar()
    if args.lamina:
        res = (800, 300) if args.prueba else (2400, 900)
        samples = 8 if args.prueba else args.samples
        src, marks = preview(built, samples, args.threads, res)
        far_old = far_view(samples, args.threads, False)
        far_new = far_view(samples, args.threads, True)
        sheet(src, marks, far_old, far_new)
        print("lámina:", SHEET)
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
