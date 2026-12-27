"""Places of the agenda and sites of the zones on the real relief of Castrolandin (P1035, U1).

Writes data/lugares_terreno.json (schema "lugar_terreno", data/README.md) and the check image
docs/capturas/render/lugares-terreno.jpg. Every site of data/zonas.json gets a point and an area on the
year-1 relief (tools/render/terreno_ano1.py), every place of data/actividades.json a default point, every
solar of data/construccion.json its height and slope, and a path from the croa to each site, found by
least walking time (Tobler's hiking function on the 8 m grid). The rules that place each site are in
SITES below, from docs/historia/castros/vecinos-de-castrolandin.md 2.1 and the notes of zonas.json; the
relief is the IGN MDT05 with the year-1 changes (docs/arte/relieve-ano-1.md); the water, the river lines of
the IGN base map. The orthophoto is not used (R2 of Iria). Everything placed is [RECONSTRUCCION].

  python3 tools/render/lugares_terreno.py              # about 30 s; needs numpy and Pillow
  python3 tools/render/lugares_terreno.py --hornear-sitios   # also writes the "sitio" of each solar in
                                                        # construccion.json (slope, shelter, water, stone; P1488)
"""
from __future__ import annotations

import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import terreno_ano1 as T  # noqa: E402

ROOT = T.ROOT
OUT_JSON = os.path.join(ROOT, "data", "lugares_terreno.json")
OUT_IMG = os.path.join(ROOT, "docs", "capturas", "render", "lugares-terreno.jpg")
STEP = 8.0
WORK_FACTOR = 1.2       # P1272: a work point no further than 1.2 x the core's minutes
WORK_RULES = {
    "P1271": "P1271: el camino real es más corto que el del núcleo; anda a paso normal y el resto del tiempo prepara "
             "en el sitio (cargar, afilar, atar haces), nunca quieta esperando",
    "P1272": "P1272: el punto de trabajo es el del área más cercano a su centro que queda a 1,2 veces los minutos del "
             "núcleo como mucho",
    "P1272 sin punto": "P1272: ningún punto del área queda a 1,2 veces los minutos del núcleo; anda a paso ligero "
                       "hasta 1,3 veces y el tramo del medio se acorta fuera de cámara",
}
WALK_FACTOR = 1.15      # paths are not straight lines on the grid; nobody walks at Tobler's best

DOC = "docs/historia/castros/vecinos-de-castrolandin.md"
SRC = ["ign_mdt05", "ign_base_hidrografia"]

# Site -> (seed x, y in local metres, rule for the allowed cells, colour, why). Seeds and rules read
# vecinos-de-castrolandin.md 2.1 ("Donde lo pongo") against the relief: see the "regla" of each record.
SITES = {
    "agra_de_abajo": ((-230.0, -20.0), "foot", (214, 180, 70),
                      "Tierra honda al pie del cerro hacia el O: celdas de 170-200 m con pendiente < 12 %, a 120-420 m de la croa, al O"),
    "ladera_del_sol": ((60.0, -170.0), "sunslope", (232, 150, 40),
                       "Ladera S hacia el arroyo del sur: celdas que miran al S (120-240 grados), pendiente < 25 %, de 90 a 280 m al S de la croa"),
    "veiga_del_rio": ((-820.0, 60.0), "vega", (240, 220, 110),
                      "Vega del río al O: celdas de menos de 166 m con pendiente < 5 %, a menos de 150 m del agua"),
    "monte_del_castro": ((0.0, 0.0), "monte", (150, 110, 150),
                         "Alrededor del recinto: lo que queda libre a 30-420 m del borde de la croa, lo más cerca del centro primero (antes que los bosques)"),
    "robledal_vaguada": ((230.0, 90.0), "vaguada", (60, 120, 50),
                         "Vaguada del arroyo del norte, al NE de la croa: a menos de 170 m de ese arroyo y a 130-750 m de la croa"),
    "robledal_valle": ((-520.0, -330.0), "valle", (40, 95, 40),
                       "Bosque del valle hacia el río, al SO: celdas de menos de 190 m con pendiente < 20 %, a más de 450 m de la croa"),
    "aliseda_del_rio": ((-620.0, -150.0), "ribera", (90, 160, 140),
                        "Ribera del río y de los arroyos bajos: a menos de 45 m del agua, por debajo de 185 m"),
    "pozo_grande": ((-740.0, 300.0), "water", (40, 90, 200), "Un tramo del río al NO, en el agua"),
    "vado": ((-700.0, -560.0), "water", (40, 90, 200), "Un tramo del río aguas abajo, al SO (hacia Meira), en el agua"),
    "regato": ((140.0, -240.0), "water", (70, 130, 230), "El arroyo del sur, el de entre los dos castros, en su punto más cercano a la croa"),
    "xabre_del_cerro": ((70.0, 60.0), "cerro", (200, 120, 90),
                        "En el propio cerro: ladera de 15-60 % a 50-160 m del centro de la croa, al NE (el cuello)"),
    "pena_suelta": ((520.0, 180.0), "pena", (150, 150, 150),
                    "Bolos y lajas al pie del monte: ladera de más del 25 % a 400-900 m al E"),
}
FAR_SITES = {
    # Beyond the 2 km crop: centre found on the MDT25 of the comarca, area not drawn.
    "brana_alta": ((120.0, 160.0), (1600.0, 2700.0), "high_flat", (200, 200, 120),
                   "Alturas del SE hacia la peña de Sebil: el sitio más llano por encima de 430 m a 1,6-2,7 km entre los rumbos 120 y 160"),
    "collado": ((40.0, 100.0), (1500.0, 3000.0), "pass", (180, 120, 200),
                "Paso hacia el E/NE en la sierra: el punto más bajo de la cresta entre los rumbos 40 y 100, a 1,5-3 km"),
}
FAR_POINT_ALTO = (178.0, -818.0)        # Alto do Castro (data/yacimientos.json via heightmap_castrolandin.py)


# P319 as it was before P1274 (data/construccion.json until 20-12-2026): id, x_dm, y_dm, diametro_max_dm.
ORIGINAL_P319 = [("solar_%02d" % (i + 1), x, y, 60) for i, (x, y) in enumerate(
    [(0, -50), (0, 50), (-100, -50), (-100, 50), (100, -50), (100, 50), (0, -150), (0, 150), (-100, -150), (-100, 150),
     (100, -150), (100, 150), (-200, -50), (-200, 50), (200, -50), (200, 50), (-200, -150), (-200, 150), (200, -150),
     (200, 150), (-300, -50), (-300, 50), (300, -50), (300, 50), (-300, -150), (-300, 150), (300, -150), (300, 150)])]
# P1274 (Roi, demo-unreal.md 14)
GAP_HOUSE_M = 1.0       # from today's stone houses (R3)
GAP_EDGE_M = 3.0        # from the inner edge of the croa
GAP_SOLAR_M = 1.5       # between solars
MAX_SLOPE = 0.15        # rise across the circle / its diameter
CONSTRUCTION = os.path.join(ROOT, "data", "construccion.json")


def stone_outlines():
    """Today's stone structures other than the round houses (planta.py): the rectangular building and
    room, the vestibule wall, the low walls and the uncertain walls, as points every 0.25 m and the
    two rectangles as polygons (a solar may not sit inside one)."""
    def loc(p):
        return np.array(T.geo.ortho_px_to_local(*p))
    pts, polys = [], []

    def line(ps, closed):
        P = [loc(q) for q in ps] + ([loc(ps[0])] if closed else [])
        for a, b in zip(P[:-1], P[1:]):
            for t in np.linspace(0, 1, max(2, int(np.linalg.norm(b - a) / 0.25))):
                pts.append(a + (b - a) * t)
    for rect in (T.planta.RECT_BUILDING, T.planta.RECT_ROOM):
        line(rect, True)
        polys.append(np.array([loc(q) for q in rect]))
    for wall in T.planta.LOW_WALLS + T.planta.UNCERTAIN_WALLS:
        line(wall, False)
    at = T.planta.ATRIUM
    c = loc(at["centre"])
    for d in np.linspace(at["from_deg"], at["to_deg"], 200):
        pts.append(c + np.array([at["rx_m"] * math.cos(math.radians(d)), at["ry_m"] * math.sin(math.radians(d))]))
    return np.array(pts), polys


STONE_PTS, STONE_POLYS = stone_outlines()


def stone_gap(x, y):
    """Distance (m) from points to today's stone structures other than the round houses (negative inside)."""
    x, y = np.atleast_1d(x), np.atleast_1d(y)
    d = np.min(np.hypot(x[:, None] - STONE_PTS[None, :, 0], y[:, None] - STONE_PTS[None, :, 1]), axis=1)
    for poly in STONE_POLYS:
        d = np.where(T.point_in_poly(x, y, poly), -d, d)
    return d


def solar_problems(grid, ring, houses, x, y, r, others):
    out = []
    if min(math.hypot(x - hx, y - hy) - d / 2 - r for (hx, hy), d in houses) < GAP_HOUSE_M \
            or float(stone_gap(x, y)[0]) - r < GAP_HOUSE_M:
        out.append("casa de piedra")
    if -float(T.ra.signed_distance(np.array([x]), np.array([y]), ring)[0]) - r < GAP_EDGE_M:
        out.append("borde")
    zs = [grid.z(x + r * math.cos(a), y + r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 16, endpoint=False)]
    if (max(zs + [grid.z(x, y)]) - min(zs + [grid.z(x, y)])) / (2 * r) > MAX_SLOPE:
        out.append("pendiente")
    if any(math.hypot(x - ox, y - oy) - r - orr < GAP_SOLAR_M for ox, oy, orr in others):
        out.append("otro solar")
    return out


def place_solars(grid, ring, houses, min_d_dm):
    """P1274: the solars that break a rule move, in list order (P1275), to the nearest free point (0.5 m
    steps) that keeps them all; if none, with a smaller diameter down to the smallest hut; else removed."""
    start = [dict(id=i, x=x / 10.0, y=y / 10.0, d=d, antes=(x / 10.0, y / 10.0, d)) for i, x, y, d in ORIGINAL_P319]
    for s in start:
        others = [(o["x"], o["y"], o["d"] / 20.0) for o in start if o is not s]
        s["problemas"] = solar_problems(grid, ring, houses, s["x"], s["y"], s["d"] / 20.0, others)
    placed = [s for s in start if not s["problemas"]]
    xs = np.arange(-35.0, 35.01, 0.5)
    ys = np.arange(-50.0, 50.01, 0.5)
    cx, cy = np.meshgrid(xs, ys)
    inside = T.point_in_poly(cx, cy, ring)
    cx, cy = cx[inside], cy[inside]
    # what does not depend on the other solars, once per candidate point
    edge = -T.ra.signed_distance(cx, cy, ring)
    house = np.minimum(np.min([np.hypot(cx - hx, cy - hy) - d / 2 for (hx, hy), d in houses], axis=0), stone_gap(cx, cy))
    slope_cache = {}

    def slope_ok(r):
        if r not in slope_cache:
            ang = np.linspace(0, 2 * math.pi, 16, endpoint=False)
            zs = np.array([[grid.z(x + r * math.cos(t), y + r * math.sin(t)) for t in ang] + [grid.z(x, y)]
                           for x, y in zip(cx, cy)])
            slope_cache[r] = (zs.max(axis=1) - zs.min(axis=1)) / (2 * r) <= MAX_SLOPE
        return slope_cache[r]
    out = []
    for s in start:
        if not s["problemas"]:
            s.update(estado="igual")
            out.append(s)
            continue
        done = False
        for d in range(s["d"], min_d_dm - 1, -5):
            r = d / 20.0
            ok = (edge - r >= GAP_EDGE_M) & (house - r >= GAP_HOUSE_M) & slope_ok(r)
            for o in placed:
                ok &= np.hypot(cx - o["x"], cy - o["y"]) - r - o["d"] / 20.0 >= GAP_SOLAR_M
            if ok.any():
                dist = np.where(ok, np.hypot(cx - s["antes"][0], cy - s["antes"][1]), np.inf)
                k = int(np.argmin(dist))
                s.update(x=float(cx[k]), y=float(cy[k]), d=d, estado="movido" if d == s["d"] else "movido y menor")
                done = True
                break
        if not done:
            s.update(estado="quitado")
        else:
            placed.append(s)
        out.append(s)
    return out


def record_span(text, rid):
    """Start and end (exclusive) of the record whose "id" is rid, with its nested objects."""
    i = text.index('"id": "%s",' % rid)
    a = text.rindex("{", 0, i)
    depth, b = 0, a
    in_str = False
    while True:
        ch = text[b]
        if in_str:
            if ch == "\\":
                b += 1
            elif ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
        elif ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return a, b + 1
        b += 1


# ---------------------------------------------------------------- the four data of each solar (P1488)
# construccion.md 5.8 and 5.8.1 (Roi, P1484-P1488); the wind and the sun of Castrolandin, Iria in
# docs/historia/paleoambiente.md 1.3 (rain wind from the SSW and SW (P1635; before, W and SW), the
# edge facing it without parapet, cold wind from the NE, the shade of the south parapet up to 2.2
# times its inner height).
SHADE_FACTOR = 2.2       # paleoambiente 1.3: 1 / tan 24 deg at noon of the winter solstice
PARAPET_IN_M = 2.0       # inner height of the parapet [RECONSTRUCCION, 1.5-3 m; Iria, ADR 0043]: the 7 m of Ayan 2002 are from outside
NEAR_WALL_M = 6.0        # "pegada al parapeto": the solar's edge within this of the croa's edge
WEST_EDGE_M = 9.0        # the open edge to the rain wind: within this of the edge to the SSW or SW
RAIN_BEARINGS = (202.5, 225.0)  # P1635: the rain wind, SSW and SW (Iria, informe pc-fuentes-2026-12-26-b)
RAIN_AXIS = (22.5, 202.5)       # P1635: the sheltered half of «lluvia» is the one nearer the NNE edge


def ray_to_ring(ring, x, y, deg):
    """Distance (m) from (x, y) to the croa's edge along the bearing deg (0 = north, 90 = east)."""
    dx, dy = math.sin(math.radians(deg)), math.cos(math.radians(deg))
    best = math.inf
    for (ax, ay), (bx, by) in zip(ring, np.roll(ring, -1, axis=0)):
        ex, ey = bx - ax, by - ay
        den = dx * ey - dy * ex
        if abs(den) < 1e-12:
            continue
        t = ((ax - x) * ey - (ay - y) * ex) / den
        u = ((ax - x) * dy - (ay - y) * dx) / den
        if t > 0 and 0 <= u <= 1:
            best = min(best, t)
    return best


def walk_from(grid, sources):
    """Dijkstra from every source cell at once (Tobler, as terreno_ano1.walk_tree): seconds to walk
    from the nearest source to every cell, loaded, the way the water and the stone come up."""
    import heapq
    n, h, step = grid.n, grid.h, grid.step
    t = np.full((n, n), math.inf)
    heap = []
    for r, c in zip(*np.nonzero(sources)):
        t[r, c] = 0.0
        heap.append((0.0, int(r), int(c)))
    heapq.heapify(heap)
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
            cost = dist / (T.tobler_kmh(s) / 3.6)
            if abs(s) > 0.6:
                cost *= 4.0
            if tt + cost < t[rr, cc]:
                t[rr, cc] = tt + cost
                heapq.heappush(heap, (tt + cost, rr, cc))
    return t


def at_point(grid, t, x, y):
    """Bilinear value of a cell field at local metres (cell centres)."""
    fc = (x / T.STEP + T.COL0 + 0.5) / grid.k - 0.5
    fr = ((T.ROW0 - y / T.STEP) + 0.5) / grid.k - 0.5
    c0, r0 = int(math.floor(fc)), int(math.floor(fr))
    tc, tr = fc - c0, fr - r0
    return float((t[r0, c0] * (1 - tc) + t[r0, c0 + 1] * tc) * (1 - tr)
                 + (t[r0 + 1, c0] * (1 - tc) + t[r0 + 1, c0 + 1] * tc) * tr)


def solar_site_data(grid, ring, regions, solares):
    """Slope (%), shelter (-2..+2 and why), minutes to the water and to the stone of every solar."""
    water_t = walk_from(grid, grid.river)
    stone_t = walk_from(grid, regions["xabre_del_cerro"] | regions["pena_suelta"])
    out = {}
    for s in solares:
        x, y, r = s["x_dm"] / 10.0, s["y_dm"] / 10.0, s["diametro_max_dm"] / 20.0
        zs = [grid.z(x + r * math.cos(a), y + r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 16, endpoint=False)]
        zs.append(grid.z(x, y))
        slope = (max(zs) - min(zs)) / (2 * r) * 100.0
        # Shelter (paleoambiente 1.3, "Para el juego"): the rain wind (SSW-SW, P1635) and the open edge
        # facing it, the cold wind (NE-N) and the north and east parapets, the winter sun and the south
        # parapet's shade.
        d = {b: ray_to_ring(ring, x, y, b) - r for b in (0, 45, 90, 180) + RAIN_BEARINGS + RAIN_AXIS}
        windward, lee = d[RAIN_AXIS[1]] + r, d[RAIN_AXIS[0]] + r
        score, why = 0, []
        if d[0] <= NEAR_WALL_M:
            score += 2                      # the north parapet: out of the cold wind, and the sun on the door
            why.append("sol")
        elif min(d[45], d[90]) <= NEAR_WALL_M:
            score += 1                      # the east parapet: out of the cold wind
            why.append("muralla")
        if lee < windward:
            score += 1                      # the NNE half: the croa between it and the rain wind
            why.append("lluvia")
        if min(d[b] for b in RAIN_BEARINGS) <= WEST_EDGE_M:
            score -= 1                      # the edge without parapet facing the rain wind
            why.append("borde")
        if d[180] <= SHADE_FACTOR * PARAPET_IN_M:
            score -= 1                      # in the south parapet's shade in midwinter
            why.append("sombra")
        score = max(-2, min(2, score))
        if score > 0:
            por = next(w for w in ("sol", "muralla", "lluvia") if w in why)
        elif score < 0:
            por = next(w for w in ("borde", "sombra") if w in why)
        else:
            por = None
        rec = {"pendiente_pct": round(slope, 1), "abrigo": score}
        if por:
            rec["abrigo_por"] = por
        rec["agua_min"] = round(at_point(grid, water_t, x, y) / 60.0 * WALK_FACTOR, 1)
        rec["piedra_min"] = round(at_point(grid, stone_t, x, y) / 60.0 * WALK_FACTOR, 1)
        out[s["id"]] = rec
    return out


def write_site_data(data):
    """Put each solar's "sitio" object in construccion.json (before its "certeza"), the rest byte for byte."""
    import re
    text = open(CONSTRUCTION, encoding="utf-8").read()
    for sid, rec in data.items():
        a, b = record_span(text, sid)
        block = re.sub(r'\n\s*"sitio": \{[^{}]*\},', "", text[a:b])
        body = dict(rec)
        body.update(certeza="reconstruccion", fuentes=["ign_mdt05", "ign_base_hidrografia", "ayan_coord_2002"],
                    documento="docs/historia/paleoambiente.md")
        line = '\n      "sitio": %s,' % json.dumps(body, ensure_ascii=False)
        k = block.index('\n      "certeza"')
        block = block[:k] + line + block[k:]
        text = text[:a] + block + text[b:]
    open(CONSTRUCTION, "w", encoding="utf-8").write(text)


def write_construction(solars):
    """Patch the solar records of construccion.json in place (the rest of the file is left byte for byte)."""
    import re
    text = open(CONSTRUCTION, encoding="utf-8").read()
    for s in solars:
        a, b = record_span(text, s["id"])
        block = text[a:b]
        if s["estado"] == "quitado":
            # drop the block and the comma that joined it to the list
            if text[b:b + 1] == ",":
                text = text[:a] + text[b + 1:].lstrip("\n").lstrip()
            else:
                text = text[:text.rindex(",", 0, a)] + text[b:]
            continue
        block = re.sub(r'"x_dm": -?\d+', '"x_dm": %d' % round(s["x"] * 10), block)
        block = re.sub(r'"y_dm": -?\d+', '"y_dm": %d' % round(s["y"] * 10), block)
        block = re.sub(r'"diametro_max_dm": \d+', '"diametro_max_dm": %d' % s["d"], block)
        note = ("Solar de la lista de Castrolandín (P319), en decímetros desde el centro de la croa (x hacia el este, y hacia "
                "el norte). Solar reconstruido (R3): ")
        if s["estado"] == "igual":
            note += "cumple P1274 donde estaba."
        else:
            note += ("movido por P1274 (era x %d, y %d dm: %s) al punto libre más cercano a ≥ 1 m de las casas de piedra de "
                     "hoy, ≥ 3 m del borde de la croa, ≥ 1,5 m de otro solar y pendiente ≤ 15 %% (tools/render/lugares_terreno.py "
                     "--mover-solares)." % (round(s["antes"][0] * 10), round(s["antes"][1] * 10), ", ".join(s["problemas"])))
        block = re.sub(r'"nota": "[^"]*"', '"nota": "%s"' % note, block)
        text = text[:a] + block + text[b:]
    open(CONSTRUCTION, "w", encoding="utf-8").write(text)


def rules(grid, ring, river_d, north_stream_d):
    x, y, h, s = grid.x, grid.y, grid.h, grid.slope
    d0 = np.hypot(x, y)
    dring = np.full(h.shape, np.inf)
    near = d0 < 700
    dring[near] = np.abs(T.ra.signed_distance(x[near], y[near], ring))
    inside = T.point_in_poly(x, y, ring)
    out = ~inside & ~grid.river
    asp = grid.aspect
    return {
        "foot": out & (h > 168) & (h < 200) & (s < 0.12) & (d0 > 120) & (d0 < 420) & (x < -60),
        "sunslope": out & (asp > 120) & (asp < 240) & (s < 0.25) & (y < -90) & (y > -280) & (np.abs(x) < 380)
                    & (river_d > 15),
        "vega": out & (h < 166) & (s < 0.05) & (river_d < 150),
        "monte": out & (dring > 30) & (dring < 420),
        "vaguada": out & (north_stream_d < 170) & (d0 > 130) & (d0 < 750) & (x > 20),
        "valle": out & (h < 190) & (s < 0.20) & (d0 > 450),
        "ribera": out & (river_d < 45) & (h < 185),
        "water": grid.river,
        "cerro": out & (s > 0.15) & (s < 0.6) & (d0 > 50) & (d0 < 160) & (x > 0) & (y > -40),
        "pena": out & (s > 0.25) & (x > 380) & (d0 > 400) & (d0 < 900),
    }


def distance_to(grid, mask):
    """Distance (m) of every cell to the nearest masked cell, by a two-pass chamfer."""
    n = grid.n
    d = np.where(mask, 0.0, 1e9)
    a, b = grid.step, grid.step * math.sqrt(2)
    for _ in range(2):
        for r in range(n):
            for c in range(n):
                v = d[r, c]
                if r > 0:
                    v = min(v, d[r - 1, c] + a)
                    if c > 0:
                        v = min(v, d[r - 1, c - 1] + b)
                    if c < n - 1:
                        v = min(v, d[r - 1, c + 1] + b)
                if c > 0:
                    v = min(v, d[r, c - 1] + a)
                d[r, c] = v
        for r in range(n - 1, -1, -1):
            for c in range(n - 1, -1, -1):
                v = d[r, c]
                if r < n - 1:
                    v = min(v, d[r + 1, c] + a)
                    if c > 0:
                        v = min(v, d[r + 1, c - 1] + b)
                    if c < n - 1:
                        v = min(v, d[r + 1, c + 1] + b)
                if c < n - 1:
                    v = min(v, d[r, c + 1] + a)
                d[r, c] = v
    return d


def north_stream(grid):
    """The stream that runs past the croa on the north (the river cells north of the croa and east of x=-200)."""
    return grid.river & (grid.y > 20) & (grid.y < 260) & (grid.x > -200)


# Fields of Alto do Castro, the mother (Iria, 20-12): west and south of it, denser near, along the contours,
# contiguous irregular plots of 0.1-0.5 ha, never across a stream nor on a site of Castrolandin; edges are low
# earth banks, not walled terraces. Base: Cobas y Parcero 2006: 12 and 81 (undated terraces to the west).
ALTO_FIELDS_HA = 36.0         # cap of plots, crop and fallow (35-40 people, ~0.5 ha each); about 31 ha fit S and W without crossing water
ALTO_BEARINGS = (150.0, 300.0)  # from Alto: S through W
ALTO_MAX_M = 650.0
PLOT_HA = (0.1, 0.5)
BAND_DH = 3.0                 # metres of height per band of plots: the plots run along the contours


def alto_plots(grid, river_d, taken, rng_seed=4242):
    ax, ay = FAR_POINT_ALTO
    za = grid.z(ax, ay)
    dx, dy = grid.x - ax, grid.y - ay
    dist = np.hypot(dx, dy)
    bear = (np.degrees(np.arctan2(dx, dy)) + 360.0) % 360.0
    noise = np.random.default_rng(rng_seed).uniform(0, 1, grid.h.shape)
    allowed = ((bear >= ALTO_BEARINGS[0]) & (bear <= ALTO_BEARINGS[1]) & (dist > 40) & (dist < ALTO_MAX_M)
               & (grid.h <= za - 3.0) & (grid.slope <= 0.22) & (grid.slope >= 0.03) & ~grid.river & (river_d > 8)
               & ~taken & (np.hypot(grid.x, grid.y) > 150))
    # only what can be reached from Alto without crossing water (4-neighbour flood: a stream line blocks it)
    import collections
    reach = np.zeros_like(allowed)
    q = collections.deque(zip(*np.nonzero(allowed & (dist < 90))))
    for r, c in q:
        reach[r, c] = True
    n = grid.n
    while q:
        r, c = q.popleft()
        for dr, dc in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            rr, cc = r + dr, c + dc
            if 0 <= rr < n and 0 <= cc < n and allowed[rr, cc] and not reach[rr, cc]:
                reach[rr, cc] = True
                q.append((rr, cc))
    # nearest first, with a ragged edge
    order = np.argsort((np.where(reach, dist * (1 + 0.35 * noise), np.inf)).ravel())
    want = int(ALTO_FIELDS_HA * 1e4 / grid.step ** 2)
    block = np.zeros_like(reach)
    block.ravel()[order[:min(want, int(reach.sum()))]] = True
    # plots: bands of height, cut along the bearing into pieces of 0.1-0.5 ha
    rng = np.random.default_rng(rng_seed + 1)
    band = np.floor((za - grid.h) / BAND_DH).astype(int)
    cell_ha = grid.step ** 2 / 1e4
    plots = []
    for b in np.unique(band[block]):
        rr, cc = np.nonzero(block & (band == b))
        k = np.argsort(bear[rr, cc])
        rr, cc = rr[k], cc[k]
        cur, target, last = [], rng.uniform(*PLOT_HA) * 0.9 + 0.05, None
        for r, c in zip(rr, cc):
            gap = last is not None and (bear[r, c] - last) * math.pi / 180 * dist[r, c] > 2.5 * grid.step
            if cur and (len(cur) * cell_ha >= target or gap):
                plots.append(cur)
                cur, target = [], rng.uniform(*PLOT_HA) * 0.9 + 0.05
            cur.append((r, c))
            last = bear[r, c]
        if cur:
            plots.append(cur)
    # plots under 0.1 ha join the neighbour they touch most (or go back to the monte)
    label = np.full(grid.h.shape, -1)
    for i, pl in enumerate(plots):
        for r, c in pl:
            label[r, c] = i
    for i, pl in enumerate(plots):
        if len(pl) * cell_ha >= PLOT_HA[0]:
            continue
        votes = collections.Counter()
        for r, c in pl:
            for dr, dc in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                rr, cc = r + dr, c + dc
                if 0 <= rr < n and 0 <= cc < n and label[rr, cc] not in (-1, i) and \
                        len(plots[label[rr, cc]]) * cell_ha < PLOT_HA[1]:
                    votes[label[rr, cc]] += 1
        dest = votes.most_common(1)[0][0] if votes else -1
        for r, c in pl:
            label[r, c] = dest
    for i in np.unique(label):      # what is still under 0.1 ha (bits with no neighbour) goes back to the monte
        if i >= 0 and (label == i).sum() * cell_ha < PLOT_HA[0]:
            label[label == i] = -1
    out = []
    ids = [i for i in np.unique(label) if i >= 0]
    order = list(rng.permutation(len(ids)))
    tot = {"campo": 0.0, "barbecho": 0.0}
    for j in order:
        mask = label == ids[j]
        ha = float(mask.sum()) * cell_ha
        state = "campo" if tot["campo"] <= tot["barbecho"] else "barbecho"
        tot[state] += ha
        out.append((mask, ha, state))
    return out


def far_site(far, az_range, d_range, kind):
    best = None
    for az in np.arange(az_range[0], az_range[1] + 0.1, 2.5):
        ray = []
        for d in np.arange(d_range[0], d_range[1] + 1, 25.0):
            x, y = d * math.sin(math.radians(az)), d * math.cos(math.radians(az))
            ray.append((far.z(x, y), x, y))
        if kind == "pass":
            crest = max(ray)                          # the crest on this bearing
            if best is None or crest[0] < best[0]:
                best = crest
        else:
            for z, x, y in ray:
                if z > 430:
                    sl = far.slope(x, y)
                    if best is None or sl < best[0]:
                        best = (sl, x, y)
    return best[1], best[2]


def r1(v):
    return round(float(v), 1)


def build(move=False, bake=False):
    grid = T.Grid(STEP)
    ring = T.croa_ring()
    river_d = distance_to(grid, grid.river)
    ns_d = distance_to(grid, north_stream(grid))
    R = rules(grid, ring, river_d, ns_d)
    zonas = json.load(open(os.path.join(ROOT, "data", "zonas.json"), encoding="utf-8"))["registros"]
    zsites = {r["id"]: r for r in zonas if r.get("tipo") == "sitio"}
    places = [r for r in json.load(open(os.path.join(ROOT, "data", "actividades.json"), encoding="utf-8"))["registros"]
              if r.get("tipo") == "lugar"]
    solares = [r for r in json.load(open(os.path.join(ROOT, "data", "construccion.json"), encoding="utf-8"))["registros"]
               if r.get("tipo") == "solar"]
    taken = T.point_in_poly(grid.x, grid.y, ring)
    regions = {}
    order = ["regato", "pozo_grande", "vado", "xabre_del_cerro", "agra_de_abajo", "ladera_del_sol", "veiga_del_rio",
             "monte_del_castro", "aliseda_del_rio", "robledal_vaguada", "pena_suelta", "robledal_valle"]
    for sid in order:
        seed, rule, _col, _why = SITES[sid]
        ha = zsites[sid]["hectareas"]
        region = T.grow(grid, seed, R[rule], max(ha, STEP * STEP / 1e4), taken)
        regions[sid] = region
        if rule != "water":
            taken = taken | region
    plots = alto_plots(grid, river_d, taken)
    t, parent = T.walk_tree(grid, (0.0, 0.0))
    records = [{
        "id": "marco", "tipo": "marco",
        "sistema": "Metros locales de tools/render/geo.py: x al este, y al norte, origen en el centro de la croa "
                   "(42.63682 N, 8.55234 O). En Unreal: X = x * 100, Y = -y * 100 (cm); Z, la altura del relieve "
                   "del año 1 en metros sobre el mar (z de cada punto) * 100.",
        "relieve": "game/Content/Terreno/castrolandin_1009.png con castrolandin_1009_ano1.png (relieve del año 1); "
                   "fuera del recorte de 2 km, comarca_a.png (MDT25)",
        "recorte_m": [r1(grid.x.min() - STEP / 2), r1(grid.y.min() - STEP / 2), r1(grid.x.max() + STEP / 2),
                      r1(grid.y.max() + STEP / 2)],
        "rejilla_m": STEP,
        "minutos": "Tiempo a pie desde el centro de la croa por el camino de menos tiempo (función de Tobler, 16 vecinos, esquinas redondeadas; "
                   "x %.2f por los rodeos; vadear un arroyo, 40 s). Los «minutos» de zonas.json son de equilibrio: "
                   "minutos_relieve es la cifra del relieve para cuando se ajusten (Roi)." % WALK_FACTOR,
        "certeza": "consenso", "fuentes": ["ign_mdt05"],
        "nota": "Las alturas son del MDT05 del IGN con los cambios del año 1 (docs/arte/relieve-ano-1.md); el agua, de "
                "las líneas de ríos del mapa IGN Base. La ortofoto no se usa para colocar nada (R2 de Iria)."}]
    site_out = {}
    for sid in order:
        region = regions[sid]
        seed, rule, col, why = SITES[sid]
        rr, cc = np.nonzero(region)
        cx, cy = float(grid.x[rr, cc].mean()), float(grid.y[rr, cc].mean())
        # the point: the cell of the region nearest to its centroid (a non-convex area keeps it inside)
        k = int(np.argmin((grid.x[rr, cc] - cx) ** 2 + (grid.y[rr, cc] - cy) ** 2))
        px, py = float(grid.x[rr[k], cc[k]]), float(grid.y[rr[k], cc[k]])
        # minutes: to the cell of the region reached first
        mins = t[rr, cc] / 60.0 * WALK_FACTOR
        j = int(np.argmin(mins))
        minutes = float(mins[j])
        # work point (P1271-P1272, Roi): the cell of the area within 1.2 x the core's minutes that is
        # nearest to the site's point; if there is none, the first cell reached (light step and a cut)
        core = zsites[sid]["minutos"]
        ok = mins <= WORK_FACTOR * core
        if ok.any():
            d2 = np.where(ok, (grid.x[rr, cc] - px) ** 2 + (grid.y[rr, cc] - py) ** 2, np.inf)
            w = int(np.argmin(d2))
            work_rule = "P1271" if minutes <= core else "P1272"
        else:
            w = j
            work_rule = "P1272 sin punto"
        tgt = (rr[w], cc[w])
        wx, wy = float(grid.x[tgt]), float(grid.y[tgt])
        pts = T.simplify(T.chaikin(T.path_to(grid, parent, tgt)), STEP * 0.35)
        area, holes = (None, []) if rule == "water" and len(rr) <= 3 else T.outline(grid, region, with_holes=True)
        z = zsites[sid]
        rec = {
            "id": sid, "tipo": "sitio", "sitio": sid, "lugar": z["lugar"],
            "punto": [r1(px), r1(py), r1(grid.z(px, py))],
            "area": [[r1(a), r1(b)] for a, b in area] if area else None,
            "huecos": [[[r1(a), r1(b)] for a, b in hole] for hole in holes],
            "hectareas_relieve": round(len(rr) * STEP * STEP / 1e4, 2),
            "hectareas_zonas": z["hectareas"],
            "minutos_relieve": round(minutes, 1),
            "minutos_zonas": z["minutos"],
            "punto_trabajo": [r1(wx), r1(wy), r1(grid.z(wx, wy))],
            "minutos_trabajo": round(float(mins[w]), 1),
            "regla_trabajo": WORK_RULES[work_rule],
            "fuera_del_recorte": False,
            "regla": why,
            "certeza": "reconstruccion", "fuentes": SRC, "documento": DOC,
        }
        records.append(rec)
        site_out[sid] = (rec, pts, col)
    far = T.FarGrid()
    for sid, (az, dr, kind, col, why) in FAR_SITES.items():
        x, y = far_site(far, az, dr, kind)
        z = zsites[sid]
        # minutes: to the edge of the crop on the least-time tree, then straight on at Tobler's speed
        bear = math.atan2(x, y)
        ex, ey = x, y
        for d in np.arange(0, 4000, 8.0):
            qx, qy = d * math.sin(bear), d * math.cos(bear)
            if not grid.inside(qx, qy) or not (grid.x.min() + 16 < qx < grid.x.max() - 16
                                                 and grid.y.min() + 16 < qy < grid.y.max() - 16):
                break
            ex, ey = qx, qy
        er, ec = grid.cell(ex, ey)
        pts = T.path_to(grid, parent, (er, ec))
        rest = math.hypot(x - ex, y - ey)
        rise = far.z(x, y) - grid.h[er, ec]
        minutes = (float(t[er, ec]) + rest / (T.tobler_kmh(rise / rest) / 3.6)) / 60.0 * WALK_FACTOR
        pts = T.simplify(T.chaikin(pts), STEP * 0.35) + [(x, y)]
        rec = {"id": sid, "tipo": "sitio", "sitio": sid, "lugar": z["lugar"],
               "punto": [r1(x), r1(y), r1(far.z(x, y))], "area": None, "huecos": [],
               "hectareas_relieve": None, "hectareas_zonas": z["hectareas"],
               "minutos_relieve": round(minutes, 1), "minutos_zonas": z["minutos"],
               "punto_trabajo": [r1(x), r1(y), r1(far.z(x, y))], "minutos_trabajo": round(minutes, 1),
               "regla_trabajo": WORK_RULES["P1272 sin punto"] if minutes > WORK_FACTOR * z["minutos"] else WORK_RULES["P1272"],
               "fuera_del_recorte": True,
               "regla": why + " (MDT25 de la comarca; el área no se dibuja: está fuera del relieve fino)",
               "certeza": "reconstruccion", "fuentes": SRC, "documento": DOC}
        records.append(rec)
        site_out[sid] = (rec, pts, col)
    # paths
    paths = []
    for sid, (rec, pts, _col) in site_out.items():
        P = [[r1(a), r1(b), r1(grid.z(a, b) if grid.inside(a, b) else far.z(a, b))] for a, b in pts]
        length = sum(math.hypot(P[i + 1][0] - P[i][0], P[i + 1][1] - P[i][1]) for i in range(len(P) - 1))
        paths.append({"id": "camino_" + sid, "tipo": "camino", "desde": "croa", "hasta": sid, "puntos": P,
                      "longitud_m": round(length), "minutos_relieve": rec["minutos_trabajo"],
                      "certeza": "reconstruccion", "fuentes": ["ign_mdt05"],
                      "nota": "Camino de menos tiempo a pie sobre el relieve del año 1 hasta el punto de trabajo del sitio "
                              "(P1272); los caminos que comparten tramo salen del mismo árbol, así que se juntan como lo "
                              "harían las sendas."})
    # Alto do Castro (fuera): its path
    ar, ac = grid.cell(*FAR_POINT_ALTO)
    pts = T.simplify(T.chaikin(T.path_to(grid, parent, (ar, ac))), STEP * 0.35)
    P = [[r1(a), r1(b), r1(grid.z(a, b))] for a, b in pts]
    alto_min = round(float(t[ar, ac]) / 60.0 * WALK_FACTOR, 1)
    paths.append({"id": "camino_alto_do_castro", "tipo": "camino", "desde": "croa", "hasta": "alto_do_castro",
                  "puntos": P, "longitud_m": round(sum(math.hypot(P[i + 1][0] - P[i][0], P[i + 1][1] - P[i][1])
                                                       for i in range(len(P) - 1))),
                  "minutos_relieve": alto_min, "certeza": "reconstruccion", "fuentes": ["ign_mdt05"],
                  "nota": "Hacia la madre, Alto do Castro, a 0,8 km al SSE (R5)."})
    # places of the agenda
    by_place = {}
    for sid, (rec, _p, _c) in site_out.items():
        by_place.setdefault(rec["lugar"], []).append(sid)
    croa_pts = [[r1(a), r1(b)] for a, b in T.simplify([tuple(p) for p in ring] + [tuple(ring[0])], 0.8)[:-1]]
    place_recs = []
    for p in places:
        pid = p["id"]
        rec = {"id": "lugar_" + pid, "tipo": "lugar", "lugar": pid, "sitios": sorted(by_place.get(pid, []))}
        if pid == "casa":
            rec.update(punto=None, area=None,
                       nota="Cada casa es su solar (registros «solar»): el núcleo pone cada cabaña en uno de los solares "
                            "de construccion.json (P319). Solar reconstruido (R3): ninguno calca el plano de las casas de "
                            "piedra de hoy.")
        elif pid == "croa":
            rec.update(punto=[0.0, 0.0, r1(grid.z(0, 0))], area=croa_pts, fuentes=SRC + ["ayan_coord_2002"],
                       nota="El borde de la croa trazado en tools/render/planta.py (MDT05 y ortofoto, solo la forma del "
                            "terreno). En el año 1 no hay recinto: es la cima del cerro.")
        elif pid == "fuera":
            mid = P[len(P) // 2]
            rec.update(punto=mid, area=None, destino=[FAR_POINT_ALTO[0], FAR_POINT_ALTO[1], r1(grid.z(*FAR_POINT_ALTO))],
                       nota="De camino: la mitad del camino a Alto do Castro (destino, a %.0f min)." % alto_min)
        else:
            sids = by_place.get(pid, [])
            near = min(sids, key=lambda s: site_out[s][0]["minutos_relieve"]) if sids else None
            rec.update(punto=site_out[near][0]["punto"] if near else None, area=None, sitio_defecto=near,
                       nota="Sin zona, la gente va al sitio más cercano de este lugar (sitio_defecto); los demás sitios, "
                            "por su zona.")
        rec.setdefault("fuentes", SRC)
        rec.update(certeza="reconstruccion", documento=DOC)
        place_recs.append(rec)
    # solars (P1274): placed from the original P319 list; with move=True, construccion.json gets the result
    houses = [(T.geo.ortho_px_to_local(hh[0], hh[1]), hh[2]) for hh in T.planta.ROUND_HOUSES]
    obra = [r for r in json.load(open(CONSTRUCTION, encoding="utf-8"))["registros"] if r.get("id") == "cabana_perecedera"][0]
    min_d = int(round(obra["medidas"]["diametro_interior_m"]["minimo"] * 10))
    placed = place_solars(grid, ring, houses, min_d)
    if move:
        write_construction(placed)
    current = {r["id"]: r for r in json.load(open(CONSTRUCTION, encoding="utf-8"))["registros"] if r.get("tipo") == "solar"}
    site_data = solar_site_data(grid, ring, regions, list(current.values()))
    for sid, rec in site_data.items():
        if current[sid].get("sitio", {}) != dict(current[sid].get("sitio", {}), **rec):
            if not bake:
                print("AVISO: el «sitio» de %s en construccion.json no es el del relieve: pasa --hornear-sitios" % sid)
    if bake:
        write_site_data(site_data)
    sol_recs = []
    for s in placed:
        if s["estado"] == "quitado" or s["id"] not in current:
            continue
        c = current[s["id"]]
        x, y, d = c["x_dm"] / 10.0, c["y_dm"] / 10.0, c["diametro_max_dm"]
        if (round(x, 1), round(y, 1), d) != (round(s["x"], 1), round(s["y"], 1), s["d"]):
            print("AVISO: %s en construccion.json no es el de P1274: pasa --mover-solares" % s["id"])
        rad = d / 20.0
        zs = [grid.z(x + rad * math.cos(a), y + rad * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 16, endpoint=False)]
        sol_recs.append({"id": s["id"], "tipo": "solar", "solar": s["id"], "punto": [x, y, r1(grid.z(x, y))],
                         "diametro_dm": d, "antes_dm": [round(s["antes"][0] * 10), round(s["antes"][1] * 10), s["antes"][2]],
                         "estado": s["estado"], "problemas_antes": s["problemas"],
                         "desnivel_m": round(max(zs) - min(zs), 2),
                         "sitio": site_data[s["id"]],
                         "certeza": "reconstruccion", "fuentes": ["ign_mdt05"],
                         "nota": "Solar reconstruido (R3), colocado con P1274 (Roi, demo-unreal.md §14): a ≥ 1 m de las casas "
                                 "y muros de piedra de hoy (planta.py: casas, edificio y cuarto rectangulares, vestíbulo y muros), ≥ 3 m del borde de la croa, ≥ 1,5 m de otro solar, "
                                 "pendiente ≤ 15 %. En pantalla, Unreal los desordena y gira (tareas-pc §3.13)."})
    plot_recs = []
    for i, (mask, ha, state) in enumerate(sorted(plots, key=lambda p: -p[1])):
        area, holes = T.outline(grid, mask, with_holes=True)
        rr, cc = np.nonzero(mask)
        plot_recs.append({"id": "parcela_alto_%03d" % (i + 1), "tipo": "parcela", "castro": "alto_do_castro",
                          "estado": state, "hectareas": round(ha, 2),
                          "punto": [r1(grid.x[rr, cc].mean()), r1(grid.y[rr, cc].mean()),
                                    r1(grid.z(float(grid.x[rr, cc].mean()), float(grid.y[rr, cc].mean())))],
                          "area": [[r1(a), r1(b)] for a, b in area],
                          "huecos": [[[r1(a), r1(b)] for a, b in hole] for hole in holes],
                          "certeza": "reconstruccion", "fuentes": ["cobas_parcero_2006", "ign_mdt05"],
                          "documento": "docs/historia/castros/alto-do-castro.md",
                          "nota": "Campo o barbecho de Alto do Castro (estado). Linde: talud bajo de tierra con hierba "
                                  "(0,3-0,8 m) en el lado de abajo, nunca muro de piedra. Las terrazas al O de Alto no "
                                  "están fechadas (Cobas y Parcero 2006: 12, 81): su forma y su sitio son reconstrucción."})
    records[0]["parcelas_alto"] = ("Al O y al S de Alto do Castro, de la más cercana hacia fuera, siguiendo las curvas "
                                   "(bandas de %.0f m de altura), de %.1f a %.1f ha, sin cruzar el agua ni pisar un sitio "
                                   "de Castrolandín; mitad campo y mitad barbecho" % (BAND_DH, PLOT_HA[0], PLOT_HA[1]))
    removed = [s["id"] for s in placed if s["estado"] == "quitado"]
    records[0]["solares_quitados"] = removed
    doc = {"esquema": "lugar_terreno", "version": 1,
           "registros": records[:1] + place_recs + [r for r in records[1:]] + sol_recs + plot_recs + paths}
    with open(OUT_JSON, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return grid, ring, regions, site_out, paths, placed, houses, plot_recs


def draw(grid, ring, regions, site_out, paths, sol_recs, houses, plots=()):
    from PIL import Image, ImageDraw, ImageFont
    h = grid.h2
    gy, gx = np.gradient(h, 2.0)
    shade = np.clip((-gx * 0.6 + gy * 0.8) / np.sqrt(1 + gx ** 2 + gy ** 2) * 1.6 + 0.62, 0, 1)
    t = (h - h.min()) / (h.max() - h.min())
    base = np.stack([0.80 + 0.12 * t, 0.78 + 0.08 * t, 0.66 + 0.04 * t], -1) * shade[..., None]
    c = np.floor(h / 10) % 2
    edge = (np.abs(np.diff(c, axis=0, prepend=c[:1])) + np.abs(np.diff(c, axis=1, prepend=c[:, :1]))) > 0
    base[edge] *= 0.78
    river2 = T.ra.read_png8(T.ra.MASK) == 2
    base[river2] = (0.15, 0.35, 0.80)
    img = (base * 255).astype(np.uint8)
    S = 1.6
    n2 = h.shape[0]
    im = Image.fromarray(img).resize((int(n2 * S), int(n2 * S)), Image.BILINEAR).convert("RGBA")
    over = Image.new("RGBA", im.size, (0, 0, 0, 0))
    dr = ImageDraw.Draw(over)

    def px(x, y):
        return ((x / 2.0 + T.COL0) * S, (T.ROW0 - y / 2.0) * S)
    for sid, (rec, pts, col) in sorted(site_out.items(), key=lambda kv: -(kv[1][0]["hectareas_relieve"] or 0)):
        if rec["area"]:
            layer = Image.new("RGBA", im.size, (0, 0, 0, 0))
            dl = ImageDraw.Draw(layer)
            dl.polygon([px(a, b) for a, b in rec["area"]], fill=col + (95,), outline=col + (255,))
            for hole in rec["huecos"]:
                dl.polygon([px(a, b) for a, b in hole], fill=(0, 0, 0, 0), outline=col + (255,))
            over = Image.alpha_composite(over, layer)
    dr = ImageDraw.Draw(over)
    for pl in plots:
        col = (190, 140, 60) if pl["estado"] == "campo" else (150, 170, 100)
        dr.polygon([px(a, b) for a, b in pl["area"]], fill=col + (120,), outline=(90, 70, 40, 255))
    for p in paths:
        q = [px(a, b) for a, b, _z in p["puntos"]]
        dr.line(q, fill=(110, 60, 30, 255), width=3)
    dr.polygon([px(a, b) for a, b in ring], outline=(30, 30, 30, 255), fill=(250, 245, 230, 120))
    im = Image.alpha_composite(im, over)
    dr = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype("DejaVuSans-Bold.ttf", 15)
        small = ImageFont.truetype("DejaVuSans.ttf", 13)
    except OSError:
        font = small = ImageFont.load_default()
    W, H = im.size

    def tag(text, x, y, colour=(25, 20, 15)):
        tw = dr.textlength(text, font=font)
        X, Y = min(max(x - tw / 2, 4), W - tw - 4), min(max(y, 4), H - 22)
        dr.rectangle([X - 3, Y - 2, X + tw + 3, Y + 17], fill=(250, 246, 235))
        dr.text((X, Y), text, fill=colour, font=font)
    for sid, (rec, pts, col) in site_out.items():
        x, y = rec["punto"][0], rec["punto"][1]
        if rec["fuera_del_recorte"]:
            bear = math.atan2(x, y)
            q = px(*pts[-2]) if len(pts) > 1 else px(0, 0)
            tag("→ %s (%.0f min, fuera)" % (rec["sitio"].replace("_", " "), rec["minutos_relieve"]), q[0], q[1] - 26)
            continue
        q = px(x, y)
        dr.ellipse([q[0] - 4, q[1] - 4, q[0] + 4, q[1] + 4], fill=col, outline=(0, 0, 0))
        tag("%s · %.0f min" % (rec["sitio"].replace("_", " "), rec["minutos_relieve"]), q[0], q[1] + 6)
    a = px(*FAR_POINT_ALTO)
    dr.ellipse([a[0] - 6, a[1] - 6, a[0] + 6, a[1] + 6], outline=(0, 0, 0), width=2)
    tag("Alto do Castro (fuera)", a[0], a[1] + 8)
    # inset: the croa with the solars before (crossed) and after P1274, and today's stone houses (grey), R3
    box = 560
    ins = Image.new("RGB", (box, box), (246, 242, 230))
    di = ImageDraw.Draw(ins)
    sc = box / 104.0

    def pi(x, y):
        return (box / 2 + (x - 1.0) * sc, box / 2 - (y - 1.0) * sc + 10)
    di.polygon([pi(x, y) for x, y in ring], outline=(30, 30, 30), fill=(236, 228, 205))
    for (hx, hy), d in houses:
        r = d / 2 * sc
        q = pi(hx, hy)
        di.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(190, 190, 190), outline=(120, 120, 120))
    for poly in STONE_POLYS:
        di.polygon([pi(a, b) for a, b in poly], fill=(190, 190, 190), outline=(120, 120, 120))
    for a, b in STONE_PTS:
        q = pi(a, b)
        di.ellipse([q[0] - 1.5, q[1] - 1.5, q[0] + 1.5, q[1] + 1.5], fill=(130, 130, 130))
    for st in sol_recs:
        if st["estado"] == "igual":
            continue
        ox, oy, od = st["antes"]
        q = pi(ox, oy)
        r = od / 20.0 * sc
        di.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], outline=(150, 60, 50))
        di.line([q[0] - r * 0.7, q[1] - r * 0.7, q[0] + r * 0.7, q[1] + r * 0.7], fill=(170, 40, 30), width=2)
        di.line([q[0] - r * 0.7, q[1] + r * 0.7, q[0] + r * 0.7, q[1] - r * 0.7], fill=(170, 40, 30), width=2)
        if st["estado"] != "quitado":
            di.line([q, pi(st["x"], st["y"])], fill=(60, 60, 160), width=1)
    for st in sol_recs:
        if st["estado"] == "quitado":
            continue
        q = pi(st["x"], st["y"])
        r = st["d"] / 20.0 * sc
        colr = {"igual": (30, 110, 40), "movido": (40, 70, 190), "movido y menor": (210, 130, 20)}[st["estado"]]
        di.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], outline=colr, width=1)
        di.text((q[0] - 6, q[1] - 7), st["id"][-2:], fill=colr, font=small)
    di.text((6, 4), "solares de P319 (P1274): verde, igual; azul, movido;", fill=(20, 20, 20), font=small)
    di.text((6, 20), "naranja, movido y menor; tachado, donde estaba", fill=(20, 20, 20), font=small)
    di.text((6, box - 18), "gris: casas y muros de piedra de hoy (planta.py); a 1 m o más", fill=(20, 20, 20), font=small)
    im = im.convert("RGB")
    im.paste(ins, (10, H - box - 10))
    ImageDraw.Draw(im).rectangle([10, H - box - 10, 10 + box, H - 10], outline=(30, 30, 30), width=2)
    # caption
    cap = ("Castrolandín, año 1 (300 a. C.): lugares de la agenda y sitios de las zonas sobre el relieve real "
           "(MDT05 © IGN, retocado para el año 1; ríos del mapa IGN Base), con el camino de menos tiempo desde la croa. "
           "Curvas cada 10 m. Recorte de 2 × 2 km, norte arriba. Sitios, áreas y caminos: reconstrucción (data/lugares_terreno.json).")
    bar = 58
    out = Image.new("RGB", (W, H + bar), (20, 18, 15))
    out.paste(im, (0, 0))
    d2 = ImageDraw.Draw(out)
    words, lines, cur = cap.split(), [], ""
    for wd in words:
        if d2.textlength(cur + " " + wd, font=small) > W - 20:
            lines.append(cur)
            cur = wd
        else:
            cur = (cur + " " + wd).strip()
    lines.append(cur)
    for i, line in enumerate(lines[:3]):
        d2.text((10, H + 6 + i * 17), line, fill=(235, 230, 215), font=small)
    os.makedirs(os.path.dirname(OUT_IMG), exist_ok=True)
    out.save(OUT_IMG, quality=87)


def main():
    move = "--mover-solares" in sys.argv[1:]
    bake = "--hornear-sitios" in sys.argv[1:]
    grid, ring, regions, site_out, paths, placed, houses, plot_recs = build(move, bake)
    draw(grid, ring, regions, site_out, paths, placed, houses, plot_recs)
    tot = {k: sum(p['hectareas'] for p in plot_recs if p['estado'] == k) for k in ('campo', 'barbecho')}
    print('parcelas de Alto: %d (%.1f ha de campo, %.1f de barbecho; de %.2f a %.2f ha)' % (len(plot_recs), tot['campo'], tot['barbecho'], min(p['hectareas'] for p in plot_recs), max(p['hectareas'] for p in plot_recs)))
    for sid, (rec, _p, _c) in site_out.items():
        print("%-18s %-12s %6s ha (zonas %5s)  %5.1f min (zonas %3d) trabajo %s  z %.0f m%s" % (
            sid, rec["lugar"], rec["hectareas_relieve"], rec["hectareas_zonas"], rec["minutos_relieve"],
            rec["minutos_zonas"], "%s (%s)" % (rec["minutos_trabajo"], rec["regla_trabajo"][:5]), rec["punto"][2], "  FUERA" if rec["fuera_del_recorte"] else ""))
    for s in placed:
        if s["estado"] != "igual":
            print("%s: %s (%s) de (%.1f, %.1f) a (%.1f, %.1f), %d dm" % (s["id"], s["estado"], ", ".join(s["problemas"]),
                  s["antes"][0], s["antes"][1], s["x"], s["y"], s["d"]))
    print("solares: %d iguales, %d movidos, %d quitados" % tuple(sum(1 for s in placed if s["estado"].startswith(k))
                                                               for k in ("igual", "movido", "quitado")))
    print("escrito", OUT_JSON, "y", OUT_IMG, "(construccion.json también)" if move or bake else "")


if __name__ == "__main__":
    main()
