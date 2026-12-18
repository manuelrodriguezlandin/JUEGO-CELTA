"""Heightmap of Castrolandin and Alto do Castro for an Unreal Landscape (16-bit PNG and RAW r16).

Source: IGN MDT05 (5 m grid, whole metres in the WCS; CC BY 4.0, "MDT05 (c) Instituto Geografico
Nacional"), downloaded with tools/render/bajar_datos.py into --lidar (mdt5.npy + mdt5_hdr.json).

Frame: the local frame of tools/render/geo.py (metres, x east, y north, origin at the centre of
the croa of Castrolandin as measured on the PNOA orthophoto), so the renders and the game share
coordinates. The heightmap rows run north -> south, so in Unreal +X = east and +Y = south.

Grid: SIZE x SIZE vertices every STEP metres, resampled bilinearly from the MDT05 after the same
gentle Gaussian smoothing the renders use (sigma 1.8 cells), which removes the 1 m terraces of the
integer elevations. The croa centre falls on vertex (CROA_COL, CROA_ROW).

Height encoding (Unreal: world_z_cm = loc_z + (v - 32768) * z_scale / 128):
  z_scale = Z_SCALE, loc_z = Z_MID_M * 100  =>  v = 32768 + (h - Z_MID_M) * 12800 / Z_SCALE
so an actor at the right location and scale has world Z = real altitude in cm (1 uu = 1 cm).

Needs numpy (the same venv as the renders). Usage:
  python tools/unreal/heightmap_castrolandin.py --lidar /tmp/castro-datos --out game/Content/Terreno
"""
import argparse
import json
import math
import os
import struct
import sys
import zlib

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "render"))
import geo  # noqa: E402

SIZE = 1009          # 8 x 8 components of 2 x 2 sections of 63 quads (8 * 126 + 1)
STEP = 2.0           # metres between vertices -> XY scale 200
CROA_COL, CROA_ROW = 460, 300   # vertex of the croa centre (Alto do Castro lands near 549, 709)
Z_SCALE = 100.0      # range 512 m (-11 to 501 m), step 1/128 m (7.8 mm); the crop spans 151-451 m
Z_MID_M = 245.0      # altitude of value 32768 (the top of the croa)
SITES = {            # local metres (geo.py); Alto do Castro as in tools/render/inicio.py
    "castrolandin": (0.0, 0.0),
    "alto_do_castro": (178.0, -818.0),
}


def png16(path, a):
    """Greyscale 16-bit PNG with the standard library (big-endian samples)."""
    h, w = a.shape
    raw = b"".join(b"\x00" + a[r].astype(">u2").tobytes() for r in range(h))

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 16, 0, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def local_of(col, row):
    return (col - CROA_COL) * STEP, (CROA_ROW - row) * STEP


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar", required=True, help="folder with mdt5.npy and mdt5_hdr.json")
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    near, _ = geo.load_grids(args.lidar) if os.path.exists(os.path.join(args.lidar, "far.npy")) else (None, None)
    if near is None:
        raise SystemExit("missing far.npy: run tools/render/bajar_datos.py first")
    raw = np.load(os.path.join(args.lidar, "mdt5.npy"))
    hdr = json.load(open(os.path.join(args.lidar, "mdt5_hdr.json")))
    cs = hdr["cellsize"]
    raw_grid = geo.Grid(raw, hdr["xllcorner"], hdr["yllcorner"] + cs * hdr["nrows"], cs, cs)

    cols, rows = np.meshgrid(np.arange(SIZE), np.arange(SIZE))
    x, y = local_of(cols, rows)
    h = near.sample(x.ravel(), y.ravel()).reshape(SIZE, SIZE)
    if not np.isfinite(h).all() or h.min() < 1:
        raise SystemExit("crop falls outside the MDT05 download")
    v = np.rint(32768 + (h - Z_MID_M) * 12800.0 / Z_SCALE)
    if v.min() < 0 or v.max() > 65535:
        raise SystemExit(f"heights {h.min():.1f}-{h.max():.1f} m do not fit Z_SCALE {Z_SCALE}")
    v = v.astype(np.uint16)

    base = os.path.join(args.out, f"castrolandin_{SIZE}")
    png16(base + ".png", v)
    v.astype("<u2").tofile(base + ".r16")

    sites = {}
    for k, (sx, sy) in SITES.items():
        lat, lon = geo.to_geo(sx, sy)
        hs = float(near.sample(np.array([sx]), np.array([sy]))[0])
        hr = float(raw_grid.sample(np.array([sx]), np.array([sy]))[0])
        sites[k] = dict(lat=round(lat, 6), lon=round(lon, 6), local_m=[sx, sy],
                        pixel=[CROA_COL + sx / STEP, CROA_ROW - sy / STEP],
                        unreal_cm=[round(sx * 100), round(-sy * 100), round(hs * 100)],
                        z_heightmap_m=round(hs, 2), z_mdt05_m=round(hr, 2))
    # the highest point near each croa (within 40 m), to compare with the published altitudes
    for k, (sx, sy) in SITES.items():
        d = np.hypot(x - sx, y - sy) < 40
        sites[k]["z_max_40m_m"] = round(float(h[d].max()), 2)

    lat_n, lon_w = geo.to_geo(*local_of(0, 0))
    lat_s, lon_e = geo.to_geo(*local_of(SIZE - 1, SIZE - 1))
    meta = dict(
        source="IGN MDT05 (CC BY 4.0, (c) Instituto Geografico Nacional), Gaussian sigma 1.8 cells",
        frame="tools/render/geo.py local metres; heightmap rows north->south; Unreal +X east, +Y south",
        size=SIZE, metres_per_pixel=STEP, extent_m=STEP * (SIZE - 1),
        bbox=dict(lat_n=round(lat_n, 6), lat_s=round(lat_s, 6), lon_w=round(lon_w, 6), lon_e=round(lon_e, 6)),
        height_min_m=round(float(h.min()), 2), height_max_m=round(float(h.max()), 2),
        unreal=dict(scale=[STEP * 100, STEP * 100, Z_SCALE],
                    location_cm=[-CROA_COL * STEP * 100, -CROA_ROW * STEP * 100, Z_MID_M * 100],
                    section_quads=63, sections_per_component="2x2", components="8x8",
                    formula="world_z_cm = loc_z + (v - 32768) * z_scale / 128"),
        sites=sites,
    )
    json.dump(meta, open(base + ".json", "w"), indent=2)
    print(json.dumps(meta, indent=2))
    print("PNG", os.path.getsize(base + ".png"), "bytes")


if __name__ == "__main__":
    main()
