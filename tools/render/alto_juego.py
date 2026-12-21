"""Alto do Castro for Unreal (U1, docs/diseno/demo-unreal.md 2.5 and 12.3): the silhouette of the mother castro,
0.84 km SSE of Castrolandin, as it is in the 300 BC (phase 2): its earth parapet, its ditches, its terraces and
9 old straw cones with their smoke. No stone.

Same contract as tools/render/cabanas_juego.py (it reuses its mesh builders, materials and FBX writer):
one FBX per piece and LOD in game/Fuentes/AltoDoCastro, 1 unit = 1 cm, Z up, a material slot per surface, UV0 in
metres, UV1 and the colour attribute "Canales" (R occlusion and soot, G mud, B variation), and manifiesto.json,
imported by tools/unreal/cabanas_importar.py with the huts (docs/tareas-pc.md 3.16).

* SM_Alto_Parapeto: the earth bank on the edge of the croa from the west to the south by the north and the east,
  fitted vertex by vertex to the year-1 relief the level uses (tools/unreal/relieve_castrolandin.Relief("ano1"):
  the same 4 m triangles), with a skirt into the ground. Pivot: the croa centre, on the ground.
* The ditches and the terraces are NOT meshes: a mesh cannot dig. They are cut into the year-1 relief by
  tools/unreal/relieve_ano1.py (tools/render/alto_castro.py carve); the manifest gives their lines for the ground
  material (dark, damp earth in the ditch floor).
* SM_Alto_Casa_D5a, _D5b and _D6: a round house of daub with an old, grey straw cone (slot paja_vieja), sooted
  near the top where the smoke comes through; the door to +X. Placed 9 times ("colocacion" of the manifest).
* "humos": one smoke point per house for Niagara (top of the cone, level frame, in cm), with its share and the
  radius of the band of thatch it seeps through. Data only: the emitter is Antia's.

Everything but the plan of the defences is reconstruction (alto_castro.py says which part is which).

  /tmp/blendenv/bin/python tools/unreal/relieve_ano1.py            # first: the relief with Alto's ditches and terraces
  /tmp/blendenv/bin/python tools/render/alto_juego.py              # FBX and manifest (about 30 s)
  /tmp/blendenv/bin/python tools/render/alto_juego.py --previa     # and the check sheets from Castrolandin (about 6 min)
  /tmp/blendenv/bin/python tools/render/alto_juego.py --comprobar  # re-read the FBX files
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
import alto_castro as ac  # noqa: E402
import cabanas_juego as cj  # noqa: E402
import relieve_castrolandin as rc  # noqa: E402

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "AltoDoCastro")
PREVIEW_DIR = os.path.join(ROOT, "docs", "capturas", "render")

ALTO_SLOTS = {
    "cesped": ("hierba corta y rala sobre la tierra del parapeto, verde pardo (pastada y pisada)", (0.085, 0.083, 0.04), 0.95),
    "paja_vieja": ("paja de cereal de la cubierta, vieja y gris, tiznada de hollín arriba", (0.12, 0.11, 0.092), 0.95),
}
cj.SLOTS.update(ALTO_SLOTS)

LOD_ALONG_M = (0.8, 1.6, 4.0)      # parapet: spacing along the bank per LOD
LOD_ACROSS = ((4, 2, 7), (2, 1, 4), (1, 1, 2))   # samples inner face, crest, outer face per LOD
SKIRT_M = 0.6                      # the bank and the walls go this far into the ground
LIFT_M = 0.06                      # the bank never quite touches the relief: no flicker at the toes
HOUSE_D = {"SM_Alto_Casa_D5a": 5.0, "SM_Alto_Casa_D5b": 5.0, "SM_Alto_Casa_D6": 6.0}


# ------------------------------------------------------------------------------------- the relief
class Ground:
    """The year-1 relief exactly as the level builds it (Relief("ano1"): 4 m triangles), in local metres."""

    def __init__(self):
        meta = json.load(open(rc.BASE + "_ano1.json", encoding="utf-8"))
        if not meta.get("parameters", {}).get("alto_do_castro"):
            raise SystemExit("castrolandin_1009_ano1 has no Alto do Castro: run tools/unreal/relieve_ano1.py first")
        self.relief = rc.Relief(variant="ano1")

    def z(self, x, y):
        return self.relief.height_at_cm(x * 100.0, -y * 100.0) / 100.0


# ------------------------------------------------------------------------------------- the parapet
def parapet(ground, lod):
    """The bank as a strip along the arc: rows across (inner skirt, inner face, crest, outer face, outer skirt);
    vertices in metres from the croa centre on the ground (the pivot)."""
    m = cj.Mesh()
    ox, oy = ac.ORIGIN
    z0 = ground.z(ox, oy)
    # positions along the arc every LOD_ALONG_M of the crest line
    us = [ac.AZ_START]
    while us[-1] < ac.AZ_END:
        u = us[-1]
        r = float(ac.croa_r(u % 360.0))
        us.append(min(ac.AZ_END, u + math.degrees(LOD_ALONG_M[lod] / r)))
    n_in, n_c, n_out = LOD_ACROSS[lod]
    rows, uv_along = [], []
    along = 0.0
    prev = None
    for k, u in enumerate(us):
        az = u % 360.0
        H, s_in, c0, c1, s_out = (float(v) for v in ac.parapet_at(u))
        # slow undulation of the crest: an old bank, slumped here and there (fixed by the bearing, no RNG)
        H *= 1.0 + 0.07 * math.sin(math.radians(u) * 7.0 + 0.4) + 0.04 * math.sin(math.radians(u) * 17.0 + 1.3)
        rb = float(ac.croa_r(az))
        ss = ([s_in - 0.9] + list(np.linspace(s_in, c0, n_in + 1)) + list(np.linspace(c0, c1, n_c + 1))[1:]
              + list(np.linspace(c1, s_out, n_out + 1))[1:] + [s_out + 0.9])
        a = math.radians(az)
        pts = [(ox + (rb + s) * math.sin(a), oy + (rb + s) * math.cos(a)) for s in ss]
        g = [ground.z(x, y) for x, y in pts]
        zc = g[1] + H
        zs = []
        for i, s in enumerate(ss):
            if i == 0 or i == len(ss) - 1:
                zs.append(g[i] - SKIRT_M)
                continue
            if s <= c0:
                t = (s - s_in) / max(c0 - s_in, 1e-6)
                z = g[i] + (zc - g[i]) * cj_smooth(t)
            elif s <= c1:
                t = (s - c0) / max(c1 - c0, 1e-6)
                z = zc + 0.12 * H * math.sin(math.pi * t)     # rounded, eroded crest
            else:
                t = (s - c1) / max(s_out - c1, 1e-6)
                z = zc + (g[i] - zc) * cj_smooth(t)
            zs.append(max(z, g[i]) + LIFT_M)
        if k == 0 or k == len(us) - 1:           # the ends dive into the ground
            zs = [min(z, gg - 0.3) for z, gg in zip(zs, g)]
        here = np.array([pts[len(pts) // 2][0], pts[len(pts) // 2][1]])
        if prev is not None:
            along += float(np.linalg.norm(here - prev))
        prev = here
        uv_along.append(along)
        rows.append([(x - ox, y - oy, z - z0, s, i, len(ss), H) for i, ((x, y), z, s) in enumerate(zip(pts, zs, ss))])
    total = along
    ids = []
    for k, row in enumerate(rows):
        r_ids = []
        for x, y, z, s, i, n, H in row:
            t_across = i / (n - 1)
            toe = 1.0 - min(1.0, abs(t_across - 0.5) * 2.0) ** 0.5     # 0 at the toes, 1 at the crest
            col = (0.35 * (1.0 - toe), 0.0, 0.5 + 0.25 * math.sin(uv_along[k] * 0.21) + 0.15 * math.sin(uv_along[k] * 0.77 + s))
            r_ids.append(m.vert((x, y, z), col))
        ids.append(r_ids)
    for k in range(len(rows) - 1):
        for i in range(len(rows[k]) - 1):
            q = [(k, i), (k, i + 1), (k + 1, i + 1), (k + 1, i)]
            # along the arc clockwise (seen from above) and across outward: this order faces up
            m.face([ids[a][b] for a, b in q], "cesped",
                   [(uv_along[a], rows[a][b][3]) for a, b in q],
                   [(uv_along[a] / total, b / (len(rows[a]) - 1)) for a, b in q])
    fix_winding_up(m)
    return m


def cj_smooth(t):
    t = min(max(t, 0.0), 1.0)
    return t * t * (3 - 2 * t)


def fix_winding_up(m):
    """A ground-like strip faces up: if most of its faces point down, turn all of them (the skirts, near
    vertical, keep the same winding as the rest)."""
    up = 0.0
    for f in m.f:
        a, b, c = (np.array(m.v[j]) for j in f[:3])
        up += np.cross(b - a, c - a)[2]
    if up < 0:
        for fi, f in enumerate(m.f):
            m.f[fi] = f[::-1]
            m.uv0[fi] = m.uv0[fi][::-1]
            m.uv1[fi] = m.uv1[fi][::-1]


# ------------------------------------------------------------------------------------- the houses
def merge(meshes):
    out = cj.Mesh()
    for mm in meshes:
        base = len(out.v)
        out.v += [list(v) for v in mm.v]
        out.col += [list(c) for c in mm.col]
        out.f += [[i + base for i in f] for f in mm.f]
        out.slot += list(mm.slot)
        out.uv0 += list(mm.uv0)
        out.uv1 += list(mm.uv1)
    return out


def house(D, lod, rng):
    """Old round house: the daubed wall with its skirt, the door and an old straw cone, sooted near the top."""
    Ri, Rc, Ro, apex = cj.hut_dims(D)
    wall = cj.hut_daub(D, lod, rng)
    roof = cj.hut_roof(D, lod, rng)
    door = cj.hut_door(D, lod, rng)
    roof.slot = ["paja_vieja" if s == "cubierta" else s for s in roof.slot]
    # soot: the smoke comes out through the upper third of the cone (no chimney, biblia 4.1)
    for i, v in enumerate(roof.v):
        t = (v[2] - cj.H_WALL) / max(apex - cj.H_WALL, 1e-6)
        roof.col[i][0] = min(1.0, roof.col[i][0] + 0.45 * max(0.0, (t - 0.55) / 0.45) ** 1.5)
    # an old roof: a little sag between the rafters and a slumped side (fixed by the seed)
    lean = rng.uniform(0, 2 * math.pi)
    for v in roof.v:
        if v[2] > cj.H_WALL:
            t = (v[2] - cj.H_WALL) / max(apex - cj.H_WALL, 1e-6)
            a = math.atan2(v[1], v[0])
            v[2] -= 0.10 * math.sin(math.pi * t) * (0.6 + 0.4 * math.cos(a - lean))
    # the wall goes into the ground: the croa slopes a little under a house
    for v in wall.v:
        if v[2] < -0.2:
            v[2] = -SKIRT_M
    return merge([wall, roof, door])


# ------------------------------------------------------------------------------------- catalogue
def pieces():
    return [
        dict(name="SM_Alto_Parapeto", build=lambda lod, rng, g: parapet(g, lod), kind="parapeto",
             ficha="Parapeto de tierra de Alto do Castro (fase 2, 300 a. C.): de oeste a sur pasando por el norte y el "
                   "este, tres cuartos del anillo, mucho más alto y ancho al norte (doblado a comienzos del s. IV a. C.); "
                   "el arco suroeste lo cierran terrazas. Ajustado vértice a vértice al relieve del año 1. Trazado: "
                   "consenso (Cobas y Parcero 2006: 12; Parcero en Ayán coord. 2002: 65-66); alturas y anchos: "
                   "reconstrucción."),
        dict(name="SM_Alto_Casa_D5a", build=lambda lod, rng, g: house(5.0, lod, rng), kind="casa",
             ficha="Casa redonda de 5 m de Alto do Castro: pared de barro y cono de paja vieja y gris, tiznado arriba "
                   "por el humo. Casas circulares: consenso; paredes y cubierta: reconstrucción."),
        dict(name="SM_Alto_Casa_D5b", build=lambda lod, rng, g: house(5.0, lod, rng), kind="casa",
             ficha="La misma casa de 5 m con otra cubierta (otro hundimiento y otro borde)."),
        dict(name="SM_Alto_Casa_D6", build=lambda lod, rng, g: house(6.0, lod, rng), kind="casa",
             ficha="Casa redonda de 6 m de Alto do Castro, como la de 5 m."),
    ]


def build_all(ground):
    out = []
    for p in pieces():
        meshes = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"])), ground) for lod in cj.LODS]
        out.append((p, meshes))
    return out


def to_unreal_cm(x, y, z):
    return [round(x * 100.0, 1), round(-y * 100.0, 1), round(z * 100.0, 1)]


def placements(ground):
    ox, oy = ac.ORIGIN
    out = [dict(pieza="SM_Alto_Parapeto", donde="croa (pivote en su centro)",
                **dict(zip(("x_cm", "y_cm", "z_cm"), to_unreal_cm(ox, oy, ground.z(ox, oy)))), yaw=0.0)]
    smokes = []
    for h in ac.HOUSES:
        name, piece, _dx, _dy, door, share, where = h
        x, y = ac.house_xy(h)
        z = ground.z(x, y)
        D = HOUSE_D[piece]
        _Ri, Rc, _Ro, apex = cj.hut_dims(D)
        out.append(dict(pieza=piece, casa=name, donde=where, puerta_rumbo=door,
                        **dict(zip(("x_cm", "y_cm", "z_cm"), to_unreal_cm(x, y, z))), yaw=round(door - 90.0, 1)))
        run = Rc + cj.OVERHANG
        smokes.append(dict(casa=name, donde=where, caudal=share,
                           **dict(zip(("x_cm", "y_cm", "z_cm"), to_unreal_cm(x, y, z + apex + 0.35))),
                           radio_cm=round(run * 0.3 * 100.0, 1), banda_cm=round((apex - cj.H_WALL) * 0.35 * 100.0, 1)))
    return out, smokes


# ---------------------------------------------------------------------------------------- export
def write_all(built, ground):
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = cj.materials()
    place, smokes = placements(ground)
    man = {
        "que": "Alto do Castro hacia el 300 a. C. (fase 2), como silueta del castro madre a 0,84 km al SSE de "
               "Castrolandín (U1, demo-unreal.md §2.5 y §12.3). Generado por tools/render/alto_juego.py.",
        "certeza": "reconstruccion, salvo el trazado de las defensas (consenso): ver tools/render/alto_castro.py",
        "fuentes": "docs/historia/castros/alto-do-castro.md (Cobas y Parcero 2006: 11-12; Parcero en Ayán coord. 2002: "
                   "65-66); docs/diseno/demo-unreal.md §12.3; relieve: IGN MDT05 (CC BY 4.0), versión del año 1",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Unreal invierte la Y (caja_unreal_cm). "
                    "Colocación en el marco del nivel Primera: X este, Y sur, Z altitud real, origen en el centro de "
                    "la croa de Castrolandín (el de SM_Castrolandin).",
        "relieve": "Las piezas se ajustan al relieve del año 1 (castrolandin_1009_ano1, tools/unreal/relieve_ano1.py), "
                   "que ya lleva cavados los fosos y las terrazas de Alto: con el relieve de hoy (actual) el parapeto "
                   "queda bien, pero los fosos no se ven.",
        "canales": {"UV_Metros": "UV0, metros de la superficie (en el parapeto, u a lo largo del arco y v la distancia "
                                 "al borde de la croa)",
                    "UV_Avance": "UV1: en el parapeto, u a lo largo del arco (0-1) y v de un pie al otro (0-1); en las "
                                 "casas, como en las cabañas",
                    "Canales": "color de vértice lineal: R oclusión (pies del parapeto) y hollín (arriba de la "
                               "cubierta), G barro salpicado, B variación, A = 1"},
        "slots": {s: cj.SLOTS[s][0] for s in ("cesped", "paja_vieja", "barro", "madera", "varas")},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "colocacion": place,
        "humos": smokes,
        "humos_nota": "Un humo por casa (9; 7-10 para 35-40 personas, demo-unreal.md §12.3): sale por la paja de la "
                      "parte alta del cono, sin chimenea (biblia §4.1). x/y/z: el remate del cono; radio_cm y banda_cm: "
                      "el anillo de cubierta por el que rezuma. caudal: parte del humo de esa casa (0-1). Para Niagara: "
                      "humo gris azulado, lento, que se tumba con el viento del día.",
        "fosos": [dict(nombre=n, que=w, puntos_cm=[[*to_unreal_cm(x, y, 0.0)[:2], round(hw * 100.0), round(d * 100.0)]
                                                     for x, y, hw, d in pts],
                       columnas="x_cm, y_cm, medio ancho arriba (cm), hondo bajo la cuerda de sus bordes (cm)")
                  for n, w, pts in ac.ditch_lines()],
        "fosos_nota": "Los fosos no son una malla: están cavados en el relieve del año 1. Estas líneas son para el "
                      "material del suelo: fondo de tierra húmica oscura y húmeda, hierba en los taludes. Las medidas son las del "
                      "foso cavado; en el relieve el corte va suavizado para su malla de 4 m (algo más ancho y con el fondo "
                      "casi igual de hondo; alto_castro.MESH_SOFTEN_M).",
        "terrazas": [dict(nombre=t[0], que=t[5], **dict(zip(("x_cm", "y_cm"), to_unreal_cm(*ac.terrace_centre(t), 0.0)[:2])),
                          radio_cm=t[3] * 100.0) for t in ac.TERRACES],
        "piezas": [],
    }
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["kind"], "ficha": p["ficha"], "tareas": [], "capa": None, "lods": []}
        for lod, m in zip(cj.LODS, meshes):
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
        man["piezas"].append(entry)
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return man


# ---------------------------------------------------------------------------------- the previews
VIEWS = {
    # name: (camera local x, y, height above the ground there, looked-at local x, y, z offset, horizontal FOV deg)
    "desde-castrolandin": dict(cam=(0.0, 0.0, 1.6), at=(ac.ORIGIN[0] - 12.0, ac.ORIGIN[1], 2.0), fov=11.0,
                               file="alto-do-castro-desde-castrolandin.jpg",
                               caption="Alto do Castro hacia el 300 a. C., visto desde la croa de Castrolandín (0,84 km al "
                                       "SSE; ojo a 1,6 m, teleobjetivo de 11°). Consenso: parapeto de tierra de oeste a sur "
                                       "por el norte y el este, más alto al norte; un foso por fuera del parapeto, otro al pie "
                                       "del escarpe sur y terrazas al oeste; casas redondas (Cobas y Parcero 2006). "
                                       "Reconstrucción: alturas del parapeto, sitio de fosos y terrazas, la tercera terraza («al "
                                       "menos tres», Cobas y Parcero 2006: 12), 9 casas, sus paredes, la paja y el humo. Relieve: "
                                       "MDT05 © IGN, versión del año 1, con fosos y terrazas tallados (reconstrucción). Sin vegetación."),
    "cerca": dict(cam=(ac.ORIGIN[0] - 75.0, ac.ORIGIN[1] + 105.0, 80.0), at=(ac.ORIGIN[0] - 12.0, ac.ORIGIN[1] - 12.0, 0.0),
                  fov=48.0, file="alto-do-castro-cerca.jpg",
                  caption="Alto do Castro hacia el 300 a. C., de cerca desde el noroeste (a 130 m y 80 m de alto), para "
                          "comprobar: parapeto de tierra (doblado al norte), foso por fuera, foso al pie del escarpe sur, "
                          "terrazas al oeste y suroeste y 9 casas con su humo; el fondo de los fosos, oscurecido como lo "
                          "pintará el suelo del nivel. Consenso: trazado de las defensas y casas redondas. Reconstrucción: "
                          "alturas, sitios de fosos, terrazas y casas, la terraza C («al menos tres», Cobas y Parcero 2006: 12), "
                          "paredes, paja y humo. Relieve: MDT05 © IGN, versión del año 1, con fosos y terrazas tallados "
                          "(reconstrucción)."),
}


def view_labels(name):
    """(text, local x, y, height above the ground) of the labels of a view."""
    if name != "cerca":
        return []
    out = [("croa", *ac.point(150.0, 8.0), 0.5)]
    out.append(("parapeto norte (doblado)", *ac.point(350.0, float(ac.croa_r(350.0)) + 1.0), 3.0))
    out.append(("parapeto este", *ac.point(75.0, float(ac.croa_r(75.0)) + 1.0), 2.5))
    lines = dict((n, pts) for n, _w, pts in ac.ditch_lines())
    x, y = lines["foso"][len(lines["foso"]) // 6][:2]
    out.append(("foso", x, y, 0.0))
    x, y = lines["foso"][len(lines["foso"]) * 2 // 3][:2]
    out.append(("foso (cuello)", x, y, 0.0))
    x, y = lines["foso_sur"][len(lines["foso_sur"]) // 2][:2]
    out.append(("foso al pie del escarpe sur", x, y, 0.0))
    for t in ac.TERRACES:
        cx, cy = ac.terrace_centre(t)
        out.append(("terraza " + t[0], cx, cy - t[3] * 0.55, 0.3))
    return out


def ditch_tint(ground):
    """Preview only: the dark, damp earth of the ditch floors, as the ground material of the level should paint
    it along the "fosos" lines of the manifest (a strip a little above the relief)."""
    import bpy
    mat = bpy.data.materials.new("fondo_foso")
    b = mat.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (0.045, 0.036, 0.026, 1.0)
    b.inputs["Roughness"].default_value = 0.8
    for name, _what, pts in ac.ditch_lines(step_deg=1.0):
        m = cj.Mesh()
        P = np.array([p[:2] for p in pts])
        rows = []
        for k in range(len(P)):
            d = P[min(k + 1, len(P) - 1)] - P[max(k - 1, 0)]
            d = d / (np.linalg.norm(d) + 1e-9)
            nrm = np.array([-d[1], d[0]])
            hw, depth = pts[k][2], pts[k][3]
            share = 0.55 * min(1.0, depth / 1.2)
            row = []
            for t in np.linspace(-1.0, 1.0, 5):
                x, y = P[k] + nrm * t * hw * share
                row.append(m.vert((x, y, ground.z(x, y) + 0.15)))
            rows.append(row)
        for k in range(len(rows) - 1):
            for i in range(4):
                m.face([rows[k][i], rows[k][i + 1], rows[k + 1][i + 1], rows[k + 1][i]], "tierra", [(0, 0)] * 4)
        fix_winding_up(m)
        cj.to_blender("tinte_" + name, m, {"tierra": mat})


def smoke_material():
    import bpy
    mat = bpy.data.materials.new("humo")
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    vol = nt.nodes.new("ShaderNodeVolumePrincipled")
    vol.inputs["Color"].default_value = (0.42, 0.43, 0.45, 1.0)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Generated"], sep.inputs[0])
    fade = nt.nodes.new("ShaderNodeMath")
    fade.operation = "SUBTRACT"
    fade.inputs[0].default_value = 1.0
    nt.links.new(sep.outputs[2], fade.inputs[1])
    pw = nt.nodes.new("ShaderNodeMath")
    pw.operation = "POWER"
    pw.inputs[1].default_value = 1.6
    nt.links.new(fade.outputs[0], pw.inputs[0])
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 1.6
    noise.inputs["Detail"].default_value = 4.0
    nt.links.new(tc.outputs["Object"], noise.inputs["Vector"])
    k = nt.nodes.new("ShaderNodeMath")
    k.operation = "MULTIPLY"
    nt.links.new(pw.outputs[0], k.inputs[0])
    nt.links.new(noise.outputs["Fac"], k.inputs[1])
    dens = nt.nodes.new("ShaderNodeMath")
    dens.operation = "MULTIPLY"
    dens.inputs[1].default_value = 2.2
    nt.links.new(k.outputs[0], dens.inputs[0])
    nt.links.new(dens.outputs[0], vol.inputs["Density"])
    nt.links.new(vol.outputs[0], out.inputs["Volume"])
    return mat


def smoke_column(name, base, share, mat, rng):
    """A bent cone of smoke from the top of the roof, drifting north-east with a light wind."""
    m = cj.Mesh()
    n, rings = 12, 9
    H = 6.0 + 3.0 * share
    a = math.radians(45.0 + rng.uniform(-25.0, 25.0))
    lean = rng.uniform(0.25, 0.4) * np.array([math.sin(a), math.cos(a)])
    ids = []
    for j in range(rings + 1):
        t = j / rings
        r = 0.35 + 1.8 * t ** 1.1
        cx, cy = lean * H * t ** 1.5
        ids.append([m.vert((cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n), H * t))
                    for i in range(n)])
    for j in range(rings):
        for i in range(n):
            i1 = (i + 1) % n
            m.face([ids[j][i], ids[j][i1], ids[j + 1][i1], ids[j + 1][i]], "barro", [(0, 0)] * 4)
    for j, rev in ((0, True), (rings, False)):
        ring = ids[j][::-1] if rev else ids[j]
        m.face(ring, "barro", [(0, 0)] * n)
    ob = cj.to_blender(name, m, {"barro": mat})
    ob.data.materials[0] = mat
    ob.location = base
    ob.visible_shadow = False
    return ob


def preview(built, ground, res, samples, threads, views, sun):
    import bpy
    import comarca_previa as cp
    import relieve_lejano as rl
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector
    sc = cj.reset_scene()
    mats = cj.materials()
    relief = ground.relief
    n = relief.n
    verts = [relief.vertex_cm(i, j) for j in range(n) for i in range(n)]
    tris = []
    for j in range(n - 1):
        for i in range(n - 1):
            q = j * n + i
            tris += [(q, q + 1, q + n), (q + 1, q + n + 1, q + n)]
    gm = cp.ground_material()
    cp.mesh_object("SM_Castrolandin", verts, tris, materials=(gm,))
    ring = rl.Ring(relief=relief)
    idx = [0 if g == rl.GROUP_LAND else 1 for g in ring.groups]
    cp.mesh_object("SM_Comarca", ring.verts, ring.tris, idx, (gm, cp.sea_material()))
    by = {p["name"]: meshes for p, meshes in built}
    place, smokes = placements(ground)
    for k, pl in enumerate(place):
        ob = cj.to_blender("%s_%d" % (pl["pieza"], k), by[pl["pieza"]][0], mats)
        ob.location = (pl["x_cm"] / 100.0, -pl["y_cm"] / 100.0, pl["z_cm"] / 100.0)
        ob.rotation_euler = (0, 0, math.radians(-pl["yaw"]))
    ditch_tint(ground)
    smat = smoke_material()
    rng = np.random.default_rng(3601)
    smoke_obs = [smoke_column("humo_" + s["casa"], (s["x_cm"] / 100.0, -s["y_cm"] / 100.0, s["z_cm"] / 100.0 - 0.3),
                              s["caudal"], smat, rng) for s in smokes]
    cp.set_sun(*sun)
    to_sun = cp.setup_world_and_sun()
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.volume_bounces = 0
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    w, h = res
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.9
    sc.render.image_settings.file_format = "PNG"
    out = []
    for name in views:
        v = VIEWS[name]
        cx, cy, ch = v["cam"]
        pos = Vector((cx, cy, ground.z(cx, cy) + ch))
        ax, ay, az_ = v["at"]
        at = Vector((ax, ay, ground.z(ax, ay) + az_))
        cd = bpy.data.cameras.new("cam")
        cd.sensor_fit = "HORIZONTAL"
        cd.angle = math.radians(v["fov"])
        cd.clip_start = 0.5
        cd.clip_end = 200000.0
        cam = bpy.data.objects.new("cam", cd)
        sc.collection.objects.link(cam)
        cam.location = pos
        cam.rotation_euler = (at - pos).to_track_quat("-Z", "Y").to_euler()
        sc.camera = cam
        bpy.context.view_layer.update()
        marks = []
        for text, lx, ly, lz in view_labels(name):
            q = world_to_camera_view(sc, cam, Vector((lx, ly, ground.z(lx, ly) + lz)))
            if 0.0 < q.x < 1.0 and 0.0 < q.y < 1.0 and q.z > 0:
                marks.append((text, int(q.x * w), int((1 - q.y) * h) - int(0.05 * h)))
        tmp = os.path.join(OUT_DIR, "_previa.png")
        for ob in smoke_obs:
            ob.hide_render = False
            ob.hide_viewport = False
        sc.render.filepath = tmp
        bpy.ops.render.render(write_still=True)
        img = bpy.data.images.load(tmp)
        img.colorspace_settings.name = "Non-Color"
        px = np.array(img.pixels[:])
        lin = np.where(px <= 0.04045, px / 12.92, ((px + 0.055) / 1.055) ** 2.4)
        for ob in smoke_obs:                     # the fog's rays must not stop on the smoke boxes
            ob.hide_viewport = True
        bpy.context.view_layer.update()
        lin = cp.fog(lin, cam, (w, h), to_sun)
        srgb = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.clip(lin, 0, None) ** (1 / 2.4) - 0.055)
        srgb[3::4] = 1.0
        img.pixels[:] = np.clip(srgb, 0, 1).tolist()
        img.filepath_raw = tmp
        img.file_format = "PNG"
        img.save()
        bpy.data.images.remove(img)
        dst = os.path.join(PREVIEW_DIR, v["file"])
        cj.label(tmp, dst, w, h, marks, v["caption"])
        os.remove(tmp)
        bpy.data.objects.remove(cam)
        out.append(dst)
        print("previa:", dst)
    return out


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--previa", action="store_true", help="also render the check sheets (docs/capturas/render/alto-do-castro-*.jpg)")
    ap.add_argument("--solo-previa", action="store_true", help="only the check sheets (FBX untouched)")
    ap.add_argument("--comprobar", action="store_true", help="re-read the FBX files and the manifest")
    ap.add_argument("--vistas", default=",".join(VIEWS))
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--sol", default="290,16", help="compass bearing,elevation of the sun (preview only)")
    a = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if a.comprobar:
        return 0 if cj.comprobar() else 1
    ground = Ground()
    built = build_all(ground)
    if not a.solo_previa:
        man = write_all(built, ground)
        print("escritas %d piezas, %d colocaciones y %d humos en %s" % (len(man["piezas"]), len(man["colocacion"]),
                                                                       len(man["humos"]), OUT_DIR))
        if not cj.comprobar():
            return 1
    if a.previa or a.solo_previa:
        w, h = (int(x) for x in a.res.split("x"))
        preview(built, ground, (w, h), a.samples, a.threads, a.vistas.split(","),
                tuple(float(v) for v in a.sol.split(",")))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
