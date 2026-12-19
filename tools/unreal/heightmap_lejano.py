"""Heightmaps of the far relief around the Castrolandin crop (three 16-bit PNGs and a json).

Source: IGN MDT25 (+-21 km) and MDT200 (+-65 km) of the elevation WCS, CC BY 4.0 ("MDT25 / MDT200
(c) Instituto Geografico Nacional"), downloaded with
  python tools/render/bajar_datos.py --out /tmp/castro-datos --lejano
Then (numpy and tifffile, the venv of the renders):
  python tools/unreal/heightmap_lejano.py --datos /tmp/castro-datos --out game/Content/Terreno

Output, a pyramid centred on the centre of the fine crop (tools/unreal/relieve_castrolandin.py):
  comarca_a.png  25 m per pixel, +-4.5 km   (MDT25)
  comarca_b.png 100 m per pixel, +-21 km    (MDT25, Gaussian prefilter of 2 cells)
  comarca_c.png 400 m per pixel, +-64 km    (MDT200, Gaussian prefilter of 1 cell)
  comarca.json  grids, encoding and sources
Rows run north -> south and columns west -> east, so pixel (col, row) is at Unreal metres
(x0 + col * step, y0 + row * step) with +X east and +Y south, origin at the centre of the croa,
in the local frame of tools/render/geo.py (the same as the fine relief).

Encoding: v = 0 is the sea (open water connected to the Atlantic); land v = round((h + 50) * 40)
(1/40 m steps, -50 to 1588 m), never below 0.5 m. The IGN grid is 0 over Portugal too: zero cells
not connected to the open sea through the west edge are filled from the land around them (only at
the far south-east corner of grid C, out of sight of the castro; marked in the json).
"""
import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "render"))
sys.path.insert(0, HERE)
import geo  # noqa: E402
from heightmap_castrolandin import png16  # noqa: E402

CENTRE_M = (88.0, 408.0)     # Unreal metres of the centre of the fine crop (x east, y south)
GRIDS = (                    # name, step m, half size m, source, prefilter sigma in source cells
    ("a", 25.0, 4500.0, "lejano25", 0.0),
    ("b", 100.0, 21000.0, "lejano25", 2.0),
    ("c", 400.0, 64000.0, "lejano200", 1.0),
)
Z_OFFSET_M = 50.0
Z_STEP_PER_M = 40.0
LAND_MIN_M = 0.5


def load_source(datos, name):
    a = np.load(os.path.join(datos, name + ".npy")).astype(np.float64)
    h = json.load(open(os.path.join(datos, name + "_hdr.json")))
    return a, h


def open_sea(a):
    """Cells <= 0 connected to the west edge (4-neighbours): the Atlantic and the rias."""
    low = a <= 0.0
    sea = np.zeros_like(low)
    sea[:, 0] = low[:, 0]
    while True:
        grow = sea.copy()
        grow[1:, :] |= sea[:-1, :]
        grow[:-1, :] |= sea[1:, :]
        grow[:, 1:] |= sea[:, :-1]
        grow[:, :-1] |= sea[:, 1:]
        grow &= low
        if (grow == sea).all():
            return sea
        sea = grow


def fill_holes(a, holes):
    """Give the cells in holes the mean of their land neighbours, growing inwards."""
    a = a.copy()
    known = ~holes
    while not known.all():
        total = np.zeros_like(a)
        count = np.zeros_like(a)
        for dr, dc in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            shifted = np.roll(np.where(known, a, 0.0), (dr, dc), (0, 1))
            k = np.roll(known, (dr, dc), (0, 1))
            total += shifted
            count += k
        new = ~known & (count > 0)
        if not new.any():
            break
        a[new] = total[new] / count[new]
        known |= new
    return a


def sample(a, hdr, x_ue, y_ue, nearest=False):
    """Bilinear (or nearest) sample of a lat/lon grid at Unreal metres."""
    lat, lon = geo.to_geo(x_ue, -y_ue)
    c = (lon - hdr["lon_left"]) / hdr["dlon"] - 0.5
    r = (hdr["lat_top"] - lat) / hdr["dlat"] - 0.5
    if c.min() < 0 or r.min() < 0 or c.max() > a.shape[1] - 1 or r.max() > a.shape[0] - 1:
        raise SystemExit("grid falls outside %s (%.0f-%.0f cols, %.0f-%.0f rows of %s)" % (
            hdr.get("coverage"), c.min(), c.max(), r.min(), r.max(), a.shape))
    if nearest:
        return a[np.rint(r).astype(int), np.rint(c).astype(int)]
    c0 = np.minimum(np.floor(c).astype(int), a.shape[1] - 2)
    r0 = np.minimum(np.floor(r).astype(int), a.shape[0] - 2)
    fc, fr = c - c0, r - r0
    return (a[r0, c0] * (1 - fc) * (1 - fr) + a[r0, c0 + 1] * fc * (1 - fr)
            + a[r0 + 1, c0] * (1 - fc) * fr + a[r0 + 1, c0 + 1] * fc * fr)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--datos", required=True, help="folder with lejano25.npy and lejano200.npy (bajar_datos --lejano)")
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    meta = dict(
        source="IGN MDT25 and MDT200 (CC BY 4.0, (c) Instituto Geografico Nacional), "
               "elevation WCS servicios.idee.es",
        frame="tools/render/geo.py local metres; Unreal metres x east, y south, origin at the centre of the croa",
        encoding=dict(sea=0, land="v = round((h + %g) * %g), h >= %g m" % (Z_OFFSET_M, Z_STEP_PER_M, LAND_MIN_M),
                      z_offset_m=Z_OFFSET_M, z_step_per_m=Z_STEP_PER_M),
        centre_m=list(CENTRE_M), grids={})
    for name, step, half, source, sigma in GRIDS:
        a, hdr = load_source(args.datos, source)
        sea = open_sea(a)
        holes = (a <= 0.0) & ~sea
        land = fill_holes(np.where(sea, 0.0, a), holes)
        land = np.where(sea, 0.0, land)
        if sigma > 0:
            land = geo._gauss_blur(land, sigma)
        n = int(round(2 * half / step)) + 1
        x0, y0 = CENTRE_M[0] - half, CENTRE_M[1] - half
        cols, rows = np.meshgrid(np.arange(n), np.arange(n))
        x, y = x0 + cols * step, y0 + rows * step
        h = sample(land, hdr, x.ravel(), y.ravel()).reshape(n, n)
        is_sea = sample(sea.astype(np.float64), hdr, x.ravel(), y.ravel(), nearest=True).reshape(n, n) > 0.5
        hole = sample(holes.astype(np.float64), hdr, x.ravel(), y.ravel(), nearest=True).reshape(n, n) > 0.5
        h = np.maximum(h, LAND_MIN_M)
        v = np.rint((h + Z_OFFSET_M) * Z_STEP_PER_M)
        if v.max() > 65535:
            raise SystemExit("heights up to %.0f m do not fit the encoding" % h.max())
        v = np.where(is_sea, 0, v).astype(np.uint16)
        path = os.path.join(args.out, "comarca_%s.png" % name)
        png16(path, v)
        meta["grids"][name] = dict(file=os.path.basename(path), size=n, step_m=step, x0_m=x0, y0_m=y0,
                                   source=hdr.get("coverage", source), prefilter_sigma_cells=sigma,
                                   height_min_m=round(float(h[~is_sea].min()), 1),
                                   height_max_m=round(float(h[~is_sea].max()), 1),
                                   sea_pixels=int(is_sea.sum()), filled_pixels=int(hole.sum()))
        print("comarca_%s: %d x %d every %g m, %d bytes, %.0f-%.0f m, %d sea, %d filled" % (
            name, n, n, step, os.path.getsize(path), h.min(), h.max(), is_sea.sum(), hole.sum()))
    if any(g["filled_pixels"] for g in meta["grids"].values()):
        meta["filled"] = ("[RECONSTRUCCION] cells where the IGN grid is 0 but not open sea (Portugal, "
                          "south-east corner) take the mean of the land around them")
    json.dump(meta, open(os.path.join(args.out, "comarca.json"), "w"), indent=2)


if __name__ == "__main__":
    main()
