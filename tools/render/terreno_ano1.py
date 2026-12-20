"""The year-1 relief of Castrolandin as numpy grids, for the place table and the ground and plant rules.

Reads what the repository already has (no download): the heightmap of the Unreal level
(game/Content/Terreno/castrolandin_1009.png, IGN MDT05, 2 m) plus the year-1 difference
(castrolandin_1009_ano1.png, tools/unreal/relieve_ano1.py) and the river lines of the IGN base map
(castrolandin_1009_huellas.png, value 2). The orthophoto is NOT read: R2 of Iria (water and shape only).
The far cells (beyond the 2 km crop) come from the MDT25 grid of the comarca (comarca_a.png).

Frame: local metres of tools/render/geo.py, x east, y north, origin at the centre of the croa.
Unreal: X = x * 100, Y = -y * 100 (cm). Standard library and numpy only.
"""
from __future__ import annotations

import heapq
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "unreal"))
sys.path.insert(0, HERE)
import relieve_ano1 as ra  # noqa: E402
import relieve_castrolandin as rc  # noqa: E402
import geo  # noqa: E402
import planta  # noqa: E402

STEP = 2.0
COL0, ROW0 = ra.CROA_COL, ra.CROA_ROW
TERRAIN = os.path.join(ROOT, "game", "Content", "Terreno")


class Grid:
    """A square grid of the crop at `step` metres: h (m), slope (rise/run), aspect (deg from north,
    the way the slope faces), river (bool), and x, y of every cell centre."""

    def __init__(self, step=8.0):
        v = ra.load_base()
        _, _, d = rc.read_png16(ra.OUT + ".png")
        h2 = ra.heights_m((v + np.array(d, dtype=np.int64) - 32768).astype(float))
        river2 = ra.read_png8(ra.MASK) == 2
        k = int(round(step / STEP))
        n2 = h2.shape[0]
        n = (n2 - 1) // k
        self.k, self.step, self.n = k, step, n
        h = h2[:n * k, :n * k].reshape(n, k, n, k).mean(axis=(1, 3))
        self.h = h
        self.river = river2[:n * k, :n * k].reshape(n, k, n, k).any(axis=(1, 3))
        cols, rows = np.meshgrid(np.arange(n), np.arange(n))
        self.x = ((cols + 0.5) * k - 0.5 - COL0) * STEP
        self.y = (ROW0 - ((rows + 0.5) * k - 0.5)) * STEP
        gy, gx = np.gradient(h, step)          # rows go south: gy is d/d(south)
        self.slope = np.hypot(gx, gy)
        # aspect: direction the ground faces (downhill), degrees from north clockwise
        self.aspect = (np.degrees(np.arctan2(-gx, gy)) + 360.0) % 360.0
        self.h2 = h2
        self.n2 = n2

    def cell(self, x, y):
        c = int(round((x / STEP + COL0 + 0.5) / self.k - 0.5))
        r = int(round(((ROW0 - y / STEP) + 0.5) / self.k - 0.5))
        return r, c

    def inside(self, x, y):
        r, c = self.cell(x, y)
        return 0 <= r < self.n and 0 <= c < self.n

    def z(self, x, y):
        """Height of the 2 m year-1 grid (bilinear) at local metres."""
        fc, fr = x / STEP + COL0, ROW0 - y / STEP
        c0, r0 = int(math.floor(fc)), int(math.floor(fr))
        c0, r0 = min(max(c0, 0), self.n2 - 2), min(max(r0, 0), self.n2 - 2)
        tc, tr = fc - c0, fr - r0
        a = self.h2
        return float((a[r0, c0] * (1 - tc) + a[r0, c0 + 1] * tc) * (1 - tr)
                     + (a[r0 + 1, c0] * (1 - tc) + a[r0 + 1, c0 + 1] * tc) * tr)

    def flow_accumulation(self):
        """Upslope area of every cell (m2), D8 on the grid, cells sorted from high to low."""
        n, h = self.n, self.h
        order = np.argsort(-h, axis=None)
        acc = np.full(n * n, self.step ** 2)
        hf = h.ravel()
        offs = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]
        for idx in order:
            r, c = divmod(int(idx), n)
            best, target = 0.0, -1
            for dr, dc in offs:
                rr, cc = r + dr, c + dc
                if 0 <= rr < n and 0 <= cc < n:
                    drop = (hf[idx] - hf[rr * n + cc]) / math.hypot(dr, dc)
                    if drop > best:
                        best, target = drop, rr * n + cc
            if target >= 0:
                acc[target] += acc[idx]
        return acc.reshape(n, n)

    def wetness(self):
        """Topographic wetness index ln(a / tan b) (a: upslope area per unit contour width)."""
        a = self.flow_accumulation() / self.step
        return np.log(a / np.maximum(self.slope, 0.01))


def croa_ring():
    return ra.ring_local()


def point_in_poly(x, y, poly):
    inside = np.zeros(np.shape(x), bool)
    for a, b in zip(poly, np.roll(poly, -1, axis=0)):
        if a[1] != b[1]:
            cross = ((a[1] > y) != (b[1] > y)) & (x < a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]))
            inside ^= cross
    return inside


class FarGrid:
    """MDT25 of the comarca (comarca_a.png, 25 m) for the sites beyond the crop."""

    def __init__(self):
        with open(os.path.join(TERRAIN, "comarca.json"), encoding="utf-8") as f:
            meta = json.load(f)
        g = meta["grids"]["a"]
        enc = meta["encoding"]
        _, _, rows = rc.read_png16(os.path.join(TERRAIN, g["file"]))
        self.h = np.array(rows, float) / enc["z_step_per_m"] - enc["z_offset_m"]
        self.step, self.x0, self.y0 = g["step_m"], g["x0_m"], g["y0_m"]    # y0: Unreal metres, +Y south

    def z(self, x, y):
        c = (x - self.x0) / self.step
        r = (-y - self.y0) / self.step
        return float(self.h[int(round(r)), int(round(c))])

    def slope(self, x, y):
        d = self.step
        return math.hypot(self.z(x + d, y) - self.z(x - d, y), self.z(x, y + d) - self.z(x, y - d)) / (2 * d)


# ------------------------------------------------------------------------------------- geometry
def grow(grid, seed_xy, allowed, area_ha, taken=None, cost=None):
    """Grow a region from the seed over the allowed cells, the nearest (or cheapest) first, up to area_ha."""
    n = grid.n
    r0, c0 = grid.cell(*seed_xy)
    if not allowed[r0, c0] or (taken is not None and taken[r0, c0]):
        d = np.where(allowed & (np.ones_like(allowed) if taken is None else ~taken), (grid.x - seed_xy[0]) ** 2 + (grid.y - seed_xy[1]) ** 2, np.inf)
        r0, c0 = np.unravel_index(int(np.argmin(d)), d.shape)
    target = int(round(area_ha * 10000 / grid.step ** 2))
    region = np.zeros((n, n), bool)
    seen = np.zeros((n, n), bool)
    heap = [(0.0, r0, c0)]
    seen[r0, c0] = True
    count = 0
    while heap and count < target:
        p, r, c = heapq.heappop(heap)
        region[r, c] = True
        count += 1
        for dr, dc in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            rr, cc = r + dr, c + dc
            if 0 <= rr < n and 0 <= cc < n and not seen[rr, cc] and allowed[rr, cc] \
                    and (taken is None or not taken[rr, cc]):
                seen[rr, cc] = True
                d = math.hypot(grid.x[rr, cc] - grid.x[r0, c0], grid.y[rr, cc] - grid.y[r0, c0])
                heapq.heappush(heap, (d * (1.0 if cost is None else float(cost[rr, cc])), rr, cc))
    return region


def outline(grid, region, with_holes=False):
    """Outer boundary of a region as a polygon of cell corners (square tracing), in local metres; with
    with_holes, (outer, [holes]) (a hole: a loop of the region's edge inside it, at least two cells)."""
    n = grid.n
    pad = np.zeros((n + 2, n + 2), bool)
    pad[1:-1, 1:-1] = region
    # edges between a region cell and a non-region cell, oriented with the region on the left
    edges = {}
    for r, c in zip(*np.nonzero(pad)):
        for (dr, dc), (a, b) in (((-1, 0), ((r, c + 1), (r, c))), ((1, 0), ((r + 1, c), (r + 1, c + 1))),
                                  ((0, -1), ((r, c), (r + 1, c))), ((0, 1), ((r + 1, c + 1), (r, c + 1)))):
            if not pad[r + dr, c + dc]:
                edges.setdefault(a, []).append(b)
    loops = []
    while edges:
        start = min(edges)
        loop, cur = [start], start
        while True:
            nxt = edges[cur].pop()
            if not edges[cur]:
                del edges[cur]
            if nxt == start:
                break
            loop.append(nxt)
            cur = nxt
            if cur not in edges:
                break
        loops.append(loop)
    k = grid.k

    def poly(loop):
        pts = [(((c - 1) * k - 0.5 - COL0) * STEP, (ROW0 - ((r - 1) * k - 0.5)) * STEP) for r, c in loop]
        return simplify(pts + [pts[0]], grid.step * 0.75)[:-1]

    def area(p):
        return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1]))) / 2
    polys = sorted((poly(lp) for lp in loops), key=area, reverse=True)
    if not with_holes:
        return polys[0]
    return polys[0], [p for p in polys[1:] if len(p) >= 3 and area(p) >= 2 * grid.step ** 2]


def simplify(pts, tol):
    """Douglas-Peucker."""
    pts = [tuple(p) for p in pts]
    if len(pts) < 3:
        return pts
    a, b = np.array(pts[0][:2]), np.array(pts[-1][:2])
    ab = b - a
    L = np.linalg.norm(ab)
    dmax, imax = 0.0, 0
    for i in range(1, len(pts) - 1):
        p = np.array(pts[i][:2])
        d = abs(ab[0] * (p - a)[1] - ab[1] * (p - a)[0]) / L if L > 0 else np.linalg.norm(p - a)
        if d > dmax:
            dmax, imax = d, i
    if dmax <= tol:
        return [pts[0], pts[-1]]
    return simplify(pts[:imax + 1], tol)[:-1] + simplify(pts[imax:], tol)


def tobler_kmh(s):
    return 6.0 * math.exp(-3.5 * abs(s + 0.05))


def walk_tree(grid, start_xy, river_penalty_s=40.0):
    """Dijkstra over the grid (16 neighbours) with Tobler's hiking speed; returns (seconds, parent)."""
    n, h, step = grid.n, grid.h, grid.step
    INF = float("inf")
    t = np.full((n, n), INF)
    parent = np.full((n, n, 2), -1, int)
    r0, c0 = grid.cell(*start_xy)
    t[r0, c0] = 0.0
    heap = [(0.0, r0, c0)]
    # 16 neighbours (the 8 and the knight's moves): fewer 45-degree runs across flat ground
    offs = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1),
            (-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1)]
    while heap:
        tt, r, c = heapq.heappop(heap)
        if tt > t[r, c]:
            continue
        for dr, dc in offs:
            rr, cc = r + dr, c + dc
            if not (0 <= rr < n and 0 <= cc < n):
                continue
            dist = step * math.hypot(dr, dc)
            s = (h[rr, cc] - h[r, c]) / dist
            v = tobler_kmh(s) / 3.6
            cost = dist / v
            if abs(s) > 0.6:
                cost *= 4.0          # scrambling: people go round
            if abs(dr) + abs(dc) == 3 and (grid.river[r + dr // 2 if abs(dr) == 2 else r, c + dc // 2 if abs(dc) == 2 else c]):
                cost += river_penalty_s          # a knight's move does not jump over a stream for free
            if grid.river[rr, cc] and not grid.river[r, c]:
                cost += river_penalty_s
            nt = tt + cost
            if nt < t[rr, cc]:
                t[rr, cc] = nt
                parent[rr, cc] = (r, c)
                heapq.heappush(heap, (nt, rr, cc))
    return t, parent


def path_to(grid, parent, target_rc):
    r, c = target_rc
    out = []
    while r >= 0:
        out.append((float(grid.x[r, c]), float(grid.y[r, c])))
        r, c = parent[r, c]
    return out[::-1]


def chaikin(pts, rounds=2):
    """Corner cutting: the path keeps its ends and loses the grid's corners."""
    for _ in range(rounds):
        if len(pts) < 3:
            return pts
        out = [pts[0]]
        for a, b in zip(pts[:-1], pts[1:]):
            out.append((0.75 * a[0] + 0.25 * b[0], 0.75 * a[1] + 0.25 * b[1]))
            out.append((0.25 * a[0] + 0.75 * b[0], 0.25 * a[1] + 0.75 * b[1]))
        out.append(pts[-1])
        pts = out
    return pts


def wetness_smooth(w, radius=2):
    """Mean over a (2r+1)^2 window: the 4 m index is noisy and gives speckled borders."""
    k = 2 * radius + 1
    p = np.pad(w, radius, mode="edge")
    c = np.cumsum(np.cumsum(p, 0), 1)
    c = np.pad(c, ((1, 0), (1, 0)))
    n = w.shape[0]
    return (c[k:k + n, k:k + n] - c[:n, k:k + n] - c[k:k + n, :n] + c[:n, :n]) / (k * k)
