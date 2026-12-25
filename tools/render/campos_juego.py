"""Game-ready fields for Unreal (U3, criterion 4 of docs/diseno/demo-unreal.md): the crops of data/cultivos.json in
every state of the year, the worked soil, the sheaves, the field boundaries and the parcels of Castrolandin.

Same contract as the huts (tools/render/cabanas_juego.py): one FBX per piece and LOD (LOD0-2), 1 unit = 1 cm, Z up,
Blender +X = Unreal +X, pivot on the ground, one material slot per surface, UV0 in metres, the colour attribute
"Canales" (R occlusion, G mud splashed up, B variation). What is new:

* crop tiles of 2 x 2 m (pivot in the middle, plants inside +-1 m) for every species and state: Brote, Crecido,
  Maduro, Segado and Rastrojo; the game fills a parcel with them on a 2 m grid, turning each by a random multiple of
  90 degrees and tilting it with the ground. Plants are scattered, never in rows: the year-1 fields are dug with the
  hoe and sown by hand (R9 of Iria: no plough furrows). LOD2 is a low canopy sheet of the same colour.
* the soil itself: SM_Campo_Cavada (clods turned by the hoe, irregular, no furrows) and SM_Campo_Sembrada (the clods
  broken and the seed covered), on the parcel mesh (slot tierra_labor);
* one slot per species (cultivo_<id>) with the master M_Lethes_Cultivo (two-sided): parameters Madurez (0 green,
  0.6 ripe, 1 dry straw), Lluvia (0-1: wet, darker and glossier) and the colours ColorVerde, ColorMaduro and
  ColorSeco of each species; UV1 = (part, height): u 0 stem and leaf, 1 ear, pod or panicle (they ripen first),
  v the height over the ground / 1.5 m. The game reads Madurez from the core (days since sowing and harvest) and
  Lluvia from the weather of the day (weather.hpp);
* the parcels of the three field sites of zonas.json (data/lugares_terreno.json: agra_de_abajo, ladera_del_sol,
  veiga_del_rio), each split into the house fields of the core (hectareas / hectareas_campo_casa) and each house
  field into 2-3 parcels of 0.2-0.4 ha with wavy edges (biblia visual 3.1: small irregular plots), draped on the
  year-1 relief (2 m grid split like the relief's own 4 m triangles), with the boundary pieces placed along them:
  SM_Linde_Piedra (loose stones picked from the field) or SM_Linde_Ramas (dead hedge of brush), by site.

Everything is reconstruction except the list of crops (consensus, data/cultivos.json) and the harvest by hand with
the sickle (consensus on the texts; how high it cut is not known). Writes game/Fuentes/Campos/ (FBX, manifiesto.json)
and, with --previa, docs/capturas/render/campos-juego.jpg.

  python tools/render/campos_juego.py                 # FBX + manifest (about 1 min)
  python tools/render/campos_juego.py --previa        # and the check sheet (about 3 min, 4 threads)
  python tools/render/campos_juego.py --comprobar     # re-read the FBX files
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
import cabanas_juego as cj  # noqa: E402

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Campos")
PREVIEW = os.path.join(ROOT, "docs", "capturas", "render", "campos-juego.jpg")
LODS = cj.LODS
TILE = 2.0          # m, side of a crop tile
HREF = 1.5          # m, height that UV1.v = 1 stands for
GRID = 2.0          # m, parcel mesh grid (half the relief's 4 m: same diagonal, so the planes coincide)
LIFT = 0.03         # m, the parcel mesh over the relief
STATES = ("Brote", "Crecido", "Maduro", "Segado", "Rastrojo")
LOD_SCREEN = (1.0, 0.06, 0.025)  # crop tiles: LOD1 from about 50 m, LOD2 from 120 m (presupuesto_vista.py, 25-12)

# ------------------------------------------------------------------------------------------- crops
# group, ficha, height of the grown crop (m), colours (linear): green, ripe, dry straw
CROPS = {
    "espelta": dict(group="cereal", name="Escanda (espelta)", sci="Triticum spelta", H=(1.0, 1.3),
                    ear=(0.10, 0.13, 0.009), awn=0.0, nod=(15, 40),
                    col=((0.045, 0.085, 0.035), (0.40, 0.25, 0.11), (0.30, 0.25, 0.17))),
    "trigo_desnudo": dict(group="cereal", name="Trigo desnudo", sci="Triticum aestivum/durum", H=(0.85, 1.1),
                          ear=(0.07, 0.09, 0.011), awn=0.02, nod=(8, 25),
                          col=((0.05, 0.095, 0.035), (0.50, 0.36, 0.15), (0.33, 0.28, 0.19))),
    "cebada": dict(group="cereal", name="Cebada", sci="Hordeum vulgare", H=(0.7, 0.95),
                   ear=(0.06, 0.08, 0.01), awn=0.11, nod=(70, 140),
                   col=((0.06, 0.105, 0.04), (0.52, 0.42, 0.20), (0.36, 0.31, 0.21))),
    "mijo": dict(group="mijo", name="Mijo común", sci="Panicum miliaceum", H=(0.65, 0.95), panicle="laxa",
                 col=((0.055, 0.095, 0.03), (0.40, 0.30, 0.12), (0.28, 0.22, 0.14))),
    "panizo": dict(group="mijo", name="Panizo", sci="Setaria italica", H=(0.7, 1.05), panicle="espiga",
                   col=((0.05, 0.09, 0.03), (0.36, 0.28, 0.10), (0.26, 0.21, 0.13))),
    "haba": dict(group="legumbre", name="Haba", sci="Vicia faba", H=(0.6, 0.9), habit="erguida",
                 col=((0.04, 0.07, 0.035), (0.10, 0.08, 0.05), (0.03, 0.025, 0.02))),
    "guisante": dict(group="legumbre", name="Guisante", sci="Pisum sativum", H=(0.35, 0.55), habit="rastrera",
                     col=((0.05, 0.10, 0.04), (0.36, 0.30, 0.14), (0.25, 0.21, 0.14))),
}
CROP_SLOTS = {"cultivo_" + k: ("%s (%s): tallo, hoja y espiga; color por Madurez" % (c["name"], c["sci"]),
                               c["col"][0], 0.75) for k, c in CROPS.items()}
CROP_SLOTS.update({
    "flor_haba": ("flor de haba, blanca con mancha oscura (en Crecido)", (0.62, 0.62, 0.58), 0.6),
    "flor_guisante": ("flor de guisante, blanca y malva (en Crecido)", (0.58, 0.52, 0.62), 0.6),
    "tierra_labor": ("tierra cavada oscura con terrones (la de la capa tierra_de_labor del terreno)", (0.11, 0.08, 0.055), 0.95),
    "maleza": ("hierbas de los campos y del rastrojo, verdes", (0.05, 0.08, 0.03), 0.85),
})
# Master M_Lethes_Cultivo: per slot the three colours (green, ripe, dry); soil and weeds do not ripen.
MASTER_COLOURS = {"cultivo_" + k: c["col"] for k, c in CROPS.items()}
MASTER_COLOURS.update({"flor_haba": ((0.62, 0.62, 0.58),) * 3, "flor_guisante": ((0.58, 0.52, 0.62),) * 3,
                       "tierra_labor": ((0.11, 0.08, 0.055),) * 3, "maleza": ((0.05, 0.08, 0.03), (0.12, 0.11, 0.05),
                                                                              (0.16, 0.13, 0.08))})
for _s, (_w, _c, _r) in CROP_SLOTS.items():
    cj.SLOTS[_s] = (_w, _c, _r)
for _s in ("cesped",):
    cj.SLOTS.setdefault(_s, ("hierba corta y rala", (0.085, 0.083, 0.04), 0.95))

# Madurez the game should give each state (the preview uses them too); the core gives the days.
MADUREZ = {"Brote": 0.0, "Crecido": 0.25, "Maduro": 0.62, "Segado": 0.8, "Rastrojo": 1.0, "Cavada": 0.0,
           "Sembrada": 0.0}
# Cubierta of the parcel soil under each state: how much of the crop colour the soil takes (read from far away the
# field is the colour of its crop, as in Manor Lords; the plants close by stay the same).
CUBIERTA = {"Brote": 0.15, "Crecido": 0.85, "Maduro": 0.85, "Segado": 0.45, "Rastrojo": 0.35, "Cavada": 0.0,
            "Sembrada": 0.0}


def chan(z, H, var):
    """Canales of a plant vertex: R occlusion low down, G mud splashed on the first 10 cm, B the plant."""
    t = min(1.0, max(0.0, z / max(H, 0.05)))
    return (0.75 * (1.0 - t) ** 1.5, max(0.0, 1.0 - z / 0.1) * 0.7, var)


def uv1_of(part, z):
    return (part, min(1.0, max(0.0, z / HREF)))


def ribbon(m, pts, widths, side, slot, part, H, var, normal_up=False):
    """A blade, stem or leaflet as a single strip of quads (the material is two-sided). side = direction of the
    width at each point (one vector for all)."""
    pts = [np.asarray(p, float) for p in pts]
    side = np.asarray(side, float)
    side = side / (np.linalg.norm(side) + 1e-9)
    L = [0.0]
    for a, b in zip(pts[:-1], pts[1:]):
        L.append(L[-1] + float(np.linalg.norm(b - a)))
    ids = []
    for p, w in zip(pts, widths):
        a = p - side * w / 2
        b = p + side * w / 2
        ids.append((m.vert(a, chan(a[2], H, var)), m.vert(b, chan(b[2], H, var))))
    for k in range(len(pts) - 1):
        q = [ids[k][0], ids[k][1], ids[k + 1][1], ids[k + 1][0]]
        P = [pts[k] - side * widths[k] / 2, pts[k] + side * widths[k] / 2,
             pts[k + 1] + side * widths[k + 1] / 2, pts[k + 1] - side * widths[k + 1] / 2]
        uv0 = [(0.0, L[k]), (widths[k], L[k]), (widths[k + 1], L[k + 1]), (0.0, L[k + 1])]
        if widths[k + 1] < 1e-4:          # pointed tip: a triangle
            m.face(q[:3], slot, uv0[:3], [uv1_of(part, P[i][2]) for i in range(3)])
        else:
            m.face(q, slot, uv0, [uv1_of(part, P[i][2]) for i in range(4)])


def loft(m, pts, radii, sides, slot, part, H, var):
    """A thin closed tube (stem of a bean, ear, pod) with per-vertex UV1 and Canales."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    a0, _b0 = cj.frame_of(pts[1] - pts[0])
    rings = []
    for k, p in enumerate(pts):
        d = pts[min(k + 1, n - 1)] - pts[max(k - 1, 0)]
        d = d / np.linalg.norm(d)
        a0 = a0 - d * (a0 @ d)
        a0 /= np.linalg.norm(a0)
        b0 = np.cross(d, a0)
        rings.append([p + radii[k] * (math.cos(2 * math.pi * s / sides) * a0 + math.sin(2 * math.pi * s / sides) * b0)
                      for s in range(sides)])
    ids = [[m.vert(q, chan(q[2], H, var)) for q in ring] for ring in rings]
    for k in range(n - 1):
        for s in range(sides):
            s1 = (s + 1) % sides
            corners = [rings[k][s], rings[k][s1], rings[k + 1][s1], rings[k + 1][s]]
            m.face([ids[k][s], ids[k][s1], ids[k + 1][s1], ids[k + 1][s]], slot,
                   [(s / sides * 0.05, k * 0.02), ((s + 1) / sides * 0.05, k * 0.02),
                    ((s + 1) / sides * 0.05, (k + 1) * 0.02), (s / sides * 0.05, (k + 1) * 0.02)],
                   [uv1_of(part, c[2]) for c in corners])


def arc(base, direction, length, droop, n):
    """Points of a blade leaving `base` along `direction` and bending down by `droop` (0 straight, 1 hangs)."""
    d = np.asarray(direction, float)
    d /= np.linalg.norm(d)
    out = []
    for k in range(n + 1):
        t = k / n
        p = np.asarray(base, float) + d * length * t
        p[2] -= droop * length * t * t
        out.append(p)
    return out


def scatter(rng, n, margin=0.06):
    """n points over the tile, jittered on a grid so they neither clump nor line up (no rows: hand sowing)."""
    k = max(1, int(math.ceil(math.sqrt(n))))
    cell = (TILE - 2 * margin) / k
    pts = []
    for i in range(k):
        for j in range(k):
            pts.append((-TILE / 2 + margin + (i + rng.uniform(0.05, 0.95)) * cell,
                        -TILE / 2 + margin + (j + rng.uniform(0.05, 0.95)) * cell))
    rng.shuffle(pts)
    return pts[:n]


def horiz(rng):
    a = rng.uniform(0, 2 * math.pi)
    return np.array([math.cos(a), math.sin(a), 0.0]), a


# ------------------------------------------------------------------------------------- cereals
def cereal_plant(m, rng, x, y, sp, stage, lod):
    """A tuft: 2-5 tillers with their ears and the leaves at the foot (tufts of a broadcast-sown field)."""
    c = CROPS[sp]
    slot = "cultivo_" + sp
    var = rng.uniform(0.15, 0.85)
    Hmax = rng.uniform(*c["H"])
    side, _a = horiz(rng)
    if stage == "Brote":                  # 2-3 thin blades 6-14 cm
        for _ in range((3, 2, 0)[lod]):
            d, _ = horiz(rng)
            L = rng.uniform(0.06, 0.14)
            ribbon(m, arc((x, y, -0.01), d * 0.3 + np.array([0, 0, 1.0]), L, 0.25, 2), [0.005, 0.004, 0.0],
                   np.cross(d, (0, 0, 1)), slot, 0.0, 0.15, var)
        return
    if stage in ("Segado", "Rastrojo"):   # stubble: the stems cut with the sickle
        cut = rng.uniform(0.18, 0.32) if stage == "Segado" else rng.uniform(0.08, 0.22)
        for _ in range((4, 2, 0)[lod]):
            dx, dy = rng.normal(0, 0.025, 2)
            lean = rng.normal(0, 0.08, 2) * (1.0 if stage == "Segado" else 2.5)
            top = np.array([x + dx + lean[0] * cut, y + dy + lean[1] * cut, cut * rng.uniform(0.8, 1.05)])
            ribbon(m, [(x + dx, y + dy, -0.02), top], [0.005, 0.004], side, slot, 0.0, Hmax, var)
        if lod == 0 and rng.uniform() < 0.5:   # a straw left lying
            d, _ = horiz(rng)
            L = rng.uniform(0.25, 0.6)
            p0 = np.array([x, y, 0.015])
            ribbon(m, [p0, p0 + d * L + np.array([0, 0, 0.01])], [0.004, 0.003], np.array([0, 0, 1.0]), slot, 0.0, Hmax, var)
        return
    ntill = (rng.integers(3, 6), 2, 0)[lod]
    ripe = stage == "Maduro"
    for t in range(ntill):
        lean = rng.normal(0, 0.06, 2) + (rng.normal(0, 0.05, 2) if ripe else 0)
        H = Hmax * rng.uniform(0.88, 1.02)
        base = np.array([x + rng.normal(0, 0.02), y + rng.normal(0, 0.02), -0.02])
        top = base + np.array([lean[0] * H, lean[1] * H, H])
        mid = (base + top) / 2 + np.array([lean[0] * 0.1, lean[1] * 0.1, 0.0])
        ribbon(m, [base, mid, top], [0.006, 0.005, 0.004], side, slot, 0.0, H, var)
        # the ear: grows from the top, upright when green, nodding when ripe (barley hangs)
        el = rng.uniform(c["ear"][0], c["ear"][1])
        nod = math.radians(rng.uniform(*c["nod"])) if ripe else math.radians(rng.uniform(0, 12))
        hd, _ = horiz(rng)
        axis = np.array([hd[0] * math.sin(nod), hd[1] * math.sin(nod), math.cos(nod)])
        n_e = 2
        e_pts = [top + axis * el * k / n_e - np.array([0, 0, 1]) * (el * 0.25 * (k / n_e) ** 2 if ripe else 0)
                 for k in range(n_e + 1)]
        r = c["ear"][2]
        loft(m, e_pts, [r * 0.7, r, r * 0.35], 3, slot, 1.0, H, var)
        if c["awn"] > 0 and lod == 0:       # awns: a fan of fine strips at the tip
            for _a in range(3):
                d = axis + rng.normal(0, 0.25, 3)
                tip = e_pts[-1]
                ribbon(m, [tip, tip + d / np.linalg.norm(d) * c["awn"]], [0.003, 0.0], np.cross(d, (0, 0, 1)) + 1e-3,
                       slot, 1.0, H, var)
    # leaves at the foot and along the stems: arching blades (dry and hanging when ripe)
    for _ in range((4, 2, 0)[lod]):
        d, _ = horiz(rng)
        z0 = rng.uniform(0.02, Hmax * 0.45)
        L = rng.uniform(0.18, 0.32) * (0.8 if ripe else 1.0)
        pts = arc((x, y, z0), d * 0.8 + np.array([0, 0, 0.55 if not ripe else 0.1]), L, 0.9 if ripe else 0.55, 3)
        ribbon(m, pts, [0.012, 0.011, 0.007, 0.0], np.cross(d, (0, 0, 1)), slot, 0.0, Hmax, var)


# -------------------------------------------------------------------------------------- millets
def millet_plant(m, rng, x, y, sp, stage, lod):
    """Broad-leaved grass of 0.6-1 m; millet with a loose drooping panicle, foxtail millet with a dense nodding
    spike. Harvested head by head (Plinio XVIII 297, the Gauls): Segado leaves the canes standing."""
    c = CROPS[sp]
    slot = "cultivo_" + sp
    var = rng.uniform(0.15, 0.85)
    Hmax = rng.uniform(*c["H"])
    if stage == "Brote":
        for _ in range((3, 2, 0)[lod]):
            d, _ = horiz(rng)
            ribbon(m, arc((x, y, -0.01), d * 0.5 + np.array([0, 0, 1.0]), rng.uniform(0.05, 0.1), 0.35, 2),
                   [0.012, 0.01, 0.0], np.cross(d, (0, 0, 1)), slot, 0.0, 0.12, var)
        return
    if stage == "Rastrojo":               # the canes broken and trampled by the cattle on the stubble
        for _ in range((3, 1, 0)[lod]):
            d, _ = horiz(rng)
            h = rng.uniform(0.1, 0.3)
            p0 = np.array([x, y, -0.02])
            ribbon(m, [p0, p0 + np.array([0, 0, h]), p0 + np.array([0, 0, h]) + d * rng.uniform(0.2, 0.4) - (0, 0, h * 0.8)],
                   [0.008, 0.007, 0.005], np.cross(d, (0, 0, 1)), slot, 0.0, Hmax, var)
        return
    ripe = stage in ("Maduro", "Segado")
    nst = (rng.integers(1, 3), 1, 0)[lod]
    for _ in range(nst):
        lean = rng.normal(0, 0.05, 2)
        H = Hmax * rng.uniform(0.9, 1.02)
        base = np.array([x + rng.normal(0, 0.02), y + rng.normal(0, 0.02), -0.02])
        top = base + np.array([lean[0] * H, lean[1] * H, H])
        loft(m, [base, (base + top) / 2, top], [0.006, 0.005, 0.004], 3, slot, 0.0, H, var)
        nleaf = (6, 3)[lod]
        for k in range(nleaf):                       # alternate broad leaves up the cane
            z = H * (0.12 + 0.7 * k / nleaf)
            a = math.pi * k + rng.normal(0, 0.4)
            d = np.array([math.cos(a), math.sin(a), 0.0])
            p0 = base + (top - base) * (z / H)
            L = rng.uniform(0.2, 0.32)
            ribbon(m, arc(p0, d * 0.7 + np.array([0, 0, 0.6 if not ripe else 0.15]), L, 0.8 if ripe else 0.5, 3),
                   [0.016, 0.02, 0.012, 0.0], np.cross(d, (0, 0, 1)), slot, 0.0, H, var)
        if stage == "Segado":                        # head picked: the cane ends bare
            continue
        hd, _ = horiz(rng)
        if c["panicle"] == "espiga":                 # foxtail: dense spike, nodding
            nod = math.radians(rng.uniform(40, 80) if ripe else rng.uniform(10, 30))
            axis = np.array([hd[0] * math.sin(nod), hd[1] * math.sin(nod), math.cos(nod)])
            L = rng.uniform(0.10, 0.18)
            pts = [top + axis * L * k / 3 - np.array([0, 0, L * 0.3 * (k / 3) ** 2]) for k in range(4)]
            loft(m, pts, [0.008, 0.013, 0.012, 0.005], (5, 3)[lod], slot, 1.0, H, var)
        else:                                        # millet: a loose panicle of drooping branches
            for b in range((7, 3)[lod]):
                d = hd * math.cos(b * 0.9) + np.cross(hd, (0, 0, 1)) * math.sin(b * 0.9)
                L = rng.uniform(0.12, 0.2)
                ribbon(m, arc(top - np.array([0, 0, 0.02 * b]), d * 0.6 + np.array([0, 0, 0.5]), L,
                              1.4 if ripe else 0.9, 3), [0.006, 0.01, 0.008, 0.002], np.array([0, 0, 1.0]) + d * 0.2,
                       slot, 1.0, H, var)


# ------------------------------------------------------------------------------------- legumes
def legume_plant(m, rng, x, y, sp, stage, lod):
    """Bean: erect square stems, grey-green paired leaflets, white flowers in the axils, pods that blacken. Pea:
    a low tangle of thin stems with leaflets and tendrils (no stakes in the field). Harvested by pulling the whole
    plant (Segado: the pulled plants in small heaps to dry on the field)."""
    c = CROPS[sp]
    slot = "cultivo_" + sp
    flower = "flor_" + sp
    var = rng.uniform(0.15, 0.85)
    Hmax = rng.uniform(*c["H"])
    bean = c["habit"] == "erguida"
    if stage == "Brote":
        h = rng.uniform(0.05, 0.1) if bean else rng.uniform(0.04, 0.08)
        loft(m, [(x, y, -0.01), (x, y, h)], [0.004 if bean else 0.002] * 2, 3, slot, 0.0, 0.12, var)
        if lod < 2:
            for s in (-1, 1):
                d = np.array([s * 1.0, 0.3, 0.2])
                ribbon(m, [(x, y, h), (x + s * 0.025, y + 0.01, h + 0.012), (x + s * 0.045, y + 0.015, h + 0.008)],
                       [0.004, 0.018 if bean else 0.01, 0.0], np.array([0, 1.0, 0]), slot, 0.0, 0.12, var)
        return
    if stage == "Rastrojo":               # a few broken stems and the weeds coming up
        if rng.uniform() < 0.5:
            d, _ = horiz(rng)
            ribbon(m, [(x, y, 0.01), (x + d[0] * 0.2, y + d[1] * 0.2, 0.02)], [0.006, 0.004], np.array([0, 0, 1.0]),
                   slot, 0.0, 0.3, var)
        return
    if stage == "Segado":
        return                            # the heaps are added by tile()
    ripe = stage == "Maduro"
    if bean:
        for _ in range((rng.integers(1, 3), 1, 0)[lod]):
            lean = rng.normal(0, 0.05, 2) + (rng.normal(0, 0.06, 2) if ripe else 0)
            H = Hmax * rng.uniform(0.85, 1.0)
            base = np.array([x + rng.normal(0, 0.015), y + rng.normal(0, 0.015), -0.02])
            top = base + np.array([lean[0] * H, lean[1] * H, H])
            loft(m, [base, (base + top) / 2, top], [0.007, 0.006, 0.004], 4, slot, 0.0, H, var)
            nn = (6, 3)[lod]
            for k in range(nn):
                z = H * (0.2 + 0.75 * k / nn)
                p0 = base + (top - base) * (z / H)
                a = rng.uniform(0, 2 * math.pi)
                d = np.array([math.cos(a), math.sin(a), 0.0])
                if not ripe or rng.uniform() < 0.25:       # a leaf: 2-4 oval leaflets, flat, grey-green
                    for s in ((-1, 1) if lod else (-1, 1, -1, 1))[:(2 if lod else rng.integers(2, 5))]:
                        e = d * 0.8 + np.cross(d, (0, 0, 1)) * s * 0.45 + np.array([0, 0, 0.12 if not ripe else -0.7])
                        e /= np.linalg.norm(e)
                        L = rng.uniform(0.06, 0.09)
                        q0 = p0 + d * rng.uniform(0.0, 0.05)
                        flat = np.cross(e, (0, 0, 1)) + np.array([0, 0, 0.15])
                        ribbon(m, [q0, q0 + e * L * 0.35, q0 + e * L * 0.75, q0 + e * L],
                               [0.008, 0.032, 0.026, 0.0], flat, slot, 0.0, H, var)
                if stage == "Crecido" and lod == 0 and 1 <= k <= 3:   # flowers in the axils
                    for _f in range(2):
                        q = p0 + d * 0.025 + rng.normal(0, 0.008, 3)
                        ribbon(m, [q, q + d * 0.012 + np.array([0, 0, 0.012])], [0.012, 0.006],
                               np.cross(d, (0, 0, 1)) + 1e-3, flower, 1.0, H, var)
                if ripe and k < nn - 2:                    # pods, black, pointing up and out
                    e = d * 0.4 + np.array([0, 0, rng.uniform(-0.6, 0.5)])
                    e /= np.linalg.norm(e)
                    L = rng.uniform(0.06, 0.1)
                    loft(m, [p0, p0 + e * L * 0.5, p0 + e * L], [0.006, 0.008, 0.003], (4, 3)[lod], slot, 1.0, H, var)
    else:
        # pea: thin stems in loops over the ground, leaning on each other
        for _ in range((3, 2, 0)[lod]):
            d, _ = horiz(rng)
            L = rng.uniform(0.4, 0.7)
            H = Hmax * rng.uniform(0.6, 1.0) * (0.55 if ripe else 1.0)
            pts = [np.array([x, y, -0.01])]
            for k in range(1, 5):
                t = k / 4
                pts.append(np.array([x + d[0] * L * t + rng.normal(0, 0.03), y + d[1] * L * t + rng.normal(0, 0.03),
                                     H * math.sin(math.pi * min(1.0, t * 0.9)) * rng.uniform(0.7, 1.0) + 0.02]))
            loft(m, pts, [0.003] * 5, 3, slot, 0.0, H, var)
            for p0 in pts[1:]:
                if ripe and rng.uniform() < 0.5:
                    e = np.array([rng.normal(), rng.normal(), -0.6])
                    e /= np.linalg.norm(e)
                    loft(m, [p0, p0 + e * 0.035, p0 + e * 0.065], [0.004, 0.006, 0.002], (4, 3)[lod], slot, 1.0, H, var)
                    continue
                for s in (-1, 1):
                    e = np.cross(d, (0, 0, 1)) * s + np.array([0, 0, 0.3])
                    e /= np.linalg.norm(e)
                    ribbon(m, [p0, p0 + e * 0.025, p0 + e * 0.045], [0.004, 0.02, 0.0], d, slot, 0.0, H, var)
                if stage == "Crecido" and lod == 0 and rng.uniform() < 0.35:
                    ribbon(m, [p0, p0 + np.array([0, 0, 0.02])], [0.014, 0.008], d, flower, 1.0, H, var)
                elif lod == 0 and rng.uniform() < 0.4:     # tendril
                    e = d + np.array([0, 0, 0.8])
                    ribbon(m, arc(p0, e, 0.06, 1.2, 3), [0.002, 0.002, 0.0015, 0.0], np.cross(d, (0, 0, 1)), slot,
                           0.0, H, var)


def weeds(m, rng, n, lod, scale=1.0):
    """Weeds of the field and the stubble: little rosettes and blades (slot maleza)."""
    for _ in range(int(n * (1.0, 0.4, 0.0)[lod])):
        x, y = rng.uniform(-TILE / 2 + 0.05, TILE / 2 - 0.05, 2)
        var = rng.uniform(0.2, 0.8)
        for _k in range(rng.integers(3, 6)):
            d, _ = horiz(rng)
            L = rng.uniform(0.04, 0.12) * scale
            ribbon(m, arc((x, y, 0.0), d + np.array([0, 0, 0.6]), L, 0.5, 2), [0.01, 0.012, 0.0],
                   np.cross(d, (0, 0, 1)), "maleza", 0.0, 0.2, var)


def pulled_heap(m, rng, cx, cy, sp, lod):
    """Pulled bean or pea plants laid in a small heap to dry (Segado of the legumes)."""
    slot = "cultivo_" + sp
    n = (26, 10, 0)[lod]
    for _ in range(n):
        var = rng.uniform(0.2, 0.8)
        d, _ = horiz(rng)
        L = rng.uniform(0.35, 0.7)
        c = np.array([cx, cy, 0.0]) + np.append(rng.normal(0, 0.12, 2), 0.0)
        r = np.linalg.norm(c[:2] - (cx, cy))
        z = max(0.02, 0.28 - r * 0.8) + rng.uniform(0, 0.06)
        p0 = c - d * L / 2 + np.array([0, 0, z * 0.6])
        p1 = c + d * L / 2 + np.array([0, 0, z])
        loft(m, [p0, (p0 + p1) / 2 + np.array([0, 0, 0.03]), p1], [0.005, 0.005, 0.003], 3, slot, 0.0, 0.5, var)
        if lod == 0:
            for t in (0.4, 0.7):
                q = p0 + (p1 - p0) * t
                e = np.cross(d, (0, 0, 1)) * rng.choice([-1, 1]) + np.array([0, 0, -0.3])
                loft(m, [q, q + e * 0.04, q + e * 0.075], [0.005, 0.007, 0.002], 3, slot, 1.0, 0.5, var)
    if lod == 2:
        cj.lump_cap(m, 0.35, 0.25, 2, 8, slot, rng, lambda t: (0.3, 0.0, 0.5), noise=0.2, centre=(cx, cy))


# ------------------------------------------------------------------------------------ the tiles
DENSITY = {  # tufts (or plants) per tile at LOD0 by group and stage
    "cereal": {"Brote": 110, "Crecido": 100, "Maduro": 100, "Segado": 90, "Rastrojo": 70},
    "mijo": {"Brote": 90, "Crecido": 56, "Maduro": 56, "Segado": 50, "Rastrojo": 30},
    "legumbre": {"Brote": 60, "Crecido": 44, "Maduro": 44, "Segado": 0, "Rastrojo": 14},
}
BUILDER = {"cereal": cereal_plant, "mijo": millet_plant, "legumbre": legume_plant}
CANOPY = {  # height of the LOD2 sheet as a share of the crop height, by stage
    "Brote": 0.0, "Crecido": 0.75, "Maduro": 0.8, "Segado": 0.0, "Rastrojo": 0.0}


def canopy(m, h, sp, lod_rng):
    """LOD2: a gently undulating sheet at the height of the crop, periodic across the tile edges, and a skirt down
    to the ground on the four sides (inside a field the skirts are hidden by the next tile)."""
    slot = "cultivo_" + sp
    n = 4
    ph = lod_rng.uniform(0, 2 * math.pi, 2)

    def zs(x, y):
        return max(0.02, h * (1 + 0.08 * math.sin(2 * math.pi * x / TILE * 2 + ph[0]) * math.sin(2 * math.pi * y / TILE + ph[1])))

    def P(i, j):
        x, y = -TILE / 2 + TILE * i / n, -TILE / 2 + TILE * j / n
        return np.array([x, y, zs(x, y)])
    m.grid(P, n, n, slot, lambda i, j: (TILE * i / n, TILE * j / n), lambda i, j: (0.4, min(1.0, h / HREF)),
           lambda i, j: (0.25, 0.0, 0.5 + 0.2 * math.sin(i * 1.7 + j)))
    for k in range(4):
        a = k * math.pi / 2
        c, s = math.cos(a), math.sin(a)

        def S(i, j, c=c, s=s):
            u = -TILE / 2 + TILE * i / n
            x, y = c * TILE / 2 - s * u, s * TILE / 2 + c * u
            return np.array([x, y, zs(x, y) * j])
        m.grid(S, n, 1, slot, lambda i, j: (TILE * i / n, h * j), lambda i, j: (0.0, j * h / HREF),
               lambda i, j: (0.6 * (1 - j), 0.3 * (1 - j), 0.5))


def soil_tile(lod, rng, kind):
    """Cavada: clods turned by the hoe, scattered and tilted (no furrows); Sembrada: the clods broken and the seed
    raked in, small crumbs and a few stones; the parcel mesh under it carries the colour."""
    m = cj.Mesh()
    n = {"Cavada": (70, 26, 6), "Sembrada": (40, 14, 4)}[kind][lod]
    big = 1.0 if kind == "Cavada" else 0.45
    for (x, y) in scatter(rng, n, 0.08):
        r = rng.uniform(0.04, 0.11) * big
        flat = rng.uniform(0.45, 0.8)
        cj.blob(m, (x, y, r * flat * 0.2), (r * rng.uniform(1.0, 1.6), r, r * flat), "tierra_labor", rng,
                sub=(1, 0, 0)[lod], rough=0.35, col=(0.4, 0.0, rng.uniform(0.2, 0.8)))
    if lod < 2 and kind == "Sembrada":
        for (x, y) in scatter(rng, (6, 2)[lod], 0.1):
            cj.stone_block(m, (x, y, 0.01), (rng.uniform(0.05, 0.12), rng.uniform(0.04, 0.08), 0.04), rng,
                           (0.3, 0.1, 0.5))
    weeds(m, rng, 3 if kind == "Cavada" else 1, lod)
    # a ground sheet under everything at LOD2, so the far tile keeps the colour of the soil
    if lod == 2:
        m.grid(lambda i, j: np.array([-TILE / 2 + TILE * i, -TILE / 2 + TILE * j, 0.01]), 1, 1, "tierra_labor",
               lambda i, j: (TILE * i, TILE * j), None, lambda i, j: (0.3, 0.0, 0.5))
    return m


def crop_tile(sp, stage):
    c = CROPS[sp]
    group = c["group"]

    def build(lod, rng):
        m = cj.Mesh()
        if lod == 2:
            h = CANOPY[stage] * np.mean(c["H"])
            if h > 0:
                canopy(m, h, sp, rng)
            else:
                # low states: a few tufts in LOD2 too, enough for the colour at a distance
                for (x, y) in scatter(rng, 10, 0.1):
                    BUILDER[group](m, rng, x, y, sp, stage, 1)
                if not m.f:
                    m.grid(lambda i, j: np.array([-0.3 + 0.6 * i, -0.3 + 0.6 * j, 0.01]), 1, 1, "tierra_labor",
                           lambda i, j: (i, j), None, lambda i, j: (0.3, 0.0, 0.5))
            return m
        n = DENSITY[group][stage]
        n = int(n * (1.0, 0.45)[lod])
        for (x, y) in scatter(rng, n):
            BUILDER[group](m, rng, x, y, sp, stage, lod)
        if group == "legumbre" and stage == "Segado":
            pulled_heap(m, rng, rng.uniform(-0.4, 0.4), rng.uniform(-0.4, 0.4), sp, lod)
            weeds(m, rng, 4, lod)
        if stage == "Rastrojo":
            weeds(m, rng, 10, lod)
        elif stage in ("Crecido", "Maduro"):
            weeds(m, rng, 3, lod, 1.5)
        return m
    return build


def sheaf(m, rng, centre, axis, sp, lod, length=None):
    """A sheaf (gavilla) of cereal bound with a twist of straw: the butts cut square-ish with the sickle, the ears
    together at the other end."""
    c = CROPS[sp]
    slot = "cultivo_" + sp
    axis = np.asarray(axis, float)
    axis /= np.linalg.norm(axis)
    a, b = cj.frame_of(axis)
    L = length or np.mean(c["H"]) * 0.85
    butt = np.asarray(centre, float) - axis * L / 2
    var = rng.uniform(0.2, 0.8)
    n = (36, 12, 0)[lod]
    for _ in range(n):
        ang = rng.uniform(0, 2 * math.pi)
        rr = 0.07 * math.sqrt(rng.uniform(0, 1))
        sd = a * math.cos(ang) + b * math.sin(ang)
        p0 = butt + sd * rr * 1.2 + axis * rng.uniform(-0.03, 0.03)
        p1 = butt + sd * rr * 0.55 + axis * L * 0.4
        p2 = butt + sd * (rr * 1.6 + 0.02) + axis * L * rng.uniform(0.92, 1.05)
        loft(m, [p0, p1, p2], [0.004, 0.004, 0.003], 3, slot, 0.0, 1.0, var)
        if lod == 0 and rng.uniform() < 0.6:
            e = p2 + (axis + sd * 0.3) * c["ear"][0]
            loft(m, [p2, (p2 + e) / 2, e], [c["ear"][2] * 0.7, c["ear"][2], c["ear"][2] * 0.4], 3, slot, 1.0, 1.0, var)
    if lod == 2:
        loft(m, [butt, butt + axis * L * 0.4, butt + axis * L], [0.08, 0.05, 0.1], 6, slot, 0.5, 1.0, var)
    band = butt + axis * L * 0.42
    loft(m, [band - axis * 0.02, band + axis * 0.02], [0.06, 0.06], (8, 6, 4)[lod], slot, 0.0, 1.0, 0.1)


def sheaf_piece(sp):
    def build(lod, rng):
        m = cj.Mesh()
        sheaf(m, rng, (0, 0, 0.08), (1, 0, 0.05), sp, lod)
        return m
    return build


def stook_piece(sp):
    """Sheaves stood up in a stook (5-6 leaning together, ears up) to dry on the field before the threshing floor."""
    def build(lod, rng):
        m = cj.Mesh()
        L = np.mean(CROPS[sp]["H"]) * 0.85
        k = rng.integers(5, 7)
        for i in range(k):
            a = 2 * math.pi * i / k + rng.normal(0, 0.15)
            foot = np.array([math.cos(a) * 0.28, math.sin(a) * 0.28, 0.0])
            top = np.array([math.cos(a) * 0.05, math.sin(a) * 0.05, L * 0.95])
            sheaf(m, rng, (foot + top) / 2, top - foot, sp, lod, length=L)
        return m
    return build


# ---------------------------------------------------------------------------------- boundaries
def stone_line(lod, rng, length=2.0):
    """Linde de piedra: the stones picked from the field thrown along its edge, a loose low line (0.3-0.5 m),
    with grass and brambles growing in it; never a built wall."""
    m = cj.Mesh()
    n = (16, 8, 0)[lod]
    for k in range(n):
        x = -length / 2 + length * (k + rng.uniform(0, 1)) / n
        sz = rng.uniform(0.15, 0.34)
        size = (sz * rng.uniform(1.0, 1.7), sz * rng.uniform(0.7, 1.0), sz * rng.uniform(0.5, 0.8))
        y = rng.normal(0, 0.12)
        z = size[2] * 0.3 + (0.12 if rng.uniform() < 0.3 else 0.0)
        cj.stone_block(m, (x, y, z), size, rng, (0.4, 0.15, rng.uniform(0.2, 0.8)), tilt=rng.normal(0, 0.25))
    cj.lump_cap(m, 0.55, 0.22 if lod < 2 else 0.35, (3, 2, 2)[lod], (10, 8, 6)[lod], "piedra", rng,
                lambda t: (0.5 - 0.3 * t, 0.2, 0.5), noise=0.2)
    # stretch the core along X (lump_cap is round)
    for i in range(len(m.v) - ((3, 2, 2)[lod] * (10, 8, 6)[lod] + 1), len(m.v)):
        m.v[i][0] *= length / 1.1
        m.v[i][1] *= 0.55
    if lod < 2:
        for _ in range((10, 4)[lod]):
            x = rng.uniform(-length / 2, length / 2)
            d, _ = horiz(rng)
            ribbon(m, arc((x, rng.normal(0, 0.25), 0.0), d * 0.5 + np.array([0, 0, 1.0]), rng.uniform(0.15, 0.3), 0.5, 2),
                   [0.012, 0.01, 0.0], np.cross(d, (0, 0, 1)), "maleza", 0.0, 0.4, 0.5)
    return m


def brush_line(lod, rng, length=2.0):
    """Linde de ramas: a dead hedge like the pen's (cabanas_juego.dead_hedge_path), against the cattle."""
    return cj.dead_hedge_path([(-length / 2, 0.0), (length / 2, 0.0)], lod, rng)


# ------------------------------------------------------------------------------------- parcels
def rasterise(poly, xs, ys):
    """Even-odd point in polygon for the grid xs x ys (centres)."""
    X, Y = np.meshgrid(xs, ys)
    inside = np.zeros(X.shape, bool)
    P = np.asarray(poly, float)
    for (x0, y0), (x1, y1) in zip(P, np.roll(P, -1, axis=0)):
        cond = (y0 > Y) != (y1 > Y)
        with np.errstate(divide="ignore", invalid="ignore"):
            xi = x0 + (Y - y0) * (x1 - x0) / (y1 - y0)
        inside ^= cond & (X < xi)
    return inside


def blur(a, sigma):
    r = int(3 * sigma)
    k = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma) ** 2)
    k /= k.sum()
    a = np.apply_along_axis(lambda v: np.convolve(np.pad(v, r, mode="edge"), k, mode="valid"), 0, a)
    return np.apply_along_axis(lambda v: np.convolve(np.pad(v, r, mode="edge"), k, mode="valid"), 1, a)


def kmeans(P, k, rng, iters=25):
    c = [P[rng.integers(len(P))]]
    for _ in range(1, k):
        d = np.min([((P - q) ** 2).sum(1) for q in c], axis=0)
        c.append(P[int(np.argmax(d))])
    c = np.array(c, float)
    for _ in range(iters):
        lab = np.argmin(((P[:, None, :] - c[None]) ** 2).sum(2), axis=1)
        c = np.array([P[lab == i].mean(0) if np.any(lab == i) else c[i] for i in range(k)])
    return lab, c


LINDE_BY_SITE = {  # outer edge, between house fields; between the parcels of one house, a grass strip (lindero)
    "agra_de_abajo": ("ramas", "piedra"),
    "ladera_del_sol": ("piedra", "piedra"),
    "veiga_del_rio": ("ramas", "lindero"),
}


def load_sites():
    lt = json.load(open(os.path.join(ROOT, "data", "lugares_terreno.json"), encoding="utf-8"))["registros"]
    zn = json.load(open(os.path.join(ROOT, "data", "zonas.json"), encoding="utf-8"))["registros"]
    field_ha = [r["valor"] for r in zn if r.get("id") == "hectareas_campo_casa"][0]
    ha = {r["id"]: r["hectareas"] for r in zn if r.get("tipo") == "sitio"}
    out = []
    for r in lt:
        if r["tipo"] == "sitio" and r["lugar"] == "campos":
            n = max(1, min(64, int(ha[r["id"]] / field_ha)))      # ZonesSystem::fields_fit
            out.append(dict(id=r["id"], area=r["area"], holes=r.get("huecos", []), fields=n, field_ha=field_ha))
    return out


def partition(site, seed):
    """Label raster (1 m) of the site: -1 outside, -2 boundary strip, else field*4 + parcel. Wavy edges come from
    a smooth warp of the coordinates (about 6 m) before the k-means."""
    rng = np.random.default_rng(seed)
    P = np.asarray(site["area"], float)
    x0, y0 = P.min(0) - 4
    x1, y1 = P.max(0) + 4
    xs = np.arange(x0, x1, 1.0) + 0.5
    ys = np.arange(y0, y1, 1.0) + 0.5
    inside = rasterise(P, xs, ys)
    for h in site["holes"]:
        inside &= ~rasterise(h, xs, ys)
    inside = blur(inside.astype(float), 3.0) > 0.5          # round the 8 m steps of the site grid
    X, Y = np.meshgrid(xs, ys)
    wx = blur(rng.normal(0, 1, X.shape), 9.0)
    wy = blur(rng.normal(0, 1, X.shape), 9.0)
    wx *= 6.0 / (wx.std() + 1e-9)
    wy *= 6.0 / (wy.std() + 1e-9)
    WX, WY = X + wx, Y + wy
    idx = np.argwhere(inside)
    pts = np.stack([WX[inside], WY[inside]], 1)
    lab_f, _ = kmeans(pts, site["fields"], rng)
    label = np.full(X.shape, -1, int)
    parts = []
    for f in range(site["fields"]):
        sel = lab_f == f
        area = sel.sum() / 1e4
        k = int(np.clip(round(area / 0.3), 2, 3))
        lab_p, _ = kmeans(pts[sel], k, rng)
        cells = idx[sel]
        label[cells[:, 0], cells[:, 1]] = f * 4 + lab_p
        parts.append(k)
    return xs, ys, label, parts


def parcel_field(label, lab):
    """Smoothed indicator - 0.5 of one parcel, shrunk by the boundary strip (about 0.8 m each side)."""
    return blur((label == lab).astype(float), 1.2) - 0.72


def interp(F, xs, ys, x, y):
    fi = (x - xs[0]) / (xs[1] - xs[0])
    fj = (y - ys[0]) / (ys[1] - ys[0])
    i = np.clip(np.floor(fi).astype(int), 0, len(xs) - 2)
    j = np.clip(np.floor(fj).astype(int), 0, len(ys) - 2)
    u, v = np.clip(fi - i, 0, 1), np.clip(fj - j, 0, 1)
    return (F[j, i] * (1 - u) * (1 - v) + F[j, i + 1] * u * (1 - v) + F[j + 1, i] * (1 - u) * v + F[j + 1, i + 1] * u * v)


def clip_tri(tri, f):
    """The part of a triangle where the linear field f >= 0 (marching triangles)."""
    out = []
    for k in range(3):
        a, b = tri[k], tri[(k + 1) % 3]
        fa, fb = f[k], f[(k + 1) % 3]
        if fa >= 0:
            out.append(a)
        if (fa >= 0) != (fb >= 0):
            t = fa / (fa - fb)
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    return out


class Ground:
    def __init__(self):
        import relieve_castrolandin as rc
        self.r = rc.Relief(variant="ano1")

    def z(self, x, y):
        return self.r.height_at_cm(x * 100.0, -y * 100.0) / 100.0


def parcel_mesh(F, xs, ys, ground, origin, step):
    """Draped surface of one parcel on a grid of `step` m aligned with the relief (origin the croa centre), each
    square split along the relief's own diagonal (south-west to north-east corner), clipped to F >= 0."""
    m = cj.Mesh()
    sel = F > -0.4
    jj, ii = np.nonzero(sel)
    gx0 = math.floor(xs[ii.min()] / step) * step - step
    gx1 = math.ceil(xs[ii.max()] / step) * step + step
    gy0 = math.floor(ys[jj.min()] / step) * step - step
    gy1 = math.ceil(ys[jj.max()] / step) * step + step
    keyed = {}
    ox, oy, oz = origin

    def vid(p):
        key = (round(p[0], 3), round(p[1], 3))
        if key not in keyed:
            z = ground.z(p[0], p[1]) + LIFT
            keyed[key] = m.vert((p[0] - ox, p[1] - oy, z - oz), (0.3, 0.0, 0.5))
        return keyed[key]
    gx = np.arange(gx0, gx1 + 1e-6, step)
    gy = np.arange(gy0, gy1 + 1e-6, step)
    GX, GY = np.meshgrid(gx, gy)
    FG = interp(F, xs, ys, GX, GY)
    for j in range(len(gy) - 1):
        for i in range(len(gx) - 1):
            f4 = (FG[j, i], FG[j, i + 1], FG[j + 1, i + 1], FG[j + 1, i])
            if max(f4) < 0:
                continue
            c = [(gx[i], gy[j]), (gx[i + 1], gy[j]), (gx[i + 1], gy[j + 1]), (gx[i], gy[j + 1])]
            for tri in ((0, 1, 2), (0, 2, 3)):
                poly = clip_tri([c[t] for t in tri], [f4[t] for t in tri])
                if len(poly) < 3:
                    continue
                ids = [vid(p) for p in poly]
                for k in range(1, len(poly) - 1):
                    q = [0, k, k + 1]
                    m.face([ids[t] for t in q], "tierra_labor", [(poly[t][0], poly[t][1]) for t in q],
                           [(0.0, 0.0)] * 3)
    return m


def contours(F, xs, ys):
    """Closed (or border-cut) polylines of the 0 contour of F: marching-squares segments chained end to end."""
    segs = []
    for j in range(len(ys) - 1):
        for i in range(len(xs) - 1):
            c = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            f = [F[j, i], F[j, i + 1], F[j + 1, i + 1], F[j + 1, i]]
            cr = []
            for k in range(4):
                fa, fb = f[k], f[(k + 1) % 4]
                if (fa >= 0) != (fb >= 0):
                    a, b = c[k], c[(k + 1) % 4]
                    cr.append(((min(a, b), max(a, b)), fa / (fa - fb) if a < b else fb / (fb - fa)))
            for q in range(0, len(cr) - 1, 2):
                segs.append((cr[q], cr[q + 1]))
    nbr = {}
    for a, b in segs:
        nbr.setdefault(a[0], []).append((b[0], b))
        nbr.setdefault(b[0], []).append((a[0], a))
    pos = {}
    for a, b in segs:
        for e, t in (a, b):
            (i0, j0), (i1, j1) = e
            pos[e] = np.array([xs[i0] + (xs[i1] - xs[i0]) * t, ys[j0] + (ys[j1] - ys[j0]) * t])
    used, lines = set(), []
    for start in list(nbr):
        if start in used:
            continue
        line, cur, prev = [start], start, None
        used.add(start)
        while True:
            nxt = [e for e, _ in nbr[cur] if e != prev and e not in used]
            if not nxt:
                break
            prev, cur = cur, nxt[0]
            used.add(cur)
            line.append(cur)
        lines.append(np.array([pos[e] for e in line]))
    return lines


def resample(line, spacing, closed=True):
    """(point, unit tangent) every `spacing` m along a polyline."""
    pts = np.vstack([line, line[:1]]) if closed else line
    seg = np.diff(pts, axis=0)
    L = np.linalg.norm(seg, axis=1)
    keep = L > 1e-9
    pts = np.vstack([pts[:1], pts[1:][keep]])
    seg, L = seg[keep], L[keep]
    cum = np.concatenate([[0], np.cumsum(L)])
    out = []
    s = spacing / 2
    while s < cum[-1]:
        k = min(int(np.searchsorted(cum, s, side="right") - 1), len(seg) - 1)
        d = seg[k] / L[k]
        out.append((pts[k] + d * (s - cum[k]), d))
        s += spacing
    return out


def contour_points(F, xs, ys, spacing=2.0):
    """Points every `spacing` m along the 0 contour of F, each with its tangent."""
    out = []
    for line in contours(F, xs, ys):
        if len(line) >= 3:
            out += resample(line, spacing)
    return out


def outline_cm(F, xs, ys, spacing=3.0):
    """The longest contour of F as a polygon in Unreal cm (X, Y = -north), a vertex every `spacing` m."""
    line = max(contours(F, xs, ys), key=len)
    return [(round(float(p[0]) * 100), round(-float(p[1]) * 100)) for p, _d in resample(line, spacing)]


def build_parcels(ground):
    sites = load_sites()
    parcels, lindes = [], []
    for si, site in enumerate(sites):
        xs, ys, label, parts = partition(site, 7100 + si)
        house_of = lambda lab: lab // 4 if lab >= 0 else -1  # noqa: E731
        fields = {}
        for f in range(site["fields"]):
            for p in range(parts[f]):
                lab = f * 4 + p
                F = parcel_field(label, lab)
                if F.max() <= 0:
                    continue
                area = float((F >= 0).sum()) / 1e4
                jj, ii = np.nonzero(F >= 0)
                cx, cy = float(xs[ii].mean()), float(ys[jj].mean())
                cz = ground.z(cx, cy)
                pid = "%s_c%d_p%d" % (site["id"], f + 1, p + 1)
                meshes = [parcel_mesh(F, xs, ys, ground, (cx, cy, cz), s) for s in (GRID, 2 * GRID, 4 * GRID)]
                # the outline in Unreal cm, simplified to every 2 m, for the game's fill and the zone drawing
                outline = outline_cm(F, xs, ys)
                parcels.append(dict(id=pid, sitio=site["id"], campo=f + 1, parte=p + 1, hectareas=round(area, 3),
                                    centro=(cx, cy, cz), meshes=meshes, contorno_cm=outline))
                fields.setdefault(f, []).append(pid)
        # boundaries: walk the contour of "inside a parcel" and classify each point by what is on each side
        outer_kind, inner_kind = LINDE_BY_SITE.get(site["id"], ("piedra", "piedra"))
        any_parcel = blur((label >= 0).astype(float), 1.2) - 0.5
        pts = contour_points(any_parcel, xs, ys, 2.0)
        inner = []
        for f in range(site["fields"]):
            inner += contour_points(blur((label // 4 == f).astype(float) * (label >= 0), 1.2) - 0.5, xs, ys, 2.0)
        seen = []
        gap_rng = np.random.default_rng(7200 + si)
        for kind, group in ((outer_kind, pts), (inner_kind, inner)):
            if kind == "lindero":
                continue
            for p, d in group:
                n = np.array([-d[1], d[0]])
                a = interp(label.astype(float), xs, ys, *(p + n * 2.0))
                b = interp(label.astype(float), xs, ys, *(p - n * 2.0))
                la, lb = int(round(a)), int(round(b))
                is_outer = (la < 0) != (lb < 0)
                if kind == inner_kind and group is inner and (is_outer or house_of(la) == house_of(lb)):
                    continue
                if any(np.hypot(*(p - q)) < 1.4 for q in seen):
                    continue
                seen.append(p)
                if kind == "piedra" and gap_rng.uniform() < 0.15:   # loose stones: a gap here and there
                    continue
                houses = sorted(set(house_of(v) + 1 for v in (la, lb) if v >= 0))
                yaw = math.degrees(math.atan2(-d[1], d[0]))      # Unreal yaw (Y south)
                lindes.append(dict(pieza="SM_Linde_Piedra" if kind == "piedra" else "SM_Linde_Ramas",
                                   sitio=site["id"], x_cm=round(float(p[0]) * 100), y_cm=round(-float(p[1]) * 100),
                                   z_cm=round(ground.z(*p) * 100), yaw=round(yaw, 1), campos=houses))
    return parcels, lindes


# ------------------------------------------------------------------------------------ catalogue
def piece(name, build, kind, ficha, certeza, estado=None, especie=None, extra=None):
    return dict(name=name, build=build, kind=kind, ficha=ficha, certeza=certeza, estado=estado, especie=especie,
                extra=extra or {})


STATE_TEXT = {
    "Brote": "brote: hojas de 5-15 cm repartidas a voleo, sin filas",
    "Crecido": "crecido: verde, a toda altura (las habas y los guisantes, en flor)",
    "Maduro": "maduro: espiga, panícula o vaina madura; la cebada cabecea",
    "Segado": "segado",
    "Rastrojo": "rastrojo: lo que queda tras la siega, con hierbas; el ganado entra en él",
}
SEGADO_TEXT = {
    "cereal": "segado con hoz: rastrojo alto y paja suelta; las gavillas van aparte (SM_Gavilla_*, SM_Gavillas_*)",
    "mijo": "cosechado panoja a panoja (Plinio XVIII 297: las Galias, con peine de mano): las cañas quedan en pie",
    "legumbre": "arrancado: las plantas enteras en montoncillos a secar sobre el campo",
}


def catalogue():
    out = []
    for kind in ("Cavada", "Sembrada"):
        out.append(piece("SM_Campo_%s" % kind, lambda lod, rng, k=kind: soil_tile(lod, rng, k), "campo_suelo",
                         ("Tierra cavada con azada: terrones vueltos sin orden, sin surcos de arado (R9)" if kind == "Cavada"
                          else "Tierra sembrada: terrones deshechos y la simiente tapada a mano; alguna piedra") +
                         ". Losa de 2 x 2 m para rellenar la parcela.", "reconstruccion", estado=kind.lower()))
    for sp, c in CROPS.items():
        for st in STATES:
            text = STATE_TEXT[st] if st != "Segado" else SEGADO_TEXT[c["group"]]
            cert = "reconstruccion"
            if st == "Segado" and c["group"] == "mijo":
                cert = "reconstruccion (Plinio lo dice de las Galias, no del Noroeste)"
            out.append(piece("SM_%s_%s" % (sp.capitalize() if sp != "trigo_desnudo" else "TrigoDesnudo", st),
                             crop_tile(sp, st), "cultivo",
                             "%s (%s), %s. Losa de 2 x 2 m." % (c["name"], c["sci"], text), cert, estado=st.lower(),
                             especie=sp, extra={"madurez": MADUREZ[st], "cubierta_suelo": CUBIERTA[st]}))
        if c["group"] == "cereal":
            nm = sp.capitalize() if sp != "trigo_desnudo" else "TrigoDesnudo"
            out.append(piece("SM_Gavilla_%s" % nm, sheaf_piece(sp), "gavilla",
                             "Gavilla de %s atada con un vencejo de la misma paja, tumbada." % c["name"].lower(),
                             "reconstruccion", estado="segado", especie=sp, extra={"madurez": 0.8}))
            out.append(piece("SM_Gavillas_%s" % nm, stook_piece(sp), "gavilla",
                             "Gavillas de %s en pie, apoyadas unas en otras con la espiga arriba, a secar antes de la era. "
                             "Una cada 150-200 m² del campo segado." % c["name"].lower(), "reconstruccion",
                             estado="segado", especie=sp, extra={"madurez": 0.8}))
    out.append(piece("SM_Linde_Piedra", stone_line, "linde",
                     "Linde de piedra suelta: las piedras sacadas del campo echadas en hilera baja (0,3-0,5 m) con hierba; "
                     "nunca un muro. Tramo de 2 m a lo largo de X.", "reconstruccion"))
    out.append(piece("SM_Linde_Ramas", brush_line, "linde",
                     "Linde de ramas: seto muerto de estacas y ramaje contra el ganado (el seto vivo de espino, zarza "
                     "y saúco lo ponen las reglas de la vegetación, borde_campo). Tramo de 2 m a lo largo de X.",
                     "reconstruccion"))
    return out


def build_all():
    out = []
    for p in catalogue():
        meshes = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]
        out.append((p, meshes))
    return out


def entry_lods(name, meshes, mats):
    import bpy
    lods = []
    for lod, m in zip(LODS, meshes):
        ob = cj.to_blender("%s_LOD%d" % (name, lod), m, mats)
        fname = "%s_LOD%d.fbx" % (name, lod)
        me = ob.data
        me.calc_loop_triangles()
        co = np.array([v.co[:] for v in me.vertices])
        lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
        cj.export_fbx(ob, os.path.join(OUT_DIR, fname))
        lods.append({
            "archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
            "slots": [mt.name for mt in me.materials],
            "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]],
            "caja_unreal_cm": [[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                               [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)]]})
        bpy.data.objects.remove(ob)
    return lods


def write_all(built, parcels, lindes):
    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        if f.endswith(".fbx"):
            os.remove(os.path.join(OUT_DIR, f))
    cj.reset_scene()
    mats = cj.materials()
    used = set(s for _p, ms in built for m in ms for s in m.slot) | {"tierra_labor"}
    used = sorted(used, key=list(cj.SLOTS).index)
    manifest = {
        "que": "Campos para Unreal (U3, criterio 4): cultivos de data/cultivos.json en cada estado, tierra cavada y "
               "sembrada, gavillas, lindes y las parcelas de Castrolandín. Generado por tools/render/campos_juego.py.",
        "certeza": "reconstruccion; consenso solo la lista de cultivos (data/cultivos.json) y la siega a mano con hoz "
                   "(Varrón I 50; trabajo-tiempos-y-rendimientos.md §3.1); ver «certeza» de cada pieza",
        "fuentes": "data/cultivos.json; docs/arte/biblia-visual.md 3.1-3.2; docs/historia/04-hierro-castreno/"
                   "economia-dieta-y-calendario.md y trabajo-tiempos-y-rendimientos.md §3.1; data/lugares_terreno.json "
                   "y data/zonas.json (sitios y hectareas_campo_casa); relieve del año 1 (IGN MDT05, CC BY 4.0)",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Unreal invierte la Y (caja_unreal_cm). "
                    "Colocación en el marco del nivel Primera: X este, Y sur, Z altitud real, origen en el centro de "
                    "la croa.",
        "canales": {"UV_Metros": "UV0, metros de la superficie",
                    "UV_Avance": "UV1 de los cultivos: u = parte (0 tallo y hoja, 1 espiga, panícula, vaina o flor: "
                                 "maduran antes), v = altura sobre el suelo / 1,5 m",
                    "Canales": "color de vértice lineal: R oclusión (abajo), G barro salpicado, B variación de planta"},
        "slots": {s: cj.SLOTS[s][0] for s in used},
        "maestro_cultivo": {
            "material": "M_Lethes_Cultivo (dos caras, opaco)",
            "parametros": {"Madurez": "0 verde, 0,6 maduro, 1 paja seca; la capa de juego lo da desde el núcleo "
                                      "(días desde la siembra y la siega de esa parcela); valores de cada estado en "
                                      "«madurez» de cada pieza",
                           "Lluvia": "0-1, el tiempo del día (weather.hpp): más oscuro y más brillante",
                           "Cubierta": "0-1: cuánto toma el color del cultivo; 1 en las plantas (por defecto); en la "
                                       "tierra de la parcela, «cubierta_suelo» del estado sembrado en ella (de lejos, la "
                                       "parcela se ve del color de su cultivo)",
                           "ColorSuelo": "el color de la tierra (en las plantas no cuenta)",
                           "ColorVerde, ColorMaduro, ColorSeco": "de cada especie (colores_cultivo)"},
            "formula": "t = saturar(Madurez * 1,3 - 0,3 + 0,25 * UV1.u - 0,2 * (1 - UV1.v) + 0,3 * (B - 0,5)); "
                       "color = t < 0,6 ? mezcla(Verde, Maduro, t / 0,6) : mezcla(Maduro, Seco, (t - 0,6) / 0,4); "
                       "color = mezcla(ColorSuelo, color, Cubierta * (0,75 + 0,5 * (B - 0,5))); color *= (1 - 0,6 R) * "
                       "(1 - 0,35 Lluvia); barro por G; aspereza = mezcla(Aspereza, 0,35, Lluvia). En la parcela, la "
                       "capa de juego hace una instancia dinámica con los tres colores de la especie sembrada",
            "colores_cultivo": {s: {"verde": list(c[0]), "maduro": list(c[1]), "seco": list(c[2])}
                                for s, c in MASTER_COLOURS.items() if s in used},
        },
        "lod_pantalla": list(LOD_SCREEN),
        "lod_pantalla_nota": "Losas y gavillas: con los tamaños de pantalla de las cabañas (1; 0,35; 0,12) una losa de 2 m "
                             "pasaría a la lámina del LOD2 a unos 12 m de la cámara; con (1; 0,06; 0,025), una losa de cereal "
                             "maduro pasa al LOD1 a unos 50 m y a la lámina del LOD2 a unos 120 m (campo de visión de 90°, "
                             "16:9). Con los de antes (1; 0,02; 0,01) la vista de salida de Primera sumaba hasta 16 M de "
                             "triángulos solo en campos; con estos, 0,75 M (tools/render/presupuesto_vista.py, 25-12). El "
                             "salto de LOD se juzga en el PC del hermano (tareas-pc.md §9). Las parcelas y las lindes pueden "
                             "usar los de las cabañas.",
        "losas": "Cultivo y suelo: losas de 2 x 2 m (pivote en el centro, en el suelo). La capa de juego rellena cada "
                 "parcela en una rejilla de 2 m, gira cada losa un múltiplo de 90° al azar y la inclina con el suelo. "
                 "Estados del año: cavada (SM_Campo_Cavada) → sembrada (SM_Campo_Sembrada) → Brote → Crecido → "
                 "Maduro → Segado → Rastrojo; en los cereales, Segado con gavillas en pie (SM_Gavillas_*) una cada "
                 "150-200 m² y alguna tumbada.",
        "nunca": "Ni surcos rectos de arado moderno (se cava con azada; R9 de Iria), ni filas, ni maíz, patata, "
                 "centeno o avena (data/cultivos.json).",
        "parcelas_nota": "Cada sitio de campos de zonas.json, partido en los campos de casa que caben en él "
                         "(hectareas / hectareas_campo_casa, como ZonesSystem::fields_fit) y cada campo de casa en 2 o 3 "
                         "parcelas de 0,2-0,4 ha (biblia 3.1: parcelas pequeñas e irregulares). La capa de juego enseña "
                         "el campo «campo» del sitio cuando el núcleo tiene abierto su zona de campo número «campo» en "
                         "ese sitio, y lo siembra por parcelas (cereal de invierno en las mayores). SM_Parcela_* es la "
                         "tierra de labor ajustada al relieve del año 1 (rejilla de 2 m con la diagonal del relieve; "
                         "3 cm por encima); contorno_cm para rellenarla con las losas. Forma y reparto: reconstrucción.",
        "lindes_nota": "Lindes por sitio (reconstrucción, biblia 3.1: setos, muretes de piedra suelta o vallas de "
                       "ramas): agra_de_abajo, ramas por fuera y piedra entre casas; ladera_del_sol, piedra (ladera "
                       "pedregosa); veiga_del_rio, ramas por fuera (el ganado pasta en la vega) y entre casas solo una "
                       "franja de hierba (tierra de aluvión sin piedra). Entre las parcelas de una casa, franja de "
                       "hierba sin pieza. Un tramo cada 2 m (en la piedra, algún hueco); yaw a lo largo de la linde; «campos», los "
                       "campos de casa del sitio a los que toca: se enseña si alguno está abierto.",
        "parcelas": [],
        "lindes": lindes,
        "piezas": [],
    }
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["kind"], "ficha": p["ficha"], "certeza": p["certeza"],
                 "estado": p["estado"], "especie": p["especie"], "tareas": [], "capa": None, "colision": False}
        entry.update(p["extra"])
        entry["lods"] = entry_lods(p["name"], meshes, mats)
        manifest["piezas"].append(entry)
    for pc in parcels:
        name = "SM_Parcela_" + pc["id"]
        entry = {"nombre": name, "obra": "parcela", "ficha": "Parcela %d del campo %d de %s (%.2f ha): tierra de labor "
                 "sobre el relieve del año 1." % (pc["parte"], pc["campo"], pc["sitio"], pc["hectareas"]),
                 "certeza": "reconstruccion", "tareas": [], "capa": None, "colision": False,
                 "lods": entry_lods(name, pc["meshes"], mats)}
        manifest["piezas"].append(entry)
        cx, cy, cz = pc["centro"]
        manifest["parcelas"].append({"pieza": name, "sitio": pc["sitio"], "campo": pc["campo"], "parte": pc["parte"],
                                     "hectareas": pc["hectareas"], "x_cm": round(cx * 100), "y_cm": round(-cy * 100),
                                     "z_cm": round(cz * 100), "yaw": 0.0, "contorno_cm": pc["contorno_cm"]})
    manifest["colocacion"] = [{"pieza": q["pieza"], "donde": q["sitio"], "x_cm": q["x_cm"], "y_cm": q["y_cm"],
                               "z_cm": q["z_cm"], "yaw": 0.0} for q in manifest["parcelas"]] + \
                             [{"pieza": q["pieza"], "donde": q["sitio"], "x_cm": q["x_cm"], "y_cm": q["y_cm"],
                               "z_cm": q["z_cm"], "yaw": q["yaw"]} for q in lindes]
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


# ------------------------------------------------------------------------------- preview colour
def ripe_colour(slot, madurez, part, v, B, R=0.0, G=0.0, rain=0.0, crop=None, cover=1.0):
    """The formula of M_Lethes_Cultivo (manifest «maestro_cultivo»), for the cloud preview. crop: the species whose
    colours a soil instance takes, with Cubierta = cover."""
    green, ripe, dry = (np.array(c) for c in MASTER_COLOURS.get(crop or slot, (cj.SLOTS[slot][1],) * 3))
    t = np.clip(madurez * 1.3 - 0.3 + 0.25 * part - 0.2 * (1 - v) + 0.3 * (B - 0.5), 0, 1)
    t = t[..., None]
    col = np.where(t < 0.6, green + (ripe - green) * (t / 0.6), ripe + (dry - ripe) * ((t - 0.6) / 0.4))
    if crop is not None:
        soil = np.array(MASTER_COLOURS[slot][0])
        k = (cover * (0.75 + 0.5 * (np.asarray(B) - 0.5)))[..., None]
        col = soil + (col - soil) * k
    col = col * ((1 - 0.6 * R) * (1 - 0.35 * rain))[..., None]
    mud = np.array([0.10, 0.075, 0.05])
    return col * (1 - G[..., None]) + mud * G[..., None]


def corner_colours(m, madurez, rain=0.0, crop=None, cover=0.0):
    """Linear RGB per face corner (flattened in face order) with the formula of M_Lethes_Cultivo for the crop slots
    and base * (1 - 0.6 R) * (0.85 + 0.3 B) for the others (M_Lethes_Canales)."""
    V = np.array(m.col, float)
    vi = np.array([i for f in m.f for i in f])
    uv1 = np.array([uv for face in m.uv1 for uv in face], float)
    slots = np.array([s for f, s in zip(m.f, m.slot) for _ in f])
    out = np.zeros((len(vi), 3))
    for slot in set(m.slot):
        k = slots == slot
        R, G, B = V[vi[k], 0], V[vi[k], 1], V[vi[k], 2]
        if slot in MASTER_COLOURS:
            if slot == "tierra_labor" and crop is not None:
                out[k] = ripe_colour(slot, madurez, uv1[k, 0], np.full(k.sum(), 0.3), B, R, G, rain, crop, cover)
            else:
                out[k] = ripe_colour(slot, madurez, uv1[k, 0], uv1[k, 1], B, R, G, rain)
        else:
            base = np.array(cj.SLOTS[slot][1])
            c = base[None] * ((1 - 0.6 * R) * (0.85 + 0.3 * B))[:, None]
            mud = np.array([0.10, 0.075, 0.05])
            out[k] = c * (1 - G[:, None]) + mud * G[:, None]
    return out


def preview_object(name, m, madurez, rain=0.0, mat_name="previa_campos", crop=None, cover=0.0):
    """A Blender object of a Mesh with the colour of its material baked per corner (attribute «Previa»)."""
    import bpy
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in m.v], [], [tuple(f) for f in m.f])
    cols = corner_colours(m, madurez, rain, crop, cover)
    ca = me.color_attributes.new("Previa", "FLOAT_COLOR", "CORNER")
    ca.data.foreach_set("color", np.concatenate([cols, np.ones((len(cols), 1))], 1).ravel().tolist())
    me.validate(clean_customdata=False)
    mat = bpy.data.materials.get(mat_name)
    if mat is None:
        mat = bpy.data.materials.new(mat_name)
        nt = mat.node_tree
        at = nt.nodes.new("ShaderNodeAttribute")
        at.attribute_name = "Previa"
        bsdf = nt.nodes["Principled BSDF"]
        nt.links.new(at.outputs["Color"], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = 0.8
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def preview(built, samples, threads, res=(2400, 1500), render=True):
    """Sheet: one row per species with its five states (2 x 2 tiles each, LOD0, Madurez of the state), and a back
    row with the soil, the boundaries and a lying sheaf."""
    import bpy
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view
    sc = cj.reset_scene()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = 0.0
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.34, 0.37, 0.42, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.7
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.2
    sun.angle = math.radians(3)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(52), 0, math.radians(-40))
    by = {p["name"]: (p, ms) for p, ms in built}
    marks = []
    soil = cj.Mesh()
    soil.grid(lambda i, j: np.array([-40 + 100 * i, -60 + 100 * j, -0.005]), 1, 1, "tierra_labor", lambda i, j: (i, j),
              None, lambda i, j: (0.25, 0.0, 0.5))
    preview_object("suelo", soil, 0.0)
    colx = [0.0, 5.0, 10.0, 15.0, 20.0]

    def patch(name, x, y, madurez):
        _p, ms = by[name]
        for dx in (-1.0, 1.0):
            for dy in (-1.0, 1.0):
                ob = preview_object("%s_%d%d" % (name, dx, dy), ms[0], madurez)
                ob.location = (x + dx, y + dy, 0)
                ob.rotation_euler[2] = math.radians(90 * ((dx > 0) + 2 * (dy > 0)))
    for r, sp in enumerate(CROPS):
        nm = sp.capitalize() if sp != "trigo_desnudo" else "TrigoDesnudo"
        y = -r * 5.0
        for k, st in enumerate(STATES):
            name = "SM_%s_%s" % (nm, st)
            patch(name, colx[k], y, MADUREZ[st])
            if CROPS[sp]["group"] == "cereal" and st == "Segado":
                ob = preview_object(name + "_g", by["SM_Gavillas_" + nm][1][0], 0.8)
                ob.location = (colx[k] + 0.4, y + 0.3, 0)
        marks.append((CROPS[sp]["name"].split(" (")[0], Vector((-2.2, y, 0.0)), "der"))
    for k, st in enumerate(STATES):
        marks.append((st.lower(), Vector((colx[k], -33.4, 0.0)), "mid"))
    y0 = 6.0
    patch("SM_Campo_Cavada", 0.0, y0, 0.0)
    patch("SM_Campo_Sembrada", 5.0, y0, 0.0)
    marks += [("tierra cavada", Vector((0.0, y0 + 2.6, 0.2)), "mid"), ("sembrada", Vector((5.0, y0 + 2.6, 0.2)), "mid")]
    for k, name in enumerate(("SM_Linde_Piedra", "SM_Linde_Ramas")):
        ob = preview_object(name, by[name][1][0], 0.0)
        ob.location = (10.0 + 5.0 * k, y0, 0)
        marks.append((("linde de piedra", "linde de ramas")[k], Vector((10.0 + 5.0 * k, y0 + 1.6, 0.8)), "mid"))
    ob = preview_object("gav", by["SM_Gavilla_Espelta"][1][0], 0.8)
    ob.location = (20.0, y0, 0)
    marks.append(("gavilla de escanda", Vector((20.0, y0 + 1.6, 0.4)), "mid"))
    cam = bpy.data.cameras.new("cam")
    cam.lens = 50
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector((9.5, -62.0, 30.0))
    target = Vector((9.5, -13.0, -2.0))
    co.rotation_euler = (target - co.location).to_track_quat("-Z", "Y").to_euler()
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "campos_previa.png")
    sc.render.filepath = tmp
    if render:
        bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    out = []
    for label, p, align in marks:
        uv = world_to_camera_view(sc, co, p)
        out.append((label, uv.x, 1 - uv.y, align))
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
    out = Image.new("RGB", (W, H + 140 + 250), (22, 20, 18))
    out.paste(img, (0, 140))
    d = ImageDraw.Draw(out)
    d.text((40, 24), "Campos para el juego · siete cultivos en cada estado del año", font=font("Caladea-Bold", 52),
           fill=(236, 228, 214))
    d.text((40, 88), "Losas de 2 × 2 m (LOD0), cuatro por estado, con el color de M_Lethes_Cultivo según Madurez. "
                     "Blender en la nube, no Unreal; materiales provisionales.", font=font("Caladea-Italic", 28),
           fill=(196, 186, 168))
    lab = font("Inter-SemiBold", 24)
    for text, x, y, align in marks:
        px, py = x * W, min(140 + y * H - 16, 140 + H - 44)
        tw = d.textlength(text, font=lab)
        x0 = px - tw - 6 if align == "der" else px - tw / 2
        d.rectangle((x0 - 6, py - 3, x0 + tw + 6, py + 29), fill=(22, 20, 18))
        d.text((x0, py), text, font=lab, fill=(232, 222, 204))
    notes = [
        "CONSENSO: los siete cultivos (escanda, trigo desnudo, cebada, mijo, panizo, haba y guisante; data/cultivos.json); el "
        "calendario, en economia-dieta-y-calendario.md.",
        "RECONSTRUCCIÓN: siega a mano con hoz (las hoces de hierro de los castros, por analogía con Varrón I 50, que habla de Italia); "
        "la forma, el color y la densidad de cada planta;",
        "la altura del corte (rastrojo de 18-32 cm: segar alto o por la espiga es más rápido, sin dato castreño); las gavillas en pie a secar;",
        "el mijo y el panizo cogidos panoja a panoja (Plinio XVIII 297 lo dice de las Galias); las legumbres arrancadas y en "
        "montoncillos; la tierra cavada con azada, sin surcos (R9 de Iria); las lindes de piedra suelta o de ramas.",
        "Nada de maíz, patata, centeno, avena ni surcos rectos de arado moderno.",
    ]
    y = 140 + H + 24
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
    ap.add_argument("--res", default="2400x1500")
    ap.add_argument("--solo-previa", action="store_true", help="only the sheet (no FBX)")
    ap.add_argument("--solo-pie", action="store_true", help="only the captions, on the last render (LAMINA_TMP)")
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    res = tuple(int(v) for v in args.res.split("x"))
    if args.solo_previa or args.solo_pie:
        src, marks = preview(build_all(), args.samples, args.threads, res, render=not args.solo_pie)
        sheet(src, marks)
        print("lámina:", PREVIEW)
        return 0
    if args.comprobar:
        return 0 if cj.comprobar() else 1
    built = build_all()
    parcels, lindes = build_parcels(Ground())
    man = write_all(built, parcels, lindes)
    print("parcelas %d (%s ha), lindes %d tramos" % (len(parcels), round(sum(p["hectareas"] for p in parcels), 2),
                                                     len(lindes)))
    del man
    ok = cj.comprobar()
    if args.previa:
        src, marks = preview(built, args.samples, args.threads, res)
        sheet(src, marks)
        print("lámina:", PREVIEW)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
