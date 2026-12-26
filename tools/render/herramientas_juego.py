"""Hand tools for the first person of the demo (decision 0085, 48b; demo-unreal.md 15.1, stop U4a): ten tools made
to be seen at 40 cm from the eye: iron sickle, iron axe, wooden hoe, water jar, hand basket, spindle with its whorl,
spear, caetra, knife and staff.

Same contract as the huts and the objects (tools/render/cabanas_juego.py, objetos_juego.py): one FBX per piece and
LOD (LOD0 for the hand in first person, LOD1-2 for when someone else carries it), 1 unit = 1 cm, Z up, Blender +X =
Unreal +X, one material slot per surface, UV0 in metres, UV1 and the colour attribute "Canales" (R dark: soot, pits,
incisions; G mud; B wear: honed edge, polished grip, burnish).

Pivot: the main grip of each tool (the jar and the basket, on the ground at their centre). Every grip is a socket:
an empty "SOCKET_<name>" parented to the mesh in the FBX (the Unreal importer makes it a static mesh socket) and, in
the manifest, "agarres" with its position and frame in Blender and in Unreal (cabanas_importar.py adds the sockets
from there if the FBX ones did not come in). Frame of a grip socket: X along the grip axis towards the working end
(the index finger is on that side), Z from the axis towards the palm, Y = Z x X; for an open-hand rest ("cabeza",
"dedos") the manifest says what it is.

The proportions are those of the people of the game (adults 155 and 163 cm, indumentaria-y-aspecto.md 1): palm
width 7.5-8.5 cm, so the handles are 2.6-3.6 cm thick (a whole hand round them) and a two-handed haft leaves at
least 9 cm between grips.

What is consensus and what is reconstruction goes in each piece ("certeza") and in the sheet; the open questions for
Iria are in "pregunta". Nothing is copied from other games; all the meshes are made here (docs/licencias.md).

Needs Blender as a Python module. Usage:
  python tools/render/herramientas_juego.py                 # FBX + manifest (about 10 s)
  python tools/render/herramientas_juego.py --lamina        # and the sheet docs/capturas/herramientas-mano.jpg
  python tools/render/herramientas_juego.py --lamina --prueba   # the sheet at low resolution (about 1 min)
  python tools/render/herramientas_juego.py --comprobar     # re-read the FBX files and their sockets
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
import objetos_juego as oj  # noqa: E402  (its slots: hierro, ceramica, cesteria, cuero, lana_tejida, barro_cocido)

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Herramientas")
SHEET = os.path.join(ROOT, "docs", "capturas", "herramientas-mano.jpg")
cj.SLOTS.update({
    "madera_mango": ("mango de madera dura (fresno o roble), sin corteza, más oscuro y pulido donde agarra la mano",
                     (0.26, 0.17, 0.09), 0.7),
    "bronce": ("bronce fundido, dorado oscuro gastado con pátina en los huecos; brillante donde roza la mano",
               (0.30, 0.20, 0.08), 0.45),
})
LODS = cj.LODS
SIDES = {0: 1.0, 1: 0.5, 2: 0.25}


def ns(n, lod, low=4):
    return max(low, int(round(n * SIDES[lod])))


def unit(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


# ------------------------------------------------------------------------------------------- helpers
def orient_closed(m, f0):
    """Faces m.f[f0:] form closed shells: make their winding outward (positive signed volume of the whole set)."""
    vol = 0.0
    V = np.asarray(m.v)
    for f in m.f[f0:]:
        a = V[f[0]]
        for i in range(1, len(f) - 1):
            vol += float(np.dot(a, np.cross(V[f[i]], V[f[i + 1]])))
    if vol < 0:
        for k in range(f0, len(m.f)):
            m.f[k] = m.f[k][::-1]
            m.uv0[k] = m.uv0[k][::-1]
            m.uv1[k] = m.uv1[k][::-1]


def loft(m, rings, slot, col=None, caps=(True, True), uvw=None, slot_of=None):
    """Closed rings (lists of points, same count) lofted in order; UV0 u = metres round, v = metres along.
    col(k, s) -> channels; slot_of(k, s) -> slot of the quad (k, s). The winding is made outward."""
    f0 = len(m.f)
    n = len(rings[0])
    along = [0.0]
    for a, b in zip(rings[:-1], rings[1:]):
        along.append(along[-1] + float(np.linalg.norm(np.mean(b, axis=0) - np.mean(a, axis=0))))
    ids = [[m.vert(p, col(k, s) if col else (0.0, 0.0, 0.5)) for s, p in enumerate(r)] for k, r in enumerate(rings)]
    for k in range(len(rings) - 1):
        per = [0.0]
        for s in range(n):
            per.append(per[-1] + float(np.linalg.norm(np.asarray(rings[k][(s + 1) % n]) - np.asarray(rings[k][s]))))
        for s in range(n):
            s1 = (s + 1) % n
            u0, u1 = per[s], per[s + 1]
            m.face([ids[k][s], ids[k][s1], ids[k + 1][s1], ids[k + 1][s]], slot_of(k, s) if slot_of else slot,
                   [(u0, along[k]), (u1, along[k]), (u1, along[k + 1]), (u0, along[k + 1])])
    for k, on in ((0, caps[0]), (len(rings) - 1, caps[1])):
        if not on:
            continue
        r = np.asarray(rings[k])
        c = r.mean(axis=0)
        e1 = unit(r[0] - c)
        nrm = np.cross(r[1] - r[0], r[2] - r[0])
        e2 = np.cross(unit(nrm) if np.linalg.norm(nrm) > 1e-12 else np.array([0, 0, 1.0]), e1)
        uv = [(float((p - c) @ e1), float((p - c) @ e2)) for p in r]
        m.face(ids[k][::-1] if k == 0 else ids[k], slot_of(k if k == 0 else k - 1, 0) if slot_of else slot,
               uv[::-1] if k == 0 else uv)
    orient_closed(m, f0)
    return ids


def frames(pts):
    """Parallel-transport frames (a, b) along a polyline."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    a0, _b = cj.frame_of(pts[1] - pts[0])
    out = []
    for k in range(n):
        d = unit(pts[min(k + 1, n - 1)] - pts[max(k - 1, 0)])
        a0 = unit(a0 - d * (a0 @ d))
        out.append((a0.copy(), np.cross(d, a0)))
    return out


def rod(m, pts, rx, ry=None, sides=12, slot="madera_mango", col=None, rng=None, noise=0.0, caps=(True, True),
        slot_of=None, twist_ref=None):
    """Oval rod along a polyline: rx, ry per point (ry = rx if None); noise = relative wobble of the radius (wood);
    twist_ref = a vector that fixes where the rx axis points at the first ring."""
    pts = [np.asarray(p, float) for p in pts]
    n = len(pts)
    rx = list(rx) if hasattr(rx, "__len__") else [rx] * n
    ry = rx if ry is None else (list(ry) if hasattr(ry, "__len__") else [ry] * n)
    fr = frames(pts)
    if twist_ref is not None:
        d0 = unit(pts[1] - pts[0])
        a = unit(np.asarray(twist_ref, float) - d0 * (np.asarray(twist_ref, float) @ d0))
        rot = math.atan2(float(np.cross(fr[0][0], a) @ d0), float(fr[0][0] @ a))
        fr = [(math.cos(rot) * fa + math.sin(rot) * fb, -math.sin(rot) * fa + math.cos(rot) * fb) for fa, fb in fr]
    ph = rng.uniform(0, 6.283, 4) if rng is not None else np.zeros(4)
    rings = []
    for k in range(n):
        fa, fb = fr[k]
        ring = []
        for s in range(sides):
            t = 2 * math.pi * s / sides
            w = 1.0
            if noise:
                w += noise * (0.6 * math.sin(2 * t + ph[0] + 9 * k / n) + 0.4 * math.sin(3 * t + ph[1] + 17 * k / n))
            ring.append(pts[k] + w * (rx[k] * math.cos(t) * fa + ry[k] * math.sin(t) * fb))
        rings.append(ring)
    return loft(m, rings, slot, col, caps, slot_of=slot_of)


def arc_len(pts):
    pts = np.asarray(pts, float)
    return np.concatenate([[0.0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])


def blade(m, spine, edge, thick, bevel=0.55, slot="hierro", rng=None, pits=0.0, tip=True, col_edge=1.0, nicks=0):
    """Iron blade between a spine line and an edge line (same count): section edge / bevel / spine, the bevel at
    `bevel` of the width from the spine, `thick` (per station) at the spine, 0.4 mm at the edge. B = 1 on the honed
    edge; R = pits of the forging on the flats; `nicks` stations of the edge pulled 0.7-1.2 mm back (worn notches)."""
    spine, edge = np.asarray(spine, float), np.asarray(edge, float).copy()
    n = len(spine)
    if nicks and rng is not None and n > 6:
        for k in rng.choice(np.arange(2, n - 2), size=min(nicks, n - 4), replace=False):
            edge[k] = edge[k] + unit(spine[k] - edge[k]) * float(rng.uniform(0.0007, 0.0012))
    thick = np.asarray(thick, float) if hasattr(thick, "__len__") else np.full(n, thick)
    rings, cols = [], []
    for k in range(n):
        s, e = spine[k], edge[k]
        nxt = spine[min(k + 1, n - 1)] - spine[max(k - 1, 0)]
        side = unit(np.cross(unit(nxt), e - s)) if np.linalg.norm(e - s) > 1e-6 else np.array([0, 1.0, 0])
        t = thick[k]
        bv = s + (e - s) * bevel
        jt = 1.0 + (0.08 * rng.normal() if rng is not None else 0.0)
        ring = [e + side * 0.0002, bv + side * t * 0.42 * jt, s + side * t / 2, s - side * t / 2, bv - side * t * 0.42 * jt,
                e - side * 0.0002]
        rings.append(ring)
        pit = float(np.clip(pits * (rng.random() if rng is not None else 0.0), 0, 1))
        cols.append([(0.0, 0.0, col_edge), (pit, 0.0, 0.45), (pit * 0.5, 0.0, 0.4), (pit * 0.5, 0.0, 0.4),
                     (pit, 0.0, 0.45), (0.0, 0.0, col_edge)])
    if tip:   # close the far end in a point (the last ring collapses towards the middle of the edge)
        c = 0.5 * (spine[-1] + edge[-1])
        rings[-1] = [c + (p - c) * 0.08 for p in rings[-1]]
    return loft(m, rings, slot, lambda k, s: cols[k][s])


def rr_section(c, ax, hx, ay, hy, n=12, round_=0.35):
    """Rounded rectangle (superellipse) section: half sizes hx along ax, hy along ay."""
    c, ax, ay = (np.asarray(x, float) for x in (c, ax, ay))
    e = 2.0 / (1.0 - 0.75 * round_) if round_ < 1 else 2.0
    out = []
    for s in range(n):
        t = 2 * math.pi * s / n
        ct, st = math.cos(t), math.sin(t)
        x = math.copysign(abs(ct) ** (2 / (e + 2)), ct)
        y = math.copysign(abs(st) ** (2 / (e + 2)), st)
        out.append(c + ax * hx * x + ay * hy * y)
    return out


def wood_col(grip_zones, length, dark_end=None):
    """Channels of a handle: B = polish where the hands go (zones in metres along it), R = dark at an end."""
    def f(k, s, z):
        b = 0.45
        for z0, z1 in grip_zones:
            if z0 <= z <= z1:
                b = 0.95
        r = 0.0
        if dark_end is not None:
            r = float(np.clip(1 - abs(z - dark_end) / 0.05, 0, 1)) * 0.5
        return (r, 0.0, b + 0.05 * math.sin(7 * s + 3 * k))
    return f


# ---------------------------------------------------------------------------------------------- pieces
# Each builder returns (mesh, sockets); a socket is (name, position, x axis, z axis, what it is).
def sickle(lod, rng):
    """Iron sickle with a tubular socket, like the one from Torroso (end of the 7th c. BC; De la Peña Santos 1992:
    381; Iria, 25-12): the base of the blade rolled into an open tube of 5.6 cm that takes the wooden handle (10.6 cm of
    it showing below, oval 3.0 x 2.6 cm), one nail through it; then the blade rising and bending to +X in an open crescent, the edge inside (facing +X and down): 34 x 29 cm,
    blade about 40 cm along the back, 3.2 cm wide at the base and 1.3 near the point. The blade plane is XZ."""
    m = cj.Mesh()
    hz = [-0.088, -0.03, 0.0, 0.02, 0.05]
    rx = [0.0155, 0.0150, 0.0148, 0.0142, 0.0125]
    ry = [r * 0.86 for r in rx]
    zs = np.linspace(-0.088, 0.05, ns(10, lod, 3))
    rod(m, [(0, 0, z) for z in zs], list(np.interp(zs, hz, rx)), list(np.interp(zs, hz, ry)), ns(16, lod, 6),
        col=lambda k, s: wood_col([(-0.08, 0.02)], 0.12)(k, s, zs[k]), rng=rng, noise=0.04, twist_ref=(1, 0, 0))
    # the socket: a sheet of iron 2.5 mm thick rolled round the handle, open along -X (the seam of the rolling)
    gap = 0.55
    na = ns(18, lod, 6)
    sz = np.linspace(0.018, 0.076, ns(6, lod, 3))
    rings = []
    for z in sz:
        u = (z - sz[0]) / (sz[-1] - sz[0])
        ro = 0.0172 - 0.0040 * u
        g = gap * (1 - 0.8 * u)                             # the seam closes towards the blade
        arc = [math.pi + g / 2 + (2 * math.pi - g) * j / (na - 1) for j in range(na)]
        ring = [(ro * math.cos(t) * 1.0, ro * math.sin(t) * 0.88, z) for t in arc]
        ring += [((ro - 0.0025) * math.cos(t), (ro - 0.0025) * math.sin(t) * 0.88, z) for t in arc[::-1]]
        rings.append(ring)
    loft(m, rings, "hierro", lambda k, s: (0.35 if s in (0, na - 1, na, 2 * na - 1) else 0.2, 0.0, 0.45))
    n = ns(36, lod, 8)
    t = np.linspace(0, 1, n)
    th = 0.15 + 2.30 * t ** 1.15          # angle of the back from the vertical, rising then bending over
    R = 0.155 - 0.025 * t
    base = np.array([0.0, 0.0, 0.074])
    back = []
    p = base.copy()
    step = 0.40 / (n - 1)
    for k in range(n):
        back.append(p.copy())
        a = th[k] - 0.12 * math.sin(math.pi * t[k])
        p = p + step * np.array([math.sin(a), 0.0, math.cos(a)]) * (R[k] / 0.14)
    back = np.asarray(back)
    back[:, 0] -= 0.004 * np.sin(np.pi * t)
    edge = []
    for k in range(n):
        d = unit(back[min(k + 1, n - 1)] - back[max(k - 1, 0)])
        inward = np.array([d[2], 0.0, -d[0]])           # right of the travel in XZ: the inside of the crescent
        w = 0.0125 + 0.020 * (1 - t[k]) ** 0.8
        if k < 3:
            w *= 0.55 + 0.15 * k                          # the base narrows into the socket
        edge.append(back[k] + inward * w)
    thick = 0.0032 - 0.0016 * t
    blade(m, back, edge, thick, bevel=0.5, rng=rng, pits=0.6, nicks=3 if lod == 0 else 0)
    if lod < 2:   # the one nail through socket and handle
        cj.tube(m, [(0, -0.0165, 0.046), (0, 0.0165, 0.046)], 0.0019, 6, "hierro", col=(0.5, 0.0, 0.6))
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "puño de la mano derecha (el filo hacia +X)")]
    return m, socks


def axe(lod, rng):
    """Iron axe with a shaft hole (reconstruction of the type) on an oak or ash haft of 66 cm, oval 3.6 x 2.7 cm,
    with a swell at the end so it does not slip; head 15 cm from the back (cotillo) to the edge, edge 8.5 cm, to +X. Pivot at
    the main grip, 8 cm above the end of the haft; second grip 30 cm higher."""
    m = cj.Mesh()
    g0 = -0.08
    zs = np.linspace(g0, g0 + 0.665, ns(22, lod, 5))
    hz = [g0, g0 + 0.02, g0 + 0.05, g0 + 0.30, g0 + 0.55, g0 + 0.665]
    hr = [0.0205, 0.0215, 0.0175, 0.0168, 0.0175, 0.016]
    rx = np.interp(zs, hz, hr)
    pts = [(0.006 * math.sin(math.pi * (z - g0) / 0.665) - 0.004 * ((z - g0) / 0.665), 0.0, z) for z in zs]
    rod(m, pts, list(rx), list(rx * 0.76), ns(16, lod, 6), rng=rng, noise=0.03, twist_ref=(1, 0, 0),
        col=lambda k, s: wood_col([(g0 + 0.01, g0 + 0.15), (g0 + 0.25, g0 + 0.42)], 0.665)(k, s, zs[k]))
    hzc = g0 + 0.60
    ne = ns(12, lod, 6)
    sec = []
    for x, hx, hy in ((-0.032, 0.026, 0.020), (-0.026, 0.031, 0.022), (0.0, 0.032, 0.023), (0.024, 0.028, 0.021),
                      (0.04, 0.024, 0.012), (0.07, 0.030, 0.0065), (0.10, 0.037, 0.0035), (0.118, 0.042, 0.0018)):
        if lod == 2 and x in (-0.026, 0.024, 0.04):
            continue
        sec.append(rr_section((x, 0, hzc - 0.12 * max(0.0, x) ** 1.2), (0, 0, 1), hx, (0, 1, 0), hy, ne, round_=0.55))
    nrow = len(sec)
    loft(m, sec, "hierro", lambda k, s: (0.25 if k < nrow - 2 else 0.0, 0.0, 1.0 if k == nrow - 1 else 0.5),
         caps=(True, True))
    # the edge itself: a thin flared lip so the silhouette reads curved, not square
    if lod < 2:
        lip = []
        for k in range(ns(9, lod, 5)):
            a = -1 + 2 * k / (ns(9, lod, 5) - 1)
            z = hzc - 0.12 * 0.118 ** 1.2 + a * 0.042
            x = 0.118 + 0.006 * (1 - a * a)
            lip.append((x, z))
        sp = [(0.112, 0, z) for _x, z in lip]
        ed = [(x + 0.004, 0, z) for x, z in lip]
        blade(m, sp, ed, 0.0030, bevel=0.3, rng=rng, tip=False, nicks=2 if lod == 0 else 0)
    if lod == 0:   # wedge of the haft showing over the eye
        cj.tube(m, [(-0.002, 0, hzc + 0.033), (-0.002, 0, hzc + 0.046)], [0.0135, 0.012], 10, "madera_mango",
                col=(0.4, 0.0, 0.4))
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "puño de atrás (mano derecha), junto al ensanche"),
             ("Agarre_I", (0.006, 0, 0.30), (0, 0, 1), (0, -1, 0), "mano de delante, que se desliza hacia la cabeza")]
    return m, socks


def hoe(lod, rng):
    """Wooden hoe cut from a forked oak branch (reconstruction: no iron hoes or spades in the bible): handle 112 cm,
    3.4 cm thick, bark off and polished by the hands; the blade is the other branch of the fork, flattened, 26 cm long,
    9 cm wide and 2.2 cm thick at its root, 0.9 at the worn end, at 68 degrees to the handle, mud on it (G)."""
    m = cj.Mesh()
    L = 1.12
    zs = np.linspace(-0.30, L - 0.30, ns(26, lod, 6))
    bend = lambda z: (0.012 * math.sin(math.pi * (z + 0.30) / L) + 0.010 * max(0.0, z - 0.62) / 0.2, 0.0, z)  # noqa: E731
    pts = [bend(z) for z in zs]
    r = np.interp(zs, [-0.30, 0.0, 0.6, L - 0.34, L - 0.30], [0.0165, 0.017, 0.0175, 0.021, 0.024])
    rod(m, pts, list(r), list(r * 0.92), ns(16, lod, 6), rng=rng, noise=0.05, twist_ref=(1, 0, 0),
        col=lambda k, s: wood_col([(-0.27, -0.12), (0.12, 0.30)], L)(k, s, zs[k]))
    top = np.array(bend(L - 0.30))
    ang = math.radians(68)
    d = np.array([math.sin(ang), 0.0, -math.cos(ang)])     # down and forward, to +X
    nb = ns(9, lod, 4)
    sec = []
    for k in range(nb):
        t = k / (nb - 1)
        c = top + d * (0.01 + 0.26 * t) + np.array([0, 0, -0.012 * math.sin(math.pi * t)])
        w = 0.026 + 0.019 * min(1.0, t * 3) - 0.006 * t * t
        th = 0.011 - 0.0065 * t
        side = np.cross(d, (0, 1, 0))
        sec.append(rr_section(c, (0, 1, 0), w, unit(side), th, ns(14, lod, 6), round_=0.7))
    loft(m, sec, "madera", lambda k, s: (0.0, float(np.clip((k / (nb - 1)) * 1.3 - 0.2, 0, 1)), 0.5))
    if lod < 2:   # the knot of the fork
        cj.blob(m, top + (0.006, 0, 0.004), (0.026, 0.023, 0.028), "madera", rng, sub=1 if lod else 2, rough=0.12,
                col=(0.2, 0.0, 0.5), flat_bottom=False)
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "mano de atrás, cerca del extremo del mango"),
             ("Agarre_I", (bend(0.42)[0], 0, 0.42), (0, 0, 1), (0, -1, 0), "mano de delante")]
    return m, socks


JAR = [(0.0, 0.0), (0.050, 0.0), (0.058, 0.004), (0.090, 0.040), (0.122, 0.105), (0.132, 0.150), (0.126, 0.195),
       (0.108, 0.232), (0.082, 0.262), (0.066, 0.282), (0.064, 0.296), (0.070, 0.312), (0.078, 0.322), (0.080, 0.326)]
JAR_BAND = (0.198, 0.228)   # the incised band on the shoulder (zigzag between two lines)


def jar_incision(z, a):
    """Depth (0-1) of the incisions at height z and angle a: two lines and a zigzag of 16 teeth between them."""
    z0, z1 = JAR_BAND
    w = 0.0018
    d = 0.0
    for zl in (z0, z1):
        d = max(d, 1 - abs(z - zl) / w)
    if z0 < z < z1:
        f = (a * 16 / (2 * math.pi)) % 1.0
        zz = z0 + (z1 - z0) * (1 - abs(2 * f - 1))
        d = max(d, 1 - abs(z - zz) / (w * 1.3))
    return max(0.0, d)


def jar(lod, rng):
    """Water jar, hand-made, dark, with a satin and uneven burnish (matt patches and fire clouds; Iria, 25-12), a
    little lopsided (the mouth oval and leaning, the belly not round), the band sunk: 33 cm high, 26.4 cm at the belly, mouth 16 cm with the rim turned
    out, about 9-10 L; one band of incised lines on the shoulder (two lines and a zigzag; incision is the decoration
    that fits the year 1, the stamped one is from the 2nd c. BC). No handles: carried on the head on a pad, at the
    hip or in both arms (bible 2.3, Galician analogy)."""
    m = cj.Mesh()
    t = 0.0075
    if lod == 0:
        prof = []
        zs = sorted(set([z for _r, z in JAR] + list(np.arange(JAR_BAND[0] - 0.005, JAR_BAND[1] + 0.0055, 0.0015))))
        rs = [r for r, _z in JAR[1:]]
        zz = [z for _r, z in JAR[1:]]
        prof = [(0.0, 0.0)] + [(float(np.interp(z, zz, rs)), float(z)) for z in zs if z > 0]
    else:   # the edges of the sunk band are kept, so it reads sunk and not as a cord at LOD1-2
        zs = sorted(set([z for _r, z in JAR] + [JAR_BAND[0] - 0.004, JAR_BAND[0], JAR_BAND[1], JAR_BAND[1] + 0.004]))
        rs = [r for r, _z in JAR[1:]]
        zz = [z for _r, z in JAR[1:]]
        prof = [(0.0, 0.0)] + [(float(np.interp(z, zz, rs)), float(z)) for z in zs if z > 0]
    seg = (96, 32, 16)[lod]
    H = JAR[-1][1]

    def band(z):
        z0, z1 = JAR_BAND
        return float(np.clip(min(z - (z0 - 0.004), (z1 + 0.004) - z) / 0.003, 0, 1))

    def bumps(z, a):
        h = z / H
        k = 1.0 + 0.004 * math.sin(5 * a + 30 * z)
        k += 0.020 * h ** 1.5 * math.sin(a + 0.6)              # the neck leans to one side
        k += 0.014 * h ** 2 * math.sin(2 * a + 1.9)             # the mouth a little oval
        k += 0.010 * math.sin(math.pi * min(h, 1.0)) * math.sin(3 * a + 2.5)   # the belly not quite round
        k -= 0.0009 / 0.13 * band(z)                             # the band sunk into the shoulder
        if lod == 0:
            k -= 0.0011 / 0.13 * jar_incision(z, a)
        return k

    def col(r, z, a):
        inc = jar_incision(z, a) if lod == 0 else (0.6 if JAR_BAND[0] - 0.002 < z < JAR_BAND[1] + 0.002 else 0.0)
        # B: uneven burnish, streaks of the pebble inside broad matt patches (satin, never glazed)
        patch = 0.5 + 0.5 * math.sin(2 * a + 13 * z + 0.4) * math.sin(3 * a - 7 * z + 1.1)
        burnish = 0.30 + 0.45 * patch + 0.12 * math.sin(11 * a + 40 * z)
        smoke = float(np.clip(0.4 - z * 3, 0, 0.4)) * (0.5 + 0.5 * math.sin(a + 1.3))   # fire clouds of the firing
        return (min(1.0, 0.7 * inc + smoke), 0.0, burnish * (1 - 0.6 * inc))

    f0 = len(m.f)
    oj.lathe(m, oj.with_wall(prof, t), seg, "ceramica", rng, jitter=0.012, col=col, bumps=bumps)
    orient_closed(m, f0)
    socks = [("Agarre_D", (0.0, -0.135, 0.15), (0, 0, 1), (0, -1, 0), "palma en la panza, lado derecho"),
             ("Agarre_I", (0.0, 0.135, 0.15), (0, 0, 1), (0, 1, 0), "palma en la panza, lado izquierdo"),
             ("Cabeza", (0, 0, 0), (1, 0, 0), (0, 0, -1), "el fondo, donde apoya en la rodilla de paño sobre la cabeza")]
    return m, socks


def hand_basket(lod, rng):
    """Round hand basket of willow and hazel rods, 32 cm across the mouth and 17 cm deep, with a bow handle of two
    twisted hazel rods rising 21 cm over the rim (for eggs of wild birds, acorns, wool, a meal for the field)."""
    m = cj.Mesh()
    outer = [(0, 0), (0.12, 0), (0.135, 0.015), (0.150, 0.08), (0.160, 0.17)]
    h, R = outer[-1][1], outer[-1][0]
    chan = lambda r, z, a: (float(np.clip(0.04 - z, 0, 0.04)) * 10, float(np.clip(0.03 - z, 0, 0.03)) * 12, 0.5)  # noqa: E731
    f0 = len(m.f)
    if lod < 2:
        seg = (oj.STAKES * 3, oj.STAKES * 2)[lod]
        ext = [(0, 0), (0.12, 0)] + oj.dense_profile(outer, 0.015, (3, 2)[lod])
        oj.lathe(m, ext, seg, "cesteria", rng, jitter=0.006, bumps=oj.weave(0.15), col=chan)
        inner = [(max(0.0, r - 0.010), max(z, 0.010)) for r, z in reversed(outer[1:])]
        inner[-1] = (inner[-1][0], 0.010)
        oj.lathe(m, inner + [(0.0, 0.010)], ns(32, lod, 8), "cesteria", rng, jitter=0.006, col=chan)
    else:
        seg = 12
        oj.lathe(m, oj.with_wall(outer, 0.010), seg, "cesteria", rng, jitter=0.01, col=chan)
    orient_closed(m, f0)
    rim = [(R * math.cos(a), R * math.sin(a), h) for a in np.linspace(0, 2 * math.pi, seg + 1)]
    cj.tube(m, rim, 0.010, ns(8, lod, 4), "cesteria", caps=False)
    nh = ns(28, lod, 8)
    for twist in ((0.0, 1.0) if lod < 2 else (0.0,)):
        pts = []
        for k in range(nh + 1):
            u = k / nh
            a = math.pi * u
            c = np.array([0.0, -R * math.cos(a) * 0.97, h - 0.01 + 0.215 * math.sin(a)])
            tw = 2 * math.pi * 4 * u + math.pi * twist
            off = 0.0055 * np.array([math.cos(tw), 0.0, 0.0]) + 0.0055 * math.sin(tw) * unit(
                np.array([0.0, math.sin(a), math.cos(a) * 0.97]))
            pts.append(c + off)
        cj.tube(m, pts, 0.0058, ns(8, lod, 4), "cesteria", col=(0.0, 0.0, 0.8))
    top = (0.0, 0.0, h - 0.01 + 0.215)
    socks = [("Agarre_D", top, (0, 1, 0), (0, 0, -1), "el asa, en el puño (los dedos por debajo)")]
    return m, socks


WHORL = [(0.0, 0.0), (0.0035, 0.0), (0.012, 0.002), (0.018, 0.009), (0.012, 0.016), (0.0035, 0.018), (0.0, 0.018)]


def spindle(lod, rng, free_thread=True):
    """Drop spindle: wooden shaft of 28 cm, 9 mm at the thickest, tapering to both ends, with a notch at the top for
    the half hitch; a biconical whorl of fired clay, 3.6 cm across and 1.8 high, near the bottom; a cop of wool yarn
    wound above it and the thread going up from the notch."""
    m = cj.Mesh()
    zs = np.linspace(0.0, 0.28, ns(24, lod, 6))
    r = np.interp(zs, [0.0, 0.01, 0.05, 0.11, 0.24, 0.27, 0.28], [0.0018, 0.0030, 0.0045, 0.0042, 0.0026, 0.0017, 0.0012])
    rod(m, [(0, 0, z) for z in zs], list(r), sides=ns(12, lod, 5), rng=rng, noise=0.02,
        col=lambda k, s: (0.0, 0.0, 0.85 if zs[k] > 0.21 else 0.5))
    wz = 0.028
    f0 = len(m.f)
    oj.lathe(m, [(rr, z + wz) for rr, z in WHORL], ns(24, lod, 8), "barro_cocido", rng, jitter=0.01,
             col=lambda rr, z, a: (0.25 + 0.2 * math.sin(3 * a), 0.0, 0.5))
    orient_closed(m, f0)
    if lod < 2:   # the cop of yarn: a spindle-shaped body of thread with the windings in the mesh
        cz = np.linspace(wz + 0.019, 0.165, ns(40, lod, 10))
        prof = [(0.0, cz[0])] + [(0.0045 + 0.0125 * math.sin(math.pi * ((z - cz[0]) / (cz[-1] - cz[0])) ** 0.7), z)
                                for z in cz] + [(0.0, cz[-1])]
        prof[1] = (0.0055, cz[0])
        f0 = len(m.f)
        oj.lathe(m, prof, ns(32, lod, 8), "lana_tejida", rng, jitter=0.02,
                 bumps=(lambda z, a: 1.0 + 0.05 * math.sin(a * 2 + z * 2 * math.pi / 0.0028)) if lod == 0 else None,
                 col=lambda rr, z, a: (0.0, 0.0, 0.5 + 0.2 * math.sin(a * 3 + z * 300)))
        orient_closed(m, f0)
        # the thread: from the cop up the shaft in a loose spiral, a half hitch at the notch, then 9 cm up
        th = []
        for k in range(ns(30, lod, 8) + 1):
            u = k / ns(30, lod, 8)
            z = 0.165 + (0.268 - 0.165) * u
            rr = float(np.interp(z, zs, r)) + 0.0008
            a = 2 * math.pi * 2.2 * u
            th.append((rr * math.cos(a), rr * math.sin(a), z))
        th += [(0.0012, 0.0, 0.276), (0.0, 0.0, 0.285)] + ([(0.004, 0.002, 0.33), (0.010, 0.004, 0.37)] if free_thread else [])
        cj.tube(m, th, 0.0007, 4, "lana_tejida", col=(0.0, 0.0, 0.6))
    socks = [("Dedos_D", (0, 0, 0.255), (0, 0, 1), (0, 1, 0), "pinza del pulgar y el índice en lo alto, para hacerlo girar"),
             ("Agarre_D", (0, 0, 0.12), (0, 0, 1), (0, 1, 0), "en la mano, sobre el ovillo, para enrollar el hilo")]
    return m, socks


def spear(lod, rng):
    """Spear (lanza o jabalina): ash shaft of 2.0 m, 2.6 cm thick, tapering a little to both ends; iron head of
    23 cm, socketed (7 cm socket with a nail), leaf blade 3.6 cm wide with a midrib; conical iron butt of 6 cm.
    Along +Z from the butt (z = -0.70: the pivot is the grip at the balance point, 70 cm from the butt)."""
    m = cj.Mesh()
    z0, z1 = -0.70, 1.24
    zs = np.linspace(z0 + 0.05, z1 + 0.03, ns(30, lod, 6))
    r = np.interp(zs, [z0, z0 + 0.5, z1 - 0.5, z1], [0.0115, 0.0132, 0.0128, 0.0112])
    rod(m, [(0.0015 * math.sin(3.1 * z), 0, z) for z in zs], list(r), sides=ns(14, lod, 5), rng=rng, noise=0.02,
        col=lambda k, s: wood_col([(-0.12, 0.12), (0.25, 0.45)], 2.0)(k, s, zs[k]))
    spear_head(m, lod, rng, z1)
    # butt
    bz = np.linspace(z0, z0 + 0.06, ns(5, lod, 3))
    rod(m, [(0, 0, z) for z in bz], list(np.interp(bz, [z0, z0 + 0.06], [0.002, 0.0122])), sides=ns(12, lod, 5),
        slot="hierro", col=lambda k, s: (0.4, 0.3, 0.5))
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "mano derecha en el punto de equilibrio (lanzar o clavar)"),
             ("Agarre_I", (0, 0, 0.38), (0, 0, 1), (0, -1, 0), "mano de delante, con la lanza a dos manos")]
    return m, socks


def spear_head(m, lod, rng, z1):
    """The iron head of the spear and the javelin (the same one, Iria 25-12): socket of 7.5 cm over the end of the
    shaft at z1 with its nail, leaf blade of 17 cm with a midrib and the point; 24 cm from z1 to the tip."""
    # socket: a tapering tube over the end of the shaft, with the nail
    sz = np.linspace(z1, z1 + 0.075, ns(6, lod, 3))
    rod(m, [(0, 0, z) for z in sz], list(np.interp(sz, [z1, z1 + 0.075], [0.0132, 0.0072])), sides=ns(14, lod, 5),
        slot="hierro", col=lambda k, s: (0.35, 0.0, 0.5))
    if lod < 2:
        cj.tube(m, [(0, -0.0145, z1 + 0.02), (0, 0.0145, z1 + 0.02)], 0.0018, 6, "hierro", col=(0.5, 0.0, 0.6))
    # leaf blade in the XZ plane, two halves round a midrib
    nb = ns(22, lod, 6)
    t = np.linspace(0, 1, nb)
    zb = z1 + 0.06 + 0.17 * t
    half = 0.018 * np.sin(np.pi * np.clip(t * 1.05, 0, 1) ** 0.75) * (1 - 0.15 * t) + 0.002
    rib = 0.0055 * (1 - t) + 0.0012
    for s in (1, -1):
        spine = [(0, 0, z) for z in zb]
        edge = [(s * hw, 0, z) for hw, z in zip(half, zb)]
        blade(m, spine, edge, rib, bevel=0.45, rng=rng, pits=0.4, tip=False)
    cj.tube(m, [(0, 0, zb[-1]), (0, 0, zb[-1] + 0.012)], [0.0012, 0.0002], 4, "hierro", col=(0.0, 0.0, 1.0))


def caetra(lod, rng):
    """Caetra: round shield of 58 cm, wood covered with leather, the face (+X) slightly domed (2.5 cm), a raised
    leather-covered boss of 15 cm in the middle and a rolled leather rim; behind, the hollow of the boss crossed by
    the carrying strap, which is where the fist holds it. Pivot at the fist."""
    m = cj.Mesh()
    R, dome, th = 0.29, 0.025, 0.012
    na = ns(64, lod, 12)
    nr = ns(10, lod, 3)
    rb = 0.075

    def face_x(r):
        return dome * (1 - (r / R) ** 2)

    # front: from the edge of the boss to the rim, then the rolled rim, the back, closed on the boss ring
    rings = []
    radii = list(np.linspace(rb, R, nr + 1))
    for r in radii:
        rings.append([(face_x(r) - 0.02, r * math.cos(2 * math.pi * s / na), r * math.sin(2 * math.pi * s / na))
                      for s in range(na)])
    rim = []
    for k in range(ns(6, lod, 2) + 1):
        a = math.pi * k / ns(6, lod, 2)
        rr = R + 0.006 * math.sin(a)
        x = -0.02 + face_x(R) - 0.006 * (1 - math.cos(a)) - (th - 0.012) * (1 - math.cos(a)) / 2
        rim.append([(x, rr * math.cos(2 * math.pi * s / na), rr * math.sin(2 * math.pi * s / na)) for s in range(na)])
    back = []
    for r in radii[::-1]:
        back.append([(face_x(r) - 0.02 - th, r * math.cos(2 * math.pi * s / na), r * math.sin(2 * math.pi * s / na))
                     for s in range(na)])
    seq = rings + rim[1:] + back[1:]
    wear = lambda k, s: (0.15 * (0.5 + 0.5 * math.sin(5 * s * 2 * math.pi / na + k)), 0.0, 0.5)  # noqa: E731
    # build as one open strip (inner ring to inner ring), then the boss closes it
    ids = [[m.vert(p, wear(k, s)) for s, p in enumerate(rg)] for k, rg in enumerate(seq)]
    f0 = len(m.f)
    for k in range(len(seq) - 1):
        for s in range(na):
            s1 = (s + 1) % na
            q = [ids[k][s], ids[k][s1], ids[k + 1][s1], ids[k + 1][s]]
            uv = [(np.array(m.v[i])[1], np.array(m.v[i])[2]) for i in q]
            m.face(q, "cuero", uv)
    # the boss: a dome on the front, a hollow behind (wall of 1 cm), meeting the strip at radius rb
    nbz = ns(8, lod, 3)
    front = []
    for k in range(1, nbz + 1):
        a = (math.pi / 2) * k / nbz
        r = rb * math.cos(a)
        x = face_x(rb) - 0.02 + 0.045 * math.sin(a)
        front.append([(x, r * math.cos(2 * math.pi * s / na), r * math.sin(2 * math.pi * s / na)) for s in range(na)])
    fid = [ids[0]] + [[m.vert(p, (0.0, 0.0, 0.85 if k > nbz // 2 else 0.6)) for p in rg] for k, rg in enumerate(front)]
    hollow = []
    for k in range(0, nbz + 1):
        a = (math.pi / 2) * k / nbz
        r = (rb - 0.010) * math.cos(a)
        x = face_x(rb) - 0.02 - th + 0.002 + 0.040 * math.sin(a)
        hollow.append([(x, r * math.cos(2 * math.pi * s / na), r * math.sin(2 * math.pi * s / na)) for s in range(na)])
    hid = [ids[-1]] + [[m.vert(p, (0.4, 0.0, 0.4)) for p in rg] for rg in hollow]
    for chain in (fid, hid):
        for k in range(len(chain) - 1):
            for s in range(na):
                s1 = (s + 1) % na
                a, b = chain[k], chain[k + 1]
                q = [a[s], a[s1], b[s1], b[s]]
                if len(set(q)) < 4:
                    q = [a[s], a[s1], b[s]]
                uv = [(np.array(m.v[i])[1], np.array(m.v[i])[2]) for i in q]
                m.face(q, "cuero" if chain is fid else "madera", uv)
    orient_closed(m, f0)
    # No handle of its own (Strabo III 3, 6: hung with straps, no handles; Iria, 25-12): one leather strap nailed
    # at both sides of the boss crosses the hollow behind (the fist closes on that stretch) and goes on as the
    # shoulder loop, here lying slack up the back as when it hangs from a peg.
    ya = 0.092
    xb = face_x(ya) - 0.02 - th                       # the back plane at the nails
    A, B = np.array([xb - 0.002, -ya, 0.0]), np.array([xb - 0.002, ya, 0.0])
    span = [A, A + (-0.010, 0.025, 0.0), (xb - 0.014, -0.03, 0.0), (xb - 0.015, 0.0, 0.0), (xb - 0.014, 0.03, 0.0),
            B + (-0.010, -0.025, 0.0), B]
    loop = [B, B + (-0.006, 0.02, 0.03)]
    nl = ns(14, lod, 6)
    for k in range(1, nl):
        u = k / nl
        ang = math.pi * u
        y = (ya + 0.02) * math.cos(ang)
        z = 0.03 + 0.20 * math.sin(ang)
        r = math.hypot(y, z)
        loop.append((face_x(min(r, R)) - 0.02 - th - 0.006, y, z))
    loop += [A + (-0.006, -0.02, 0.03), A]
    pts = [np.asarray(p, float) for p in span] + [np.asarray(p, float) for p in loop[1:]]
    rod(m, pts, 0.0072, 0.0016, ns(8, lod, 4), slot="cuero", col=lambda k, s: (0.15, 0.0, 0.9 if k < 7 else 0.55),
        twist_ref=(0, 0, 1), caps=(True, True))
    for c in (A, B):   # the nails, two at each side, through the strap into the board
        for dz in ((-0.004, 0.004) if lod < 2 else (0.0,)):
            cj.tube(m, [c + (0.001, 0, dz), c + (-0.004, 0, dz)], [0.0032, 0.0028], 6, "hierro", col=(0.4, 0.0, 0.5))
    socks = [("Agarre_I", (xb - 0.015, 0.0, 0.0), (0, 1, 0), (0, 0, -1),
              "puño izquierdo sobre la correa de colgar, en el tramo que cruza el hueco del umbo (la correa sigue "
              "hasta el hombro)")]
    return m, socks


def knife(lod, rng):
    """Iron knife: blade of 13 cm with a straight edge rising to the point and a slightly bent back, 2.3 cm wide,
    tang in a wooden handle of 10 cm (oval 2.5 x 1.9 cm) with an iron ring at the mouth. Handle along Z, blade above,
    edge to +X."""
    m = cj.Mesh()
    zs = np.linspace(-0.055, 0.045, ns(10, lod, 3))
    r = np.interp(zs, [-0.055, -0.05, -0.03, 0.02, 0.045], [0.0100, 0.0125, 0.0126, 0.0118, 0.0110])
    rod(m, [(0, 0, z) for z in zs], list(r), list(r * 0.76), ns(14, lod, 6), rng=rng, noise=0.03, twist_ref=(1, 0, 0),
        col=lambda k, s: wood_col([(-0.05, 0.04)], 0.1)(k, s, zs[k]))
    rod(m, [(0, 0, 0.043), (0, 0, 0.049), (0, 0, 0.053)], [0.0118, 0.0122, 0.009], [0.0092, 0.0096, 0.007],
        ns(14, lod, 6), slot="hierro", col=lambda k, s: (0.35, 0.0, 0.5), twist_ref=(1, 0, 0))
    n = ns(22, lod, 6)
    t = np.linspace(0, 1, n)
    zb = 0.052 + 0.13 * t
    back = [(-0.0085 + 0.004 * math.sin(math.pi * u) * (1 - u) + 0.0075 * u ** 3, 0, z) for u, z in zip(t, zb)]
    edge = [(0.0125 - 0.0205 * u ** 2.6 - 0.002 * (1 - u) * (u < 0.1), 0, z) for u, z in zip(t, zb)]
    blade(m, back, edge, 0.0034 - 0.0014 * t, bevel=0.45, rng=rng, pits=0.5)
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "puño (el filo hacia +X)")]
    return m, socks


def staff(lod, rng):
    """Herding and walking staff of hazel, 1.55 m, 3.2 cm at the foot and 2.5 at the top, a little crooked, with the
    knots of the side shoots and bark left in patches; the top polished by the hand, the foot muddy. Pivot at the
    grip, 1.10 m up."""
    m = cj.Mesh()
    z0, z1 = -1.10, 0.45
    zs = np.linspace(z0, z1, ns(34, lod, 6))
    ph = rng.uniform(0, 6.28, 3)
    pts = [(0.012 * math.sin(2.1 * z + ph[0]) + 0.006 * math.sin(5.3 * z + ph[1]),
            0.008 * math.sin(1.7 * z + ph[2]), z) for z in zs]
    r = np.interp(zs, [z0, z0 + 0.03, z1 - 0.02, z1], [0.0150, 0.0160, 0.0125, 0.0110])
    knots = [(-0.73, 0.5), (-0.35, 2.4), (-0.02 + 0.15, 4.1), (0.30, 1.0)]
    bumps = []
    for k, z in enumerate(zs):
        b = 1.0
        for kz, _a in knots:
            b += 0.18 * math.exp(-((z - kz) / 0.018) ** 2)
        bumps.append(b)
    sides = ns(14, lod, 5)

    def bark(k, s):
        z = zs[min(k, len(zs) - 1)]
        u = math.sin(9 * z + ph[0]) + 0.6 * math.sin(23 * z + 2 * s * 2 * math.pi / sides)
        return "corteza" if (u > 0.55 and z < -0.15) else "madera_mango"

    rod(m, pts, list(r * np.array(bumps)), sides=sides, rng=rng, noise=0.04, slot_of=bark,
        col=lambda k, s: (0.0, float(np.clip((z0 + 0.25 - zs[k]) / 0.25 + 1, 0, 1)) * 0.8 if zs[k] < z0 + 0.25 else 0.0,
                          0.95 if -0.12 < zs[k] < 0.2 else 0.5))
    socks = [("Agarre_D", (pts[int(np.argmin(np.abs(zs)))][0], pts[int(np.argmin(np.abs(zs)))][1], 0.0), (0, 0, 1),
              (0, 1, 0), "mano a la altura del pecho, al andar"),
             ("Agarre_I", (pts[-3][0], pts[-3][1], 0.36), (0, 0, 1), (0, -1, 0), "la otra mano, en lo alto, al apoyarse")]
    return m, socks


def javelin(lod, rng):
    """Javelin (Iria, 25-12): the same iron head as the spear on a lighter ash shaft of 2.2 cm, 1.60 m from the butt
    to the tip; no iron butt (the end of the shaft rounded and blackened: iron was scarce). Along +Z; the pivot is the
    grip at the balance point, 93 cm from the butt (the head weighs about a third of the whole)."""
    m = cj.Mesh()
    z0 = -0.93
    z1 = z0 + 1.60 - 0.242
    zs = np.linspace(z0 + 0.012, z1 + 0.03, ns(26, lod, 6))
    r = np.interp(zs, [z0, z0 + 0.03, z0 + 0.4, z1 - 0.3, z1], [0.0080, 0.0098, 0.0112, 0.0110, 0.0104])
    rod(m, [(0.0012 * math.sin(3.7 * z + 0.5), 0, z) for z in zs], list(r), sides=ns(12, lod, 5), rng=rng, noise=0.02,
        col=lambda k, s: wood_col([(-0.10, 0.10)], 1.6, dark_end=z0 + 0.01)(k, s, zs[k]))
    cj.tube(m, [(0, 0, z0), (0, 0, z0 + 0.006), (0, 0, z0 + 0.0125)], [0.0035, 0.0068, 0.0085], ns(12, lod, 5),
            "madera_mango", col=(0.5, 0.4, 0.4))
    spear_head(m, lod, rng, z1)
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "mano derecha en el punto de equilibrio, para lanzarla"),
             ("Agarre_I", (0, 0, -0.30), (0, 0, 1), (0, -1, 0), "mano izquierda que lleva las otras jabalinas, de pie")]
    return m, socks


DAGGER_BLADE = (0.028, 0.173)     # z of the blade's root (hidden in the guard) and its length to the start of the point


def dagger_half(t):
    """Half width of the dagger's blade at blade parameter t (0 root, 1 point): 2.9 cm at the guard, as San Cibrao."""
    return 0.0141 * (1 - t) ** 0.8 * (1 + 0.04 * math.sin(math.pi * t)) + 0.0006


def dagger(lod, rng):
    """Antenna dagger (puñal de antenas) of the Northwest, after the San Cibrao de Las piece (Museo de Ourense, Pieza
    del mes 6/2017, read from the director's PC 26-12; Iria): hilt of cast bronze in one piece, 7.7 x 3.6 x 2.5 cm
    (guard dropping towards the blade in a kink, grip with a ring in the middle, pommel bar with the two antennae
    ending in knobs) and an iron blade of 17.5 x 2.9 cm, 0.6 cm thick at the midrib (Taramundi, 243 x 30 x 6 mm).
    About 25 cm in all. Grip along Z, blade above, edges to +-X."""
    m = cj.Mesh()
    # grip: cast bronze, oval 2.0 x 1.6 cm, a little waisted; B worn bright where the hand holds it
    zs = np.linspace(-0.027, 0.024, ns(10, lod, 3))
    r = np.interp(zs, [-0.027, -0.015, 0.0, 0.015, 0.024], [0.0098, 0.0102, 0.0094, 0.0102, 0.0100])
    rod(m, [(0, 0, z) for z in zs], list(r), list(r * 0.80), ns(14, lod, 6), slot="bronce", twist_ref=(1, 0, 0),
        col=lambda k, s: (0.30 if k in (0, len(zs) - 1) else 0.15, 0.0, 0.85 if 0 < k < len(zs) - 1 else 0.5))
    # the ring in the middle of the grip: the thickest of the hilt (2.5 cm)
    rod(m, [(0, 0, -0.0035), (0, 0, 0.0), (0, 0, 0.0035)], [0.0105, 0.0116, 0.0105], [0.0112, 0.0125, 0.0112],
        ns(14, lod, 6), slot="bronce", col=lambda k, s: (0.45, 0.0, 0.6), twist_ref=(1, 0, 0))
    # guard: a flat bar whose arms drop towards the blade in a kink (3.6 cm, over the 2.9 cm of the blade)
    gs = ns(10, lod, 5)
    guard = [(-0.0158, 0, 0.0300), (-0.0145, 0, 0.0262), (-0.0100, 0, 0.0240), (0.0, 0, 0.0228), (0.0100, 0, 0.0240),
             (0.0145, 0, 0.0262), (0.0158, 0, 0.0300)]
    rod(m, guard, [0.0020, 0.0026, 0.0030, 0.0034, 0.0030, 0.0026, 0.0020], [0.0026, 0.0034, 0.0042, 0.0050,
        0.0042, 0.0034, 0.0026], gs, slot="bronce", col=lambda k, s: (0.5, 0.0, 0.5))
    # pommel bar and antennae, ending in knobs
    ant = [(-0.0128, 0, -0.0385), (-0.0122, 0, -0.0352), (-0.0090, 0, -0.0315), (-0.0040, 0, -0.0294), (0.0, 0, -0.0290),
           (0.0040, 0, -0.0294), (0.0090, 0, -0.0315), (0.0122, 0, -0.0352), (0.0128, 0, -0.0385)]
    rod(m, ant, [0.0021, 0.0024, 0.0027, 0.0033, 0.0036, 0.0033, 0.0027, 0.0024, 0.0021], None, gs, slot="bronce",
        col=lambda k, s: (0.55, 0.0, 0.55 + 0.3 * (k in (3, 4, 5))))
    for sx in (-1, 1):
        c = np.array([sx * 0.0132, 0.0, -0.0418])
        d = unit([sx * 0.15, 0, -1.0])
        kz = [-0.0038, -0.0028, 0.0, 0.0028, 0.0042]
        cj.tube(m, [c + d * z for z in kz], [0.0013, 0.0030, 0.0042, 0.0030, 0.0005], ns(10, lod, 5), "bronce",
                col=(0.3, 0.0, 0.85))
    # blade: two halves round a midrib, tapering evenly to the point
    nb = ns(22, lod, 6)
    t = np.linspace(0, 1, nb)
    z0, length = DAGGER_BLADE
    zb = z0 + length * t
    half = np.array([dagger_half(u) for u in t])
    rib = 0.0044 * (1 - t) + 0.0014
    for s in (1, -1):
        blade(m, [(0, 0, z) for z in zb], [(s * hw, 0, z) for hw, z in zip(half, zb)], rib, bevel=0.40, rng=rng,
              pits=0.5, tip=False, nicks=1 if lod == 0 else 0)
    cj.tube(m, [(0, 0, zb[-1]), (0, 0, zb[-1] + 0.006)], [0.0010, 0.0002], 4, "hierro", col=(0.0, 0.0, 1.0))
    socks = [("Agarre_D", (0, 0, 0), (0, 0, 1), (0, 1, 0), "puño (la hoja hacia +Z; los filos a los lados, ±X)")]
    return m, socks


def sheath_outline(depth, half_x, centre_x, mouth_flare=0.0, flare_d=0.03):
    """(centre x, half width) of a sheath at depth d below the mouth, from the blade outline (+ margin)."""
    def f(d):
        hx, cx = half_x(d), centre_x(d)
        if mouth_flare:
            hx += mouth_flare * max(0.0, 1 - d / flare_d) ** 2
        return cx, hx
    return f


def sheath(m, lod, rng, length, outline, hy_of, slot="cuero", tip_r=0.004):
    """Leather sheath hanging point-down from the mouth at z = 0 to -length: rounded-rectangle sections from
    outline(d) -> (centre x, half width) and hy_of(d) (half thickness); the point closed and rounded. B: wear on the
    edges and at the mouth; R: dark seam and grime."""
    n = ns(16, lod, 6)
    ks = ns(18, lod, 5)
    ds = list(np.linspace(0.0, length - tip_r, ks))
    rings, cols = [], []
    for k, d in enumerate(ds):
        cx, hx = outline(d)
        hy = hy_of(d)
        rings.append(rr_section((cx, 0, -d), (1, 0, 0), hx, (0, 1, 0), hy, n=n, round_=0.55))
        cols.append((0.15 + 0.2 * (d > length * 0.8), 0.05 * (d > length * 0.7), 0.75 if k == 0 else 0.45))
    # the rounded point
    cx, hx = outline(ds[-1])
    for f in (0.65, 0.25):
        rings.append(rr_section((cx, 0, -ds[-1] - tip_r * (1 - f * f) ** 0.5), (1, 0, 0), hx * f, (0, 1, 0),
                                hy_of(ds[-1]) * f, n=n, round_=0.55))
        cols.append((0.35, 0.08, 0.6))
    loft(m, rings, slot, lambda k, s: (cols[k][0] + 0.05 * math.sin(3 * s + k), cols[k][1], cols[k][2]))


def belt_loop(m, lod, cx, hy, z0, z1, width=0.020, gap=0.008):
    """A leather loop on the back (-Y) of a sheath for the belt: from the back face at z0 out and up to z1."""
    y0 = -hy
    pts = [(cx, y0 + 0.001, z0), (cx, y0 - 0.003, z0 + 0.004), (cx, y0 - gap - 0.002, z0 + 0.012),
           (cx, y0 - gap - 0.003, (z0 + z1) / 2), (cx, y0 - gap - 0.002, z1 - 0.010), (cx, y0 - 0.004, z1 - 0.002),
           (cx, y0 + 0.001, z1)]
    rod(m, pts, width / 2, 0.0017, ns(10, lod, 6), slot="cuero", twist_ref=(1, 0, 0),
        col=lambda k, s: (0.2, 0.0, 0.7 if k in (2, 3, 4) else 0.5))


def knife_sheath(lod, rng):
    """The knife's sheath at the belt (Iria's idea, 25-12): leather folded round the blade, sewn along the edge side
    with a rolled seam, the mouth swallowing the iron ring; a loop at the back for the belt. Hangs point-down from the
    mouth (z = 0). The knife (SM_Herr_Cuchillo) goes in at the socket «Cuchillo» with its own pivot (its X and Z are
    those of the socket): edge to +X, point down."""
    m = cj.Mesh()
    L = 0.152
    piv = 0.040                      # the knife's pivot above the mouth

    def tb(d):                       # blade parameter of the knife at depth d (see knife())
        return float(np.clip((piv + d - 0.052) / 0.13, 0, 1))

    def back(d):
        u = tb(d)
        return -0.0085 + 0.004 * math.sin(math.pi * u) * (1 - u) + 0.0075 * u ** 3

    def edge(d):
        u = tb(d)
        return 0.0125 - 0.0205 * u ** 2.6

    def margin(d):
        return 0.0035 + 0.0022 * max(0.0, 1 - d / 0.03)

    outline = lambda d: (0.5 * (back(d) + edge(d)), 0.5 * (edge(d) - back(d)) + margin(d))  # noqa: E731
    hy_of = lambda d: 0.0058 - 0.0030 * min(1.0, d / L) + 0.0045 * max(0.0, 1 - d / 0.03)  # noqa: E731
    sheath(m, lod, rng, L, outline, hy_of, tip_r=0.005)
    if lod < 2:   # the rolled seam along the edge side, with the stitches dark in R
        ds = np.linspace(0.004, L - 0.008, ns(16, lod, 6))
        seam = [(outline(d)[0] + outline(d)[1] - 0.0008, 0, -d) for d in ds]
        cj.tube(m, seam, 0.0019, ns(6, lod, 4), "cuero", col=(0.6, 0.0, 0.5))
    cx0, _hx0 = outline(0.0)
    belt_loop(m, lod, cx0, hy_of(0.02), -0.040, 0.012)
    socks = [("Cinto", (cx0, -hy_of(0.02) - 0.006, -0.014), (1, 0, 0), (0, 1, 0),
              "el cinto pasa por la presilla: X a lo largo del cinto, Z del cinto hacia fuera del cuerpo (la vaina)"),
             ("Cuchillo", (0, 0, piv), (1, 0, 0), (0, 0, -1),
              "SM_Herr_Cuchillo envainado: se pega aquí con su pivote sin girar más (su X y su Z son las del socket)")]
    return m, socks


def dagger_sheath(lod, rng):
    """The dagger's sheath: wood covered with leather, with a bronze chape knob at the point and a bronze sheet band
    at the mouth, matching the hilt (Taramundi, read: bronze chape and remains of a sheath of plant fibre or wood;
    the leather, Cuadrado's Iberian analogy); a leather loop at the back for the belt. Hangs point-down from the mouth
    (z = 0); SM_Herr_Punal goes in at the socket «Punal»."""
    m = cj.Mesh()
    L = 0.182
    piv = 0.031                      # the dagger's pivot above the mouth (the mouth just under the guard)
    z0, length = DAGGER_BLADE

    def tb(d):                       # blade parameter of the dagger at depth d (see dagger())
        return float(np.clip((piv + d - z0) / length, 0, 1))

    outline = lambda d: (0.0, dagger_half(tb(d)) + 0.0038 + 0.0025 * max(0.0, 1 - d / 0.022) ** 2)  # noqa: E731
    hy_of = lambda d: 0.0060 - 0.0025 * min(1.0, d / L) + 0.0020 * max(0.0, 1 - d / 0.022)  # noqa: E731
    sheath(m, lod, rng, L, outline, hy_of, tip_r=0.004)
    # the bronze chape: a small knob at the point
    f0 = len(m.f)
    oj.lathe(m, [(0.0, -L - 0.013), (0.0050, -L - 0.010), (0.0062, -L - 0.005), (0.0050, -L + 0.001),
                 (0.0, -L + 0.002)], ns(14, lod, 6), "bronce", rng, jitter=0.0,
             col=lambda rr, z, a: (0.35, 0.05, 0.7))
    orient_closed(m, f0)
    # the bronze mouth: a sheet band round the mouth, a little proud of the leather
    cx, hx = outline(0.004)
    rings = [rr_section((cx, 0, z), (1, 0, 0), hx + 0.0014, (0, 1, 0), hy_of(0.004) + 0.0014, n=ns(16, lod, 6),
                        round_=0.55) for z in (0.0015, -0.014)]
    loft(m, rings, "bronce", lambda k, s: (0.35, 0.0, 0.8))
    belt_loop(m, lod, 0.0, hy_of(0.03), -0.055, 0.004, width=0.022)
    socks = [("Cinto", (0.0, -hy_of(0.03) - 0.006, -0.026), (1, 0, 0), (0, 1, 0),
              "el cinto pasa por la presilla: X a lo largo del cinto, Z del cinto hacia fuera del cuerpo (la vaina)"),
             ("Punal", (0, 0, piv), (1, 0, 0), (0, 0, -1),
              "SM_Herr_Punal envainado: se pega aquí con su pivote sin girar más (su X y su Z son las del socket)")]
    return m, socks


SMALL_JAR = 0.835      # (5.5 L / 9.5 L) ** (1/3)


def small_jar(lod, rng):
    """The small water jar (Iria's idea, 25-12): the same jar at 0.835 of the size, 27.5 cm high, 22 at the belly,
    5-6 L, for the girls and boys who also carried water; the wall a little thinner in proportion."""
    m, socks = jar(lod, rng)
    k = SMALL_JAR
    m.v = [[c * k for c in v] for v in m.v]
    m.uv0 = [[(u * k, v * k) for u, v in f] for f in m.uv0]
    return m, [(n, tuple(np.asarray(p) * k), x, z, w) for n, p, x, z, w in socks]


def spindle_lying(lod, rng):
    """The spindle lying on the bench (Iria, interiors 25-12): the same mesh on its side, resting on the rim of the
    whorl and the belly of the cop, the free thread trailing on the bench. Pivot on the bench under its grip."""
    m, socks = spindle(lod, rng, free_thread=False)
    V = np.asarray(m.v)
    V = np.stack([V[:, 2], V[:, 1], -V[:, 0]], axis=1)          # the shaft's +Z to +X
    xw = (V[:, 0] < 0.055) & (V[:, 0] > 0.02)                    # whorl
    xc = V[:, 0] > 0.065                                         # the cop (or the end of the shaft, at LOD2)

    def tilt(th, P):
        c, s_ = math.cos(th), math.sin(th)
        return np.stack([c * P[:, 0] + s_ * P[:, 2], P[:, 1], -s_ * P[:, 0] + c * P[:, 2]], axis=1)
    lo, hi = -0.3, 0.3
    for _ in range(50):
        th = 0.5 * (lo + hi)
        W = tilt(th, V)
        if W[xw, 2].min() < W[xc, 2].min():
            lo = th
        else:
            hi = th
    W = tilt(th, V)
    g = tilt(th, np.array([[0.12, 0.0, 0.0]]))[0]
    W[:, 0] -= g[0]
    W[:, 1] -= g[1]
    zmin = W[:, 2].min()
    W[:, 2] -= zmin
    m.v = W.tolist()
    # the free end of the thread: from the notch down to the bench and lying on it in a loose curve
    tip = W[np.argmax(W[:, 0])]
    if lod < 2:
        pts = [tip, tip + np.array([0.008, 0.002, -tip[2] * 0.6]), tip + np.array([0.02, 0.01, -tip[2] + 0.0008]),
               tip + np.array([0.05, 0.03, -tip[2] + 0.0007]), tip + np.array([0.08, 0.025, -tip[2] + 0.0007])]
        cj.tube(m, pts, 0.0007, 4, "lana_tejida", col=(0.0, 0.0, 0.6))
    x = tilt(th, np.array([[1.0, 0, 0]]))[0]
    up = unit(np.array([0, 0, 1.0]) - x * x[2])
    socks = [("Agarre_D", (0.0, 0.0, float(g[2] - zmin)), tuple(x), tuple(up),
              "la mano lo coge del banco por encima del ovillo (X hacia la muesca, Z hacia la palma)")]
    return m, socks


def piece(name, build, tipo, ficha, certeza, pregunta=None, pivote="agarre", cuenta=None):
    return dict(name=name, build=build, tipo=tipo, ficha=ficha, certeza=certeza, pregunta=pregunta, pivote=pivote,
                cuenta=cuenta)


def catalogue():
    return [
        piece("SM_Herr_Hoz", sickle, "herramienta",
              "Hoz de hierro de enmangue tubular, como la de Torroso: la base de la hoja enrollada en un cubo abierto de 5,6 cm "
              "que abraza el mango de madera (asoman 10,6 cm, 3,0 × 2,6 cm), con un clavo; hoja en media luna "
              "abierta de unos 40 cm por el lomo, 3,2 cm en el arranque y 1,3 cerca de la punta, con el filo por dentro: "
              "34 cm de alto y 29 de ancho.",
              "consenso: hoces de hierro en Galicia desde la de Torroso (fin del s. VII a. C.) y en el Hierro II, pocas y "
              "valiosas; enmangue tubular, de la única pieza gallega leída (Torroso; Iria, 25-12); [RECONSTRUCCIÓN] la "
              "forma de la hoja, las mellas del filo y las medidas (35-50 cm, 0,25-0,5 kg; "
              "decoracion-y-objetos-personales.md 2.7)",
              "Laguna (Iria, 25-12): no hay hoz castreña del Hierro II publicada con dibujo que se haya leído; la media luna "
              "abierta vale como reconstrucción.", cuenta="la hoz de la casa"),
        piece("SM_Herr_Hacha", axe, "herramienta",
              "Hacha de hierro de ojo: cabeza de 15 cm del cotillo al filo, filo de 8,5 cm; mango de 66 cm, oval de "
              "3,6 × 2,7 cm, con ensanche en el extremo y la cuña asomando sobre el ojo.",
              "consenso: hachas de hierro en el Hierro II; [RECONSTRUCCIÓN] el tipo (de ojo, frente a la de cubo o de "
              "apéndices), el mango y las medidas (50-70 cm, 1-1,8 kg)",
              "Respondida (Iria, 25-12): de ojo, como [RECONSTRUCCIÓN]; de cubo con ataduras, no (recuerda al Bronce Final)."),
        piece("SM_Herr_Azada", hoe, "herramienta",
              "Azada de madera de horcón de roble: mango de 112 cm y 3,4 cm de grueso, sin corteza y pulido por las "
              "manos; la hoja es la otra rama aplanada, 26 × 9 cm, 2,2 cm de grueso en la raíz y 0,9 en la punta "
              "gastada, a 68 grados del mango; barro en la hoja (G).",
              "[RECONSTRUCCIÓN]: azada o laya de madera (Iria, 16-12: sin azadas ni palas de hierro; en el juego, «de "
              "madera»); horcón natural por analogía etnográfica",
              "Respondida (Iria, 25-12): el horcón vale; con azada se golpea de arriba abajo (gesto «cavar»)."),
        piece("SM_Herr_Cantaro", jar, "recipiente",
              "Cántaro del agua a mano, oscuro, con bruñido satinado y desigual y algo asimétrico (boca oval y ladeada): 33 cm de alto, 26 de panza y 16 de boca con el borde vuelto; "
              "unos 9-10 L. En el hombro, una banda incisa (dos líneas y un zigzag de 16 dientes). Sin asas: a la "
              "cabeza con rodilla de paño, a la cadera o en brazos. La banda va hundida, nunca en relieve.",
              "consenso: cerámica a mano y oscura, con incisión (todo el Hierro), sin torno ni estampillado; "
              "[RECONSTRUCCIÓN] la forma, la capacidad y llevarlo a la cabeza (analogía gallega, "
              "decoracion-y-objetos-personales.md 2.3); [SIN VERIFICAR] el motivo concreto de la incisión en el 300 a. C.",
              "Respondida (Iria, 25-12): sin asas; el zigzag entre dos líneas incisas vale como [RECONSTRUCCIÓN].",
              pivote="suelo"),
        piece("SM_Herr_Cesto_Mano", hand_basket, "recipiente",
              "Cesto de mano redondo de mimbre y varas de avellano, 32 cm de boca y 17 de hondo, con asa de dos varas "
              "de avellano retorcidas que sube 21 cm sobre el borde.",
              "[RECONSTRUCCIÓN] (no se conservan cestos castreños; el asa, por analogía etnográfica)",
              None, pivote="suelo"),
        piece("SM_Herr_Huso", spindle, "herramienta",
              "Huso de madera de 28 cm (9 mm en lo más grueso), con muesca arriba para la media vuelta del hilo; "
              "fusayola bicónica de barro cocido de 3,6 × 1,8 cm abajo; el ovillo de lana hilada encima y el hilo que "
              "sube.",
              "consenso: fusayolas en los castros de todo el Hierro (una pesa de telar en Alto do Castro); "
              "[RECONSTRUCCIÓN] el huso de madera, que no se conserva, la forma bicónica y las medidas (25-30 cm, 30-80 g)",
              "Respondida (Iria, 25-12): fusayola abajo, como [RECONSTRUCCIÓN] (ningún dato del noroeste decide)."),
        piece("SM_Herr_Lanza", spear, "arma",
              "Lanza o jabalina: asta de fresno de 2,0 m y 2,6 cm, punta de hierro de 23 cm con cubo de 7 cm y clavo, "
              "hoja de hoja de laurel de 3,6 cm con nervio; regatón cónico de hierro de 6 cm.",
              "consenso en la iconografía (lanza o jabalina de las estatuas de guerreros, cronología [DEBATIDO]; "
              "Estrabón III 3, 6 para los lusitanos); [RECONSTRUCCIÓN] la forma de la punta, el regatón y las medidas",
              "Respondida (Iria, 25-12): esta lanza para la guardia; más adelante, una jabalina de 1,5-1,7 m con la misma "
              "punta para el monte, la caza y la fiesta."),
        piece("SM_Herr_Caetra", caetra, "arma",
              "Caetra: escudo redondo de 58 cm de madera forrada de cuero, la cara un poco abombada (2,5 cm), "
              "umbo de 15 cm forrado de cuero y borde de cuero enrollado; detrás, sin asa propia: la correa de colgar, "
              "clavada a los dos lados del umbo, cruza el hueco y el puño la agarra ahí; luego sube al hombro izquierdo "
              "(en la malla, floja por la espalda del escudo).",
              "consenso en la iconografía (la caetra de las estatuas, cronología [DEBATIDO]); escudo pequeño colgado con "
              "correas (Estrabón III 3, 6, lusitanos; «sin asas ni abrazaderas», [SIN VERIFICAR] hasta cotejarlo); "
              "[RECONSTRUCCIÓN] el forro, el umbo y agarrarla por la correa. Códice: «cómo se sujetaba en la mano no lo "
              "sabemos; Estrabón dice que iba colgado con correas y sin asas»",
              "Respondida (Iria, 25-12): sin asa propia; el puño agarra la correa de colgar."),
        piece("SM_Herr_Cuchillo", knife, "herramienta",
              "Cuchillo de hierro: hoja de 13 cm y 2,3 de ancho, filo recto que sube a la punta y lomo algo curvo; "
              "espiga en cacha de madera de 10 cm (2,5 × 1,9 cm) con virola de hierro.",
              "consenso: filos de hoz o cuchillo de hierro en Alto do Castro; [RECONSTRUCCIÓN] la forma y las medidas "
              "(15-25 cm, 0,05-0,2 kg)", None),
        piece("SM_Herr_Palo", staff, "herramienta",
              "Palo de pastor y de camino, de avellano: 1,55 m, 3,2 cm al pie y 2,5 arriba, algo torcido, con los "
              "nudos de las ramillas y corteza a trozos; pulido donde va la mano y con barro al pie.",
              "[RECONSTRUCCIÓN] (sentido común; el palo es arma de la lucha corta y del cercado, conflictos.md 17.12)",
              None),
        # 2nd batch (26-12): the pieces left from Iria's review of 25-12
        piece("SM_Herr_Jabalina", javelin, "arma",
              "Jabalina: la misma punta de hierro que la lanza (cubo de 7,5 cm con clavo y hoja de laurel de 17 cm con "
              "nervio) en un asta de fresno más fina, de 2,2 cm; 1,60 m de la contera a la punta. Sin regatón de "
              "hierro: el pie del asta, redondeado y ennegrecido. Pivote en el punto de equilibrio, a 93 cm del pie.",
              "consenso en la iconografía (lanza o jabalina de las estatuas, cronología [DEBATIDO]); «varias jabalinas» "
              "de Estrabón III 3, 6 (lusitanos, [DEBATIDO] para el norte); [RECONSTRUCCIÓN] el largo (1,5-1,7 m, Iria "
              "25-12), la misma punta y el pie sin hierro",
              "¿Vale el pie del asta sin regatón (ahorra hierro), o la jabalina lo llevaba como la lanza?"),
        piece("SM_Herr_Punal", dagger, "arma",
              "Puñal de antenas, con las medidas del de San Cibrao de Las: empuñadura de bronce fundido de una pieza, "
              "7,7 × 3,6 × 2,5 cm (guarda de brazos que bajan hacia la hoja en quiebro, puño con un anillo en medio y "
              "pomo de barra con las dos antenas que acaban en botones), de color dorado oscuro gastado; hoja de hierro "
              "de 17,5 × 2,9 cm y 0,6 de grueso en el nervio, que se estrecha poco a poco hasta la punta. 25 cm en "
              "total. Una sola pieza en el castro, heredada y de prestigio, para la fiesta y la lucha corta; el hombre "
              "corriente lleva cuchillo y lanza (Iria, 26-12).",
              "[CONSENSO]: puño de bronce y hoja de hierro (San Cibrao de Las, Museo de Ourense, Pieza del mes 6/2017, y "
              "Taramundi, catálogo del Chao Samartín, leídos el 26-12); las medidas, de San Cibrao (hoja 17,5 × 2,9 cm, "
              "empuñadura 7,7 × 3,6 × 2,5) y Taramundi (243 × 30 × 6 mm); [DEBATIDO] su cronología (Ourense: nada "
              "antes de mediados del s. II a. C.; Chao Samartín: desde el Bronce Final); [RECONSTRUCCIÓN] la forma "
              "concreta del puño y una sola pieza heredada hacia el 300 a. C.",
              None),
        piece("SM_Herr_Punal_Vaina", dagger_sheath, "vaina",
              "Vaina del puñal, al cinto: madera forrada de cuero, con contera de botón y embocadura de chapa de bronce, "
              "a juego con el puño, y una presilla de cuero detrás para el cinto; 20 cm con la contera y 4,2 de ancho "
              "en la boca. El puñal entra en el socket «Punal» (sin el puñal, la vaina vacía).",
              "Taramundi (leído): contera de bronce y resto de vaina de fibra vegetal o madera; el cuero, analogía "
              "ibérica (Cuadrado, leída); [RECONSTRUCCIÓN] para Castrolandín, con la presilla",
              None,
              pivote="la boca de la vaina, en su centro; cuelga hacia -Z"),
        piece("SM_Herr_Cuchillo_Vaina", knife_sheath, "vaina",
              "Vaina del cuchillo, al cinto: cuero doblado alrededor de la hoja y cosido por el lado del filo con un "
              "cordón enrollado, la boca tragándose la virola, y una presilla de cuero detrás para el cinto; 15 cm. "
              "El cuchillo (SM_Herr_Cuchillo) entra en el socket «Cuchillo»: se ve solo la cacha.",
              "[RECONSTRUCCIÓN] (vaina de cuero por sentido común; no se conservan en los castros)", None,
              pivote="la boca de la vaina, en su centro; cuelga hacia -Z"),
        piece("SM_Herr_Cantaro_Pequeno", small_jar, "recipiente",
              "Cántaro pequeño: el mismo cántaro a 0,835 del tamaño, 27,5 cm de alto, 22 de panza y 13 de boca; unos "
              "5-6 L. Para las niñas y los niños mayores, que también subían agua (Iria, 25-12). Sin asas, la misma "
              "banda incisa hundida.",
              "consenso: cerámica a mano y oscura, con incisión; [RECONSTRUCCIÓN] la forma, el tamaño y quién lo lleva",
              None, pivote="suelo"),
        piece("SM_Herr_Huso_Tumbado", spindle_lying, "herramienta",
              "El huso con su fusayola y el ovillo, tumbado en el banco: la misma malla de lado, apoyada en el borde de "
              "la fusayola y en la panza del ovillo, con el cabo del hilo suelto sobre el banco. Para el interior "
              "(Iria, 25-12: sobre el banco, «da vida sin coste»).",
              "consenso: fusayolas en los castros de todo el Hierro; [RECONSTRUCCIÓN] el huso de madera y dónde se deja",
              None, pivote="suelo (el banco), bajo el agarre"),
    ]


# ----------------------------------------------------------------------------------------------- export
def socket_rotator(x, z):
    """Unreal rotator (roll, pitch, yaw in degrees) of a frame given in Blender axes: mirror Y, then the
    FRotationMatrix inverse (X = (cp cy, cp sy, sp); Y.z = -sr cp; Z.z = cr cp)."""
    x, z = unit(x), unit(z)
    y = np.cross(z, x)
    M = np.array([1.0, -1.0, 1.0])
    X, Y, Z = x * M, y * M, z * M
    yaw = math.degrees(math.atan2(X[1], X[0]))
    pitch = math.degrees(math.atan2(X[2], math.hypot(X[0], X[1])))
    roll = math.degrees(math.atan2(-Y[2], Z[2]))
    return [round(roll, 2), round(pitch, 2), round(yaw, 2)]


def build_all():
    out = []
    for p in catalogue():
        lods = [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]
        out.append((p, [m for m, _s in lods], lods[0][1]))
    return out


def export_with_sockets(ob, socks, path):
    """cj.export_fbx with the grips as SOCKET_ empties parented to the mesh (1 unit = 1 cm)."""
    import bpy
    from mathutils import Matrix, Vector
    empties = []
    for name, pos, x, z, _what in socks:
        e = bpy.data.objects.new("SOCKET_" + name, None)
        bpy.context.scene.collection.objects.link(e)
        xv, zv = unit(x), unit(z)
        yv = np.cross(zv, xv)
        rot = Matrix([[xv[0], yv[0], zv[0]], [xv[1], yv[1], zv[1]], [xv[2], yv[2], zv[2]]])
        e.matrix_world = Matrix.Translation(Vector(np.asarray(pos) * 100.0)) @ rot.to_4x4()
        e.parent = ob
        empties.append(e)
    sc = bpy.context.scene
    sc.unit_settings.scale_length = 0.01
    ob.data.transform(np.diag([100.0, 100.0, 100.0, 1.0]).tolist())
    for o in sc.objects:
        o.select_set(o == ob or o in empties)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH", "EMPTY"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_UNITS", global_scale=1.0, axis_forward="-Z", axis_up="Y",
                             mesh_smooth_type="FACE", use_mesh_modifiers=False, add_leaf_bones=False,
                             bake_anim=False, colors_type="LINEAR", use_tspace=False, path_mode="STRIP",
                             embed_textures=False)
    ob.data.transform(np.diag([0.01, 0.01, 0.01, 1.0]).tolist())
    sc.unit_settings.scale_length = 1.0
    for e in empties:
        bpy.data.objects.remove(e)


def write_all(built, solo=None):
    """The manifest of all the pieces; the FBX of those in `solo` (all if None: re-exporting changes the bytes of
    an FBX even when its mesh is the same)."""
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = cj.materials()
    used = sorted(set(s for _p, ms, _so in built for m in ms for s in m.slot), key=list(cj.SLOTS).index)
    manifest = {
        "que": "Herramientas de mano para la primera persona (0085, 48b; demo-unreal.md 15.1, parada U4a): hoz, hacha, "
               "azada de madera, cántaro, cesto de mano, huso con fusayola, lanza, caetra, cuchillo y palo; y (26-12) "
               "jabalina, puñal de antenas y su vaina, vaina del cuchillo, cántaro pequeño y el huso tumbado en el "
               "banco. LOD0 para "
               "verlas a 40 cm en la mano; LOD1 y LOD2 cuando las lleva otra persona. Generado por "
               "tools/render/herramientas_juego.py.",
        "certeza": "reconstruccion; lo que es consenso va en «certeza» de cada pieza y las dudas para Iria en «pregunta»",
        "fuentes": "docs/historia/04-hierro-castreno/decoracion-y-objetos-personales.md 2.3 y 2.7; indumentaria-y-aspecto.md "
                   "3.10 y 5; guerra-creencias-y-comercio.md 1; oficios-y-artesania.md 6-7; docs/arte/biblia-visual.md; "
                   "revisión de Iria en demo-unreal.md 15.6, punto 4",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; Blender +X = Unreal +X; Unreal invierte la Y: "
                    "caja_unreal_cm es la que debe dar la importación. Pivote en el agarre principal (Agarre_D, o "
                    "Agarre_I en la caetra); el cántaro y el cesto, en el suelo.",
        "agarres_convenio": "Cada agarre es un socket del static mesh: en el FBX, un vacío SOCKET_<nombre> hijo de la "
                            "malla; en este manifiesto, «pos_cm», «eje_x» y «eje_z» en ejes de Blender y «unreal» "
                            "(ubicación y rotador roll, pitch, yaw) para crearlo a mano si no llega. X del socket: a lo "
                            "largo del mango hacia la parte que trabaja (el índice va de ese lado); Z: del eje del mango "
                            "hacia la palma; Y = Z × X. La mano del personaje se pega al socket con su propio socket de "
                            "palma (U3a, Antía). «Dedos_D» (huso) es una pinza y «Cabeza» (cántaro) el apoyo en la cabeza. "
                            "Las vainas no se agarran: «Cinto» se pega al socket del cinto del personaje (X a lo largo "
                            "del cinto, Z hacia fuera del cuerpo) y «Cuchillo» o «Punal» es donde va el pivote del arma "
                            "envainada, sin girar más.",
        "proporciones": "Las de la gente del juego: adultos de 155 y 163 cm (indumentaria-y-aspecto.md, tabla de §1); "
                        "palma de 7,5-8,5 cm de ancho, así que los mangos tienen 2,5-3,6 cm de grueso y entre dos agarres "
                        "de la misma pieza hay al menos 9 cm.",
        "canales": {"UV_Metros": "UV0, metros de la superficie real",
                    "UV_Avance": "UV1: en el cántaro y el cesto, u = vuelta y v = altura (0-1); en el resto, sin uso",
                    "Canales": "color de vértice lineal: R oscuro (picaduras de la forja, incisiones, nubes de la "
                               "cocción, hollín); G barro; B desgaste (filo afilado, mango pulido por la mano, bruñido)"},
        "slots": {s: cj.SLOTS[s][0] for s in used},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "nunca": "Ni azadas ni palas de hierro, ni espadas largas, cascos o corazas, ni cerámica a torno, estampillada o "
                 "vidriada, ni espejos (300 a. C.; Iria, demo-unreal.md 15.6).",
        "piezas": [],
    }
    for p, meshes, socks in built:
        entry = {"nombre": p["name"], "obra": p["tipo"], "ficha": p["ficha"], "certeza": p["certeza"],
                 "pivote": p["pivote"], "colision": False, "tareas": [], "capa": None, "agarres": [], "lods": []}
        if p["pregunta"]:
            entry["pregunta"] = p["pregunta"]
        for name, pos, x, z, what in socks:
            pos_cm = [round(float(c) * 100, 2) for c in pos]
            entry["agarres"].append({
                "socket": name, "que": what, "pos_cm": pos_cm,
                "eje_x": [round(float(c), 4) for c in unit(x)], "eje_z": [round(float(c), 4) for c in unit(z)],
                "unreal": {"ubicacion_cm": [pos_cm[0], -pos_cm[1], pos_cm[2]], "rotacion": socket_rotator(x, z)}})
        for lod, m in zip(LODS, meshes):
            ob = cj.to_blender("%s_LOD%d" % (p["name"], lod), m, mats, sharp_deg=50.0)
            fname = "%s_LOD%d.fbx" % (p["name"], lod)
            me = ob.data
            me.calc_loop_triangles()
            co = np.array([v.co[:] for v in me.vertices])
            lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
            if solo is None or p["name"] in solo:
                export_with_sockets(ob, socks, os.path.join(OUT_DIR, fname))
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


def comprobar():
    """cj.comprobar (units, boxes, triangles, LODs going down) and the sockets: every agarre of the manifest is an
    empty SOCKET_<name> in each FBX."""
    cj.OUT_DIR = OUT_DIR
    ok = cj.comprobar()
    with open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8") as f:
        man = json.load(f)
    bad = 0
    for p in man["piezas"]:
        want = {"SOCKET_" + a["socket"] for a in p["agarres"]}
        if not want:
            bad += 1
            print("MAL", p["nombre"], "sin agarres")
        for lod in p["lods"]:
            names = set()
            for name, props in cj.fbx_nodes(os.path.join(OUT_DIR, lod["archivo"])):
                if name.endswith("/Objects/Model") and len(props) > 1:
                    names.add(props[1].split(b"\x00")[0].decode(errors="replace"))
            if not want <= names:
                bad += 1
                print("MAL", lod["archivo"], "faltan sockets:", sorted(want - names))
    print("SOCKETS:", "OK" if not bad else "%d problemas" % bad)
    return ok and not bad


# ------------------------------------------------------------------------------------------------- sheet
def hand_ref(m, pos, x, z, r_grip, fdir, forearm=0.24, open_=0.0):
    """Mannequin hand of reference (not a game asset): a power grip round a handle of radius r_grip at pos, grip axis
    x (the index finger on the +x side), palm towards z; the forearm leaves along fdir (made perpendicular to x).
    The fingers leave the palm on the far side from the wrist, go round the back of the handle and come back."""
    pos, x, z = np.asarray(pos, float), unit(x), unit(z)
    f = np.asarray(fdir, float)
    f = unit(f - x * (f @ x))
    z = unit(z - x * (z @ x) - f * (z @ f)) if np.linalg.norm(z - x * (z @ x) - f * (z @ f)) > 1e-3 else unit(np.cross(x, f))
    fr = 0.0092
    rc = r_grip + fr * 0.95
    for i in range(4):
        off = (0.027 - 0.018 * i) * x
        span = (1.45 - 0.05 * i - open_) * math.pi
        pts = []
        for k in range(12):
            a = 0.05 * math.pi + span * k / 11
            d = math.cos(a) * z - math.sin(a) * f
            pts.append(pos + off + d * rc * (1.0 + 0.25 * max(0.0, math.cos(a))))
        rr = [fr * (1.08 - 0.22 * k / 11) * (1 - 0.07 * i) for k in range(12)]
        cj.tube(m, pts, rr, 10, "mano_ref")
    palm_c = pos + z * (r_grip + 0.013) + f * 0.028
    n0 = len(m.v)
    oj.ellipsoid(m, (0, 0, 0), (0.044, 0.046, 0.015), "mano_ref", 0, seg=18, rings=10)
    loc = np.asarray(m.v[n0:])
    m.v[n0:] = (palm_c + loc[:, :1] * x + loc[:, 1:2] * f + loc[:, 2:3] * z).tolist()
    thumb = [palm_c + x * 0.036 + f * 0.012, pos + x * 0.046 + f * (r_grip + 0.010) + z * 0.006,
             pos + x * 0.040 + f * (r_grip * 0.5) - z * (r_grip + 0.006), pos + x * 0.028 - f * 0.004 - z * (r_grip + 0.008)]
    cj.tube(m, thumb, [0.0115, 0.010, 0.009, 0.008], 10, "mano_ref")
    wrist = palm_c + f * 0.040 - z * 0.004
    cj.tube(m, [wrist, wrist + f * forearm * 0.5, wrist + f * forearm], [0.026, 0.031, 0.037], 16, "mano_ref")
    sleeve = wrist + f * forearm * 0.62
    cj.tube(m, [sleeve, sleeve + f * forearm * 0.7], [0.047, 0.055], 16, "mano_manga")


def set_iron_look(mats):
    """Preview only: iron and bronze metallic and the burnished pottery glossier (the library materials do this in
    Unreal)."""
    for slot, rgb, metal, rough in (("hierro", (0.16, 0.145, 0.13), 0.8, 0.42), ("ceramica", (0.05, 0.042, 0.034), 0.0, 0.62),
                                    ("bronce", (0.36, 0.24, 0.10), 0.85, 0.40)):
        if slot not in mats:
            continue
        nt = mats[slot].node_tree
        for nd in nt.nodes:
            if nd.type == "RGB":
                nd.outputs[0].default_value = (*rgb, 1.0)
            if nd.type == "BSDF_PRINCIPLED":
                nd.inputs["Metallic"].default_value = metal
                nd.inputs["Roughness"].default_value = rough


def scene_base(res, samples, threads, world_rgb=(0.32, 0.33, 0.35), world_k=0.7):
    import bpy
    sc = cj.reset_scene()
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
    world.node_tree.nodes["Background"].inputs[0].default_value = (*world_rgb, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = world_k
    return sc


def add_sun(sc, rot, energy=3.0, angle=6):
    import bpy
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = energy
    sun.angle = math.radians(angle)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = tuple(math.radians(a) for a in rot)


def flat_mat(name, rgb, rough=0.9):
    import bpy
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    b = mat.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Roughness"].default_value = rough
    return mat


def plane(sc, name, pts, mat):
    import bpy
    me = bpy.data.meshes.new(name)
    me.from_pydata(pts, [], [tuple(range(len(pts)))])
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    sc.collection.objects.link(ob)
    return ob


def place(ob, loc, rot):
    from mathutils import Euler
    ob.rotation_euler = Euler(tuple(math.radians(a) for a in rot), "XYZ")
    ob.location = loc


# Panels of the scale sheet: name -> (centre x, bottom z, rotation XYZ degrees); the camera looks along +Y.
def hoe_front():
    """Rotation that shows the blade of the hoe face on (its face normal to the camera, -Y), the width of the blade
    across (local Y -> world X) and the handle going up and towards the camera, foreshortened."""
    a = math.radians(68)
    d = np.array([math.sin(a), 0.0, -math.cos(a)])
    n = np.array([math.cos(a), 0.0, math.sin(a)])
    L = np.stack([np.array([0.0, 1.0, 0.0]), n, d], axis=1)
    W = np.stack([np.array([1.0, 0.0, 0.0]), np.array([0.0, -1.0, 0.0]), np.array([0.0, 0.0, -1.0])], axis=1)
    return W @ L.T


PANEL_LONG = {"SM_Herr_Lanza": (0.0, 1.04, (0, 90, 0)), "SM_Herr_Palo": (-0.40, 0.86, (0, 90, 0)),
              "SM_Herr_Azada": (-0.45, 0.50, (0, 90, 0)), "SM_Herr_Hacha": (-0.55, 0.08, (0, 90, 0)),
              "SM_Herr_Azada#frente": (0.30, 0.08, "frente"), "SM_Herr_Caetra": (0.80, 0.12, (0, 0, -90))}
PANEL_SMALL = {"SM_Herr_Hoz": (-0.36, 0.10, (0, 0, 0)), "SM_Herr_Cuchillo": (-0.19, 0.10, (0, 0, 0)),
               "SM_Herr_Huso": (-0.07, 0.10, (0, 0, 0)), "SM_Herr_Cantaro": (0.13, 0.06, (0, 0, 0)),
               "SM_Herr_Cesto_Mano": (0.43, 0.06, (0, 0, 90))}
LABELS = {"SM_Herr_Hoz": "hoz", "SM_Herr_Hacha": "hacha", "SM_Herr_Azada": "azada de madera", "SM_Herr_Cantaro": "cántaro",
          "SM_Herr_Cesto_Mano": "cesto de mano", "SM_Herr_Huso": "huso y fusayola", "SM_Herr_Lanza": "lanza",
          "SM_Herr_Caetra": "caetra", "SM_Herr_Cuchillo": "cuchillo", "SM_Herr_Palo": "palo",
          "SM_Herr_Azada#frente": "azada, de frente: la hoja, 18 cm"}


def render_panel(built, panel, width_m, centre, res, samples, threads, out, label_pos):
    import bpy
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view
    sc = scene_base(res, samples, threads)
    mats = cj.materials()
    set_iron_look(mats)
    add_sun(sc, (55, 0, -35), energy=3.2)
    back = flat_mat("fondo", (0.115, 0.10, 0.085))
    plane(sc, "fondo", [(-5, 0.12, -3), (5, 0.12, -3), (5, 0.12, 4), (-5, 0.12, 4)], back)
    marks = []
    by = {p["name"]: meshes for p, meshes, _socks in built}
    for key, (x, z, rot) in panel.items():
        ob = cj.to_blender(key.split("#")[0], by[key.split("#")[0]][0], mats, sharp_deg=50.0)
        if rot == "frente":
            from mathutils import Matrix
            ob.matrix_world = Matrix(hoe_front().tolist()).to_4x4()
        else:
            place(ob, (0.0, 0.0, 0.0), rot)
        bpy.context.view_layer.update()
        bb = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
        lo = [min(c[i] for c in bb) for i in range(3)]
        hi = [max(c[i] for c in bb) for i in range(3)]
        ob.location = (x - (lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, z - lo[2])
        size = max(hi[0] - lo[0], hi[2] - lo[2])
        anchor = Vector((x, 0, z - 0.006))
        marks.append((key, anchor, size))
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = width_m
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector((centre[0], -3.0, centre[1]))
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    bpy.context.view_layer.update()
    px = []
    for name, anchor, size in marks:
        uv = world_to_camera_view(sc, co, anchor)
        px.append((name, uv.x, 1 - uv.y, size))
    return px


# First-person views: (tool, its world placement: grip position, tool rotation), camera at the eye.
EYE = (0.0, 0.0, 1.52)


def render_fp(built, view, res, samples, threads, out):
    import bpy
    from mathutils import Matrix, Vector
    sc = scene_base(res, samples, threads, world_rgb=(0.50, 0.56, 0.62), world_k=0.9)
    mats = cj.materials()
    set_iron_look(mats)
    cj.SLOTS.setdefault("mano_ref", ("mano de referencia (maniquí, no es del juego)", (0.42, 0.27, 0.19), 0.6))
    cj.SLOTS.setdefault("mano_manga", ("manga de lana (maniquí)", (0.20, 0.15, 0.10), 0.95))
    mats.update({k: flat_mat(k, cj.SLOTS[k][1], cj.SLOTS[k][2]) for k in ("mano_ref", "mano_manga")})
    add_sun(sc, view.get("sun", (50, 0, 140)), energy=3.4)
    ground = flat_mat("suelo", view.get("ground", (0.16, 0.13, 0.07)), 1.0)
    plane(sc, "suelo", [(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], ground)
    for extra in view.get("extra", []):
        extra(sc, mats)
    by = {p["name"]: (meshes, socks) for p, meshes, socks in built}
    for item in view["items"]:
        meshes, socks = by[item["tool"]]
        ob = cj.to_blender(item["tool"], meshes[0], mats, sharp_deg=50.0)
        xw = unit(item["axes"][0])
        zw = unit(item["axes"][1])
        zw = unit(zw - xw * (zw @ xw))
        yw = np.cross(zw, xw)
        Rm = np.stack([xw, yw, zw], axis=1)            # local -> world rotation
        grip = next(q for q in socks if q[0] == item["hands"][0][0])[1]
        tr = np.asarray(item["at"]) - Rm @ np.asarray(grip)   # the first grip goes to "at"
        T = Matrix.Translation(Vector(tr)) @ Matrix(Rm.tolist()).to_4x4()
        ob.matrix_world = T
        for hand in item.get("hands", []):
            name, r_grip, elbow = hand[0], hand[1], np.asarray(hand[2])
            s = next(q for q in socks if q[0] == name)
            fdir_local = Rm.T @ (elbow - (Rm @ np.asarray(s[1]) + tr))
            hm = cj.Mesh()
            hand_ref(hm, s[1], s[2], s[3], r_grip, fdir_local, open_=hand[3] if len(hand) > 3 else 0.0)
            ho = cj.to_blender("mano", hm, mats, sharp_deg=80.0)
            ho.matrix_world = T
    cam = bpy.data.cameras.new("cam")
    cam.lens = view.get("lens", 24)
    cam.clip_start = 0.05
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector(EYE)
    tgt = Vector(view["look"])
    co.rotation_euler = (tgt - co.location).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)


def stubble(sc, mats):
    """A few rows of cereal stubble and standing ears in front (only for the sickle view)."""
    import bpy
    rng = np.random.default_rng(7)
    m = cj.Mesh()
    cj.SLOTS.setdefault("paja_ref", ("paja de la vista (no es del juego)", (0.42, 0.33, 0.16), 0.9))
    for _ in range(900):
        x, y = rng.uniform(0.3, 4.0), rng.uniform(-1.6, 1.6)
        h = rng.uniform(0.55, 0.85) if x > 0.62 else rng.uniform(0.08, 0.16)
        lean = rng.normal(0, 0.05, 2)
        cj.tube(m, [(x, y, 0), (x + lean[0], y + lean[1], h)], [0.0025, 0.0018], 4, "paja_ref", caps=False)
        if h > 0.3:
            cj.tube(m, [(x + lean[0], y + lean[1], h), (x + lean[0] * 1.2, y + lean[1] * 1.2, h + 0.06)], 0.005, 4,
                    "paja_ref")
    mats["paja_ref"] = flat_mat("paja_ref", cj.SLOTS["paja_ref"][1])
    cj.to_blender("rastrojo", m, mats, sharp_deg=80)


FP_VIEWS = [
    dict(name="hoz", items=[dict(tool="SM_Herr_Hoz", at=(0.40, -0.13, 1.20), axes=((-0.15, 1.0, 0.1), (0.62, 0.05, 0.78)),
                                 hands=[("Agarre_D", 0.015, (0.08, -0.26, 1.00))])],
         look=(1.4, -0.05, 0.78), lens=22, extra=[stubble], ground=(0.20, 0.15, 0.08),
         caption="segar: la hoz en la mano derecha, a unos 40 cm del ojo"),
    dict(name="huso", items=[dict(tool="SM_Herr_Huso", at=(0.40, -0.03, 1.33), axes=((0.0, 1.0, 0.0), (0.05, 0.02, 1.0)),
                                  hands=[("Dedos_D", 0.004, (0.08, -0.24, 1.12), 0.55)])],
         look=(1.0, 0.0, 0.74), lens=26, ground=(0.13, 0.11, 0.08), sun=(60, 0, 200),
         caption="hilar: el huso cuelga del hilo, con el ovillo y la fusayola abajo"),
    dict(name="lanza", items=[dict(tool="SM_Herr_Lanza", at=(0.40, -0.20, 1.26), axes=((-0.4, 0.0, 0.92), (0.90, 0.12, 0.40)),
                                   hands=[("Agarre_D", 0.0125, (0.08, -0.27, 1.00))]),
                              dict(tool="SM_Herr_Caetra", at=(0.50, 0.24, 1.22), axes=((0.95, -0.30, 0.0), (0.0, 0.0, 1.0)),
                                   hands=[("Agarre_I", 0.005, (0.10, 0.30, 1.00))])],
         look=(2.0, 0.0, 0.88), lens=22, ground=(0.17, 0.15, 0.09),
         caption="en guardia: la lanza a la derecha; la caetra, por la correa de colgar"),
]


def font(name, size):
    from PIL import ImageFont
    for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def ruler(d, x0, y0, px_per_m, length_m, step_m, label_every, fnt, col=(232, 222, 204)):
    w = length_m * px_per_m
    d.rectangle((x0, y0, x0 + w, y0 + 3), fill=col)
    k = 0
    while k * step_m <= length_m + 1e-9:
        x = x0 + k * step_m * px_per_m
        big = abs((k * step_m / label_every) - round(k * step_m / label_every)) < 1e-6
        d.rectangle((x - 1, y0 - (14 if big else 7), x + 1, y0 + 3), fill=col)
        if big:
            t = "%d cm" % round(k * step_m * 100)
            d.text((x - d.textlength(t, font=fnt) / 2, y0 - 38), t, font=fnt, fill=col)
        k += 1


def compose(panels, fps, built, out_path, scale):
    from PIL import Image, ImageDraw
    W = int(2400 * scale)
    pad = int(40 * scale)
    title_h = int(150 * scale)
    imgs = [Image.open(p[0]).convert("RGB") for p in panels]
    fp_imgs = [Image.open(f).convert("RGB") for f in fps]
    fp_w = (W - 4 * pad) // 3
    fp_h = int(fp_w * 9 / 16)
    notes_h = int(330 * scale)
    H = title_h + sum(i.size[1] + int(120 * scale) for i in imgs) + fp_h + int(80 * scale) + notes_h
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((pad, int(22 * scale)), "Herramientas de mano para la primera persona · diez mallas propias con tres LOD",
           font=font("Caladea-Bold", int(50 * scale)), fill=(236, 228, 214))
    d.text((pad, int(86 * scale)), "Render de Blender en la nube con materiales provisionales por canal: NO es Unreal. "
           "Arriba, a escala con su regla (vista ortográfica); abajo, tres vistas como en primera persona con una mano "
           "de maniquí de referencia.", font=font("Caladea-Italic", int(26 * scale)), fill=(196, 186, 168))
    y = title_h
    lab = font("Inter-SemiBold", int(22 * scale))
    small = font("Inter-Regular", int(19 * scale))
    by = {p["name"]: (p, meshes) for p, meshes, _s in built}
    for (path, marks, width_m, title), img in zip(panels, imgs):
        d.text((pad, y + int(14 * scale)), title, font=font("Inter-SemiBold", int(24 * scale)), fill=(214, 204, 186))
        y += int(50 * scale)
        out.paste(img, (0, y))
        iw, ih = img.size
        ppm = iw / width_m
        for name, u, v, size in marks:
            text = LABELS[name] if "#" in name else "%s · %d cm" % (LABELS[name], round(size * 100))
            px, py = u * iw, y + v * ih
            tw = d.textlength(text, font=lab)
            bx = px - tw / 2 if px - tw / 2 > 10 else 10
            d.rectangle((bx - 6, py + 2, bx + tw + 6, py + 2 + int(30 * scale)), fill=(22, 20, 18))
            d.text((bx, py + 4), text, font=lab, fill=(232, 222, 204))
        step = 0.05 if width_m < 1.6 else 0.1
        length = 0.5 if width_m < 1.6 else 1.0
        ruler(d, pad, y + ih + int(52 * scale), ppm, length, step, 0.1 if width_m < 1.6 else 0.5, small)
        y += ih + int(70 * scale)
    d.text((pad, y + int(4 * scale)), "Como en primera persona (24-30 mm, ojo a 1,52 m; la mano es un maniquí de referencia, "
           "no la del juego)", font=font("Inter-SemiBold", int(24 * scale)), fill=(214, 204, 186))
    y += int(50 * scale)
    for k, (img, view) in enumerate(zip(fp_imgs, FP_VIEWS)):
        x = pad + k * (fp_w + pad)
        out.paste(img.resize((fp_w, fp_h)), (x, y))
        d.text((x, y + fp_h + int(6 * scale)), view["caption"], font=small, fill=(196, 186, 168))
    y += fp_h + int(50 * scale)
    notes = [
        "CONSENSO: hoces, hachas y cuchillos de hierro en el Hierro II, pocos y valiosos (hoz de Torroso, fin del s. VII a. C.; filos "
        "de hierro en Alto do Castro); fusayolas en los castros;",
        "cerámica a mano, oscura y bruñida, con incisión y sin estampillar (esta, desde mediados del s. II a. C.); lanza o jabalina y "
        "caetra en la iconografía de los guerreros (cronología DEBATIDA).",
        "RECONSTRUCCIÓN: todas las formas y medidas exactas; la azada, de madera (sin azadas de hierro); el huso de madera; el cesto "
        "(no se conservan); el forro de la caetra y agarrarla por la correa de colgar, sin asa propia",
        "(Estrabón III 3, 6: colgada con correas); la hoz, de enmangue tubular como la de Torroso; el motivo de la incisión del cántaro (SIN VERIFICAR) y "
        "llevarlo a la cabeza (analogía gallega). Respuestas de Iria (25-12) en el manifiesto.",
        "Mallas: game/Fuentes/Herramientas (FBX en cm, LOD0-2, un socket por agarre); tools/render/herramientas_juego.py. Material "
        "propio; nada sale de otros juegos.",
    ]
    for line in notes:
        d.text((pad, y), line, font=font("Inter-Regular", int(21 * scale)), fill=(190, 180, 162))
        y += int(38 * scale)
    out.save(out_path, quality=88)


def lamina(built, prueba, threads, tmp):
    scale = 0.5 if prueba else 1.0
    samples = 12 if prueba else 32
    os.makedirs(tmp, exist_ok=True)
    W = int(2400 * scale)
    long_w, small_w = 2.40, 1.20
    p1 = os.path.join(tmp, "panel_largas.png")
    m1 = render_panel(built, PANEL_LONG, long_w, (0.0, 0.58), (W, int(W * 0.5)), samples, threads, p1, "below")
    p2 = os.path.join(tmp, "panel_cortas.png")
    m2 = render_panel(built, PANEL_SMALL, small_w, (0.03, 0.25), (W, int(W * 0.45)), samples, threads, p2, "below")
    fps = []
    fw = int(1280 * scale) if prueba else 1280
    for view in FP_VIEWS:
        f = os.path.join(tmp, "fp_%s.png" % view["name"])
        render_fp(built, view, (fw, fw * 9 // 16), samples, threads, f)
        fps.append(f)
    compose([(p1, m1, long_w, "A escala: las largas y la caetra (regla de 1 m)"),
             (p2, m2, small_w, "A escala: las de una mano y los recipientes (regla de 50 cm; el doble de grande que arriba)")],
            fps, built, SHEET, scale)
    print("lámina:", SHEET)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--prueba", action="store_true", help="the sheet at half size and 12 samples")
    ap.add_argument("--solo-lamina", action="store_true", help="do not write the FBX (only the sheet)")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--solo", help="only write the FBX of these pieces (comma list); the manifest is always whole")
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--tmp", default=os.environ.get("LAMINA_TMP", "/tmp/herramientas"))
    args = ap.parse_args(argv)
    cj.OUT_DIR = OUT_DIR
    if args.comprobar:
        return 0 if comprobar() else 1
    built = build_all()
    ok = True
    if not args.solo_lamina:
        write_all(built, set(args.solo.split(",")) if args.solo else None)
        ok = comprobar()
    if args.lamina:
        lamina(built, args.prueba, args.threads, args.tmp)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
