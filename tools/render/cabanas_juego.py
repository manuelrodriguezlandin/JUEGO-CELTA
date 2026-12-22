"""Game-ready huts and camp pieces of the year 1 for Unreal (U1, docs/diseno/demo-unreal.md 3 and 4.6).

The renders of tools/render/ use Cycles shaders, thousands of instances and hair curves: nothing of that
goes to a game. This script rebuilds the same pieces (ano1.py, cabana_corte.py) as light meshes:

* every piece in its own FBX per LOD (LOD0, LOD1, LOD2), 1 unit = 1 cm (the FBX says UnitScaleFactor 1),
  Z up, pivot on the ground at the centre; Blender +X = Unreal +X (the door and the open side look there);
* one material slot per surface (SLOTS: madera, corteza, varas, barro, cubierta, piedra, tierra, ramaje),
  so each slot can be swapped for a library material on the PC without touching the mesh;
* channels for those materials: UV0 "UV_Metros" in metres of the real surface (a texture of 1 m tiles at
  1:1), UV1 "UV_Avance" (u = how far round the wall from the door, 0-1; v = height 0-1) so a material can
  show a wall half woven or half daubed with one scalar, and the colour attribute "Canales" (linear):
  R occlusion and soot, G mud splashed up from the ground, B a slow per-piece variation, A = 1;
* the dwelling in layers (postes, entramado, barro, cubierta, puerta, hogar) that the game shows or hides by
  the tasks the core has finished (construccion.json): the order is the core's, not a fixed one (mantear
  needs atar_cubierta, so in the game the roof goes on before the daub).

Writes game/Fuentes/Cabanas/<piece>_LOD<n>.fbx, manifiesto.json (what each piece is, its tasks, slots,
triangles and bounds) and, with --previa, the check images docs/capturas/render/cabanas-juego.jpg and cabanas-juego-piezas.jpg.
Everything is reconstruction (docs/arte/biblia-visual.md 4.1-4.2, construccion.json): no plan of any
house of Castrolandin is copied (R3 of Iria): the core places each hut on a reconstructed site.

Needs Blender as a Python module (tools/render/README.md). Usage:
  python tools/render/cabanas_juego.py                       # FBX + manifest (about 20 s)
  python tools/render/cabanas_juego.py --previa              # and the two check renders (about 2 min, 4 threads)
  python tools/render/cabanas_juego.py --comprobar           # re-read the FBX files: units, LODs, triangles
"""
from __future__ import annotations

import argparse
import json
import math
import os
import struct
import sys
import zlib

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Cabanas")
PREVIEW = os.path.join(ROOT, "docs", "capturas", "render", "cabanas-juego.jpg")

# Slot -> (what it is, preview colour linear RGB, roughness). The names are the contract with Unreal.
SLOTS = {
    "madera": ("roble descortezado y labrado: postes, durmiente, cabrios, leña hendida", (0.30, 0.21, 0.12), 0.8),
    "corteza": ("roble y avellano con corteza: troncos, horcones, ramas", (0.075, 0.06, 0.045), 0.9),
    "varas": ("varas de avellano del entramado, la puerta y la portilla", (0.20, 0.13, 0.07), 0.85),
    "barro": ("barro de xabre manteado y la placa del hogar", (0.19, 0.14, 0.095), 0.95),
    "cubierta": ("brezo de cubierta (o paja de escanda o cebada cuando la haya; nunca centeno)", (0.085, 0.06, 0.042), 0.95),
    "piedra": ("granito del cerro sin labrar: bolos y lajas", (0.14, 0.135, 0.12), 0.8),
    "tierra": ("tierra y xabre sueltos de la obra", (0.15, 0.105, 0.065), 1.0),
    "ramaje": ("ramaje seco de tojo, xesta y roble del cercado", (0.10, 0.08, 0.05), 0.95),
}
LODS = (0, 1, 2)
LOD_SCREEN = (1.0, 0.35, 0.12)      # suggested Unreal screen sizes (the import script uses them)


# ------------------------------------------------------------------------------------------ mesh
class Mesh:
    """Faces with a slot, UV0 and UV1 per corner, and a colour per vertex (linear RGBA)."""

    def __init__(self):
        self.v, self.col, self.f, self.slot, self.uv0, self.uv1 = [], [], [], [], [], []

    def vert(self, p, col=(1.0, 0.0, 0.5)):
        self.v.append([float(p[0]), float(p[1]), float(p[2])])
        self.col.append([float(col[0]), float(col[1]), float(col[2]), 1.0])
        return len(self.v) - 1

    def face(self, idx, slot, uv0, uv1=None):
        assert slot in SLOTS, slot
        self.f.append(list(idx))
        self.slot.append(slot)
        self.uv0.append([tuple(map(float, u)) for u in uv0])
        self.uv1.append([tuple(map(float, u)) for u in (uv1 or [(0.0, 0.0)] * len(idx))])

    def grid(self, P, nu, nv, slot, uv0, uv1=None, col=None, wrap=False, flip=False):
        """Quad grid of P(i, j) for i in 0..nu, j in 0..nv; uv0(i, j) and uv1(i, j) per vertex. With wrap, the
        row i = nu is the row i = 0 (a closed ring: one smooth surface, no seam in the normals; UVs per corner)."""
        ids = [[self.vert(P(i, j), col(i, j) if col else (1.0, 0.0, 0.5)) for j in range(nv + 1)]
               for i in range(nu if wrap else nu + 1)]
        if wrap:
            ids.append(ids[0])
        for i in range(nu):
            for j in range(nv):
                q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
                if flip:
                    q = q[::-1]
                self.face([ids[a][b] for a, b in q], slot, [uv0(a, b) for a, b in q],
                          [uv1(a, b) for a, b in q] if uv1 else None)
        return ids

    def tris(self):
        return sum(len(f) - 2 for f in self.f)

    def bounds(self):
        a = np.array(self.v)
        return a.min(axis=0), a.max(axis=0)


def frame_of(d):
    d = d / np.linalg.norm(d)
    ref = np.array([0.0, 0.0, 1.0]) if abs(d[2]) < 0.9 else np.array([1.0, 0.0, 0.0])
    a = np.cross(d, ref)
    a /= np.linalg.norm(a)
    return a, np.cross(d, a)


def tube(m, pts, radii, sides, slot, col=(1.0, 0.0, 0.5), caps=True, uv1=None, jitter=0.0, rng=None):
    """Loft of a circle along a polyline; UV0 u = round the tube (m), v = along it (m)."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    radii = list(radii) if hasattr(radii, "__len__") else [radii] * n
    along = [0.0]
    for a, b in zip(pts[:-1], pts[1:]):
        along.append(along[-1] + float(np.linalg.norm(b - a)))
    rings = []
    a0, b0 = frame_of(pts[1] - pts[0])
    for k, p in enumerate(pts):
        d = pts[min(k + 1, n - 1)] - pts[max(k - 1, 0)]
        d = d / np.linalg.norm(d)
        a0 = a0 - d * (a0 @ d)            # parallel transport: no twist
        a0 /= np.linalg.norm(a0)
        b0 = np.cross(d, a0)
        ring = []
        for s in range(sides):
            t = 2 * math.pi * s / sides
            r = radii[k] * (1 + (jitter * rng.normal() if jitter else 0.0))
            ring.append(p + r * (math.cos(t) * a0 + math.sin(t) * b0))
        rings.append(ring)
    ids = [[m.vert(q, col) for q in ring] for ring in rings]
    circ = [2 * math.pi * r for r in radii]
    for k in range(n - 1):
        for s in range(sides):
            s1 = (s + 1) % sides
            u0, u1 = circ[k] * s / sides, circ[k] * (s + 1) / sides
            m.face([ids[k][s], ids[k][s1], ids[k + 1][s1], ids[k + 1][s]], slot,
                   [(u0, along[k]), (u1, along[k]), (u1, along[k + 1]), (u0, along[k + 1])],
                   [uv1] * 4 if uv1 else None)
    if caps:
        for k, sign in ((0, -1), (n - 1, 1)):
            ring = ids[k] if sign > 0 else ids[k][::-1]
            r = radii[k]
            uv = [(r * math.cos(2 * math.pi * s / sides), r * math.sin(2 * math.pi * s / sides)) for s in range(sides)]
            m.face(ring, slot, uv if sign > 0 else uv[::-1], [uv1] * sides if uv1 else None)


def blob(m, centre, radii, slot, rng, sub=1, rough=0.18, col=(1.0, 0.0, 0.5), flat_bottom=True):
    """Irregular rounded stone or lump: an icosphere pushed in and out; UV0 by box projection (m)."""
    t = (1 + 5 ** 0.5) / 2
    V = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
         (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    F = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6),
         (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10),
         (8, 6, 7), (9, 8, 1)]
    V = [np.array(v, float) / np.linalg.norm(v) for v in V]
    for _ in range(sub):
        cache, F2 = {}, []

        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in cache:
                p = V[a] + V[b]
                V.append(p / np.linalg.norm(p))
                cache[k] = len(V) - 1
            return cache[k]
        for a, b, c in F:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            F2 += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        F = F2
    lobes = [(rng.normal(size=3), rng.uniform(-1, 1)) for _ in range(5)]
    P = []
    for v in V:
        k = 1.0 + rough * sum(w * max(0.0, float(v @ (d / np.linalg.norm(d)))) ** 2 for d, w in lobes)
        p = np.asarray(centre, float) + v * np.asarray(radii, float) * k
        if flat_bottom:
            p[2] = max(p[2], centre[2] - radii[2] * 0.55)
        P.append(p)
    ids = [m.vert(p, col) for p in P]
    for a, b, c in F:
        n = np.cross(P[b] - P[a], P[c] - P[a])
        ax = int(np.argmax(np.abs(n)))
        keep = [i for i in range(3) if i != ax]
        m.face([ids[a], ids[b], ids[c]], slot, [tuple(P[i][keep]) for i in (a, b, c)])


def lump_cap(m, R, H, nr, na, slot, rng, col_of, noise=0.12, centre=(0.0, 0.0)):
    """Mound of loose earth, brush or heather: a dome z = H (1 - (r/R)^2)^0.8 with lumps; UV0 planar (m)."""
    phase = rng.uniform(0, 2 * math.pi, 4)
    cx, cy = centre

    def P(i, j):
        r = R * (i / nr)
        a = 2 * math.pi * j / na
        k = 1 + noise * (math.sin(3 * a + phase[0]) * 0.6 + math.sin(7 * a + phase[1]) * 0.4)
        rr = r * k
        z = H * max(0.0, 1 - (i / nr) ** 2) ** 0.8 * (1 + noise * 0.8 * math.sin(5 * a + 4 * i / nr + phase[2]))
        return np.array([cx + rr * math.cos(a), cy + rr * math.sin(a), z - 0.05 * (i == nr)])

    def uv(i, j):
        p = P(i, j)
        return (p[0], p[1])
    ids = [[m.vert(P(i, j), col_of(i / nr)) for j in range(na)] for i in range(1, nr + 1)]
    top = m.vert(P(0, 0), col_of(0.0))
    for j in range(na):
        j1 = (j + 1) % na
        m.face([top, ids[0][j], ids[0][j1]], slot, [uv(0, 0), uv(1, j), uv(1, j1)])
        for i in range(nr - 1):
            m.face([ids[i][j], ids[i + 1][j], ids[i + 1][j1], ids[i][j1]], slot,
                   [uv(i + 1, j), uv(i + 2, j), uv(i + 2, j1), uv(i + 1, j1)])


def twigs(m, pts_dirs, lod, rng, slot="ramaje", per=1.0):
    """Sticks of brush poking out of a covering, so it reads as brush and not as a sheet (LOD0-1)."""
    if lod >= 2:
        return
    keep = (1.0, 0.35)[lod] * per
    for p, d in pts_dirs:
        if rng.uniform() > keep:
            continue
        d = np.asarray(d, float) + rng.normal(0, 0.45, 3)
        d /= np.linalg.norm(d)
        L = rng.uniform(0.35, 0.8)
        p = np.asarray(p, float)
        bend = rng.normal(0, 0.06, 3)
        tube(m, [p - d * 0.15, p + d * L * 0.5 + bend, p + d * L], [0.014, 0.01, 0.005], 3, slot,
             col=(0.1, 0.0, rng.uniform(0.2, 0.8)), caps=False)


# -------------------------------------------------------------------------------- the dwelling
H_WALL = 1.75          # wall plate height (ano1.py)
WALL_T = 0.18          # daub over wattle
DOOR_W = 0.9
PITCH_DEG = 47.0
OVERHANG = 0.5
LOD_SEG = {0: 1.0, 1: 0.5, 2: 0.25}
RAFTERS = (16, 16, 8)
Z_LINTEL = 1.64        # axis of the door lintel: 1.57 m clear under it (people stoop a little)


def hut_dims(D):
    Ri = D / 2
    Rc = Ri + WALL_T / 2
    Ro = Ri + WALL_T
    rise = Rc * math.tan(math.radians(PITCH_DEG))
    return Ri, Rc, Ro, H_WALL + rise


def door_half(R):
    return (DOOR_W / 2) / R


def around(R, k, n, door=True):
    """Angle of step k of n round the wall from the right jamb to the left one (door at +X, angle 0)."""
    h = door_half(R) if door else 0.0
    return h + (2 * math.pi - 2 * h) * k / n


def splash(z):
    return float(np.clip((0.45 - z) / 0.6, 0, 1))


def var_b(a, z, seed):
    return 0.5 + 0.25 * math.sin(2 * a + seed) + 0.15 * math.sin(5 * a + 3 * z + seed * 2)


def hut_posts(D, lod, rng):
    """Postes: posts in the ring, door posts, wall plate, rafters and (LOD0-1) the battens for the thatch."""
    m = Mesh()
    Ri, Rc, Ro, apex = hut_dims(D)
    nposts = posts_count(Rc)
    sides = (8, 6, 4)[lod]
    for k in range(nposts):
        a = around(Rc, k + 0.5, nposts)
        p = np.array([Rc * math.cos(a), Rc * math.sin(a)])
        tube(m, [(*p, -0.4), (*p, H_WALL + 0.06)], [0.085, 0.075], sides, "madera",
             col=(0.0, 0.0, var_b(a, 0, k)))
    for s in (-1, 1):
        a = s * door_half(Rc)
        p = np.array([Rc * math.cos(a), Rc * math.sin(a)])
        tube(m, [(*p, -0.4), (*p, H_WALL + 0.06)], [0.08, 0.07], sides, "madera", col=(0.0, 0.0, 0.3))
    # threshold-to-plate lintel is the plate itself; the plate: one bent log per bay
    nplate = (24, 12, 8)[lod]
    pts = [(Rc * math.cos(2 * math.pi * k / nplate), Rc * math.sin(2 * math.pi * k / nplate),
            H_WALL + 0.11 + 0.015 * math.sin(3 * k)) for k in range(nplate + 1)]
    tube(m, pts, 0.065, (6, 5, 4)[lod], "madera", col=(0.15, 0.0, 0.5), caps=False)
    # rafters from beyond the eave to the apex (16 at LOD0-1: the roof sags between them, hut_roof)
    nraf = RAFTERS[lod]
    run = Rc + OVERHANG
    tanp = math.tan(math.radians(PITCH_DEG))
    for k in range(nraf):
        a = 2 * math.pi * (k + 0.25) / nraf
        lo = np.array([run * math.cos(a), run * math.sin(a), H_WALL + 0.16 - OVERHANG * tanp])
        hi = np.array([0.06 * math.cos(a), 0.06 * math.sin(a), apex + 0.12])
        tube(m, [lo, hi], [0.055, 0.04], (6, 4, 3)[lod], "madera", col=(0.3, 0.0, var_b(a, 1, k)))
    if lod < 2:
        nrings = (5, 3)[lod]
        for i in range(nrings):
            t = (i + 0.6) / (nrings + 0.4)
            r = run * (1 - t) + 0.1 * t + 0.06
            z = (H_WALL + 0.16 - OVERHANG * tanp) * (1 - t) + (apex + 0.12) * t + 0.05
            seg = (32, 16)[lod]
            ring = [(r * math.cos(2 * math.pi * k / seg), r * math.sin(2 * math.pi * k / seg), z) for k in range(seg + 1)]
            tube(m, ring, 0.018, 3, "varas", col=(0.3, 0.0, 0.5), caps=False)
    # the door lintel: an oak beam from door post to door post, set into the wall on each side; the daub over
    # it closes the wall up to the plate (hut_daub)
    a = door_half(Rc) + 0.07 / Rc
    lin = [(Rc * math.cos(-a), Rc * math.sin(-a), Z_LINTEL + 0.008), (Rc * math.cos(a), Rc * math.sin(a), Z_LINTEL - 0.008)]
    tube(m, lin, 0.065, sides, "madera", col=(0.25, 0.0, 0.4))
    return m


def hut_wattle(D, lod, rng):
    """Entramado: stakes and hazel rods woven between them, the door gap open. UV1 = progress round the wall."""
    m = Mesh()
    Ri, Rc, Ro, apex = hut_dims(D)
    R = Rc
    h = door_half(R)
    span = 2 * math.pi - 2 * h
    if lod == 2:
        # a thin closed shell where the woven wall is: the varas material does the rest
        n = 24
        for side, rr in ((1, R + 0.03), (-1, R - 0.03)):
            m.grid(lambda i, j: np.array([rr * math.cos(around(R, i, n)), rr * math.sin(around(R, i, n)),
                                          -0.1 + (H_WALL + 0.15) * j]),
                   n, 1, "varas", lambda i, j: (rr * around(R, i, n), -0.1 + (H_WALL + 0.15) * j),
                   lambda i, j: (i / n, j), lambda i, j: (0.2, splash(H_WALL * j), 0.5), flip=side < 0)
        return m
    gap = (0.3, 0.6)[lod]
    nst = int(span * R / gap)
    stake_a = [around(R, k + 0.5, nst) for k in range(nst)]
    for k, a in enumerate(stake_a):
        p = (R * math.cos(a), R * math.sin(a))
        tube(m, [(*p, -0.15), (*p, H_WALL + 0.02)], 0.022, (5, 4)[lod], "varas",
             col=(0.1, 0.0, var_b(a, 0, k)), uv1=((a - h) / span, 0.5))
    rod_gap = (0.07, 0.17)[lod]
    nrod = int(H_WALL / rod_gap)
    per = (4, 2)[lod]            # points between two stakes
    for r_i in range(nrod):
        z = 0.04 + rod_gap * (r_i + 0.5)
        pts, progress = [], []
        for k in range(nst * per + 1):
            t = k / (nst * per)
            a = h + span * t
            phase = (k / per + r_i) % 2.0      # in front of one stake, behind the next
            out = 0.03 * math.cos(math.pi * phase)
            pts.append((( R + out) * math.cos(a), (R + out) * math.sin(a), z + 0.008 * math.sin(7 * a + r_i)))
            progress.append(t)
        ids_before = len(m.f)
        sides = 3
        tube(m, pts, 0.017, sides, "varas", col=(0.15, splash(z) * 0.5, var_b(0, z, r_i)), caps=False)
        # progress of each rod face: its own position round the wall
        nfaces = len(m.f) - ids_before
        for fi in range(nfaces):
            seg = fi // sides
            m.uv1[ids_before + fi] = [((seg + 0.5) / (len(pts) - 1), z / H_WALL)] * 4
    return m


def posts_count(Rc):
    return max(8, int(round(2 * math.pi * Rc / 1.05)))


def post_angles(Rc):
    n = posts_count(Rc)
    return [around(Rc, k + 0.5, n) for k in range(n)]


def smooth01(x):
    x = min(max(float(x), 0.0), 1.0)
    return x * x * (3 - 2 * x)


class Waves:
    """A smooth seeded field on (angle round the hut, height or distance in m): a sum of sines with whole numbers
    of waves round the hut, so it closes on itself. Values in -1..1."""

    def __init__(self, rng, terms):
        self.t = [(m, k, w, float(rng.uniform(0, 2 * math.pi))) for m, k, w in terms]
        self.norm = sum(w for _m, _k, w in terms)

    def __call__(self, a, z=0.0):
        return sum(w * math.sin(m * a + k * z + p) for m, k, w, p in self.t) / self.norm


def hut_daub(D, lod, rng):
    """Barro: the daubed wall, outer and inner faces, top, door jambs and the daub over the lintel. UV1 = progress
    round the wall. Not a cylinder: the daub is thicker or thinner by hand (lumps and a slow swell, all outwards
    so no post shows by chance), spreads at the foot, and one to three posts the daub never covered show through
    (they are the posts of the Postes piece: the wall only gets thin there). Canales G: the rain splashes it 24-44 cm
    up, higher on one side (the dark plinth); R: dark round the bare posts and under the eave."""
    m = Mesh()
    Ri, Rc, Ro, apex = hut_dims(D)
    nposts = posts_count(Rc)
    # a vertex on every post centre (post k sits at step k + 0.5 of nposts, so n is a multiple of 2 nposts)
    n = (2 * nposts * max(1, round(60 / nposts)), 2 * nposts * max(1, round(24 / nposts)), 24)[lod]
    zs = [(-0.22, 0.0, 0.15, 0.3, 0.42, 0.62, 0.9, 1.2, 1.48, H_WALL), (-0.22, 0.0, 0.35, 1.0, H_WALL),
          (-0.22, 0.35, H_WALL)][lod]
    h = door_half(Rc)
    seed = float(rng.uniform(0, 6))
    low = Waves(rng, [(2, 0.0, 1.0), (3, 0.0, 0.6), (5, 0.0, 0.3)])
    lump = Waves(rng, [(11, 4.0, 1.0), (19, -6.5, 0.7), (29, 9.0, 0.5), (41, -3.0, 0.4)])
    lean = Waves(rng, [(1, 0.0, 1.0), (2, 0.0, 0.4)])
    wet = Waves(rng, [(1, 0.0, 1.0), (4, 0.0, 0.35), (9, 0.0, 0.2)])
    pa = post_angles(Rc)
    nbare = int(rng.integers(1, 4))
    picks = sorted(int(k) for k in rng.choice(np.arange(2, nposts - 2), size=nbare, replace=False))
    bare = [(pa[k], float(rng.uniform(0.35, 0.75)), float(rng.uniform(1.05, 1.55))) for k in picks]
    fine = lod == 0

    def bare_w(a, z):
        if lod == 2:
            return 0.0
        w = 0.0
        for ap, z0, z1 in bare:
            wa = math.exp(-((a - ap) * Rc / 0.09) ** 2)
            w = max(w, wa * smooth01((z - z0) / 0.15) * smooth01((z1 - z) / 0.15))
        return w

    def r_out(a, z):
        r = Ro + 0.022 * (1 + low(a)) + 0.025 * max(0.0, z) / H_WALL * (1 + lean(a)) / 2
        if fine:
            r += 0.011 * (1 + lump(a, z))
        r += 0.04 * smooth01((0.22 - z) / 0.3)      # the foot: thicker, spread where it meets the ground
        w = bare_w(a, z)
        return r * (1 - w) + (Rc + 0.05) * w

    def r_in(a, z):
        r = Ri - 0.008 * (1 + low(a + 1.3))
        if fine:
            r -= 0.005 * (1 + lump(a + 2.1, z))
        return r

    def col(a, z, outer):
        w = bare_w(a, z)
        if outer:
            ao = 0.35 * np.clip((z - (H_WALL - 0.5)) / 0.5, 0, 1) + 0.45 * w + 0.12 * smooth01((0.1 - z) / 0.2)
            plinth = 0.34 + 0.10 * wet(a)
            g = float(np.clip((plinth - z) / 0.12 + 0.15, 0, 1)) ** 0.7
        else:
            ao = 0.25 + 0.5 * np.clip(z / H_WALL, 0, 1)
            g = 0.25 * splash(z)
        b = var_b(a, z, seed) + (0.12 * lump(a + 0.7, z + 1.0) if fine else 0.0)
        return (float(min(ao, 1.0)), g, float(np.clip(b, 0, 1)))

    def at(r, a, z):
        return np.array([r * math.cos(a), r * math.sin(a), z])
    for outer in (True, False):
        rf = r_out if outer else r_in
        R0 = Ro if outer else Ri
        m.grid(lambda i, j: at(rf(around(Rc, i, n), zs[j]), around(Rc, i, n), zs[j]),
               n, len(zs) - 1, "barro",
               lambda i, j: (R0 * (around(Rc, i, n) - h), zs[j]),
               lambda i, j: (i / n, max(zs[j], 0) / H_WALL),
               lambda i, j: col(around(Rc, i, n), zs[j], outer), flip=not outer)
    # top of the wall, under the plate
    m.grid(lambda i, j: at((r_in, r_out)[j](around(Rc, i, n), H_WALL), around(Rc, i, n), H_WALL),
           n, 1, "barro", lambda i, j: (Rc * (around(Rc, i, n) - h), (Ri, Ro)[j]),
           lambda i, j: (i / n, 1.0), lambda i, j: (0.4, 0.0, 0.5), flip=True)
    # door jambs: the cut edge of the daub, a little rounded (a middle column pushed into the doorway)
    for i, flip, sgn in ((0, False, -1), (n, True, 1)):
        a = around(Rc, i, n)

        def jamb(u, j, a=a, sgn=sgn):
            z = zs[j]
            if u == 1:
                p = at(Rc, a, z)
                tang = np.array([-math.sin(a), math.cos(a), 0.0]) * sgn
                return p + tang * 0.025
            return at((r_in, None, r_out)[u](a, z), a, z)
        m.grid(jamb, 2, len(zs) - 1, "barro", lambda u, j: ((Ri, Rc, Ro)[u], zs[j]),
               lambda u, j: (i / n, max(zs[j], 0) / H_WALL), lambda u, j: (0.2 + 0.1 * (u == 1), splash(zs[j]), 0.5),
               flip=flip)
    # over the door: the daub on the lintel (Postes) up to the plate, outer, inner, under and top faces
    z0 = Z_LINTEL + 0.06
    nd = (4, 2, 2)[lod]
    ang = lambda i: -h + 2 * h * i / nd  # noqa: E731
    for outer in (True, False):
        rf = r_out if outer else r_in
        m.grid(lambda i, j: at(rf(ang(i), (z0, H_WALL)[j]), ang(i), (z0, H_WALL)[j]), nd, 1, "barro",
               lambda i, j: (Rc * ang(i), (z0, H_WALL)[j]), lambda i, j: (1.0, (z0, H_WALL)[j] / H_WALL),
               lambda i, j: (0.3 + 0.2 * outer, 0.0, 0.5), flip=not outer)
    for z, flip in ((z0, False), (H_WALL, True)):
        m.grid(lambda i, j, z=z: at((r_in, r_out)[j](ang(i), z), ang(i), z), nd, 1, "barro",
               lambda i, j, z=z: (Rc * ang(i), (Ri, Ro)[j]), lambda i, j, z=z: (1.0, z / H_WALL),
               lambda i, j: (0.45, 0.0, 0.5), flip=flip)
    return m


ROOF_COURSES = (9, 5, 0)    # courses of heather laid from the eave up, by LOD (LOD2: a smooth thick cone)


def hut_roof(D, lod, rng):
    """Cubierta: heather thatch with real thickness, laid in courses of bundles from the eave up.

    Every course ends in a lip of bundle butts (3.5-7.5 cm proud, uneven bundle to bundle) over the top of the
    course below, so the roof reads in bands at 20-60 m from the shading alone (the lip is a sharp edge; Canales R
    darkens the shadow under it). The eave shows 30-35 cm of butts, ragged and hanging in loose ends (fringe at
    LOD0). The thatch sags a little between the 16 rafters, and the top is gathered in a knot bound with two withies
    with a brush of loose ends ("nido"). Per house (the seed of the piece: the variants _V1, _V2): thickness, one
    side of the eave slumped, a slight lean of the cone, the course lines, one or two patches of fresher heather.
    The underside stays on the rafters' line (it fits the Postes piece) and only droops beyond the wall."""
    m = Mesh()
    Ri, Rc, Ro, apex = hut_dims(D)
    tanp = math.tan(math.radians(PITCH_DEG))
    run = Rc + OVERHANG + 0.08
    z_eave = H_WALL + 0.16 - OVERHANG * tanp
    r_top, z_top = 0.12, apex + 0.12
    beta = math.atan2(z_top - z_eave, run - r_top)
    cb, sb = math.cos(beta), math.sin(beta)
    S = math.hypot(run - r_top, z_top - z_eave)
    na = (96, 48, 20)[lod]
    nraf = RAFTERS[lod]
    nc = ROOF_COURSES[lod]
    th_eave = 0.29 + float(rng.uniform(-0.01, 0.05))
    th_top = 0.16
    droop = Waves(rng, [(1, 0.0, 1.0), (2, 0.0, 0.6), (3, 0.0, 0.3)])
    droop_m = float(rng.uniform(0.04, 0.09))
    lean_a, lean_r = float(rng.uniform(0, 2 * math.pi)), float(rng.uniform(0.02, 0.06))
    lumps = Waves(rng, [(7, 3.0, 1.0), (13, -5.0, 0.6), (23, 8.0, 0.4)])
    patches = [(float(rng.uniform(0, 2 * math.pi)), float(rng.uniform(0.15, 0.65)) * S,
                float(rng.uniform(0.35, 0.6)), float(rng.uniform(0.5, 1.0))) for _ in range(int(rng.integers(1, 3)))]
    S_band = S - 0.42                      # the top 0.4 m goes under the knot
    gauge = S_band / max(nc, 1)
    s_course = [0.0] + [gauge * k + float(rng.uniform(-0.04, 0.04)) for k in range(1, nc)] + [S_band]
    jit = rng.uniform(-0.02, 0.02, (max(nc, 1), na))
    waves = [Waves(rng, [(3, 0.0, 1.0), (7, 0.0, 0.6), (17, 0.0, 0.4)]) for _ in range(max(nc, 1))]
    step = np.clip(rng.uniform(-0.01, 0.038, (max(nc, 1), na)), 0.0, None)    # some bundles lie flush
    step[0] += 0.035                       # the eave course: the cut butts stand out most
    rough = rng.normal(0.0, 0.009, (64, na))
    bundle = rng.uniform(0.25, 0.8, (max(nc, 1) + 1, na))
    rag = rng.uniform(0.0, 1.0, na)
    a0 = 2 * math.pi * 0.25 / nraf         # rafters of hut_posts

    def angle(i):
        return 2 * math.pi * (i % na) / na + math.pi    # seam at the back (-X)

    def patch(a, s):
        out = 0.0
        for pa, ps, size, k in patches:
            da = (a - pa + math.pi) % (2 * math.pi) - math.pi
            r = run - ps * cb
            out = max(out, k * math.exp(-((da * r) ** 2 + (s - ps) ** 2) / size ** 2))
        return out

    def thick(a, s):
        t = min(max(s / S, 0.0), 1.0)
        th = th_eave * (1 - t) + th_top * t + 0.04 * patch(a, s)
        if lod == 0:
            th += 0.012 * lumps(a, s)
        return th

    def point(a, s, off, outer):
        r = run - s * cb
        z = z_eave + s * sb
        if lod < 2:      # sag between the rafters: none at the eave tips, most half way up
            off -= 0.03 * (1 - math.cos(nraf * (a - a0))) / 2 * (0.4 + 0.6 * math.sin(math.pi * min(max(s / S, 0), 1)))
        p = np.array([r * math.cos(a) + off * sb * math.cos(a), r * math.sin(a) + off * sb * math.sin(a), z + off * cb])
        k = max(0.0, 1.0 - s / 0.5)
        p[2] -= droop_m * (1 + droop(a)) / 2 * min(k, 1.2) ** 1.5
        if outer:
            lt = (max(s, 0.0) / S) ** 1.5 * lean_r
            p[0] += lt * math.cos(lean_a)
            p[1] += lt * math.sin(lean_a)
        return p

    # the rings from the top of the underside down to the eave and up the outside: (s, offset, outer, R, B) per vertex
    rings = []
    for s in np.linspace(S, 0.0, (5, 3, 2)[lod] + 1):
        rings.append([(s, 0.0, False, 0.6 + 0.3 * s / S, 0.5) for _ in range(na)])
    rings.append([(-0.01, -0.02 - (0.02 + 0.08 * rag[i]) * (lod < 2), False, 0.45, 0.5) for i in range(na)])
    if nc == 0:
        rings.append([(-0.05, thick(angle(i), 0.0) + 0.04, True, 0.1, 0.5) for i in range(na)])
    for k in range(nc):
        lo, hi = s_course[k], s_course[k + 1]
        # the butt line of the course: wavy round the roof (bundles laid by hand), never a level circle
        line = lambda i, k=k: (0.0 if k == 0 else 0.05 * waves[k](angle(i))) + jit[k, i]  # noqa: E731
        rings.append([((-0.05 if k == 0 else lo) + line(i), thick(angle(i), lo) + step[k, i] + rough[2 * k, i], True,
                       0.05, bundle[k, i]) for i in range(na)])
        if lod == 0:
            mid = lo + 0.45 * (hi - lo)
            rings.append([(mid + 0.5 * line(i), thick(angle(i), mid) + 0.5 * step[k, i] + rough[2 * k + 1, i], True,
                           0.12, bundle[k, i]) for i in range(na)])
        nxt = (lambda i: 0.05 * waves[k + 1](angle(i))) if k + 1 < nc else (lambda i: 0.0)
        rings.append([(hi + 0.05 + nxt(i), thick(angle(i), hi) - 0.005, True, 0.18 if lod == 0 else 0.15,
                       bundle[k + 1, i]) for i in range(na)])
    rings.append([(S, th_top, True, 0.35, 0.5) for _ in range(na)])
    for ring in rings:     # fresher heather in the patches: lighter (Canales B)
        for i, (s, off, outer, R, B) in enumerate(ring):
            if outer:
                ring[i] = (s, off, outer, R, B + (0.95 - B) * patch(angle(i), s))
    pos = [[point(angle(i), s, off, outer) for i, (s, off, outer, _R, _B) in enumerate(ring)] for ring in rings]
    vlen = [0.0]
    for j in range(1, len(rings)):
        vlen.append(vlen[-1] + float(np.linalg.norm(pos[j][0] - pos[j - 1][0])))
    rad = [run - rings[j][0][0] * cb for j in range(len(rings))]
    nj = len(rings) - 1
    m.grid(lambda i, j: pos[j][i % na], na, nj, "cubierta",
           lambda i, j: (2 * math.pi * i / na * rad[j], vlen[j]), lambda i, j: (i / na, j / nj),
           lambda i, j: (rings[j][i % na][3], 0.0, float(np.clip(rings[j][i % na][4], 0, 1))), wrap=True)
    top = np.array([lean_r * math.cos(lean_a), lean_r * math.sin(lean_a), z_top + th_top * cb])
    if lod == 2:
        ring = [m.vert(pos[-1][i], (0.35, 0.0, 0.5)) for i in range(na)]
        tip = m.vert(top + np.array([0, 0, 0.12]), (0.3, 0.0, 0.5))
        for i in range(na):
            m.face([ring[i], ring[(i + 1) % na], tip], "cubierta",
                   [(i * 0.1, 0.0), ((i + 1) * 0.1, 0.0), ((i + 0.5) * 0.1, 0.3)])
        tube(m, [top - np.array([0, 0, 0.08]), top + np.array([0, 0, 0.28])], [0.22, 0.07], 5, "cubierta",
             col=(0.25, 0.0, 0.5), caps=False)
        return m
    # loose ends hanging from the eave (LOD0): thin three-sided spikes of heather
    if lod == 0:
        nt = int(na * 2.5)
        for t in range(nt):
            a = 2 * math.pi * (t + rng.uniform(-0.45, 0.45)) / nt + math.pi
            base = point(a, -0.03 + float(rng.uniform(-0.02, 0.02)), float(rng.uniform(0.0, 0.3)), True)
            down = np.array([cb * math.cos(a), cb * math.sin(a), -sb])
            d = 0.8 * down + 0.2 * np.array([0.0, 0.0, -1.0]) + rng.normal(0, 0.2, 3)
            d /= np.linalg.norm(d)
            L = float(rng.uniform(0.03, 0.10))
            e1, e2 = frame_of(d)
            w = float(rng.uniform(0.008, 0.02))
            bs = [m.vert(base + w * (math.cos(q) * e1 + math.sin(q) * e2), (0.3, 0.0, 0.5))
                  for q in (0.0, 2.1, 4.2)]
            tipv = base + d * L
            ti = m.vert(tipv, (0.3, 0.0, float(rng.uniform(0.3, 0.7))))
            for x in range(3):
                f = [bs[x], bs[(x + 1) % 3], ti]
                pa_, pb_ = np.array(m.v[f[0]]), np.array(m.v[f[1]])
                nrm = np.cross(pb_ - pa_, tipv - pa_)
                if nrm @ ((pa_ + pb_) / 2 - base) < 0:
                    f = [f[1], f[0], f[2]]
                m.face(f, "cubierta", [(0.0, 0.0), (w * 2, 0.0), (w, L)])
    # the knot: the top gathered and bound with two withies, and a brush of loose ends
    nk = (12, 8)[lod]
    hk = float(rng.uniform(0.38, 0.5))
    knot = [top - np.array([0, 0, 0.16]), top + np.array([0, 0, 0.05]), top + np.array([0, 0, hk * 0.6]),
            top + np.array([0, 0, hk])]
    kr = [0.31, 0.27, 0.19, 0.13]
    tube(m, knot, kr, nk, "cubierta", col=(0.25, 0.0, 0.5), jitter=0.06 if lod == 0 else 0.0, rng=rng)
    for zb, rb in ((0.08, 0.255), (hk * 0.55, 0.205)):
        c = top + np.array([0, 0, zb])
        ring = [c + rb * np.array([math.cos(2 * math.pi * k / nk), math.sin(2 * math.pi * k / nk), 0.0])
                for k in range(nk + 1)]
        tube(m, ring, 0.02, 3, "varas", col=(0.2, 0.0, 0.5), caps=False)
    nb = int(rng.integers(8, 13)) if lod == 0 else 5
    for k in range(nb):
        az = 2 * math.pi * k / nb + float(rng.uniform(-0.3, 0.3))
        el = math.radians(float(rng.uniform(5, 55)))
        d = np.array([math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el)])
        b = top + np.array([0, 0, hk * float(rng.uniform(0.8, 0.95))]) + 0.05 * d
        L = float(rng.uniform(0.2, 0.4))
        tube(m, [b, b + d * L * 0.6 + np.array([0, 0, -0.03]), b + d * L - np.array([0, 0, 0.08])],
             [0.03, 0.018, 0.003], 3, "cubierta",
             col=(0.1, 0.0, float(rng.uniform(0.3, 0.8))), caps=False)
    return m


def hut_door(D, lod, rng):
    """Puerta: a wicker hurdle on the door gap (set open against the wall, to the left) and an oak sill."""
    m = Mesh()
    Ri, Rc, Ro, apex = hut_dims(D)
    a_l = door_half(Rc)
    sill = [(Rc * math.cos(-a_l) + 0.05, Rc * math.sin(-a_l) - 0.08, 0.06),
            (Rc * math.cos(a_l) + 0.05, Rc * math.sin(a_l) + 0.08, 0.06)]
    tube(m, sill, 0.08, (6, 5, 4)[lod], "madera", col=(0.2, 0.4, 0.5))
    # the hurdle, open: hinged at the left jamb, leaning on the outer wall
    hinge = np.array([Ro * math.cos(a_l) + 0.04, Ro * math.sin(a_l) + 0.02])
    along = np.array([math.cos(a_l + math.pi / 2 - 0.25), math.sin(a_l + math.pi / 2 - 0.25)])
    W, Hd = DOOR_W - 0.05, 1.6
    for u in (0.04, W - 0.04):
        p = hinge + along * u
        tube(m, [(*p, 0.02), (*p, Hd)], 0.03, (5, 4, 3)[lod], "varas", col=(0.1, 0.3, 0.5))
    nrod = (18, 8, 0)[lod]
    for k in range(nrod):
        z = 0.08 + (Hd - 0.16) * k / max(nrod - 1, 1)
        pts = [(*(hinge + along * u), z + 0.01 * math.sin(9 * u + k)) for u in np.linspace(-0.02, W + 0.02, 5)]
        tube(m, pts, 0.014, 3, "varas", col=(0.1, splash(z) * 0.6, 0.5), caps=False)
    if lod == 2:
        m.grid(lambda i, j: np.array([*(hinge + along * (W * i)), 0.05 + (Hd - 0.1) * j]), 1, 1, "varas",
               lambda i, j: (W * i, Hd * j), col=lambda i, j: (0.1, 0.2, 0.5))
        m.grid(lambda i, j: np.array([*(hinge + along * (W * i)), 0.05 + (Hd - 0.1) * j]), 1, 1, "varas",
               lambda i, j: (W * i, Hd * j), col=lambda i, j: (0.1, 0.2, 0.5), flip=True)
    return m


def hut_hearth(D, lod, rng):
    """Hogar: a clay plate on the floor with a ring of granite stones round it (centre of the hut)."""
    m = Mesh()
    na = (24, 12, 8)[lod]
    lump_cap(m, 0.55, 0.04, 2, na, "barro", rng, lambda t: (0.6 - 0.3 * t, 0.0, 0.5), noise=0.04)
    nst = (11, 8, 0)[lod]
    for k in range(nst):
        a = 2 * math.pi * k / nst + rng.normal(0, 0.08)
        r = rng.uniform(0.09, 0.13)
        blob(m, (0.63 * math.cos(a), 0.63 * math.sin(a), r * 0.45), (r * 1.2, r, r * 0.8), "piedra", rng,
             sub=1 if lod == 0 else 0, col=(0.5, 0.0, rng.uniform(0.3, 0.7)))
    return m


# --------------------------------------------------------------------------- the other pieces
SH_LEN, SH_HALF, SH_RIDGE = 3.6, 1.6, 1.5      # ano1.py shelter


def shelter_branches(lod, rng):
    """Abrigo, paso 1 (abrigo_ramas): the cut poles and the ridge pole lying in a heap by the site."""
    m = Mesh()
    n = (14, 8, 5)[lod]
    for k in range(n):
        y = -0.5 + 1.0 * k / n + rng.normal(0, 0.05)
        L = rng.uniform(1.8, 2.4)
        x0 = rng.uniform(-1.4, -0.8)
        z = 0.03 + 0.05 * (k % 3)
        tube(m, [(x0, y, z), (x0 + L, y + rng.normal(0, 0.15), z + 0.02)], [0.035, 0.022], (5, 4, 3)[lod], "corteza",
             col=(0.1, 0.2, rng.uniform(0.3, 0.7)))
    tube(m, [(-1.9, 0.75, 0.06), (1.9, 0.9, 0.06)], 0.055, (6, 5, 4)[lod], "corteza", col=(0.1, 0.2, 0.5))
    for k in range(2):
        tube(m, [(-1.2 + 0.4 * k, -0.9, 0.06), (0.4 + 0.4 * k, -0.75, 0.07)], 0.05, (6, 5, 4)[lod], "corteza",
             col=(0.1, 0.2, 0.5))
    return m


def shelter_frame(lod, rng):
    """Abrigo, paso 2 (abrigo_armar): two forked posts, the ridge pole and poles leaning to the ground on
    both sides (an A-frame as in ano1.py); the open end looks to +X, the back is closed."""
    m = Mesh()
    sides = (6, 5, 4)[lod]
    for x in (-SH_LEN / 2, SH_LEN / 2):
        tube(m, [(x, 0, -0.25), (x, 0, SH_RIDGE)], 0.05, sides, "corteza", col=(0.1, 0.2, 0.5))
        for s in (-1, 1):   # the fork
            tube(m, [(x, 0, SH_RIDGE - 0.05), (x, s * 0.09, SH_RIDGE + 0.17)], 0.03, 4, "corteza", col=(0.1, 0.0, 0.5))
    tube(m, [(-SH_LEN / 2 - 0.3, 0, SH_RIDGE + 0.06), (SH_LEN / 2 + 0.4, 0, SH_RIDGE)], 0.055, sides, "corteza",
         col=(0.2, 0.0, 0.5))
    n = (12, 7, 4)[lod]
    for side in (-1, 1):
        for k in range(n):
            x = -SH_LEN / 2 + SH_LEN * (k + 0.5) / n + rng.normal(0, 0.04)
            tube(m, [(x + rng.normal(0, 0.05), side * (SH_HALF + 0.12), -0.05), (x, side * 0.05, SH_RIDGE + 0.1)],
                 [0.032, 0.022], (5, 4, 3)[lod], "corteza", col=(0.15, 0.1, rng.uniform(0.3, 0.7)))
    # the closed back: shorter poles leaning in from the end
    for k in range((5, 3, 2)[lod]):
        s = -1 + 2 * (k + 0.5) / (5, 3, 2)[lod]
        tube(m, [(-SH_LEN / 2 - 0.35, s * SH_HALF * 0.8, -0.05), (-SH_LEN / 2, s * 0.15, SH_RIDGE * (1 - abs(s) * 0.7))],
             0.025, 4, "corteza", col=(0.15, 0.1, 0.5))
    return m


def shelter_cover(lod, rng):
    """Abrigo, paso 3 (abrigo_cubrir): heather, bracken or turves laid on the poles, lumpy, the back closed."""
    m = Mesh()
    nu, ns = [(18, 8), (9, 4), (4, 2)][lod]
    ph = rng.uniform(0, 6, 3)
    for side in (-1, 1):
        def P(i, j, out, side=side):
            x = -SH_LEN / 2 - 0.1 + (SH_LEN + 0.15) * i / nu
            t = j / ns
            s = side * (0.03 + SH_HALF * t)
            z = SH_RIDGE + 0.1 - (SH_RIDGE + 0.1) * t
            n = np.array([0.0, side * SH_RIDGE, SH_HALF])
            n /= np.linalg.norm(n)
            lump = (0.05 * math.sin(3 * x + 5 * t + ph[0]) + 0.03 * math.sin(7 * x - 3 * t + ph[1])) * (lod < 2)
            p = np.array([x, s, z]) + n * ((0.08 + lump) if out else 0.02)
            p[2] = max(p[2], -0.05)
            return p
        slant = math.hypot(SH_HALF, SH_RIDGE)
        for out in (True, False):
            m.grid(lambda i, j: P(i, j, out), nu, ns, "cubierta",
                   lambda i, j: ((SH_LEN + 0.15) * i / nu, slant * j / ns), None,
                   lambda i, j: ((0.1 if out else 0.7), 0.3 * (j / ns), 0.5), flip=(side > 0) != out)
    pd = []
    for _ in range(90):
        side = rng.choice([-1, 1])
        x = rng.uniform(-SH_LEN / 2, SH_LEN / 2)
        t = rng.uniform(0.05, 0.95)
        n = np.array([0.0, side * SH_RIDGE, SH_HALF]) / math.hypot(SH_RIDGE, SH_HALF)
        pd.append((np.array([x, side * SH_HALF * t, SH_RIDGE * (1 - t)]) + n * 0.08, n + np.array([0, side * 0.6, -0.5])))
    twigs(m, pd, lod, rng, slot="cubierta")
    # back: a triangle of brush
    for k, dx in enumerate((-0.2, -0.12)):     # two sheets, so neither face is a duplicate of the other
        b = [m.vert(p, (0.4, 0.2, 0.5)) for p in ((-SH_LEN / 2 + dx, -SH_HALF, -0.05), (-SH_LEN / 2 + dx, SH_HALF, -0.05),
                                                   (-SH_LEN / 2 + dx + 0.05, 0, SH_RIDGE + 0.1))]
        uv = [(0, 0), (2 * SH_HALF, 0), (SH_HALF, SH_RIDGE)]
        m.face(b if k == 0 else b[::-1], "cubierta", uv if k == 0 else uv[::-1])
    return m


def woodstack(lod, rng, fill=1.0):
    """Lenera: split oak billets (0.6 m) stacked between two pairs of stakes, 1.8 m long and 1 m high."""
    m = Mesh()
    L, Hs, depth = 1.8, 1.0, 0.6
    for x in (-L / 2 - 0.06, L / 2 + 0.06):
        for y in (-depth / 2, depth / 2):
            tube(m, [(x, y, -0.3), (x, y, Hs + 0.15)], 0.04, (6, 4, 4)[lod], "corteza", col=(0.1, 0.2, 0.5))
    tube(m, [(-L / 2 - 0.2, -0.1, 0.04), (L / 2 + 0.2, -0.12, 0.04)], 0.045, 5, "corteza", col=(0.2, 0.4, 0.5))
    tube(m, [(-L / 2 - 0.2, 0.12, 0.04), (L / 2 + 0.2, 0.1, 0.04)], 0.045, 5, "corteza", col=(0.2, 0.4, 0.5))
    if lod == 2:
        top = Hs * fill
        for (x0, x1, y0, y1) in [(-L / 2, L / 2, -depth / 2, depth / 2)]:
            box = [(x0, y0, 0.08), (x1, y0, 0.08), (x1, y1, 0.08), (x0, y1, 0.08),
                   (x0, y0, top), (x1, y0, top), (x1, y1, top), (x0, y1, top)]
            ids = [m.vert(p, (0.3, 0.1, 0.5)) for p in box]
            for q, uv in (((0, 1, 5, 4), "xz"), ((1, 2, 6, 5), "yz"), ((2, 3, 7, 6), "xz"), ((3, 0, 4, 7), "yz"),
                          ((4, 5, 6, 7), "xy")):
                pick = {"xz": (0, 2), "yz": (1, 2), "xy": (0, 1)}[uv]
                m.face([ids[i] for i in q], "madera", [(box[i][pick[0]], box[i][pick[1]]) for i in q])
        return m
    size = (0.12, 0.2)[lod]
    rows = int(Hs * fill / size)
    for r in range(rows):
        n = int(L / size)
        for k in range(n):
            if fill < 1.0 and r == rows - 1 and k > n * 0.6:
                continue
            x = -L / 2 + size * (k + 0.5 + 0.5 * (r % 2)) - 0.5 * size * (r % 2) * (k == n - 1)
            z = 0.1 + size * (r + 0.5)
            r_ = size * rng.uniform(0.42, 0.55)
            a0 = rng.uniform(0, 2 * math.pi)
            # a split billet, 5-sided at LOD0 and 3 at LOD1, both ends chopped with the axe: a blunt,
            # off-centre point instead of a square saw cut (there is no saw, biblia 6)
            sides = (5, 3)[lod]
            y0, y1 = -depth / 2 + rng.normal(0, 0.02), depth / 2 + rng.normal(0, 0.02)
            zc = z + rng.normal(0, 0.01)
            tip = lambda: (rng.normal(0, 0.35 * r_), rng.normal(0, 0.35 * r_))  # noqa: E731
            t0, t1 = tip(), tip()
            cut = rng.uniform(0.05, 0.09)
            pts = [(x + t0[0], y0, zc + t0[1]), (x, y0 + cut, zc), (x, y1 - cut, zc), (x + t1[0], y1, zc + t1[1])]
            before = len(m.f)
            tube(m, pts, [r_ * 0.4, r_, r_, r_ * 0.4], sides, "madera",
                 col=(0.2 + 0.1 * (r == 0), 0.2 * (r == 0), rng.uniform(0.2, 0.8)), jitter=0.12, rng=rng)
            if a0 > 3.5:     # about half the billets still show bark on their round face
                for f in range(sides, 2 * sides, 2):
                    m.slot[before + f] = "corteza"
    # faggots of brush (tojo, xesta and oak twigs) tied with a withy: one on top, one leaning at the end
    if lod < 2 and fill >= 1.0:
        faggot(m, np.array([0.0, 0.0, 0.1 + Hs * fill + 0.1]), np.array([1.0, 0.15, 0.0]), lod, rng)
    if lod < 2:
        faggot(m, np.array([L / 2 + 0.35, -0.1, 0.55]), np.array([0.25, 0.1, 1.0]), lod, rng)
    return m


def faggot(m, centre, axis, lod, rng, length=1.3, radius=0.13):
    """A bundle of brush (haz de ramas) tied in the middle."""
    axis = axis / np.linalg.norm(axis)
    a, b = frame_of(axis)
    for _ in range((22, 9)[lod]):
        off = (a * rng.normal(0, radius * 0.5) + b * rng.normal(0, radius * 0.5))
        L = length * rng.uniform(0.8, 1.1)
        p0 = centre + off * 0.6 - axis * L / 2
        p1 = centre + off * 1.4 + axis * L / 2 + rng.normal(0, 0.05, 3)
        tube(m, [p0, (p0 + p1) / 2 + rng.normal(0, 0.02, 3), p1], [0.012, 0.01, 0.006], 3, "ramaje",
             col=(0.15, 0.1, rng.uniform(0.2, 0.8)), caps=False)
    tube(m, [centre - axis * 0.03, centre + axis * 0.03], radius * 0.75, 6, "varas", col=(0.2, 0.0, 0.5), caps=False)


def dead_hedge_path(pts, lod, rng, gate_gap=None):
    """Cercado: two rows of stakes 0.4 m apart along a path, with brush packed between them."""
    m = Mesh()
    pts = np.asarray(pts, float)
    seg = np.diff(pts, axis=0)
    lens = np.linalg.norm(seg, axis=1)
    total = float(lens.sum())
    cum = np.concatenate([[0], np.cumsum(lens)])

    def at(s):
        k = min(int(np.searchsorted(cum, s, side="right") - 1), len(seg) - 1)
        t = (s - cum[k]) / lens[k]
        p = pts[k] + seg[k] * t
        d = seg[k] / lens[k]
        return p, np.array([-d[1], d[0]])
    gap = (0.6, 1.0, 2.0)[lod]
    for k in range(int(total / gap) + 1):
        s = min(k * gap, total)
        p, nrm = at(s)
        for side in (-1, 1):
            q = p + nrm * side * 0.2 + rng.normal(0, 0.02, 2)
            tube(m, [(*q, -0.3), (*(q + rng.normal(0, 0.03, 2)), 1.15 + rng.normal(0, 0.06))], 0.03, (5, 4, 3)[lod],
                 "corteza", col=(0.1, 0.3, rng.uniform(0.3, 0.7)))
    nu = max(2, int(total / (0.25, 0.5, 1.0)[lod]))
    nv = (5, 3, 2)[lod]
    ph = rng.uniform(0, 6, 3)
    for side in (-1, 1):
        def P(i, j, side=side):
            s = total * i / nu
            p, nrm = at(min(s, total - 1e-6))
            t = j / nv
            top = 1.0 + 0.12 * math.sin(2.3 * s + ph[0]) + 0.08 * math.sin(5.1 * s + ph[1])
            if t < 1:
                w = 0.25 + 0.06 * math.sin(3 * s + 4 * t + ph[2]) * (lod < 2)
                return np.array([*(p + nrm * side * w), top * t])
            return np.array([*(p + nrm * side * 0.08), top + 0.05])
        m.grid(P, nu, nv, "ramaje", lambda i, j: (total * i / nu, 1.1 * j / nv), None,
               lambda i, j: (0.3 * (1 - j / nv) + 0.1, 0.4 * (1 - j / nv), 0.5), flip=side > 0)
    pd = []
    for _ in range(int(total * 7)):
        sv = rng.uniform(0, total)
        p, nrm = at(sv)
        side = rng.choice([-1, 1])
        z = rng.uniform(0.15, 1.05)
        pd.append(((*(p + nrm * side * 0.24), z), (*(nrm * side), rng.uniform(-0.3, 0.8))))
    twigs(m, pd, lod, rng)
    # brush ends
    for s in (0.0, total - 1e-6):
        p, nrm = at(s)
        d = np.array([nrm[1], -nrm[0]])
        for k, off in enumerate((-0.02, 0.02)):
            q = [m.vert((*(p + nrm * w + d * off), z), (0.3, 0.2, 0.5))
                 for w, z in ((-0.25, 0), (0.25, 0), (0.08, 1.05), (-0.08, 1.05))]
            uv = [(0, 0), (0.5, 0), (0.3, 1), (0.1, 1)]
            m.face(q if k == 0 else q[::-1], "ramaje", uv if k == 0 else uv[::-1])
    return m


def pen_ring(lod, rng, R=5.0, gap_deg=24.0):
    n = (48, 24, 12)[lod]
    h = math.radians(gap_deg) / 2
    pts = [(R * math.cos(h + (2 * math.pi - 2 * h) * k / n), R * math.sin(h + (2 * math.pi - 2 * h) * k / n))
           for k in range(n + 1)]
    return dead_hedge_path(pts, lod, rng)


def pen_gate(lod, rng):
    """Cercado, portilla: a woven hazel hurdle of 1.8 x 1.1 m, standing on its own two stakes."""
    m = Mesh()
    W, Hg = 1.8, 1.1
    nst = (7, 4, 2)[lod]
    for k in range(nst):
        x = -W / 2 + W * k / (nst - 1)
        tube(m, [(x, 0, -0.25), (x, 0, Hg + 0.08)], 0.028 if 0 < k < nst - 1 else 0.04, (5, 4, 3)[lod], "varas",
             col=(0.1, 0.3, 0.5))
    nrod = (14, 6, 0)[lod]
    for r in range(nrod):
        z = 0.1 + (Hg - 0.15) * r / max(nrod - 1, 1)
        pts = [(-W / 2 - 0.03 + (W + 0.06) * t, 0.025 * math.cos(math.pi * (t * (nst - 1) + r)), z)
               for t in np.linspace(0, 1, (nst - 1) * 2 + 1)]
        tube(m, pts, 0.014, 3, "varas", col=(0.1, splash(z) * 0.6, 0.5), caps=False)
    if lod == 2:
        for flip in (False, True):
            m.grid(lambda i, j: np.array([-W / 2 + W * i, 0.0, 0.08 + (Hg - 0.1) * j]), 1, 1, "varas",
                   lambda i, j: (W * i, Hg * j), col=lambda i, j: (0.1, 0.2, 0.5), flip=flip)
    return m


def stone_block(m, centre, size, rng, col, heading=None, tilt=0.0):
    """An angular granite piece as it comes out of the hill: a box with its corners pushed about (no
    rounding, no worked faces). size = (length, width, thickness)."""
    L, W, Th = size
    h = rng.uniform(0, 2 * math.pi) if heading is None else heading
    R = np.array([[math.cos(h), -math.sin(h), 0], [math.sin(h), math.cos(h), 0], [0, 0, 1]])
    t = tilt
    R = R @ np.array([[1, 0, 0], [0, math.cos(t), -math.sin(t)], [0, math.sin(t), math.cos(t)]])
    corners = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                q = np.array([sx * L / 2, sy * W / 2, sz * Th / 2])
                q += rng.uniform(-0.18, 0.18, 3) * np.array([L, W, Th])
                corners.append(np.asarray(centre) + R @ q)
    ids = [m.vert(q, col) for q in corners]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    for f in faces:
        P = [corners[i] for i in f]
        n = np.cross(P[1] - P[0], P[2] - P[0])
        ax = int(np.argmax(np.abs(n)))
        keep = [i for i in range(3) if i != ax]
        # split each quad into two triangles: the corners are not coplanar
        for tri in ((0, 1, 2), (0, 2, 3)):
            m.face([ids[f[i]] for i in tri], "piedra", [tuple(P[i][keep]) for i in tri])


def stone_heap(lod, rng):
    """Montón de piedra: granite taken from the hill (lajas, flat slabs, and angular blocks; unworked,
    not river cobbles) thrown on a core of rubble."""
    m = Mesh()
    lump_cap(m, 1.05, 0.3, (4, 2, 2)[lod], (20, 10, 8)[lod], "piedra", rng, lambda t: (0.6 - 0.3 * t, 0.2 * t, 0.5),
             noise=0.18)
    n = (40, 18, 0)[lod]
    for k in range(n):
        a = rng.uniform(0, 2 * math.pi)
        r = 1.05 * math.sqrt(rng.uniform(0, 1))
        base = 0.3 * max(0.0, 1 - (r / 1.05) ** 2) ** 0.8
        col = (0.3, 0.1, rng.uniform(0.2, 0.8))
        if rng.uniform() < 0.55:     # laja: a slab, lying on the slope of the heap
            L = rng.uniform(0.3, 0.65)
            size = (L, L * rng.uniform(0.5, 0.8), rng.uniform(0.05, 0.12))
            tilt = rng.uniform(0.1, 0.5) * (r / 1.05)
            stone_block(m, (r * math.cos(a), r * math.sin(a), base + size[2] / 2), size, rng, col,
                        heading=a + math.pi / 2, tilt=tilt)
        else:                        # bloque
            sz = rng.uniform(0.18, 0.38)
            size = (sz * rng.uniform(1.0, 1.6), sz, sz * rng.uniform(0.6, 0.9))
            stone_block(m, (r * math.cos(a), r * math.sin(a), base + size[2] * 0.35), size, rng, col)
    return m


def earth_heap(lod, rng):
    """Montón de tierra: loose earth and xabre from the post holes, the trench of the wall and the clay pit."""
    m = Mesh()
    lump_cap(m, 1.3, 0.6, (8, 4, 2)[lod], (32, 16, 8)[lod], "tierra", rng, lambda t: (0.2, 0.0, 0.3 + 0.4 * t),
             noise=0.12)
    return m


def log_pile(lod, rng):
    """Troncos apilados: oak trunks for the posts, 2.6-3.9 m long, thick and thin, a little crooked,
    4-3-2 on two sleepers, bark on, both ends chopped with the axe."""
    m = Mesh()
    sides = (10, 6, 5)[lod]
    for x in (-1.1, 1.1):
        tube(m, [(x + rng.normal(0, 0.08), -0.75, 0.06), (x + rng.normal(0, 0.08), 0.75, 0.07)], 0.07, (6, 5, 4)[lod],
             "corteza", col=(0.3, 0.4, 0.5))
    rows = (4, 3, 2)
    for r, k_n in enumerate(rows):
        for k in range(k_n):
            rad = rng.uniform(0.075, 0.15)
            y = (k - (k_n - 1) / 2) * 0.25 + rng.normal(0, 0.03)
            z = 0.12 + r * 0.2 + rad
            L = rng.uniform(2.6, 3.9)
            x0 = -L / 2 + rng.normal(0, 0.25)
            x1 = x0 + L
            bend = rng.normal(0, 0.05, 2)
            cut0, cut1 = rng.uniform(0.04, 0.08), rng.uniform(0.04, 0.08)
            pts = [(x0, y + rng.normal(0, 0.3) * rad, z + rng.normal(0, 0.3) * rad), (x0 + cut0, y, z),
                   (x0 + L * 0.5, y + bend[0], z + bend[1] * 0.5), (x1 - cut1, y, z),
                   (x1, y + rng.normal(0, 0.3) * rad, z + rng.normal(0, 0.3) * rad)]
            taper = rng.uniform(0.75, 0.95)
            tube(m, pts, [rad * 0.55, rad, rad * (1 + taper) / 2, rad * taper, rad * taper * 0.55], sides, "corteza",
                 col=(0.2 + 0.1 * r, 0.1, rng.uniform(0.3, 0.7)))
            m.slot[-1] = "madera"       # the chopped ends show fresh oak
            m.slot[-2] = "madera"
            for f in range(sides):      # and so do the chopped facets next to them
                m.slot[-2 - sides * 4 + f] = "madera"
                m.slot[-2 - sides + f] = "madera"
    return m


def heather_sheaf(m, centre, axis, lod, rng, length=1.0, radius=0.09):
    """A sheaf of heather (haz de brezo): many fine stems, bound near the butt, the tops fanning out."""
    axis = axis / np.linalg.norm(axis)
    a, b = frame_of(axis)
    butt = centre - axis * length * 0.5
    for _ in range((34, 12)[lod]):
        ang = rng.uniform(0, 2 * math.pi)
        rr = radius * math.sqrt(rng.uniform(0, 1))
        side = a * math.cos(ang) + b * math.sin(ang)
        L = length * rng.uniform(0.8, 1.1)
        p0 = butt + side * rr * 0.6 + axis * rng.uniform(-0.03, 0.03)
        p1 = butt + side * rr * 0.9 + axis * L * 0.45
        p2 = butt + side * (rr * 2.2 + rng.uniform(0, 0.08)) + axis * L + rng.normal(0, 0.03, 3)
        tube(m, [p0, p1, p2], [0.007, 0.006, 0.003], 3, "cubierta", col=(0.25, 0.0, rng.uniform(0.2, 0.8)), caps=False)
    band = butt + axis * length * 0.18
    tube(m, [band - axis * 0.025, band + axis * 0.025], radius * 0.7, 6, "varas", col=(0.25, 0.0, 0.5), caps=False)


def heather_heap(lod, rng):
    """Montón de brezo: sheaves of heather cut on the hill for the roof, stacked by the hut. Fine stems, not
    logs: at LOD2 a low lumpy mound carries the colour."""
    m = Mesh()
    lump_cap(m, 1.0, 0.18 if lod < 2 else 0.35, (4, 2, 2)[lod], (20, 10, 8)[lod], "cubierta", rng,
             lambda t: (0.5 - 0.2 * t, 0.0, 0.5), noise=0.25)
    n = (16, 8, 0)[lod]
    for k in range(n):
        layer = 0 if k < n * 0.6 else 1
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0.0, 0.75) * (1.0 if layer == 0 else 0.6)
        heading = rng.normal(0.0, 0.5) + (math.pi if k % 2 else 0.0)   # butts outwards, both ways
        d = np.array([math.cos(heading), math.sin(heading), rng.normal(0.08, 0.08)])
        c = np.array([r * math.cos(a), r * math.sin(a), 0.12 + layer * 0.14])
        heather_sheaf(m, c, d, lod, rng, length=rng.uniform(0.85, 1.1))
    return m


# ------------------------------------------------------------------------------------- catalogue
def piece(name, build, kind, ficha, tareas, paso=None, extra=None, variante_de=None):
    return dict(name=name, build=build, kind=kind, ficha=ficha, tareas=tareas, paso=paso, extra=extra or {},
                variante_de=variante_de)


VARIANTS = 3          # the roof and the daub of a dwelling: the base piece and _V1, _V2 (one seed each)
FICHA_BARRO = ("Barro manteado sobre el entramado (0,18 m de pared, más grueso al pie), desigual a mano, con uno a "
               "tres postes que asoman donde el barro no cubre, el zócalo oscuro de la lluvia (Canales G, 24-44 cm) "
               "y el barro sobre el dintel de la puerta; UV_Avance.u da lo manteado.")
FICHA_CUBIERTA = ("Cubierta de brezo atado en hiladas sobre 16 cabrios (47°): alero de 30-35 cm de grueso, desflecado, "
                  "labio de cada hilada, comba entre los cabrios y remate atado con dos vencejos y un penacho («nido»). "
                  "Reconstrucción (biblia 4.1; arquitectura-y-yacimientos.md 5).")
# Triangle budget per LOD of the layers that carry the most detail (checked by --comprobar)
BUDGET = {"Cubierta": (8000, 2000, 400), "Barro": (5500, 1500, 400), "Postes": (2600, 1200, 400)}
SHARP_DEG = {"Cubierta": 75.0}   # the lips of the courses shade soft (a smooth step, not a shingle edge)


def catalogue():
    out = []
    for D in (4.0, 5.0):
        tag = "D%d" % int(D * 10) if D % 1 else "D%d" % int(D)
        obra = "cabana_perecedera"
        common = "Vivienda: cabaña de postes y barro, %.1f m de diámetro interior (construccion.json, %s)" % (D, obra)
        out += [
            piece("SM_Vivienda_%s_Postes" % tag, lambda lod, rng, D=D: hut_posts(D, lod, rng), obra,
                  common + ". Postes, durmiente y cabrios de roble, con los aros de varas para la cubierta.",
                  ["levantar_armazon"], "postes"),
            piece("SM_Vivienda_%s_Entramado" % tag, lambda lod, rng, D=D: hut_wattle(D, lod, rng), obra,
                  common + ". Estacas y varas de avellano tejidas; UV_Avance.u da lo tejido desde la puerta.",
                  ["tejer_paredes"], "entramado"),
            piece("SM_Vivienda_%s_Barro" % tag, lambda lod, rng, D=D: hut_daub(D, lod, rng), obra,
                  common + ". " + FICHA_BARRO, ["mantear"], "barro"),
            piece("SM_Vivienda_%s_Cubierta" % tag, lambda lod, rng, D=D: hut_roof(D, lod, rng), obra,
                  common + ". " + FICHA_CUBIERTA, ["atar_cubierta"], "cubierta"),
            piece("SM_Vivienda_%s_Puerta" % tag, lambda lod, rng, D=D: hut_door(D, lod, rng), obra,
                  common + ". Umbral de roble y puerta de varas tejidas, abierta contra la pared.",
                  ["puerta"], "puerta"),
            piece("SM_Vivienda_%s_Hogar" % tag, lambda lod, rng, D=D: hut_hearth(D, lod, rng), obra,
                  common + ". Hogar en el centro: placa de arcilla con piedras alrededor.",
                  ["suelo_hogar"], "hogar"),
        ]
        # the same layer with another seed: the game takes one per hut (LethesHut.cpp, by the work id)
        for v in range(1, VARIANTS):
            out += [
                piece("SM_Vivienda_%s_Barro_V%d" % (tag, v), lambda lod, rng, D=D: hut_daub(D, lod, rng), obra,
                      common + ". " + FICHA_BARRO + " Variante %d (otra semilla)." % v, ["mantear"], "barro",
                      variante_de="SM_Vivienda_%s_Barro" % tag),
                piece("SM_Vivienda_%s_Cubierta_V%d" % (tag, v), lambda lod, rng, D=D: hut_roof(D, lod, rng), obra,
                      common + ". " + FICHA_CUBIERTA + " Variante %d (otra semilla)." % v, ["atar_cubierta"],
                      "cubierta", variante_de="SM_Vivienda_%s_Cubierta" % tag),
            ]
    out += [
        piece("SM_Abrigo_Ramas", shelter_branches, "abrigo",
              "Abrigo provisional, paso 1: varas y la cumbrera cortadas, en el suelo.", ["abrigo_ramas"], "ramas"),
        piece("SM_Abrigo_Armazon", shelter_frame, "abrigo",
              "Abrigo provisional, paso 2: dos horcones, la cumbrera y varas apoyadas (lado abierto a +X).",
              ["abrigo_armar"], "armazon"),
        piece("SM_Abrigo_Cubierta", shelter_cover, "abrigo",
              "Abrigo provisional, paso 3: brezo, helecho o tepes sobre las varas; el fondo cerrado.",
              ["abrigo_cubrir"], "cubierta"),
        piece("SM_Lenera", lambda lod, rng: woodstack(lod, rng, 1.0), "lenera",
              "Leñera llena: roble hendido en tarugos de 0,6 m con las testas a hacha, entre dos pares de estacas, y haces de ramas (zonas: leña de la casa).",
              [], None),
        piece("SM_Lenera_Media", lambda lod, rng: woodstack(lod, rng, 0.5), "lenera",
              "Leñera a medias: la misma, con la mitad de la leña.", [], None),
        piece("SM_Cercado_Tramo", lambda lod, rng: dead_hedge_path([(-1.0, 0.0), (1.0, 0.0)], lod, rng), "cercado",
              "Cercado de ramas: tramo recto de 2 m (dos filas de estacas con ramaje entre ellas), para seguir un trazado.",
              [], None),
        piece("SM_Cercado_Anillo", pen_ring, "cercado",
              "Cercado de ramas para el ganado: anillo de 10 m de diámetro con la entrada a +X.", [], None),
        piece("SM_Cercado_Portilla", pen_gate, "cercado",
              "Portilla del cercado: zarzo de varas de 1,8 × 1,1 m.", [], None),
        piece("SM_Monton_Piedra", stone_heap, "monton",
              "Montón de piedra de la obra: lajas y bloques angulosos de granito del cerro, sin labrar (no cantos rodados).", ["desbroce", "agujeros_zanja"], None),
        piece("SM_Monton_Tierra", earth_heap, "monton",
              "Montón de tierra y xabre de los agujeros, la zanja y el barrero.", ["agujeros_zanja", "sacar_barro"], None),
        piece("SM_Pila_Troncos", log_pile, "monton",
              "Troncos de roble para postes, de largo y grueso desiguales, con corteza y las puntas a hacha, apilados sobre dos durmientes.", ["cortar_postes"], None),
        piece("SM_Monton_Brezo", heather_heap, "monton",
              "Haces de brezo de tallo fino, atados por la base, cortados en el monte para la cubierta.", ["recoger_cubierta"], None),
    ]
    return out


def sharp_of(name):
    for k, v in SHARP_DEG.items():
        if "_%s" % k in name:
            return v
    return 40.0


def seed_of(name):
    return zlib.crc32(name.encode()) & 0xFFFFFFFF


def build_all():
    out = []
    for p in catalogue():
        meshes = [p["build"](lod, np.random.default_rng(seed_of(p["name"]))) for lod in LODS]
        out.append((p, meshes))
    return out


# --------------------------------------------------------------------------------------- blender
def to_blender(name, m, mats, sharp_deg=40.0):
    import bpy
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in m.v], [], [tuple(f) for f in m.f])
    used = [s for s in SLOTS if s in set(m.slot)]
    for s in used:
        me.materials.append(mats[s])
    idx = {s: i for i, s in enumerate(used)}
    me.polygons.foreach_set("material_index", [idx[s] for s in m.slot])
    for layer_name, data in (("UV_Metros", m.uv0), ("UV_Avance", m.uv1)):
        uv = me.uv_layers.new(name=layer_name)
        flat = [c for face in data for uvc in face for c in uvc]
        uv.data.foreach_set("uv", flat)
    col = me.color_attributes.new("Canales", "FLOAT_COLOR", "POINT")
    col.data.foreach_set("color", [c for rgba in m.col for c in rgba])
    if me.validate(clean_customdata=False):
        print("  %s: la malla tenía caras o aristas rotas (corregidas)" % name)
    me.shade_smooth()
    try:
        me.set_sharp_from_angle(angle=math.radians(sharp_deg))
    except Exception:  # noqa: BLE001 - older Blender: smooth everywhere
        pass
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def materials():
    import bpy
    mats = {}
    for s, (_what, rgb, rough) in SLOTS.items():
        mat = bpy.data.materials.new(s)
        try:
            mat.use_nodes = True
        except Exception:  # noqa: BLE001 - always on in recent Blender
            pass
        nt = mat.node_tree
        bsdf = nt.nodes.get("Principled BSDF")
        attr = nt.nodes.new("ShaderNodeAttribute")
        attr.attribute_name = "Canales"
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(attr.outputs["Color"], sep.inputs["Color"])
        # base * (1 - 0.6 R) * mix(1, mud, G) * (0.85 + 0.3 B): what the library material should do too
        base = nt.nodes.new("ShaderNodeRGB")
        base.outputs[0].default_value = (*rgb, 1.0)
        ao = nt.nodes.new("ShaderNodeMath")
        ao.operation = "MULTIPLY_ADD"
        ao.inputs[1].default_value = -0.6
        ao.inputs[2].default_value = 1.0
        nt.links.new(sep.outputs[0], ao.inputs[0])
        var = nt.nodes.new("ShaderNodeMath")
        var.operation = "MULTIPLY_ADD"
        var.inputs[1].default_value = 0.3
        var.inputs[2].default_value = 0.85
        nt.links.new(sep.outputs[2], var.inputs[0])
        k = nt.nodes.new("ShaderNodeMath")
        k.operation = "MULTIPLY"
        nt.links.new(ao.outputs[0], k.inputs[0])
        nt.links.new(var.outputs[0], k.inputs[1])
        scaled = nt.nodes.new("ShaderNodeMix")
        scaled.data_type = "RGBA"
        scaled.blend_type = "MULTIPLY"
        scaled.inputs["Factor"].default_value = 1.0
        nt.links.new(base.outputs[0], scaled.inputs[6])
        nt.links.new(k.outputs[0], scaled.inputs[7])
        mud = nt.nodes.new("ShaderNodeMix")
        mud.data_type = "RGBA"
        mud.inputs[7].default_value = (0.10, 0.075, 0.05, 1.0)
        nt.links.new(sep.outputs[1], mud.inputs["Factor"])
        nt.links.new(scaled.outputs[2], mud.inputs[6])
        nt.links.new(mud.outputs[2], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = rough
        mat.diffuse_color = (*rgb, 1.0)
        mats[s] = mat
    return mats


def reset_scene():
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    sc.unit_settings.scale_length = 1.0
    return sc


def export_fbx(ob, path):
    """1 unit = 1 cm in the file: the mesh is scaled by 100 and the scene unit is the centimetre."""
    import bpy
    sc = bpy.context.scene
    sc.unit_settings.scale_length = 0.01
    ob.data.transform(np.diag([100.0, 100.0, 100.0, 1.0]).tolist())
    for o in sc.objects:
        if o is not None:
            o.select_set(o == ob)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_UNITS", global_scale=1.0, axis_forward="-Z", axis_up="Y",
                             mesh_smooth_type="FACE", use_mesh_modifiers=False, add_leaf_bones=False,
                             bake_anim=False, colors_type="LINEAR", use_tspace=False, path_mode="STRIP",
                             embed_textures=False)
    ob.data.transform(np.diag([0.01, 0.01, 0.01, 1.0]).tolist())
    sc.unit_settings.scale_length = 1.0


def write_all(built):
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    reset_scene()
    mats = materials()
    manifest = {
        "que": "Cabañas y piezas del campamento del año 1 para Unreal (U1). Generado por tools/render/cabanas_juego.py.",
        "certeza": "reconstruccion",
        "fuentes": "docs/arte/biblia-visual.md 4.1-4.2; data/construccion.json (obras, tareas y medidas); "
                   "docs/historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md 7.1 bis",
        "solar": "Solar reconstruido (R3 de Iria): el núcleo coloca cada cabaña en un solar de construccion.json; "
                 "ninguna pieza calca el plano de las casas de piedra de hoy.",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba en Unreal; pivote en el suelo, en el centro; "
                    "la puerta y el lado abierto miran a +X (Blender +X = Unreal +X; Unreal invierte la Y: "
                    "caja_unreal_cm es la que debe dar la importación).",
        "canales": {"UV_Metros": "UV0, metros de la superficie real (textura de 1 m a escala 1:1)",
                    "UV_Avance": "UV1: u = avance alrededor de la pared desde la jamba derecha (0-1), v = altura (0-1)",
                    "Canales": "color de vértice lineal: R oclusión y hollín, G barro salpicado, B variación, A = 1"},
        "slots": {s: w for s, (w, _c, _r) in SLOTS.items()},
        "lod_pantalla": list(LOD_SCREEN),
        "presupuesto_triangulos": {
            **{k: {"LOD0": a, "LOD1": b, "LOD2": c} for k, (a, b, c) in BUDGET.items()},
            "por_que": "Segunda pasada de las cubiertas (22-12, 0082): la cubierta con hiladas, alero grueso y remate "
                       "pasa de unos 2 800 a unos 7 500 triángulos en LOD0 (de 780 a unos 1 700 en LOD1); el barro, de "
                       "2 100 a unos 4 300. Con 6-8 cabañas son unos 90 000 triángulos de cerca: poco para el plano A. "
                       "Antía fija el tope por escena en Unreal."},
        "variantes": "Las piezas con «variante_de» son la misma capa con otra semilla (alero, comba, hiladas, manchas, "
                     "postes que asoman): el juego elige una por cabaña con el id de la obra (LethesHut.cpp).",
        "orden_de_obra": "Lo da el núcleo: el barro (mantear) va tras la cubierta (atar_cubierta) y el entramado "
                         "(tejer_paredes); cada capa se enseña cuando su tarea está hecha.",
        "piezas": [],
    }
    for p, meshes in built:
        entry = {"nombre": p["name"], "obra": p["kind"], "ficha": p["ficha"], "tareas": p["tareas"],
                 "capa": p["paso"], "lods": []}
        if p.get("variante_de"):
            entry["variante_de"] = p["variante_de"]
        for lod, m in zip(LODS, meshes):
            ob = to_blender("%s_LOD%d" % (p["name"], lod), m, mats, sharp_of(p["name"]))
            fname = "%s_LOD%d.fbx" % (p["name"], lod)
            me = ob.data
            me.calc_loop_triangles()
            co = np.array([v.co[:] for v in me.vertices])
            lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
            export_fbx(ob, os.path.join(OUT_DIR, fname))
            entry["lods"].append({
                "archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
                "slots": [mt.name for mt in me.materials],
                "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]],
                # Unreal flips the Y axis of an FBX from Blender (right-handed to left-handed)
                "caja_unreal_cm": [[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                                   [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)]]})
            bpy.data.objects.remove(ob)
        manifest["piezas"].append(entry)
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


# ------------------------------------------------------------------------- reading the FBX back
def fbx_nodes(path):
    """Minimal reader of binary FBX 7.x: yields (name path, properties) of every node."""
    with open(path, "rb") as f:
        data = f.read()
    if not data.startswith(b"Kaydara FBX Binary"):
        raise ValueError("%s: not a binary FBX" % path)
    version = struct.unpack("<I", data[23:27])[0]
    wide = version >= 7500
    out = []

    def prop(pos):
        t = data[pos:pos + 1]
        pos += 1
        if t in b"YCIFDL":
            fmt = {b"Y": "<h", b"C": "<?", b"I": "<i", b"F": "<f", b"D": "<d", b"L": "<q"}[t]
            v = struct.unpack_from(fmt, data, pos)[0]
            return v, pos + struct.calcsize(fmt)
        if t in b"fdlib":
            n, enc, clen = struct.unpack_from("<III", data, pos)
            pos += 12
            raw = data[pos:pos + clen]
            if enc == 1:
                raw = zlib.decompress(raw)
            fmt = {b"f": "f", b"d": "d", b"l": "q", b"i": "i", b"b": "?"}[t]
            return np.frombuffer(raw, dtype="<" + fmt, count=n), pos + clen
        if t in b"SR":
            n = struct.unpack_from("<I", data, pos)[0]
            return data[pos + 4:pos + 4 + n], pos + 4 + n
        raise ValueError("bad property type %r" % t)

    def node(pos, parent):
        if wide:
            end, nprops, _plen = struct.unpack_from("<QQQ", data, pos)
            pos += 24
        else:
            end, nprops, _plen = struct.unpack_from("<III", data, pos)
            pos += 12
        nlen = data[pos]
        name = data[pos + 1:pos + 1 + nlen].decode()
        pos += 1 + nlen
        if end == 0:
            return None, pos
        props = []
        for _ in range(nprops):
            v, pos = prop(pos)
            props.append(v)
        here = parent + "/" + name
        out.append((here, props))
        null = 25 if wide else 13
        while pos < end - null or (pos < end and data[pos:end].strip(b"\0")):
            child_end, pos = node(pos, here)
            if child_end is None:
                break
        return end, end

    pos = 27
    while pos < len(data) - 200:
        end, pos = node(pos, "")
        if end is None:
            break
    return out


def check_fbx(path):
    nodes = fbx_nodes(path)
    unit = None
    verts = None
    polys = None
    for name, props in nodes:
        if name.endswith("/GlobalSettings/Properties70/P") and props and props[0] == b"UnitScaleFactor":
            unit = props[-1]
        if name.endswith("/Geometry/Vertices"):
            verts = props[0]
        if name.endswith("/Geometry/PolygonVertexIndex"):
            polys = props[0]
    v = verts.reshape(-1, 3)
    tris = int(sum(1 for i in polys if i < 0) and (len(polys) - 2 * int((polys < 0).sum())))
    return unit, v.min(axis=0), v.max(axis=0), tris


def comprobar():
    with open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8") as f:
        man = json.load(f)
    bad = 0
    total = 0
    for p in man["piezas"]:
        tri = []
        for lod in p["lods"]:
            path = os.path.join(OUT_DIR, lod["archivo"])
            total += os.path.getsize(path)
            unit, lo, hi, tris = check_fbx(path)
            # FBX axes of the Blender exporter with forward -Y, up Z: the file keeps Blender's axes
            exp_lo, exp_hi = np.array(lod["caja_cm"][0]), np.array(lod["caja_cm"][1])
            ok = abs(unit - 1.0) < 1e-4 and np.allclose(lo, exp_lo, atol=0.5) and np.allclose(hi, exp_hi, atol=0.5) \
                and tris == lod["triangulos"]
            bad += not ok
            tri.append(tris)
            if not ok:
                print("MAL", lod["archivo"], "unidad", unit, "caja", lo.round(1), hi.round(1), "esperada", exp_lo, exp_hi,
                      "triangulos", tris, lod["triangulos"])
        if not tri[0] > tri[1] > tri[2]:
            bad += 1
            print("MAL", p["nombre"], "los LOD no bajan:", tri)
        layer = (p.get("variante_de") or p["nombre"]).rsplit("_", 1)[-1]
        top = man.get("presupuesto_triangulos", {}).get(layer) if p["nombre"].startswith("SM_Vivienda") else None
        if top and any(t > top["LOD%d" % k] for k, t in enumerate(tri)):
            bad += 1
            print("MAL", p["nombre"], "pasa del presupuesto de triángulos:", tri, top)
        if p.get("variante_de") and p["variante_de"] not in {q["nombre"] for q in man["piezas"]}:
            bad += 1
            print("MAL", p["nombre"], "es variante de una pieza que no está:", p["variante_de"])
        print("%-30s LOD0-2 %6d %6d %5d triángulos  caja %s cm" % (p["nombre"], *tri,
              " x ".join("%.0f" % (b - a) for a, b in zip(*p["lods"][0]["caja_cm"]))))
    print("FBX: %d archivos, %.2f MB" % (sum(len(p["lods"]) for p in man["piezas"]), total / 1e6))
    print("COMPROBAR:", "OK" if not bad else "%d problemas" % bad)
    return bad == 0


# ----------------------------------------------------------------------------------- the preview
VIEWS = {
    "cabanas": dict(file="cabanas-juego.jpg", scale=28.5, target=(10.6, 0.2, 1.6), offset=(-9.0, -40.0, 24.0),
                    caption="Castrolandín, año 1 (300 a. C.): la vivienda de 4 m para Unreal, capa a capa en el orden "
                            "del núcleo (el barro va tras la cubierta), sus tres LOD y la de 5 m. Todo reconstrucción (biblia visual "
                            "§4.1; construccion.json); materiales provisionales por canal, que en el PC se cambian "
                            "por los de biblioteca."),
    "piezas": dict(file="cabanas-juego-piezas.jpg", scale=28.5, target=(11.6, 0.2, 0.6), offset=(-8.0, -40.0, 27.0),
                   caption="Castrolandín, año 1 (300 a. C.): abrigo en sus tres pasos, leñeras, troncos, montones de "
                           "la obra y cercado de ramas, para Unreal (LOD0). Todo reconstrucción (biblia visual §4.2 "
                           "y §4.4; construccion.json, P64); materiales provisionales por canal."),
}


def layout(view):
    """(piece, lod, x, y, heading, label) for each view; the label goes on the first piece of a group."""
    hut = ["SM_Vivienda_D4_%s" % s for s in ("Postes", "Entramado", "Cubierta", "Barro", "Puerta", "Hogar")]
    if view == "cabanas":
        out = []
        names = ["1 postes", "2 + entramado", "3 + cubierta", "4 + barro, puerta y hogar"]
        for k, n in enumerate((1, 2, 3, 6)):
            for i, name in enumerate(hut[:n]):
                out.append((name, 0, k * 5.8, 4.5, -60.0, names[k] if i == 0 else None))
        for k, lod in enumerate((0, 1, 2)):
            for i, name in enumerate(hut):
                out.append((name, lod, 2.9 + k * 5.8, -3.5, -60.0, "LOD%d" % lod if i == 0 else None))
        for i, name in enumerate(hut):
            out.append((name.replace("_D4_", "_D5_"), 0, 2.9 + 3 * 5.8 + 0.6, -3.5, -60.0,
                        "5 m de diámetro" if i == 0 else None))
        return out
    return [("SM_Abrigo_Ramas", 0, 0.0, 4.0, -20, "abrigo: ramas"), ("SM_Abrigo_Armazon", 0, 5.0, 4.0, -20, "armazón"),
            ("SM_Abrigo_Armazon", 0, 10.0, 4.0, -20, None), ("SM_Abrigo_Cubierta", 0, 10.0, 4.0, -20, "cubierta"),
            ("SM_Lenera", 0, 15.0, 4.5, -15, "leñera"), ("SM_Lenera_Media", 0, 18.0, 4.5, -15, "a medias"),
            ("SM_Pila_Troncos", 0, 0.5, -2.5, -10, "troncos"), ("SM_Monton_Piedra", 0, 5.0, -2.2, 0, "piedra"),
            ("SM_Monton_Tierra", 0, 8.4, -2.2, 0, "tierra"), ("SM_Monton_Brezo", 0, 11.8, -2.2, 0, "brezo"),
            ("SM_Cercado_Anillo", 0, 20.5, -3.0, 200, "cercado de ramas"),
            ("SM_Cercado_Portilla", 0, 20.5 - 4.7, -3.0 - 1.7, 110, "portilla")]


def preview(built, res, samples, threads, view):
    """Check render of one view (VIEWS): the pieces on a flat ground, labels projected from their positions."""
    import bpy
    from bpy_extras.object_utils import world_to_camera_view
    sc = reset_scene()
    mats = materials()
    by = {p["name"]: meshes for p, meshes in built}
    labels = []
    for name, lod, x, y, rot, text in layout(view):
        ob = to_blender(name, by[name][lod], mats)
        ob.location = (x, y, 0)
        ob.rotation_euler = (0, 0, math.radians(rot))
        if text:
            labels.append((text, (x, y, 0.0)))
    bpy.ops.mesh.primitive_plane_add(size=300, location=(10, 0, -0.002))
    g = bpy.context.active_object
    gm = bpy.data.materials.new("suelo")
    bs = gm.node_tree.nodes["Principled BSDF"]
    bs.inputs["Base Color"].default_value = (0.075, 0.07, 0.045, 1)
    bs.inputs["Roughness"].default_value = 1.0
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
    sun.energy = 2.4
    sun.angle = math.radians(3)
    so = bpy.data.objects.new("sol", sun)
    so.rotation_euler = (math.radians(52), 0, math.radians(-40))
    sc.collection.objects.link(so)
    v = VIEWS[view]
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = v["scale"]
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    target = np.array(v["target"])
    pos = target + np.array(v["offset"])
    d = target - pos
    co.location = pos
    co.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0, math.atan2(d[1], d[0]) - math.pi / 2)
    sc.camera = co
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    w, h = res
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.2
    bpy.context.view_layer.update()
    marks = []
    for text, p in labels:
        q = world_to_camera_view(sc, co, __import__("mathutils").Vector(p))
        marks.append((text, int(q.x * w), int((1 - q.y) * h)))
    tmp = os.path.join(OUT_DIR, "_previa.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    dst = os.path.join(os.path.dirname(PREVIEW), v["file"])
    label(tmp, dst, w, h, marks, v["caption"])
    os.remove(tmp)
    return dst


def label(src, dst, w, h, marks, cap):
    from PIL import Image, ImageDraw, ImageFont
    im = Image.open(src).convert("RGB")
    dr = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype("DejaVuSans.ttf", max(11, w // 100))
        small = ImageFont.truetype("DejaVuSans.ttf", max(10, w // 115))
    except OSError:
        font = small = ImageFont.load_default()
    for text, x, y in marks:
        tw = dr.textlength(text, font=font)
        y = y + int(0.035 * h)
        dr.rectangle([x - tw / 2 - 4, y - 2, x + tw / 2 + 4, y + font.size + 4], fill=(20, 18, 15))
        dr.text((x - tw / 2, y), text, fill=(245, 240, 225), font=font)
    bar = int(0.085 * h)
    dr.rectangle([0, h - bar, w, h], fill=(20, 18, 15))
    words, lines, cur = cap.split(), [], ""
    for wd in words:
        if dr.textlength(cur + " " + wd, font=small) > 0.98 * w:
            lines.append(cur)
            cur = wd
        else:
            cur = (cur + " " + wd).strip()
    lines.append(cur)
    for k, line in enumerate(lines[:3]):
        dr.text((int(0.01 * w), h - bar + int(0.008 * h) + k * (small.size + 3)), line, fill=(235, 230, 215), font=small)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    im.save(dst, quality=88)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--previa", action="store_true", help="also render docs/capturas/render/cabanas-juego.jpg")
    ap.add_argument("--solo-previa", action="store_true", help="only the check render (FBX untouched)")
    ap.add_argument("--comprobar", action="store_true", help="re-read the FBX files and the manifest")
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    a = ap.parse_args(argv)
    if a.comprobar:
        return 0 if comprobar() else 1
    built = build_all()
    if not a.solo_previa:
        man = write_all(built)
        print("escritas %d piezas en %s" % (len(man["piezas"]), OUT_DIR))
        ok = comprobar()
        if not ok:
            return 1
    if a.previa or a.solo_previa:
        w, h = (int(x) for x in a.res.split("x"))
        for view in VIEWS:
            print("previa:", preview(built, (w, h), a.samples, a.threads, view))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
