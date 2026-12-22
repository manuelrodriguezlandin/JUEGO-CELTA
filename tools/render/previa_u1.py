"""Cloud preview of U1 (docs/diseno/demo-unreal.md 3): Castrolandín on a spring morning seen from the management
camera (about 60 m from its target, pitched -25 degrees), built only from what goes to Unreal: the year-1 relief of
the level (tools/unreal/relieve_castrolandin.Relief("ano1"), 4 m triangles), the soil layers and plant instances of
the terrain bake (game/Fuentes/Terreno), the huts on their reconstructed sites in several stages of work
(cabanas_juego.py), the shrubs of the monte (matas_juego.py), the livestock (animales_juego.py), the fields with their
crops in three states (campos_juego.py) and the heaps by steps (montones_juego.py).

It is Blender (Cycles) in the cloud, not Unreal: no library materials (every slot has its flat preview colour), no
Lumen, no people, and the trees and minor shrubs are the procedural ones of the renders (tools/render/assets.py),
standing in for the library ones. The light haze is added afterwards from the depth of each pixel.

  python tools/render/previa_u1.py --out docs/capturas/render/previa-u1.jpg            # 2400 x 1350, ~8 min
  python tools/render/previa_u1.py --out /tmp/p.jpg --res 800x450 --samples 8          # test, ~1 min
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
sys.path.insert(0, os.path.join(HERE, "..", "unreal"))
import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402

import assets  # noqa: E402
import build  # noqa: E402
import cabanas_juego as cj  # noqa: E402
import campos_juego as cp  # noqa: E402
import matas_juego as mt  # noqa: E402
import montones_juego as mo  # noqa: E402
import relieve_castrolandin as rc  # noqa: E402

ROOT = cj.ROOT
BAKE = os.path.join(ROOT, "game", "Fuentes", "Terreno")
TARGET = (10.0, -48.0)           # local metres (x east, y north); the camera looks at it from the NNW, over the huts to the fields
BEARING, DIST, PITCH = 165.0, 60.0, 25.0
SUN_AZ, SUN_EL = 100.0, 24.0     # a spring morning, about 9 h (preview only)
# Linear colours of the soil layers of the bake (capas_a: barro, roca, tierra_pisada, tierra_de_labor;
# capas_b: hojarasca, brezal, hierba), spring; tierra_de_labor shows as grass where no parcel is drawn
LAYER_COL = {"barro": (0.075, 0.055, 0.04), "roca": (0.16, 0.15, 0.13), "tierra_pisada": (0.105, 0.082, 0.058),
             "tierra_de_labor": (0.055, 0.08, 0.03), "hojarasca": (0.07, 0.052, 0.032), "brezal": (0.05, 0.045, 0.03),
             "hierba": (0.04, 0.08, 0.02)}
# solar -> (hut pieces, what it shows); the core gives each hut its tasks done (construccion.json)
HUTS = {
    "solar_17": ("D5", ("Postes", "Entramado", "Barro", "Cubierta", "Puerta", "Hogar")),
    "solar_25": ("D4", ("Postes", "Entramado", "Barro", "Cubierta", "Puerta", "Hogar")),
    "solar_13": ("D4", ("Postes", "Entramado", "Barro", "Cubierta", "Puerta")),
    "solar_21": ("D5", ("Postes", "Entramado", "Cubierta")),
    "solar_27": ("D4", ("Postes", "Entramado")),
    "solar_23": ("D5", ("Postes",)),
}
SHELTERS = {"solar_09": ("SM_Abrigo_Armazon", "SM_Abrigo_Cubierta")}
HEAPS = [("SM_Lena_E3", "solar_17", (0.5, 4.2), 15.0), ("SM_Piedra_E2", "solar_23", (-4.0, 1.5), 0.0),
         ("SM_Tierra_E2", "solar_27", (-3.6, 2.6), 0.0), ("SM_Brezo_E3", "solar_21", (-4.8, 1.0), 0.0),
         ("SM_Pila_Troncos", "solar_23", (2.0, 4.0), 70.0), ("SM_Lena_E2", "solar_25", (3.8, 2.2), -20.0)]
# parcel -> (state piece, Madurez and Cubierta come from campos_juego); spring: the winter spelt grown, the barley
# of March sprouting, beans in flower, the ground for the millets dug and sown
FIELDS = {"ladera_del_sol_c1_p1": ("SM_Espelta_Crecido", "cultivo_espelta", "Crecido"),   # Madurez of May: MAY
          "ladera_del_sol_c1_p2": ("SM_Cebada_Brote", "cultivo_cebada", "Brote"),
          "ladera_del_sol_c1_p3": ("SM_Campo_Cavada", None, "Cavada"),
          "ladera_del_sol_c2_p1": ("SM_Haba_Crecido", "cultivo_haba", "Crecido"),
          "ladera_del_sol_c2_p2": ("SM_Campo_Sembrada", None, "Sembrada")}
HERD = [("SK_Vaca", "Vaca", 0, (-24.0, -72.0), 40), ("SK_Vaca", "Vaca", 1, (-19.0, -79.0), 200),
        ("SK_Vaca", "Vaca", 0, (-13.0, -70.0), 120), ("SK_Vaca", "Vaca", 1, (-29.0, -83.0), 300)] + \
       [("SK_Oveja", "Oveja", k % 5, (40.0 + 3.0 * math.cos(k * 2.1), -62.0 - 2.5 * k + 1.5 * math.sin(k)), 60 * k)
        for k in range(7)] + [("SK_Cabra", "Cabra", 1, (48.0, -72.0), 250)]


MAY = {"Crecido": 0.08}           # early May: the spelt still all green (the core gives it from the days)


class Ground:
    def __init__(self):
        self.r = rc.Relief(variant="ano1")

    def z(self, x, y):
        return self.r.height_at_cm(x * 100.0, -y * 100.0) / 100.0


def terrain(ground):
    """The whole relief mesh of the level, vertex colours from the soil layers of the bake."""
    from PIL import Image
    r = ground.r
    n = r.n
    xs = np.array([(i * r.sample - r.croa[0]) * r.pixel_cm / 100 for i in range(n)])
    ys = np.array([-(j * r.sample - r.croa[1]) * r.pixel_cm / 100 for j in range(n)])
    Z = np.array([[r.pixel_height_cm(i * r.sample, j * r.sample) / 100 for i in range(n)] for j in range(n)])
    X, Y = np.meshgrid(xs, ys)
    meta = json.load(open(os.path.join(BAKE, "terreno.json"), encoding="utf-8"))
    g = meta["rejilla"]
    A = np.asarray(Image.open(os.path.join(BAKE, "capas_a.png"))).astype(float) / 255
    B = np.asarray(Image.open(os.path.join(BAKE, "capas_b.png"))).astype(float) / 255
    size = g["celdas"] * g["paso_m"]
    ii = np.clip(((X - g["x0_m"]) / size * A.shape[1]).astype(int), 0, A.shape[1] - 1)
    jj = np.clip(((g["y_norte_m"] - Y) / size * A.shape[0]).astype(int), 0, A.shape[0] - 1)
    W = np.concatenate([A[jj, ii], B[jj, ii][..., :3]], axis=-1)
    names = ["barro", "roca", "tierra_pisada", "tierra_de_labor", "hojarasca", "brezal", "hierba"]
    C = np.array([LAYER_COL[k] for k in names])
    tot = W.sum(-1, keepdims=True)
    col = np.where(tot > 0.01, (W @ C) / np.maximum(tot, 1e-6), np.array(LAYER_COL["hierba"]))
    rng = np.random.default_rng(5)
    col = col * (0.85 + 0.3 * rng.uniform(size=col.shape[:2]))[..., None]
    HEIGHTS["grid"] = (xs, ys, Z) if ys[1] > ys[0] else (xs, ys[::-1], Z[::-1])
    green = W[..., 6] > 0.5          # hierba (the fields keep their parcels)
    HEIGHTS["green"] = (xs, ys, green) if ys[1] > ys[0] else (xs, ys[::-1], green[::-1])
    verts = np.stack([X, Y, Z], -1).reshape(-1, 3)
    faces = []
    for j in range(n - 1):
        for i in range(n - 1):
            a, b, c, d = j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i
            # the level's diagonal: (i+1, j) - (i, j+1)
            faces += [(a, d, b), (b, d, c)]
    mat = build.mat_vertex_color("suelo", 0.95)
    nt = mat.node_tree
    # colour variation at two scales (patches of a few metres and of tens of metres), as a library ground would have
    tc = nt.nodes.new("ShaderNodeTexCoord")
    var = nt.nodes.new("ShaderNodeTexNoise")
    var.inputs["Scale"].default_value = 0.08
    var.inputs["Detail"].default_value = 6.0
    nt.links.new(tc.outputs["Object"], var.inputs["Vector"])
    ramp = nt.nodes.new("ShaderNodeMapRange")
    ramp.inputs["To Min"].default_value = 0.75
    ramp.inputs["To Max"].default_value = 1.25
    nt.links.new(var.outputs["Fac"], ramp.inputs["Value"])
    vc = [n for n in nt.nodes if n.bl_idname == "ShaderNodeVertexColor"][0]
    mul = nt.nodes.new("ShaderNodeMix")
    mul.data_type = "RGBA"
    mul.blend_type = "MULTIPLY"
    mul.inputs["Factor"].default_value = 1.0
    nt.links.new(vc.outputs["Color"], mul.inputs[6])
    nt.links.new(ramp.outputs["Result"], mul.inputs[7])
    nt.links.new(mul.outputs[2], nt.nodes["Principled BSDF"].inputs["Base Color"])
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 0.6
    noise.inputs["Detail"].default_value = 8.0
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    nt.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], nt.nodes["Principled BSDF"].inputs["Normal"])
    ob = build.new_mesh_object("terreno", verts, faces, None, [mat], None, col.reshape(-1, 3))
    return ob


def in_view(x, y, cam, half_deg=40.0, far=900.0):
    dx, dy = x - cam[0], y - cam[1]
    d = math.hypot(dx, dy)
    if d > far or d < 1.0:
        return False
    b = math.degrees(math.atan2(dx, dy)) % 360
    return abs((b - BEARING + 180) % 360 - 180) < half_deg


def vegetation(cam):
    """Plant instances of the bake in the view: shrubs of the monte with the game meshes (LOD1), trees and the other
    shrubs with the procedural ones of the renders."""
    meta = json.load(open(os.path.join(BAKE, "terreno.json"), encoding="utf-8"))["plantas"]["especies"]
    mats = {"bark": build.mat_simple("bark", (0.20, 0.18, 0.15), 0.9), "leaf": build.mat_vertex_color("leaf", 0.6)}
    game = {p["name"]: ms for p, ms in mt.build_all()}
    cmats = cj.materials()
    colls = {}

    def game_coll(name):
        if name not in colls:
            c = bpy.data.collections.new("c_" + name)
            ob = cj.to_blender(name + "_v", game[name][1], cmats)
            bpy.context.scene.collection.objects.unlink(ob)
            c.objects.link(ob)
            colls[name] = (c, max(v[2] for v in game[name][1].v))
        return colls[name]

    def proc_coll(key, builders):
        if key not in colls:
            c = build.variant_collection("v_" + key, builders, [mats["bark"], mats["leaf"]])
            hs = [max(o.data.vertices[i].co.z for i in range(len(o.data.vertices))) for o in c.objects]
            colls[key] = (c, float(np.mean(hs)))
        return colls[key]
    count = 0
    for sp, e in meta.items():
        inst = np.array(e.get("instancias", []), float).reshape(-1, 5)
        if not len(inst):
            continue
        x, y, z = inst[:, 0] / 100, -inst[:, 1] / 100, inst[:, 2] / 100
        keep = np.array([in_view(a, b, cam, far=(450 if e["forma"] in ("mata", "helecho") else 900)) for a, b in zip(x, y)])
        if not keep.any():
            continue
        h, yaw = inst[keep, 3] / 100, -np.radians(inst[keep, 4])
        pos = np.stack([x[keep], y[keep], z[keep] - 0.1], 1)
        if sp in ("tojo", "xesta", "brezo", "queiroga"):
            nm = {"tojo": "SM_Tojo_Alta", "xesta": "SM_Xesta_Alta", "brezo": "SM_Brezo_Alta", "queiroga": "SM_Brezo_Pastada"}[sp]
            c, top = game_coll(nm)
        elif e["forma"] == "arbol":
            kind = {"roble": "oak", "aliso": "alder", "fresno": "ash", "abedul": "birch"}.get(sp, "oak")
            c, top = proc_coll(kind, [(lambda s=s, k=kind: assets.tree(s, k, spring=(k == "oak"))) for s in (1, 2, 3)])
        elif e["forma"] == "tocon":
            continue
        elif e["forma"] == "helecho":
            c, top = proc_coll("bracken", [(lambda s=s: assets.shrub(s, "bracken")) for s in (15, 16)])
        elif e["forma"] == "mata":
            c, top = proc_coll("gorse", [(lambda s=s: assets.shrub(s, "gorse")) for s in (11, 12)])
        else:
            c, top = proc_coll("hazel", [(lambda s=s: assets.hazel(s)) for s in (5, 6)])
        k = (h / max(top, 0.1))
        n = len(pos)
        build.point_cloud("pc_" + sp, pos, np.stack([np.zeros(n), np.zeros(n), yaw], 1), np.stack([k, k, k], 1),
                          np.arange(n) % len(c.objects), c)
        count += n
    return count


def place(ob, x, y, z, yaw_deg=0.0):
    ob.location = (x, y, z)
    ob.rotation_euler[2] = math.radians(yaw_deg)


def huts(ground, solares):
    built = {p["name"]: ms for p, ms in cj.build_all()}
    heaps = {p["name"]: ms for p, ms in mo.build_all()}
    mats = cj.materials()
    for k, (sol, (D, layers)) in enumerate(HUTS.items()):
        s = solares[sol]
        for layer in layers:
            name = "SM_Vivienda_%s_%s" % (D, layer)
            # one variant per hut, as the game picks it by the work id (cabanas_juego.VARIANTS)
            var = "%s_V%d" % (name, k % 3) if k % 3 else name
            name = var if var in built else name
            ob = cj.to_blender(name + sol, built[name][0], mats, *([cj.sharp_of(name)] if hasattr(cj, "sharp_of") else []))
            place(ob, s[0], s[1], s[2], -s[3])
    for sol, names in SHELTERS.items():
        s = solares[sol]
        for name in names:
            place(cj.to_blender(name + sol, built[name][0], mats), s[0], s[1], s[2], -s[3] + 180)
    for name, sol, (dx, dy), yaw in HEAPS:
        s = solares[sol]
        x, y = s[0] + dx, s[1] + dy
        m = (heaps.get(name) or built.get(name))[0]
        place(cj.to_blender(name + sol, m, mats), x, y, ground.z(x, y) - 0.03, yaw)


def herd(ground):
    import animales_juego as aj
    import animales_lamina as al
    holder = {}
    for name, skel, coat, (x, y), yaw in HERD:
        rig = aj.rig_of(skel)
        names = aj.anim_names(skel)
        frames, _l, _s = aj.anim_frames(skel, rig, names[aj.ANIMS.index("PASTAR")])
        P = frames[int(len(frames) * ((x * 7 + y) % 1.0)) % len(frames)] if (x + y) % 3 > 0.8 else None
        kw = [k for n, s, k, _sc, _w in aj.MESHES if n == name][0]
        arm, _ob = al.animal(name + str(len(holder)), skel, kw, coat, rig, holder, (0.0, 0.0), P=P or {})
        arm.scale = (0.01, 0.01, 0.01)
        arm.location = (x, y, ground.z(x, y))
        arm.rotation_euler = (0, 0, math.radians(yaw))
        holder[len(holder)] = 1


def fields(ground, cam):
    man = json.load(open(os.path.join(cp.OUT_DIR, "manifiesto.json"), encoding="utf-8"))
    tiles = {p["name"]: ms for p, ms in cp.build_all()}
    parcels = {q["pieza"][len("SM_Parcela_"):]: q for q in man["parcelas"]}
    meshes = {}
    sites = [s for s in cp.load_sites() if s["id"] == "ladera_del_sol"]
    # rebuild the parcel meshes (the same function that wrote the FBX)
    full, _l = cp.build_parcels(ground)
    for pc in full:
        meshes[pc["id"]] = pc
    del sites
    colls = {}
    for pid, (piece, crop, state) in FIELDS.items():
        q, pc = parcels[pid], meshes[pid]
        cx, cy, cz = pc["centro"]
        mad = MAY.get(state, cp.MADUREZ[state])
        ob = cp.preview_object("parcela_" + pid, pc["meshes"][0], mad, crop=crop,
                               cover=cp.CUBIERTA[state] if crop else 0.0)
        ob.location = (cx, cy, cz)
        poly = np.array([(a / 100, -b / 100) for a, b in q["contorno_cm"]])
        x0, y0 = np.floor(poly.min(0) / 2) * 2
        x1, y1 = np.ceil(poly.max(0) / 2) * 2
        gx, gy = np.meshgrid(np.arange(x0 + 1, x1, 2.0), np.arange(y0 + 1, y1, 2.0))
        inside = cp.rasterise(poly, gx[0], gy[:, 0])
        pts = np.stack([gx[inside], gy[inside]], 1)
        rng = np.random.default_rng(len(pid))
        for lod in (0, 1, 2):
            d = np.hypot(pts[:, 0] - cam[0], pts[:, 1] - cam[1])
            # the screen sizes of the tiles (campos_juego.LOD_SCREEN): LOD1 from about 70 m, LOD2 from 140 m
            sel = pts[(d < 70) if lod == 0 else ((d >= 70) & (d < 140)) if lod == 1 else (d >= 140)]
            if not len(sel):
                continue
            key = (piece, lod)
            if key not in colls:
                c = bpy.data.collections.new("t_%s_%d" % key)
                o = cp.preview_object("t_%s_%d" % key, tiles[piece][lod], mad)
                bpy.context.scene.collection.objects.unlink(o)
                c.objects.link(o)
                colls[key] = c
            n = len(sel)
            z = np.array([ground.z(a, b) for a, b in sel])
            rot = np.stack([np.zeros(n), np.zeros(n), np.radians(90 * rng.integers(0, 4, n))], 1)
            build.point_cloud("f_%s_%d" % (pid, lod), np.column_stack([sel, z]), rot, np.ones((n, 3)), np.zeros(n, int),
                              colls[key])
    # boundaries of the ladera (all its house fields are shown)
    lind = {p["name"]: ms for p, ms in cp.build_all() if p["name"].startswith("SM_Linde")}
    for nm in lind:
        c = bpy.data.collections.new("l_" + nm)
        o = cp.preview_object("l_" + nm, lind[nm][1], 0.0)
        bpy.context.scene.collection.objects.unlink(o)
        c.objects.link(o)
        rows = [t for t in man["lindes"] if t["pieza"] == nm and t["sitio"] == "ladera_del_sol"]
        if not rows:
            continue
        pos = np.array([(t["x_cm"] / 100, -t["y_cm"] / 100, t["z_cm"] / 100 - 0.05) for t in rows])
        rot = np.array([(0, 0, -math.radians(t["yaw"])) for t in rows])
        build.point_cloud("pl_" + nm, pos, rot, np.ones((len(rows), 3)), np.zeros(len(rows), int), c)


def proc_materials():
    """Preview stand-ins for the library materials of the huts: heather thatch in strands down the slope, daub
    with lumps and the mud splashed up (Canales G), occlusion and soot (Canales R)."""
    def uvn(nt, scale):
        uv = nt.nodes.new("ShaderNodeUVMap")
        uv.uv_map = "UV_Metros"
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = scale
        nt.links.new(uv.outputs["UV"], mp.inputs["Vector"])
        return mp

    def noise(nt, vec, scale, detail=6.0, rough=0.6):
        n = nt.nodes.new("ShaderNodeTexNoise")
        n.inputs["Scale"].default_value = scale
        n.inputs["Detail"].default_value = detail
        n.inputs["Roughness"].default_value = rough
        nt.links.new(vec.outputs[0], n.inputs["Vector"])
        return n

    def ramp(nt, fac, a, b, pos=(0.35, 0.65)):
        r = nt.nodes.new("ShaderNodeValToRGB")
        r.color_ramp.elements[0].position, r.color_ramp.elements[1].position = pos
        r.color_ramp.elements[0].color = (*a, 1)
        r.color_ramp.elements[1].color = (*b, 1)
        nt.links.new(fac, r.inputs["Fac"])
        return r

    def shade(nt, col, bsdf):
        at = nt.nodes.new("ShaderNodeAttribute")
        at.attribute_name = "Canales"
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(at.outputs["Color"], sep.inputs["Color"])
        k = nt.nodes.new("ShaderNodeMath")
        k.operation = "MULTIPLY_ADD"
        k.inputs[1].default_value = -0.6
        k.inputs[2].default_value = 1.0
        nt.links.new(sep.outputs[0], k.inputs[0])
        m = nt.nodes.new("ShaderNodeMix")
        m.data_type = "RGBA"
        m.blend_type = "MULTIPLY"
        m.inputs["Factor"].default_value = 1.0
        nt.links.new(col, m.inputs[6])
        nt.links.new(k.outputs[0], m.inputs[7])
        mud = nt.nodes.new("ShaderNodeMix")
        mud.data_type = "RGBA"
        mud.inputs[7].default_value = (0.035, 0.027, 0.02, 1)
        nt.links.new(sep.outputs[1], mud.inputs["Factor"])
        nt.links.new(m.outputs[2], mud.inputs[6])
        nt.links.new(mud.outputs[2], bsdf.inputs["Base Color"])

    for mat in bpy.data.materials:
        kind = mat.name.split(".")[0]
        if kind not in ("cubierta", "barro", "madera", "varas"):
            continue
        nt = mat.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        for n in list(nt.nodes):
            if n not in (bsdf, nt.nodes.get("Material Output")):
                nt.nodes.remove(n)
        if kind == "cubierta":       # heather: fine dark strands down the cone, greyer and purplish clumps
            strands = noise(nt, uvn(nt, (40.0, 2.5, 1.0)), 1.0, 8.0, 0.7)
            clumps = noise(nt, uvn(nt, (1.0, 1.0, 1.0)), 1.6, 4.0)
            c1 = ramp(nt, strands.outputs["Fac"], (0.03, 0.024, 0.018), (0.10, 0.082, 0.058), (0.3, 0.7))
            c2 = ramp(nt, clumps.outputs["Fac"], (0.08, 0.05, 0.055), (0.11, 0.10, 0.085), (0.4, 0.7))
            mix = nt.nodes.new("ShaderNodeMix")
            mix.data_type = "RGBA"
            mix.blend_type = "OVERLAY"
            mix.inputs["Factor"].default_value = 0.55
            nt.links.new(c1.outputs["Color"], mix.inputs[6])
            nt.links.new(c2.outputs["Color"], mix.inputs[7])
            shade(nt, mix.outputs[2], bsdf)
            bump = nt.nodes.new("ShaderNodeBump")
            bump.inputs["Strength"].default_value = 0.9
            bump.inputs["Distance"].default_value = 0.06
            nt.links.new(strands.outputs["Fac"], bump.inputs["Height"])
            nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
            bsdf.inputs["Roughness"].default_value = 0.95
        elif kind == "barro":         # daub of xabre clay: lumps, hand marks, lighter where dry
            n1 = noise(nt, uvn(nt, (1.0, 1.0, 1.0)), 6.0, 10.0, 0.65)
            n2 = noise(nt, uvn(nt, (1.0, 1.0, 1.0)), 0.9, 3.0)
            c = ramp(nt, n2.outputs["Fac"], (0.13, 0.09, 0.06), (0.24, 0.17, 0.11), (0.3, 0.75))
            shade(nt, c.outputs["Color"], bsdf)
            bump = nt.nodes.new("ShaderNodeBump")
            bump.inputs["Strength"].default_value = 0.6
            bump.inputs["Distance"].default_value = 0.03
            nt.links.new(n1.outputs["Fac"], bump.inputs["Height"])
            nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
            bsdf.inputs["Roughness"].default_value = 0.95
        else:                        # oak and hazel: grain along the piece
            n1 = noise(nt, uvn(nt, (30.0, 2.0, 1.0)), 3.0, 6.0)
            base = (0.24, 0.17, 0.10) if kind == "madera" else (0.17, 0.11, 0.06)
            c = ramp(nt, n1.outputs["Fac"], tuple(v * 0.6 for v in base), base)
            shade(nt, c.outputs["Color"], bsdf)


def grass(cam):
    """Tufts of grass on the green cells near the camera (the library grass of the level will do this)."""
    xs, ys, green = HEIGHTS["green"]
    gx, gy, Z = HEIGHTS["grid"]
    rng = np.random.default_rng(77)
    n = 150000
    p = np.column_stack([rng.uniform(cam[0] - 90, cam[0] + 90, n), rng.uniform(cam[1] - 130, cam[1] + 15, n)])
    i = np.clip(np.round((p[:, 0] - xs[0]) / (xs[1] - xs[0])).astype(int), 0, len(xs) - 1)
    j = np.clip(np.round((p[:, 1] - ys[0]) / (ys[1] - ys[0])).astype(int), 0, len(ys) - 1)
    keep = green[j, i] & np.array([in_view(a, b, cam, 42, 140) for a, b in p])
    p = p[keep]
    fi = (p[:, 0] - gx[0]) / (gx[1] - gx[0])
    fj = (p[:, 1] - gy[0]) / (gy[1] - gy[0])
    i0, j0 = fi.astype(int), fj.astype(int)
    a, b = fi - i0, fj - j0
    z = (Z[j0, i0] * (1 - a) * (1 - b) + Z[j0, i0 + 1] * a * (1 - b) + Z[j0 + 1, i0] * (1 - a) * b + Z[j0 + 1, i0 + 1] * a * b)
    m = len(p)
    coll = build.variant_collection("hierba", [(lambda s=s: assets.grass_clump(s)) for s in range(300, 306)],
                                    [build.mat_vertex_color("hierba_mata", 0.7)])
    k = rng.uniform(0.9, 2.0, m)
    build.point_cloud("pc_hierba", np.column_stack([p, z - 0.02]), np.column_stack([np.zeros(m), np.zeros(m),
                      rng.uniform(0, 6.28, m)]), np.column_stack([k, k, k * rng.uniform(0.8, 1.3, m)]),
                      rng.integers(0, 6, m), coll)
    return m


def sky_and_sun(sc, exposure):
    world = bpy.data.worlds.new("cielo")
    sc.world = world
    nt = world.node_tree
    sky = nt.nodes.new("ShaderNodeTexSky")
    try:
        sky.sky_type = "NISHITA"
    except Exception:  # noqa: BLE001
        pass
    sky.sun_elevation = math.radians(SUN_EL)
    sky.sun_rotation = math.radians(SUN_AZ)       # measured: 0 = towards +Y, 90 = towards +X
    try:
        sky.air_density = 1.4
        sky.dust_density = 2.5
    except Exception:  # noqa: BLE001
        pass
    bg = nt.nodes["Background"]
    nt.links.new(sky.outputs["Color"], bg.inputs["Color"])
    bg.inputs["Strength"].default_value = 0.35
    sun = bpy.data.lights.new("sol", "SUN")
    sun.energy = 4.2
    sun.angle = math.radians(1.0)
    sun.color = (1.0, 0.93, 0.82)
    so = bpy.data.objects.new("sol", sun)
    sc.collection.objects.link(so)
    az, el = math.radians(SUN_AZ), math.radians(SUN_EL)
    d = Vector((math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), math.sin(el)))
    so.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = exposure


HEIGHTS = {}


def haze(path, sc, cam_ob, res, out):
    """Light morning haze by the distance to the ground: each ray of one pixel in four marched over the relief grid
    (numpy, the trees left out), then upsampled."""
    from PIL import Image
    img = np.asarray(Image.open(path).convert("RGB")).astype(float) / 255
    H, W = img.shape[:2]
    step = 4
    xs, ys, Z = HEIGHTS["grid"]
    cam = cam_ob.data
    tr, br, bl, tl = [np.array(cam_ob.matrix_world @ v) for v in cam.view_frame(scene=sc)]
    o = np.array(cam_ob.matrix_world.translation)
    v = np.linspace(0, 1, H // step + 1)[:, None, None]
    u = np.linspace(0, 1, W // step + 1)[None, :, None]
    left, right = tl + (bl - tl) * v, tr + (br - tr) * v
    d = left + (right - left) * u - o
    d /= np.linalg.norm(d, axis=-1, keepdims=True)
    D = np.full(d.shape[:2], 5000.0)
    alive = np.ones(d.shape[:2], bool)
    dx, dy = xs[1] - xs[0], ys[1] - ys[0]
    for t in np.arange(2.0, 2500.0, 3.0):
        p = o + d * t
        fi = np.clip((p[..., 0] - xs[0]) / dx, 0, len(xs) - 1.001)
        fj = np.clip((p[..., 1] - ys[0]) / dy, 0, len(ys) - 1.001)
        i, j = fi.astype(int), fj.astype(int)
        a, b = fi - i, fj - j
        g = (Z[j, i] * (1 - a) * (1 - b) + Z[j, i + 1] * a * (1 - b) + Z[j + 1, i] * (1 - a) * b + Z[j + 1, i + 1] * a * b)
        hit = alive & (p[..., 2] <= g)
        D[hit] = t
        alive &= ~hit
        if not alive.any():
            break
    Dimg = np.asarray(Image.fromarray(D.astype(np.float32)).resize((W, H), Image.BILINEAR))
    f = 1.0 - np.exp(-Dimg / 1400.0)
    f = np.clip(f * 0.6, 0, 0.35)[..., None]
    fog = np.array([0.80, 0.82, 0.83])
    outimg = img * (1 - f) + fog * f
    Image.fromarray((np.clip(outimg, 0, 1) * 255).astype(np.uint8)).save(out)
    del res


def caption(src, out, lines, title):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()
    img = Image.open(src).convert("RGB")
    W, H = img.size
    k = W / 2400
    pad = int(44 * k)
    body = font("Inter-Regular", int(24 * k))
    out_img = Image.new("RGB", (W, H + int(110 * k) + len(lines) * int(40 * k) + pad), (22, 20, 18))
    out_img.paste(img, (0, 0))
    d = ImageDraw.Draw(out_img)
    d.text((int(40 * k), H + int(24 * k)), title, font=font("Caladea-Bold", int(44 * k)), fill=(236, 228, 214))
    y = H + int(90 * k)
    for line in lines:
        d.text((int(40 * k), y), line, font=body, fill=(196, 186, 168))
        y += int(40 * k)
    out_img.save(out, quality=90)


LINES = [
    "VISTA PREVIA EN BLENDER (nube), NO ES UNREAL: las mismas piezas que van al juego (relieve del año 1, capas del suelo y plantas del horneado, cabañas,",
    "matas, ganado, campos, lindes y montones), con materiales de prueba. Faltan para el nivel final: materiales de biblioteca (Megascans o Poly Haven),",
    "Lumen y la niebla de Unreal, personas (maniquí de Epic en U1), humo y viento. Árboles, matas menores y hierba: los de los renders, en lugar de los de biblioteca.",
    "CONSENSO: el relieve (IGN MDT05, CC BY 4.0, sin lo moderno); escanda, cebada y haba como cultivos de la época; casas redondas; la alzada del ganado.",
    "RECONSTRUCCIÓN: casas de postes y barro en la fundación; solares y estados de obra (los da el núcleo); parcelas y lindes y qué se siembra en cada una;",
    "forma y color de las plantas; cubiertas de brezo y su remate atado; montones; dónde pasta el ganado y la luz (mañana de primavera, sol del este-sureste).",
]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--res", default="2400x1350")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--exposicion", type=float, default=-1.9)
    ap.add_argument("--lens", type=float, default=26.0)
    ap.add_argument("--sin-plantas", action="store_true")
    args = ap.parse_args(argv)
    res = tuple(int(v) for v in args.res.split("x"))
    sc = cj.reset_scene()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = args.threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.cycles.max_bounces = 4
    sc.cycles.transparent_max_bounces = 16
    sky_and_sun(sc, args.exposicion)
    ground = Ground()
    terrain(ground)
    meta = json.load(open(os.path.join(BAKE, "terreno.json"), encoding="utf-8"))
    solares = {s["solar"]: (s["punto"][0] / 100, -s["punto"][1] / 100, s["punto"][2] / 100, s["giro_deg"])
               for s in meta["solares"]}
    tz = ground.z(*TARGET)
    b = math.radians(BEARING)
    hd, vd = DIST * math.cos(math.radians(PITCH)), DIST * math.sin(math.radians(PITCH))
    cam_pos = (TARGET[0] - hd * math.sin(b), TARGET[1] - hd * math.cos(b), tz + vd)
    huts(ground, solares)
    proc_materials()
    fields(ground, cam_pos)
    herd(ground)
    n = 0 if args.sin_plantas else vegetation(cam_pos) + grass(cam_pos)
    print("plantas en vista:", n)
    cam = bpy.data.cameras.new("gestor")
    cam.lens = args.lens
    cam.clip_end = 5000
    co = bpy.data.objects.new("gestor", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = cam_pos
    co.rotation_euler = (Vector((TARGET[0], TARGET[1], tz)) - Vector(cam_pos)).to_track_quat("-Z", "Y").to_euler()
    raw = os.path.splitext(args.out)[0] + "_crudo.png"
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "previa_u1.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    haze(tmp, sc, co, res, raw)
    caption(raw, args.out, LINES, "Castrolandín, año 1, mañana de primavera · la cámara del gestor (unos 60 m, −25°)")
    os.remove(raw)
    print("previa:", args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
