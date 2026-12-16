"""The map of what your people know (modos-de-juego.md §9, 0052 §8; painted notebook, ADR 0051).

Built from the real relief (MDT25 of the IGN, CC BY 4.0; the grid tools/render/cauce.py reads) around
Castrolandín, painted with the watercolour filter of acuarela.py:

  - relief: hypsometric earth tints under a soft hillshade, as a wash on paper;
  - water: streams and the river from the drainage area of the MDT (priority-flood + D8, cauce.py);
  - paths: least walking time (Tobler's hiking function) between the places people go, so the
    paths "are born of walking" (no built roads before Rome); a ford where a path crosses the river;
  - fog in four grades from the walking time from the two castros (P430, Iria): seen lately,
    known, by hearsay ("Por lo que cuentan") and unknown (mist);
  - hunting: the community's estimate (not the real count, 0009): streamside woods away from the
    castros, in words and three tones.

All of it is a reconstruction except the relief, the water and the castro sites (data/yacimientos.json).

  python3 tools/render/mapa.py --mdt /tmp/castro-datos      # -> docs/maquetas/menus/v5/mapa-*.png, mapa.json
"""
import argparse
import heapq
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402
from PIL import Image, ImageDraw  # noqa: E402

import acuarela  # noqa: E402
import cauce  # noqa: E402
import geo  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DEST = os.path.join(ROOT, "docs", "maquetas", "menus", "v5")
FAR = dict(lat_top=42.72, lon_left=-8.68, dlat=0.00022516556291391537, dlon=0.00022530329289428136)
X0, X1, Y0, Y1 = -4800.0, 4800.0, -2700.0, 2700.0       # window in local metres (Castrolandín at 0, 0)
W, H = 2400, 1350                                       # 4 m per pixel
SCREEN = 1600 / W                                       # map pixels -> 1600x900 screen pixels
UTM0 = (536850, 4720805)                                # Castrolandín in data/yacimientos.json


def px(x, y):
    return (x - X0) / (X1 - X0) * W, (Y1 - y) / (Y1 - Y0) * H


def sample(z, x, y):
    lat, lon = geo.to_geo(x, y)
    r = (FAR["lat_top"] - lat) / FAR["dlat"]
    c = (lon - FAR["lon_left"]) / FAR["dlon"]
    r0, c0 = np.floor(r).astype(int), np.floor(c).astype(int)
    fr, fc = r - r0, c - c0
    r0, c0 = np.clip(r0, 0, z.shape[0] - 2), np.clip(c0, 0, z.shape[1] - 2)
    return (z[r0, c0] * (1 - fr) * (1 - fc) + z[r0 + 1, c0] * fr * (1 - fc) + z[r0, c0 + 1] * (1 - fr) * fc
            + z[r0 + 1, c0 + 1] * fr * fc)


def sites():
    d = json.load(open(os.path.join(ROOT, "data", "yacimientos.json"), encoding="utf-8"))["registros"]
    return {r["id"]: (r["nombre"], r["utm"]["x"] - UTM0[0], r["utm"]["y"] - UTM0[1]) for r in d}


def rivers(far):
    """Drainage on the MDT25 around the window (with a margin for the upstream area)."""
    lat_a, lon_a = geo.to_geo(X0 - 4000, Y1 + 4000)
    lat_b, lon_b = geo.to_geo(X1 + 4000, Y0 - 4000)
    r0, r1 = int((FAR["lat_top"] - lat_a) / FAR["dlat"]), int((FAR["lat_top"] - lat_b) / FAR["dlat"])
    c0, c1 = int((lon_a - FAR["lon_left"]) / FAR["dlon"]), int((lon_b - FAR["lon_left"]) / FAR["dlon"])
    r0, c0 = max(r0, 0), max(c0, 0)
    r1, c1 = min(r1, far.shape[0]), min(c1, far.shape[1])
    z = far[r0:r1, c0:c1].astype(float)
    cell = FAR["dlat"] * geo.M_PER_DEG_LAT * FAR["dlon"] * geo.M_PER_DEG_LON
    order, recv = cauce.fill_and_route(z)
    acc = cauce.accumulate(order, recv, cell) / 1e6          # km2
    nc = z.shape[1]
    segs = []
    for i in np.nonzero(acc > 0.35)[0]:
        j = recv[i]
        if j < 0:
            continue
        pts = []
        for k in (i, j):
            rr, cc = divmod(int(k), nc)
            lat = FAR["lat_top"] - (r0 + rr + 0.5) * FAR["dlat"]
            lon = FAR["lon_left"] + (c0 + cc + 0.5) * FAR["dlon"]
            pts.append(geo.to_local(lat, lon))
        segs.append((pts[0], pts[1], float(acc[i])))
    return segs


def walking_time(zc, step, sources, river_cost):
    """Minutes from the sources over a grid (Dijkstra, Tobler's hiking function, 8 neighbours)."""
    nr, nc = zc.shape
    t = np.full(zc.shape, np.inf)
    prev = np.full(zc.shape + (2,), -1, int)
    heap = []
    for r, c in sources:
        t[r, c] = 0.0
        heap.append((0.0, r, c))
    heapq.heapify(heap)
    nb = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]
    while heap:
        d, r, c = heapq.heappop(heap)
        if d > t[r, c]:
            continue
        for dr, dc in nb:
            rr, cc = r + dr, c + dc
            if not (0 <= rr < nr and 0 <= cc < nc):
                continue
            dist = step * math.hypot(dr, dc)
            slope = (zc[rr, cc] - zc[r, c]) / dist
            kmh = 6 * math.exp(-3.5 * abs(slope + 0.05))
            nd = d + dist / 1000 / kmh * 60 * river_cost[rr, cc]
            if nd < t[rr, cc]:
                t[rr, cc] = nd
                prev[rr, cc] = (r, c)
                heapq.heappush(heap, (nd, rr, cc))
    return t, prev


def trace(prev, end):
    out, (r, c) = [], end
    while r >= 0:
        out.append((r, c))
        r, c = prev[r, c]
    return out[::-1]


def wobble(pts, amp, seed):
    """A hand-drawn line: resample and shake it a little, smoothly."""
    pts = np.asarray(pts, float)
    if len(pts) < 3:
        return pts
    d = np.r_[0, np.cumsum(np.hypot(*np.diff(pts, axis=0).T))]
    s = np.linspace(0, d[-1], max(int(d[-1] / 6), 3))
    p = np.c_[np.interp(s, d, pts[:, 0]), np.interp(s, d, pts[:, 1])]
    k = 7
    p = np.array([p[max(0, i - k):i + k + 1].mean(axis=0) for i in range(len(p))])
    rng = np.random.default_rng(seed)
    n = np.cumsum(rng.normal(0, 1, len(p)))
    n = np.convolve(n - np.linspace(n[0], n[-1], len(n)), np.ones(15) / 15, mode="same")
    tang = np.gradient(p, axis=0)
    norm = np.c_[-tang[:, 1], tang[:, 0]] / np.maximum(np.hypot(*tang.T), 1e-6)[:, None]
    return p + norm * (n / max(np.abs(n).max(), 1e-6) * amp)[:, None]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mdt", required=True, help="folder with far.npy (MDT25 grid, as cauce.py)")
    a = ap.parse_args(argv)
    os.makedirs(DEST, exist_ok=True)
    far = np.load(os.path.join(a.mdt, "far.npy")).astype(float)

    # ---- relief on the map grid
    xs = np.linspace(X0, X1, W)
    ys = np.linspace(Y1, Y0, H)
    gx, gy = np.meshgrid(xs, ys)
    z = sample(far, gx, gy)
    z = acuarela.blur(z, 2.0)
    m_px = (X1 - X0) / W
    dzy, dzx = np.gradient(z, m_px)
    az, alt = math.radians(315), math.radians(42)
    nx, ny = -dzx, dzy
    shade = (math.sin(alt) + math.cos(alt) * (nx * math.sin(az) * -1 + ny * math.cos(az))) / np.sqrt(1 + nx ** 2 + ny ** 2)
    shade = np.clip(shade, 0, 1)
    zn = np.clip((z - 140) / (600 - 140), 0, 1)
    stops = np.array([[0.0, 0.60, 0.65, 0.47], [0.3, 0.68, 0.69, 0.50], [0.6, 0.75, 0.72, 0.55],
                      [1.0, 0.81, 0.77, 0.64]])
    col = np.dstack([np.interp(zn, stops[:, 0], stops[:, k]) for k in (1, 2, 3)])
    col = col * (0.50 + 0.62 * shade[..., None])
    # uneven wash and paper grain, so it reads painted rather than printed
    col *= (1 + 0.05 * acuarela.noise(H, W, 90, 21) + 0.025 * acuarela.noise(H, W, 3, 22))[..., None]
    # contour lines in sepia every 25 m, darker every 100 m (the people's map has no numbers on them)
    zs = acuarela.blur(z, 1.5)
    for step_m, a_ in ((25, 0.10), (100, 0.20)):
        f = zs / step_m
        d = np.abs(f - np.round(f)) * step_m / np.maximum(np.hypot(*np.gradient(zs, m_px)) * m_px, 0.05)
        line = np.clip(1 - d / 0.9, 0, 1) * a_ * (0.7 + 0.3 * (acuarela.noise(H, W, 12, 23 + step_m) > -0.4))
        col = col * (1 - line[..., None]) + np.array([0.36, 0.26, 0.16]) * line[..., None]
    print(f"relief {z.min():.0f}-{z.max():.0f} m")

    # ---- water
    segs = rivers(far)
    big = max(s[2] for s in segs)
    print(f"drainage: {len(segs)} segments, largest {big:.0f} km2")
    water = Image.new("L", (W * 2, H * 2), 0)
    dw = ImageDraw.Draw(water)
    for p0, p1, acc in segs:
        wpx = 1.2 + 2.6 * math.log10(1 + acc)
        a0, a1 = px(*p0), px(*p1)
        dw.line([(a0[0] * 2, a0[1] * 2), (a1[0] * 2, a1[1] * 2)], fill=int(min(255, 110 + 60 * math.log10(1 + acc * 3))),
                width=max(2, int(wpx * 2)))
    water = np.asarray(water.resize((W, H), Image.LANCZOS)).astype(float) / 255
    blue = np.array([0.42, 0.55, 0.62])
    col = col * (1 - 0.85 * water[..., None]) + blue * 0.85 * water[..., None]

    # ---- paths and walking time (24 m grid)
    step = 24.0
    cw, ch = int((X1 - X0) / step), int((Y1 - Y0) / step)
    cx = np.linspace(X0, X1, cw)
    cy = np.linspace(Y1, Y0, ch)
    zc = sample(far, *np.meshgrid(cx, cy))
    big_river = np.zeros((ch, cw))
    for p0, p1, acc in segs:
        if acc > 8:
            for t_ in np.linspace(0, 1, 6):
                x, y = p0[0] + (p1[0] - p0[0]) * t_, p0[1] + (p1[1] - p0[1]) * t_
                c, r = int((x - X0) / step), int((Y1 - y) / step)
                if 0 <= r < ch and 0 <= c < cw:
                    big_river[r, c] = 1
    river_cost = 1 + 7 * big_river
    S = sites()

    def cell(x, y):
        return int(np.clip((Y1 - y) / step, 0, ch - 1)), int(np.clip((x - X0) / step, 0, cw - 1))
    cC = cell(0, 0)
    cA = cell(S["alto_do_castro"][1], S["alto_do_castro"][2])
    tC, prevC = walking_time(zc, step, [cC], river_cost)
    tA, prevA = walking_time(zc, step, [cA], river_cost)
    print(f"Castrolandín -> Alto do Castro: {tC[cA]:.0f} min")

    # the places people go: the old castro, the river, the high pastures, out of the valley (NE, towards
    # the castros of A Estrada, by hearsay) and down the valley (SW)
    river_cells = np.argwhere(big_river > 0)
    rc = min(map(tuple, river_cells), key=lambda q: tC[q]) if len(river_cells) else cC
    zmax = np.unravel_index(np.argmax(np.where(tC < 70, zc, -1)), zc.shape)
    edge_ne = min(((r, cw - 1) for r in range(0, ch // 3)), key=lambda q: tA[q])
    edge_sw = min(((ch - 1, c) for c in range(0, cw // 2)), key=lambda q: tC[q])
    routes = [("C-A", trace(prevC, cA), 2.2), ("C-río", trace(prevC, rc), 1.8), ("C-altos", trace(prevC, zmax), 1.6),
              ("A-NE", trace(prevA, edge_ne), 1.6), ("C-SW", trace(prevC, edge_sw), 1.6)]
    path_mask = np.zeros((ch, cw), bool)
    json_paths = []
    img = Image.new("RGBA", (W * 2, H * 2), (0, 0, 0, 0))
    dr = ImageDraw.Draw(img)
    for k, (name, cells, width) in enumerate(routes):
        for r, c in cells:
            path_mask[r, c] = True
        pts = [px(cx[c], cy[r]) for r, c in cells]
        p = wobble(pts, 2.2, 40 + k)
        json_paths.append({"id": name, "pts": [[round(q[0] * SCREEN, 1), round(q[1] * SCREEN, 1)] for q in p[::3]]})
        dashed = name in ("A-NE", "C-SW")
        acc_d = 0.0
        for i in range(len(p) - 1):
            acc_d += math.hypot(*(p[i + 1] - p[i]))
            if dashed and (acc_d % 22) > 13:
                continue
            dr.line([(p[i][0] * 2, p[i][1] * 2), (p[i + 1][0] * 2, p[i + 1][1] * 2)], fill=(70, 46, 24, 225),
                    width=int(width * 4))
    ink = np.asarray(img.resize((W, H), Image.LANCZOS)).astype(float) / 255
    # ford: where the path to the river and beyond meets it
    ford = None
    for name, cells, _ in routes:
        for r, c in cells:
            if big_river[r, c]:
                ford = px(cx[c], cy[r])
                break
        if ford:
            break

    # ---- painted base (wash on paper), ink paths on top
    colour = np.clip(col, 0, 1) * (1 - ink[..., 3:4]) + ink[..., :3] * ink[..., 3:4]
    Image.fromarray((colour * 255).round().astype(np.uint8)).save(os.path.join(DEST, "mapa-base.jpg"), quality=88)

    # ---- fog in four grades (P430): minutes from the nearer castro, and a corridor along the paths
    t = np.minimum(tC, tA)
    near_path = acuarela.blur(path_mask.astype(float), 5) > 0.03
    wide_path = acuarela.blur(path_mask.astype(float), 14) > 0.02
    grade = np.full(t.shape, 3)                                  # 3 unknown
    grade[(t < 50) | (wide_path & (t < 150))] = 2                # 2 by hearsay
    grade[(t < 30) | (near_path & (t < 120))] = 1                # 1 known: the work area and the walked paths
    grade[tC < 14] = 0                                           # 0 seen lately (this season's work)
    g = np.asarray(Image.fromarray(grade.astype(np.uint8) * 60).resize((W, H), Image.BILINEAR)).astype(float) / 60
    g = acuarela.blur(g, 10)
    rag = acuarela.blur(acuarela.noise(H, W, 60, 31) * 0.45 + acuarela.noise(H, W, 14, 32) * 0.18, 4)
    fog = np.clip((g - 1.35 + rag * 0.3) * 2.5, 0, 1) * 0.46 * (1 + 0.1 * rag)   # hearsay: a veil you see through
    fog = np.where((g > 2.3 + rag * 0.6) & (g > 2.05), np.clip(0.84 + 0.08 * rag, 0, 0.96), fog)
    mist = np.dstack([np.full((H, W), 0.95), np.full((H, W), 0.93), np.full((H, W), 0.89)])
    mist = mist * (1 - 0.05 * acuarela.blur(acuarela.noise(H, W, 30, 33), 6)[..., None])
    # «Por lo que cuentan»: a soft dotted outline round what is only heard of (P430), and the known edge
    for lvl, gap, rad, a_ in ((1.5, 13, 2.6, 0.8), (2.5, 18, 2.0, 0.5)):
        edge = np.abs(g - lvl) < 0.06
        yy, xx = np.nonzero(edge)
        _, first = np.unique((yy // gap) * W + xx // gap, return_index=True)   # one dot per gap x gap cell
        dots = np.zeros((H, W))
        dots[yy[first], xx[first]] = 1
        dots = np.clip(acuarela.blur(dots, rad) * 9, 0, 1) * a_
        mist = mist * (1 - dots[..., None]) + np.array([0.33, 0.24, 0.15]) * dots[..., None]
        fog = np.maximum(fog, dots)
    acuarela.save_rgba(mist, np.clip(fog, 0, 1), os.path.join(DEST, "mapa-niebla.png"))

    # ---- hunting estimate: streamside woods, away from the castros, inside what is known or heard
    dist_water = acuarela.blur(water, 18)
    far_from = np.asarray(Image.fromarray((np.clip((t - 18) / 30, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.BILINEAR)) / 255
    slope = np.hypot(dzx, dzy)
    score = np.clip(dist_water * 9, 0, 1) * far_from * np.clip(slope * 8, 0.3, 1) * np.clip(2.4 - g, 0, 1)
    score = acuarela.blur(score, 40)
    score = score / max(score.max(), 1e-6)
    # the community's estimate is a few places in words (mucha, alguna, poca), not a density field:
    # soft ragged blots round the best spots, apart from each other
    yy, xx = np.ogrid[:H, :W]
    inner = (xx > 160) & (xx < W - 160) & (yy > 140) & (yy < H - 160) & (g < 2.0)
    best, sc = [], score * inner
    for _ in range(6):
        r, c = np.unravel_index(np.argmax(sc), sc.shape)
        if sc[r, c] < 0.3:
            break
        lvl = 3 if sc[r, c] > 0.75 else 2 if sc[r, c] > 0.5 else 1
        best.append([round(c * SCREEN, 1), round(r * SCREEN, 1), ["", "poca", "alguna", "mucha"][lvl]])
        sc[(yy - r) ** 2 + (xx - c) ** 2 < 330 ** 2] = 0
    ha = np.zeros((H, W))
    hc = np.zeros((H, W, 3))
    tone = {"mucha": (0.58, 0.34, 0.16, 0.42), "alguna": (0.68, 0.48, 0.26, 0.32), "poca": (0.76, 0.64, 0.42, 0.24)}
    for k, (sx, sy, lv) in enumerate(best):
        cxp, cyp = sx / SCREEN, sy / SCREEN
        rad = {"mucha": 150, "alguna": 125, "poca": 105}[lv]
        d = np.sqrt((xx - cxp) ** 2 + (yy - cyp) ** 2) / rad
        rag = acuarela.noise(H, W, 40, 50 + k) * 0.25 + acuarela.noise(H, W, 9, 60 + k) * 0.08
        cov = np.clip((1 - d + rag) * 4, 0, 1)
        r_, g_, b_, a_ = tone[lv]
        rim = np.clip(1 - np.abs(1 - d + rag - 0.05) * 9, 0, 1) * 0.5     # pigment pools at the edge
        al = cov * a_ * (1 + rim)
        hc = np.where((al > ha)[..., None], np.array([r_, g_, b_]), hc)
        ha = np.maximum(ha, al)
    acuarela.save_rgba(hc, np.clip(ha, 0, 1), os.path.join(DEST, "mapa-caza.png"))

    out = {"castros": {k: [round(px(v[1], v[2])[0] * SCREEN, 1), round(px(v[1], v[2])[1] * SCREEN, 1), v[0]]
                       for k, v in S.items() if X0 < v[1] < X1 and Y0 < v[2] < Y1},
           "vado": [round(ford[0] * SCREEN, 1), round(ford[1] * SCREEN, 1)] if ford else None,
           "rio": [round(px(cx[rc[1]], cy[rc[0]])[0] * SCREEN, 1), round(px(cx[rc[1]], cy[rc[0]])[1] * SCREEN, 1)],
           "altos": [round(px(cx[zmax[1]], cy[zmax[0]])[0] * SCREEN, 1), round(px(cx[zmax[1]], cy[zmax[0]])[1] * SCREEN, 1)],
           "caza": best, "minutos_C_A": round(float(tC[cA])), "caminos": json_paths,
           "rio_mayor_km2": round(big)}
    json.dump(out, open(os.path.join(DEST, "mapa.json"), "w"), ensure_ascii=False, indent=1)
    print(json.dumps({k: v for k, v in out.items() if k != "caminos"}, ensure_ascii=False))


if __name__ == "__main__":
    main(sys.argv[1:])
