"""Procedural assets for the Castrolandín scene: stones, trees, shrubs, grass, people, cattle.

Every builder returns plain numpy arrays (vertices, faces, per-face material index,
per-vertex colour) so the Blender side only has to create the mesh.
"""
import math

import numpy as np

from creatures import cow, person  # noqa: F401  (lofted builders; the old ones are kept below)


class MeshBuf:
    def __init__(self):
        self.v = []
        self.f = []
        self.mat = []
        self.col = []
        self.n = 0

    def add(self, verts, faces, mat=0, col=(1, 1, 1)):
        verts = np.asarray(verts, float)
        base = self.n
        self.v.append(verts)
        cols = np.asarray(col, float)
        if cols.ndim == 1:
            cols = np.tile(cols, (len(verts), 1))
        self.col.append(cols)
        for f in faces:
            self.f.append([base + i for i in f])
            self.mat.append(mat)
        self.n += len(verts)

    def arrays(self):
        return (np.concatenate(self.v), self.f, np.array(self.mat, int), np.concatenate(self.col))


def _noise3(p, seed, freq):
    """Cheap smooth-ish value noise from summed sines (deterministic)."""
    rng = np.random.default_rng(seed)
    out = np.zeros(len(p))
    for _ in range(6):
        d = rng.normal(size=3)
        d /= np.linalg.norm(d)
        ph = rng.uniform(0, 2 * math.pi)
        out += np.sin(p @ d * freq * rng.uniform(0.7, 1.6) + ph)
    return out / 6


def stone(seed):
    """Irregular granite block, roughly unit sized (x length, y depth, z height)."""
    rng = np.random.default_rng(seed)
    n = 6
    verts = []
    faces = []
    # A subdivided cube: sample its surface on a grid per face.
    idx = {}

    def vid(p):
        key = tuple(np.round(p, 5))
        if key not in idx:
            idx[key] = len(verts)
            verts.append(p)
        return idx[key]

    t = np.linspace(-0.5, 0.5, n + 1)
    for axis in range(3):
        for sgn in (-1, 1):
            for i in range(n):
                for j in range(n):
                    quad = []
                    for a, b in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                        p = np.zeros(3)
                        p[axis] = 0.5 * sgn
                        p[(axis + 1) % 3] = t[a]
                        p[(axis + 2) % 3] = t[b]
                        quad.append(vid(p))
                    if sgn < 0:
                        quad.reverse()
                    faces.append(quad)
    v = np.array(verts)
    # Round the block (superellipsoid-like) and add lumpy noise.
    r = np.abs(v).max(axis=1, keepdims=True)
    sph = v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9) * 0.5
    v = v * 0.94 + sph * 0.06
    v *= 1.0 + 0.16 * _noise3(v, seed, 3.5)[:, None] + 0.06 * _noise3(v, seed + 1, 11.0)[:, None]
    # Random skew and taper so no two blocks share a silhouette.
    v[:, 0] += v[:, 2] * rng.uniform(-0.25, 0.25)
    v[:, 1] *= 1.0 + v[:, 0] * rng.uniform(-0.4, 0.4)
    v[:, 2] *= 1.0 + v[:, 0] * rng.uniform(-0.35, 0.35)
    # Flatter top and bottom like a split granite block.
    v[:, 2] = np.clip(v[:, 2], -0.46 - rng.uniform(0, 0.03), 0.46 + rng.uniform(0, 0.03))
    # Split facets: granite quarried from outcrops breaks along flat planes, so cut a few
    # corners and edges off with random planes (vertices beyond a plane are projected onto it).
    for _ in range(rng.integers(4, 9)):
        nrm = rng.normal(0, 1, 3)
        nrm[2] *= 0.5  # mostly on the sides and the ends, the faces that show
        nrm /= np.linalg.norm(nrm)
        depth = np.max(v @ nrm) * rng.uniform(0.62, 0.88)
        over = v @ nrm - depth
        v -= np.maximum(over, 0)[:, None] * nrm[None, :]
    del r
    return v, faces


def _tube(buf, p0, p1, r0, r1, sides, mat, col):
    d = p1 - p0
    length = np.linalg.norm(d)
    if length < 1e-6:
        return
    d = d / length
    a = np.array([1.0, 0, 0]) if abs(d[0]) < 0.9 else np.array([0, 1.0, 0])
    u = np.cross(d, a)
    u /= np.linalg.norm(u)
    w = np.cross(d, u)
    ring0 = [p0 + r0 * (math.cos(t) * u + math.sin(t) * w) for t in np.linspace(0, 2 * math.pi, sides, endpoint=False)]
    ring1 = [p1 + r1 * (math.cos(t) * u + math.sin(t) * w) for t in np.linspace(0, 2 * math.pi, sides, endpoint=False)]
    faces = [[i, (i + 1) % sides, sides + (i + 1) % sides, sides + i] for i in range(sides)]
    buf.add(ring0 + ring1, faces, mat, col)


def _leaf_cluster(buf, rng, centre, radius, count, leaf, mat, base_col, var, squash=0.8):
    pts = rng.normal(size=(count, 3))
    pts /= np.linalg.norm(pts, axis=1, keepdims=True)
    pts *= (rng.uniform(0, 1, (count, 1)) ** 0.33) * radius
    pts[:, 2] *= squash
    pts += centre
    for p in pts:
        n = rng.normal(size=3)
        n /= np.linalg.norm(n)
        a = np.array([1.0, 0, 0]) if abs(n[0]) < 0.9 else np.array([0, 1.0, 0])
        u = np.cross(n, a)
        u /= np.linalg.norm(u)
        w = np.cross(n, u)
        s = leaf * rng.uniform(0.7, 1.3)
        # Irregular spray of leaves: a fan of 7 lobes instead of a square card, so crowns do not
        # read as stacks of cubes at close range.
        k = 7
        angs = np.linspace(0, 2 * math.pi, k, endpoint=False) + rng.uniform(0, 1)
        rad = s * rng.uniform(0.55, 1.15, k)
        rim = [p + (math.cos(a) * u + math.sin(a) * w * 0.75) * r for a, r in zip(angs, rad)]
        c = np.clip(np.array(base_col) * (1 + rng.uniform(-var, var, 3) * 0.6 + rng.uniform(-var, var)), 0, 1)
        buf.add([p] + rim, [[0, 1 + i, 1 + (i + 1) % k] for i in range(k)], mat, c)


def tree(seed, kind="oak", spring=False):
    """Broadleaf tree with tube branches and leaf cards (no alpha textures).
    spring=True (oak only): new, pale yellow-green and still thin leaf (late April-May).

    Materials: 0 bark, 1 leaves (vertex colour)."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    if kind == "oak":
        height = rng.uniform(9, 14)
        trunk_r = rng.uniform(0.25, 0.38)
        n_main, spread, leaf_col = rng.integers(5, 8), 0.75, (0.11, 0.17, 0.05)
        bark = (0.22, 0.19, 0.16)
    elif kind == "birch":
        height = rng.uniform(9, 13)
        trunk_r = rng.uniform(0.12, 0.18)
        n_main, spread, leaf_col = rng.integers(6, 9), 0.35, (0.20, 0.26, 0.07)
        bark = (0.62, 0.60, 0.56)
    elif kind == "hazel":
        return hazel(seed)
    elif kind == "ash":
        height = rng.uniform(12, 17)
        trunk_r = rng.uniform(0.2, 0.3)
        n_main, spread, leaf_col = rng.integers(5, 7), 0.5, (0.12, 0.18, 0.06)
        bark = (0.30, 0.29, 0.26)
    else:  # alder
        height = rng.uniform(7, 11)
        trunk_r = rng.uniform(0.15, 0.22)
        n_main, spread, leaf_col = rng.integers(6, 9), 0.45, (0.08, 0.14, 0.05)
        bark = (0.20, 0.19, 0.17)
    split = height * rng.uniform(0.35, 0.5)
    lean = rng.normal(0, 0.06, 2)
    top = np.array([lean[0] * split, lean[1] * split, split])
    _tube(buf, np.zeros(3) - [0, 0, 0.4], top, trunk_r * 1.15, trunk_r * 0.8, 8, 0, bark)
    ends = []
    for k in range(n_main):
        ang = 2 * math.pi * k / n_main + rng.uniform(-0.4, 0.4)
        out = spread * rng.uniform(0.6, 1.1)
        if kind == "birch":
            start = top + np.array([0, 0, rng.uniform(0, height * 0.35)])
        else:
            start = top + np.array([0, 0, rng.uniform(-0.3, 0.8)])
        d = np.array([math.cos(ang) * out, math.sin(ang) * out, 1.0])
        d /= np.linalg.norm(d)
        length = (height - split) * rng.uniform(0.55, 0.8)
        mid = start + d * length * 0.6
        _tube(buf, start, mid, trunk_r * 0.5, trunk_r * 0.3, 6, 0, bark)
        for _ in range(3):
            d2 = d + rng.normal(0, 0.45, 3)
            d2[2] = abs(d2[2]) * 0.8 + 0.2
            d2 /= np.linalg.norm(d2)
            end = mid + d2 * length * rng.uniform(0.35, 0.6)
            _tube(buf, mid, end, trunk_r * 0.25, trunk_r * 0.08, 5, 0, bark)
            ends.append(end)
    crown_r = (height - split) * (0.48 if kind == "oak" else 0.30)
    thin = 1.0
    if spring and kind == "oak":
        leaf_col, thin = (0.17, 0.245, 0.075), 0.6     # less lime than before (16-12): fresh but not acid
    for e in ends:
        _leaf_cluster(buf, rng, e, crown_r * rng.uniform(0.8, 1.1), int(170 * (1.2 if kind == "oak" else 0.9) * thin),
                      0.22, 1, leaf_col, 0.25)
    # Fill the crown interior a bit so it does not look hollow from above.
    centre = top + np.array([0, 0, (height - split) * 0.55])
    _leaf_cluster(buf, rng, centre, crown_r * 1.35, int(900 * thin), 0.26, 1, tuple(np.array(leaf_col) * 0.8), 0.2,
                  squash=0.75)
    return buf.arrays()


def hazel(seed):
    """Hazel: a clump of stems from the stool, 4-7 m, broad low crown."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    bark = (0.27, 0.22, 0.18)
    leaf_col = (0.13, 0.19, 0.05)
    height = rng.uniform(4, 7)
    n = int(rng.integers(6, 10))
    for _ in range(n):
        ang = rng.uniform(0, 2 * math.pi)
        tilt = rng.uniform(0.15, 0.5)
        base = np.array([*(rng.normal(0, 0.25, 2)), -0.2])
        d = np.array([math.cos(ang) * tilt, math.sin(ang) * tilt, 1.0])
        d /= np.linalg.norm(d)
        length = height * rng.uniform(0.7, 1.0)
        mid = base + d * length * 0.55
        end = base + (d + np.array([math.cos(ang), math.sin(ang), 0]) * 0.25) * length
        _tube(buf, base, mid, 0.06, 0.04, 5, 0, bark)
        _tube(buf, mid, end, 0.04, 0.015, 4, 0, bark)
        _leaf_cluster(buf, rng, (mid + end) / 2 + [0, 0, 0.4], height * 0.28, 120, 0.2, 1, leaf_col, 0.25)
    _leaf_cluster(buf, rng, np.array([0, 0, height * 0.6]), height * 0.45, 500, 0.22, 1,
                  tuple(np.array(leaf_col) * 0.8), 0.2, squash=0.7)
    return buf.arrays()


def shrub(seed, kind):
    """Gorse, heather or bracken mound. Materials: 0 stem, 1 foliage (vertex colour)."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    if kind == "gorse":
        r, h, n, leaf, col = rng.uniform(0.6, 1.1), rng.uniform(0.8, 1.5), 700, 0.06, (0.06, 0.11, 0.03)
    elif kind == "heather":
        r, h, n, leaf, col = rng.uniform(0.4, 0.7), rng.uniform(0.3, 0.5), 450, 0.04, (0.16, 0.10, 0.08)
    else:
        r, h, n, leaf, col = rng.uniform(0.5, 0.9), rng.uniform(0.6, 1.0), 260, 0.12, (0.15, 0.22, 0.05)
    pts = rng.normal(size=(n, 3))
    pts /= np.linalg.norm(pts, axis=1, keepdims=True)
    pts *= rng.uniform(0.3, 1.0, (n, 1)) ** 0.5
    pts[:, 2] = np.abs(pts[:, 2])
    pts *= [r, r, h]
    for p in pts:
        nrm = rng.normal(size=3)
        nrm /= np.linalg.norm(nrm)
        a = np.array([1.0, 0, 0]) if abs(nrm[0]) < 0.9 else np.array([0, 1.0, 0])
        u = np.cross(nrm, a)
        u /= np.linalg.norm(u)
        w = np.cross(nrm, u)
        s = leaf * rng.uniform(0.7, 1.4)
        c = np.array(col) * (1 + rng.uniform(-0.25, 0.25))
        if kind == "gorse" and rng.uniform() < 0.12:
            c = np.array([0.55, 0.42, 0.02])  # flowers
        if kind == "heather" and rng.uniform() < 0.3:
            c = np.array([0.30, 0.12, 0.22])
        buf.add([p - u * s, p + w * s * 0.3, p + u * s, p - w * s * 0.3], [[0, 1, 2, 3]], 1, np.clip(c, 0, 1))
    return buf.arrays()


def grass_clump(seed):
    """A tuft of 14 curved blades. Material 0 with vertex colour."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    for _ in range(22):
        h = rng.uniform(0.05, 0.18) if rng.uniform() < 0.9 else rng.uniform(0.25, 0.45)
        ang = rng.uniform(0, 2 * math.pi)
        bend = rng.uniform(0.05, 0.25)
        base = rng.normal(0, 0.07, 2)
        d = np.array([math.cos(ang), math.sin(ang)])
        side = np.array([-d[1], d[0]])
        wdt = rng.uniform(0.006, 0.012)
        verts = []
        segs = 3
        for s in range(segs + 1):
            t = s / segs
            c = np.array([*(base + d * bend * t * t * h * 2), h * t])
            ww = wdt * (1 - t * 0.9)
            verts.append(c - [*(side * ww), 0])
            verts.append(c + [*(side * ww), 0])
        faces = [[2 * s, 2 * s + 1, 2 * s + 3, 2 * s + 2] for s in range(segs)]
        g = rng.uniform(0.75, 1.15)
        cols = []
        for s in range(segs + 1):
            t = s / segs
            base_c = np.array([0.05, 0.10, 0.02]) * g
            tip = np.array([0.17, 0.20, 0.06]) * g
            cc = base_c * (1 - t) + tip * t
            cols += [cc, cc]
        buf.add(verts, faces, 0, np.array(cols))
    return buf.arrays()


def person_old(seed, sex, age):
    """Previous low-poly figure, kept for before/after comparisons. Low-poly figure in a wool tunic (cloak for some). Materials: 0 skin, 1 cloth, 2 hair."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    scale = 1.0 if age >= 16 else max(0.45, 0.45 + age / 16 * 0.55)
    h = (1.66 if sex == "M" else 1.55) * scale * rng.uniform(0.96, 1.04)
    cloth = [(0.30, 0.24, 0.17), (0.36, 0.33, 0.28), (0.22, 0.20, 0.17), (0.40, 0.30, 0.18),
             (0.33, 0.17, 0.12), (0.24, 0.26, 0.20)][rng.integers(0, 6)]
    skin = (0.55, 0.38, 0.28)
    hair = [(0.08, 0.06, 0.04), (0.15, 0.10, 0.06), (0.25, 0.17, 0.10)][rng.integers(0, 3)]
    if age > 55:
        hair = (0.45, 0.43, 0.40)
    leg_h = h * 0.45
    for sx in (-0.07, 0.07):
        _tube(buf, np.array([sx * scale, 0, 0]), np.array([sx * scale, 0, leg_h]), 0.055 * scale, 0.065 * scale, 6, 0 if sex == "M" else 1, skin if sex == "M" else cloth)
    tunic_bottom = h * (0.38 if sex == "M" else 0.08)
    _tube(buf, np.array([0, 0, tunic_bottom]), np.array([0, 0, h * 0.82]), 0.24 * scale, 0.17 * scale, 10, 1, cloth)
    for sx in (-1, 1):
        sh = np.array([sx * 0.19 * scale, 0, h * 0.8])
        hand = np.array([sx * 0.24 * scale, rng.uniform(-0.1, 0.15), h * 0.48])
        _tube(buf, sh, hand, 0.05 * scale, 0.04 * scale, 6, 1, cloth)
    head_c = np.array([0, 0, h * 0.91])
    # Head as a small UV sphere.
    lat, lon = 6, 10
    hv, hf = [], []
    rr = 0.105 * scale
    for i in range(lat + 1):
        th = math.pi * i / lat
        for j in range(lon):
            ph = 2 * math.pi * j / lon
            hv.append(head_c + rr * np.array([math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph) * 1.1, math.cos(th) * 1.15]))
    for i in range(lat):
        for j in range(lon):
            hf.append([i * lon + j, i * lon + (j + 1) % lon, (i + 1) * lon + (j + 1) % lon, (i + 1) * lon + j])
    buf.add(hv, hf, 0, skin)
    # Hair cap.
    cap = [head_c + np.array([0, 0.01, 0.03]) + (rr * 1.06) * np.array(
        [math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph) * 1.1, math.cos(th) * 1.15])
           for th in np.linspace(0, math.pi * 0.55, 4) for ph in np.linspace(0, 2 * math.pi, 10, endpoint=False)]
    capf = [[i * 10 + j, i * 10 + (j + 1) % 10, (i + 1) * 10 + (j + 1) % 10, (i + 1) * 10 + j] for i in range(3) for j in range(10)]
    buf.add(cap, capf, 2, hair)
    return buf.arrays()


def cow_old(seed):
    """Previous cattle, kept for before/after comparisons. Small dark-brown cattle (Iron Age cattle were small). Material 0 with vertex colour."""
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    col = [(0.18, 0.11, 0.07), (0.28, 0.18, 0.10), (0.12, 0.09, 0.07)][rng.integers(0, 3)]
    L, H = 1.7, 1.1
    # Body: an ellipsoid.
    lat, lon = 8, 12
    v, f = [], []
    for i in range(lat + 1):
        th = math.pi * i / lat
        for j in range(lon):
            ph = 2 * math.pi * j / lon
            v.append([L / 2 * math.cos(th), 0.30 * math.sin(th) * math.cos(ph), H * 0.72 + 0.30 * math.sin(th) * math.sin(ph)])
    for i in range(lat):
        for j in range(lon):
            f.append([i * lon + j, i * lon + (j + 1) % lon, (i + 1) * lon + (j + 1) % lon, (i + 1) * lon + j])
    buf.add(v, f, 0, col)
    for lx in (-0.6, 0.55):
        for ly in (-0.15, 0.15):
            _tube(buf, np.array([lx, ly, H * 0.62]), np.array([lx, ly, 0]), 0.07, 0.05, 6, 0, col)
    head_dir = rng.choice([-1, 1]) * 0 + 1
    _tube(buf, np.array([L / 2 - 0.05, 0, H * 0.85]), np.array([L / 2 + 0.45 * head_dir, 0, H * (0.55 if rng.uniform() < 0.6 else 0.95)]), 0.16, 0.10, 8, 0, col)
    _tube(buf, np.array([-L / 2, 0, H * 0.8]), np.array([-L / 2 - 0.05, 0, H * 0.3]), 0.03, 0.02, 4, 0, col)
    return buf.arrays()


def heather_tuft(seed):
    """A bundle of cut heather lying along local +X, for a first-year roof (no straw yet).

    Heather thatch (Iria, trabajo-tiempos-y-rendimientos.md §7.1 bis) is coarser and darker
    than straw: wiry grey-brown stems laid tips down the slope, crooked and of uneven length,
    with dark foliage and a little dry flower at the tips. Material 0 with vertex colour.
    """
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    stem_c = np.array([0.090, 0.076, 0.062])
    leaf_c = np.array([0.080, 0.078, 0.052])
    # Dry flower in cut heather is a rusty brown, not the mauve of the living plant (with a high
    # sun the old pinkish tone read as mauve on the roof).
    flower_c = np.array([0.155, 0.098, 0.068])
    lump = rng.uniform(0.0, 0.05)   # bundles sit unevenly: a lumpier surface than straw

    def strip(pts, w, c0, c1):
        verts, cols = [], []
        n = len(pts)
        for i, p in enumerate(pts):
            t = i / (n - 1)
            verts += [[p[0], p[1] - w, p[2]], [p[0], p[1] + w, p[2] + 0.003]]
            cc = c0 * (1 - t) + c1 * t
            cols += [cc, cc]
        faces = [[2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2] for i in range(n - 1)]
        buf.add(verts, faces, 0, np.array(cols))

    for _ in range(18):
        length = rng.uniform(0.30, 0.60)
        y0 = rng.uniform(-0.08, 0.08)
        tone = rng.uniform(0.6, 1.25)
        segs = 4
        pts = []
        y, z = y0, lump + rng.uniform(0.0, 0.04) + 0.012
        for s in range(segs + 1):
            x = length * s / segs
            pts.append([x, y, z])
            y += rng.normal(0, 0.018)            # crooked, wiry stems
            z += rng.normal(0, 0.012) - 0.004
        w = rng.uniform(0.004, 0.008)
        tip_c = flower_c if rng.uniform() < 0.22 else leaf_c
        strip(pts, w, stem_c * tone * 0.6, tip_c * tone)
        # Two or three side shoots near the tip: the bushy, uneven end that shows on the roof.
        for _k in range(rng.integers(2, 4)):
            j = rng.integers(2, segs + 1)
            p0 = np.array(pts[j])
            dl = rng.uniform(0.06, 0.14)
            d = np.array([dl, rng.normal(0, 0.06), rng.uniform(-0.01, 0.03)])
            sh = [p0, p0 + d * 0.5 + [0, rng.normal(0, 0.01), 0], p0 + d]
            c_tip = flower_c if rng.uniform() < 0.25 else leaf_c
            strip(sh, w * 0.7, stem_c * tone * 0.8, c_tip * tone * rng.uniform(0.8, 1.15))
    return buf.arrays()


def thatch_tuft(seed):
    """A bundle of straws lying along local +X (root at the origin, butts at +X).

    Thatch is laid in courses with the butt ends facing down the slope, so the visible
    surface is a field of cut stalk ends. Material 0 with vertex colour.
    """
    rng = np.random.default_rng(seed)
    buf = MeshBuf()
    for _ in range(26):
        length = rng.uniform(0.42, 0.58)
        y0 = rng.uniform(-0.06, 0.06)
        lift = rng.uniform(0.0, 0.035)
        droop = rng.uniform(0.0, 0.03)
        w = rng.uniform(0.0035, 0.006)
        spread = rng.normal(0, 0.02)
        verts = []
        segs = 2
        for s in range(segs + 1):
            t = s / segs
            x = length * t
            y = y0 + spread * t
            z = lift * (1 - t) + 0.012 - droop * t * t
            verts += [[x, y - w, z], [x, y + w, z + 0.002]]
        faces = [[2 * s, 2 * s + 1, 2 * s + 3, 2 * s + 2] for s in range(segs)]
        tone = rng.uniform(0.75, 1.2)
        weather = rng.uniform(0.0, 1.0)
        fresh = np.array([0.36, 0.29, 0.16])
        grey = np.array([0.20, 0.18, 0.15])
        c_root = (fresh * (1 - weather) + grey * weather) * tone * 0.55
        c_butt = (fresh * (1 - weather) + grey * weather) * tone
        cols = []
        for s in range(segs + 1):
            t = s / segs
            cc = c_root * (1 - t) + c_butt * t
            cols += [cc, cc]
        buf.add(verts, faces, 0, np.array(cols))
    return buf.arrays()
