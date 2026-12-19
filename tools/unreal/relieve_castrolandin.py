"""Static mesh of the Castrolandin relief, from the 16-bit heightmap (standard library only).

Shared by the Unreal editor script tools/unreal/primera_nivel.py (it runs inside the editor's own
Python) and by the cloud, which can generate and check the same OBJ without Unreal:

  python3 tools/unreal/relieve_castrolandin.py --obj /tmp/relieve.obj --comprobar

Input: game/Content/Terreno/castrolandin_1009.png and .json (Xoan, tools/unreal/heightmap_castrolandin.py):
1009 x 1009 pixels every 2 m, h_m = Z_MID_M + (v - 32768) / 128, rows north -> south, the croa of
Castrolandin on pixel (460, 300).

Mesh: every SAMPLE-th pixel, so 505 x 505 vertices every 4 m (510 048 triangles), in Unreal units
(1 uu = 1 cm): X east, Y south, Z = real altitude, origin at the centre of the croa. Placed with an
identity transform, the mesh lands exactly where the Landscape of docs/tareas-pc.md 3.5 would.

OBJ has no fixed axes, units or winding, and Unreal's importers (Interchange, the old FBX one) do not
agree on them, so the writer takes the importer's convention as a parameter (Mapping) and the editor
script measures it after a first import (detect_mapping) and writes the file again if needed:
  UE[k] = scale * sign[k] * file[axis[k]]
and kappa says which way the importer turns a triangle: the Unreal front normal of an imported
triangle (c - a) x (b - a) is kappa * M (n_file), with n_file = (b - a) x (c - a) in the file.
"""
from __future__ import annotations

import argparse
import itertools
import json
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TERRAIN_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game", "Content", "Terreno"))
BASE = os.path.join(TERRAIN_DIR, "castrolandin_1009")
SAMPLE = 2            # heightmap pixels between mesh vertices (2 m -> 4 m)
Z_MID_M = 245.0       # altitude of value 32768 (heightmap_castrolandin.py)
Z_STEP_PER_M = 128.0  # heightmap values per metre (z_scale 100)
CROA_PIXEL = (460, 300)
MESH_NAME = "SM_Castrolandin"
VARIANTS = ("ano1",)  # reliefs besides today's (tools/unreal/relieve_ano1.py)


class Mapping:
    """Importer convention: UE[k] = scale * sign[k] * file[axis[k]]; kappa: +1 or -1 (see above)."""

    def __init__(self, axis=(0, 2, 1), sign=(1, 1, 1), scale=1.0, kappa=1):
        self.axis = tuple(int(a) for a in axis)
        self.sign = tuple(int(s) for s in sign)
        self.scale = float(scale)
        self.kappa = int(kappa)
        if sorted(self.axis) != [0, 1, 2] or any(s not in (1, -1) for s in self.sign) or self.kappa not in (1, -1):
            raise ValueError("bad mapping %r" % (self.to_json(),))

    def to_json(self):
        return {"axis": list(self.axis), "sign": list(self.sign), "scale": self.scale, "kappa": self.kappa}

    @staticmethod
    def from_json(data):
        return Mapping(data["axis"], data["sign"], data["scale"], data.get("kappa", 1))

    def same_axes(self, other):
        return self.axis == other.axis and self.sign == other.sign and abs(self.scale / other.scale - 1.0) < 1e-6

    def to_file(self, ue):
        """File coordinates that this importer turns into the Unreal point ue."""
        out = [0.0, 0.0, 0.0]
        for k in range(3):
            out[self.axis[k]] = ue[k] * self.sign[k] / self.scale
        return out

    def to_ue_dir(self, file_dir):
        """Unreal direction of a file direction (no scale)."""
        return [self.sign[k] * file_dir[self.axis[k]] for k in range(3)]

    def describe(self):
        names = "xyz"
        parts = ["UE %s = %s%s file %s" % (names[k], "" if self.scale == 1.0 else "%g * " % self.scale,
                                           "+" if self.sign[k] > 0 else "-", names[self.axis[k]]) for k in range(3)]
        return ", ".join(parts) + ", kappa %+d" % self.kappa


# Default guess: OBJ read as right-handed Y-up and turned into Unreal keeping the geography
# (east stays east): UE x = file x, UE y = file z, UE z = file y, centimetres, front kept.
DEFAULT_MAPPING = Mapping()


def read_png16(path):
    """Greyscale 16-bit non-interlaced PNG -> (width, height, rows of ints)."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("%s is not a PNG" % path)
    pos, idat, header = 8, [], None
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        elif kind == b"IEND":
            break
    if header is None:
        raise ValueError("%s has no IHDR" % path)
    width, height, depth, colour, _, _, interlace = header
    if depth != 16 or colour != 0 or interlace != 0:
        raise ValueError("%s: expected 16-bit greyscale, non-interlaced (got %d bits, type %d)" % (path, depth, colour))
    raw = zlib.decompress(b"".join(idat))
    bpp, stride = 2, 2 * width
    if len(raw) != height * (stride + 1):
        raise ValueError("%s: truncated image data" % path)
    rows, prev = [], bytearray(stride)
    for r in range(height):
        start = r * (stride + 1)
        kind = raw[start]
        line = bytearray(raw[start + 1:start + 1 + stride])
        if kind == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif kind == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif kind == 3:
            for i in range(stride):
                left = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((left + prev[i]) >> 1)) & 0xFF
        elif kind == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pred) & 0xFF
        elif kind != 0:
            raise ValueError("%s: unknown PNG filter %d on row %d" % (path, kind, r))
        rows.append(list(struct.unpack(">%dH" % width, bytes(line))))
        prev = line
    return width, height, rows


class Relief:
    """The heightmap and the mesh taken from it, in Unreal centimetres.

    variant: None (or "actual") is the MDT05 of today; "ano1" adds the year-1 difference
    <base>_ano1.png of tools/unreal/relieve_ano1.py (defences and modern roads taken out, a trench
    begun; docs/arte/relieve-ano-1.md). The border of the crop is the same in every variant.
    """

    def __init__(self, base=BASE, sample=SAMPLE, variant=None):
        with open(base + ".json", encoding="utf-8") as f:
            self.meta = json.load(f)
        self.width, self.height, self.values = read_png16(base + ".png")
        if self.width != self.meta["size"] or self.height != self.meta["size"]:
            raise ValueError("PNG %dx%d but the json says %d" % (self.width, self.height, self.meta["size"]))
        self.variant = None if variant in (None, "", "actual") else variant
        if self.variant is not None:
            self._apply_variant(base, self.variant)
        self.pixel_cm = self.meta["metres_per_pixel"] * 100.0
        self.croa = tuple(int(v) for v in self.meta["sites"]["castrolandin"]["pixel"])
        if self.croa != CROA_PIXEL:
            raise ValueError("croa pixel %r, expected %r" % (self.croa, CROA_PIXEL))
        if (self.width - 1) % sample or self.croa[0] % sample or self.croa[1] % sample:
            raise ValueError("sample %d does not fall on the edges and the croa" % sample)
        self.sample = sample
        self.n = (self.width - 1) // sample + 1   # vertices per side

    def _apply_variant(self, base, variant):
        if variant not in VARIANTS:
            raise ValueError("unknown relief %r (known: actual, %s)" % (variant, ", ".join(VARIANTS)))
        with open("%s_%s.json" % (base, variant), encoding="utf-8") as f:
            vmeta = json.load(f)
        width, height, delta = read_png16("%s_%s.png" % (base, variant))
        if (width, height) != (self.width, self.height) or vmeta.get("base") != os.path.basename(base):
            raise ValueError("%s_%s does not belong to %s" % (base, variant, base))
        for row, drow in zip(self.values, delta):
            for col, d in enumerate(drow):
                if d != 32768:
                    row[col] = min(65535, max(0, row[col] + d - 32768))
        self.meta = dict(self.meta, variant=variant, variant_source=vmeta.get("source"),
                         variant_certainty=vmeta.get("certainty"))

    def pixel_height_cm(self, col, row):
        return (Z_MID_M + (self.values[row][col] - 32768) / Z_STEP_PER_M) * 100.0

    def vertex_cm(self, i, j):
        """Unreal position of mesh vertex (column i, row j)."""
        col, row = i * self.sample, j * self.sample
        return ((col - self.croa[0]) * self.pixel_cm, (row - self.croa[1]) * self.pixel_cm,
                self.pixel_height_cm(col, row))

    def expected_bounds(self):
        """((xmin, xmax), (ymin, ymax), (zmin, zmax)) of the mesh in Unreal cm."""
        zs = [self.pixel_height_cm(i * self.sample, j * self.sample) for j in range(self.n) for i in range(self.n)]
        x0, y0, _ = self.vertex_cm(0, 0)
        x1, y1, _ = self.vertex_cm(self.n - 1, self.n - 1)
        return ((x0, x1), (y0, y1), (min(zs), max(zs)))

    def height_at_cm(self, x_cm, y_cm):
        """Altitude of the mesh surface at (x, y), in cm: the triangle of the grid that holds it."""
        fi = x_cm / (self.pixel_cm * self.sample) + self.croa[0] / self.sample
        fj = y_cm / (self.pixel_cm * self.sample) + self.croa[1] / self.sample
        i, j = min(max(int(fi), 0), self.n - 2), min(max(int(fj), 0), self.n - 2)
        u, v = fi - i, fj - j
        z00, z10 = self.vertex_cm(i, j)[2], self.vertex_cm(i + 1, j)[2]
        z01, z11 = self.vertex_cm(i, j + 1)[2], self.vertex_cm(i + 1, j + 1)[2]
        # Each quad is split along (i+1, j) - (i, j+1): see write_obj.
        if u + v <= 1.0:
            return z00 + u * (z10 - z00) + v * (z01 - z00)
        return z11 + (1.0 - u) * (z01 - z11) + (1.0 - v) * (z10 - z11)

    def max_height_cm(self, radius_m):
        """Highest heightmap pixel within radius_m of the croa (full resolution)."""
        r_px = radius_m * 100.0 / self.pixel_cm
        c0, r0 = self.croa
        best = None
        for row in range(max(0, int(r0 - r_px)), min(self.height, int(r0 + r_px) + 1)):
            for col in range(max(0, int(c0 - r_px)), min(self.width, int(c0 + r_px) + 1)):
                if (col - c0) ** 2 + (row - r0) ** 2 <= r_px * r_px:
                    h = self.pixel_height_cm(col, row)
                    best = h if best is None or h > best else best
        return best

    def write_obj(self, path, mapping=DEFAULT_MAPPING):
        """Write the mesh for an importer with this convention.

        Returns the file bounds per file axis and the direction n_file = (b - a) x (c - a) of the
        triangles as written (the same for all of them, up to its length).
        """
        n = self.n
        # Triangles of quad (i, j): (i, j) (i+1, j) (i, j+1) and (i+1, j) (i+1, j+1) (i, j+1), or
        # their reverse. Pick the order whose file normal n_file = (b - a) x (c - a) gives, after
        # the importer, an Unreal front normal kappa * M(n_file) pointing up (+Z). The horizontal
        # grid fixes that sign for every triangle, so it is enough to test a flat one. No normals
        # in the file: the importer computes them from the triangles, so their sign in Unreal says
        # which side Unreal really shows (primera_nivel.py reads it back to confirm kappa).
        a, b, c = (mapping.to_file((0.0, 0.0, 0.0)), mapping.to_file((1.0, 0.0, 0.0)),
                   mapping.to_file((0.0, 1.0, 0.0)))
        u = [b[k] - a[k] for k in range(3)]
        v = [c[k] - a[k] for k in range(3)]
        n_file = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        up = mapping.kappa * mapping.to_ue_dir(n_file)[2]
        reverse = up < 0
        front = tuple(-x for x in n_file) if reverse else n_file
        lo, hi = [float("inf")] * 3, [float("-inf")] * 3
        tmp = path + ".tmp"
        with open(tmp, "w", encoding="ascii", newline="\n") as f:
            f.write("# Castrolandin relief, generated by tools/unreal/relieve_castrolandin.py\n")
            f.write("# Source: %s\n" % self.meta.get("source", "IGN MDT05"))
            f.write("# Importer convention: %s\n" % mapping.describe())
            f.write("o %s\ns 1\n" % MESH_NAME)
            lines = []
            for j in range(n):
                for i in range(n):
                    p = mapping.to_file(self.vertex_cm(i, j))
                    for k in range(3):
                        lo[k] = min(lo[k], p[k])
                        hi[k] = max(hi[k], p[k])
                    lines.append("v %.7g %.7g %.7g\n" % (p[0], p[1], p[2]))
            f.write("".join(lines))
            lines = ["vt %.5f %.5f\n" % (i / (n - 1), 1.0 - j / (n - 1)) for j in range(n) for i in range(n)]
            f.write("".join(lines))
            lines = []
            for j in range(n - 1):
                for i in range(n - 1):
                    q00 = j * n + i + 1          # OBJ indices start at 1
                    q10, q01, q11 = q00 + 1, q00 + n, q00 + n + 1
                    for tri in ((q00, q10, q01), (q10, q11, q01)):
                        t = (tri[0], tri[2], tri[1]) if reverse else tri
                        lines.append("f %d/%d %d/%d %d/%d\n" % (t[0], t[0], t[1], t[1], t[2], t[2]))
                if len(lines) > 200000:
                    f.write("".join(lines))
                    lines = []
            f.write("".join(lines))
        os.replace(tmp, path)
        return list(zip(lo, hi)), front


def detect_mapping(file_bounds, observed, kappa=1):
    """Importer convention that turns the file bounds into the observed Unreal bounds, or None.

    file_bounds: [(min, max)] per file axis, as returned by write_obj. observed: [(min, max)] per
    Unreal axis. Tries the 48 signed permutations and the usual unit factors; the crop is not
    centred on the croa, so a mirror or a swap of X and Y gives other bounds and cannot match.
    """
    matches = []
    for scale in (1.0, 100.0, 0.01, 10.0, 0.1, 2.54, 1.0 / 2.54):
        for axis in itertools.permutations(range(3)):
            for sign in itertools.product((1, -1), repeat=3):
                ok = True
                for k in range(3):
                    a, b = (scale * sign[k] * file_bounds[axis[k]][0], scale * sign[k] * file_bounds[axis[k]][1])
                    lo, hi = min(a, b), max(a, b)
                    tol = 0.005 * max(abs(hi - lo), 1.0) + 2.0
                    if abs(lo - observed[k][0]) > tol or abs(hi - observed[k][1]) > tol:
                        ok = False
                        break
                if ok:
                    matches.append(Mapping(axis, sign, scale, kappa))
    return matches[0] if len(matches) == 1 else None


def kappa_from_normals(mapping, n_file, mean_normal):
    """Importer's kappa from the mean of Unreal's own normals of an import, or None.

    Unreal's front normal is kappa * M(n_file), and the importer computes the normals on that side.
    mapping: the importer's axes (from detect_mapping); n_file: what write_obj returned.
    """
    predicted = mapping.to_ue_dir(n_file)
    dot = sum(predicted[k] * mean_normal[k] for k in range(3))
    size = sum(x * x for x in predicted) ** 0.5 * sum(x * x for x in mean_normal) ** 0.5
    if size == 0.0 or abs(dot) < 0.5 * size:
        return None
    return 1 if dot > 0 else -1


def bounds_match(observed, expected, tol_cm=20.0):
    return all(abs(observed[k][0] - expected[k][0]) <= tol_cm and abs(observed[k][1] - expected[k][1]) <= tol_cm
               for k in range(3))


def read_obj(path):
    """Vertices and triangles of an OBJ written by write_obj (for the cloud check)."""
    verts, tris = [], []
    with open(path, encoding="ascii") as f:
        for line in f:
            if line.startswith("v "):
                verts.append(tuple(float(x) for x in line.split()[1:4]))
            elif line.startswith("f "):
                tris.append(tuple(int(p.split("/")[0]) - 1 for p in line.split()[1:4]))
    return verts, tris


def check(relief, path, mapping):
    """Cloud check: imports the OBJ as the given importer would and compares with the heightmap."""
    verts, tris = read_obj(path)
    problems = []
    if len(verts) != relief.n * relief.n or len(tris) != 2 * (relief.n - 1) ** 2:
        problems.append("%d vertices and %d triangles, expected %d and %d" % (
            len(verts), len(tris), relief.n * relief.n, 2 * (relief.n - 1) ** 2))
    ue = [[mapping.scale * mapping.sign[k] * p[mapping.axis[k]] for k in range(3)] for p in verts]
    observed = [(min(p[k] for p in ue), max(p[k] for p in ue)) for k in range(3)]
    expected = relief.expected_bounds()
    if not bounds_match(observed, expected, 1.0):
        problems.append("bounds %r, expected %r" % (observed, expected))
    # Altitudes of the castros, by the vertex nearest to each, against the json of Xoan.
    for key, site in relief.meta["sites"].items():
        x, y, z = site["unreal_cm"]
        best = min(ue, key=lambda p: (p[0] - x) ** 2 + (p[1] - y) ** 2)
        surface = relief.height_at_cm(x, y)
        print("  %-15s vertex (%.0f, %.0f) %.0f cm, surface %.0f cm, json %.0f cm" % (key, best[0], best[1], best[2],
                                                                                     surface, z))
        if abs(surface - z) > 50.0:
            problems.append("%s: surface %.0f cm, json %.0f cm" % (key, surface, z))
    # Every triangle must face up in Unreal: front = kappa * ((c - a) x (b - a)) as Unreal reads it.
    down = 0
    for t in tris:
        a, b, c = ue[t[0]], ue[t[1]], ue[t[2]]
        u = (b[0] - a[0], b[1] - a[1])
        v = (c[0] - a[0], c[1] - a[1])
        front_z = mapping.kappa * (v[0] * u[1] - v[1] * u[0])
        # Mapping to Unreal with a mirror (det -1) turns the file's winding; kappa covers what the
        # importer does on top, as defined in the module docstring.
        det = _det(mapping)
        if front_z * (-det) <= 0:
            down += 1
    if down:
        problems.append("%d triangles face down" % down)
    return observed, problems


def _det(mapping):
    """Determinant of the signed permutation (+1 rotation, -1 mirror)."""
    perm_sign = 1
    axis = list(mapping.axis)
    for i in range(3):
        for j in range(i + 1, 3):
            if axis[i] > axis[j]:
                perm_sign = -perm_sign
    return perm_sign * mapping.sign[0] * mapping.sign[1] * mapping.sign[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--obj", required=True, help="OBJ to write")
    parser.add_argument("--mapping", help="importer convention as JSON (default: %s)" % DEFAULT_MAPPING.describe())
    parser.add_argument("--comprobar", action="store_true", help="read the OBJ back and check it")
    parser.add_argument("--relieve", default="actual", choices=("actual",) + VARIANTS,
                        help="actual: MDT05 of today; ano1: the year-1 relief (relieve_ano1.py)")
    args = parser.parse_args()
    mapping = Mapping.from_json(json.loads(args.mapping)) if args.mapping else DEFAULT_MAPPING
    relief = Relief(variant=args.relieve)
    bounds, _ = relief.write_obj(args.obj, mapping)
    print("OBJ %s: %d x %d vertices, %d bytes; file bounds %s" % (args.obj, relief.n, relief.n,
                                                                  os.path.getsize(args.obj), bounds))
    print("max altitude within 100 m of the croa: %.1f cm" % relief.max_height_cm(100.0))
    if args.comprobar:
        observed, problems = check(relief, args.obj, mapping)
        print("Unreal bounds %s" % observed)
        if problems:
            for p in problems:
                print("ERROR:", p)
            return 1
        print("relieve correcto")
    return 0


if __name__ == "__main__":
    sys.exit(main())
