"""The illustrated map of the comarca (decision 0054 §6): hand-drawn, crisp, with personality.

The director asked for a map in the spirit of the one in Kingdom Come: Deliverance II mixed with Total War
and Manor Lords: an illustration drawn by hand, sharp, whose detail changes with the scale, with clouds as
fog and names on ribbons. Nothing is copied from those games: the drawing, the clouds, the lettering and
the frame are our own, in a castro language (round huts with conical roofs, the parapet and the ditch of
the old castro, oak groves, heath, cattle and people at work, the river).

Two scales of the same world, from the same data (the land cover is a function of the place in metres,
so the woods keep their outline when you zoom):
  - comarca: 9.6 x 5.4 km around Castrolandín (the window of mapa.py, so the overlays of S22 still fit);
    castros drawn as miniatures larger than life, fog as a bank of clouds where nobody has been;
  - cerca: 1.92 x 1.08 km round the two castros; huts, fields, cattle and people, still larger than life.

Data: the relief and the water (MDT25 © IGN, CC BY 4.0, via mapa.py and cauce.py), the castro sites
(data/yacimientos.json) and the old castro's plan (docs/historia/castros/alto-do-castro.md: croa 50 x 40 m,
140 x 120 m in all, parapet from west to south by the north and east, high on the north, a ditch round
almost all of it, terraces to the west).
Reconstruction: the woods, heath, pastures and fields (a mosaic after the pollen of Alto do Castro and the
charcoal of Castrolandín), the paths (least walking time), the fog and everything alive.

  python3 tools/render/mapa_ilustrado.py --mdt /tmp/castro-datos   # -> docs/maquetas/menus/v5/ilus-*.jpg, ilus.json
"""
import argparse
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402
from PIL import Image, ImageDraw, ImageFilter  # noqa: E402

import acuarela  # noqa: E402
import mapa  # noqa: E402

DEST = mapa.DEST
W, H = 3200, 1800                         # 2x the 1600 x 900 screen
VIEWS = {
    # name: (x0, x1, y0, y1) in local metres, Castrolandín at 0, 0
    "comarca": (mapa.X0, mapa.X1, mapa.Y0, mapa.Y1),
    "cerca": (-1125.0, 1275.0, -1087.0, 263.0),
    # the person's own map (Comea, S9 «mapa»): the same land at her own scale, 2.6 x 1.46 km, just
    # what she walks (her castro, the old one, the spring, the fields, the wood), with her own fog
    "persona": (-1000.0, 1600.0, -1080.0, 382.5),
    # the neighbours (0060 §4; vecinos-de-castrolandin.md §2): the comarca window with the four castros of the
    # comarca drawn and the fog lifted round them and the paths to them (they are known: weddings, visits)
    "vecinos": (mapa.X0, mapa.X1, mapa.Y0, mapa.Y1),
}
# Neighbours drawn in the «vecinos» view: site id -> huts (by the population of §2, reconstruction), or 0 for a
# ruin (Sebil, «la peña»: P601). Castroloureiro (4.5 km N) and Castrovite (21 km ENE) fall outside the window:
# the mock-up marks them at the edge.
NEIGHBOURS = {"meira": 5, "xinzo": 4, "montesandeu": 4, "sebil": 0}
# The monuments of the ancients in the «vecinos» view (0068; diseno/monumentos.md §2.1, §10, P880, P895): seven signs,
# placed where the inventory puts them (Ameixeiras y Arca 2002a, 2002b; historia/megalitos-petroglifos-y-monolitos.md §3)
# on the IGN Nomenclátor places it names (WFS, 18-12-2026), so about ±0.5 km, never on a spot of their own:
#   circulos  Outeiro de Cartas and do Pereiriño, between Cardecide and Laxos: 1.0 km S
#   ciervos   Outeiro do Forno da Tella, A Ran station I (A Ran and its industrial estate): 2.0 km SW
#   ciervos_m the loose mounds of A Ran and Teaño, «not far from the petroglyphs»: 2.1-2.3 km WSW-SW (drawn by the rock)
#   alto      A Moma, between Chan do Castro and Zo: 3.3 km NE; Chan do Castro, 100 m from the castro of Arcos: 3.8 km NE
#   laguna    Eira o Lagoa dos Mouros, at the Lagoa de Zo: 3.4 km ENE (heard of: only the fog lifted to a veil)
#   oeste     Troáns (Pena de Arriba, Santa María): 3.7 km WSW; Estacas lies in the cloud (heard of)
#   piedra    Lapa de Gargantáns, 8 km SSW, outside the window and in the fog: not drawn
# known: 1 drawn in ink (P880), 2 only heard of (the mock-up's SVG puts the symbol), 3 in the fog.
# Slabs showing: only where the inventory says so, at the laguna (2002a: «algunos con losas a la vista»; Iria, §14.2).
# The mounds are drawn larger than life, like the castros, low and round under heath, one with a slab showing and none
# with a hole in the middle (that is the treasure hunters' mark, P880); the rocks as granite backs with the grooves.
SIGNS = {
    "circulos": {"known": 1, "pena": [(-168.0, -1008.0, "circulos")]},
    "ciervos": {"known": 1, "pena": [(-1740.0, -1080.0, "ciervos")]},
    "ciervos_m": {"known": 1, "mounds": [(-1932.0, -888.0, 1.0, False), (-2052.0, -1032.0, 0.8, False),
                                         (-1956.0, -1212.0, 0.9, False)]},
    "alto": {"known": 1, "mounds": [(2556.0, 2136.0, 1.15, False), (2592.0, 2616.0, 0.7, False), (2556.0, 2580.0, 0.7, False),
                                    (2628.0, 2592.0, 0.7, False), (2610.0, 2650.0, 0.65, False)]},
    "laguna": {"known": 2, "at": (3174.0, 1296.0)},
    "oeste": {"known": 2, "at": (-3180.0, -1920.0)},
}
# The laguna once someone has been there (`--laguna`, the sample of the Novedades note, P941): six mounds round a pond
# in the hollow, two with a slab showing; the pond and where each mound stands round it are reconstruction (the
# inventory gives three visible and three lost, next to a seasonal lake). Only a patch of that render goes to the mock-up.
LAGUNA_KNOWN = {"known": 1, "pond": (3174.0, 1296.0),
                "mounds": [(3174.0 + 150 * math.cos(a), 1296.0 + 115 * math.sin(a), sc, slab) for a, sc, slab in
                           ((0.3, 0.8, True), (1.25, 0.7, False), (2.2, 0.75, False), (3.1, 0.85, True), (4.1, 0.65, False),
                            (5.15, 0.7, False))]}
LAGUNA_PATCH = (1329 - 190, 234 - 150, 380, 300)     # screen x, y, w, h of the patch (1600 x 900)
JUNCO = (1150.0, 180.0)                  # «donde dicen que hay buen junco»: only heard of (example)
PAPER = np.array([0.90, 0.85, 0.73])
INK = (52, 36, 22)
WOOD = [(112, 128, 72), (98, 117, 62), (124, 136, 78), (90, 108, 58), (132, 140, 84)]
ALDER = [(80, 100, 62), (72, 94, 58), (88, 108, 66)]


# ---------------------------------------------------------------- noise in world coordinates
def _hash(ix, iy, seed):
    h = (ix.astype(np.int64) * 374761393 + iy.astype(np.int64) * 668265263 + seed * 2246822519) & 0xFFFFFFFF
    h = (h ^ (h >> 13)) * 1274126177 & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFF) / 32767.5 - 1.0


def wnoise(x, y, cell, seed):
    """Value noise in [-1, 1] on a lattice of `cell` metres: the same place gives the same value at any scale."""
    fx, fy = x / cell, y / cell
    ix, iy = np.floor(fx), np.floor(fy)
    tx, ty = fx - ix, fy - iy
    tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    a, b = _hash(ix, iy, seed), _hash(ix + 1, iy, seed)
    c, d = _hash(ix, iy + 1, seed), _hash(ix + 1, iy + 1, seed)
    return (a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty


def fbm(x, y, cell, seed, oct_=3):
    s, a, tot = 0.0, 1.0, 0.0
    for k in range(oct_):
        s = s + a * wnoise(x, y, cell / 2 ** k, seed + 17 * k)
        tot += a
        a *= 0.5
    return s / tot


# ---------------------------------------------------------------- shared world data (comarca grids)
class World:
    def __init__(self, mdt):
        self.far = np.load(os.path.join(mdt, "far.npy")).astype(float)
        self.segs = mapa.rivers(self.far)
        step = 24.0
        self.step = step
        cw, ch = int((mapa.X1 - mapa.X0) / step), int((mapa.Y1 - mapa.Y0) / step)
        self.cx = np.linspace(mapa.X0, mapa.X1, cw)
        self.cy = np.linspace(mapa.Y1, mapa.Y0, ch)
        zc = mapa.sample(self.far, *np.meshgrid(self.cx, self.cy))
        big = np.zeros((ch, cw))
        for p0, p1, acc in self.segs:
            if acc > 8:
                for t_ in np.linspace(0, 1, 6):
                    x, y = p0[0] + (p1[0] - p0[0]) * t_, p0[1] + (p1[1] - p0[1]) * t_
                    c, r = int((x - mapa.X0) / step), int((mapa.Y1 - y) / step)
                    if 0 <= r < ch and 0 <= c < cw:
                        big[r, c] = 1
        S = mapa.sites()
        self.A = (S["alto_do_castro"][1], S["alto_do_castro"][2])
        self.sites = S

        def cell(x, y):
            return int(np.clip((mapa.Y1 - y) / step, 0, ch - 1)), int(np.clip((x - mapa.X0) / step, 0, cw - 1))
        cC, cA = cell(0, 0), cell(*self.A)
        self.tC, prevC = mapa.walking_time(zc, step, [cC], 1 + 7 * big)
        self.prevC, self.cell = prevC, cell
        self.tA, prevA = mapa.walking_time(zc, step, [cA], 1 + 7 * big)
        self.prevA = prevA
        t = np.minimum(self.tC, self.tA)
        river_cells = np.argwhere(big > 0)
        rc = min(map(tuple, river_cells), key=lambda q: self.tC[q]) if len(river_cells) else cC
        zmax = np.unravel_index(np.argmax(np.where(self.tC < 70, zc, -1)), zc.shape)
        edge_ne = min(((r, cw - 1) for r in range(0, ch // 3)), key=lambda q: self.tA[q])
        edge_sw = min(((ch - 1, c) for c in range(0, cw // 2)), key=lambda q: self.tC[q])
        routes = [("C-A", mapa.trace(prevC, cA)), ("C-rio", mapa.trace(prevC, rc)), ("C-altos", mapa.trace(prevC, zmax)),
                  ("A-NE", mapa.trace(prevA, edge_ne)), ("C-SW", mapa.trace(prevC, edge_sw))]
        path_mask = np.zeros((ch, cw), bool)
        self.paths = []
        for name, cells in routes:
            for r, c in cells:
                path_mask[r, c] = True
            self.paths.append((name, np.array([(self.cx[c], self.cy[r]) for r, c in cells])))
        near_path = acuarela.blur(path_mask.astype(float), 5) > 0.03
        wide_path = acuarela.blur(path_mask.astype(float), 14) > 0.02
        grade = np.full(t.shape, 3.0)                                # same four grades as mapa.py (P430)
        grade[(t < 50) | (wide_path & (t < 150))] = 2
        grade[(t < 30) | (near_path & (t < 120))] = 1
        grade[self.tC < 14] = 0
        self.grade = acuarela.blur(grade, 2.5)
        self.t = t
        self.zc = zc

    def neighbours(self):
        """Paths from Castrolandín to the inhabited neighbours (and out north, towards Castroloureiro) and the
        knowledge grade they give: known round each castro and along its path (reconstruction)."""
        if hasattr(self, "_nb"):
            return self._nb
        ch, cw = self.t.shape
        mask = np.zeros((ch, cw), bool)
        paths = []
        ends = [(k, self.cell(*self.sites[k][1:])) for k, n in NEIGHBOURS.items() if n]
        cl = self.sites["castroloureiro"]
        ends.append(("castroloureiro", (0, int(np.clip((cl[1] - mapa.X0) / self.step, 0, cw - 1)))))
        for k, end in ends:
            cells = mapa.trace(self.prevC, end)
            for r, c in cells:
                mask[r, c] = True
            paths.append(("V-" + k, np.array([(self.cx[c], self.cy[r]) for r, c in cells])))
        # the collado's path goes on to the mounds of the high ground (monumentos.md §2.2: «el collado · por aquí se va a
        # los montículos del alto»): the old castro's way out to the north-east, by least walking time, drawn only from
        # where it leaves the path it shares (the same tree of walking times, so the shared part is the same cells).
        # The collado itself is on this path, 1.5-2 km ENE-NE of Castrolandín (P940): it leaves A-NE about 400 m from the
        # old castro and goes out of the «cerca» view by its east edge, 1.3 km E (the mock-up marks it there)
        ane = next(p for n_, p in self.paths if n_ == "A-NE")
        mx, my = SIGNS["alto"]["mounds"][0][:2]
        cells = mapa.trace(self.prevA, self.cell(mx, my))
        pts = np.array([(self.cx[c], self.cy[r]) for r, c in cells])
        k0 = 0
        while k0 + 1 < min(len(pts), len(ane)) and np.allclose(pts[k0 + 1], ane[k0 + 1]):
            k0 += 1
        for r, c in cells[k0:]:
            mask[r, c] = True
        paths.append(("V-alto", pts[k0:]))
        gx, gy = np.meshgrid(self.cx, self.cy)
        vg = np.full((ch, cw), 3.0)
        for k, n in NEIGHBOURS.items():
            d = np.hypot(gx - self.sites[k][1], gy - self.sites[k][2])
            near_ = (1.0 if n else 1.6) + 2.0 * np.clip((d - 380) / 820, 0, 1)
            vg = np.minimum(vg, near_)
        for s in SIGNS.values():                               # known signs: the ground round them; heard of: a veil
            for q in s.get("mounds", []) + s.get("pena", []) + ([s["at"]] if "at" in s else []):
                d = np.hypot(gx - q[0], gy - q[1])
                near_ = (1.0 + 2.0 * np.clip((d - 220) / 520, 0, 1)) if s["known"] == 1 else \
                    (1.85 + 1.15 * np.clip((d - 320) / 520, 0, 1))
                vg = np.minimum(vg, near_)
        along = acuarela.blur(mask.astype(float), 6) > 0.03
        vg[along] = np.minimum(vg[along], 1.4)
        self._nb = (paths, acuarela.blur(np.minimum(self.grade, vg), 2.5))
        return self._nb

    def person_grade(self):
        """Comea's own knowledge (an example for the mock-up, not the core): what she has walked lately
        (to the old castro, down to the spring, to the fields, into the oak wood for firewood, out to the
        pasture) is seen; a few hundred metres round it, known; one place only heard of; the rest, cloud.
        Same four grades as the comarca (P430), on the 24 m grid."""
        cAx, cAy = self.A
        rio = self.paths[1][1]
        tracks = [self.paths[0][1], rio, np.array([(0.0, 0.0), (-60.0, 260.0), (-20.0, 420.0)]),
                  np.array([(0.0, 0.0), (140.0, 90.0), (260.0, 60.0)]), np.array([(cAx, cAy), (cAx - 260.0, cAy + 40.0)])]
        gx, gy = np.meshgrid(self.cx, self.cy)
        d = np.full(gx.shape, 1e9)
        for tr in tracks:
            for (x0, y0), (x1, y1) in zip(tr[:-1], tr[1:]):
                vx, vy = x1 - x0, y1 - y0
                L2 = vx * vx + vy * vy + 1e-9
                t = np.clip(((gx - x0) * vx + (gy - y0) * vy) / L2, 0, 1)
                d = np.minimum(d, np.hypot(gx - x0 - t * vx, gy - y0 - t * vy))
        g = np.clip((d - 120) / 230, 0, 3)
        dj = np.hypot(gx - JUNCO[0], gy - JUNCO[1])
        g = np.minimum(g, 2.05 + np.clip((dj - 120) / 260, 0, 1))
        return acuarela.blur(g, 2.0)

    def grid(self, arr, x, y):
        """Bilinear sample of a comarca grid (24 m) at world points."""
        fc = (x - mapa.X0) / self.step
        fr = (mapa.Y1 - y) / self.step
        r0 = np.clip(np.floor(fr).astype(int), 0, arr.shape[0] - 2)
        c0 = np.clip(np.floor(fc).astype(int), 0, arr.shape[1] - 2)
        a, b = np.clip(fr - r0, 0, 1), np.clip(fc - c0, 0, 1)
        return (arr[r0, c0] * (1 - a) * (1 - b) + arr[r0 + 1, c0] * a * (1 - b) + arr[r0, c0 + 1] * (1 - a) * b
                + arr[r0 + 1, c0 + 1] * a * b)


# ---------------------------------------------------------------- sprites
def crown_sprite(r, col, seed, alder=False):
    """A tree crown seen from above and a little from the south: lobed, lit from the upper left, inked."""
    k = 4
    R = r * k
    size = int(R * 2.9)
    im = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    rng = np.random.default_rng(seed)
    cx = cy = size / 2
    ang = np.linspace(0, 2 * math.pi, 64, endpoint=False)
    lobes = 5 + int(rng.integers(0, 3)) if not alder else 7
    ph = rng.uniform(0, 6.3)
    rad = R * (1 + 0.10 * np.sin(lobes * ang + ph) + 0.05 * np.sin(3 * ang + 2 * ph))
    poly = [(cx + rr * math.cos(a), cy + rr * math.sin(a) * 0.92) for rr, a in zip(rad, ang)]
    # cast shadow, lower right
    sh = [(x + R * 0.32, y + R * 0.38) for x, y in poly]
    d.polygon(sh, fill=(40, 46, 26, 95))
    d.polygon(poly, fill=col + (255,))
    # shade: the lower right half darker, a lit patch upper left
    dark = tuple(int(c * 0.72) for c in col)
    shade = [(cx + rr * 0.98 * math.cos(a), cy + rr * 0.9 * math.sin(a)) for rr, a in zip(rad, ang) if -0.6 < a < 2.6]
    shade += [(cx + R * 0.15, cy + R * 0.2)]
    d.polygon(shade, fill=dark + (255,))
    lit = tuple(min(255, int(c * 1.16 + 10)) for c in col)
    d.ellipse([cx - R * 0.62, cy - R * 0.66, cx + R * 0.05, cy - R * 0.02], fill=lit + (255,))
    d.line(poly + [poly[0]], fill=INK + (255,), width=int(k * 1.15))
    # a few inner leaf ticks
    for _ in range(3):
        a = rng.uniform(-2.6, 0.5)
        x0, y0 = cx + R * 0.45 * math.cos(a), cy + R * 0.45 * math.sin(a)
        d.arc([x0 - R * 0.28, y0 - R * 0.28, x0 + R * 0.28, y0 + R * 0.28], 20, 120, fill=INK + (150,), width=int(k * 0.8))
    return im.resize((size // k, size // k), Image.LANCZOS)


CLOUD = np.array([216, 215, 206]) / 255          # the paper-grey of the cloud bank
CLOUD_INK = np.array([56, 58, 64]) / 255


def _erosion_depth(m, n):
    """How many erosion steps each pixel of mask m survives (city and chessboard alternated, so the
    result is close to an octagonal distance), up to n. Outside the image the mask goes on."""
    d = np.zeros(m.shape, float)
    cur = m.copy()
    for i in range(n):
        d += cur
        e = cur.copy()
        e[1:] &= cur[:-1]
        e[:-1] &= cur[1:]
        e[:, 1:] &= cur[:, :-1]
        e[:, :-1] &= cur[:, 1:]
        if i % 2:
            e[1:, 1:] &= cur[:-1, :-1]
            e[:-1, :-1] &= cur[1:, 1:]
            e[1:, :-1] &= cur[:-1, 1:]
            e[:-1, 1:] &= cur[1:, :-1]
        cur = e
        if not cur.any():
            break
    return d


def spiral_sprite(r, hand, seed):
    """A curl of ink (our own drawing, after the spirals carved on castro stones): a disc of cloud
    paper and an inked spiral of about two turns that thins towards its eye. Outer end at angle 0."""
    k = 4
    R = r * k
    S = int(R * 2.6)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = S / 2
    rng = np.random.default_rng(seed)
    fill = tuple(int(v * 255) for v in CLOUD) + (255,)
    d.ellipse([c - R, c - R, c + R, c + R], fill=fill)
    turns = 2.1 + rng.uniform(-0.15, 0.2)
    th = np.linspace(0, turns * 2 * math.pi, 220)
    rho = R * (1 - th / (turns * 2 * math.pi) * 0.86) ** 1.15
    pts = [(c + p_ * math.cos(hand * t_), c + p_ * math.sin(hand * t_)) for p_, t_ in zip(rho, th)]
    ink = tuple(int(v * 255) for v in CLOUD_INK) + (255,)
    for i in range(len(pts) - 1):
        w = k * (3.0 - 1.9 * i / len(pts))
        d.line([pts[i], pts[i + 1]], fill=ink, width=max(1, int(round(w))))
    # a little shade in the lower half of the curl, hatched
    for j in range(-5, 6):
        x_ = c + j * R * 0.15
        d.line([(x_, c + R * 0.35), (x_ + R * 0.12, c + R * 0.78)], fill=ink[:3] + (70,), width=max(1, int(k * 0.7)))
    return im.resize((S // k, S // k), Image.LANCZOS)


def ink_clouds(img, cloud, strata=None, wobble=(10, 26), inner=0.0):
    """The fog where nobody has been, as a bank of layered clouds drawn in ink, flat like an engraving:
    a smooth field (the depth inside the bank, wobbled by noise) gives three strata; the edge of each
    stratum is scalloped by flat arcs set along it, some of them rolled into a spiral curl (our own motif,
    after the spirals carved on castro stones); the lower side of each scallop is hatched with horizontal
    lines, and the bank casts a soft shadow on the map. Flat, not shaded like buns.
    strata: (level px, cell, radius range, tone) of each layer; wobble: noise (px) on the depth field,
    larger so the inner layers break into islands on a big bank; inner: noise (px) that grows with the
    depth, so the inner layers are puffs and not lines parallel to the edge (mapa_noroeste.py)."""
    s = 6
    h_, w_ = H // s, W // s
    small = np.asarray(Image.fromarray((cloud * 255).astype(np.uint8)).resize((w_, h_), Image.BILINEAR)) > 127
    f = (_erosion_depth(small, 90) - _erosion_depth(~small, 30)).astype(float)
    f = acuarela.blur(f, 3.5) * s
    f = np.asarray(Image.fromarray(f.astype(np.float32), "F").resize((W, H), Image.BICUBIC)).astype(float)
    f = f + wobble[0] * acuarela.noise(H, W, 140, 61) + wobble[1] * acuarela.noise(H, W, 460, 62)
    if inner:
        fi = f + inner * np.clip(f / 160, 0, 1) * (0.7 * acuarela.noise(H, W, 320, 63) + 0.3 * acuarela.noise(H, W, 110, 64))
        f = np.where(f > 40, np.maximum(fi, 40), f)              # puffs inside, never a hole in the bank
    fy, fx = np.gradient(f)
    gm = np.hypot(fx, fy) + 1e-6
    yy = np.arange(H)[:, None] * np.ones((1, W))
    xx = np.ones((H, 1)) * np.arange(W)[None, :]
    hatch = np.clip(1.15 - np.abs((yy % 6) - 3.0), 0, 1)
    arr = np.asarray(img).astype(float) / 255
    rgb = arr[..., :3]
    crng = np.random.default_rng(65)
    curls = []
    first = True
    if strata is None:
        strata = ((-18.0, 64, (24, 44), 0.0), (70.0, 80, (20, 36), 0.02), (170.0, 96, (16, 30), 0.035),
                  (300.0, 110, (16, 28), 0.045))
    for L, cell, rr, tone in strata:
        F = (f - L) / gm                                       # signed distance (px) to the stratum's base line
        # scallops: flat discs set along the line, a little inside, so each bulges out as an arc
        for cy0 in range(0, H, cell):
            for cx0 in range(0, W, cell):
                ox, oy = int(crng.integers(0, cell // 2)), int(crng.integers(0, cell // 2))
                blk = (slice(cy0 + oy // 2, min(H, cy0 + cell)), slice(cx0 + ox // 2, min(W, cx0 + cell)))
                sc = np.abs(F[blk])
                if sc.size == 0:
                    continue
                j = np.unravel_index(np.argmin(sc), sc.shape)
                py, px = j[0] + blk[0].start, j[1] + blk[1].start
                if abs(F[py, px]) > 1.5:
                    continue
                r = crng.uniform(*rr)
                nx_, ny_ = -fx[py, px] / gm[py, px], -fy[py, px] / gm[py, px]
                cx_, cy_ = px - nx_ * r * 0.42, py - ny_ * r * 0.42
                y0_, y1_ = max(0, int(cy_ - r - 2)), min(H, int(cy_ + r + 3))
                x0_, x1_ = max(0, int(cx_ - r - 2)), min(W, int(cx_ + r + 3))
                if y0_ >= y1_ or x0_ >= x1_:
                    continue
                dd = r - np.hypot(xx[y0_:y1_, x0_:x1_] - cx_, yy[y0_:y1_, x0_:x1_] - cy_)
                F[y0_:y1_, x0_:x1_] = np.maximum(F[y0_:y1_, x0_:x1_], dd)
                if crng.random() < (0.16 if first else 0.10) and ny_ > -0.3:
                    curls.append((cx_, cy_, r * 0.72, 1 if crng.random() < 0.5 else -1))
        alpha = np.clip(F + 0.5, 0, 1)
        if first:                                              # the bank's shadow on the map, down and right
            sh = np.zeros((H, W))
            sh[16:, 12:] = alpha[:-16, :-12]
            sh = acuarela.blur(sh, 12) * (1 - alpha) * 0.30
            rgb *= (1 - sh)[..., None]
        # this stratum: flat paper-grey, hatched along the inside of its lower edge
        Fy, Fx = np.gradient(F)
        down = np.clip(-Fy / (np.hypot(Fx, Fy) + 1e-6) * 1.5, 0, 1)
        band = np.clip(1 - F / 15, 0, 1) * (F > 0) * down
        body = np.broadcast_to(CLOUD * (1 + tone), (H, W, 3))
        body = body * (1 - 0.45 * (band * hatch)[..., None]) * (1 - 0.05 * band[..., None])
        rgb[:] = rgb * (1 - alpha[..., None]) + body * alpha[..., None]
        wl = 3.0 if first else 2.2
        a_ = np.clip(wl / 2 + 0.5 - np.abs(F), 0, 1)
        rgb[:] = rgb * (1 - a_[..., None]) + CLOUD_INK * a_[..., None]
        first = False
    out = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8))
    cache = {}
    for cx_, cy_, r, hand in curls:
        key = (int(r), hand)
        if key not in cache:
            cache[key] = spiral_sprite(key[0], hand, key[0] * 7)
        rot = cache[key].rotate(float(crng.uniform(0, 360)), resample=Image.BICUBIC)
        out.alpha_composite(rot, (int(cx_ - rot.width / 2), int(cy_ - rot.height / 2)))
    return out


# ---------------------------------------------------------------- drawing helpers
def chaikin(p, n=3):
    p = np.asarray(p, float)
    for _ in range(n):
        if len(p) < 3:
            return p
        a, b = p[:-1], p[1:]
        mid = np.empty((len(a) * 2, 2))
        mid[0::2] = 0.75 * a + 0.25 * b
        mid[1::2] = 0.25 * a + 0.75 * b
        p = np.vstack([p[:1], mid, p[-1:]])
    return p


def thick(d, pts, w, fill):
    pts = [tuple(map(float, q)) for q in pts]
    if len(pts) < 2:
        return
    d.line(pts, fill=fill, width=max(1, int(round(w))), joint="curve")
    r = w / 2
    for q in (pts[0], pts[-1]):
        d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=fill)


def river_chains(segs):
    """Join the drainage segments into smooth polylines (from each source or confluence downstream)."""
    key = lambda p: (round(p[0], 1), round(p[1], 1))  # noqa: E731
    down, acc, ups = {}, {}, {}
    for p0, p1, a in segs:
        k0, k1 = key(p0), key(p1)
        down[k0] = k1
        acc[k0] = a
        ups.setdefault(k1, []).append(k0)
    starts = [k for k in down if len(ups.get(k, [])) != 1]
    chains = []
    for s in starts:
        pts, accs, k = [s], [acc[s]], s
        while k in down:
            k = down[k]
            pts.append(k)
            accs.append(acc.get(k, accs[-1]))
            if len(ups.get(k, [])) != 1:
                break
        chains.append((np.array(pts), np.array(accs)))
    return chains


# ---------------------------------------------------------------- the old castro and the new one
def hut(d, x, y, r, roof=(196, 170, 112), wall=(214, 196, 160), done=True, k=1.0):
    """A round hut seen from the south and above: wall as a short drum, roof a cone with straw strokes."""
    lw = max(1, int(round(1.3 * k)))
    h = r * 0.55
    d.ellipse([x - r, y - r * 0.38 + h * 0.2, x + r, y + r * 0.38 + h * 0.2], fill=(70, 56, 36))       # ground shadow
    d.rectangle([x - r, y - h, x + r, y], fill=wall)
    d.ellipse([x - r, y - r * 0.36, x + r, y + r * 0.36], fill=wall, outline=INK, width=lw)
    d.line([(x - r, y - h), (x - r, y)], fill=INK, width=lw)
    d.line([(x + r, y - h), (x + r, y)], fill=INK, width=lw)
    if not done:                                    # the second hut: posts and rafters, no cover yet
        for a in np.linspace(math.pi * 1.05, math.pi * 1.95, 5):
            d.line([(x + r * math.cos(a), y - h + r * 0.3 * math.sin(a)), (x, y - h - r * 1.15)], fill=INK, width=lw)
        return
    apex = (x, y - h - r * 1.25)
    base = [(x + r * 1.12 * math.cos(a), y - h + r * 0.42 * math.sin(a)) for a in np.linspace(0, math.pi, 12)]
    d.polygon([apex] + base[::-1] + [base[-1]], fill=roof)
    darker = tuple(int(c * 0.78) for c in roof)
    d.polygon([apex] + [q for q in base if q[0] >= x], fill=darker)
    for q in base[1:-1:2]:
        d.line([apex, q], fill=tuple(int(c * 0.6) for c in roof), width=max(1, lw - 1))
    d.line([base[0], apex, base[-1]], fill=INK, width=lw)
    d.arc([x - r * 1.12, y - h - r * 0.42, x + r * 1.12, y - h + r * 0.42], 0, 180, fill=INK, width=lw)
    d.ellipse([apex[0] - r * 0.18, apex[1] - r * 0.12, apex[0] + r * 0.18, apex[1] + r * 0.14], fill=darker, outline=INK)


def monticulo(d, x, y, r, rng, slab=False):
    """A mound of the ancients (P880): low and round, heath and gorse on it, its foot hachured; with `slab`, the edge
    of a cover slab showing at the top. Never a hole in the middle (that is the modern treasure hunters' mark)."""
    h = 0.42 * r
    top = [(x + t * r, y - h * (1 - t * t) ** 0.7) for t in np.linspace(-1, 1, 17)]
    foot = [(x + t * r, y + 0.22 * r * math.sqrt(max(0.0, 1 - t * t))) for t in np.linspace(1, -1, 13)]
    d.ellipse([x - r * 0.9 + 0.25 * r, y - 0.12 * r, x + r * 1.05 + 0.25 * r, y + 0.42 * r], fill=(96, 80, 58))   # its shadow
    d.polygon(top + foot, fill=(180, 158, 116))
    d.polygon([q for q in top if q[0] >= x] + [q for q in foot if q[0] >= x], fill=(140, 118, 86))   # away from the light
    d.line(top + foot + [top[0]], fill=INK, width=2)
    for t in np.linspace(-0.8, 0.8, 5):                          # hachures down the slope
        x0_, y0_ = x + t * r, y - h * (1 - t * t) ** 0.7
        d.line([(x0_, y0_ + 1), (x0_ + t * r * 0.18, y0_ + h * 0.45)], fill=INK, width=1)
    for _ in range(int(r * 0.9)):                                # heather and gorse tufts
        t = rng.uniform(-0.75, 0.75)
        tx, ty = x + t * r, y - h * (1 - t * t) ** 0.7 + rng.uniform(0.5, 0.45 * h)
        col = (104, 74, 88) if rng.random() < 0.6 else (88, 100, 56)
        d.line([(tx, ty), (tx + rng.uniform(-1, 1), ty - 1.8)], fill=col, width=1)
    if slab:
        sx, sy = x - 0.18 * r, y - h * 0.92
        d.polygon([(sx - 0.28 * r, sy + 0.5), (sx + 0.22 * r, sy - 0.9), (sx + 0.3 * r, sy + 1.6), (sx - 0.22 * r, sy + 2.4)],
                  fill=(190, 184, 168), outline=INK)


def pena(d, x, y, k, motif, rng):
    """A granite back with its grooves drawn by hand (P880): círculos, concentric rings with a small hollow in the middle;
    ciervos, a file of deer, stags and hinds, with a ring beside them (A Ran, station I: about 12 deer and 4 rings)."""
    w, h = 27 * k, 10 * k
    pts = []
    for a in np.linspace(0, 2 * math.pi, 28, endpoint=False):
        rr = 1 + 0.08 * math.sin(3 * a + 1.3) + 0.05 * math.sin(5 * a)
        pts.append((x + w * rr * math.cos(a), y + h * rr * math.sin(a) * (0.75 if math.sin(a) > 0 else 1)))
    d.polygon([(px_ + 2.5 * k, py_ + 2.5 * k) for px_, py_ in pts], fill=(112, 100, 80))      # its shadow on the heath
    d.polygon(pts, fill=(184, 180, 166))
    d.polygon([q for q in pts if q[1] > y + 0.2 * h], fill=(160, 156, 140))
    d.line(pts + [pts[0]], fill=INK, width=max(1, int(1.6 * k)))
    d.arc([x - w * 0.8, y - h * 0.9, x + w * 0.3, y + h * 0.2], 200, 300, fill=(222, 218, 206), width=1)
    groove = (64, 56, 46)
    if motif == "circulos":
        for cx_, cy_, n in ((-0.5, -0.1, 3), (0.05, 0.15, 4), (0.55, -0.15, 2), (-0.1, -0.45, 2)):
            X, Y = x + cx_ * w, y + cy_ * h
            for j in range(1, n + 1):
                rr = 1.6 * j * k
                d.ellipse([X - rr, Y - rr * 0.8, X + rr, Y + rr * 0.8], outline=groove, width=1)
            d.ellipse([X - 0.8, Y - 0.8, X + 0.8, Y + 0.8], fill=groove)
    else:
        for i, cx_ in enumerate(np.linspace(-0.62, 0.3, 5)):         # the file of deer, walking right
            X, Y = x + cx_ * w, y + 0.05 * h + (i % 2) * 0.6
            s = 2.6 * k
            d.line([(X - s, Y), (X + s, Y)], fill=groove, width=1)                         # back
            d.line([(X - s, Y), (X - s - 0.3, Y + 1.8 * s * 0.6), (X - s + 1.2, Y), (X - s + 0.9, Y + 1.8 * s * 0.6)], fill=groove, width=1)
            d.line([(X + s, Y), (X + s + 0.3, Y + 1.8 * s * 0.6)], fill=groove, width=1)
            d.line([(X + s, Y), (X + s + 1.2, Y - 1.6 * s * 0.7)], fill=groove, width=1)    # neck and head
            if i % 2 == 0:                                                                  # a stag: antlers
                d.line([(X + s + 1.2, Y - 1.1 * s), (X + s - 0.4, Y - 2.0 * s), (X + s + 0.6, Y - 1.5 * s)], fill=groove, width=1)
        X, Y = x + 0.68 * w, y - 0.05 * h
        for j in (1, 2):
            rr = 1.6 * j * k
            d.ellipse([X - rr, Y - rr * 0.8, X + rr, Y + rr * 0.8], outline=groove, width=1)


def smoke(d, x, y, s, k=1.0):
    pts = [(x + s * 0.18 * math.sin(t * 2.2), y - s * t) for t in np.linspace(0, 1.4, 16)]
    d.line(pts, fill=(96, 92, 86), width=max(1, int(1.4 * k)), joint="curve")
    pts = [(x + s * 0.12 + s * 0.16 * math.sin(t * 2.0 + 1), y - s * 0.3 - s * t) for t in np.linspace(0, 1.0, 12)]
    d.line(pts, fill=(130, 124, 116), width=max(1, int(1.0 * k)), joint="curve")


def cow(d, x, y, s, col=(104, 72, 46), face=1):
    lw = max(1, int(s * 0.12))
    d.ellipse([x - s, y - s * 0.45, x + s, y + s * 0.35], fill=col, outline=INK, width=lw)
    for dx in (-0.7, -0.4, 0.45, 0.75):
        d.line([(x + dx * s, y + s * 0.2), (x + dx * s, y + s * 0.75)], fill=INK, width=lw)
    hx = x + face * s * 1.15
    d.ellipse([hx - s * 0.32, y - s * 0.62, hx + s * 0.32, y - s * 0.02], fill=col, outline=INK, width=lw)
    d.line([(hx - s * 0.3, y - s * 0.6), (hx - s * 0.55, y - s * 0.85)], fill=(230, 220, 196), width=lw)
    d.line([(hx + s * 0.3, y - s * 0.6), (hx + s * 0.55, y - s * 0.85)], fill=(230, 220, 196), width=lw)


def person(d, x, y, s, cloth=(150, 92, 60), load=None, tool=None):
    """A figure about 2.2 s tall standing at (x, y) (its feet)."""
    lw = max(1, int(s * 0.14))
    d.polygon([(x - s * 0.42, y), (x + s * 0.42, y), (x + s * 0.2, y - s * 1.45), (x - s * 0.2, y - s * 1.45)], fill=cloth, outline=INK)
    d.ellipse([x - s * 0.24, y - s * 2.0, x + s * 0.24, y - s * 1.5], fill=(214, 176, 140), outline=INK, width=lw)
    if load == "brezo":
        d.polygon([(x + s * 0.1, y - s * 0.6), (x + s * 0.55, y - s * 0.6), (x + s * 0.6, y - s * 2.6), (x + s * 0.0, y - s * 2.5)],
                  fill=(118, 86, 92), outline=INK)
    if tool == "vara":
        d.line([(x - s * 0.55, y + s * 0.1), (x - s * 0.35, y - s * 2.3)], fill=INK, width=lw)
    if tool == "laya":
        d.line([(x + s * 0.3, y - s * 1.2), (x + s * 0.9, y + s * 0.1)], fill=INK, width=lw)
        d.polygon([(x + s * 0.8, y + s * 0.05), (x + s * 1.05, y + s * 0.05), (x + s * 1.0, y + s * 0.35)], fill=INK)


# ---------------------------------------------------------------- one view
def render(world, name, seed=0, patch=False, skip=(), as_image=False):
    """Draw one view. `skip` leaves out drawn layers ("caminos", "rios", "senales") for the map's layer filter (0072, 2nd
    round): everything else is drawn exactly the same (the trees still leave the rides and the banks open), and
    with `as_image` the image is returned instead of saved, so mapa_capas.py can cut the difference out as a patch."""
    x0, x1, y0, y1 = VIEWS[name]
    mpp = (x1 - x0) / W                                         # metres per pixel
    near = name in ("cerca", "persona")
    k = 1.6 if near else 1.0                                     # line weight
    E = 3.4 if not near else 2.5                                 # castros larger than life: layout
    Hs = 8.5 if not near else 15.0                               # and huts (radius in pixels)

    def P(x, y):
        return (x - x0) / mpp, (y1 - y) / mpp

    xs = x0 + (np.arange(W) + 0.5) * mpp
    ys = y1 - (np.arange(H) + 0.5) * mpp
    gx, gy = np.meshgrid(xs, ys)
    z = mapa.sample(world.far, gx, gy)
    z = acuarela.blur(z, 12 / mpp if near else 3)
    dzy, dzx = np.gradient(z, mpp)
    az, alt = math.radians(315), math.radians(40)
    exag = 1.0 if near else 1.6
    nx, ny = -dzx * exag, dzy * exag
    shade = (math.sin(alt) + math.cos(alt) * (-nx * math.sin(az) + ny * math.cos(az))) / np.sqrt(1 + nx ** 2 + ny ** 2)
    shade = np.clip(shade, 0, 1)
    slope = np.hypot(dzx, dzy)
    rel = z - acuarela.blur(z, 500 / mpp)                       # height over the surroundings (ridges +)
    t = world.grid(world.t, gx, gy)
    tC = world.grid(world.tC, gx, gy)
    tA = world.grid(world.tA, gx, gy)
    vec = name == "vecinos"
    g = world.grid(world.grade if name != "persona" else world.person_grade(), gx, gy)
    if vec:
        g = np.minimum(g, world.grid(world.neighbours()[1], gx, gy))
        if patch:                                               # the clouds stay exactly as in the base view: only the
            gb = np.minimum(world.grid(world.grade, gx, gy), world.grid(world.nb_base, gx, gy))   # veil lifts
            g = np.where(gb + fbm(gx, gy, 600, 41) * 0.35 > 2.35, gb, g)
    dA = np.hypot(gx - world.A[0], gy - world.A[1])
    dC = np.hypot(gx, gy)

    # ---- land cover (reconstruction): woods, heath, pasture, worn ground
    n1 = fbm(gx, gy, 700, 11)
    n2 = fbm(gx, gy, 160, 12)
    # cut and grazed round the castros: wide round the old one (centuries of fields and grazing), only a
    # small clearing round the new one in its first year (it was oak wood with heath, as its charcoal says)
    open_near = np.maximum(np.clip((9 - tA) / 4, 0, 1), np.clip((3.2 - tC) / 1.4, 0, 1))
    open_near = np.maximum(open_near, np.clip((36 * E - np.hypot(gx, gy)) / (8 * E), 0, 1))   # room for the miniatures
    if vec:                                                     # the neighbours' own clearings and fields
        for k_, n_ in NEIGHBOURS.items():
            if n_:
                dn = np.hypot(gx - world.sites[k_][1], gy - world.sites[k_][2])
                open_near = np.maximum(open_near, np.clip((60 * E - dn) / (14 * E), 0, 1))
        for s in SIGNS.values():                                # the signs stand in open heath, not under the oaks
            if s["known"] == 1:
                for q in s.get("mounds", []) + s.get("pena", []) + ([s["pond"]] if "pond" in s else []):
                    dn = np.hypot(gx - q[0], gy - q[1])
                    open_near = np.maximum(open_near, np.clip((26 * E - dn) / (8 * E), 0, 1))
    wood =0.18 + 0.55 * n1 + 0.30 * n2 - 0.012 * np.clip(rel, 0, 60) + 0.6 * np.clip(slope - 0.12, 0, 0.3) - 1.1 * open_near
    wood_m = wood > 0.12
    # grazed grass only within reach of the herds (the old castro's centuries of grazing, the new one's first
    # year), heath and gorse on the rest of the open ground, as the pollen under the old parapet says
    grazed = (tA + 2.5 * n2 < 12) | (tC + 2.5 * n2 < 6) | (rel + 14 * n2 < -12)       # and the wet valley floors
    heath_m = (~wood_m) & ((rel + 18 * n2 > 6) | (n1 + 0.4 * n2 > 0.25) | ~grazed) & (t > 5)
    worn = (dC < 20 * E) | (np.hypot(gx - world.A[0] + 12 * E, gy - world.A[1]) < 42 * E)                       # trodden round the huts (drawn at scale E)
    base = np.empty((H, W, 3))
    base[:] = np.array([0.74, 0.74, 0.50])                     # pasture
    base[heath_m] = np.array([0.66, 0.58, 0.48])
    base[wood_m] = np.array([0.60, 0.64, 0.44])                # floor under the woods (mostly hidden)
    base[worn] = np.array([0.78, 0.70, 0.54])
    tint = 0.03 * fbm(gx, gy, 90, 13)[..., None]
    col = base * (1 + tint) * (0.66 + 0.46 * shade[..., None])
    # paper underneath, a touch of grain
    col = col * 0.92 + PAPER * 0.08
    col *= (1 + 0.035 * acuarela.noise(H, W, 3, 14))[..., None]
    img = Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8)).convert("RGBA")
    d = ImageDraw.Draw(img)
    rng = np.random.default_rng(100 + seed)

    # ---- hachures on steep open slopes, drawn downhill
    step_h = 26 if not near else 34
    for py in range(0, H, step_h):
        for px_ in range(0, W, step_h):
            jx, jy = px_ + rng.uniform(0, step_h), py + rng.uniform(0, step_h)
            ix, iy = int(jx) % W, int(jy) % H
            s_ = slope[iy, ix] * (1 if near else 1.0)
            if wood_m[iy, ix] or s_ < (0.16 if not near else 0.2) or worn[iy, ix]:
                continue
            gxv, gyv = dzx[iy, ix], -dzy[iy, ix]
            n_ = math.hypot(gxv, gyv) + 1e-9
            L = (5 + 10 * min(s_, 0.5)) * (1.4 if near else 1)
            d.line([(jx, jy), (jx - gxv / n_ * L, jy - gyv / n_ * L)], fill=(92, 70, 46, 150), width=1)

    # ---- fields (reconstruction): the old castro's, and the few sown last autumn at Castrolandín
    fields = []
    frng = np.random.default_rng(7)
    centres = [(world.A[0], world.A[1], 75 * E + 20, 75 * E + 260, 16), (0.0, 0.0, 30 * E + 30, 30 * E + 150, 5)]
    if vec:
        centres += [(world.sites[k_][1], world.sites[k_][2], 40 * E + 20, 40 * E + 220, n_) for k_, n_ in NEIGHBOURS.items() if n_]
    for cx0, cy0, rmin, rmax, n in centres:
        tries = 0
        while n > 0 and tries < 400:
            tries += 1
            a = frng.uniform(0, 2 * math.pi)
            r = frng.uniform(rmin, rmax)
            fx, fy = cx0 + r * math.cos(a), cy0 + r * math.sin(a)
            ip, jp = P(fx, fy)
            if not (0 <= ip < W and 0 <= jp < H):
                continue
            ii, jj = int(jp), int(ip)
            if slope[ii, jj] > 0.16 or any(math.hypot(fx - f[0], fy - f[1]) < 70 for f in fields):
                continue
            ang = math.atan2(dzy[ii, jj], dzx[ii, jj]) + math.pi / 2     # long side along the contour
            fields.append((fx, fy, ang, frng.uniform(55, 95), frng.uniform(26, 40), frng.integers(0, 3)))
            n -= 1
    FCOL = [(196, 186, 104), (178, 168, 92), (172, 148, 104)]          # green-gold cereal, greener, fallow
    field_polys = []
    for fx, fy, ang, L, Wd, kind in fields:
        ca, sa = math.cos(ang), math.sin(ang)
        corners = []
        for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            wx = fx + u * L / 2 * ca - v * Wd / 2 * sa + frng.normal(0, 3)
            wy = fy + u * L / 2 * sa + v * Wd / 2 * ca + frng.normal(0, 3)
            corners.append(P(wx, wy))
        d.polygon(corners, fill=FCOL[kind])
        field_polys.append(corners)
        # furrows along the long side
        for f in np.linspace(-0.4, 0.4, 7 if near else 4):
            a0 = P(fx - L / 2 * ca * 0.92 - f * Wd * sa, fy - L / 2 * sa * 0.92 + f * Wd * ca)
            a1 = P(fx + L / 2 * ca * 0.92 - f * Wd * sa, fy + L / 2 * sa * 0.92 + f * Wd * ca)
            d.line([a0, a1], fill=(128, 104, 60), width=1)
        d.line(corners + [corners[0]], fill=INK, width=max(1, int(1.2 * k)))

    # ---- water
    chains = river_chains(world.segs)
    wpx = (lambda a: (2.0 + 2.6 * math.log10(1 + a)) / mpp * (1.0 if near else 1.0)) if near else \
        (lambda a: 1.6 + 4.6 * math.log10(1 + a) ** 1.3)
    pix_chains = []
    for pts, accs in chains:
        p = chaikin([P(*q) for q in pts], 3)
        a = np.interp(np.linspace(0, 1, len(p)), np.linspace(0, 1, len(accs)), accs)
        pix_chains.append((p, a))
    draw_water = "rios" not in skip
    for p, a in (pix_chains if draw_water else []):           # ink banks, then the water on top
        for i in range(0, len(p) - 1, 2):
            thick(d, p[i:i + 3], wpx(a[i]) + 2.6 * k, INK + (255,))
    for p, a in (pix_chains if draw_water else []):
        for i in range(0, len(p) - 1, 2):
            thick(d, p[i:i + 3], wpx(a[i]), (118, 150, 160, 255))
    for p, a in (pix_chains if draw_water else []):           # a light ripple line on the wider water
        if a.max() > 20:
            q = [tuple(v) for v, aa in zip(p, a) if aa > 20]
            if len(q) > 3:
                d.line(q, fill=(176, 198, 200, 255), width=max(1, int(k)), joint="curve")

    # ---- paths: pale worn earth between inked edges
    path_polys = []
    # Alto do Castro's gate: where the path from Castrolandín crosses the drawn parapet ring (70 x 56 site
    # metres, scaled by E). Its entrance is not published [SIN VERIFICAR] (alto-do-castro.md), so the map only
    # leaves a discreet gap there, in the parapet and the ditch (Iria, 17-12); the other path to the old castro
    # is led to the same gap instead of crossing the bank.
    ax_, ay_ = world.A

    def ring_r(q):
        return math.hypot((q[0] - ax_) / (E * 70), (q[1] - ay_) / (E * 56))

    gate = 0.0
    for pname, pts in world.paths:
        if pname == "C-A":
            rr = np.array([ring_r(q) for q in pts])
            i_ = next(i for i in range(len(rr) - 1) if (rr[i] - 1) * (rr[i + 1] - 1) <= 0)
            gate = math.atan2((pts[i_][1] - ay_) / (E * 56), (pts[i_][0] - ax_) / (E * 70))

    def gate_pt(rr):
        return (ax_ + rr * E * 70 * math.cos(gate), ay_ + rr * E * 56 * math.sin(gate))
    paths_drawn = []
    for pname, pts in world.paths + (world.neighbours()[0] if vec else []):
        if pname == "A-NE":                                    # starts in the castro: out through the gate
            rr = np.array([ring_r(q) for q in pts])
            k0 = int(np.argmax(rr >= 1.3))
            pts = np.vstack([[gate_pt(0.6), gate_pt(1.0), gate_pt(1.3)], pts[k0:]])
        paths_drawn.append((pname, pts))
    for i, (pname, pts) in enumerate(paths_drawn):
        p = mapa.wobble(np.array([P(*q) for q in pts]), 2.0 * k, 40 + i)
        path_polys.append([tuple(map(float, q)) for q in p])
        main = pname in ("C-A", "C-rio")
        w_ = (5.5 if main else 4.0) * k
        if pname in ("A-NE", "C-SW") or pname.startswith("V-"):   # known only by hearsay beyond a point; to the neighbours
            w_ *= 0.85
        if "caminos" in skip:
            continue
        thick(d, p, w_ + 2.4 * k, (78, 56, 34, 255))
        thick(d, p, w_, (228, 214, 180, 255))

    # ---- heath: tufts of heather and gorse
    sp = 9 if not near else 13
    yy, xx = np.mgrid[0:H:sp, 0:W:sp]
    jx = xx + rng.uniform(0, sp, xx.shape)
    jy = yy + rng.uniform(0, sp, yy.shape)
    # every random draw made up front, one per place, so two views of the same window (comarca, vecinos) share
    # their heath, grass, bushes and trees wherever nothing else differs
    hu = rng.random((jx.size, 3))
    for i_h, (px_, py_) in enumerate(zip(jx.ravel(), jy.ravel())):
        ix, iy = int(px_) % W, int(py_) % H
        if not heath_m[iy, ix] or worn[iy, ix] or hu[i_h, 0] < 0.35:
            continue
        s_ = (2.2 if not near else 3.6) * (0.8 + 0.4 * hu[i_h, 1])
        c_ = (128, 84, 104) if hu[i_h, 2] < 0.55 else (150, 132, 62)    # heather (purple) or gorse (yellow-green)
        d.ellipse([px_ - s_, py_ - s_ * 0.7, px_ + s_, py_ + s_ * 0.5], fill=c_)
        d.arc([px_ - s_, py_ - s_ * 0.9, px_ + s_, py_ + s_ * 0.6], 190, 350, fill=INK + (200,), width=1)
    # pasture: a few grass ticks
    sp2 = 22 if not near else 18
    pu = rng.random((H // sp2 + 1, W // sp2 + 1, 3))
    for py_ in range(0, H, sp2):
        for px_ in range(0, W, sp2):
            u_ = pu[py_ // sp2, px_ // sp2]
            jx_, jy_ = px_ + u_[0] * sp2, py_ + u_[1] * sp2
            ix, iy = int(jx_) % W, int(jy_) % H
            if wood_m[iy, ix] or heath_m[iy, ix] or worn[iy, ix] or u_[2] < 0.4:
                continue
            for dx in (-1.6, 0, 1.6):
                d.line([(jx_ + dx * k, jy_), (jx_ + dx * 1.6 * k, jy_ - 3.5 * k)], fill=(96, 108, 58, 200), width=1)

    # pasture is never a lawn: gorse and broom bushes, thicker towards the wood edges
    edge_w = acuarela.blur(wood_m.astype(float), 40 if near else 14)
    sp4 = 30 if near else 16
    bu = rng.random((H // sp4 + 1, W // sp4 + 1, 5))
    for py_ in range(0, H, sp4):
        for px_ in range(0, W, sp4):
            u_ = bu[py_ // sp4, px_ // sp4]
            jx_, jy_ = px_ + u_[0] * sp4, py_ + u_[1] * sp4
            ix, iy = int(jx_) % W, int(jy_) % H
            if wood_m[iy, ix] or worn[iy, ix] or g[iy, ix] > 2.6:
                continue
            p_ = (0.10 + 0.9 * edge_w[iy, ix]) * (0.55 if heath_m[iy, ix] else 1) * (1 - 0.8 * open_near[iy, ix] * (dA[iy, ix] < 160))
            if u_[2] > p_:
                continue
            s_ = (4.2 if near else 2.4) * (0.7 + 0.6 * u_[3])
            c_ = (104, 112, 56) if u_[4] < 0.6 else (138, 130, 58)       # gorse, broom
            d.ellipse([jx_ - s_ + 1.5, jy_ - s_ * 0.5 + 1.5, jx_ + s_ + 1.5, jy_ + s_ * 0.6 + 1.5], fill=(60, 62, 34))
            d.ellipse([jx_ - s_, jy_ - s_ * 0.75, jx_ + s_, jy_ + s_ * 0.5], fill=c_, outline=INK, width=1)

    # ---- trees: crowns on a jittered grid in metres, drawn from the back (north) to the front
    sprites = {}
    r_px = (7.0, 10.0) if not near else (11.0, 17.0)
    spacing = (28.0 if not near else 10.0)
    cells = int((x1 - x0) / spacing), int((y1 - y0) / spacing)
    trng = np.random.default_rng(31 if not near else 32)
    tx = x0 + (np.arange(cells[0])[None, :] + trng.uniform(0, 1, (cells[1], cells[0]))) * spacing
    ty = y1 - (np.arange(cells[1])[:, None] + trng.uniform(0, 1, (cells[1], cells[0]))) * spacing
    tx, ty = tx.ravel(), ty.ravel()
    tu = trng.random((tx.size, 5))
    ip = ((tx - x0) / mpp).astype(int).clip(0, W - 1)
    jp = ((y1 - ty) / mpp).astype(int).clip(0, H - 1)
    river_px = np.zeros((H, W), bool)
    rimg = Image.new("L", (W, H), 0)
    rd = ImageDraw.Draw(rimg)
    for p, a in pix_chains:
        if a.max() > 1.5:
            rd.line([tuple(v) for v in p], fill=255, width=int((22 if near else 10) * (1 if near else 1)))
    river_px = (np.asarray(rimg) > 0) & ~worn
    fimg = Image.new("L", (W, H), 0)
    fd = ImageDraw.Draw(fimg)
    for poly in field_polys:
        fd.polygon(poly, fill=255)
    for poly in path_polys:                                    # a path is a ride through the wood
        fd.line(poly, fill=255, width=int(12 * k))
    for p, a in pix_chains:                                    # and the water shows through the canopy
        if a.max() > 3:
            fd.line([tuple(v) for v in p], fill=255, width=int(5 * k))
    field_px = np.asarray(fimg.filter(ImageFilter.MaxFilter(9))) > 0
    keep = []
    for i_, (a_, b_) in enumerate(zip(ip, jp)):
        if g[b_, a_] > 2.6 or field_px[b_, a_]:               # under the clouds, or a field: no tree
            continue
        if wood_m[b_, a_]:
            keep.append((i_, False))
        elif river_px[b_, a_] and tu[i_, 0] < 0.55:      # alders along the streams
            keep.append((i_, True))
        elif not worn[b_, a_] and tu[i_, 1] < (0.012 if not near else 0.004) * (0.5 if heath_m[b_, a_] else 1):
            keep.append((i_, False))                          # a lone oak in the open
    keep.sort(key=lambda q: jp[q[0]])
    for i_, alder in keep:
        r = (r_px[0] + (r_px[1] - r_px[0]) * tu[i_, 2]) * (0.8 if alder else 1)
        pal = ALDER if alder else WOOD
        ci = int(tu[i_, 3] * len(pal))
        key = (int(r * 2), ci, alder, int(tu[i_, 4] * 4))
        if key not in sprites:
            sprites[key] = crown_sprite(key[0] / 2, pal[ci], hash(key) & 0xFFFF, alder)
        sp_ = sprites[key]
        img.alpha_composite(sp_, (int(ip[i_] - sp_.width / 2), int(jp[i_] - sp_.height / 2)))
    d = ImageDraw.Draw(img)

    # ---- the two castros (larger than life: E for the layout, Hs for the huts)

    def L(cx0, cy0, dx, dy):
        return P(cx0 + dx * E, cy0 + dy * E)
    ax, ay = world.A
    # Alto do Castro (plan of its excavation): 120 x 140 m in all (N-S x E-W); a ditch round almost all of
    # it; a parapet from west to south by the north and the east (higher on the north); the croa,
    # 50 x 40 m, and two terraces stepping down to the west, of
    # 35 and 20 m, the gentle slope it grew over. Site metres from the middle of the whole, x east.
    # The ditch round almost all of it: a gap of some 30 degrees at the gate (where the path comes in).
    ditch = [L(ax, ay, 75 * math.cos(a), 61 * math.sin(a)) for a in np.linspace(gate + math.radians(15), gate + math.radians(345), 60)]
    thick(d, ditch, (7 if near else 4.5) * k, (70, 56, 40, 255))
    thick(d, ditch, (3.4 if near else 2.0) * k, (126, 112, 92, 255))
    # The parapet runs from west to south the long way, by the north and the east (three quarters of
    # the ring), higher and broader on the north, the side that looks to Castrolandin; the south-west is
    # open (terraces to the west, the scarp to the south). Drawn in short runs so its width can grow.
    angs = np.linspace(math.radians(272), math.radians(172 + 360), 64)

    def near_gate(a, deg):
        return abs((a - gate + math.pi) % (2 * math.pi) - math.pi) < math.radians(deg)
    ring = [L(ax, ay, 70 * math.cos(a), 56 * math.sin(a)) for a in angs]
    north = [1.0 + 0.8 * max(0.0, math.sin(a)) ** 1.5 for a in angs]
    for base_w, col in (((12 if near else 6) * k, (132, 104, 70, 255)), ((5 if near else 2.6) * k, (170, 146, 104, 255))):
        for i in range(len(ring) - 1):
            if near_gate(angs[i], 3.0) or near_gate(angs[i + 1], 3.0):   # a discreet gap where the path comes in
                continue
            thick(d, ring[i:i + 2], base_w * 0.5 * (north[i] + north[i + 1]), col)
    for a in np.linspace(math.radians(276), math.radians(170 + 360), 26 if near else 16):     # hachures down the outer face
        if near_gate(a, 9.0):
            continue
        f = 1.0 + 0.8 * max(0.0, math.sin(a)) ** 1.5
        p0 = L(ax, ay, (70 + 1.5 * f) * math.cos(a), (56 + 1.5 * f) * math.sin(a))
        p1 = L(ax, ay, (70 + 6 * f) * math.cos(a), (56 + 5 * f) * math.sin(a))
        d.line([p0, p1], fill=INK, width=max(1, int(k)))

    # The croa on the east, and two terraces stepping down to the west as crescents wrapped round its
    # west side (upper 35 m, lower 20 m wide): each one a tread a shade darker than the one above and an
    # inked scarp with hachures down its outer (west) edge, so they read as steps and not as rings.
    CX, CRX, CRY = 28.0, 26.0, 21.0                              # croa, 52 x 42 m drawn (50 x 40 m)
    steps = [(CRX + 35 + 20, CRY + 27, (172, 154, 112)),        # lower terrace, outer edge
             (CRX + 35, CRY + 17, (184, 164, 122)),             # upper terrace, outer edge
             (CRX, CRY, (198, 178, 138))]                       # croa
    def edge(rx, ry, a):                                         # west half; the ends run into the croa
        w = max(0.0, -math.cos(a)) ** 0.6
        return L(ax, ay, CX + rx * math.cos(a), math.sin(a) * (CRY + (ry - CRY) * w))
    for rx, ry, fill in steps:                                   # treads, from the bottom up
        if rx > CRX:
            d.polygon([edge(rx, ry, a) for a in np.linspace(math.pi / 2, 1.5 * math.pi, 60)], fill=fill)
        else:
            d.polygon([L(ax, ay, CX + rx * math.cos(a), ry * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 60)], fill=fill)
    for rx, ry, _ in steps[:2]:                                  # scarps on the downhill (west) side
        d.line([edge(rx, ry, a) for a in np.linspace(math.radians(96), math.radians(264), 50)],
               fill=INK, width=max(1, int(1.6 * k)), joint="curve")
        for a in np.linspace(math.radians(112), math.radians(248), 15 if near else 7):
            f = abs(math.cos(a))                                 # longer hachures facing due west
            p0 = edge(rx, ry, a)
            p1 = edge(rx + 2 + 4 * f, ry + 2 + 4 * f, a)
            d.line([p0, p1], fill=INK, width=max(1, int(k)))
    for a in np.linspace(math.radians(120), math.radians(240), 9 if near else 5):   # croa's own west edge
        p0 = L(ax, ay, CX + CRX * math.cos(a), CRY * math.sin(a))
        p1 = L(ax, ay, CX + (CRX + 4) * math.cos(a), (CRY + 3) * math.sin(a))
        d.line([p0, p1], fill=INK, width=max(1, int(k)))
    croa = [L(ax, ay, CX + CRX * math.cos(a), CRY * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 40)]
    d.line(croa + [croa[0]], fill=INK, width=max(1, int(1.1 * k)))
    # houses: five on the croa, two on the upper terrace, one on the lower (reconstruction)
    huts_A = [(20, 8), (37, 10), (16, -8), (33, -7), (46, 1), (-14, 14), (-18, -12), (-46, 2)]
    for hx, hy in sorted(huts_A, key=lambda q: -q[1]):
        X, Y = L(ax, ay, hx, hy)
        hut(d, X, Y, Hs, k=k)
    for hx, hy in ((20, 8), (33, -7), (-14, 14)):
        X, Y = L(ax, ay, hx, hy)
        smoke(d, X, Y - Hs * 2.0, Hs * 2.2, k)
    # Castrolandín, year 1: one hut, a second with posts and rafters, three lean-to shelters, a round fold
    fold = [P(28 * E + 9 * E * math.cos(a), 14 * E + 9 * E * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 40)]
    d.line(fold + [fold[0]], fill=INK, width=max(1, int(1.6 * k)))
    for a in np.linspace(0, 2 * math.pi, 22 if near else 12, endpoint=False):
        q = P(28 * E + 9 * E * math.cos(a), 14 * E + 9 * E * math.sin(a))
        d.line([q, (q[0], q[1] - 3.5 * k)], fill=INK, width=max(1, int(k)))
    for sx, sy in ((-14, 10), (-20, -2), (-6, 20)):             # shelters: a ridge and two slopes of heath
        X, Y = P(sx * E, sy * E)
        s_ = Hs * 0.9
        d.polygon([(X - s_, Y - s_ * 0.15), (X - s_ * 0.8, Y - s_ * 0.75), (X + s_ * 0.8, Y - s_ * 0.75), (X + s_, Y - s_ * 0.15)],
                  fill=(120, 92, 86), outline=INK)                              # the sloping heather roof
        d.polygon([(X - s_, Y - s_ * 0.15), (X + s_, Y - s_ * 0.15), (X + s_ * 0.9, Y + s_ * 0.12), (X - s_ * 0.9, Y + s_ * 0.12)],
                  fill=(70, 52, 40), outline=INK)                               # the dark open mouth
        for f in (-0.5, 0, 0.5):
            d.line([(X + f * s_ * 0.8, Y - s_ * 0.72), (X + f * s_, Y - s_ * 0.2)], fill=(84, 60, 50), width=1)
    hut(d, *P(-2 * E, 2 * E), Hs, roof=(124, 98, 90), k=k)            # heather roof the first year
    hut(d, *P(12 * E, -6 * E), Hs, done=False, k=k)
    X, Y = P(-2 * E, 2 * E)
    smoke(d, X, Y - Hs * 2.0, Hs * 2.2, k)

    # ---- the neighbours (vecinos view): unexcavated castros, so a plain ring for the bank (every castro of the
    # inventory has one; its line here is not theirs) and a few huts with smoke; Sebil, «la peña», a ruin: the bank
    # broken and grassed over, no huts, no smoke. All reconstruction, larger than life like the others.
    if vec:
        nrng = np.random.default_rng(77)
        for k_, n_ in NEIGHBOURS.items():
            nx_, ny_ = world.sites[k_][1], world.sites[k_][2]
            ring_n = [(a, L(nx_, ny_, 44 * math.cos(a), 36 * math.sin(a))) for a in np.linspace(0, 2 * math.pi, 49)]
            if not n_:
                for i in range(0, 48, 3):                          # the bank in broken runs, grassed
                    if nrng.random() < 0.35:
                        continue
                    seg = [q for _, q in ring_n[i:i + 3]]
                    thick(d, seg, 7.0 * k, INK + (255,))
                    thick(d, seg, 4.6 * k, (128, 124, 100, 255))
                    thick(d, seg, 1.8 * k, (150, 152, 112, 255))
                for bx, by, br in ((-6, 4, 6.0), (5, -2, 7.5), (14, 8, 4.5), (-14, -8, 4.0)):   # the bare rock of the peak
                    X, Y = L(nx_, ny_, bx, by)
                    d.ellipse([X - br, Y - br * 0.7, X + br, Y + br * 0.7], fill=(168, 164, 150), outline=INK, width=max(1, int(1.2 * k)))
                    d.arc([X - br * 0.7, Y - br * 0.5, X + br * 0.5, Y + br * 0.2], 200, 320, fill=(220, 216, 204), width=1)
                for j in range(9):                                 # fallen stones
                    a = nrng.uniform(0, 2 * math.pi)
                    X, Y = L(nx_, ny_, 50 * math.cos(a) + nrng.normal(0, 4), 42 * math.sin(a) + nrng.normal(0, 4))
                    d.ellipse([X - 2.2, Y - 1.6, X + 2.2, Y + 1.6], fill=(176, 170, 152), outline=INK)
                continue
            seg = [q for _, q in ring_n]
            d.polygon(seg, fill=(196, 176, 136))                   # the trodden ground inside
            thick(d, seg + [seg[0]], 9.0 * k, INK + (255,))
            thick(d, seg + [seg[0]], 6.6 * k, (132, 104, 70, 255))
            thick(d, seg + [seg[0]], 2.8 * k, (176, 152, 108, 255))
            for a, q in ring_n[::4]:                               # hachures down the outer face
                p1 = L(nx_, ny_, 50 * math.cos(a), 41 * math.sin(a))
                d.line([q, p1], fill=INK, width=max(1, int(k)))
            spots = [(-20, 8), (2, 16), (20, 4), (-12, -12), (12, -14), (-2, 0)][:n_]
            for j, (hx, hy) in enumerate(sorted(spots, key=lambda q: -q[1])):
                X, Y = L(nx_, ny_, hx, hy)
                hut(d, X, Y, Hs * 0.9, k=k)
            for hx, hy in spots[:2]:                               # smoke a touch heavier: it is how you see them
                X, Y = L(nx_, ny_, hx, hy)
                s_ = Hs * 2.6
                pts = [(X + s_ * 0.18 * math.sin(t * 2.2), Y - Hs * 1.8 - s_ * t) for t in np.linspace(0, 1.4, 16)]
                d.line(pts, fill=(238, 232, 218), width=int(5 * k), joint="curve")     # a pale body, then the ink
                d.line(pts, fill=(88, 84, 78), width=max(1, int(1.6 * k)), joint="curve")

    # ---- the monuments of the ancients that your people know (SIGNS): ink and wash, no glow, no aura
    if vec and "senales" not in skip:
        srng = np.random.default_rng(68)
        for s in SIGNS.values():
            if s["known"] != 1:
                continue
            if "pond" in s:                                       # a pond in the hollow, its water still there in spring
                X, Y = P(*s["pond"])
                rx, ry = 30 * k, 19 * k
                d.ellipse([X - rx - 3, Y - ry - 3, X + rx + 3, Y + ry + 3], fill=(150, 140, 96))      # wet margin, rushes
                d.ellipse([X - rx, Y - ry, X + rx, Y + ry], fill=(118, 150, 160), outline=INK, width=2)
                d.arc([X - rx * 0.6, Y - ry * 0.5, X + rx * 0.5, Y + ry * 0.3], 200, 330, fill=(176, 198, 200), width=1)
                for j in range(14):
                    a = srng.uniform(0, 2 * math.pi)
                    tx, ty = X + (rx + 2) * math.cos(a), Y + (ry + 2) * math.sin(a)
                    d.line([(tx, ty), (tx + srng.uniform(-1, 1), ty - 4)], fill=(72, 86, 46), width=1)
            for mx_, my_, sc, slab in s.get("mounds", []):
                X, Y = P(mx_, my_)
                monticulo(d, X, Y, 16.5 * sc * k, srng, slab)
            for px0, py0, motif in s.get("pena", []):
                X, Y = P(px0, py0)
                pena(d, X, Y, 1.0 * k, motif, srng)

    # ---- life where it was seen lately: cattle, herders, people carrying heather, at work in the fields
    lrng = np.random.default_rng(55)
    s_c = 3.2 if not near else 11.0
    herds = [(140, 90, 7), (-160, -120, 5), (world.A[0] + 210, world.A[1] + 20, 6)]
    if vec:
        herds += [(world.sites[k_][1] + 260, world.sites[k_][2] - 90, 4) for k_, n_ in NEIGHBOURS.items() if n_]
    for hx, hy, n in herds:
        for i in range(n):
            X, Y = P(hx + lrng.normal(0, 22), hy + lrng.normal(0, 16))
            cow(d, X, Y, s_c, col=[(104, 72, 46), (78, 56, 40), (128, 92, 60)][i % 3], face=1 if lrng.random() < 0.5 else -1)
        X, Y = P(hx + 30, hy - 18)
        if near:
            person(d, X, Y, 8.5, cloth=(110, 96, 70), tool="vara")
    if near:
        for (fx, fy, ang, Lf, Wd, kind) in fields[:6]:
            if kind != 2:
                X, Y = P(fx + 8, fy)
                person(d, X, Y, 8.5, cloth=(150, 96, 62), tool="laya")
        for q in (0.35, 0.55):                              # carrying heather down from the high ground
            pts = world.paths[2][1]
            X, Y = P(*pts[int(len(pts) * q)])
            person(d, X + 14, Y, 9.0, cloth=(160, 104, 70), load="brezo")
        for ox, oy in ((10, -2), (-10, 12), (0, 8)):
            X, Y = P(ox * E, oy * E)
            person(d, X, Y, 8.5, cloth=[(150, 96, 62), (118, 104, 78), (170, 120, 84)][int(lrng.integers(0, 3))])
        for ox, oy in ((-30, 0), (28, 2), (-12, -24)):
            X, Y = L(ax, ay, ox, oy)
            person(d, X, Y + 14, 8.5, cloth=(140, 100, 70))

    # ---- what is only heard of: a pale veil; what nobody has seen: a bank of clouds
    arr = np.asarray(img).astype(float) / 255
    veil = np.clip((g - 1.45) * 2.2, 0, 1) * 0.5
    veil = acuarela.blur(veil, 6)
    arr[..., :3] = arr[..., :3] * (1 - veil[..., None]) + PAPER * veil[..., None]
    img = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    rag = fbm(gx, gy, 600, 41) * 0.35
    cloud = (g + rag) > 2.35
    if cloud.any():
        img = ink_clouds(img, cloud)
    # paper grain over all, so ink and clouds sit on the same sheet
    arr = np.asarray(img).astype(float) / 255
    arr[..., :3] *= (1 + 0.04 * acuarela.noise(H, W, 2, 90) + 0.03 * acuarela.noise(H, W, 40, 91))[..., None]
    out = Image.fromarray((np.clip(arr[..., :3], 0, 1) * 255).astype(np.uint8))
    out = out.filter(ImageFilter.UnsharpMask(radius=1.2, percent=60, threshold=2))
    if as_image:
        return out
    path = os.path.join(DEST, f"ilus-{name}.jpg")
    if patch:                                                 # only the patch round the laguna (P941 sample)
        x_, y_, w_, h_ = LAGUNA_PATCH
        path = os.path.join(DEST, "ilus-laguna-conocida.jpg")
        out = out.crop((2 * x_, 2 * y_, 2 * (x_ + w_), 2 * (y_ + h_)))
    out.save(path, quality=86)
    print(path, f"{len(keep)} trees, {len(fields)} fields, woods {wood_m.mean():.0%}, heath {heath_m.mean():.0%}")

    def S(x, y):                                               # world -> 1600 x 900 screen
        a, b = P(x, y)
        return [round(a / 2, 1), round(b / 2, 1)]
    if name == "persona":
        def V(x, y):
            a, b = P(x, y)
            return [round(a / W * 1300, 1), round(b / H * 731.25 - 25.6, 1)]
        rio = world.paths[1][1][-1]
        cA = world.paths[0][1]
        return {"vista": "svg 1300 x 680", "castrolandin": V(0, 0), "alto_do_castro": V(*world.A), "fuente": V(*rio),
                "aqui": V(*cA[int(len(cA) * 0.62)]), "junco": V(*JUNCO), "pasto": V(140, 90), "robles": V(-40, 420),
                "andergus": V(*cA[int(len(cA) * 0.55)]), "altos": V(*world.paths[2][1][-1]),
                "campos_viejo": [V(f[0], f[1]) for f in fields if math.hypot(f[0] - world.A[0], f[1] - world.A[1]) < 420][:6],
                "campos_nuevo": [V(f[0], f[1]) for f in fields if math.hypot(f[0], f[1]) < 300][:4]}
    return {"castrolandin": S(0, 0), "alto_do_castro": S(*world.A),
            "castros": {k_: S(v[1], v[2]) for k_, v in world.sites.items() if x0 < v[1] < x1 and y0 < v[2] < y1},
            "m_por_px_pantalla": round(mpp * 2, 3)}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mdt", required=True, help="folder with far.npy (MDT25 grid, as cauce.py)")
    ap.add_argument("--solo", default="comarca,cerca")
    ap.add_argument("--laguna", action="store_true", help="also the patch of the vecinos view with the laguna known (P941)")
    a = ap.parse_args(argv)
    world = World(a.mdt)
    out = {}
    for name in a.solo.split(","):
        out[name] = render(world, name)
    if a.laguna:
        world.nb_base = world.neighbours()[1]
        SIGNS["laguna"] = LAGUNA_KNOWN
        world.__dict__.pop("_nb", None)
        render(world, "vecinos", patch=True)
    p = os.path.join(DEST, "ilus.json")
    old = json.load(open(p)) if os.path.exists(p) else {}
    old.update(out)
    json.dump(old, open(p, "w"), ensure_ascii=False, indent=1)
    print(json.dumps(out, ensure_ascii=False))


if __name__ == "__main__":
    main(sys.argv[1:])
