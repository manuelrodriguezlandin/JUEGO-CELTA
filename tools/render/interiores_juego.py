"""Inside the huts of the year 1, for the first person (decision 0085, 48b; demo-unreal.md 15.1, stops U4a-U4): the
interior of the 4 m and the 5 m dwelling (cabana_perecedera of tools/render/cabanas_juego.py) made to be seen at 1 m
and at 5 m from the eye, in two states: by day with the door open, by night with only the embers.

What the bible gives (docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md 3.2, indumentaria-y-aspecto.md
5.2, decoracion-y-objetos-personales.md 2.5 and 2.8, oficios-y-artesania.md 7):
  - the hearth on the floor in the middle: a clay plate with stones round it, no chimney, the smoke going out through
    the thatch [RECONSTRUCCIÓN on common finds]; at night the embers banked under the ash, no flames (Iria, 17-12);
  - benches along the wall, of earth, stone or wood, to eat and sit by age and rank [CONSENSO sobre el texto, Strabo
    III 3, 7]; here a bench of rammed earth plastered with the wall clay, with a kerb of field stones (the year 1 has no
    dressed stone and no boards to spare): [RECONSTRUCCIÓN];
  - beds of litter on the floor with skins, sleeping wrapped in the sayo [CONSENSO sobre el texto]; in the year 1 the
    litter is bracken and heather, not straw [RECONSTRUCCIÓN, trabajo-tiempos-y-rendimientos.md 10.4];
  - the big grain jars, the saddle quern, baskets on the floor by the wall [CONSENSO the grain inside the houses at Alto
    do Castro; the place, RECONSTRUCCIÓN]; the warp-weighted loom by the light of the door [RECONSTRUCCIÓN from the
    weights]; wooden pegs in the wall for the sickle, the satchel, a rope and the sayo; a pole tied across the rafters
    over the hearth for smoking meat and drying herbs and wool [RECONSTRUCCIÓN, weak: no published loft];
  - soot: the underside of the thatch and the top of the daub black and glossy with tar, soot hanging in rags.

The pieces that fit one hut size (floor, bench, beds, pole, soot, closed door) have their pivot at the centre of the
hut on the floor, like the hut pieces: they are placed with the hut. The free pieces (hearth, firewood, pegs) and the
objects of game/Fuentes/Objetos are placed by the "distribucion" of the manifest. Same contract as the huts: one FBX
per piece and LOD, 1 unit = 1 cm, Z up, Blender +X = Unreal +X (the door), one material slot per surface, UV0 in
metres, UV1 and the colour attribute "Canales" (R soot/dark, G ash or mud, B variation; in "brasas", B = glow).

Nothing is copied from other games; all the meshes are made here (docs/licencias.md).

Needs Blender as a Python module. Usage:
  python tools/render/interiores_juego.py                    # FBX + manifest (about 20 s)
  python tools/render/interiores_juego.py --lamina           # and the sheet docs/capturas/interiores-cabana.jpg
  python tools/render/interiores_juego.py --lamina --prueba  # the sheet at low resolution (about 1 min)
  python tools/render/interiores_juego.py --comprobar        # re-read the FBX files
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
import objetos_juego as oj  # noqa: E402  (slots ceramica, cesteria, cuero, piel, lana_tejida, barro_cocido)

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Interiores")
SHEET = os.path.join(ROOT, "docs", "capturas", "interiores-cabana.jpg")
INT_SLOTS = {
    "suelo": ("tierra apisonada del suelo de la cabaña, pisada y tiznada", (0.115, 0.085, 0.06), 0.9),
    "ceniza": ("ceniza fría del hogar, gris clara y fina", (0.30, 0.29, 0.27), 1.0),
    "brasas": ("brasas de roble: negro por fuera, emisivo naranja donde B > 0 (B = cuánto brilla)", (0.02, 0.015, 0.012), 0.8),
    "carbon": ("madera quemada: carbón negro y agrietado", (0.018, 0.016, 0.015), 0.9),
    "helecho": ("helecho seco del invierno, pardo rojizo y quebradizo, y brezo leñoso con la flor seca (sin paja en "
                "los lechos el año 1; en verano, algo de helecho verde)", (0.17, 0.085, 0.04), 0.95),
    "lana_manta": ("el sayo o el manto de lana sin teñir de quien duerme, pardo o gris, gastado", (0.075, 0.062, 0.05), 0.95),
    "hollin": ("puntas del brezo de la cubierta vistas desde dentro: con Edad 0 (año 1) pardas y mates como la "
               "cubierta; con Edad 1 (dos inviernos) negras y brillantes de alquitrán", (0.085, 0.06, 0.042), 0.9),
    "carne": ("carne de cerdo ahumada y seca, casi negra por fuera, sin costra de sal", (0.07, 0.03, 0.018), 0.6),
    "hierbas": ("manojos de hierbas secas colgadas", (0.10, 0.10, 0.05), 0.9),
    "cuerda": ("cordel retorcido de fibra vegetal o tira de cuero", (0.13, 0.10, 0.065), 0.9),
    "pelo": ("pelo de quien duerme, castaño oscuro a negro, mate con algo de brillo (solo en los lechos con gente)",
             (0.045, 0.032, 0.022), 0.55),
}
cj.SLOTS.update(INT_SLOTS)
LODS = cj.LODS
SEG = {0: 1.0, 1: 0.5, 2: 0.25}
SIZES = (4, 5)


def ns(n, lod, low=3):
    return max(low, int(round(n * SEG[lod])))


def smooth(x):
    x = min(max(x, 0.0), 1.0)
    return x * x * (3 - 2 * x)


def polar(r, a, z=0.0):
    return np.array([r * math.cos(a), r * math.sin(a), z])


def rad(d):
    return math.radians(d)


# --------------------------------------------------------------------------------------------- the layout
# Angles in degrees counter-clockwise from the door (+X); r in metres from the centre of the hut. Seen from inside
# looking out, +Y is the left. The loom by the light of the door, the bench on the left, the beds at the back, the
# jars, baskets and quern on the right, the firewood by the hearth.
LAYOUT = {
    4: dict(loom=37, pegs=63, bench=(66, 150), beds=[("ancha", 155, 238, 0.80), ("estrecha", 241, 295, 0.70)],
            jars=[(303, 0.30), (318, 0.30)], lidded=(310, 0.75), quern=336, basket=(330, 1.18), wood=(292, 1.02),
            back_basket=(153, 1.30), pot_day=(80, 0.70), bowls=[(100, 0.22), (118, 0.22)], skin=(194, 1.42)),
    5: dict(loom=34, pegs=57, bench=(60, 146), beds=[("ancha", 152, 210, 1.15), ("estrecha", 213, 254, 0.72)],
            jars=[(266, 0.31), (281, 0.31), (296, 0.31)], lidded=(288, 0.80), quern=334, basket=(325, 1.33),
            wood=(300, 1.10), back_basket=(149, 1.75), pot_day=(80, 0.70), bowls=[(92, 0.22), (112, 0.22)],
            skin=(181, 1.85)),
}
BENCH_D, BENCH_H = 0.42, 0.40      # depth and height of the earth bench
POLE_Z = 2.42                      # axis of the pole across the rafters: things hang down to 1.75 m or more


def dims(D):
    return cj.hut_dims(D)            # Ri, Rc, Ro, apex


# --------------------------------------------------------------------------------------------- helpers
def merge(dst, src, R=None, t=(0.0, 0.0, 0.0), scale=1.0):
    """Copy the faces of src into dst, rotated by R (3x3), scaled and moved."""
    R = np.eye(3) if R is None else np.asarray(R, float)
    base = len(dst.v)
    for p, c in zip(src.v, src.col):
        dst.vert(R @ (np.asarray(p) * scale) + np.asarray(t), c[:3])
    for f, s, u0, u1 in zip(src.f, src.slot, src.uv0, src.uv1):
        dst.face([base + i for i in f], s, u0, u1)


def rot_z(deg):
    a = rad(deg)
    return np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]])


def spike(m, base, d, L, w, slot, col):
    """A three-sided spike (a stem, a frond tip, a loose end): 3 triangles, faces outwards."""
    d = np.asarray(d, float)
    d /= np.linalg.norm(d)
    e1, e2 = cj.frame_of(d)
    base = np.asarray(base, float)
    bs = [m.vert(base + w * (math.cos(q) * e1 + math.sin(q) * e2), col) for q in (0.0, 2.1, 4.2)]
    tip = base + d * L
    ti = m.vert(tip, col)
    for x in range(3):
        f = [bs[x], bs[(x + 1) % 3], ti]
        pa, pb = np.array(m.v[f[0]]), np.array(m.v[f[1]])
        if np.cross(pb - pa, tip - pa) @ ((pa + pb) / 2 - base) < 0:
            f = [f[1], f[0], f[2]]
        m.face(f, slot, [(0.0, 0.0), (w * 2, 0.0), (w, L)])


def strip(m, pts, width, normal_hint, slot, col, two_sided=True):
    """A flat ribbon along pts (a frond, a rag of soot, a fold of cloth seen edge on); two sheets 2 mm apart."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    widths = width if hasattr(width, "__len__") else [width] * n
    for side in ((1, -1) if two_sided else (1,)):
        ids = []
        for k, p in enumerate(pts):
            d = pts[min(k + 1, n - 1)] - pts[max(k - 1, 0)]
            d /= np.linalg.norm(d)
            s = np.cross(d, normal_hint)
            s /= max(np.linalg.norm(s), 1e-9)
            nn = np.cross(s, d)
            off = nn * 0.001 * side
            ids.append((m.vert(p - s * widths[k] / 2 + off, col), m.vert(p + s * widths[k] / 2 + off, col)))
        along = 0.0
        for k in range(n - 1):
            seg = float(np.linalg.norm(pts[k + 1] - pts[k]))
            q = [ids[k][0], ids[k][1], ids[k + 1][1], ids[k + 1][0]]
            if side < 0:
                q = q[::-1]
            m.face(q, slot, [(0, along), (widths[k], along), (widths[k + 1], along + seg), (0, along + seg)])
            along += seg


def orient_closed(m, f0):
    """Faces m.f[f0:] form one closed shell: make their winding outward (positive signed volume)."""
    V = np.asarray(m.v)
    vol = 0.0
    for f in m.f[f0:]:
        a = V[f[0]]
        for i in range(1, len(f) - 1):
            vol += float(np.dot(a, np.cross(V[f[i]], V[f[i + 1]])))
    if vol < 0:
        for k in range(f0, len(m.f)):
            m.f[k] = m.f[k][::-1]
            m.uv0[k] = m.uv0[k][::-1]
            m.uv1[k] = m.uv1[k][::-1]


def split_log(m, a, b, r, lod, rng, bark="corteza", inner="madera", col=(0.2, 0.0, 0.5), charred=0.0):
    """A split log: a quarter or half of a round, bark on the arc, the split faces flat. charred = fraction of its
    length at the b end burnt (slot carbon)."""
    f0 = len(m.f)
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    L = float(np.linalg.norm(d))
    d /= L
    e1, e2 = cj.frame_of(d)
    roll = float(rng.uniform(0, 2 * math.pi))
    e1, e2 = e1 * math.cos(roll) + e2 * math.sin(roll), -e1 * math.sin(roll) + e2 * math.cos(roll)
    half = rng.uniform() < 0.4
    span = math.pi if half else math.pi / 2
    na = ns(8 if half else 5, lod, 2)
    sect = [(0.0, 0.0)] + [(r * math.cos(span * i / na - span / 2), r * math.sin(span * i / na - span / 2))
                           for i in range(na + 1)]
    cuts = [0.0, 1.0] if charred <= 0 else [0.0, 1.0 - charred, 1.0]
    rings = []
    for t in cuts:
        k = 1.0 - 0.15 * (t > 0.99) * (charred > 0)
        c = a + d * L * t
        rings.append([m.vert(c + k * (x * e1 + y * e2), col) for x, y in sect])
    ns_ = len(sect)
    for ci in range(len(cuts) - 1):
        burnt = charred > 0 and ci == len(cuts) - 2
        for i in range(ns_):
            i1 = (i + 1) % ns_
            flat = i == 0 or i == ns_ - 1
            slot = "carbon" if burnt else (inner if flat else bark)
            m.face([rings[ci][i], rings[ci][i1], rings[ci + 1][i1], rings[ci + 1][i]], slot,
                   [(i * 0.03, cuts[ci] * L), ((i + 1) * 0.03, cuts[ci] * L), ((i + 1) * 0.03, cuts[ci + 1] * L),
                    (i * 0.03, cuts[ci + 1] * L)])
    m.face(rings[0][::-1], inner, [(x, y) for x, y in sect][::-1])
    m.face(rings[-1], "carbon" if charred > 0 else inner, [(x, y) for x, y in sect])
    orient_closed(m, f0)


# ------------------------------------------------------------------------------------------------ floor
def floor(D):
    def build(lod, rng):
        """Rammed earth floor, a disc that runs under the daub: a worn hollow from the door to the hearth, darker
        trodden there (R), ash swept round the hearth (G), bits of bracken and heather by the beds (LOD0)."""
        m = cj.Mesh()
        Ri = dims(D)[0]
        Rf = Ri + 0.07
        nr, na = (14, 6, 3)[lod], (72, 36, 16)[lod]
        ph = rng.uniform(0, 2 * math.pi, 6)
        beds = LAYOUT[D]["beds"]

        def path(x, y):          # 1 on the line door -> hearth, falling off over 0.45 m
            if x < 0:
                return math.exp(-(x * x + y * y) / 0.25)
            return math.exp(-(y * y) / 0.2)

        def z_of(x, y):
            z = 0.006 * math.sin(3.1 * x + ph[0]) * math.sin(2.7 * y + ph[1])
            if lod == 0:
                z += 0.003 * math.sin(11 * x + ph[2]) * math.sin(13 * y + ph[3])
            return z - 0.005 * path(x, y) * min(1.0, math.hypot(x, y) / 0.8)     # the first summer: hardly worn

        def col(x, y):
            r = math.hypot(x, y)
            a = math.atan2(y, x)
            trod = 0.55 * path(x, y)
            soot = 0.35 * math.exp(-max(r - 0.7, 0) / 0.5)
            damp = 0.25 * smooth((r - (Ri - 0.35)) / 0.35)
            ash = 0.9 * math.exp(-max(r - 0.72, 0) / 0.22) * (r > 0.5) * (0.7 + 0.3 * math.cos(a))
            b = 0.5 + 0.25 * math.sin(4 * x + ph[4]) * math.sin(5 * y + ph[5])
            return (float(min(trod + soot + damp, 1.0)), float(min(ash, 1.0)), float(np.clip(b, 0, 1)))

        def P(i, j):
            r = Rf * i / nr
            a = 2 * math.pi * j / na
            x, y = r * math.cos(a), r * math.sin(a)
            return np.array([x, y, z_of(x, y) - 0.01 * (i == nr)])

        ring = [[m.vert(P(i, j), col(*P(i, j)[:2])) for j in range(na)] for i in range(1, nr + 1)]
        c = m.vert(P(0, 0), col(0.0, 0.0))
        for j in range(na):
            j1 = (j + 1) % na
            p0, p1 = P(1, j), P(1, j1)
            m.face([c, ring[0][j], ring[0][j1]], "suelo", [(0, 0), tuple(p0[:2]), tuple(p1[:2])])
            for i in range(nr - 1):
                q = [ring[i][j], ring[i + 1][j], ring[i + 1][j1], ring[i][j1]]
                uv = [tuple(P(i + 1, j)[:2]), tuple(P(i + 2, j)[:2]), tuple(P(i + 2, j1)[:2]), tuple(P(i + 1, j1)[:2])]
                m.face(q, "suelo", uv)
        if lod < 2:      # bits of litter dragged off the beds and in at the door
            nbits = (160, 40)[lod]
            for _ in range(nbits):
                kind, a0, a1, w = beds[int(rng.integers(len(beds)))]
                if rng.uniform() < 0.25:
                    a, r = rad(float(rng.uniform(-14, 14))), float(rng.uniform(Ri - 0.6, Ri - 0.1))
                else:
                    a = rad(float(rng.uniform(a0 - 6, a1 + 6)))
                    r = float(rng.uniform(Ri - w - 0.35, Ri - w + 0.05))
                p = polar(r, a, z_of(r * math.cos(a), r * math.sin(a)) + 0.004)
                yaw = float(rng.uniform(0, 2 * math.pi))
                L = float(rng.uniform(0.04, 0.14))
                d = np.array([math.cos(yaw), math.sin(yaw), 0.05])
                strip(m, [p, p + d * L * 0.5 + (0, 0, 0.004), p + d * L], [0.008, 0.006, 0.002],
                      np.array([0, 0, 1.0]), "helecho", (0.2, 0.0, float(rng.uniform(0.3, 0.8))), two_sided=False)
        return m
    return build


# ------------------------------------------------------------------------------------------------ bench
def bench(D):
    def build(lod, rng):
        """Bench of rammed earth along the wall, plastered with the wall clay: 42 cm deep, 40 cm high, the top
        worn smooth and a little hollowed where people sit (B), the ends sloping down, a kerb of field stones at the
        foot of the front (LOD0-1). Its back runs 4 cm into the daub."""
        m = cj.Mesh()
        Ri = dims(D)[0]
        a0, a1 = (rad(x) for x in LAYOUT[D]["bench"])
        nu = ns(int(abs(a1 - a0) * Ri * 24), lod, 6)
        prof = [(Ri + 0.04, BENCH_H - 0.005, 0.35), (Ri - 0.08, BENCH_H, 0.55), (Ri - 0.30, BENCH_H - 0.008, 0.75),
                (Ri - BENCH_D + 0.03, BENCH_H - 0.02, 0.55), (Ri - BENCH_D, BENCH_H - 0.07, 0.4),
                (Ri - BENCH_D - 0.015, 0.20, 0.3), (Ri - BENCH_D - 0.03, 0.03, 0.3), (Ri - BENCH_D - 0.04, -0.03, 0.3)]
        if lod == 2:
            prof = [prof[0], prof[2], prof[4], prof[6], prof[7]]
        ph = rng.uniform(0, 2 * math.pi, 4)
        seats = rng.uniform(0, 1, 5)

        def end_k(u):          # height factor: the ends slope down over 0.35 m
            s = min(u, 1 - u) * abs(a1 - a0) * Ri
            return 0.25 + 0.75 * smooth(s / 0.35)

        def P(i, j):
            u = i / nu
            a = a0 + (a1 - a0) * u
            r, z, _b = prof[j]
            wob = 0.012 * math.sin(7 * a + ph[0]) + (0.006 * math.sin(23 * a + ph[1]) if lod == 0 else 0.0)
            k = end_k(u)
            dip = 0.012 * max(0.0, math.sin(5 * math.pi * u + ph[2])) * (1 <= j <= 3)
            zz = (z - dip) * k if z > 0 else z
            rr = r if j == 0 else r + wob + (1 - k) * 0.06
            return polar(rr, a, zz)

        def col(i, j):
            u = i / nu
            r, z, b = prof[j]
            soot = 0.25 + 0.2 * math.cos((a0 + (a1 - a0) * u))
            return (float(np.clip(soot, 0, 1)), 0.08 * (z < 0.15), float(np.clip(b + 0.1 * seats[int(u * 4.99)], 0, 1)))

        nv = len(prof) - 1
        m.grid(P, nu, nv, "barro", lambda i, j: ((a0 + (a1 - a0) * i / nu) * Ri, float(j) * 0.12),
               None, col, flip=False)
        for i, flip in ((0, True), (nu, False)):        # the ends, closed against the wall
            ids = [m.vert(P(i, j), (0.3, 0.0, 0.4)) for j in range(nv + 1)]
            back = m.vert(polar(Ri + 0.04, a0 + (a1 - a0) * i / nu, -0.03), (0.3, 0.0, 0.4))
            ring = ids + [back]
            m.face(ring if flip else ring[::-1], "barro", [(float(k) * 0.1, 0.0) for k in range(len(ring))])
        if lod < 2:
            n_st = int(abs(a1 - a0) * (Ri - BENCH_D) / (0.16 if lod == 0 else 0.3))
            for k in range(n_st):
                u = (k + 0.5) / n_st
                if end_k(u) < 0.6:
                    continue
                a = a0 + (a1 - a0) * u + float(rng.normal(0, 0.01))
                s = float(rng.uniform(0.06, 0.09))
                cj.blob(m, polar(Ri - BENCH_D - 0.02, a, s * 0.35), (s * 1.1, s, s * 0.7), "piedra", rng,
                        sub=1 if lod == 0 else 0, col=(0.45, 0.1, float(rng.uniform(0.3, 0.7))))
        return m
    return build


# ------------------------------------------------------------------------------------------------ hearth
def hearth(state):
    def build(lod, rng):
        """The hearth seen from 1 m: clay plate (55 cm) with cracks, a ring of 12 field stones, the bed of ash.
        Day: the embers open, three or four logs pushed in like a star, their inner ends burnt and glowing.
        Night: the embers banked under a mound of ash, a few glowing at its foot; the logs pulled out, cold."""
        m = cj.Mesh()
        na = (48, 16, 8)[lod]
        cracks = rng.uniform(0, 2 * math.pi, 7)
        cj.lump_cap(m, 0.56, 0.04, (6, 2, 1)[lod], na, "barro", rng,
                    lambda t: (0.75 - 0.35 * t, 0.35 * (1 - t), 0.5), noise=0.035)
        if lod == 0:   # the cracks: thin dark lines on the plate (R), as strips just over it
            for c in cracks[:5]:
                pts = []
                a = c
                for k in range(6):
                    r = 0.34 + 0.035 * k
                    a += float(rng.normal(0, 0.05))
                    pts.append(polar(r, a, 0.041 * (1 - (r / 0.56) ** 2) ** 0.8 + 0.002))
                strip(m, pts, 0.006, np.array([0, 0, 1.0]), "barro", (1.0, 0.0, 0.2), two_sided=False)
        nst = (12, 10, 6)[lod]
        for k in range(nst):
            a = 2 * math.pi * k / nst + float(rng.normal(0, 0.07))
            r = float(rng.uniform(0.085, 0.125))
            edge = k % 3 == 1          # some set on edge, driven into the floor (Iria, 25-12, the Castrolandin model)
            if edge:
                c = polar(0.64, a, r * 0.55)
                rr = (r * 0.42, r * 1.25, r * 1.05)
                # blob axes are x, y, z of the world: turn the thin side radial by building it then rotating
                sub_m = cj.Mesh()
                cj.blob(sub_m, (0, 0, 0), rr, "piedra", rng, sub=(2, 1, 0)[lod], rough=0.45, flat_bottom=False,
                        col=(0.55 + 0.3 * (math.cos(a) < 0), 0.25, float(rng.uniform(0.3, 0.7))))
                merge(m, sub_m, rot_z(math.degrees(a)), c - np.array([0, 0, r * 0.25]))
                continue
            cj.blob(m, polar(0.64, a, r * 0.22), (r * 0.95, r * 1.3, r * 0.62), "piedra", rng,
                    sub=(2, 1, 0)[lod], rough=0.45,
                    col=(0.55 + 0.3 * (math.cos(a) < 0), 0.25, float(rng.uniform(0.3, 0.7))))
        night = state == "noche"
        ash_r, ash_h = (0.34, 0.10) if night else (0.40, 0.035)
        cj.lump_cap(m, ash_r, ash_h, (4, 2, 1)[lod], (32, 12, 8)[lod], "ceniza", rng,
                    lambda t: (0.15 + 0.25 * t, 0.0, 0.5), noise=0.04 if night else 0.12)   # a heap, not a star
        if night:
            n_e = (9, 5, 3)[lod]
            for k in range(n_e):
                a = 2 * math.pi * k / n_e + float(rng.normal(0, 0.25))
                r = float(rng.uniform(0.20, 0.30))
                h = ash_h * max(0.0, 1 - (r / ash_r) ** 2) ** 0.8
                s = float(rng.uniform(0.012, 0.025))
                cj.blob(m, polar(r, a, h - 0.004), (s * 1.3, s, s * 0.6), "brasas", rng, sub=0,
                        col=(0.0, 0.0, float(rng.uniform(0.25, 0.6))))
            for k, a in enumerate((rad(150), rad(305))):   # two logs pulled back, their burnt ends cold
                inner = polar(0.30, a + 0.1, 0.05)
                outer = polar(0.95, a - 0.05, 0.03)
                split_log(m, outer, inner, 0.045, lod, rng, charred=0.35, col=(0.3, 0.0, 0.4))
        else:
            n_e = (40, 14, 6)[lod]
            for k in range(n_e):
                r = 0.18 * math.sqrt(float(rng.uniform()))
                a = float(rng.uniform(0, 2 * math.pi))
                s = float(rng.uniform(0.012, 0.03))
                glow = float(np.clip(1.0 - r / 0.2 + rng.normal(0, 0.15), 0.15, 1.0))
                cj.blob(m, polar(r, a, 0.035 + 0.03 * (1 - r / 0.2)), (s * 1.3, s, s * 0.8), "brasas", rng,
                        sub=0, col=(0.0, 0.0, glow))
            n_l = 4
            for k in range(n_l):
                a = 2 * math.pi * k / n_l + rad(25) + float(rng.normal(0, 0.12))
                inner = polar(0.07, a, 0.08)
                outer = polar(0.78, a, 0.11 + 0.05 * (k % 2))
                split_log(m, outer, inner, float(rng.uniform(0.04, 0.055)), lod, rng, charred=0.3,
                          col=(0.35, 0.0, 0.5))
                cj.blob(m, inner + polar(0.03, a, 0.0), (0.03, 0.03, 0.025), "brasas", rng, sub=0,
                        col=(0.0, 0.0, 0.95))
        return m
    return build


# ------------------------------------------------------------------------------------------------ firewood
def firewood(lod, rng):
    """Firewood by the hearth for the day and the night: about 14 split oak billets of 45-60 cm in a low criss-cross
    stack, and a bundle of dry twigs for kindling tied with a withy. Pivot on the floor at its centre."""
    m = cj.Mesh()
    layers = (4, 4, 2)[lod]
    for lay in range(layers):
        n = 4 if lay % 2 == 0 else 3
        z = 0.045 + 0.075 * lay
        for k in range(n):
            off = -0.18 + 0.36 * (k + 0.5) / n + float(rng.normal(0, 0.012))
            L = float(rng.uniform(0.45, 0.6))
            r = float(rng.uniform(0.04, 0.055))
            if lay % 2 == 0:
                a, b = (-L / 2, off, z), (L / 2, off + float(rng.normal(0, 0.02)), z + float(rng.normal(0, 0.01)))
            else:
                a, b = (off, -L / 2, z), (off + float(rng.normal(0, 0.02)), L / 2, z + float(rng.normal(0, 0.01)))
            split_log(m, a, b, r, lod, rng, col=(0.2, 0.0, float(rng.uniform(0.3, 0.7))))
    # the kindling bundle leaning on the stack
    c0 = np.array([0.0, 0.33, 0.0])
    nt = (22, 8, 3)[lod]
    for k in range(nt):
        a = 2 * math.pi * k / nt
        p0 = c0 + np.array([0.05 * math.cos(a), 0.05 * math.sin(a), 0.01])
        tipd = np.array([0.08 * math.cos(a) - 0.12, 0.07 * math.sin(a) - 0.05, 0.55])
        cj.tube(m, [p0, p0 + tipd * 0.5 + rng.normal(0, 0.015, 3), p0 + tipd + rng.normal(0, 0.03, 3)],
                [0.009, 0.007, 0.003], 3, "ramaje", col=(0.1, 0.0, float(rng.uniform(0.2, 0.8))), caps=False)
    if lod < 2:
        ring = [c0 + np.array([-0.06 + 0.065 * math.cos(t), -0.025 + 0.065 * math.sin(t), 0.27])
                for t in np.linspace(0, 2 * math.pi, 9)]
        cj.tube(m, ring, 0.007, 3, "varas", col=(0.1, 0.0, 0.5), caps=False)
    return m


# ------------------------------------------------------------------------------------------------ beds
# Who sleeps in each bed of the variant with people (Iria, 25-12, [RECONSTRUCCIÓN]): (kind, place k of
# sleep_spots, body length lying curled in m, scale of the body).
SLEEPERS = {"ancha": [(0, 1.30, 1.0), (1, 0.70, 0.55), (2, 1.25, 0.95)], "estrecha": [(0, 1.05, 0.75)]}


def sleeper_bodies(kind, a0, a1, r1, r2, lod, rng):
    """The people asleep in a bed, as (u, v) -> height of the body under the sayo, and their heads: each one curled
    on the side along the bed, the head at the low-angle end (where the sayo is pulled up to the cheek)."""
    n = 3 if kind == "ancha" else 1
    rmid = 0.5 * (r1 + r2)
    Lb = (a1 - a0) * rmid
    bodies, heads = [], []
    for k, length, sc in SLEEPERS[kind]:
        v = 1 - (k + 0.5) / n
        sh = 0.16 + float(rng.uniform(-0.03, 0.04)) + (0.12 if sc < 0.6 else 0.0)
        side = 1 if k % 2 == 0 else -1          # which way the knees go (towards the hearth or the wall)
        bodies.append((v, sh, length, sc, side))
        heads.append((v, sh, sc, side))
    w = r2 - r1

    # profile along the body (fraction of its length from the neck): shoulder, waist, hip, thighs, knees, shins, feet
    QS = [-0.04, 0.02, 0.12, 0.28, 0.45, 0.60, 0.74, 0.88, 0.97, 1.04]
    HS = [0.0, 0.13, 0.19, 0.15, 0.21, 0.17, 0.13, 0.10, 0.08, 0.0]
    KS = [0.0, 0.0, 0.0, -0.02, 0.0, 0.04, 0.07, 0.05, 0.03, 0.03]     # the knees drawn up to one side

    def body_h(u, vv):
        s_m, t_m = u * Lb, vv * w
        best = 0.0
        for v, sh, length, sc, side in bodies:
            q = (s_m - sh - 0.07 * sc) / length
            if q < QS[0] or q > QS[-1]:
                continue
            hq = float(np.interp(q, QS, HS)) * sc
            tc = float(np.interp(q, QS, KS)) * side * sc
            t = (t_m - v * w - tc) / (0.13 * max(sc, 0.6))
            best = max(best, hq * math.exp(-abs(t) ** 2.4))
        return best
    return body_h, heads, Lb


def beds(D, sleepers=False):
    def build(lod, rng):
        """The beds of the house on the floor at the back, against the wall: mattresses of bracken and heather 14-18 cm
        high, lumpy, with loose fronds and stems at the edges (LOD0), and a wool blanket thrown over part of each,
        rumpled. The sheepskin is SM_Piel_Lecho (Objetos), placed by the layout."""
        m = cj.Mesh()
        Ri = dims(D)[0]
        for kind, d0, d1, w in LAYOUT[D]["beds"]:
            a0, a1 = rad(d0), rad(d1)
            r2 = Ri - 0.03
            r1 = r2 - w
            H = 0.17 if kind == "ancha" else 0.15
            nu = ns(int((a1 - a0) * (r1 + r2) / 2 / 0.05), lod, 4)
            nv = ns(int(w / 0.05), lod, 3)
            ph = rng.uniform(0, 2 * math.pi, 6)

            def h_of(u, v, ph=ph, H=H):
                e = smooth(min(u, 1 - u) / 0.12) * smooth(min(v, 1 - v) / 0.14)
                bump = 1 + 0.18 * math.sin(9 * u + ph[0]) * math.sin(6 * v + ph[1])
                if lod == 0:
                    bump += 0.08 * math.sin(23 * u + ph[2]) * math.sin(17 * v + ph[3])
                hollow = 1 - 0.25 * math.exp(-((u - 0.45) ** 2 / 0.06 + (v - 0.55) ** 2 / 0.08))
                return H * e ** 0.6 * bump * hollow

            def P(i, j, a0=a0, a1=a1, r1=r1, r2=r2, h_of=h_of):
                u, v = i / nu, j / nv
                spread = 0.04 * (1 - smooth(min(u, 1 - u) / 0.12 * smooth(min(v, 1 - v) / 0.14)))
                a = a0 + (a1 - a0) * u
                r = r1 + (r2 - r1) * v
                if v == 0:
                    r -= spread
                return polar(r, a, h_of(u, v) - 0.005)
            m.grid(P, nu, nv, "helecho", lambda i, j, P=P: tuple(P(i, j)[:2]), None,
                   lambda i, j: (0.25 * (1 - min(1.0, (i / nu) * (1 - i / nu) * 8)), 0.05,
                                 0.5 + 0.3 * math.sin(i * 1.7 + j * 2.3)), flip=True)
            if lod < 2:      # fronds and stems sticking out of the edges and lying on top
                nf = int(((a1 - a0) * Ri * 2 + w * 2) * (40 if lod == 0 else 12))
                for _ in range(nf):
                    edge = rng.uniform()
                    if edge < 0.55:
                        u = float(rng.uniform(0.02, 0.98))
                        v = 0.0 if rng.uniform() < 0.8 else 1.0
                    else:
                        u = 0.0 if rng.uniform() < 0.5 else 1.0
                        v = float(rng.uniform(0.05, 0.95))
                    u2 = min(max(u, 0.03), 0.97)
                    v2 = min(max(v, 0.03), 0.97)
                    base = P(int(round(u2 * nu)), int(round(v2 * nv)))
                    a = math.atan2(base[1], base[0])
                    radial = np.array([math.cos(a), math.sin(a), 0.0])
                    tang = np.array([-math.sin(a), math.cos(a), 0.0])
                    if edge < 0.55:
                        d = -radial if v < 0.5 else 0.3 * radial
                    else:
                        d = tang * (-1 if u < 0.5 else 1)
                    d = d + rng.normal(0, 0.35, 3) + np.array([0, 0, -0.15])
                    d /= np.linalg.norm(d)
                    L = float(rng.uniform(0.06, 0.2))
                    if base[2] - 0.05 + d[2] * L < 0.005:      # never through the floor
                        d[2] = (0.005 - base[2] + 0.05) / L
                        d /= np.linalg.norm(d)
                    if rng.uniform() < 0.5:
                        spike(m, base + np.array([0, 0, -0.02]), d, L, 0.004, "helecho",
                              (0.1, 0.0, float(rng.uniform(0.2, 0.8))))
                    else:
                        tip = base + d * L + np.array([0, 0, -0.03])
                        strip(m, [base, (base + tip) / 2 + np.array([0, 0, 0.01]), tip], [0.03, 0.022, 0.004],
                              np.array([0, 0, 1.0]), "helecho", (0.15, 0.0, float(rng.uniform(0.2, 0.8))))
            # the blanket over part of the mattress: folds, edge dropping a little (thickness read from the side)
            bu0, bu1 = (0.30, 0.95) if kind == "ancha" else (0.25, 0.92)
            bv0, bv1 = 0.05, 0.92
            body_h = None
            if sleepers:   # the sayos pulled up to the cheek over the people asleep, the heads out
                body_h, heads, Lb = sleeper_bodies(kind, a0, a1, r1, r2, lod, np.random.default_rng(cj.seed_of(kind)))
                bu0 = (min(sh for _v, sh, _sc, _sd in heads) + 0.07) / Lb
                bu1, bv0, bv1 = 0.97, 0.02, 0.97
            du, dv = (2.0, 2.0) if sleepers else (1.3, 1.4)
            mu, mv = ns(int((bu1 - bu0) * nu * du), lod, 3), ns(int((bv1 - bv0) * nv * dv), lod, 2)
            folds = [(float(rng.uniform(5, 13)), float(rng.uniform(2, 6)), float(rng.uniform(0, 6)),
                      float(rng.uniform(0.008, 0.02))) for _ in range(3 if lod == 0 else 2)]

            def B(i, j, a0=a0, a1=a1, r1=r1, r2=r2, h_of=h_of, bu0=bu0, bu1=bu1, bv0=bv0, bv1=bv1, folds=folds, mu=mu, mv=mv):
                u = bu0 + (bu1 - bu0) * i / mu
                v = bv0 + (bv1 - bv0) * j / mv
                a = a0 + (a1 - a0) * u
                r = r1 + (r2 - r1) * v
                z = h_of(u, v) + 0.012 + sum(amp * abs(math.sin(fu * u + fv * v + p)) for fu, fv, p, amp in folds)
                if body_h is not None:
                    z += body_h(u, v)
                edge = (i in (0, mu)) or (j == 0)
                return polar(r - 0.01 * (j == 0), a, z - (0.02 if edge else 0.0))
            m.grid(B, mu, mv, "lana_manta", lambda i, j, B=B: tuple(B(i, j)[:2]), None,
                   lambda i, j: (0.1, 0.0, 0.5 + 0.2 * math.sin(i * 0.9 + j * 1.3)), flip=True)
            if sleepers:   # the heads, lying on one ear, the face turned down into the sayo; only the hair shows
                for v, sh, sc, side in heads:
                    u = sh / Lb
                    a = a0 + (a1 - a0) * u
                    r = r1 + (r2 - r1) * v
                    c = polar(r, a, h_of(u, v) + 0.065 * sc)
                    f0 = len(m.f)
                    oj.ellipsoid(m, c, (0.105 * sc, 0.080 * sc, 0.075 * sc), "pelo", lod, yaw=a + math.pi / 2,
                                 seg=16, rings=8, col=(0.0, 0.0, 0.5), low=6)
                    orient_closed(m, f0)
        return m
    return build


def sleep_spots(D):
    """Where people lie (for the gesture «dormir»): centre on the floor and yaw (Blender degrees, along the bed)."""
    Ri = dims(D)[0]
    out = []
    for kind, d0, d1, w in LAYOUT[D]["beds"]:
        r2 = Ri - 0.03
        n = 3 if kind == "ancha" else 1
        for k in range(n):
            r = r2 - w * (k + 0.5) / n
            a = (d0 + d1) / 2
            out.append((kind, r, a))
    return out


# ------------------------------------------------------------------------------------------------ pole
def rafter_point(D, k, z):
    """Point on the axis of rafter k (cabanas_juego.hut_posts) at height z."""
    Ri, Rc, Ro, apex = dims(D)
    tanp = math.tan(math.radians(cj.PITCH_DEG))
    run = Rc + cj.OVERHANG
    lo = np.array([run, 0.0, cj.H_WALL + 0.16 - cj.OVERHANG * tanp])
    hi = np.array([0.06, 0.0, apex + 0.12])
    t = (z - lo[2]) / (hi[2] - lo[2])
    r = lo[0] + (hi[0] - lo[0]) * t
    a = 2 * math.pi * (k + 0.25) / cj.RAFTERS[0]
    return polar(r, a, z)


def hanging_pole(D):
    def build(lod, rng):
        """A pole of hazel tied under two rafters at 2.4 m, across the hut beside the hearth (on the bench side), and
        what hangs from it on cords: a cured ham smoking, three bundles of herbs upside down, two skeins of wool and
        a small basket (out of reach of mice). Everything hangs down to 1.7-1.8 m (people are 155-163 cm)."""
        m = cj.Mesh()
        zc = POLE_Z
        pa = rafter_point(D, 0, zc + 0.08) - np.array([0, 0, 0.08])
        pb = rafter_point(D, 7, zc + 0.08) - np.array([0, 0, 0.08])
        d = (pb - pa) / np.linalg.norm(pb - pa)
        ends = [pa - d * 0.14, pb + d * 0.14]
        nseg_ = (8, 4, 2)[lod]
        pts = [ends[0] + (ends[1] - ends[0]) * t - np.array([0, 0, 0.025 * math.sin(math.pi * t)])
               for t in np.linspace(0, 1, nseg_ + 1)]
        cj.tube(m, pts, [0.036] + [0.032] * (nseg_ - 1) + [0.028], (7, 5, 4)[lod], "corteza",
                col=(0.6, 0.0, 0.5))
        if lod < 2:      # the lashings: a few turns of cord round pole and rafter
            for p in (pa, pb):
                turns = [p + np.array([0, 0, 0.02]) + 0.052 * (math.cos(t) * np.array([0, 0, 1.0]) +
                                                               math.sin(t) * np.cross(d, [0, 0, 1.0])) + d * (t * 0.008)
                         for t in np.linspace(0, 2 * math.pi * 3, (36, 18)[lod])]
                cj.tube(m, turns, 0.006, 3, "cuerda", col=(0.6, 0.0, 0.5), caps=False)

        def at(t):
            p = ends[0] + (ends[1] - ends[0]) * t
            return p - np.array([0, 0, 0.025 * math.sin(math.pi * t) + 0.03])

        def cord(top, bottom):
            cj.tube(m, [top, bottom], 0.004, 3, "cuerda", col=(0.5, 0.0, 0.5), caps=False)

        # herb bundles, heads down (Iria, 25-12): elder flower, mallow and yarrow, dry and faded at the end of
        # winter; nothing that reads as rosemary, rue, sage, bay or lavender
        for t, herb in ((0.17, "sauco"), (0.27, "malva"), (0.86, "milenrama")):
            top = at(t)
            tie = top - np.array([0, 0, 0.14])
            cord(top, tie)
            nst = (28, 10, 4)[lod]
            for k in range(nst):
                a = 2 * math.pi * k / nst + float(rng.normal(0, 0.2))
                spread = float(rng.uniform(0.03, 0.09))
                ln = float(rng.uniform(0.25, 0.38))
                tip = tie + np.array([spread * math.cos(a), spread * math.sin(a), -ln])
                mid = tie + (tip - tie) * 0.5 + np.array([0.3 * spread * math.cos(a), 0.3 * spread * math.sin(a), 0])
                cj.tube(m, [tie + np.array([0, 0, 0.05]), mid, tip], [0.004, 0.003, 0.0015], 3, "hierbas",
                        col=(0.2, 0.0, float(rng.uniform(0.2, 0.8))), caps=False)
                if lod == 0 and herb == "malva" and k % 2 == 0:   # round dry leaves along the stem
                    for q in (0.5, 0.78):
                        lp = tie + (tip - tie) * q
                        out = np.array([math.cos(a), math.sin(a), 0.0])
                        strip(m, [lp, lp + out * 0.018 + np.array([0, 0, -0.012]), lp + out * 0.03 + np.array([0, 0, -0.03])],
                              [0.006, 0.03, 0.008], np.array([-math.sin(a), math.cos(a), 0.0]), "hierbas",
                              (0.3, 0.0, float(rng.uniform(0.2, 0.5))))
                elif lod == 0 and herb in ("sauco", "milenrama"):     # the flat flower heads, at the tips (down)
                    w = 0.035 if herb == "sauco" else 0.02
                    strip(m, [tip + np.array([-w / 2 * math.cos(a), -w / 2 * math.sin(a), 0.004]),
                              tip + np.array([w / 2 * math.cos(a), w / 2 * math.sin(a), 0.004])],
                          w * 0.9, np.array([0, 0, 1.0]), "hierbas", (0.0, 0.0, 0.85 if herb == "sauco" else 0.7))
            cj.tube(m, [tie + np.array([0, 0, 0.03]), tie - np.array([0, 0, 0.02])], 0.03, (6, 4, 3)[lod],
                    "cuerda", col=(0.3, 0.0, 0.5))
        # smoked pork, no salt crust and no trotter (Iria, 25-12: salt is scarce inland; the meat keeps by smoke): a
        # boned piece of shoulder hung by a cord through a slit, and three dry strips. Few: it is the end of winter.
        top = at(0.45)
        hang = top - np.array([0, 0, 0.10])
        cord(top, hang)
        side = np.cross(d, [0, 0, 1.0])
        nu, nv = (8, 3, 2)[lod], (6, 3, 2)[lod]
        bumps = rng.uniform(-1, 1, (nu + 1, nv + 1))

        def slab(i, j, front):
            u, v = i / nu - 0.5, j / nv
            w = 0.21 * (0.75 + 0.25 * math.sin(math.pi * v)) * (1 - 0.15 * v)
            th = 0.035 * math.sin(math.pi * min(max(i / nu, 0.02), 0.98)) ** 0.5 * math.sin(math.pi * min(max(v, 0.04), 0.96)) ** 0.5
            th += 0.004 * bumps[i, j] * (lod == 0)
            return hang + d * (u * w) + side * (front * th + 0.01 * math.sin(3 * v)) - np.array([0, 0, 0.30 * v])
        for front, flip in ((1, False), (-1, True)):
            m.grid(lambda i, j, front=front: slab(i, j, front), nu, nv, "carne",
                   lambda i, j: (0.21 * i / nu, 0.30 * j / nv), None,
                   lambda i, j: (0.35 + 0.2 * (j == 0), 0.0, 0.25 + 0.1 * math.sin(i + j)), flip=flip)
        for k, t in enumerate((0.51, 0.535, 0.56)):
            top = at(t)
            cord(top, top - np.array([0, 0, 0.06]))
            L = float(rng.uniform(0.22, 0.34))
            p0 = top - np.array([0, 0, 0.06])
            strip(m, [p0, p0 + np.array([0, 0, -L * 0.5]) + side * 0.01, p0 + np.array([0, 0, -L]) + side * 0.02],
                  [0.035, 0.03, 0.022], side, "carne", (0.4, 0.0, 0.25))
        # two skeins of wool, hung over the pole: long twisted loops
        for t in (0.60, 0.67):
            top = at(t) + np.array([0, 0, 0.03])
            nloop = (32, 14, 6)[lod]
            for side in (-1, 1):
                pts = []
                for k in range(nloop + 1):
                    q = k / nloop
                    z = -0.34 * math.sin(math.pi * q) ** 0.7
                    x = 0.03 * math.cos(math.pi * q) * side + 0.012 * math.sin(6 * math.pi * q)
                    pts.append(top + d * x + np.cross(d, [0, 0, 1.0]) * 0.015 * side + np.array([0, 0, z]))
                cj.tube(m, pts, 0.014, (5, 4, 3)[lod], "lana_tejida", col=(0.1, 0.0, 0.5 + 0.1 * side), caps=False)
        # a small lidded basket hung by a cord (the oj builder, at 60 %)
        top = at(0.76)
        cord(top, top - np.array([0, 0, 0.30]))
        bm = oj.basket("tapado")(lod, rng)
        merge(m, bm, np.eye(3), top - np.array([0, 0, 0.30 + 0.29 * 0.6]), scale=0.6)
        for s in (-1, 1):
            cord(top - np.array([0, 0, 0.30]), top - np.array([0, 0, 0.30 + 0.12]) + np.cross(d, [0, 0, 1.0]) * 0.11 * s)
        return m
    return build


def hanging_low(D):
    """Lowest point of the pole piece (to check the headroom)."""
    m = hanging_pole(D)(0, np.random.default_rng(1))
    return float(np.array(m.v)[:, 2].min())


# ------------------------------------------------------------------------------------------------ soot
def roof_under(D, a, s, lod):
    """A point on the underside of the thatch (cabanas_juego.hut_roof with offset 0), sag between rafters included."""
    Ri, Rc, Ro, apex = dims(D)
    tanp = math.tan(math.radians(cj.PITCH_DEG))
    run = Rc + cj.OVERHANG + 0.08
    z_eave = cj.H_WALL + 0.16 - cj.OVERHANG * tanp
    r_top, z_top = 0.12, apex + 0.12
    beta = math.atan2(z_top - z_eave, run - r_top)
    cb, sb = math.cos(beta), math.sin(beta)
    S = math.hypot(run - r_top, z_top - z_eave)
    nraf = cj.RAFTERS[0]
    a0 = 2 * math.pi * 0.25 / nraf
    off = -0.03 * (1 - math.cos(nraf * (a - a0))) / 2 * (0.4 + 0.6 * math.sin(math.pi * min(max(s / S, 0), 1)))
    r = run - s * cb
    z = z_eave + s * sb
    p = np.array([r * math.cos(a) + off * sb * math.cos(a), r * math.sin(a) + off * sb * math.sin(a), z + off * cb])
    n_out = np.array([sb * math.cos(a), sb * math.sin(a), cb])
    return p, n_out, S, (run - Rc) / cb


def soot(D, rags=False):
    def build(lod, rng):
        """Under the thatch, seen from inside. Without rags: the ends of the heather stems poking down between the
        battens (the relief a smooth cone lacks at 1-2 m); their slot «hollin» darkens with the age of the hut (material
        parameter Edad: 0 the year 1, heather brown and matte; 1 after two winters, black and glossy with tar, more
        towards the top, R). With rags: the rags of soot hanging from the top third, only for an old hut (Iria, 25-12:
        the year 1 hut is new)."""
        m = cj.Mesh()
        Ri, Rc, Ro, apex = dims(D)
        _p, _n, S, s_wall = roof_under(D, 0.0, 0.0, lod)
        area = math.pi * (Rc ** 2) / math.cos(math.radians(cj.PITCH_DEG))
        n_t = 0 if rags else (int(area * (34, 10, 0)[lod]) or 40)     # LOD2: a few, so it is not empty
        for _ in range(n_t):
            s = s_wall + (S - 0.25 - s_wall) * math.sqrt(float(rng.uniform()))  # uniform over the cone
            a = float(rng.uniform(0, 2 * math.pi))
            p, n_out, _S, _w = roof_under(D, a, s, lod)
            t = (s - s_wall) / (S - s_wall)
            d = -n_out * 0.55 + np.array([0, 0, -0.45]) + rng.normal(0, 0.25, 3)
            L = float(rng.uniform(0.04, 0.13))
            spike(m, p + n_out * 0.012, d, L, 0.005, "hollin", (0.6 + 0.4 * t, 0.0, float(rng.uniform(0.2, 0.9))))
        n_rag = (26, 10, 5)[lod] if rags else 0
        for _ in range(n_rag):
            s = S - 0.25 - (S - s_wall) * 0.45 * float(rng.uniform()) ** 0.7
            a = float(rng.uniform(0, 2 * math.pi))
            p, n_out, _S, _w = roof_under(D, a, s, lod)
            L = float(rng.uniform(0.06, 0.28))
            sway = rng.normal(0, 0.02, 3)
            pts = [p + n_out * 0.01, p + np.array([0, 0, -L * 0.4]) + sway * 0.5, p + np.array([0, 0, -L]) + sway]
            strip(m, pts, [0.02, 0.014, 0.004], np.array([math.cos(a + 1.3), math.sin(a + 1.3), 0.0]), "hollin",
                  (0.9, 0.0, float(rng.uniform(0.3, 0.8))))
        return m
    return build


# ------------------------------------------------------------------------------------------------ pegs
PEGS = [(-0.27, 1.44, "zurron"), (-0.09, 1.50, "cuerda"), (0.09, 1.47, "sayo"), (0.27, 1.42, "hoz")]


def pegs_night(lod, rng):
    """The pegs at night: the sayo is on the bed (people sleep in it, Strabo III 3, 7); the axe comes inside and hangs
    on the third peg (SM_Hacha of Objetos, by the layout)."""
    return pegs(lod, rng, sayo=False)


def pegs(lod, rng, sayo=True):
    """Four wooden pegs driven into the wall (the posts and the daub) at 1.4-1.5 m, for what is used every day: the
    leather satchel, a coil of cord, the sayo folded over, and the sickle (SM_Hoz of Objetos, placed by the layout on
    the fourth peg). Pivot on the floor at the face of the wall; +X goes into the room, Y along the wall."""
    m = cj.Mesh()
    sides = (6, 5, 4)[lod]
    tips = {}
    for y, z, what in PEGS:
        root = np.array([-0.07, y, z - 0.03])
        tip = np.array([0.13, y, z + 0.03])
        cj.tube(m, [root, tip], [0.016, 0.013], sides, "madera", col=(0.3, 0.0, 0.6))
        tips[what] = tip
    # the satchel: a flat leather bag with its flap, hanging from its strap
    t = tips["zurron"] + np.array([-0.04, 0, 0.0])
    strap = [t + np.array([0, -0.05, -0.25]), t + np.array([0.005, 0, 0.005]), t + np.array([0, 0.05, -0.25])]
    cj.tube(m, strap, 0.006, 3, "cuero", col=(0.3, 0.0, 0.5), caps=False)
    bag_c = t + np.array([0.0, 0.0, -0.36])
    oj.box_loft(m, [(bag_c + np.array([0, 0, -0.12]), (0, 1, 0), 0.11, (1, 0, 0), 0.025),
                    (bag_c, (0, 1, 0), 0.13, (1, 0, 0), 0.045),
                    (bag_c + np.array([0, 0, 0.11]), (0, 1, 0), 0.12, (1, 0, 0), 0.03)], "cuero", col=(0.3, 0.0, 0.5))
    strip(m, [bag_c + np.array([0.035, 0, 0.115]), bag_c + np.array([0.05, 0, 0.04]), bag_c + np.array([0.048, 0, -0.01])],
          0.22, np.array([1.0, 0, 0]), "cuero", (0.4, 0.0, 0.6))
    # the coil of cord
    t = tips["cuerda"] + np.array([-0.03, 0, 0])
    nturn, npt = (5, 3, 2)[lod], (14, 8, 6)[lod]
    for k in range(nturn):
        rr = 0.085 + 0.004 * k
        pts = [t + np.array([0.012 * k - 0.02, rr * math.sin(q), -rr * (1 - math.cos(q)) - 0.005])
               for q in np.linspace(0, 2 * math.pi, npt + 1)]
        cj.tube(m, pts, 0.007, 3, "cuerda", col=(0.2, 0.0, 0.4 + 0.1 * k), caps=False)
    if not sayo:
        return m
    # the sayo folded over its peg: two hanging sheets of dark wool with folds, the front a little shorter
    t = tips["sayo"] + np.array([-0.04, 0, 0.012])
    nu, nv = (8, 4, 2)[lod], (10, 5, 2)[lod]
    for front, drop in ((1, 0.58), (-1, 0.66)):
        def P(i, j, front=front, drop=drop):
            u, v = i / nu, j / nv
            y = -0.17 + 0.34 * u
            fold = 0.018 * math.sin(7 * u * math.pi + front) * v
            x = 0.02 * front * (0.4 + v) + fold + 0.015 * math.sin(math.pi * u) * front
            return t + np.array([x, y * (0.55 + 0.45 * v), -drop * v - 0.025 * math.sin(math.pi * u) * (j == 0)])
        m.grid(P, nu, nv, "lana_manta", lambda i, j: (0.34 * i / nu, 0.6 * j / nv), None,
               lambda i, j: (0.1, 0.0, 0.5), flip=front < 0)
    return m


# ------------------------------------------------------------------------------------------------ closed door
def closed_door(D):
    def build(lod, rng):
        """The door at night: the wicker hurdle set in the gap from inside, wedged against the jambs, and a sheepskin
        hung over its top on the inside against the draught. Replaces SM_Vivienda_D<n>_Puerta at night (that one is the
        hurdle open against the outer wall, with the same oak sill, which this one repeats)."""
        m = cj.Mesh()
        Ri, Rc, Ro, apex = dims(D)
        a_l = cj.door_half(Rc)
        sill = [(Rc * math.cos(-a_l) + 0.05, Rc * math.sin(-a_l) - 0.08, 0.06),
                (Rc * math.cos(a_l) + 0.05, Rc * math.sin(a_l) + 0.08, 0.06)]
        cj.tube(m, sill, 0.08, (6, 5, 4)[lod], "madera", col=(0.2, 0.4, 0.5))
        x = Ri - 0.03
        W, Hd = cj.DOOR_W + 0.06, 1.60
        for y in (-W / 2 + 0.03, W / 2 - 0.03):
            cj.tube(m, [(x, y, 0.02), (x, y, Hd)], 0.03, (5, 4, 3)[lod], "varas", col=(0.1, 0.3, 0.5))
        nrod = (34, 12, 0)[lod]
        for k in range(nrod):
            z = 0.07 + (Hd - 0.14) * k / max(nrod - 1, 1)
            pts = [(x + 0.012 * math.sin(7 * y + k * math.pi), y, z) for y in np.linspace(-W / 2, W / 2, 7)]
            cj.tube(m, pts, 0.021, 3, "varas", col=(0.1, cj.splash(z) * 0.6, float(rng.uniform(0.35, 0.65))),
                    caps=False)
        if lod == 2:
            for flip in (False, True):
                m.grid(lambda i, j: np.array([x, -W / 2 + W * i, 0.05 + (Hd - 0.1) * j]), 1, 1, "varas",
                       lambda i, j: (W * i, Hd * j), col=lambda i, j: (0.1, 0.2, 0.5), flip=flip)
        # an old, worn sheepskin over a hazel pole tied inside above the gap (Iria, 25-12: hung, never nailed; the
        # good skins go to the beds): it folds over the pole and hangs to about 0.8 m, ragged at the foot, bald patches
        xp, zp = x - 0.09, Hd + 0.07
        cj.tube(m, [(xp + 0.02, -0.58, zp + 0.01), (xp, 0.0, zp - 0.01), (xp + 0.02, 0.58, zp + 0.01)], 0.022,
                (6, 5, 4)[lod], "corteza", col=(0.4, 0.0, 0.5))
        if lod < 2:
            for yy in (-0.50, 0.50):
                turns = [np.array([xp + 0.02, yy + 0.008 * t, zp]) + 0.03 * np.array([math.cos(t), 0, math.sin(t)])
                         for t in np.linspace(0, 2 * math.pi * 3, 24)]
                cj.tube(m, turns, 0.005, 3, "cuerda", col=(0.4, 0.0, 0.5), caps=False)
        nu, nv = (10, 4, 2)[lod], (12, 5, 2)[lod]
        rag = rng.uniform(0.0, 0.12, nu + 1)

        def P(i, j):
            u, v = i / nu, j / nv
            y = -0.40 + 0.80 * u
            lump = 0.02 * math.sin(5 * u * math.pi) * (0.3 + v) if lod < 2 else 0.0
            if v < 0.12:                               # the short flap over the pole, towards the door
                q = v / 0.12
                xx = xp + 0.04 * math.cos(math.pi * q) + 0.0
                zz = zp - 0.12 * (1 - q) + 0.035 * math.sin(math.pi * q)
            else:
                xx = xp - 0.035 - lump - 0.01 * v
                zz = zp - (v - 0.12) / 0.88 * (0.80 - rag[i] + 0.06 * math.sin(math.pi * u * 2 + 1))
            return np.array([xx, y * (1 - 0.12 * v), zz])
        for flip, slot in ((True, "piel"), (False, "cuero")):
            m.grid(lambda i, j, flip=flip: P(i, j) + np.array([0.004 * (1 if not flip else -1), 0, 0]), nu, nv, slot,
                   lambda i, j: (0.80 * i / nu, 0.9 * j / nv), None,
                   lambda i, j: (0.5, 0.15, 0.25 + 0.25 * math.sin(i * 2.1 + j * 1.3) ** 2), flip=flip)
        return m
    return build


# ------------------------------------------------------------------------------------------------ loom (taken down)
def loom_down(lod, rng):
    """The loom of the 4 m hut, taken down (Iria, 25-12: in the year 1, with the building and the sowing, and to
    leave the way free): the two uprights and the cloth beam leaning on the wall, the rolled cloth tied to the beam, the
    weights in a basket at their foot. Pivot on the floor at the face of the wall; +X into the room, Y along it."""
    m = cj.Mesh()
    for y, top_y in ((-0.22, -0.30), (0.18, 0.26)):
        oj.pole(m, np.array([0.30, y, 0.0]), np.array([-0.03, top_y, 1.68]), 0.04, lod)
    oj.pole(m, np.array([0.22, -0.42, 0.0]), np.array([-0.02, -0.52, 1.38]), 0.045, lod)
    cj.tube(m, [np.array([0.11, -0.47, 0.70]), np.array([0.10, -0.47, 0.98])], 0.06, (10, 6, 4)[lod], "lana_tejida",
            col=(0.1, 0.0, 0.5))
    b = oj.basket("redondo")(lod, rng)
    merge(m, b, np.eye(3), np.array([0.40, 0.45, 0.0]), scale=0.85)
    nw = (14, 8, 4)[lod]
    for k in range(nw):
        a = 2 * math.pi * k / nw
        r = 0.05 + 0.08 * (k % 3) / 2
        c = np.array([0.40 + r * math.cos(a), 0.45 + r * math.sin(a), 0.11 + 0.025 * (k % 2)])
        oj.box_loft(m, [(c, (math.cos(a), math.sin(a), 0), 0.022, (0, 0, 1), 0.016),
                        (c + np.array([-math.sin(a), math.cos(a), 0]) * 0.12,
                         (math.cos(a), math.sin(a), 0), 0.012, (0, 0, 1), 0.01)], "barro_cocido")
    return m


# ------------------------------------------------------------------------------------------------ catalogue
def piece(name, build, tipo, ficha, certeza, pregunta=None, pivote="centro de la cabaña", estado="ambos",
          diametro=None, sustituye=None, edad_minima=None):
    return dict(name=name, build=build, tipo=tipo, ficha=ficha, certeza=certeza, pregunta=pregunta, pivote=pivote,
                estado=estado, diametro=diametro, sustituye=sustituye, edad_minima=edad_minima)


def catalogue():
    out = []
    for D in SIZES:
        Ri = dims(D)[0]
        b0, b1 = LAYOUT[D]["bench"]
        out += [
            piece("SM_Int_D%d_Suelo" % D, floor(D), "suelo",
                  "Suelo de tierra apisonada de la cabaña de %d m, un disco de %.2f m que entra bajo el barro: apenas "
                  "hundido el primer verano en el paso de la puerta al hogar; lo pisado y tiznado va en R, que el "
                  "material escala con Edad (0 el año 1, poco; 1 tras dos inviernos); ceniza barrida alrededor del "
                  "hogar (G), briznas de helecho y brezo junto a los lechos y en la puerta (LOD0)." % (D, 2 * (Ri + 0.07)),
                  "[RECONSTRUCCIÓN] sobre hallazgos comunes: suelo de tierra apisonada o arcilla "
                  "(arquitectura-y-yacimientos.md 3.2)", diametro=D),
            piece("SM_Int_D%d_Banco" % D, bench(D), "banco",
                  "Banco corrido de tierra apisonada y manteada con el barro de la pared, de %d° a %d° (a la izquierda al "
                  "mirar desde dentro hacia la puerta): %d cm de fondo y %d de alto, gastado y algo hundido donde se "
                  "sienta la gente (B), con los extremos en rampa y un bordillo de piedras del campo al pie."
                  % (b0, b1, BENCH_D * 100, BENCH_H * 100),
                  "[CONSENSO sobre el texto]: bancos corridos junto a la pared para comer por edad y rango (Estrabón "
                  "III 3, 7); [RECONSTRUCCIÓN] el material (tierra, piedra o madera según la biblia), las medidas y el "
                  "bordillo",
                  "Respondida (Iria, 25-12): de tierra con bordillo; «stationary seats builded around the walls» "
                  "(Estrabón III 3, 7): fijos y construidos, no muebles; tablas sin sierra, mucho trabajo el año 1.",
                  diametro=D),
            piece("SM_Int_D%d_Yacijas" % D, beds(D), "lechos",
                  "Lechos de la casa en el suelo, al fondo, contra la pared: %s. Colchón de helecho y brezo de 15-17 cm, "
                  "con frondes y tallos sueltos en los bordes (LOD0), pardo del invierno, y encima el sayo o el manto de "
                  "quien duerme (no una manta aparte). El ancho, para la pareja con la criatura y los pequeños, a %d cm "
                  "o más de la placa del hogar (el helecho seco prende); el estrecho, de 1,5 m, para un niño o una niña. "
                  "La piel de oveja es SM_Piel_Lecho (Objetos), colocada por la distribución."
                  % ("; ".join("%s de %.2f × %.0f° (%d-%d°)" % (k, w, d1 - d0, d0, d1) for k, d0, d1, w in LAYOUT[D]["beds"]),
                     round(100 * (Ri - 0.03 - LAYOUT[D]["beds"][0][3] - 0.56))),
                  "[CONSENSO sobre el texto]: lechos de hoja o rama en el suelo y dormir en el sayo, de los montañeses "
                  "del norte en general (Estrabón III 3, 7, desde Roma); [RECONSTRUCCIÓN] helecho y brezo en el año 1, "
                  "el reparto, el tamaño y el sitio",
                  "Respondida (Iria, 25-12): reparto sin fuente; propuesta: pareja y pequeños en el ancho, el mayor o un "
                  "pariente en el estrecho (si es adulto, de 1,75 m o más). Sin manta aparte.", diametro=D),
            piece("SM_Int_D%d_Yacijas_Durmiendo" % D, beds(D, sleepers=True), "lechos",
                  "Variante de los lechos con la casa dormida: los mismos colchones y, bajo los sayos subidos hasta la "
                  "mejilla, cuatro personas acostadas de lado y algo encogidas a lo largo del lecho: en el ancho, un "
                  "adulto junto a la pared, la criatura en medio y su madre del lado del hogar; en el estrecho, una niña "
                  "o un niño. Solo asoma el pelo (la cara, hacia el sayo). Para el gesto «dormir» cuando la casa duerme "
                  "y no se ponen personas animadas en los sitios «dormir» (de lejos, o mientras no haya postura "
                  "tumbada): sustituye a SM_Int_D%d_Yacijas, esas personas no se ponen y SM_Piel_Lecho tampoco (iría "
                  "debajo)." % D,
                  "[CONSENSO sobre el texto]: dormir en el sayo sobre lechos en el suelo (Estrabón III 3, 7, de los "
                  "montañeses del norte en general); [RECONSTRUCCIÓN] el reparto (Iria, 25-12), la postura y los cuerpos",
                  "¿Vale de lado y encogidos, con la cara hacia el sayo, o mejor boca arriba?", estado="noche",
                  diametro=D, sustituye="SM_Int_D%d_Yacijas (y las personas de los sitios «dormir»)" % D),
            piece("SM_Int_D%d_Colgadero" % D, hanging_pole(D), "colgadero",
                  "Vara de avellano atada bajo dos cabrios a %.1f m, de lado a lado junto al hogar (del lado del banco), "
                  "con lo que cuelga de cordeles: una pieza de paletilla de cerdo deshuesada y tres tiras, ahumadas y "
                  "secas, sin sal (pocas: es el final del invierno); tres manojos secos y descoloridos boca abajo (flor "
                  "de saúco, malva, milenrama), dos madejas de lana y un cesto tapado pequeño (fuera del alcance de los "
                  "ratones). Lo más bajo queda a %.2f m." % (POLE_Z, hanging_low(D)),
                  "[RECONSTRUCCIÓN] débil (decoracion-y-objetos-personales.md 2.5); carne ahumada: reconstrucción (la "
                  "sal, escasa en el interior); las hierbas, con resto en Crastoeiro (saúco, malva) o autóctonas "
                  "(milenrama), su uso no consta",
                  "Respondida (Iria, 25-12): nada de pernil con sal ni pezuña; ninguna hierba de huerto (romero, ruda, "
                  "salvia, laurel, lavanda).", diametro=D),
            piece("SM_Int_D%d_Hollin" % D, soot(D), "hollin",
                  "Bajo la cubierta, visto desde dentro: las puntas de los tallos de brezo asomando entre las varas. "
                  "Su color lo da la edad de la cabaña (parámetro Edad del material): el año 1, pardas y mates como la "
                  "cubierta, con solo un pardeado del vértice; tras uno o dos inviernos, negras y brillantes de "
                  "alquitrán, más arriba (R). Material de dos caras.",
                  "[RECONSTRUCCIÓN]: sin chimenea, el humo sale por la cubierta (arquitectura-y-yacimientos.md 3.2) y "
                  "el hollín se acumula con el tiempo (indumentaria-y-aspecto.md 5.1: la casa nueva, madera sin "
                  "ennegrecer)", diametro=D, edad_minima=0),
            piece("SM_Int_D%d_Hollin_Harapos" % D, soot(D, rags=True), "hollin",
                  "Harapos de hollín colgando del tercio alto de la cubierta: solo en una cabaña con uno o dos "
                  "inviernos de humo (no el año 1).",
                  "[RECONSTRUCCIÓN] por lógica", diametro=D, edad_minima=1),
            piece("SM_Int_D%d_Puerta_Cerrada" % D, closed_door(D), "puerta",
                  "La puerta de noche: el zarzo encajado en el hueco por dentro y, contra la corriente, una piel de oveja "
                  "vieja y gastada echada sobre una vara de avellano atada por dentro encima del hueco (colgada, nunca "
                  "clavada); con el mismo umbral de roble que SM_Vivienda_D%d_Puerta." % D,
                  "[RECONSTRUCCIÓN]: puerta de zarzo como la de la cabaña; la piel, por analogía",
                  "Respondida (Iria, 25-12): sí, vieja (las buenas van a los lechos) y de una vara.", estado="velada+noche",
                  diametro=D, sustituye="SM_Vivienda_D%d_Puerta" % D),
        ]
    out += [
        piece("SM_Int_Lar_Dia", hearth("dia"), "hogar",
              "El hogar de día y de la velada, para verlo a 1 m: placa de barro de 56 cm con grietas, 12 piedras del "
              "campo alrededor (una de cada tres de canto y clavada), "
              "cama de ceniza y las brasas abiertas, con cuatro leños metidos en estrella, quemados y encendidos por la "
              "punta. Sin llamas altas: es lumbre de cocinar a fuego lento.",
              "[RECONSTRUCCIÓN] sobre hallazgos comunes: hogar en el suelo, placa de arcilla con piedras alrededor, "
              "sin chimenea (indumentaria-y-aspecto.md 5.2)",
              pivote="centro del hogar = centro de la cabaña", estado="dia+velada",
              sustituye="SM_Vivienda_D4_Hogar, SM_Vivienda_D5_Hogar"),
        piece("SM_Int_Lar_Noche", hearth("noche"), "hogar",
              "El hogar de noche: las brasas tapadas con un montón de ceniza (algunas asoman y brillan poco al pie) y "
              "dos leños apartados, fríos, para encender por la mañana sin hacer fuego nuevo.",
              "[RECONSTRUCCIÓN] (trabajo-tiempos-y-rendimientos.md 10.4, etnografía europea; Iria 17-12: brasas tapadas "
              "y sin llamas)", pivote="centro del hogar = centro de la cabaña", estado="noche",
              sustituye="SM_Vivienda_D4_Hogar, SM_Vivienda_D5_Hogar"),
        piece("SM_Int_Lena", firewood, "lena",
              "Leña junto al hogar para el día y la noche: unos 14 leños de roble hendidos de 45-60 cm en una pila baja "
              "cruzada, y un haz de ramillas para prender atado con una vara.",
              "[RECONSTRUCCIÓN] (la leña grande se apila fuera, contra la pared: decoracion-y-objetos-personales.md 2.5)",
              pivote="suelo, en su centro"),
        piece("SM_Int_Clavijas", pegs, "clavijas",
              "Cuatro clavijas de madera clavadas en la pared a 1,4-1,5 m: el zurrón de cuero, un rollo de cordel, el "
              "sayo doblado encima y la hoz (SM_Hoz de Objetos, en la cuarta, colocada por la distribución).",
              "[RECONSTRUCCIÓN] (decoracion-y-objetos-personales.md 2.5: clavijas de madera, sin clavos de hierro; "
              "las herramientas de metal, pocas, a la vista junto a la puerta)",
              pivote="suelo, en la cara de la pared; +X hacia dentro de la cabaña", estado="dia+velada"),
        piece("SM_Int_Clavijas_Noche", pegs_night, "clavijas",
              "Las clavijas de noche: el sayo no está (se duerme en él, en el lecho); el hacha de hierro de la casa "
              "entra y cuelga de la tercera (SM_Hacha de Objetos, por la distribución).",
              "[CONSENSO sobre el texto] dormir en el sayo (Estrabón III 3, 7); [RECONSTRUCCIÓN] el hacha dentro de "
              "noche (Iria, 25-12: pieza valiosa)",
              pivote="suelo, en la cara de la pared; +X hacia dentro de la cabaña", estado="noche"),
        piece("SM_Int_Telar_Desmontado", loom_down, "telar",
              "El telar de la cabaña de 4 m, desmontado: los dos largueros de 1,7 m y el enjulio apoyados en la pared, "
              "el paño enrollado atado al enjulio y las pesas de barro en un cesto al pie. Deja libre el paso de la "
              "puerta (en la de 5 m va montado, SM_Telar).",
              "[RECONSTRUCCIÓN] deducida de las pesas (oficios-y-artesania.md 7); desmontado el año 1 (Iria, 25-12)",
              pivote="suelo, en la cara de la pared; +X hacia dentro de la cabaña"),
    ]
    return out


# ------------------------------------------------------------------------------------------------ layout
def placements(D):
    """What goes where inside the hut of D m: (piece, set, x, y, z, yaw degrees in Blender, state, what)."""
    Ri = dims(D)[0]
    L = LAYOUT[D]
    out = []

    def add(name, where, r, a_deg, z=0.0, yaw=None, estado="ambos", que=""):
        a = rad(a_deg)
        x, y = r * math.cos(a), r * math.sin(a)
        out.append(dict(pieza=name, set=where, x=x, y=y, z=z, yaw=(a_deg if yaw is None else yaw) % 360,
                        estado=estado, que=que))
    for p in ("Suelo", "Banco", "Yacijas", "Colgadero", "Hollin"):
        add("SM_Int_D%d_%s" % (D, p), "Interiores", 0.0, 0.0, yaw=0, que="con la cabaña")
    add("SM_Int_D%d_Hollin_Harapos" % D, "Interiores", 0.0, 0.0, yaw=0,
        que="solo con Edad 1 (una cabaña con uno o dos inviernos); el año 1, no")
    add("SM_Int_D%d_Puerta_Cerrada" % D, "Interiores", 0.0, 0.0, yaw=0, estado="velada+noche",
        que="en lugar de SM_Vivienda_D%d_Puerta" % D)
    add("SM_Int_Lar_Dia", "Interiores", 0.0, 0.0, yaw=0, estado="dia+velada",
        que="en lugar de SM_Vivienda_D%d_Hogar" % D)
    add("SM_Int_Lar_Noche", "Interiores", 0.0, 0.0, yaw=0, estado="noche", que="en lugar de SM_Vivienda_D%d_Hogar" % D)
    # the loom: its top leans on the wall (local -X outwards), the weaver stands on the +X side (towards the centre);
    # in the 4 m hut, taken down (Iria, 25-12)
    if D == 4:
        add("SM_Int_Telar_Desmontado", "Interiores", Ri - 0.012, L["loom"], yaw=L["loom"] + 180,
            que="desmontado contra la pared, junto a la puerta")
    else:
        add("SM_Telar", "Objetos", Ri - 0.50, L["loom"], yaw=L["loom"] + 180, que="junto a la luz de la puerta")
    for name, estado in (("SM_Int_Clavijas", "dia+velada"), ("SM_Int_Clavijas_Noche", "noche")):
        add(name, "Interiores", Ri - 0.012, L["pegs"], yaw=L["pegs"] + 180, estado=estado, que="en la pared")
    pa = rad(L["pegs"])
    inward = np.array([-math.cos(pa), -math.sin(pa)])
    along = np.array([-math.sin(pa), math.cos(pa)]) * -1
    for k, name, drop, estado, que in ((3, "SM_Hoz", 0.21, "ambos", "colgada de la cuarta clavija (la hoja hacia la pared)"),
                                       (2, "SM_Hacha", 0.08, "noche", "de noche, dentro, colgada de la tercera clavija")):
        y_h, z_h = PEGS[k][0], PEGS[k][1]
        hp = np.array([math.cos(pa), math.sin(pa)]) * (Ri - 0.012) + inward * 0.07 + along * y_h
        out.append(dict(pieza=name, set="Objetos", x=float(hp[0]), y=float(hp[1]),
                        z=z_h - drop - (0.42 if name == "SM_Hacha" else 0.0),
                        yaw=(L["pegs"] + 90) % 360, estado=estado, que=que))
    add("SM_Herr_Cantaro", "Herramientas", Ri - 0.25, 18 if D == 4 else 345,
        que="el agua subida de la ladera, junto a la puerta")
    add("SM_Piel_Lecho", "Objetos", L["skin"][1], L["skin"][0], z=0.16, yaw=L["skin"][0] + 90,
        que="sobre el lecho ancho")
    for a_deg, inset in L["jars"]:
        add("SM_Vasija_Grande", "Objetos", Ri - inset, a_deg, que="grano, contra la pared")
    add("SM_Cesto_Tapado", "Objetos", Ri - L["lidded"][1], L["lidded"][0],
        que="la simiente, delante de las vasijas (la sal, si la hay, poca y en una vasija pequeña tapada)")
    add("SM_Molino_Vaiven", "Objetos", Ri - 0.36, L["quern"], yaw=L["quern"] + 180,
        que="se muele de rodillas mirando a la pared (lado +X del molino hacia el centro)")
    add("SM_Cesto", "Objetos", L["basket"][1], L["basket"][0], que="el grano para moler")
    add("SM_Cuenco", "Objetos", L["basket"][1] - 0.02, L["basket"][0] + 9, que="la harina")
    add("SM_Int_Lena", "Interiores", L["wood"][1], L["wood"][0], yaw=L["wood"][0] + 90, que="junto al hogar")
    add("SM_Cesto_Espalda", "Objetos", L["back_basket"][1], L["back_basket"][0], yaw=L["back_basket"][0] + 180,
        que="en el suelo, al final del banco")
    add("SM_Olla", "Objetos", L["pot_day"][1], L["pot_day"][0], z=0.06, estado="dia+velada", que="arrimada a las brasas")
    add("SM_Olla", "Objetos", Ri - 0.25, L["bench"][0] + 10, z=BENCH_H - 0.01, estado="noche", que="en el banco")
    for a_deg, inset in L["bowls"]:
        add("SM_Cuenco", "Objetos", Ri - inset, a_deg, z=BENCH_H - 0.01, que="en el banco")
    a_sp = L["bowls"][-1][0] + 14
    add("SM_Herr_Huso_Tumbado", "Herramientas", Ri - 0.24, a_sp, z=BENCH_H - 0.01, yaw=a_sp + 100,
        que="en el banco, junto a los cuencos, con el cabo del hilo suelto")
    return out


def spots(D):
    """Where the gestures happen inside (for Antia): sitting on the bench, by the fire, grinding, weaving, sleeping."""
    Ri = dims(D)[0]
    L = LAYOUT[D]
    b0, b1 = L["bench"]
    out = []
    for k in range(4):
        a = b0 + (b1 - b0) * (k + 0.75) / 4.5
        out.append(("sentarse_banco", Ri - 0.25, a, BENCH_H, a + 180))
    for a in (200, 265):
        out.append(("sentarse_fuego", 1.0, a, 0.0, a + 180))
    out.append(("moler", Ri - 0.95, L["quern"], 0.0, L["quern"] + 180))
    out.append(("tejer", Ri - 0.95, L["loom"], 0.0, L["loom"] + 180))
    for kind, r, a in sleep_spots(D):
        out.append(("dormir", r, a, 0.15, a + 90))
    return out


# ----------------------------------------------------------------------------------------------- export
def build_all():
    out = []
    for p in catalogue():
        meshes = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]
        out.append((p, meshes))
    return out


def objects_built():
    """The meshes of game/Fuentes/Objetos and of the hand tools the layout uses (for the sheet and the plans)."""
    import herramientas_juego as hj
    out = {p["name"]: [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]
           for p in oj.catalogue()}
    for p in hj.catalogue():
        if p["name"] in ("SM_Herr_Cantaro", "SM_Herr_Huso_Tumbado"):
            out[p["name"]] = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"])))[0] for lod in LODS]
    return out


STATES = {
    "dia": {
        "que": "De día con la puerta abierta: la luz entra por el hueco de la puerta (0,9 × 1,57 m) y es casi la única; "
               "las brasas, abiertas. El fondo de la cabaña queda en penumbra y el telar y el molino, junto a la "
               "puerta, a la luz: así es una casa sin ventanas.",
        "piezas": "SM_Vivienda_D<n>_Puerta (abierta) y SM_Int_Lar_Dia",
        "luces": [
            {"tipo": "cielo", "que": "Sky Light del nivel, sin luz de relleno dentro: lo que entra es lo que pasa por "
                                     "la puerta y lo que rebota (Lumen)."},
            {"tipo": "puntual", "donde_cm": [0, 0, 30], "color_k": 1500, "intensidad_lm": 120, "radio_fuente_cm": 18,
             "atenuacion_cm": 350, "sombras": True,
             "que": "Las brasas: luz naranja baja que solo se nota cerca del hogar; parpadeo lento ±8 % (0,3-1,5 Hz)."},
        ],
        "niebla": "Niebla volumétrica local (Local Fog Volume o un Exponential Height Fog solo dentro) con la densidad "
                  "que sube del suelo al techo: casi limpia a la altura de los ojos y espesa bajo la cubierta (humo "
                  "que no ha salido); se ve en el haz de la puerta. Albedo gris 0,4.",
        "exposicion": "Exposición manual o con el mínimo y el máximo de la autoexposición cerca (EV100 de 4 a 7 "
                      "dentro, a ojo): el hueco de la puerta debe quemarse un poco y el fondo quedar oscuro, como el ojo "
                      "al entrar desde el sol.",
    },
    "velada": {
        "que": "La velada, entre la cena y el sueño: la lumbre viva y baja (sin llamas de hoguera), la puerta cerrada. "
               "Es la única luz con la que se ve la cara de quien vela; el banco y la gente sentada, a medias; el "
               "fondo, oscuro. Cuando se acuestan, se tapan las brasas (estado noche). Idea de Iria (25-12), "
               "[RECONSTRUCCIÓN, etnografía general].",
        "piezas": "SM_Int_D<n>_Puerta_Cerrada y SM_Int_Lar_Dia",
        "luces": [
            {"tipo": "puntual", "donde_cm": [0, 0, 28], "color_k": 1600, "intensidad_lm": 90, "radio_fuente_cm": 20,
             "atenuacion_cm": 400, "sombras": True,
             "que": "La lumbre viva y baja: parpadeo más vivo que el de día (±12 %, 0,5-3 Hz), sin otra luz."},
        ],
        "niebla": "Como de día.",
        "exposicion": "Entre la del día y la de la noche: el hogar y las caras cerca de él se leen; lo lejano, no.",
    },
    "noche": {
        "que": "De noche solo con la lumbre: las brasas tapadas, la puerta cerrada. Se ve el hogar, la cara de quien "
               "vela y poco más; los lechos y las paredes se adivinan. Nada de luz de luna de relleno ni de luz azul "
               "de cine.",
        "piezas": "SM_Int_D<n>_Puerta_Cerrada y SM_Int_Lar_Noche",
        "luces": [
            {"tipo": "puntual", "donde_cm": [[28, 23, 10], [-34, 12, 10], [6, -35, 10]], "color_k": 1200,
             "intensidad_lm": 7, "radio_fuente_cm": 16, "atenuacion_cm": 250, "sombras": True,
             "que": "Las brasas tapadas: tres luces pequeñas al pie del montón de ceniza (a 36 cm del centro y 10 de "
                    "alto, por fuera del montón), donde asoman las brasas; nunca una encima, que alumbra la ceniza como "
                    "una lámpara. Parpadeo muy lento ±5 %, desfasado entre las tres."},
        ],
        "niebla": "La misma niebla con la mitad de densidad abajo: el humo de las brasas tapadas es poco.",
        "exposicion": "La autoexposición NO debe subir la noche hasta parecer el día: tope de la compensación a "
                      "unos +2 EV sobre la del día; lo que no alcanza la lumbre se queda negro.",
    },
}


def write_all(built, solo=None):
    """The manifest of all the pieces; the FBX only of those in `solo` (all if None)."""
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = cj.materials()
    used = sorted(set(s for _p, ms in built for m in ms for s in m.slot), key=list(cj.SLOTS).index)
    obj_man = os.path.join(ROOT, "game", "Fuentes", "Objetos", "manifiesto.json")
    obj_names = {p["nombre"] for p in json.load(open(obj_man, encoding="utf-8"))["piezas"]}
    manifest = {
        "que": "Interiores de las cabañas de 4 y 5 m del año 1 para la primera persona (0085, 48b; demo-unreal.md 15.1, "
               "paradas U4a-U4): suelo, banco corrido, lechos, hogar de día y de noche, leña, colgadero, hollín bajo la "
               "cubierta, clavijas y la puerta cerrada, con la distribución de los objetos de game/Fuentes/Objetos. LOD0 "
               "para verlo a 1 m, LOD1 a 5 m, LOD2 desde fuera por la puerta. Generado por "
               "tools/render/interiores_juego.py.",
        "certeza": "reconstruccion; lo que es consenso va en «certeza» de cada pieza y las dudas para Iria en «pregunta»",
        "fuentes": "docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md 3.2; indumentaria-y-aspecto.md 5.2; "
                   "decoracion-y-objetos-personales.md 2.5 y 2.8; oficios-y-artesania.md 7; "
                   "trabajo-tiempos-y-rendimientos.md 10.4; revisión de Iria en demo-unreal.md 15.6, punto 4",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Blender +X = Unreal +X (la puerta); Unreal "
                    "invierte la Y: caja_unreal_cm y «unreal» de la distribución son los de Unreal. Las piezas de una "
                    "cabaña (SM_Int_D4_*, SM_Int_D5_*) tienen el pivote en el centro de la cabaña, en el suelo, y van "
                    "con ella; las sueltas, el suyo («pivote»).",
        "canales": {"UV_Metros": "UV0, metros de la superficie real",
                    "UV_Avance": "UV1: sin uso aquí (0)",
                    "Canales": "color de vértice lineal: R hollín u oscuro (paso pisado, tizne), G ceniza o barro, "
                               "B variación; en «brasas», B = cuánto brilla (emisivo = B × naranja × intensidad del "
                               "estado). Parámetro de material «Edad» (0 = la cabaña del año 1, recién hecha; 1 = tras uno o dos "
                               "inviernos de humo): escala el R de «suelo» y «hollin» y el color de «hollin» (de pardo "
                               "mate a negro con brillo); también debería escalar el R de la cara de dentro del barro y "
                               "de la cubierta (Antía). Las piezas con «edad_minima» 1 solo salen con Edad 1."},
        "slots": {s: cj.SLOTS[s][0] for s in used},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "nunca": "Ni chimenea, ni ventanas, ni velas o lucernas, ni mesa alta con sillas, ni cama alta, ni paja en "
                 "los lechos el año 1 (la que se sube va a la cubierta; el lecho es de helecho y brezo), ni salazones "
                 "ni hierbas de huerto (romero, ruda, salvia, laurel, lavanda), ni ratas, ni hórreo, ni maíz, patata o gallinas en ningún cesto, ni "
                 "calderos o clavos de hierro, ni espejos (300 a. C.; biblia y demo-unreal.md 15.6).",
        "estados": STATES,
        "piezas": [],
        "distribucion": {},
        "sitios": {},
    }
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["tipo"], "ficha": p["ficha"], "certeza": p["certeza"],
                 "pivote": p["pivote"], "estado": p["estado"], "colision": p["tipo"] in ("banco",),
                 "tareas": [], "capa": None, "lods": []}
        if p["diametro"]:
            entry["diametro_m"] = p["diametro"]
        if p["edad_minima"] is not None:
            entry["edad_minima"] = p["edad_minima"]
        if p["sustituye"]:
            entry["sustituye"] = p["sustituye"]
        if p["pregunta"]:
            entry["pregunta"] = p["pregunta"]
        for lod, m in zip(LODS, meshes):
            ob = cj.to_blender("%s_LOD%d" % (p["name"], lod), m, mats, sharp_deg=50.0)
            fname = "%s_LOD%d.fbx" % (p["name"], lod)
            me = ob.data
            me.calc_loop_triangles()
            co = np.array([v.co[:] for v in me.vertices])
            lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
            if solo is None or p["name"] in solo:
                cj.export_fbx(ob, os.path.join(OUT_DIR, fname))
            entry["lods"].append({
                "archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
                "slots": [mt.name for mt in me.materials],
                "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]],
                "caja_unreal_cm": [[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                                   [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)]]})
            bpy.data.objects.remove(ob)
        manifest["piezas"].append(entry)
    for D in SIZES:
        rows = []
        for q in placements(D):
            if q["set"] == "Objetos":
                assert q["pieza"] in obj_names, q["pieza"]
            pos = [round(q["x"] * 100, 1), round(q["y"] * 100, 1), round(q["z"] * 100, 1)]
            rows.append({"pieza": q["pieza"], "set": q["set"], "estado": q["estado"], "pos_cm": pos,
                         "yaw": round(q["yaw"], 1),
                         "unreal": {"ubicacion_cm": [pos[0], -pos[1], pos[2]], "yaw": round(-q["yaw"] % 360, 1)},
                         "que": q["que"]})
        manifest["distribucion"]["D%d" % D] = rows
        manifest["sitios"]["D%d" % D] = [
            {"gesto": g, "pos_cm": [round(r * math.cos(rad(a)) * 100, 1), round(r * math.sin(rad(a)) * 100, 1),
                                    round(z * 100, 1)],
             "mira_yaw": round(yw % 360, 1),
             "unreal": {"ubicacion_cm": [round(r * math.cos(rad(a)) * 100, 1), round(-r * math.sin(rad(a)) * 100, 1),
                                         round(z * 100, 1)], "yaw": round(-yw % 360, 1)}}
            for g, r, a, z, yw in spots(D)]
    manifest["presupuesto"] = {
        "por_cabana_LOD0": {"D%d" % D: sum(
            e["lods"][0]["triangulos"] for e in manifest["piezas"]
            if e["nombre"].startswith("SM_Int_D%d_" % D) and e["estado"] != "noche")
            + next(e for e in manifest["piezas"] if e["nombre"] == "SM_Int_Lar_Dia")["lods"][0]["triangulos"]
            for D in SIZES},
        "por_que": "Un interior entero a LOD0 (sin los objetos de Objetos) para el día; con los objetos suma unos "
                   "10 000 más. Solo se ve el de la cabaña donde está la cámara: el resto, LOD2 o nada. Antía fija el "
                   "tope en Unreal.",
    }
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


def comprobar():
    cj.OUT_DIR = OUT_DIR
    return cj.comprobar()


# ------------------------------------------------------------------------------------------------- sheet
VIEW_D = 5          # the views of the sheet are inside the 5 m hut; the plans show both
VIEWS = [
    dict(name="puerta", eye=(2.30, -0.12, 1.50), look=(-2.0, 0.45, 0.85), lens=17, exposure={"dia": 2.3, "velada": 1.4, "noche": 2.2},
         caption="Desde la puerta (de pie, ojos a 1,50 m)"),
    dict(name="banco", eye=(-1.25, 1.80, 1.08), look=(1.6, -0.9, 0.62), lens=17, exposure={"dia": 0.8, "velada": 1.0, "noche": 1.8},
         caption="Desde el banco (sentado, ojos a 1,08 m)"),
]


def shell_meshes(D, state):
    """The hut of game/Fuentes/Cabanas at LOD0 (same seeds as cabanas_juego.catalogue) for the sheet."""
    out = []
    for layer, fn in (("Postes", cj.hut_posts), ("Barro", cj.hut_daub), ("Cubierta", cj.hut_roof)):
        name = "SM_Vivienda_D%d_%s" % (D, layer)
        out.append((name, fn(D, 0, np.random.default_rng(cj.seed_of(name)))))
    if state == "dia":       # by night and in the evening the door is SM_Int_D<n>_Puerta_Cerrada (the layout)
        name = "SM_Vivienda_D%d_Puerta" % D
        out.append((name, cj.hut_door(D, 0, np.random.default_rng(cj.seed_of(name)))))
    return out


def preview_materials(state, edad=0.0):
    """cj.materials plus the looks the library materials will do in Unreal: embers emissive by B, glossy soot and
    burnished pottery."""
    mats = cj.materials()
    nt = mats["brasas"].node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    attr = nt.nodes.new("ShaderNodeAttribute")
    attr.attribute_name = "Canales"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(attr.outputs["Color"], sep.inputs["Color"])
    k = nt.nodes.new("ShaderNodeMath")
    k.operation = "POWER"
    k.inputs[1].default_value = 2.0
    nt.links.new(sep.outputs[2], k.inputs[0])
    s = nt.nodes.new("ShaderNodeMath")
    s.operation = "MULTIPLY"
    s.inputs[1].default_value = 1.6 if state == "noche" else 2.2
    nt.links.new(k.outputs[0], s.inputs[0])
    bsdf.inputs["Emission Color"].default_value = (1.0, 0.24, 0.035, 1.0)
    nt.links.new(s.outputs[0], bsdf.inputs["Emission Strength"])
    try:     # the light of the embers is the point light; the emissive mesh is only seen (much faster)
        mats["brasas"].cycles.emission_sampling = "NONE"
    except Exception:  # noqa: BLE001
        pass
    for slot, rough in (("hollin", 0.9 - 0.55 * edad), ("ceramica", 0.5), ("carne", 0.5)):
        for nd in mats[slot].node_tree.nodes:
            if nd.type == "BSDF_PRINCIPLED":
                nd.inputs["Roughness"].default_value = rough
    # Edad: how much of R (trodden, soot) shows on the floor and the thatch ends, and the colour of the soot
    for slot in ("suelo", "hollin"):
        for nd in mats[slot].node_tree.nodes:
            if nd.type == "MATH" and nd.operation == "MULTIPLY_ADD" and abs(nd.inputs[1].default_value + 0.6) < 1e-6:
                nd.inputs[1].default_value = -0.6 * (0.3 + 0.7 * edad)
            if slot == "hollin" and nd.type == "RGB":
                a, b = np.array(cj.SLOTS["hollin"][1]), np.array((0.012, 0.010, 0.009))
                nd.outputs[0].default_value = (*(a + (b - a) * edad), 1.0)
    return mats


def place_mesh(name, m, mats, x, y, z, yaw):
    from mathutils import Euler, Vector
    ob = cj.to_blender(name, m, mats, sharp_deg=50.0)
    ob.location = Vector((x, y, z))
    ob.rotation_euler = Euler((0.0, 0.0, rad(yaw)), "XYZ")
    return ob


def smoke_volume(sc, D, state):
    """Smoke kept under the roof: density rising from almost nothing at the eyes to thick under the thatch."""
    import bpy
    Ri, Rc, Ro, apex = dims(D)
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=Ri - 0.03, depth=apex, location=(0, 0, apex / 2))
    ob = bpy.context.active_object
    ob.name = "humo"
    mat = bpy.data.materials.new("humo")
    mat.use_nodes = True
    nt = mat.node_tree
    for nd in list(nt.nodes):
        if nd.type == "BSDF_PRINCIPLED":
            nt.nodes.remove(nd)
    out = next(nd for nd in nt.nodes if nd.type == "OUTPUT_MATERIAL")
    vol = nt.nodes.new("ShaderNodeVolumePrincipled")
    vol.inputs["Color"].default_value = (0.42, 0.41, 0.40, 1.0)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sepz = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sepz.inputs[0])
    mr = nt.nodes.new("ShaderNodeMapRange")
    mr.interpolation_type = "SMOOTHSTEP"
    k = 0.6 if state == "noche" else 1.0
    mr.inputs["From Min"].default_value = 1.7 - apex / 2
    mr.inputs["From Max"].default_value = 3.3 - apex / 2
    mr.inputs["To Min"].default_value = 0.055 * k
    mr.inputs["To Max"].default_value = 0.9 * k
    nt.links.new(sepz.outputs["Z"], mr.inputs["Value"])
    nt.links.new(mr.outputs["Result"], vol.inputs["Density"])
    nt.links.new(vol.outputs[0], out.inputs["Volume"])
    ob.data.materials.append(mat)
    try:
        mat.cycles.volume_step_rate = 4.0
    except Exception:  # noqa: BLE001
        pass
    ob.visible_shadow = False
    return ob


EDAD_LAMINA = 0.0      # the sheet shows the hut of the year 1


def shown(q, state, edad):
    """A row of the layout in this state and at this age of the hut."""
    if q["estado"] != "ambos" and state not in q["estado"].split("+"):
        return False
    return not (q["pieza"].endswith("_Harapos") and edad < 1)


def render_view(built, objs, view, state, res, samples, threads, out):
    import bpy
    from mathutils import Vector
    D = VIEW_D
    sc = cj.reset_scene()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.volume_bounces = 0
    sc.cycles.max_bounces = 6
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = view["exposure"][state]     # the eye adapted to what it looks at
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    if state == "dia":
        bg.inputs[0].default_value = (0.55, 0.62, 0.72, 1)
        bg.inputs[1].default_value = 3.2
    else:
        bg.inputs[0].default_value = (0.006, 0.008, 0.014, 1)
        bg.inputs[1].default_value = 1.0
    mats = preview_materials(state, EDAD_LAMINA)
    ground = bpy.data.materials.new("fuera")
    ground.use_nodes = True
    ground.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.13, 0.11, 0.075, 1)
    me = bpy.data.meshes.new("fuera")
    me.from_pydata([(-60, -60, -0.03), (60, -60, -0.03), (60, 60, -0.03), (-60, 60, -0.03)], [], [(0, 1, 2, 3)])
    me.materials.append(ground)
    gob = bpy.data.objects.new("fuera", me)
    sc.collection.objects.link(gob)
    for name, m in shell_meshes(D, state):
        place_mesh(name, m, mats, 0, 0, 0, 0)
    by = {p["name"]: meshes for p, meshes in built}
    by.update(objs)
    for q in placements(D):
        if not shown(q, state, EDAD_LAMINA):
            continue
        place_mesh(q["pieza"], by[q["pieza"]][0], mats, q["x"], q["y"], q["z"], q["yaw"])
    smoke_volume(sc, D, state)
    # the embers' light: by day over the open embers; by night three small ones at the foot of the ash mound,
    # where the banked embers peek out (one over the mound lights its top like a lamp)
    lights = [((0, 0, 0.30), 3.0, 0.18)] if state == "dia" else [((0, 0, 0.28), 7.0, 0.2)] if state == "velada" else \
        [((0.36 * math.cos(rad(a)), 0.36 * math.sin(rad(a)), 0.10), 1.3, 0.16) for a in (40, 160, 280)]
    for k, (loc, energy, size) in enumerate(lights):
        light = bpy.data.lights.new("brasas%d" % k, "POINT")
        light.energy = energy
        light.color = (1.0, 0.27, 0.06) if state == "noche" else (1.0, 0.36, 0.1)
        light.shadow_soft_size = size
        lo = bpy.data.objects.new("brasas%d" % k, light)
        lo.location = loc
        sc.collection.objects.link(lo)
    # another hut of the castro, outside, seen through the door
    for name, m in shell_meshes(4, "dia"):
        place_mesh(name + "_fuera", m, mats, 9.6, -3.4, 0, 200)
    if state == "dia":
        sun = bpy.data.lights.new("sol", "SUN")
        sun.energy = 5.0
        sun.angle = math.radians(1.5)
        so = bpy.data.objects.new("sol", sun)
        sc.collection.objects.link(so)
        az, el = rad(-18), rad(26)
        dvec = Vector((-math.cos(el) * math.cos(az), -math.cos(el) * math.sin(az), -math.sin(el)))
        so.rotation_euler = dvec.to_track_quat("-Z", "Y").to_euler()
    cam = bpy.data.cameras.new("cam")
    cam.lens = view["lens"]
    cam.clip_start = 0.05
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector(view["eye"])
    co.rotation_euler = (Vector(view["look"]) - co.location).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)


# ----------------------------------------------------------------------------------------- the plan
LABELS = {"SM_Telar": "telar", "SM_Int_Telar_Desmontado": "telar desmontado", "SM_Herr_Cantaro": "cántaro de agua", "SM_Int_Clavijas": "clavijas", "SM_Hoz": "hoz", "SM_Piel_Lecho": "piel",
          "SM_Vasija_Grande": "vasija", "SM_Cesto_Tapado": "cesto tapado", "SM_Molino_Vaiven": "molino",
          "SM_Cesto": "cesto", "SM_Cuenco": "cuenco", "SM_Int_Lena": "leña", "SM_Cesto_Espalda": "cesto de espalda",
          "SM_Olla": "olla"}


def hull(pts):
    pts = sorted(set(map(tuple, np.round(pts, 4))))
    if len(pts) < 3:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def plan(D, built, objs, scale_px, legend):
    """Measured plan of the interior of the D m hut, drawn from the meshes themselves (the footprint of each piece
    is the convex hull of its LOD1 seen from above; the beds and the bench, their own outline)."""
    from PIL import Image, ImageDraw
    Ri, Rc, Ro, apex = dims(D)
    size = int((2 * Ro + 1.9) * scale_px)
    img = Image.new("RGB", (size, size), (238, 230, 214))
    d = ImageDraw.Draw(img)
    c = size / 2

    def px(x, y):          # +X (the door) to the right, +Y up
        return (c + x * scale_px, c - y * scale_px)
    ink, soft = (52, 38, 26), (120, 100, 78)
    fnt, small = font("Inter-Regular", 18), font("Inter-Regular", 15)
    # the wall
    h = cj.door_half(Rc)
    ring = [px(Ro * math.cos(a), Ro * math.sin(a)) for a in np.linspace(h, 2 * math.pi - h, 120)] + \
           [px(Ri * math.cos(a), Ri * math.sin(a)) for a in np.linspace(2 * math.pi - h, h, 120)]
    d.polygon(ring, fill=(176, 150, 118), outline=ink)
    for k in range(cj.posts_count(Rc)):
        a = cj.around(Rc, k + 0.5, cj.posts_count(Rc))
        x, y = px(Rc * math.cos(a), Rc * math.sin(a))
        d.ellipse((x - 4, y - 4, x + 4, y + 4), fill=(90, 64, 40))
    by = {p["name"]: meshes for p, meshes in built}
    by.update(objs)
    fills = {"Banco": (205, 182, 150), "Yacijas": (196, 168, 120)}
    bed_labels = []
    for part in ("Banco", "Yacijas"):
        if part == "Banco":
            b0, b1 = (rad(x) for x in LAYOUT[D]["bench"])
            poly = [px(Ri * math.cos(a), Ri * math.sin(a)) for a in np.linspace(b0, b1, 40)] + \
                   [px((Ri - BENCH_D) * math.cos(a), (Ri - BENCH_D) * math.sin(a)) for a in np.linspace(b1, b0, 40)]
            d.polygon(poly, fill=fills[part], outline=ink)
        else:
            for kind, d0, d1, w in LAYOUT[D]["beds"]:
                r2, r1 = Ri - 0.03, Ri - 0.03 - w
                poly = [px(r2 * math.cos(a), r2 * math.sin(a)) for a in np.linspace(rad(d0), rad(d1), 30)] + \
                       [px(r1 * math.cos(a), r1 * math.sin(a)) for a in np.linspace(rad(d1), rad(d0), 30)]
                d.polygon(poly, fill=fills[part], outline=ink)
                am, rm = rad((d0 + d1) / 2 + (d1 - d0) * 0.22), (r1 + r2) / 2
                bed_labels.append((("lecho %.2f × %.2f" % (w, rad(d1 - d0) * rm)).replace(".", ","),
                                   px(rm * math.cos(am), rm * math.sin(am))))
    # hearth
    for r, f in ((0.72, (150, 140, 128)), (0.56, (186, 150, 112)), (0.36, (205, 200, 192))):
        x0, y0 = px(-r, r)
        x1, y1 = px(r, -r)
        d.ellipse((x0, y0, x1, y1), fill=f, outline=ink)
    x, y = px(0, 0)
    t = "hogar Ø 1,12"
    d.text((x - d.textlength(t, font=small) / 2, y - 8), t, font=small, fill=ink)
    # the free pieces
    for q in placements(D):
        if not shown(q, "dia", 0.0) or q["pieza"] not in LABELS:
            continue
        m = by[q["pieza"]][1]
        V = np.asarray(m.v)[:, :2]
        R = rot_z(q["yaw"])[:2, :2]
        W = V @ R.T + np.array([q["x"], q["y"]])
        poly = [px(*p) for p in hull(W)]
        if len(poly) >= 3:
            d.polygon(poly, fill=(214, 198, 172), outline=ink)
        cx, cy = np.mean(W, axis=0)
        label = LABELS[q["pieza"]]
        if label not in legend:
            legend.append(label)
        k = legend.index(label) + 1
        x, y = px(cx, cy)
        d.ellipse((x - 10, y - 10, x + 10, y + 10), fill=(250, 244, 232), outline=ink)
        t = str(k)
        d.text((x - d.textlength(t, font=small) / 2, y - 9), t, font=small, fill=ink)
    for t, (x, y) in bed_labels:
        tw = d.textlength(t, font=small)
        d.rectangle((x - tw / 2 - 3, y - 9, x + tw / 2 + 3, y + 10), fill=(238, 230, 214))
        d.text((x - tw / 2, y - 8), t, font=small, fill=ink)
    # the pole over the hearth (dashed, it is above)
    pa = rafter_point(D, 0, POLE_Z + 0.08)
    pb = rafter_point(D, 7, POLE_Z + 0.08)
    for t0 in np.arange(0, 1, 0.06):
        p0 = pa + (pb - pa) * t0
        p1 = pa + (pb - pa) * min(t0 + 0.035, 1)
        d.line([px(*p0[:2]), px(*p1[:2])], fill=soft, width=3)
    mid = pa + (pb - pa) * 0.13
    t = ("colgadero a %.1f m (encima)" % POLE_Z).replace(".", ",")
    x, y = px(*mid[:2])
    d.text((x - d.textlength(t, font=small) / 2, y - 26), t, font=small, fill=soft)
    # dimensions: the inside diameter across, the door, the bench depth
    y_dim = -Ro - 0.35
    x0, yy = px(-Ri, y_dim)
    x1, _ = px(Ri, y_dim)
    d.line([(x0, yy), (x1, yy)], fill=ink, width=2)
    for x in (x0, x1):
        d.line([(x, yy - 8), (x, yy + 8)], fill=ink, width=2)
        d.line([(x, yy), (x, px(0, -math.sqrt(max(Ri * Ri - (abs(x - c) / scale_px) ** 2, 0)))[1])], fill=soft)
    t = "%.2f m por dentro" % (2 * Ri)
    t = t.replace(".", ",")
    d.text(((x0 + x1) / 2 - d.textlength(t, font=fnt) / 2, yy + 8), t, font=fnt, fill=ink)
    xd, y0 = px(Ro + 0.25, -cj.DOOR_W / 2)
    _, y1 = px(Ro + 0.25, cj.DOOR_W / 2)
    d.line([(xd, y0), (xd, y1)], fill=ink, width=2)
    for y in (y0, y1):
        d.line([(xd - 8, y), (xd + 8, y)], fill=ink, width=2)
    d.text((xd + 10, (y0 + y1) / 2 - 30), "puerta", font=small, fill=ink)
    d.text((xd + 10, (y0 + y1) / 2 - 10), "0,90", font=small, fill=ink)
    b0, b1 = LAYOUT[D]["bench"]
    am = rad((b0 + b1) / 2)
    pin, pout = px((Ri - BENCH_D) * math.cos(am), (Ri - BENCH_D) * math.sin(am)), px(Ri * math.cos(am), Ri * math.sin(am))
    d.line([pin, pout], fill=ink, width=2)
    t = "banco 0,42 de fondo, 0,40 de alto"
    x, y = px((Ri - BENCH_D - 0.15) * math.cos(am), (Ri - BENCH_D - 0.15) * math.sin(am))
    d.text((x - d.textlength(t, font=small) / 2, y), t, font=small, fill=ink)
    title = "Cabaña de %d m" % D
    d.text((14, 10), title, font=font("Inter-SemiBold", 24), fill=ink)
    return img


def font(name, size):
    from PIL import ImageFont
    for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


STATE_WORDS = {"dia": "de día, puerta abierta", "velada": "la velada, lumbre viva y baja",
               "noche": "de noche, brasas tapadas"}


def compose(renders, plans, legend, out_path):
    """renders: [(path, caption)] in rows of three (day, evening, night)."""
    from PIL import Image, ImageDraw
    W, pad = 2400, 40
    rw = (W - 4 * pad) // 3
    rh = rw * 9 // 16
    ph = max(p.size[1] for p in plans)
    rows = (len(renders) + 2) // 3
    H = 170 + rows * (rh + 60) + 70 + ph + 420
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((pad, 22), "Dentro de la cabaña del año 1 · de día, en la velada y de noche",
           font=font("Caladea-Bold", 50), fill=(236, 228, 214))
    d.text((pad, 88), "Render de Blender en la nube con las mallas del juego (game/Fuentes/Interiores, Cabanas, Objetos y "
           "Herramientas) y materiales provisionales por canal: NO es Unreal. Cabaña de 5 m recién hecha (Edad 0); 17 mm.",
           font=font("Caladea-Italic", 27), fill=(196, 186, 168))
    d.text((pad, 124), "El interior oscuro es lo realista: sin ventanas, la luz entra por la puerta; en la velada, la lumbre "
           "baja; de noche, solo las brasas tapadas. Ni la gente ni el humo que se mueve están aquí.",
           font=font("Caladea-Italic", 27), fill=(196, 186, 168))
    y = 170
    small = font("Inter-Regular", 20)
    lab = font("Inter-SemiBold", 24)
    for r in range(rows):
        for c in range(3):
            if r * 3 + c >= len(renders):
                break
            path, cap = renders[r * 3 + c]
            img = Image.open(path).convert("RGB").resize((rw, rh))
            x = pad + c * (rw + pad)
            out.paste(img, (x, y))
            d.text((x, y + rh + 8), cap, font=small, fill=(206, 196, 178))
        y += rh + 60
    d.text((pad, y), "Planta acotada (desde las mallas; metros; de día). La puerta, a la derecha (orientación real sin "
           "verificar); las vistas del banco miran a ella y al telar.", font=lab, fill=(214, 204, 186))
    y += 46
    x = pad
    for p in plans:
        out.paste(p, (x, y))
        x += p.size[0] + pad
    ly = y + 10
    d.text((x, ly), "Objetos", font=lab, fill=(214, 204, 186))
    ly += 40
    for k, name in enumerate(legend):
        d.text((x, ly), "%d  %s" % (k + 1, name), font=small, fill=(206, 196, 178))
        ly += 30
    ly += 16
    for line in ("De noche: el sayo pasa de la clavija", "al lecho y el hacha entra y cuelga", "de la tercera clavija."):
        d.text((x, ly), line, font=small, fill=(176, 166, 148))
        ly += 28
    y += ph + 30
    notes = [
        "Lechos de hoja o rama en el suelo y dormir en el sayo; asientos construidos junto a las paredes, por edad y rango: lo dice "
        "Estrabón (III 3, 7) de los montañeses del norte en general, desde Roma.",
        "CONSENSO: molino de vaivén, cerámica a mano y oscura, grano dentro de casa (Alto do Castro); pesas de telar y fusayolas en los "
        "castros. RECONSTRUCCIÓN: el hogar en el suelo con placa de barro y piedras (algunas",
        "hincadas), sin chimenea; el banco de tierra con bordillo; helecho y brezo secos en los lechos el año 1 (sin paja en ellos); el "
        "lecho ancho a 61-76 cm o más de la placa del hogar; el telar de pesas junto a la puerta",
        "(desmontado en la de 4 m); las clavijas; la vara con carne de cerdo ahumada sin sal y manojos de saúco, malva y milenrama (débil); "
        "la piel vieja en la puerta de noche; la velada; el sitio de cada cosa.",
        "La cabaña es nueva: hollín y suelo pisado los da el parámetro Edad del material (0 aquí). Sin chimenea, ventanas, lucernas, "
        "mesas, camas altas, salazones, hierro de más ni espejos. Dictamen de Iria: game/Fuentes/Interiores/README.md.",
        "Mallas propias (tools/render/interiores_juego.py), LOD0 a 1 m, LOD1 a 5 m y LOD2 desde la puerta; la distribución, los estados de "
        "luz y los sitios de los gestos, en el manifiesto. Nada sale de otros juegos.",
    ]
    for line in notes:
        d.text((pad, y), line, font=font("Inter-Regular", 21), fill=(190, 180, 162))
        y += 38
    out = out.crop((0, 0, W, y + 20))
    out.save(out_path, quality=88)


def render_list(tmp):
    caps = {v["name"]: v["caption"] for v in VIEWS}
    return [(v["name"], st, os.path.join(tmp, "int_%s_%s.png" % (v["name"], st)),
             "%s · %s" % (caps[v["name"]], STATE_WORDS[st])) for v in VIEWS for st in ("dia", "velada", "noche")]


def lamina(built, prueba, threads, tmp, solo=None):
    os.makedirs(tmp, exist_ok=True)
    objs = objects_built()
    res = (480, 270) if prueba else (800, 450)
    samples = 16 if prueba else 24
    todo = render_list(tmp)
    for name, st, out, _cap in todo:
        if solo and "%s_%s" % (name, st) not in solo:
            continue
        view = next(v for v in VIEWS if v["name"] == name)
        render_view(built, objs, view, st, res, samples, threads, out)
    legend = []
    plans = [plan(D, built, objs, 104, legend) for D in SIZES]
    compose([(out, cap) for _n, _s, out, cap in todo], plans, legend, SHEET)
    print("lámina:", SHEET)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--prueba", action="store_true", help="the sheet small and at 16 samples")
    ap.add_argument("--solo-lamina", action="store_true", help="do not write the FBX (only the sheet)")
    ap.add_argument("--solo-planta", action="store_true", help="only redo the plans with the renders already in --tmp")
    ap.add_argument("--vistas", help="only these renders, e.g. banco_noche,puerta_dia (the rest from --tmp)")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--solo", help="only write the FBX of these pieces (comma list); the manifest is always whole")
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--tmp", default=os.environ.get("LAMINA_TMP", "/tmp/interiores"))
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if args.comprobar:
        return 0 if comprobar() else 1
    built = build_all()
    ok = True
    if not (args.solo_lamina or args.solo_planta):
        write_all(built, set(args.solo.split(",")) if args.solo else None)
        ok = comprobar()
    if args.solo_planta:
        lamina(built, args.prueba, args.threads, args.tmp, solo={"ninguna"})
    elif args.lamina:
        lamina(built, args.prueba, args.threads, args.tmp, solo=set(args.vistas.split(",")) if args.vistas else None)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
