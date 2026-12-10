"""Heightmap around a point from public Terrarium elevation tiles.

Downloads (or reads cached) zoom-15 Terrarium PNG tiles from the AWS Open Data
"Terrain Tiles" set, decodes them with the standard library only and writes a
square heightmap in metres, as JSON, for the visual mock-up (maqueta.html).

The tiles merge several public sources (SRTM, EU-DEM and others; see
docs/licencias.md). They are a preview only: the game will use the IGN PNOA
LiDAR model on the director's PC (docs/tareas-pc.md).

    python3 tools/maqueta/relieve.py --lat 42.6369 --lon -8.5524 --size 2400 \
        --cells 241 --cache /tmp/tiles --out heightmap.json
"""
from __future__ import annotations

import argparse
import json
import math
import struct
import urllib.request
import zlib
from pathlib import Path

ZOOM = 15
TILE = 256
URL = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{x}/{y}.png"


def decode_png_rgb(data: bytes) -> list[bytearray]:
    """Rows of an 8-bit RGB, non-interlaced PNG (the Terrarium format)."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos, idat, width, height = 8, b"", 0, 0
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            width, height, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or color != 2 or interlace != 0:
                raise ValueError("only 8-bit RGB non-interlaced PNG")
        elif kind == b"IDAT":
            idat += body
        pos += 12 + length
    raw = zlib.decompress(idat)
    stride = width * 3
    rows: list[bytearray] = []
    prev = bytearray(stride)
    for r in range(height):
        f = raw[r * (stride + 1)]
        line = bytearray(raw[r * (stride + 1) + 1:(r + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 3] if i >= 3 else 0
            b = prev[i]
            c = prev[i - 3] if i >= 3 else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line)
        prev = line
    return rows


def tile_heights(x: int, y: int, cache: Path) -> list[list[float]]:
    path = cache / f"t_{x}_{y}.png"
    if not path.exists():
        with urllib.request.urlopen(URL.format(z=ZOOM, x=x, y=y), timeout=30) as resp:
            path.write_bytes(resp.read())
    rows = decode_png_rgb(path.read_bytes())
    return [[row[i] * 256 + row[i + 1] + row[i + 2] / 256 - 32768 for i in range(0, TILE * 3, 3)] for row in rows]


def world_px(lat: float, lon: float) -> tuple[float, float]:
    n = 2 ** ZOOM * TILE
    x = (lon + 180) / 360 * n
    y = (1 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2 * n
    return x, y


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--lat", type=float, required=True)
    ap.add_argument("--lon", type=float, required=True)
    ap.add_argument("--size", type=float, default=2400, help="side of the square, metres")
    ap.add_argument("--cells", type=int, default=241, help="samples per side")
    ap.add_argument("--cache", type=Path, required=True, help="folder for downloaded tiles")
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)

    metres_per_px = 40075016.686 * math.cos(math.radians(args.lat)) / (2 ** ZOOM * TILE)
    cx, cy = world_px(args.lat, args.lon)
    half = args.size / 2 / metres_per_px
    tiles: dict[tuple[int, int], list[list[float]]] = {}

    def height_at(px: float, py: float) -> float:
        # Bilinear interpolation across tile borders.
        x0, y0 = math.floor(px), math.floor(py)
        fx, fy = px - x0, py - y0
        acc = 0.0
        for dx, dy, w in ((0, 0, (1 - fx) * (1 - fy)), (1, 0, fx * (1 - fy)), (0, 1, (1 - fx) * fy), (1, 1, fx * fy)):
            gx, gy = x0 + dx, y0 + dy
            key = (gx // TILE, gy // TILE)
            if key not in tiles:
                tiles[key] = tile_heights(key[0], key[1], args.cache)
            acc += w * tiles[key][gy % TILE][gx % TILE]
        return acc

    n = args.cells
    grid = []
    for j in range(n):  # north to south
        py = cy - half + 2 * half * j / (n - 1)
        grid.append([round(height_at(cx - half + 2 * half * i / (n - 1), py), 1) for i in range(n)])
    flat = [h for row in grid for h in row]
    doc = {"lat": args.lat, "lon": args.lon, "size_m": args.size, "cells": n,
           "min": min(flat), "max": max(flat), "center": grid[n // 2][n // 2],
           "source": "AWS Open Data Terrain Tiles (Terrarium, zoom 15)", "heights": grid}
    args.out.write_text(json.dumps(doc), encoding="utf-8")
    print(f"{n}x{n} samples over {args.size:.0f} m; heights {doc['min']:.0f}-{doc['max']:.0f} m; "
          f"centre {doc['center']:.0f} m; {len(tiles)} tiles")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
