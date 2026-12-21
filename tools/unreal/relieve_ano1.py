"""Relief of the year 1 (300 BC) for Castrolandin: the MDT05 heightmap without today's earthworks.

The fine relief (game/Content/Terreno/castrolandin_1009.png, tools/unreal/heightmap_castrolandin.py) is
the IGN MDT05 of today: it carries the finished defences of the castro and modern roads and tracks.
In the spring of 300 BC the defences are being started (docs/diseno/demo-unreal.md 12.2, R1 and R2).
This script writes the year-1 version as a DIFFERENCE from that heightmap, so the input is the MDT05
heightmap exactly as shipped and nothing else is re-derived:

1. Defences of today (castro band): the band around the edge of the croa (planta.RING, the top of the
   parapet traced on the PNOA orthophoto) is filled with the smoothest surface that meets the terrain
   around it (biharmonic fill: no bumps, and it keeps the slope at the edges of the band). Only on the
   arcs in ARCS: north (shoulder of the parapet), east (the hollow the MDT05 shows at s = 26-37 m
   outside the edge, probably the "small ditch to the east" of Ayan coord. 2002: 51; what rises behind
   it, natural neck or counterscarp, unknown) and south (the
   flat bench where the vehicle access and the modern cut reach the croa). The west arc is left alone:
   there the parapet "disappears, taking advantage of the steep slope" (Ayan coord. 2002: 51).
2. Modern roads and tracks: the road network of the IGN (INSPIRE transport WMS, CC BY 4.0)
   rasterised to the heightmap grid (castrolandin_1009_huellas.png, --bajar-huellas) and widened by
   ROAD_HALF_M, filled the same way; rivers stay fixed; change capped at ROAD_MAX_M.
   The face of the croa is kept: it may hold part of the parapet (Ayan's 7 m), but the MDT05 cannot
   separate it from the slope, so it is not touched until the LiDAR.
3. Only with --zanja (start of chapter 4, not the year 1: the core has no defence work in year 1, the
   enclosure is the chapter-4 work; Iria's review of 19-12): a trench being dug along the line of
   today's eastern ditch (TRENCH_AZ) with its spoil heaped on the inside, where the parapet will rise
   (bank volume = BULKING x trench volume).
4. Alto do Castro (0.84 km SSE) as it is in the 300 BC, its phase 2 (docs/historia/castros/alto-do-castro.md;
   demo-unreal.md 12.3): its ditches and its terraces are cut into the relief (tools/render/alto_castro.py
   carve: the terraces to platforms by cut and fill, then the ditches, which only lower the ground; the parapet
   bank and the houses are meshes, tools/render/alto_juego.py). Unlike Castrolandin (R1), Alto already has its
   defences in the year 1. --sin-alto leaves its ground as the MDT05 (the "before").
5. Nothing changes within EDGE_KEEP_M of the crop's edge, so the 2016 border vertices the comarca ring
   (relieve_lejano.py) is sewn to stay identical (checked).

Output: castrolandin_1009_ano1.png (16-bit, value = 32768 + change in heightmap steps of 1/128 m;
relieve_castrolandin.Relief(variant="ano1") adds it) and castrolandin_1009_ano1.json (parameters,
sources and what changed). Everything is [RECONSTRUCCION]: docs/arte/relieve-ano-1.md.

Needs numpy (the render venv; Pillow only for --previa). Usage:
  python tools/unreal/relieve_ano1.py --bajar-huellas         # once: road and river mask from the IGN
  python tools/unreal/relieve_ano1.py                          # writes the year-1 difference (no trench;
                                                               # with the ditches and terraces of Alto do Castro)
  python tools/unreal/relieve_ano1.py --previa DIR             # plus before/after relief images
  python tools/unreal/relieve_ano1.py --png-completo FILE.png  # plus the whole year-1 heightmap
  python tools/unreal/relieve_ano1.py --zanja                  # start of chapter 4: plus the trench begun
                                                               # (overwrites the same files: not for Unreal's year 1)
"""
from __future__ import annotations

import argparse
import json
import math
import os
import struct
import sys
import urllib.request
import zlib

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "render"))
import relieve_castrolandin as rc  # noqa: E402
import geo  # noqa: E402
import planta  # noqa: E402
import alto_castro  # noqa: E402

BASE = rc.BASE
VARIANT = "ano1"
OUT = BASE + "_" + VARIANT                     # .png (difference) and .json
MASK = BASE + "_huellas.png"                   # 0 nothing, 1 road or track, 2 river
STEP_M = 2.0
CROA_COL, CROA_ROW = rc.CROA_PIXEL
RING_SUB = 8                                   # as tools/render/build.py

# Castro band: arcs by azimuth from the centre of the ring (degrees from north, clockwise), with the
# outer limit of the fill in metres outside the edge of the croa. The inner limit is S_IN_M inside.
S_IN_M = 8.0
ARCS = (
    (330.0, 50.0, 24.0, "norte: hombro del parapeto (Ayan coord. 2002: 51); el MDT05 no lo separa de la ladera"),
    (50.0, 150.0, 60.0, "este: hondonada medida en el MDT05 (s = 26-37 m), probablemente el pequeno foso de Ayan; lo que sube detras, sin saber"),
    (150.0, 215.0, 40.0, "sur: rellano de s = 10-30 m, acceso de vehiculos y pista que corta las defensas"),
)
# West, 215-330: untouched (no parapet there, Ayan coord. 2002: 51).

ROAD_HALF_M = 8.0      # road line -> corridor: carriageway, cut and fill, and the MDT05 smoothing (sigma ~9 m)
ROAD_MAX_M = 3.0       # cap of the change on a road corridor
EDGE_KEEP_M = 80.0     # no change this close to the edge of the crop

# Year-1 works on the line of today's eastern ditch: (azimuth, metres outside the edge of the croa),
# measured on the MDT05 (minimum against the chord of each profile, raw and heightmap agree).
DITCH_LINE = ((70.0, 30.0), (80.0, 34.0), (90.0, 36.0), (100.0, 36.0), (110.0, 32.0), (120.0, 27.0),
              (130.0, 23.0))
TRENCH_AZ = (84.0, 118.0)   # the stretch begun: across the neck to the east (about 35 m)
TRENCH_DEPTH_M = 1.2
TRENCH_TOP_HALF_M = 2.0
TRENCH_FLOOR_HALF_M = 0.8
TRENCH_END_M = 4.0          # ragged, shallower ends where the digging has got to
BANK_OFFSET_M = 4.6         # centre of the spoil bank, inside the trench centre line (towards the croa)
BANK_HALF_M = 2.6
BULKING = 1.15              # loose earth takes more room than in the ground
ARC_M_PER_RAD = 62.0        # distance of the trench line from the ring centre: degrees -> metres along it

# Roads and tracks: the INSPIRE road network of the IGN (lines only, transparent ground). Rivers: the
# blue lines of the IGN Base map.
WMS_ROADS = ("https://servicios.idee.es/wms-inspire/transportes?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap"
             "&LAYERS=TN.RoadTransportNetwork.RoadLink&STYLES=&CRS=EPSG:4258&FORMAT=image/png&TRANSPARENT=TRUE")
WMS_BASE = ("https://www.ign.es/wms-inspire/ign-base?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap"
            "&LAYERS=IGNBaseTodo-nofondo&STYLES=&CRS=EPSG:4258&FORMAT=image/png&TRANSPARENT=TRUE")
USER_AGENT = "Mozilla/5.0 (compatible; relieve-ano1/1.0)"


# ---------------------------------------------------------------------------------------------- io

def _png(path, rows_bytes, w, h, depth):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + r for r in rows_bytes)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, 0, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def write_png16(path, a):
    h, w = a.shape
    _png(path, [a[r].astype(">u2").tobytes() for r in range(h)], w, h, 16)


def write_png8(path, a):
    h, w = a.shape
    _png(path, [a[r].astype(np.uint8).tobytes() for r in range(h)], w, h, 8)


def read_png8(path):
    with open(path, "rb") as f:
        data = f.read()
    pos, idat, header = 8, [], None
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
    w, h, depth, colour = header[:4]
    if depth != 8 or colour != 0:
        raise ValueError("%s: expected 8-bit greyscale" % path)
    raw = np.frombuffer(zlib.decompress(b"".join(idat)), np.uint8).reshape(h, w + 1)
    if raw[:, 0].any():
        raise ValueError("%s: only PNG filter 0 is read" % path)
    return raw[:, 1:].copy()


def load_base():
    _, _, rows = rc.read_png16(BASE + ".png")
    return np.array(rows, dtype=np.int64)


def heights_m(v):
    return rc.Z_MID_M + (v - 32768) / rc.Z_STEP_PER_M


# -------------------------------------------------------------------------------------- geometry

def grid_xy(n):
    cols, rows = np.meshgrid(np.arange(n), np.arange(n))
    return (cols - CROA_COL) * STEP_M, (CROA_ROW - rows) * STEP_M


def ring_local():
    """Edge of the croa (planta.RING) as the closed Catmull-Rom curve of tools/render/build.py."""
    P = np.array([geo.ortho_px_to_local(px, py) for px, py in planta.RING])
    out, n = [], len(P)
    for i in range(n):
        p0, p1, p2, p3 = P[(i - 1) % n], P[i], P[(i + 1) % n], P[(i + 2) % n]
        for t in np.linspace(0, 1, RING_SUB, endpoint=False):
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    return np.array(out)


def signed_distance(x, y, poly):
    """Distance to a closed polygon, negative inside."""
    d = np.full(x.shape, np.inf)
    inside = np.zeros(x.shape, bool)
    for a, b in zip(poly, np.roll(poly, -1, axis=0)):
        ab = b - a
        t = np.clip(((x - a[0]) * ab[0] + (y - a[1]) * ab[1]) / (ab @ ab), 0, 1)
        d = np.minimum(d, np.hypot(x - a[0] - t * ab[0], y - a[1] - t * ab[1]))
        if a[1] != b[1]:
            cross = ((a[1] > y) != (b[1] > y)) & (x < a[0] + (y - a[1]) * ab[0] / ab[1])
            inside ^= cross
    return np.where(inside, -d, d)


def azimuth(x, y, c):
    return (np.degrees(np.arctan2(x - c[0], y - c[1])) + 360.0) % 360.0


def in_arc(az, a0, a1):
    return (az >= a0) & (az < a1) if a0 < a1 else (az >= a0) | (az < a1)


def point_at(ring, c, az, s):
    """Point at azimuth az (from c) that lies s metres outside the edge of the croa."""
    a = math.radians(az)
    d = np.arange(0.0, 200.0, 0.1)
    x, y = c[0] + np.sin(a) * d, c[1] + np.cos(a) * d
    sd = signed_distance(x, y, ring)
    k = int(np.argmax(sd >= s))
    return np.array([x[k], y[k]])


def polyline_distance(x, y, poly):
    """Distance to an open polyline and the arc length (m) of the nearest point."""
    best = np.full(x.shape, np.inf)
    along = np.zeros(x.shape)
    seg = np.linalg.norm(np.diff(poly, axis=0), axis=1)
    cum = np.concatenate([[0.0], np.cumsum(seg)])
    for i in range(len(poly) - 1):
        a, ab = poly[i], poly[i + 1] - poly[i]
        t = np.clip(((x - a[0]) * ab[0] + (y - a[1]) * ab[1]) / (ab @ ab), 0, 1)
        d = np.hypot(x - a[0] - t * ab[0], y - a[1] - t * ab[1])
        m = d < best
        best[m] = d[m]
        along[m] = cum[i] + t[m] * seg[i]
    return best, along, cum[-1]


def dilate(mask, r):
    """Binary dilation with a disc of r pixels (numpy only)."""
    out = mask.copy()
    n = mask.shape[0]
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            if dx * dx + dy * dy > r * r or (dx == 0 and dy == 0):
                continue
            src = mask[max(0, -dy):n - max(0, dy), max(0, -dx):n - max(0, dx)]
            out[max(0, dy):n - max(0, -dy), max(0, dx):n - max(0, -dx)] |= src
    return out


# ---------------------------------------------------------------------------------- biharmonic

def lap(a):
    out = -4.0 * a
    out[1:] += a[:-1]
    out[:-1] += a[1:]
    out[:, 1:] += a[:, :-1]
    out[:, :-1] += a[:, 1:]
    return out


def biharmonic_fill(h, unknown, tol=1e-7, max_iter=6000):
    """Least squares of the Laplacian over every pixel that touches an unknown (conjugate gradient)."""
    rows = dilate(unknown, 1)
    z = h.copy()
    z[unknown] = 0.0
    b = lap(z) * rows
    rhs = -lap(b)[unknown]

    def op(u):
        w = np.zeros_like(h)
        w[unknown] = u
        return lap(lap(w) * rows)[unknown]

    u = h[unknown].copy()
    r = rhs - op(u)
    p = r.copy()
    rr = r @ r
    norm = math.sqrt(rhs @ rhs) or 1.0
    it = 0
    for it in range(1, max_iter + 1):
        ap = op(p)
        alpha = rr / (p @ ap)
        u += alpha * p
        r -= alpha * ap
        rr_new = r @ r
        if math.sqrt(rr_new) / norm < tol:
            break
        p = r + (rr_new / rr) * p
        rr = rr_new
    out = h.copy()
    out[unknown] = u
    return out, it, math.sqrt(rr) / norm


# ------------------------------------------------------------------------------------- masks

def download_mask():
    """Road (1) and river (2) pixels of the IGN maps over the crop, on the heightmap grid."""
    meta = json.load(open(BASE + ".json", encoding="utf-8"))
    n = meta["size"]
    half = STEP_M / 2.0
    x0, y1 = (0 - CROA_COL) * STEP_M - half, (CROA_ROW - 0) * STEP_M + half
    x1, y0 = (n - 1 - CROA_COL) * STEP_M + half, (CROA_ROW - (n - 1)) * STEP_M - half
    lat0, lon0 = geo.to_geo(x0, y0)
    lat1, lon1 = geo.to_geo(x1, y1)
    w = 2 * n          # 1 m per pixel
    import io
    from PIL import Image  # only here

    def get(base):
        url = "%s&BBOX=%.7f,%.7f,%.7f,%.7f&WIDTH=%d&HEIGHT=%d" % (base, lat0, lon0, lat1, lon1, w, w)
        print("WMS:", url)
        req = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
        return np.asarray(Image.open(io.BytesIO(urllib.request.urlopen(req, timeout=300).read())).convert("RGBA")).astype(float)

    a = get(WMS_ROADS)
    # every drawn line; not the black letters of the few labels
    road = (a[..., 3] > 40) & (a[..., :3].max(-1) > 90)
    road = drop_specks(road, 20)
    a = get(WMS_BASE)
    river = ((a[..., 2] - a[..., 0]) > 25) & (a[..., 2] > 150) & (a[..., 3] > 40)
    road2 = road.reshape(n, 2, n, 2).any(axis=(1, 3))
    river2 = river.reshape(n, 2, n, 2).any(axis=(1, 3))
    m = np.zeros((n, n), np.uint8)
    m[road2] = 1
    m[river2] = 2
    write_png8(MASK, m)
    print("mask", MASK, "roads %.1f %%, rivers %.2f %%" % (100 * road2.mean(), 100 * river2.mean()),
          os.path.getsize(MASK), "bytes")


def drop_specks(mask, min_px):
    """Remove connected groups (8-neighbours) smaller than min_px pixels."""
    h, w = mask.shape
    seen = np.zeros_like(mask)
    keep = np.zeros_like(mask)
    ys, xs = np.nonzero(mask)
    for y0, x0 in zip(ys.tolist(), xs.tolist()):
        if seen[y0, x0]:
            continue
        stack, comp = [(y0, x0)], []
        seen[y0, x0] = True
        while stack:
            y, x = stack.pop()
            comp.append((y, x))
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < h and 0 <= xx < w and mask[yy, xx] and not seen[yy, xx]:
                        seen[yy, xx] = True
                        stack.append((yy, xx))
        if len(comp) >= min_px:
            for y, x in comp:
                keep[y, x] = True
    return keep


# ------------------------------------------------------------------------------------- build

def build(trench=False, alto=True):
    v = load_base()
    n = v.shape[0]
    h = heights_m(v.astype(float))
    x, y = grid_xy(n)
    ring = ring_local()
    c = ring.mean(axis=0)

    win = (np.abs(x - c[0]) < 160) & (np.abs(y - c[1]) < 160)
    s = np.full(h.shape, np.inf)
    s[win] = signed_distance(x[win], y[win], ring)
    az = azimuth(x, y, c)
    band = np.zeros(h.shape, bool)
    for a0, a1, s_out, _why in ARCS:
        band |= in_arc(az, a0, a1) & (s > -S_IN_M) & (s < s_out)

    mask = read_png8(MASK)
    if mask.shape != h.shape:
        raise SystemExit("%s is %r, the heightmap %r" % (MASK, mask.shape, h.shape))
    road_line = mask == 1
    river = dilate(mask == 2, 1)
    roads = dilate(road_line, int(round(ROAD_HALF_M / STEP_M)))
    rows, cols = np.mgrid[0:n, 0:n]
    keep_px = int(round(EDGE_KEEP_M / STEP_M))
    interior = (rows >= keep_px) & (rows < n - keep_px) & (cols >= keep_px) & (cols < n - keep_px)

    unknown = (band | roads) & ~river & interior
    filled, iters, resid = biharmonic_fill(h, unknown)
    change = filled - h
    road_only = unknown & ~band
    capped = int((np.abs(change[road_only]) > ROAD_MAX_M).sum())
    change[road_only] = np.clip(change[road_only], -ROAD_MAX_M, ROAD_MAX_M)

    # Year-1 works on the line of today's eastern ditch.
    pts = np.array([point_at(ring, c, a, d) for a, d in DITCH_LINE])
    near = (np.abs(x - c[0]) < 120) & (np.abs(y - c[1]) < 120)
    dt, along, length = polyline_distance(x[near], y[near], pts)
    az_n = az[near]
    a0, a1 = TRENCH_AZ
    # shallower ends where the digging has got to
    t_in = np.clip(np.minimum(az_n - a0, a1 - az_n) * (math.pi / 180.0) * ARC_M_PER_RAD / TRENCH_END_M, 0, 1)
    wall = np.clip((TRENCH_TOP_HALF_M - dt) / (TRENCH_TOP_HALF_M - TRENCH_FLOOR_HALF_M), 0, 1)
    floor = 1.0 + 0.08 * np.sin(along * 1.9) * np.sin(along * 0.7 + 0.5)
    dig = TRENCH_DEPTH_M * floor * wall ** 1.3 * t_in ** 0.8
    # bank: inside the trench line, towards the croa (signed distance smaller than on the line)
    inward = s[near] < np.interp(az_n, [a for a, _ in DITCH_LINE], [d for _, d in DITCH_LINE])
    db = np.abs(dt - BANK_OFFSET_M)
    bank_shape = np.where(inward, np.clip(1.0 - (db / BANK_HALF_M) ** 2, 0, 1) ** 0.6, 0.0)
    bank_shape *= np.clip(np.minimum(az_n - (a0 - 2.0), (a1 + 2.0) - az_n) * (math.pi / 180.0) * ARC_M_PER_RAD / 6.0, 0, 1)
    bank_shape *= 0.85 + 0.15 * np.sin(along * 1.3 + 1.1) * np.sin(along * 0.45)   # tipped basket by basket
    cell = STEP_M * STEP_M
    trench_m3 = float(dig.sum() * cell)
    bank_h = BULKING * trench_m3 / max(float(bank_shape.sum() * cell), 1e-9)
    works = np.zeros(h.shape)
    if trench:
        works[near] = bank_shape * bank_h - dig
    else:
        trench_m3, bank_h = 0.0, 0.0

    # Alto do Castro, phase 2: its terraces and ditches on the ground as it is after the steps above.
    bank_m3 = float((works > 0).sum() and works[works > 0].sum() * cell)
    alto_info = None
    if alto:
        near_alto = (np.abs(x - alto_castro.ORIGIN[0]) < 130) & (np.abs(y - alto_castro.ORIGIN[1]) < 130)
        rows_a = np.flatnonzero(near_alto.any(axis=1))
        cols_a = np.flatnonzero(near_alto.any(axis=0))
        sl = (slice(rows_a[0], rows_a[-1] + 1), slice(cols_a[0], cols_a[-1] + 1))
        h_now = h + change + works
        carved, alto_info = alto_castro.carve(h_now[sl], x[sl], y[sl], STEP_M)
        works[sl] += carved - h_now[sl]

    delta = np.rint((change + works) * rc.Z_STEP_PER_M).astype(np.int64)
    delta[~interior] = 0
    v_new = np.clip(v + delta, 0, 65535)
    delta = v_new - v
    return dict(v=v, v_new=v_new, delta=delta, h=h, band=band, roads=road_only, unknown=unknown, works=works,
                change=change, iters=iters, resid=resid, capped=capped, trench_m3=trench_m3, bank_h=bank_h,
                bank_m3=bank_m3, trench_line=pts,
                ring=ring, centre=c, river=river, alto=alto_info)


def summary(r):
    cell = STEP_M * STEP_M
    d = r["delta"] / rc.Z_STEP_PER_M
    band, roads = r["band"], r["roads"]
    n = d.shape[0]
    edge = np.concatenate([d[0], d[-1], d[:, 0], d[:, -1]])
    sites = {}
    meta = json.load(open(BASE + ".json", encoding="utf-8"))
    for k, site in meta["sites"].items():
        col, row = (int(round(p)) for p in site["pixel"])
        sites[k] = round(float(d[row, col]), 3)

    def stats(m):
        if not m.any():
            return {}
        return dict(px=int(m.sum()), area_m2=int(m.sum() * cell), cut_m3=int(-d[m][d[m] < 0].sum() * cell),
                    fill_m3=int(d[m][d[m] > 0].sum() * cell), max_up_m=round(float(d[m].max()), 2),
                    max_down_m=round(float(d[m].min()), 2), mean_abs_m=round(float(np.abs(d[m]).mean()), 2))

    no_works = r["works"] == 0
    alto = r.get("alto")
    return dict(
        alto_do_castro=(dict(alto, what="terraces cut and filled to platforms, then the ditches (tools/render/alto_castro.py)")
                        if alto else None),
        castro_band=stats(band & no_works), roads=stats(roads & no_works),
        works=dict(trench_m3=int(r["trench_m3"]), bank_m3=int(r["bank_m3"]), bank_crest_m=round(r["bank_h"], 2),
                   trench_line_local_m=[[round(float(a), 1), round(float(b), 1)] for a, b in r["trench_line"]]),
        solver=dict(iterations=r["iters"], relative_residual=float("%.2e" % r["resid"]), road_cells_capped=r["capped"]),
        border_max_change_m=float(np.abs(edge).max()), sites_change_m=sites,
        changed_px=int((r["delta"] != 0).sum()), size=n)


def write(r):
    write_png16(OUT + ".png", (r["delta"] + 32768).astype(np.uint16))
    meta = dict(
        variant=VARIANT,
        base=os.path.basename(BASE),
        what="Difference from the base heightmap: v_ano1 = v_base + (v - 32768); same units (1/128 m)",
        source=("IGN MDT05 heightmap of tools/unreal/heightmap_castrolandin.py (CC BY 4.0, (c) Instituto "
                "Geografico Nacional); roads of the IGN INSPIRE transport WMS and rivers of the IGN Base map (CC BY 4.0, "
                "(c) IGN); edge of the croa from tools/render/planta.py (PNOA orthophoto)"),
        certainty="RECONSTRUCCION (docs/arte/relieve-ano-1.md)",
        parameters=dict(S_IN_M=S_IN_M, ARCS=[list(a) for a in ARCS], ROAD_HALF_M=ROAD_HALF_M, ROAD_MAX_M=ROAD_MAX_M,
                        EDGE_KEEP_M=EDGE_KEEP_M, DITCH_LINE=[list(p) for p in DITCH_LINE], TRENCH_AZ=list(TRENCH_AZ),
                        TRENCH_DEPTH_M=TRENCH_DEPTH_M, TRENCH_TOP_HALF_M=TRENCH_TOP_HALF_M,
                        TRENCH_FLOOR_HALF_M=TRENCH_FLOOR_HALF_M, BANK_OFFSET_M=BANK_OFFSET_M,
                        BANK_HALF_M=BANK_HALF_M, BULKING=BULKING, trench=bool(r["trench_m3"]),
                        alto_do_castro=bool(r.get("alto"))),
        summary=summary(r),
    )
    with open(OUT + ".json", "w", encoding="utf-8") as f:
        json.dump(meta, f, indent=2)
        f.write("\n")
    return meta


def previews(r, out_dir):
    """Hill shading and local relief (h minus a 24 m blur) around the castro, before and after."""
    from PIL import Image, ImageDraw
    os.makedirs(out_dir, exist_ok=True)
    R = 125     # pixels: +-250 m around the croa
    sl = (slice(CROA_ROW - R, CROA_ROW + R), slice(CROA_COL - R, CROA_COL + R))

    def blur(a, sigma):
        k = np.exp(-0.5 * (np.arange(-3 * int(sigma) - 1, 3 * int(sigma) + 2) / sigma) ** 2)
        k /= k.sum()
        p = np.pad(a, len(k) // 2, mode="edge")
        b = np.apply_along_axis(lambda m: np.convolve(m, k, "valid"), 0, p)
        return np.apply_along_axis(lambda m: np.convolve(m, k, "valid"), 1, b)

    def shade(hh):
        gy, gx = np.gradient(hh * 2.0, STEP_M)
        nx, ny = -gx, gy
        nrm = np.sqrt(nx ** 2 + ny ** 2 + 1)
        az, alt = math.radians(315), math.radians(40)
        return np.clip((nx * math.sin(az) * math.cos(alt) + ny * math.cos(az) * math.cos(alt) + math.sin(alt)) / nrm, 0, 1)

    imgs = []
    for tag, v in (("antes", r["v"]), ("despues", r["v_new"])):
        hh = heights_m(v.astype(float))
        lrm = (hh - blur(hh, 12.0))[sl]
        t = np.clip(lrm / 1.5, -1, 1)
        rgb = np.stack([np.where(t > 0, 1, 1 + t), 1 - np.abs(t), np.where(t < 0, 1, 1 - t)], -1)
        rgb *= (0.55 + 0.45 * shade(hh)[sl])[..., None]
        hs = hh[sl]
        line = (np.floor(hs) != np.floor(np.roll(hs, 1, 0))) | (np.floor(hs) != np.floor(np.roll(hs, 1, 1)))
        rgb[line] *= 0.7
        im = Image.fromarray((np.clip(rgb, 0, 1) * 255).astype(np.uint8)).resize((4 * R, 4 * R), Image.NEAREST)
        d = ImageDraw.Draw(im)
        pts = [((xx / STEP_M + CROA_COL - (CROA_COL - R)) * 2, ((CROA_ROW - yy / STEP_M) - (CROA_ROW - R)) * 2)
               for xx, yy in np.vstack([r["ring"], r["ring"][:1]])]
        d.line(pts, fill=(0, 110, 0), width=1)
        d.text((8, 8), "%s  (+-250 m, curvas 1 m; rojo alto, azul hondo)" % tag, fill=(0, 0, 0))
        imgs.append(im)
        im.save(os.path.join(out_dir, "relieve-%s.png" % tag))
    both = Image.new("RGB", (imgs[0].width * 2 + 10, imgs[0].height), (255, 255, 255))
    both.paste(imgs[0], (0, 0))
    both.paste(imgs[1], (imgs[0].width + 10, 0))
    both.save(os.path.join(out_dir, "relieve-antes-despues.png"))
    dd = r["delta"][sl] / rc.Z_STEP_PER_M
    t = np.clip(dd / 2.0, -1, 1)
    rgb = np.stack([np.where(t > 0, 1, 1 + t), 1 - np.abs(t), np.where(t < 0, 1, 1 - t)], -1)
    Image.fromarray((rgb * 255).astype(np.uint8)).resize((4 * R, 4 * R), Image.NEAREST).save(
        os.path.join(out_dir, "relieve-cambio.png"))
    dd = r["delta"] / rc.Z_STEP_PER_M
    t = np.clip(dd / 2.0, -1, 1)
    rgb = np.stack([np.where(t > 0, 1, 1 + t), 1 - np.abs(t), np.where(t < 0, 1, 1 - t)], -1)
    Image.fromarray((rgb * 255).astype(np.uint8)).save(os.path.join(out_dir, "relieve-cambio-recorte.png"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--bajar-huellas", action="store_true", help="download the IGN Base road and river mask")
    ap.add_argument("--previa", metavar="DIR", help="write before/after relief images here")
    ap.add_argument("--png-completo", metavar="FILE", help="also write the whole year-1 heightmap (16-bit PNG)")
    ap.add_argument("--sin-alto", action="store_true",
                    help="leave the ground of Alto do Castro as the MDT05 (no ditches nor terraces cut)")
    ap.add_argument("--zanja", action="store_true",
                    help="start of chapter 4: add the trench begun and its spoil (not the year 1)")
    args = ap.parse_args()
    if args.bajar_huellas:
        download_mask()
    r = build(trench=args.zanja, alto=not args.sin_alto)
    meta = write(r)
    print(json.dumps(meta["summary"], indent=2))
    if meta["summary"]["border_max_change_m"] != 0.0:
        raise SystemExit("the border changed: the comarca ring would no longer be sewn")
    print("wrote", OUT + ".png", os.path.getsize(OUT + ".png"), "bytes")
    if args.png_completo:
        write_png16(args.png_completo, r["v_new"].astype(np.uint16))
    if args.previa:
        previews(r, args.previa)


if __name__ == "__main__":
    main()
