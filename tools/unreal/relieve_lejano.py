"""Static mesh of the far relief around the Castrolandin crop: the comarca to the horizon (stdlib only).

Shared, like relieve_castrolandin.py, by the Unreal editor and the cloud:

  python3 tools/unreal/relieve_lejano.py --obj /tmp/comarca.obj --comprobar

Input: game/Content/Terreno/comarca_{a,b,c}.png and comarca.json (tools/unreal/heightmap_lejano.py:
IGN MDT25 and MDT200, CC BY 4.0) and the fine relief (castrolandin_1009, relieve_castrolandin.py).

Mesh: square rings around the fine crop (2016 m, centre C = (88, 408) m), each with twice the
spacing of the one inside (LEVELS: 28 m next to the crop, 1792 m beyond 50 km, out to +-62.7 km).
The inner edge of each ring takes every vertex of the edge inside it (the fine relief's 4 m
vertices for the first ring), so the meshes are sewn: the first ring's inner edge is the fine
relief's border, vertex by vertex and written with the same numbers, and there are no T-junctions.
Same coordinates as the fine relief: 1 uu = 1 cm, X east, Y south, origin at the centre of the croa.

Z = real altitude minus the drop of the Earth's curvature seen from the croa with standard
refraction, 0.87 * max(0, d - 1500 m)^2 / (2 R): 0 at the crop, 27 m at 20 km, 230 m at 60 km, so
the far ranges stand where the eye sees them (--sin-curvatura: plain altitude). Next to the crop the
MDT25 is pulled to the fine relief (the difference on the border fades out over BLEND_M).

Sea: triangles with the three vertices on open sea go to the second material "Mar" (usemtl);
the land to "Tierra". One object and no "g" groups (Unreal makes a mesh per group). The OBJ is written for the importer convention of relieve_castrolandin.Mapping.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relieve_castrolandin as rc  # noqa: E402

BASE = os.path.join(rc.TERRAIN_DIR, "comarca")
MESH_NAME = "SM_Comarca"
MAX_TRIANGLES = 200000
FINE_HALF_M = 1008            # half side of the fine crop, metres
FINE_STEP_M = 4               # spacing of the fine relief's vertices
BLEND_M = 400.0               # the MDT25 meets the fine border within this distance
CURVATURE_START_M = 1500.0
EARTH_RADIUS_M = 6371000.0
REFRACTION_K = 0.13
# (spacing m, outer half side m) of each ring, inside out. Every half side is a multiple of its own
# spacing and of the next one; the spacing doubles, so each ring's inner edge has 2 (the first, 7)
# vertices of the inside edge per cell.
LEVELS = ((28, 2128), (56, 4256), (112, 8512), (224, 15232), (448, 28672), (896, 50176), (1792, 62720))
GROUP_LAND, GROUP_SEA = "Tierra", "Mar"
GROUPS = (GROUP_LAND, GROUP_SEA)


class Pyramid:
    """The three heightmaps of heightmap_lejano.py, sampled in Unreal metres."""

    def __init__(self, base=BASE):
        with open(base + ".json", encoding="utf-8") as f:
            self.meta = json.load(f)
        enc = self.meta["encoding"]
        self.z_offset, self.z_step = enc["z_offset_m"], enc["z_step_per_m"]
        self.grids = []
        for name in ("a", "b", "c"):
            g = self.meta["grids"][name]
            w, h, values = rc.read_png16(os.path.join(os.path.dirname(base), g["file"]))
            if w != g["size"] or h != g["size"]:
                raise ValueError("%s is %dx%d, the json says %d" % (g["file"], w, h, g["size"]))
            self.grids.append((g["x0_m"], g["y0_m"], g["step_m"], g["size"], values))

    def _grid(self, k, x, y):
        """(height m, sea) of grid k at (x, y), or None outside it (one cell of margin)."""
        x0, y0, step, n, values = self.grids[k]
        fc, fr = (x - x0) / step, (y - y0) / step
        if fc < 0 or fr < 0 or fc > n - 1 or fr > n - 1:
            return None
        c, r = min(int(fc), n - 2), min(int(fr), n - 2)
        u, v = fc - c, fr - r
        corners = (values[r][c], values[r][c + 1], values[r + 1][c], values[r + 1][c + 1])
        hs = [0.0 if q == 0 else q / self.z_step - self.z_offset for q in corners]
        h = hs[0] * (1 - u) * (1 - v) + hs[1] * u * (1 - v) + hs[2] * (1 - u) * v + hs[3] * u * v
        nearest = corners[(1 if u >= 0.5 else 0) + (2 if v >= 0.5 else 0)]
        return h, nearest == 0

    def _inside(self, k, x, y):
        """How far (x, y) is inside grid k, in metres (negative outside)."""
        x0, y0, step, n, _ = self.grids[k]
        x1, y1 = x0 + step * (n - 1), y0 + step * (n - 1)
        return min(x - x0, x1 - x, y - y0, y1 - y)

    def height(self, x, y):
        """(altitude m, sea) at Unreal metres (x, y): the finest grid, blended into the next one
        over its last 20 % so there is no step where the data changes."""
        result = None
        for k in range(len(self.grids) - 1, -1, -1):
            here = self._grid(k, x, y)
            if here is None:
                continue
            if result is None:
                result = here
                continue
            x0, _, step, n, _ = self.grids[k]
            band = 0.2 * step * (n - 1) / 2
            w = min(1.0, max(0.0, (self._inside(k, x, y) - step) / band))
            result = (here[0] * w + result[0] * (1 - w), here[1] if w >= 0.5 else result[1])
        if result is None:
            raise ValueError("(%.0f, %.0f) m is outside the far relief" % (x, y))
        return result


def curvature_drop_m(x, y):
    d = math.hypot(x, y)
    if d <= CURVATURE_START_M:
        return 0.0
    return (1.0 - REFRACTION_K) * (d - CURVATURE_START_M) ** 2 / (2.0 * EARTH_RADIUS_M)


class Ring:
    """The far relief mesh: vertices in Unreal cm, triangles, material group of each triangle."""

    def __init__(self, relief=None, pyramid=None, curvature=True, levels=LEVELS):
        self.relief = relief or rc.Relief()
        self.pyramid = pyramid or Pyramid()
        self.curvature = curvature
        self.levels = levels
        self.mesh_name = MESH_NAME
        r = self.relief
        # Centre of the crop and its border, in whole metres (the fine vertices fall on whole metres).
        x0, y0, _ = r.vertex_cm(0, 0)
        x1, y1, _ = r.vertex_cm(r.n - 1, r.n - 1)
        if round(x1 - x0) != 2 * FINE_HALF_M * 100 or round(y1 - y0) != 2 * FINE_HALF_M * 100 \
                or r.sample * r.pixel_cm != FINE_STEP_M * 100:
            raise ValueError("the fine relief is not the 2016 m crop every 4 m this ring is cut for")
        self.cx, self.cy = round(x0 / 100) + FINE_HALF_M, round(y0 / 100) + FINE_HALF_M
        self._check_levels()
        self.index = {}       # (x m, y m) relative to C -> vertex number
        self.verts = []       # Unreal cm
        self.sea = []         # vertex on open sea
        self.fine_border = set()
        self.tris = []        # (a, b, c), counter-clockwise seen from +Z in Unreal x-y
        self.groups = []
        self._border_diff = self._fine_border_diff()
        self._build()

    def _check_levels(self):
        inner, spacing = FINE_HALF_M, FINE_STEP_M
        for s, half in self.levels:
            if inner % s or half % s or half <= inner or s % spacing:
                raise ValueError("ring (%d, %d) does not fit inside (%d, %d)" % (s, half, spacing, inner))
            inner, spacing = half, s

    # --- heights ---------------------------------------------------------------------------------

    def _fine_cm(self, gx, gy):
        """Fine relief vertex at (gx, gy) metres from C, on the crop border."""
        r = self.relief
        i = (gx + FINE_HALF_M) // FINE_STEP_M
        j = (gy + FINE_HALF_M) // FINE_STEP_M
        return r.vertex_cm(i, j)

    def _fine_border_diff(self):
        """Fine minus MDT25 along the border, every 4 m: {(side, k): metres}."""
        diff = {}
        n = 2 * FINE_HALF_M // FINE_STEP_M
        for k in range(n + 1):
            t = -FINE_HALF_M + k * FINE_STEP_M
            for side, (gx, gy) in enumerate(((t, -FINE_HALF_M), (t, FINE_HALF_M), (-FINE_HALF_M, t), (FINE_HALF_M, t))):
                fine = self._fine_cm(gx, gy)[2] / 100.0
                diff[(side, k)] = fine - self.pyramid.height(self.cx + gx, self.cy + gy)[0]
        return diff

    def _correction_m(self, gx, gy):
        """The border difference at the nearest border point, fading to 0 at BLEND_M outside."""
        h = FINE_HALF_M
        px, py = min(max(gx, -h), h), min(max(gy, -h), h)
        dist = math.hypot(gx - px, gy - py)
        if dist >= BLEND_M:
            return 0.0
        if py == -h or py == h:
            side, t = (0 if py == -h else 1), px
        else:
            side, t = (2 if px == -h else 3), py
        f = (t + h) / FINE_STEP_M
        k = min(int(f), 2 * h // FINE_STEP_M - 1)
        u = f - k
        d = self._border_diff[(side, k)] * (1 - u) + self._border_diff[(side, k + 1)] * u
        w = 1.0 - dist / BLEND_M
        return d * w * w * (3 - 2 * w)

    def _vertex(self, gx, gy):
        key = (gx, gy)
        found = self.index.get(key)
        if found is not None:
            return found
        h = FINE_HALF_M
        on_border = max(abs(gx), abs(gy)) == h
        if on_border:
            pos, sea = self._fine_cm(gx, gy), False
            self.fine_border.add(len(self.verts))
        else:
            x, y = self.cx + gx, self.cy + gy
            alt, sea = self.pyramid.height(x, y)
            if sea:
                alt = 0.0
            alt += self._correction_m(gx, gy)
            if self.curvature:
                alt -= curvature_drop_m(x, y)
            pos = (x * 100.0, y * 100.0, alt * 100.0)
        self.index[key] = len(self.verts)
        self.verts.append(pos)
        self.sea.append(sea)
        return self.index[key]

    # --- topology ----------------------------------------------------------------------------------

    def _add(self, a, b, c):
        va, vb, vc = self.verts[a], self.verts[b], self.verts[c]
        cross = (vb[0] - va[0]) * (vc[1] - va[1]) - (vb[1] - va[1]) * (vc[0] - va[0])
        if cross == 0:
            raise ValueError("degenerate triangle %r" % ((va, vb, vc),))
        self.tris.append((a, b, c) if cross > 0 else (a, c, b))
        self.groups.append(GROUP_SEA if self.sea[a] and self.sea[b] and self.sea[c] else GROUP_LAND)

    def _build(self):
        inner, inner_s = FINE_HALF_M, FINE_STEP_M
        for s, half in self.levels:
            cells = range(-half, half, s)
            for gy in cells:
                for gx in cells:
                    if -inner <= gx and gx + s <= inner and -inner <= gy and gy + s <= inner:
                        continue      # inside the ring's hole
                    self._cell(gx, gy, s, inner, inner_s)
            inner, inner_s = half, s

    def _cell(self, gx, gy, s, inner, inner_s):
        """Quad (gx, gy)-(gx + s, gy + s); an edge lying on the inner square takes its vertices."""
        corners = [(gx, gy), (gx + s, gy), (gx + s, gy + s), (gx, gy + s)]   # counter-clockwise in x-y
        # The edge on the hole, if any: the side facing the centre.
        edge = None
        if gy + s == -inner and -inner <= gx < inner:
            edge = 2          # bottom of the cell (corners 2 -> 3) touches the top of the hole
        elif gy == inner and -inner <= gx < inner:
            edge = 0
        elif gx + s == -inner and -inner <= gy < inner:
            edge = 1
        elif gx == inner and -inner <= gy < inner:
            edge = 3
        ids = [self._vertex(*c) for c in corners]
        if edge is None:
            # Split along the diagonal that follows the terrain better (the shorter in 3D).
            p = [self.verts[i] for i in ids]
            d02 = abs(p[0][2] - p[2][2])
            d13 = abs(p[1][2] - p[3][2])
            if d02 <= d13:
                self._add(ids[0], ids[1], ids[2])
                self._add(ids[0], ids[2], ids[3])
            else:
                self._add(ids[0], ids[1], ids[3])
                self._add(ids[1], ids[2], ids[3])
            return
        a, b = corners[edge], corners[(edge + 1) % 4]
        k = s // inner_s
        pts = [self._vertex(a[0] + (b[0] - a[0]) * t // k, a[1] + (b[1] - a[1]) * t // k) for t in range(k + 1)]
        far_b, far_a = ids[(edge + 2) % 4], ids[(edge + 3) % 4]   # opposite corners: next to b, next to a
        m = k // 2
        for t in range(k):
            self._add(pts[t], pts[t + 1], far_a if t < m else far_b)
        self._add(pts[m], far_b, far_a)

    # --- output ------------------------------------------------------------------------------------

    def expected_bounds(self):
        return [(min(v[k] for v in self.verts), max(v[k] for v in self.verts)) for k in range(3)]

    def write_obj(self, path, mapping=rc.DEFAULT_MAPPING, sea_group=True):
        """Write the OBJ for an importer with this convention; same return as Relief.write_obj.

        sea_group=False writes one group only (one material slot), for an importer that does not
        make a slot per usemtl."""
        a, b, c = (mapping.to_file((0.0, 0.0, 0.0)), mapping.to_file((1.0, 0.0, 0.0)),
                   mapping.to_file((0.0, 1.0, 0.0)))
        u = [b[k] - a[k] for k in range(3)]
        v = [c[k] - a[k] for k in range(3)]
        n_file = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        reverse = mapping.kappa * mapping.to_ue_dir(n_file)[2] < 0
        front = tuple(-x for x in n_file) if reverse else n_file
        lo, hi = [float("inf")] * 3, [float("-inf")] * 3
        (x0, x1), (y0, y1), _ = self.expected_bounds()
        tmp = path + ".tmp"
        with open(tmp, "w", encoding="ascii", newline="\n") as f:
            f.write("# Far relief around Castrolandin, generated by tools/unreal/relieve_lejano.py\n")
            f.write("# Source: %s; inner edge: %s\n" % (self.pyramid.meta["source"], self.relief.meta.get("source", "")))
            f.write("# Importer convention: %s; curvature %s\n" % (mapping.describe(), "on" if self.curvature else "off"))
            f.write("o %s\ns 1\n" % self.mesh_name)
            lines = []
            for p in self.verts:
                q = mapping.to_file(p)
                for k in range(3):
                    lo[k] = min(lo[k], q[k])
                    hi[k] = max(hi[k], q[k])
                lines.append("v %.7g %.7g %.7g\n" % (q[0], q[1], q[2]))
            f.write("".join(lines))
            f.write("".join("vt %.5f %.5f\n" % ((p[0] - x0) / (x1 - x0), 1.0 - (p[1] - y0) / (y1 - y0))
                            for p in self.verts))
            for group in ((GROUP_LAND, GROUP_SEA) if sea_group else (GROUP_LAND,)):
                # Only usemtl, no "g": Unreal 5.9's OBJ importer makes one StaticMesh per group (PC,
                # 19-12: "Tierra" and "Mar"), while usemtl inside one object is a material slot.
                f.write("usemtl %s\n" % group)
                lines = []
                for t, g in zip(self.tris, self.groups):
                    if sea_group and g != group:
                        continue
                    t = (t[0], t[2], t[1]) if reverse else t
                    lines.append("f %d/%d %d/%d %d/%d\n" % (t[0] + 1, t[0] + 1, t[1] + 1, t[1] + 1, t[2] + 1, t[2] + 1))
                f.write("".join(lines))
        os.replace(tmp, path)
        return list(zip(lo, hi)), front


def read_obj(path):
    """Vertices, triangles and group of each triangle of an OBJ written by write_obj."""
    verts, tris, groups, group = [], [], [], None
    with open(path, encoding="ascii") as f:
        for line in f:
            if line.startswith("v "):
                verts.append(tuple(float(x) for x in line.split()[1:4]))
            elif line.startswith("usemtl "):
                group = line.split()[1]
            elif line.startswith("f "):
                tris.append(tuple(int(p.split("/")[0]) - 1 for p in line.split()[1:4]))
                groups.append(group)
    return verts, tris, groups


def check(ring, path, mapping, fine_obj=None):
    """Cloud check of the OBJ as the importer would read it. Returns (report lines, problems)."""
    verts, tris, groups = read_obj(path)
    problems, report = [], []
    if len(tris) > MAX_TRIANGLES:
        problems.append("%d triangles, more than %d" % (len(tris), MAX_TRIANGLES))
    if len(verts) != len(ring.verts) or len(tris) != len(ring.tris):
        problems.append("%d vertices and %d triangles in the file, %d and %d built" % (
            len(verts), len(tris), len(ring.verts), len(ring.tris)))
    ue = [[mapping.scale * mapping.sign[k] * p[mapping.axis[k]] for k in range(3)] for p in verts]
    observed = [(min(p[k] for p in ue), max(p[k] for p in ue)) for k in range(3)]
    if not rc.bounds_match(observed, ring.expected_bounds(), 1.0):
        problems.append("bounds %r, expected %r" % (observed, ring.expected_bounds()))
    # Faces up, as in relieve_castrolandin.check.
    det = rc._det(mapping)
    down = 0
    for t in tris:
        a, b, c = ue[t[0]], ue[t[1]], ue[t[2]]
        front_z = mapping.kappa * ((c[0] - a[0]) * (b[1] - a[1]) - (c[1] - a[1]) * (b[0] - a[0]))
        if front_z * (-det) <= 0:
            down += 1
    if down:
        problems.append("%d triangles face down" % down)
    # Watertight: every edge in two triangles, except the outer square and the inner (fine) border.
    edges = {}
    for t in tris:
        for e in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
            key = (min(e), max(e))
            edges[key] = edges.get(key, 0) + 1
    half_out = ring.levels[-1][1] * 100.0
    open_inner, open_outer, bad = 0, 0, 0
    for (i, j), count in edges.items():
        if count == 2:
            continue
        if count != 1:
            bad += 1
            continue
        pi, pj = ue[i], ue[j]
        if i in ring.fine_border and j in ring.fine_border:
            open_inner += 1
        elif all(abs(max(abs(p[0] - ring.cx * 100), abs(p[1] - ring.cy * 100)) - half_out) < 1.0 for p in (pi, pj)):
            open_outer += 1
        else:
            bad += 1
    fine_segments = 4 * 2 * FINE_HALF_M // FINE_STEP_M
    report.append("edges: %d open on the fine border (expected %d), %d on the outer edge, %d wrong" % (
        open_inner, fine_segments, open_outer, bad))
    if open_inner != fine_segments or bad:
        problems.append("the ring is not sewn: %d inner edges of %d, %d bad edges" % (open_inner, fine_segments, bad))
    # The fine border, as written by the fine relief's own OBJ: the same numbers, vertex by vertex.
    if fine_obj:
        fine_verts, _ = rc.read_obj(fine_obj)
        fine_set = set(fine_verts)
        missing = sum(1 for i in ring.fine_border if verts[i] not in fine_set)
        report.append("fine border: %d vertices, %d not written exactly as in %s" % (
            len(ring.fine_border), missing, os.path.basename(fine_obj)))
        if missing:
            problems.append("%d border vertices differ from the fine relief's file" % missing)
    # How far the far mesh moves from its data next to the crop (the blend) and where it is sea.
    sea_tris = sum(1 for g in groups if g == GROUP_SEA)
    report.append("%d vertices, %d triangles (%d sea); %s" % (len(verts), len(tris), sea_tris, ", ".join(
        "%d m to +-%.1f km" % (s, h / 1000) for s, h in ring.levels)))
    return observed, report, problems


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--obj", required=True, help="OBJ to write")
    parser.add_argument("--mapping", help="importer convention as JSON (default: %s)" % rc.DEFAULT_MAPPING.describe())
    parser.add_argument("--sin-curvatura", action="store_true", help="plain altitude, no curvature drop")
    parser.add_argument("--sin-mar", action="store_true", help="one material group, the sea included in the land")
    parser.add_argument("--fino", help="the fine relief's OBJ to compare the sewn border with (written if missing)")
    parser.add_argument("--comprobar", action="store_true", help="read the OBJ back and check it")
    args = parser.parse_args()
    mapping = rc.Mapping.from_json(json.loads(args.mapping)) if args.mapping else rc.DEFAULT_MAPPING
    ring = Ring(curvature=not args.sin_curvatura)
    bounds, _ = ring.write_obj(args.obj, mapping, sea_group=not args.sin_mar)
    print("OBJ %s: %d vertices, %d triangles, %d bytes; file bounds %s" % (
        args.obj, len(ring.verts), len(ring.tris), os.path.getsize(args.obj), bounds))
    if args.comprobar:
        if args.fino and not os.path.isfile(args.fino):
            ring.relief.write_obj(args.fino, mapping)
        observed, report, problems = check(ring, args.obj, mapping, args.fino)
        print("Unreal bounds %s" % observed)
        for line in report:
            print(" ", line)
        if problems:
            for p in problems:
                print("ERROR:", p)
            return 1
        print("relieve lejano correcto")
    return 0


if __name__ == "__main__":
    sys.exit(main())
