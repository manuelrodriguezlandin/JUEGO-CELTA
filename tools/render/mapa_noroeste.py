"""The illustrated map of the whole Northwest (decision 0054 §6: the map at several scales, thinking of a
future map of the Northwest), in the same hand as the comarca sheet (mapa_ilustrado.py): ink, washed
colour, engraved clouds for what nobody has seen, and the names left to the template (S22, «escala=noroeste»).

What the map says (year 1, 300 BC, from Castrolandín):
  - seen and known: only the comarca round Castrolandín and the old castro (Alto do Castro);
  - heard of (a pale veil): the valleys and the coast a few days away: the Umia, the Ulla, the rías
    of Arousa and Pontevedra, down towards the lower Minius;
  - unknown (clouds): everything else. The peoples' names float over the fog in the template, pale,
    with a soft stain only where the sources place them (pueblos-y-onomastica.md §2).

Data:
  - relief and coast: MDT200 © IGN (CC BY 4.0) for Spain, and the Copernicus DEM GLO-90 for northern
    Portugal (the IGN grid stops at the border), both from bajar_datos.py --noroeste;
  - rivers traced from that relief (priority flood, D8, contributing area), not from a hydrography layer;
  - castros: data/yacimientos.json.
Reconstruction: the land cover (oak wood and heath, after the pollen and charcoal of the comarca), the
fog and how far each place is known. The coast is today's: the sea level of 300 BC was close to today's,
but the rías have filled a little; the Antela lagoon (A Limia), drained from 1958, is drawn back (reconstruction).

  python3 tools/render/mapa_noroeste.py --datos /tmp/castro-datos   # -> docs/maquetas/menus/v5/ilus-noroeste.jpg
"""
import argparse
import heapq
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402
from PIL import Image, ImageDraw, ImageFilter  # noqa: E402

import acuarela  # noqa: E402
import geo  # noqa: E402
import mapa  # noqa: E402
import mapa_ilustrado as mi  # noqa: E402

W, H = mi.W, mi.H
DEST = mi.DEST
LAT_T, LAT_B = 43.86, 41.22
KM_LAT, KM_LON0 = 110.574, 111.320
KM_PX = (LAT_T - LAT_B) * KM_LAT / H                       # about 0.162 km per pixel of the 3200 x 1800 sheet
COSL = math.cos(math.radians(42.55))
LON_L = -10.10
LON_R = LON_L + W * KM_PX / (KM_LON0 * COSL)
INK = mi.INK
PAPER = mi.PAPER
HOME = geo.to_geo(0.0, 0.0)                                 # Castrolandín (lat, lon)


def P(lat, lon):
    """Geographic -> sheet pixels (plate carrée with its standard parallel at 42.55 N)."""
    return (lon - LON_L) * KM_LON0 * COSL / KM_PX, (LAT_T - lat) * KM_LAT / KM_PX


def latlon_grid(w, h):
    lon = LON_L + (np.arange(w) + 0.5) * (LON_R - LON_L) / w
    lat = LAT_T - (np.arange(h) + 0.5) * (LAT_T - LAT_B) / h
    return np.meshgrid(lat, lon, indexing="ij")


# ---------------------------------------------------------------- the relief: IGN for Spain, GLO-90 for Portugal
def _bilinear(a, valid, lat, lon, lat_top, lon_left, dlat, dlon):
    """Bilinear sample that ignores invalid cells (so a coast or a border is not dragged to 0)."""
    fr = (lat_top - lat) / dlat - 0.5
    fc = (lon - lon_left) / dlon - 0.5
    inside = (fr >= 0) & (fc >= 0) & (fr < a.shape[0] - 1) & (fc < a.shape[1] - 1)
    r0 = np.clip(np.floor(fr).astype(int), 0, a.shape[0] - 2)
    c0 = np.clip(np.floor(fc).astype(int), 0, a.shape[1] - 2)
    tr, tc = np.clip(fr - r0, 0, 1), np.clip(fc - c0, 0, 1)
    num = np.zeros(lat.shape)
    den = np.zeros(lat.shape)
    for dr, dc, wgt in ((0, 0, (1 - tr) * (1 - tc)), (1, 0, tr * (1 - tc)), (0, 1, (1 - tr) * tc), (1, 1, tr * tc)):
        v = valid[r0 + dr, c0 + dc]
        num += a[r0 + dr, c0 + dc] * v * wgt
        den += v * wgt
    z = np.where(den > 0, num / np.maximum(den, 1e-9), 0.0)
    return z * inside, den * inside


def relief(datos, w, h):
    """Elevation (m) and land mask on a w x h grid of the sheet."""
    lat, lon = latlon_grid(w, h)
    ign = np.load(os.path.join(datos, "mdt200.npy")).astype(float)
    hd = json.load(open(os.path.join(datos, "mdt200_hdr.json")))
    zi, fi = _bilinear(ign, ign != 0, lat, lon, hd["lat_top"], hd["lon_left"], hd["dlat"], hd["dlon"])
    cop = np.zeros((2400, 3600), np.float32)
    for la in (41, 42):
        for lo in (9, 8, 7):
            t = np.load(os.path.join(datos, f"cop_N{la}_W{lo}.npy"))
            r = (42 - la) * 1200
            c = (9 - lo) * 1200
            cop[r:r + 1200, c:c + 1200] = t
    zc, fc = _bilinear(cop.astype(float), cop > 0.5, lat, lon, 43.0, -9.0, 1 / 1200, 1 / 1200)
    land_i = fi > 0.5
    land = land_i | (fc > 0.5)
    # a river flattened to sea level in the GLO-90 (the lower Minius, on the border) is not sea: water
    # narrower than about 5 px (800 m) is given back to the land, so the drainage carries on to the mouth
    sea = ~land
    core = mi._erosion_depth(sea, 4) >= 3
    sea_open = (acuarela.blur(core.astype(float), 2.5) > 0.04) & sea
    river_bed = sea & ~sea_open
    land = ~sea_open
    z = np.where(land_i, zi, np.where(fc > 0.5, zc, 0.0))
    z = np.where(river_bed, np.maximum(z, 1.0), z)
    return np.maximum(z, 1.0) * land, land


def drainage(z, land, cell_km2):
    """Priority flood from the sea and the edge of the sheet, D8 receivers and contributing area (km2)."""
    nr, nc = z.shape
    done = ~land.copy()
    recv = np.full(nr * nc, -1, np.int64)
    heap = []
    sea = ~land
    border = np.zeros_like(land)
    border[0, :] = border[-1, :] = border[:, 0] = border[:, -1] = True
    coast = land & (border | (acuarela.blur(sea.astype(float), 1) > 0.01))
    for r, c in zip(*np.nonzero(coast)):
        heap.append((z[r, c], int(r) * nc + int(c)))
        done[r, c] = True
    heapq.heapify(heap)
    order = []
    zf = z.tolist()
    dn = done.tolist()
    D8 = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]
    while heap:
        hgt, i = heapq.heappop(heap)
        order.append(i)
        r, c = divmod(i, nc)
        for dr, dc in D8:
            rr, cc = r + dr, c + dc
            if 0 <= rr < nr and 0 <= cc < nc and not dn[rr][cc]:
                dn[rr][cc] = True
                v = zf[rr][cc]
                if v < hgt:
                    v = hgt
                    zf[rr][cc] = v
                recv[rr * nc + cc] = i
                heapq.heappush(heap, (v, rr * nc + cc))
    acc = np.full(nr * nc, cell_km2)
    rl = recv.tolist()
    al = acc.tolist()
    for i in reversed(order):
        j = rl[i]
        if j >= 0:
            al[j] += al[i]
    return np.array(rl), np.array(al)


def prepare(datos, cache):
    z, land = relief(datos, W, H)
    # rivers on a grid half as fine (326 m)
    z2 = z.reshape(H // 2, 2, W // 2, 2).mean(axis=(1, 3))
    l2 = land.reshape(H // 2, 2, W // 2, 2).mean(axis=(1, 3)) > 0.5
    cell = (2 * KM_PX) ** 2
    recv, acc = drainage(z2, l2, cell)
    np.savez_compressed(cache, z=z.astype(np.float32), land=land, recv=recv, acc=acc.astype(np.float32))
    return z, land, recv, acc


# ---------------------------------------------------------------- how far the people of Castrolandín know the land
HEARD_H = 30.0          # hours of walking and km in a straight line: beyond, nobody of Castrolandín
HEARD_KM = 230.0       # knows anyone who has been (reconstruction)


def knowledge(z, land):
    """Four grades (P430): 0 seen lately, 1 known, 2 heard of, 3 unknown, on a 1.3 km grid of walking
    time (Tobler) from Castrolandín; along the coast a boat or a walk on the shore is as quick as the
    land (cabotage is a reconstruction); the open sea is not travelled."""
    k = 8
    zc = z.reshape(H // k, k, W // k, k).mean(axis=(1, 3))
    lc = land.reshape(H // k, k, W // k, k).mean(axis=(1, 3))
    near_coast = acuarela.blur((lc > 0.5).astype(float), 7.0) > 0.03
    cost = np.where(lc > 0.5, 1.0, np.where(near_coast, 1.6, 60.0))
    hx, hy = P(*HOME)
    src = [(int(hy / k), int(hx / k))]
    t, _ = mapa.walking_time(zc, KM_PX * k * 1000, src, cost)
    hours = t / 60
    # heard of: from 2 (a day or two away) to 2.6 (the far edge of what is told), then unknown
    ny_, nx_ = np.mgrid[0:t.shape[0], 0:t.shape[1]]
    km = np.hypot((nx_ + 0.5) * k - hx, (ny_ + 0.5) * k - hy) * KM_PX
    far = np.maximum(hours / HEARD_H, km / HEARD_KM)          # what is told fades with the days and the distance
    g = np.where(far < 1, 2.0 + 0.6 * np.clip(far, 0, 1), 3.0)
    g[hours < 4.5] = 1
    g[hours < 1.6] = 0
    g = acuarela.blur(g, 1.2)
    big = np.asarray(Image.fromarray(g.astype(np.float32), "F").resize((W, H), Image.BICUBIC)).astype(float)
    return big, hours


# ---------------------------------------------------------------- the drawing
def hypso(z):
    stops = [(0, (0.80, 0.79, 0.58)), (150, (0.78, 0.77, 0.55)), (400, (0.74, 0.73, 0.51)), (700, (0.71, 0.67, 0.49)),
             (1000, (0.68, 0.61, 0.47)), (1400, (0.66, 0.58, 0.50)), (1900, (0.70, 0.66, 0.60)), (2600, (0.78, 0.76, 0.72))]
    out = np.zeros(z.shape + (3,))
    zs = [s[0] for s in stops]
    for ch in range(3):
        out[..., ch] = np.interp(z, zs, [s[1][ch] for s in stops])
    return out


# Soft stains, only where pueblos-y-onomastica.md §2 places a people with consensus on the place
# (lat, lon, radius km); the names themselves are in the template.
PATCHES = [
    (41.95, -8.70, 26),   # Grovii: lower Minius (Tyde) and the south of the Rías Baixas (§2.2)
    (42.02, -7.75, 24),   # Limici: the Limia valley (§2.2)
    (41.92, -8.05, 16),   # Querquerni: Baixa Limia, Bande (§2.2)
    (42.15, -7.90, 15),   # Coelerni: round Castromao, Celanova (§2.2)
    (41.55, -8.42, 22),   # Bracari: round Braga (§2.2)
    (43.40, -8.20, 22),   # Arrotrebae: the Golfo Ártabro (§2.1, §2.4)
    (43.45, -6.85, 18),   # Albiones: between the Navia and the Eo (§2.1)
    (42.60, -8.64, 12),   # Cileni: round Caldas de Reis, between the Ulla and the Laeros (§2.6; Iria, 17-12)
    (42.80, -8.80, 22),   # Praestamarci: south of the Tamaris (§2.1)
]


def render(datos, seed=0):
    cache = os.path.join(datos, "noroeste_cache.npz")
    if os.path.exists(cache):
        c = np.load(cache)
        z, land, recv, acc = c["z"].astype(float), c["land"], c["recv"], c["acc"]
    else:
        z, land, recv, acc = prepare(datos, cache)
    g, hours = knowledge(z, land)
    sea = ~land
    zs = acuarela.blur(z, 1.0)
    px_m = KM_PX * 1000
    dzy, dzx = np.gradient(zs, px_m)
    az, alt = math.radians(315), math.radians(38)
    exag = 4.0
    nx, ny = -dzx * exag, dzy * exag
    shade = (math.sin(alt) + math.cos(alt) * (-nx * math.sin(az) + ny * math.cos(az))) / np.sqrt(1 + nx ** 2 + ny ** 2)
    shade = np.clip(shade, 0, 1)
    slope = np.hypot(dzx, dzy)
    lat, lon = latlon_grid(W, H)

    # ---- land: hypsometric wash, shaded; a mosaic of oak wood and heath (reconstruction)
    col = hypso(z) * (0.60 + 0.52 * shade[..., None])
    n1 = acuarela.noise(H, W, 90, seed + 3) * 0.6 + acuarela.noise(H, W, 25, seed + 4) * 0.4
    wood = (n1 + 0.05 - 0.0006 * np.maximum(z - 300, 0) - 2.0 * np.clip(slope - 0.18, 0, 0.3)) > 0.05
    wood &= land & (z < 1500)
    col = np.where(wood[..., None], col * np.array([0.92, 0.98, 0.86]), col)
    # ---- sea: a pale wash, darker towards the open sea, with lines that follow the coast
    dsea = acuarela.blur(mi._erosion_depth(sea, 70).astype(float), 1.6)
    # a light blue-grey by the coast, so the sea never reads as fog (Iria, 17-12)
    seacol = np.array([0.62, 0.72, 0.78]) * (1 - 0.10 * np.clip(acuarela.blur(dsea, 12) / 60, 0, 1)[..., None])
    col = np.where(sea[..., None], seacol, col)
    col = col * 0.93 + PAPER * 0.07
    col *= (1 + 0.035 * acuarela.noise(H, W, 3, 14))[..., None]
    for dd, a_ in ((6, 0.45), (14, 0.30), (25, 0.18)):
        wob = dd + 1.5 * acuarela.noise(H, W, 90, 20 + dd)
        line = np.clip(1.0 - np.abs(dsea - wob) / 0.8, 0, 1) * sea * (dsea > 2)
        col = col * (1 - (a_ * line)[..., None]) + np.array([0.28, 0.36, 0.40]) * (a_ * line)[..., None]
    img = Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8)).convert("RGBA")
    d = ImageDraw.Draw(img)
    rng = np.random.default_rng(100 + seed)

    # ---- hachures down the steep slopes
    step_h = 13
    for py in range(0, H, step_h):
        for px_ in range(0, W, step_h):
            jx, jy = px_ + rng.uniform(0, step_h), py + rng.uniform(0, step_h)
            ix, iy = int(jx) % W, int(jy) % H
            s_ = slope[iy, ix]
            if not land[iy, ix] or s_ < 0.11 or rng.random() < 0.35:
                continue
            gxv, gyv = dzx[iy, ix], -dzy[iy, ix]
            n_ = math.hypot(gxv, gyv) + 1e-9
            L = 2 + 22 * min(s_, 0.3)
            a = int(40 + 300 * min(s_, 0.35))
            d.line([(jx, jy), (jx - gxv / n_ * L, jy - gyv / n_ * L)], fill=(84, 62, 40, min(a, 190)), width=1)

    # ---- heath on the high open ground: tufts of heather and gorse
    for py in range(0, H, 7):
        for px_ in range(0, W, 7):
            jx, jy = px_ + rng.uniform(0, 7), py + rng.uniform(0, 7)
            ix, iy = int(jx) % W, int(jy) % H
            if not land[iy, ix] or wood[iy, ix] or z[iy, ix] < 450 or rng.random() < 0.55:
                continue
            c_ = (128, 92, 104, 170) if rng.random() < 0.6 else (146, 130, 70, 170)
            d.ellipse([jx - 1.3, jy - 0.9, jx + 1.3, jy + 0.8], fill=c_)

    # ---- the Antela lagoon (A Limia), drained in 1958: pale water, no name. Its extent is a reconstruction
    # (zonas-y-geologia.md: 1400 ha dry, 3500-4000 ha in winter): the lowest 3000 ha of the plain round it
    ax, ay = P(42.095, -7.76)
    r = int(7.5 / KM_PX)
    y0, x0 = int(ay) - r, int(ax) - r
    win = zs[y0:y0 + 2 * r, x0:x0 + 2 * r]
    yy_, xx_ = np.mgrid[0:2 * r, 0:2 * r]
    near = np.hypot(yy_ - r, (xx_ - r) * 0.8) < r
    n_px = int(30.0 / KM_PX ** 2)                               # 3000 ha = 30 km2
    level = np.sort(win[near])[n_px]
    lake = np.zeros((H, W))
    lake[y0:y0 + 2 * r, x0:x0 + 2 * r] = (near & (win <= level)).astype(float)
    lake = acuarela.blur(lake, 3.0)
    wood &= lake < 0.2
    la_ = np.clip((lake - 0.30) * 5, 0, 1)
    arr = np.asarray(img).astype(float) / 255
    arr[..., :3] = arr[..., :3] * (1 - la_[..., None]) + np.array([0.56, 0.68, 0.75]) * la_[..., None]
    edge = np.clip(1 - np.abs(lake - 0.30) / 0.08, 0, 1) * 0.75
    arr[..., :3] = arr[..., :3] * (1 - edge[..., None]) + np.array([0.30, 0.38, 0.42]) * edge[..., None]
    img = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8)).convert("RGBA")
    d = ImageDraw.Draw(img)

    # ---- rivers: the drainage on the 326 m grid, joined into smooth lines
    nc2 = W // 2
    segs = []
    big = np.nonzero(acc > 140)[0]
    for i in big:
        j = recv[i]
        if j < 0:
            continue
        r0, c0 = divmod(int(i), nc2)
        r1, c1 = divmod(int(j), nc2)
        segs.append(((c0 * 2 + 1.0, r0 * 2 + 1.0), (c1 * 2 + 1.0, r1 * 2 + 1.0), float(acc[i])))
    chains = mi.river_chains(segs)

    def wpx(a):
        return 0.9 + 2.3 * max(0.0, math.log10(a / 140.0))
    pix = []
    for pts, accs in chains:
        p = mi.chaikin(pts, 3)
        a = np.interp(np.linspace(0, 1, len(p)), np.linspace(0, 1, len(accs)), accs)
        p = p + 0.7 * np.c_[np.sin(p[:, 1] / 9.0), np.cos(p[:, 0] / 11.0)]
        pix.append((p, a))
    for p, a in pix:
        for i in range(0, len(p) - 1, 2):
            mi.thick(d, p[i:i + 3], wpx(a[i]) + 1.8, (60, 72, 78, 255))
    for p, a in pix:
        for i in range(0, len(p) - 1, 2):
            mi.thick(d, p[i:i + 3], wpx(a[i]), (122, 156, 166, 255))

    # ---- the coast in ink
    arr = np.asarray(img).astype(float) / 255
    f = acuarela.blur(land.astype(float), 1.0) - 0.5
    fy, fx = np.gradient(f)
    gm = np.hypot(fx, fy) + 1e-6
    a_ = np.clip(1.15 - np.abs(f / gm), 0, 1)
    arr[..., :3] = arr[..., :3] * (1 - a_[..., None]) + np.array(INK) / 255 * a_[..., None]

    # ---- the oak woods as small crowns where the people of Castrolandín have been or heard of
    img = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8))
    trng = np.random.default_rng(31)
    sprites = {}
    sp = 7
    keep = []
    for py in range(0, H, sp):
        for px_ in range(0, W, sp):
            jx, jy = px_ + trng.uniform(0, sp), py + trng.uniform(0, sp)
            ix, iy = int(jx) % W, int(jy) % H
            if wood[iy, ix] and trng.random() < 0.72 - 0.30 * np.clip(g[iy, ix] - 1.2, 0, 1) and g[iy, ix] < 2.45:
                keep.append((jy, jx))
    keep.sort()
    for jy, jx in keep:
        r = trng.uniform(2.8, 4.2)
        ci = int(trng.integers(0, len(mi.WOOD)))
        key = (int(r * 2), ci)
        if key not in sprites:
            sprites[key] = mi.crown_sprite(key[0] / 2, mi.WOOD[ci], ci * 31 + key[0])
        s_ = sprites[key]
        img.alpha_composite(s_, (int(jx - s_.width / 2), int(jy - s_.height / 2)))

    # ---- the peoples' stains: a soft wash, never a border (only where the place has consensus)
    arr = np.asarray(img).astype(float) / 255
    stain = np.zeros((H, W))
    for la, lo, rk in PATCHES:
        x, y = P(la, lo)
        rp = rk / KM_PX
        dd = np.hypot((np.arange(W)[None, :] - x), (np.arange(H)[:, None] - y)) / rp
        stain = np.maximum(stain, np.clip(1.15 - dd, 0, 1) ** 1.4)
    stain = stain * (1 + 0.35 * acuarela.noise(H, W, 80, 77)) * land
    stain = np.clip(acuarela.blur(stain, 10), 0, 1) * 0.42
    arr[..., :3] = arr[..., :3] * (1 - stain[..., None]) + np.array([0.58, 0.30, 0.18]) * stain[..., None]

    # ---- heard of: a pale veil; unknown: the bank of clouds
    veil = np.clip((g - 1.45) * 2.2, 0, 1) * (0.36 + 0.40 * np.clip(g - 2.0, 0, 0.6)) * np.where(sea, 0.45, 1.0)
    veil = acuarela.blur(veil, 6)
    arr[..., :3] = arr[..., :3] * (1 - veil[..., None]) + PAPER * veil[..., None]
    img = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8))
    rag = acuarela.noise(H, W, 260, 41) * 0.20 + acuarela.noise(H, W, 70, 42) * 0.12
    rag = rag * np.clip((g - 2.2) / 0.4, 0, 1) * np.clip((2.95 - g) / 0.2, 0, 1)
    cloud = (g + rag) > 2.72
    img = mi.ink_clouds(img, cloud, strata=((-18.0, 72, (26, 48), 0.0), (110.0, 96, (22, 40), 0.02),
                                            (260.0, 110, (20, 34), 0.035)), wobble=(24, 70), inner=520)
    arr = np.asarray(img).astype(float) / 255
    arr[..., :3] *= (1 + 0.04 * acuarela.noise(H, W, 2, 90) + 0.03 * acuarela.noise(H, W, 40, 91))[..., None]
    out = Image.fromarray((np.clip(arr[..., :3], 0, 1) * 255).astype(np.uint8))
    out = out.filter(ImageFilter.UnsharpMask(radius=1.2, percent=50, threshold=2))
    path = os.path.join(DEST, "ilus-noroeste.jpg")
    out.save(path, quality=86)
    print(path, f"land {land.mean():.0%}, rivers {len(chains)}, trees {len(keep)}, cloud {cloud.mean():.0%}")
    return g, hours


def screen(lat, lon):
    x, y = P(lat, lon)
    return [round(x / 2, 1), round(y / 2, 1)]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--datos", required=True, help="folder with mdt200.npy and cop_*.npy (bajar_datos.py --noroeste)")
    ap.add_argument("--preparar", action="store_true", help="rebuild the relief and drainage cache")
    a = ap.parse_args(argv)
    cache = os.path.join(a.datos, "noroeste_cache.npz")
    if a.preparar and os.path.exists(cache):
        os.remove(cache)
    render(a.datos)
    # screen positions (1600 x 900) for the template
    S = mapa.sites()
    lat0, lon0 = geo.to_geo(mapa.X0, mapa.Y1)
    lat1, lon1 = geo.to_geo(mapa.X1, mapa.Y0)
    out = {"castros": {k: screen(*geo.to_geo(v[1], v[2])) for k, v in S.items()},
           "comarca": screen(lat0, lon0) + screen(lat1, lon1),
           "km_por_px_pantalla": round(KM_PX * 2, 4), "lon": [LON_L, round(LON_R, 4)], "lat": [LAT_B, LAT_T]}
    p = os.path.join(DEST, "ilus.json")
    old = json.load(open(p)) if os.path.exists(p) else {}
    old["noroeste"] = out
    json.dump(old, open(p, "w"), ensure_ascii=False, indent=1)
    print(json.dumps(out, ensure_ascii=False))


if __name__ == "__main__":
    main(sys.argv[1:])
