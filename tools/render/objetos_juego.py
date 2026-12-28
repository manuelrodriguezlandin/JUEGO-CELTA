"""Game-ready objects of daily life for Unreal (U2-U3, docs/diseno/demo-unreal.md 4.2, fila «Objetos»): saddle quern
and its rubbing stone, warp-weighted loom, hand-made dark pottery (storage jar, cooking pot, bowl), iron sickle,
iron axe, baskets (back basket, round basket, covered basket) and hides (sheepskin bedding, hide on a frame).

Same contract as the huts (tools/render/cabanas_juego.py): one FBX per piece and LOD (LOD0-2), 1 unit = 1 cm, Z up,
Blender +X = Unreal +X (the front, the side the user stands at, looks to +X), one material slot per surface, UV0 in
metres, UV1 and the colour attribute "Canales" (R soot or dark, G mud, B variation). Pivot on the ground at the centre,
except the tools held in the hand (hoz, hacha, molino_mano), whose pivot is the grip ("pivote" in the manifest).
In the loom, UV1.u of the woven cloth is how far down it is woven: "Avance" of MI_lana_tejida shows the cloth
half made.

The shapes follow the cut of the hut (tools/render/cabana_corte.py, cabana_noche.py) that Iria reviewed on 16-17-12
and the bible (docs/arte/biblia-visual.md 4.1, 4.3; docs/historia/04-hierro-castreno/decoracion-y-objetos-personales.md
and economia-dieta-y-calendario.md). Consensus: saddle quern of granite, clay loom weights and spindle whorls,
hand-made pottery, iron sickles and axes in the Iron Age II; everything else (exact shapes and sizes, baskets,
hides, the frame) is reconstruction. No wheel-made, stamped or glazed pottery, no rotary quern (300 BC).

Needs Blender as a Python module. Usage:
  python tools/render/objetos_juego.py                # FBX + manifest (about 5 s)
  python tools/render/objetos_juego.py --previa       # and the check sheet docs/capturas/render/objetos-juego.jpg
  python tools/render/objetos_juego.py --comprobar    # re-read the FBX files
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

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Objetos")
PREVIEW = os.path.join(ROOT, "docs", "capturas", "render", "objetos-juego.jpg")
OBJ_SLOTS = {
    "ceramica": ("cerámica a mano, oscura y bruñida (sin torno, sin estampillar, sin vidriar)", (0.035, 0.030, 0.025), 0.6),
    "barro_cocido": ("barro cocido claro de las pesas del telar", (0.22, 0.12, 0.06), 0.9),
    "hierro": ("hierro forjado, gastado, con el filo vivo", (0.035, 0.033, 0.032), 0.5),
    "cesteria": ("mimbre y varas de avellano tejidas (castaño no)", (0.20, 0.14, 0.08), 0.85),
    "cuero": ("cuero curtido con corteza de roble: correas, lado de la carne de las pieles", (0.10, 0.065, 0.04), 0.7),
    "piel": ("piel con el pelo: vellón de oveja o pelo de vaca", (0.12, 0.08, 0.05), 0.95),
    "lana_tejida": ("paño de lana en el telar y la urdimbre", (0.30, 0.25, 0.17), 0.95),
}
cj.SLOTS.update(OBJ_SLOTS)
LODS = cj.LODS
SEG = {0: 1.0, 1: 0.55, 2: 0.3}
BASE_COL = (0.0, 0.0, 0.5)


def nseg(n, lod, low=4):
    return max(low, int(round(n * SEG[lod])))


# ---------------------------------------------------------------------------------------------- helpers
def lathe(m, prof, seg, slot, rng, jitter=0.0, col=None, squash_y=1.0, bumps=None):
    """Surface of revolution of prof [(r, z)...]; r = 0 at an end closes it with a fan. UV0: u = metres round the
    mean radius, v = metres along the profile; UV1: u = angle (0-1), v = z / height. col(r, z, a) -> channels."""
    zmax = max(z for _r, z in prof) or 1.0
    rmean = float(np.mean([r for r, _z in prof])) or 0.05
    along = [0.0]
    for (r0, z0), (r1, z1) in zip(prof[:-1], prof[1:]):
        along.append(along[-1] + math.hypot(r1 - r0, z1 - z0))
    ph = rng.uniform(0, 2 * math.pi, 3)
    rings = []
    for i, (r, z) in enumerate(prof):
        row = []
        for j in range(seg):
            a = 2 * math.pi * j / seg
            k = 1.0 + jitter * (math.sin(2 * a + ph[0]) * 0.6 + math.sin(3 * a + ph[1] + 4 * z) * 0.4)
            if bumps:
                k *= bumps(z, a)
            p = (r * k * math.cos(a), r * k * math.sin(a) * squash_y, z + jitter * 0.3 * r * math.sin(a + ph[2]))
            row.append(m.vert(p, col(r, z, a) if col else BASE_COL))
        rings.append(row)

    def uv0(i, j):
        return (2 * math.pi * rmean * j / seg, along[i])

    def uv1(i, j):
        return (j / seg, prof[i][1] / zmax)

    for i in range(len(prof) - 1):
        for j in range(seg):
            j1 = (j + 1) % seg
            ju = j + 1  # unwrapped u for the seam
            q = [(i, j), (i + 1, j), (i + 1, j1), (i, j1)]
            qu = [(i, j), (i + 1, j), (i + 1, ju), (i, ju)]
            if prof[i][0] == 0:
                m.face([rings[i][0], rings[i + 1][j], rings[i + 1][j1]], slot,
                       [uv0(*qu[0]), uv0(*qu[1]), uv0(*qu[2])], [uv1(*qu[0]), uv1(*qu[1]), uv1(*qu[2])])
            elif prof[i + 1][0] == 0:
                m.face([rings[i][j], rings[i + 1][0], rings[i][j1]], slot,
                       [uv0(*qu[0]), uv0(*qu[1]), uv0(*qu[3])], [uv1(*qu[0]), uv1(*qu[1]), uv1(*qu[3])])
            else:
                m.face([rings[a][b] for a, b in q], slot, [uv0(*x) for x in qu], [uv1(*x) for x in qu])
    return rings


def with_wall(outer, t):
    """Outer profile (from the base centre up to the rim) and its inner wall back down to the inside bottom."""
    inner = [(max(0.0, r - t), max(z, t)) for r, z in reversed(outer[1:])]
    inner[-1] = (inner[-1][0], t)
    return outer + inner + [(0.0, t)]


def box_loft(m, sections, slot, col=BASE_COL):
    """Loft of rectangles: sections [(centre, axis_u, half_u, axis_v, half_v)...], closed at both ends."""
    rings = []
    for c, au, hu, av, hv in sections:
        c, au, av = (np.asarray(x, float) for x in (c, au, av))
        rings.append([m.vert(c + au * su * hu + av * sv * hv, col) for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    along = [0.0]
    for a, b in zip(sections[:-1], sections[1:]):
        along.append(along[-1] + float(np.linalg.norm(np.asarray(b[0]) - np.asarray(a[0]))))
    for i in range(len(rings) - 1):
        for j in range(4):
            j1 = (j + 1) % 4
            m.face([rings[i][j], rings[i + 1][j], rings[i + 1][j1], rings[i][j1]], slot,
                   [(j * 0.05, along[i]), (j * 0.05, along[i + 1]), (j * 0.05 + 0.05, along[i + 1]), (j * 0.05 + 0.05, along[i])])
    for ring, flip in ((rings[0], True), (rings[-1], False)):
        ids = ring[::-1] if flip else ring
        m.face(ids, slot, [(0, 0), (0.05, 0), (0.05, 0.05), (0, 0.05)])


def ellipsoid(m, c, radii, slot, lod, yaw=0.0, seg=12, rings=6, col=BASE_COL, low=4):
    seg, rings = nseg(seg, lod, low), nseg(rings, lod, 3)
    c = np.asarray(c, float)
    cy, sy = math.cos(yaw), math.sin(yaw)
    ids = []
    for i in range(rings + 1):
        th = math.pi * i / rings
        row = []
        for j in range(seg):
            ph = 2 * math.pi * j / seg
            x, y, z = (math.sin(th) * math.cos(ph) * radii[0], math.sin(th) * math.sin(ph) * radii[1],
                       math.cos(th) * radii[2])
            row.append(m.vert(c + (x * cy - y * sy, x * sy + y * cy, z), col))
        ids.append(row)
    for i in range(rings):
        for j in range(seg):
            j1 = (j + 1) % seg
            m.face([ids[i][j], ids[i + 1][j], ids[i + 1][j1], ids[i][j1]], slot,
                   [(j * 0.03, i * 0.03), (j * 0.03, i * 0.03 + 0.03), (j * 0.03 + 0.03, i * 0.03 + 0.03), (j * 0.03 + 0.03, i * 0.03)])


def pole(m, a, b, r, lod, slot="madera", sides=8, col=BASE_COL):
    cj.tube(m, [a, b], [r, r * 0.92], nseg(sides, lod, 4), slot, col=col)


# --------------------------------------------------------------------------------------------- pieces
def quern(lod, rng):
    """Saddle quern (molino de vaivén, barquiforme): granite slab 60 x 34 x 13 cm, the top hollowed across and
    rising at both ends; the rubbing stone is SM_Molino_Mano."""
    m = cj.Mesh()
    nx, ny = nseg(14, lod), nseg(8, lod)
    L, W = 0.353, 0.19
    ids = []
    for i in range(nx + 1):
        row = []
        for j in range(ny + 1):
            x, y = -L + 2 * L * i / nx, -W + 2 * W * j / ny
            e = (x / L) ** 2 + (y / W) ** 2
            top = 0.13 + 0.035 * (x / L) ** 2 - 0.03 * max(0.0, 1 - (y / W) ** 2) * (1 - 0.6 * (x / L) ** 2)
            p = (x * (1 - 0.15 * e), y * (1 - 0.1 * e), top * (1 - 0.5 * max(0.0, e - 0.6)))
            worn = max(0.0, 1 - (y / W) ** 2) * (1 - (x / L) ** 2)
            row.append(m.vert(p, (0.0, 0.0, 0.5 + 0.4 * worn)))   # B: the polished, floury hollow
        ids.append(row)
    for i in range(nx):
        for j in range(ny):
            q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            m.face([ids[a][b] for a, b in q], "piedra", [(m.v[ids[a][b]][0], m.v[ids[a][b]][1]) for a, b in q])
    edge = [(i, 0) for i in range(nx + 1)] + [(nx, j) for j in range(1, ny + 1)] + \
           [(i, ny) for i in range(nx - 1, -1, -1)] + [(0, j) for j in range(ny - 1, 0, -1)]
    low = []
    for a, b in edge:
        p = np.array(m.v[ids[a][b]])
        low.append(m.vert((p[0] * 1.02, p[1] * 1.02, -0.02), (0.3, 0.4, 0.5)))
    for k in range(len(edge)):
        k1 = (k + 1) % len(edge)
        a, b = edge[k], edge[k1]
        m.face([ids[a[0]][a[1]], low[k], low[k1], ids[b[0]][b[1]]], "piedra", [(k * 0.05, 0.13), (k * 0.05, 0), (k * 0.05 + 0.05, 0), (k * 0.05 + 0.05, 0.13)])
    if lod < 2:
        ellipsoid(m, (0.06, 0, 0.165), (0.075, 0.13, 0.045), "piedra", lod)   # the rubbing stone at rest on it
    return m


def quern_hand(lod, rng):
    """Rubbing stone of the quern, 26 x 15 x 9 cm, held in both hands across the slab; pivot at its centre."""
    m = cj.Mesh()
    cj.blob(m, (0, 0, 0), (0.075, 0.13, 0.045), "piedra", rng, sub=(2, 1, 0)[lod], rough=0.08, flat_bottom=False)
    return m


def loom(lod, rng):
    """Warp-weighted loom leaning back on the wall (top towards -X): uprights 1.7 m, 1.15 m apart, cloth beam,
    a band of woven cloth (UV1.u = how far down it is woven), heddle rod, warp in bundles and clay weights."""
    m = cj.Mesh()
    width, lean, tall = 1.15, 0.46, 1.68
    tops = []
    for s in (-1, 1):
        p0, p1 = np.array([0.0, s * width / 2, 0.0]), np.array([-lean, s * width / 2, tall])
        pole(m, p0, p1, 0.04, lod)
        tops.append(p1)
    up = (tops[0] - np.array([0.0, -width / 2, 0.0]))
    up /= np.linalg.norm(up)
    face = np.array([up[2], 0.0, -up[0]])             # out of the loom plane, towards +X
    pole(m, tops[0] + (0, -0.12, -0.08), tops[1] + (0, 0.12, -0.08), 0.045, lod)
    c0 = 0.5 * (tops[0] + tops[1]) - (0, 0, 0.08) + face * 0.03
    cloth = 0.62
    nx, ny = nseg(20, lod), nseg(8, lod, 2)
    for side in (1, -1):   # two sheets 3 mm apart: faces sharing vertices would be merged away
        ids = []
        for i in range(nx + 1):
            row = []
            for j in range(ny + 1):
                y = -width / 2 + 0.09 + (width - 0.18) * i / nx
                d = cloth * j / ny
                row.append(m.vert(c0 + np.array([0, y, 0]) - up * d + face * (0.01 * math.sin(i * 1.3) + side * 0.0015),
                                  (0.0, 0.0, 0.5)))
            ids.append(row)
        for i in range(nx):
            for j in range(ny):
                q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
                if side < 0:
                    q = q[::-1]
                uv0 = [((width - 0.18) * a / nx, cloth * b / ny) for a, b in q]
                uv1 = [(b / ny, a / nx) for a, b in q]
                m.face([ids[a][b] for a, b in q], "lana_tejida", uv0, uv1)
    hz = 0.95
    h0 = np.array([-lean * hz / tall, 0, hz]) + face * 0.12
    pole(m, h0 - (0, width / 2 + 0.05, 0), h0 + (0, width / 2 + 0.05, 0), 0.017, lod, sides=6)
    # Weights: about 30 in two staggered rows (Iria, 21-12: 25-40 for a loom this wide; the proportion is a
    # reconstruction). Truncated pyramids of fired clay: the shape of the Alto do Castro weight is not published.
    n_w = (30, 30, 15)[lod]
    bottom = c0 - up * 0.30
    for k in range(n_w):
        row = k % 2 if lod < 2 else 0
        y = -width / 2 + 0.10 + (width - 0.20) * k / (n_w - 1)
        wz = 0.22 + 0.07 * row
        base = np.array([-lean * wz / tall + 0.035 - 0.07 * row, y, wz - 0.07])
        top = base + (0, 0, 0.13)
        cj.tube(m, [bottom + (0, y, 0), top + (0, 0, 0.01)], [0.003, 0.003], 3, "lana_tejida")
        box_loft(m, [(base, (1, 0, 0), 0.022, (0, 1, 0), 0.033), (top, (1, 0, 0), 0.012, (0, 1, 0), 0.017)],
                 "barro_cocido")
    if lod < 2:   # the sword-beater, plain wood, across the warp under the cloth
        fz = c0[2] - cloth - 0.04
        ellipsoid(m, np.array([-lean * fz / tall, 0, fz]) + face * 0.05, (0.006, 0.30, 0.022), "madera", lod, seg=10, rings=4)
    return m


POTS = {
    # outer profile from the base centre to the rim (m), wall thickness
    "grande": ([(0, 0), (0.10, 0), (0.17, 0.08), (0.23, 0.26), (0.22, 0.40), (0.16, 0.50), (0.15, 0.53), (0.17, 0.56)], 0.013),
    "olla": ([(0, 0), (0.05, 0), (0.10, 0.05), (0.12, 0.11), (0.105, 0.17), (0.088, 0.195), (0.10, 0.22)], 0.007),
    "cuenco": ([(0, 0), (0.035, 0), (0.062, 0.028), (0.075, 0.07)], 0.006),
}


def pot(kind):
    outer, t = POTS[kind]

    def build(lod, rng):
        m = cj.Mesh()
        h = max(z for _r, z in outer)

        def col(r, z, a):
            soot = 0.0
            if kind == "olla":   # soot up the outside from the fire
                soot = float(np.clip(1.0 - z / (0.75 * h), 0, 1)) * 0.8
            return (soot, 0.0, 0.5 + 0.12 * math.sin(3 * a))

        lathe(m, with_wall(outer, t), nseg(20 if kind != "cuenco" else 16, lod, 6), "ceramica", rng,
              jitter=0.02 if kind != "cuenco" else 0.015, col=col)
        return m
    return build


def sickle(lod, rng):
    """Iron sickle held at the grip (pivot): wooden handle of 14 cm along Z, the blade rising and curving to +X in an
    open crescent, the edge inside, about 37 cm along handle and back (reconstruction of the shape; bible 4.1)."""
    m = cj.Mesh()
    pole(m, (0, 0, -0.07), (0, 0, 0.07), 0.016, lod, sides=8)
    cj.tube(m, [(0, 0, 0.068), (0, 0, 0.09)], [0.018, 0.016], nseg(8, lod, 4), "hierro")       # ferrule
    Rx, Ry = 0.15, 0.14
    n = nseg(24, lod, 8)
    th = np.linspace(0, 0.80 * math.pi, n)
    base = np.array([0, 0, 0.085])
    rows = []
    for tk in th:
        u, v = Rx * (1 - math.cos(tk)), Ry * math.sin(tk)
        dn = np.array([Rx - u, -v])
        dn /= max(np.linalg.norm(dn), 1e-9)
        w = 0.008 + 0.034 * (1 - tk / th[-1]) ** 0.5 * min(1.0, 0.45 + tk * 2.0)
        back = base + np.array([u, 0, v])
        edge = back + np.array([dn[0] * w, 0, dn[1] * w])
        rows.append([m.vert(back + (0, s, 0), (0.0, 0.0, 0.5)) for s in (-0.0018, 0.0018)] +
                    [m.vert(edge + (0, s * 0.3, 0), (0.0, 0.0, 1.0)) for s in (-0.0018, 0.0018)])   # B: honed edge
    for k in range(n - 1):
        a, b = rows[k], rows[k + 1]
        uv = [(k * 0.01, 0), (k * 0.01 + 0.01, 0), (k * 0.01 + 0.01, 0.03), (k * 0.01, 0.03)]
        m.face([a[0], b[0], b[2], a[2]], "hierro", uv)
        m.face([a[3], b[3], b[1], a[1]], "hierro", uv)
        m.face([a[1], b[1], b[0], a[0]], "hierro", uv)
        m.face([a[2], b[2], b[3], a[3]], "hierro", uv)
    m.face([rows[-1][0], rows[-1][1], rows[-1][3], rows[-1][2]], "hierro", [(0, 0), (0.01, 0), (0.01, 0.01), (0, 0.01)])
    return m


def axe(lod, rng):
    """Iron axe with a shaft-hole head (reconstruction of the type) on a haft of 62 cm; pivot at the grip, 10 cm
    above the end of the haft; the head at the top, the edge to +X."""
    m = cj.Mesh()
    g = -0.10
    cj.tube(m, [(0, 0, g), (0.004, 0, g + 0.25), (0, 0, g + 0.50), (-0.004, 0, g + 0.62)],
            [0.017, 0.016, 0.015, 0.016], (8, 6, 4)[lod], "madera")
    hz = g + 0.57
    secs = [((-0.035, 0, hz), (0, 1, 0), 0.016, (0, 0, 1), 0.022),
            ((0.0, 0, hz), (0, 1, 0), 0.019, (0, 0, 1), 0.026),
            ((0.035, 0, hz), (0, 1, 0), 0.012, (0, 0, 1), 0.022),
            ((0.09, 0, hz - 0.004), (0, 1, 0), 0.006, (0, 0, 1), 0.030),
            ((0.135, 0, hz - 0.008), (0, 1, 0), 0.0015, (0, 0, 1), 0.040)]
    box_loft(m, secs, "hierro", (0.0, 0.0, 0.5))
    return m


def basket_bumps(z, a):
    return 1.0 + 0.018 * math.sin(z * 2 * math.pi / 0.028) + 0.01 * math.sin(a * 36)


STAKES, ROW_H, WEAVE = 20, 0.035, 0.006


def weave(r_mean):
    """Radius factor of a plain weave on the mesh: horizontal weavers (rows of ROW_H, a groove between rows) going
    over and under STAKES upright rods, the over/under shifted one stake per row."""
    def f(z, a):
        row = int(z // ROW_H)
        bulge = math.sin(math.pi * ((z % ROW_H) / ROW_H)) ** 0.7
        over = 0.55 + 0.45 * math.cos(STAKES * a + math.pi * row)
        return 1.0 + WEAVE * (bulge * over - 0.5) / r_mean
    return f


def dense_profile(outer, z0, per_row):
    """The outer line resampled every ROW_H / per_row from z0 to the rim (linear between the given points)."""
    zs = [p[1] for p in outer[1:]]
    rs = [p[0] for p in outer[1:]]
    h = zs[-1]
    n = max(2, int(round((h - z0) / ROW_H * per_row)))
    return [(float(np.interp(z, zs, rs)), float(z)) for z in np.linspace(z0, h, n + 1)]


def basket(kind):
    def build(lod, rng):
        m = cj.Mesh()
        if kind == "espalda":   # back basket, 55 cm, oval, with two leather straps on the carrier's side (-X)
            outer = [(0, 0), (0.13, 0), (0.15, 0.02), (0.18, 0.18), (0.20, 0.36), (0.215, 0.55)]
            sq = 0.8
        elif kind == "tapado":
            outer = [(0, 0), (0.13, 0), (0.16, 0.03), (0.19, 0.12), (0.19, 0.24)]
            sq = 1.0
        else:
            outer = [(0, 0), (0.14, 0), (0.18, 0.04), (0.21, 0.13), (0.22, 0.20)]
            sq = 1.0
        h = outer[-1][1]
        chan = lambda r, z, a: (float(np.clip(0.3 - z, 0, 0.3)), float(np.clip(0.06 - z, 0, 0.06)) * 8, 0.5)  # noqa: E731
        if kind == "espalda" and lod < 2:   # the weave in the mesh (Breogan, 21-12): outer skin dense, inner plain
            seg = (STAKES * 3, STAKES * 2)[lod]
            ext = [(0, 0), (0.13, 0)] + dense_profile(outer, 0.02, (3, 2)[lod])
            lathe(m, ext, seg, "cesteria", rng, jitter=0.006, squash_y=sq, bumps=weave(0.19), col=chan)
            inner = [(max(0.0, r - 0.012), max(z, 0.012)) for r, z in reversed(outer[1:])]
            inner[-1] = (inner[-1][0], 0.012)
            lathe(m, inner + [(0.0, 0.012)], nseg(24, lod, 8), "cesteria", rng, jitter=0.006, squash_y=sq, col=chan)
        else:
            seg = nseg(24, lod, 8)
            lathe(m, with_wall(outer, 0.012), seg, "cesteria", rng, jitter=0.01, squash_y=sq,
                  bumps=basket_bumps if lod == 0 else None, col=chan)
        rim = [(outer[-1][0] * math.cos(a), outer[-1][0] * math.sin(a) * sq, h) for a in np.linspace(0, 2 * math.pi, seg + 1)]
        cj.tube(m, rim, 0.012, nseg(6, lod, 4), "cesteria", caps=False)
        if kind == "tapado":
            lid = [(0, h + 0.05), (0.08, h + 0.045), (0.16, h + 0.02), (0.205, h + 0.005), (0.20, h - 0.005),
                   (0.0, h + 0.035)]
            lathe(m, lid, seg, "cesteria", rng, jitter=0.006)
        if kind == "espalda":
            for s in (-1, 1):
                top = np.array([-0.17, s * 0.10, h - 0.02])
                bot = np.array([-0.16, s * 0.10, 0.06])
                mid = 0.5 * (top + bot) + (-0.09, 0, 0.05)
                cj.tube(m, [top, top + (-0.05, 0, 0.03), mid, bot + (-0.04, 0, 0.0), bot], 0.012,
                        nseg(6, lod, 4), "cuero")
        return m
    return build


def hide_outline(a, rng_ph, sheep):
    """Radius factor of a flayed hide: a body with four leg flaps and the neck."""
    k = 1.0 + 0.05 * math.sin(3 * a + rng_ph[0]) + 0.03 * math.sin(7 * a + rng_ph[1])
    for c in ((0.65, 0.22), (2.49, 0.22), (3.79, 0.20), (5.63, 0.20), (0.0, 0.12 if sheep else 0.16)):
        d = math.atan2(math.sin(a - c[0]), math.cos(a - c[0]))
        k += c[1] * math.exp(-(d / 0.18) ** 2)
    return k


def sheepskin(lod, rng):
    """Sheepskin for a bed, fleece up, flat on the floor: about 1.1 x 0.75 m, 3-4 cm thick."""
    m = cj.Mesh()
    ph = rng.uniform(0, 6.28, 2)
    na, nr = nseg(36, lod, 10), nseg(5, lod, 2)
    A, B = 0.50, 0.33
    top, bot = [], []
    centre_t = m.vert((0, 0, 0.035), (0.0, 0.0, 0.5))
    centre_b = m.vert((0, 0, 0.0), (0.0, 0.0, 0.5))
    for i in range(1, nr + 1):
        rt, rb = [], []
        for j in range(na):
            a = 2 * math.pi * j / na
            k = hide_outline(a, ph, True) * i / nr
            x, y = A * k * math.cos(a), B * k * math.sin(a)
            fleece = 0.035 - 0.02 * (i / nr) ** 3 + 0.006 * math.sin(5 * a + 3 * i)
            rt.append(m.vert((x, y, max(fleece, 0.006)), (0.0, 0.0, 0.5 + 0.2 * math.sin(4 * a + i))))
            rb.append(m.vert((x, y, 0.0), (0.0, 0.3, 0.5)))
        top.append(rt)
        bot.append(rb)
    for j in range(na):
        j1 = (j + 1) % na
        m.face([centre_t, top[0][j], top[0][j1]], "piel", [(0, 0), (m.v[top[0][j]][0], m.v[top[0][j]][1]), (m.v[top[0][j1]][0], m.v[top[0][j1]][1])])
        m.face([centre_b, bot[0][j1], bot[0][j]], "cuero", [(0, 0), (0.01, 0), (0, 0.01)])
        for i in range(nr - 1):
            for ring, slot, flip in ((top, "piel", False), (bot, "cuero", True)):
                q = [ring[i][j], ring[i + 1][j], ring[i + 1][j1], ring[i][j1]]
                if flip:
                    q = q[::-1]
                m.face(q, slot, [(m.v[v][0], m.v[v][1]) for v in q])
        q = [top[-1][j], bot[-1][j], bot[-1][j1], top[-1][j1]]
        m.face(q, "cuero", [(j * 0.05, 0.03), (j * 0.05, 0), (j * 0.05 + 0.05, 0), (j * 0.05 + 0.05, 0.03)])
    return m


def hide_frame(lod, rng):
    """Cow hide laced in a frame to dry and be scraped (curtir), 1.9 x 1.6 m, upright in the yard: two posts driven
    35 cm into the ground and two cross bars; flesh side (cuero) to the front (+X), hair (piel) behind. The frame has
    no archaeological base (an ethnographic analogy, Iria 21-12)."""
    m = cj.Mesh()
    tilt = 0.0   # upright, posts driven 35 cm into the yard (Iria, 21-12)
    up = np.array([-math.sin(tilt), 0, math.cos(tilt)])

    def at(y, h):
        return np.array([0, y, 0]) + up * h

    W, H = 0.95, 1.6
    for a, b in (((-W, 0.15), (W, 0.15)), ((-W, H), (W, H))):
        pole(m, at(a[0] - 0.08, a[1]), at(b[0] + 0.08, b[1]), 0.03, lod, slot="corteza")
    for y in (-W, W):
        pole(m, at(y, -0.35), at(y, H + 0.1), 0.04, lod, slot="corteza")
    ph = rng.uniform(0, 6.28, 2)
    na, nr = nseg(36, lod, 10), nseg(4, lod, 2)
    cy, cz = 0.0, 0.88
    A, B = 0.68, 0.55
    sheets = {}
    for slot, off in (("cuero", 0.004), ("piel", -0.004)):   # flesh in front, hair behind: two sheets
        rings = []
        centre = m.vert(at(cy, cz) + (0.03 + off, 0, 0), (0.0, 0.0, 0.5))
        for i in range(1, nr + 1):
            row = []
            for j in range(na):
                a = 2 * math.pi * j / na
                k = hide_outline(a + math.pi / 2, ph, False) * i / nr
                p = at(cy + A * k * math.cos(a), cz + B * k * math.sin(a)) + (0.03 * (1 - (i / nr) ** 2) + off, 0, 0)
                row.append(m.vert(p, (0.0, 0.0, 0.5 + 0.15 * math.sin(3 * a + i))))
            rings.append(row)
        sheets[slot] = (centre, rings)
    for j in range(na):
        j1 = (j + 1) % na
        for slot, flip in (("cuero", False), ("piel", True)):
            centre, rings = sheets[slot]
            tri = [centre, rings[0][j], rings[0][j1]]
            m.face(tri[::-1] if flip else tri, slot, [(0, 0), (0.05, 0), (0, 0.05)])
            for i in range(nr - 1):
                q = [rings[i][j], rings[i + 1][j], rings[i + 1][j1], rings[i][j1]]
                if flip:
                    q = q[::-1]
                m.face(q, slot, [(m.v[v][1], m.v[v][2]) for v in q])
    rings = sheets["cuero"][1]
    if lod < 2:   # lacing from the edge of the hide to the nearest pole
        for j in range(0, na, max(1, na // 14)):
            p = np.array(m.v[rings[-1][j]])
            y, h = p[1], (p[2] / math.cos(tilt))
            if abs(abs(y) - W) < abs(h - 0.15) and abs(abs(y) - W) < abs(h - H):
                q = at(math.copysign(W, y), h)
            else:
                q = at(y, 0.15 if h < (H + 0.15) / 2 else H)
            cj.tube(m, [p, q], 0.004, 3, "cuero", caps=False)
    return m


def piece(name, build, kind, ficha, certeza, pivote="suelo", tamano=None):
    return dict(name=name, build=build, kind=kind, ficha=ficha, certeza=certeza, pivote=pivote, tamano=tamano)


def catalogue():
    return [
        piece("SM_Molino_Vaiven", quern, "molino",
              "Molino de vaivén (barquiforme) de granito, 60 × 34 × 13 cm, con la mano encima. Se muele de rodillas "
              "delante del lado +X, con el vaivén a lo largo de X. B: el hueco pulido y con harina.",
              "consenso: molino de vaivén de piedra (el rotatorio, más tarde y debatido); medidas, reconstrucción"),
        piece("SM_Molino_Mano", quern_hand, "molino",
              "Mano del molino, 26 × 15 × 9 cm, para llevarla en las dos manos (gesto «moler»).",
              "reconstrucción (forma y medidas)", pivote="centro (agarre con las dos manos)"),
        piece("SM_Telar", loom, "telar",
              "Telar vertical de pesas apoyado en la pared (arriba hacia −X): montantes de 1,7 m a 1,15 m, enjulio con "
              "el paño, lizo, urdimbre en manojos y unas 30 pesas de barro cocido en dos filas. Avance de MI_lana_tejida = lo tejido.",
              "consenso: telar de pesas (pesas y fusayolas en los castros; una pesa en Alto do Castro); el telar, reconstrucción"),
        piece("SM_Vasija_Grande", pot("grande"), "ceramica",
              "Vasija grande de almacén (grano), 56 cm de alto y 46 de ancho, a mano, oscura y bruñida, de borde vuelto.",
              "consenso: cerámica a mano y oscura, grano dentro de casa; la forma, reconstrucción"),
        piece("SM_Olla", pot("olla"), "ceramica",
              "Olla de cocina, 22 cm de alto, a mano, con hollín subiendo desde el fondo (R).",
              "consenso: cerámica a mano; forma y medidas, reconstrucción"),
        piece("SM_Cuenco", pot("cuenco"), "ceramica", "Cuenco de 15 cm, a mano y oscuro.",
              "consenso: cerámica a mano; forma, reconstrucción"),
        piece("SM_Hoz", sickle, "herramienta",
              "Hoz de hierro con mango de madera, unos 35 cm; pivote en el puño, el mango a lo largo de Z y la hoja "
              "hacia +X. B: el filo vivo.",
              "consenso: hoces de hierro en el Hierro II; forma y medidas, reconstrucción (35-50 cm)", pivote="puño"),
        piece("SM_Hacha", axe, "herramienta",
              "Hacha de hierro de ojo con mango de 62 cm; pivote en el puño, a 10 cm del extremo; el filo a +X.",
              "consenso: hachas de hierro en el Hierro II; el tipo (de ojo) y las medidas, reconstrucción (50-70 cm)",
              pivote="puño"),
        piece("SM_Cesto_Espalda", basket("espalda"), "cesto",
              "Cesto de espalda de mimbre o avellano, 55 cm y unos 45 L, ovalado, con dos correas de cuero en el lado "
              "de la espalda (−X).", "reconstrucción (no se conservan cestos; 25-60 L)"),
        piece("SM_Cesto", basket("redondo"), "cesto", "Cesto redondo y bajo, 44 cm de boca, para grano, bellota o lana.",
              "reconstrucción"),
        piece("SM_Cesto_Tapado", basket("tapado"), "cesto", "Cesto tapado (semilla, sal, fusayolas), 38 cm.",
              "reconstrucción"),
        piece("SM_Piel_Lecho", sheepskin, "piel", "Piel de oveja con el vellón arriba, para el lecho o el banco, "
              "1,1 × 0,75 m.", "consenso sobre el texto: lechos con pieles (Estrabón III 3, 7); la forma, reconstrucción"),
        piece("SM_Piel_Bastidor", hide_frame, "piel",
              "Piel de vaca atada en un bastidor para secarla y rasparla (curtir), 1,9 × 1,6 m, de pie en el patio: "
              "dos postes clavados 35 cm en el suelo (la caja baja de cero) y dos travesaños; la carne (cuero) mira a +X.",
              "reconstrucción: el bastidor no tiene base arqueológica (analogía etnográfica)"),
    ]


# ----------------------------------------------------------------------------------------------- export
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
        "que": "Objetos de la vida diaria para Unreal (U2-U3): molino, telar, cerámica, hoz, hacha, cestos y pieles. "
               "Generado por tools/render/objetos_juego.py.",
        "certeza": "reconstruccion; lo que es consenso va en «certeza» de cada pieza",
        "fuentes": "docs/arte/biblia-visual.md 4.1 y 4.3; docs/historia/04-hierro-castreno/decoracion-y-objetos-personales.md; "
                   "economia-dieta-y-calendario.md; formas del corte de la cabaña revisadas por Iria (cabana_corte.py)",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Blender +X = Unreal +X (el lado de quien lo usa); "
                    "Unreal invierte la Y: caja_unreal_cm es la que debe dar la importación. Pivote en el suelo, salvo "
                    "las piezas de mano («pivote»).",
        "canales": {"UV_Metros": "UV0, metros de la superficie real",
                    "UV_Avance": "UV1: en la cerámica y los cestos, u = vuelta y v = altura (0-1); en el telar, u = lo "
                                 "tejido del paño de arriba abajo (Avance de MI_lana_tejida)",
                    "Canales": "color de vértice lineal: R hollín u oscuro, G barro, B variación (en la hoz, el filo; "
                               "en el molino, el hueco pulido)"},
        "slots": {s: cj.SLOTS[s][0] for s in used},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "nunca": "Ni torno, ni estampillado, ni vidriado; ni molino rotatorio, ni de agua (300 a. C.; biblia 6).",
        "piezas": [],
    }
    # pieces written by other scripts (tools/render/escenas_juego.py: "generador") stay, with their slots
    old_path = os.path.join(OUT_DIR, "manifiesto.json")
    others = []
    if os.path.exists(old_path):
        with open(old_path, encoding="utf-8") as f:
            old = json.load(f)
        others = [q for q in old.get("piezas", []) if q.get("generador")]
        for q in others:
            for lod in q["lods"]:
                for s in lod["slots"]:
                    manifest["slots"].setdefault(s, old["slots"].get(s, s))
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["kind"], "ficha": p["ficha"], "certeza": p["certeza"],
                 "pivote": p["pivote"], "tareas": [], "capa": None, "lods": []}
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
    manifest["piezas"] += others
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


# ------------------------------------------------------------------------------------------------ sheet
LAYOUT = {  # name -> (x, y, yaw degrees, label); metres on the floor, camera from +X+Y... see preview()
    "SM_Telar": (-1.2, 1.6, 0, "telar"), "SM_Piel_Bastidor": (-1.2, -1.0, 0, "piel en bastidor"),
    "SM_Vasija_Grande": (0.4, 2.5, 0, "vasija grande"), "SM_Cesto_Espalda": (0.4, 1.7, 0, "cesto de espalda"),
    "SM_Cesto": (0.4, 1.0, 0, "cesto"), "SM_Cesto_Tapado": (0.4, 0.35, 0, "cesto tapado"),
    "SM_Molino_Vaiven": (0.4, -0.45, 90, "molino de vaivén"), "SM_Piel_Lecho": (0.45, -1.5, 90, "piel de oveja"),
    "SM_Olla": (1.4, 2.4, 0, "olla"), "SM_Cuenco": (1.4, 1.85, 0, "cuenco"), "SM_Molino_Mano": (1.4, 1.3, 0, "mano del molino"),
    "SM_Hoz": (1.4, 0.55, 0, "hoz"), "SM_Hacha": (1.4, -0.35, 0, "hacha"),
}


def preview(built, samples, threads):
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
    sc.view_settings.exposure = -0.4
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.32, 0.34, 0.37, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.0
    sun.angle = math.radians(4)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(48), 0, math.radians(70))
    gm = bpy.data.meshes.new("ground")
    gm.from_pydata([(-20, -20, 0), (20, -20, 0), (20, 20, 0), (-20, 20, 0)], [], [(0, 1, 2, 3)])
    gmat = bpy.data.materials.new("ground")
    gmat.use_nodes = True
    gmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.12, 0.10, 0.075, 1)
    gm.materials.append(gmat)
    sc.collection.objects.link(bpy.data.objects.new("ground", gm))
    centres = []
    for p, meshes in built:
        x, y, yaw, label = LAYOUT[p["name"]]
        ob = cj.to_blender(p["name"], meshes[0], mats)
        z = 0.0
        if p["pivote"] != "suelo":  # tools held in the hand: laid on the floor for the sheet
            if p["name"] == "SM_Molino_Mano":
                z = 0.045
            else:
                ob.rotation_euler = (math.radians(90), 0, 0)
                z = 0.03
        ob.location = (x, y, z)
        ob.rotation_euler[2] = math.radians(yaw)
        bb = [Vector(c) for c in ob.bound_box]
        centres.append((label, ob, max(c.z for c in bb)))
    v, f, mi, col = creatures.person(5, "F", 30, pose="stand")
    v = np.asarray(v, float)
    v *= 1.60 / v[:, 2].max()
    pm = bpy.data.meshes.new("person")
    pm.from_pydata([tuple(q + (-1.2, 3.0, 0)) for q in v], [], [tuple(q) for q in f])
    ca = pm.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
    ca.data.foreach_set("color", [c for rgb in np.asarray(col) for c in (*rgb[:3], 1.0)])
    pmat = bpy.data.materials.new("person")
    pmat.use_nodes = True
    at = pmat.node_tree.nodes.new("ShaderNodeAttribute")
    at.attribute_name = "Col"
    pmat.node_tree.links.new(at.outputs["Color"], pmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    pm.materials.append(pmat)
    pm.shade_smooth()
    person = bpy.data.objects.new("person", pm)
    sc.collection.objects.link(person)
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = 6.4
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector((7.6, 0.5, 3.9))
    target = Vector((0.0, 0.55, 0.80))
    co.rotation_euler = (target - co.location).to_track_quat("-Z", "Y").to_euler()
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "objetos_previa.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    marks = []
    for label, ob, top in centres:
        p = ob.matrix_world.translation.copy()
        p.z = top * ob.scale.z + ob.location.z if ob.rotation_euler[0] == 0 else ob.location.z + 0.06
        uv = world_to_camera_view(sc, co, p)
        marks.append((label, uv.x, 1 - uv.y))
    uv = world_to_camera_view(sc, co, Vector((-1.2, 3.0, 1.62)))
    marks.append(("persona de 1,60 m", uv.x, 1 - uv.y))
    return tmp, marks


def sheet(src, marks):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()

    img = Image.open(src).convert("RGB")
    W, H = img.size
    out = Image.new("RGB", (W, H + 140 + 210), (22, 20, 18))
    out.paste(img, (0, 140))
    d = ImageDraw.Draw(out)
    d.text((40, 24), "Objetos de la vida diaria para el juego · mallas propias con tres LOD", font=font("Caladea-Bold", 52),
           fill=(236, 228, 214))
    d.text((40, 88), "A la misma escala (vista ortográfica), junto a una persona de 1,60 m. Materiales provisionales por canal; los de "
                     "biblioteca se ponen en el PC sin tocar las mallas.", font=font("Caladea-Italic", 28), fill=(196, 186, 168))
    lab = font("Inter-SemiBold", 22)
    for text, x, y in marks:
        px, py = x * W, 140 + y * H - 34
        tw = d.textlength(text, font=lab)
        d.rectangle((px - tw / 2 - 6, py - 3, px + tw / 2 + 6, py + 27), fill=(22, 20, 18))
        d.text((px - tw / 2, py), text, font=lab, fill=(232, 222, 204))
    notes = [
        "CONSENSO: molino de vaivén de piedra (el rotatorio llega después y se discute); telar de pesas (pesas y fusayolas en los "
        "castros; una pesa en Alto do Castro); cerámica a mano y oscura,",
        "sin torno ni estampillado (esta llega a mediados del s. II a. C.); hoces y hachas de hierro en el Hierro II, pocas y "
        "cuidadas; lechos con pieles (Estrabón III 3, 7).",
        "RECONSTRUCCIÓN: todas las formas y medidas exactas (hoz, hacha de ojo, vasija, cesto de espalda, telar); los "
        "cestos, que no se conservan; cuántas pesas lleva el telar y su forma (la de Alto do Castro",
        "no está publicada); el bastidor de curtir, que no tiene base arqueológica (analogía etnográfica), y las correas. "
        "Formas del corte de la cabaña revisado por Iria. Biblia visual, 4.1 y 4.3.",
    ]
    y = 140 + H + 24
    for line in notes:
        d.text((40, y), line, font=font("Inter-Regular", 23), fill=(190, 180, 162))
        y += 40
    out.save(PREVIEW, quality=88)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--previa", action="store_true")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=4)
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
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
