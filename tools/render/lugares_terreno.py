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
WALK_FACTOR = 1.15      # paths are not straight lines on the grid; nobody walks at Tobler's best

DOC = "docs/historia/castros/vecinos-de-castrolandin.md"
SRC = ["ign_mdt05", "ign_base_hidrografia", "ayan_coord_2002"]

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


def build():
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
        # the path: to the cell of the region reached first
        j = int(np.argmin(t[rr, cc]))
        tgt = (rr[j], cc[j])
        pts = T.path_to(grid, parent, tgt)
        pts = T.simplify(T.chaikin(pts), STEP * 0.35)
        minutes = float(t[tgt]) / 60.0 * WALK_FACTOR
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
               "minutos_relieve": round(minutes, 1), "minutos_zonas": z["minutos"], "fuera_del_recorte": True,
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
                      "longitud_m": round(length), "minutos_relieve": rec["minutos_relieve"],
                      "certeza": "reconstruccion", "fuentes": ["ign_mdt05"],
                      "nota": "Camino de menos tiempo a pie sobre el relieve del año 1; los caminos que comparten tramo "
                              "salen del mismo árbol, así que se juntan como lo harían las sendas."})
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
            rec.update(punto=[0.0, 0.0, r1(grid.z(0, 0))], area=croa_pts,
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
        rec.update(certeza="reconstruccion", fuentes=SRC, documento=DOC)
        place_recs.append(rec)
    # solars
    houses = [(T.geo.ortho_px_to_local(hh[0], hh[1]), hh[2]) for hh in T.planta.ROUND_HOUSES]
    sol_recs = []
    for s in solares:
        x, y = s["x_dm"] / 10.0, s["y_dm"] / 10.0
        r, c = grid.cell(x, y)
        inside = bool(T.point_in_poly(np.array([x]), np.array([y]), ring)[0])
        dist = min(math.hypot(x - hx, y - hy) - (d / 2 + s["diametro_max_dm"] / 20.0) for (hx, hy), d in houses)
        # local slope on the 2 m grid, over the solar's diameter
        rad = s["diametro_max_dm"] / 20.0
        zs = [grid.z(x + rad * math.cos(a), y + rad * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 12, endpoint=False)]
        sol_recs.append({"id": s["id"], "tipo": "solar", "solar": s["id"], "punto": [x, y, r1(grid.z(x, y))],
                         "desnivel_m": round(max(zs) - min(zs), 2), "dentro_de_la_croa": inside,
                         "pisa_casa_de_piedra": dist < 0, "certeza": "reconstruccion", "fuentes": ["ign_mdt05"],
                         "nota": "Solar reconstruido (R3): posición de construccion.json; «pisa_casa_de_piedra» dice si "
                                 "su círculo toca una casa de piedra de hoy (planta.py), solo como comprobación."})
    doc = {"esquema": "lugar_terreno", "version": 1,
           "registros": records[:1] + place_recs + [r for r in records[1:]] + sol_recs + paths}
    with open(OUT_JSON, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return grid, ring, regions, site_out, paths, sol_recs, houses


def draw(grid, ring, regions, site_out, paths, sol_recs, houses):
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
    # inset: the croa with the solars (circles) and today's stone houses (grey), R3
    box = 300
    ins = Image.new("RGB", (box, box), (246, 242, 230))
    di = ImageDraw.Draw(ins)
    sc = box / 110.0

    def pi(x, y):
        return (box / 2 + x * sc, box / 2 - y * sc)
    di.polygon([pi(x, y) for x, y in ring], outline=(30, 30, 30), fill=(236, 228, 205))
    for (hx, hy), d in houses:
        r = d / 2 * sc
        q = pi(hx, hy)
        di.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=(185, 185, 185), outline=(120, 120, 120))
    for s in sol_recs:
        x, y = s["punto"][0], s["punto"][1]
        r = 3.0 * sc
        q = pi(x, y)
        colr = (190, 40, 30) if s["pisa_casa_de_piedra"] else ((30, 110, 40) if s["dentro_de_la_croa"] else (200, 140, 30))
        di.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], outline=colr, width=2)
    di.text((6, 4), "croa: solares del núcleo (círculos)", fill=(20, 20, 20), font=small)
    di.text((6, 20), "y casas de piedra de hoy (gris)", fill=(20, 20, 20), font=small)
    di.text((6, box - 34), "verde: dentro; naranja: en el borde", fill=(20, 20, 20), font=small)
    di.text((6, box - 18), "rojo: toca una casa de piedra", fill=(20, 20, 20), font=small)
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
    grid, ring, regions, site_out, paths, sol_recs, houses = build()
    draw(grid, ring, regions, site_out, paths, sol_recs, houses)
    for sid, (rec, _p, _c) in site_out.items():
        print("%-18s %-12s %6s ha (zonas %5s)  %5.1f min (zonas %3d)  z %.0f m%s" % (
            sid, rec["lugar"], rec["hectareas_relieve"], rec["hectareas_zonas"], rec["minutos_relieve"],
            rec["minutos_zonas"], rec["punto"][2], "  FUERA" if rec["fuera_del_recorte"] else ""))
    bad = [s["id"] for s in sol_recs if s["pisa_casa_de_piedra"]]
    out = [s["id"] for s in sol_recs if not s["dentro_de_la_croa"]]
    print("solares: %d; tocan una casa de piedra: %s; fuera del borde de la croa: %s" % (len(sol_recs), bad or "ninguno", out or "ninguno"))
    print("escrito", OUT_JSON, "y", OUT_IMG)


if __name__ == "__main__":
    main()
