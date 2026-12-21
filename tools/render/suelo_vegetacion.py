"""Evaluates the ground and plant rules of data/suelo_vegetacion.json on the year-1 relief (U1, criteria 2-3).

Reads the rules (data/suelo_vegetacion.json), the relief and water of the year 1 (tools/render/terreno_ano1.py)
and the sites and paths of data/lugares_terreno.json; computes every input of the rules on the 4 m grid,
gives each cell its cover, its ground layer and the density of each species, prints the shares (against the
landscape of the visual bible, 3.1: about 40 % wood, 30 % open heath, 10-15 % fields and meadows) and draws
docs/capturas/render/suelo-vegetacion.jpg (ground layers on the left, the leading species on the right).
The orthophoto is not read (R2 of Iria). The same rules are what Unreal's PCG and the relief material read.

  python3 tools/render/suelo_vegetacion.py            # about 40 s; needs numpy and Pillow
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
import lugares_terreno as L  # noqa: E402

ROOT = T.ROOT
RULES = os.path.join(ROOT, "data", "suelo_vegetacion.json")
PLACES = os.path.join(ROOT, "data", "lugares_terreno.json")
OUT_IMG = os.path.join(ROOT, "docs", "capturas", "render", "suelo-vegetacion.jpg")
BIBLE = {"bosque": (25, 55, 40), "brezal": (20, 40, 30), "campo+prado": (10, 15, 12)}
LEAD_MIN = 0.05      # below this a tree or shrub does not lead the cell in the image (8 feet/ha = 0.027)


def value_noise(grid, cell_m, seed):
    rng = np.random.default_rng(seed)
    x0, y0 = grid.x.min() - cell_m, grid.y.min() - cell_m
    nx = int((grid.x.max() - x0) / cell_m) + 3
    ny = int((grid.y.max() - y0) / cell_m) + 3
    lat = rng.uniform(0, 1, (ny, nx))
    fx, fy = (grid.x - x0) / cell_m, (grid.y - y0) / cell_m
    ix, iy = np.floor(fx).astype(int), np.floor(fy).astype(int)
    tx, ty = fx - ix, fy - iy
    sx, sy = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    a = lat[iy, ix] * (1 - sx) + lat[iy, ix + 1] * sx
    b = lat[iy + 1, ix] * (1 - sx) + lat[iy + 1, ix + 1] * sx
    return a * (1 - sy) + b * sy


def raster_paths(grid, paths):
    m = np.zeros((grid.n, grid.n), bool)
    for p in paths:
        pts = p["puntos"]
        for a, b in zip(pts[:-1], pts[1:]):
            d = math.hypot(b[0] - a[0], b[1] - a[1])
            for t in np.linspace(0, 1, max(2, int(d / 1.0))):
                x, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
                if grid.inside(x, y):
                    m[grid.cell(x, y)] = True
    return m


def inputs(grid, places, rules):
    ring = T.croa_ring()
    x, y = grid.x, grid.y
    out = {"pendiente": grid.slope, "altura": grid.h, "humedad": T.wetness_smooth(grid.wetness(), 2)}
    out["distancia_agua"] = L.distance_to(grid, grid.river)
    paths = [r for r in places if r.get("tipo") == "camino"]
    # the path's distance counts from its centre line: a cell crossed by it is at half a cell
    out["distancia_camino"] = np.maximum(L.distance_to(grid, raster_paths(grid, paths)), 0.0)
    d = np.full(x.shape, 1e4)
    near = np.hypot(x, y) < 900
    d[near] = T.ra.signed_distance(x[near], y[near], ring)
    out["distancia_croa"] = d
    plot = np.full(x.shape, "", dtype=object)
    for r in places:
        if r.get("tipo") == "parcela":
            a = np.array(r["area"])
            box = (x >= a[:, 0].min()) & (x <= a[:, 0].max()) & (y >= a[:, 1].min()) & (y <= a[:, 1].max())
            ins = np.zeros(x.shape, bool)
            ins[box] = T.point_in_poly(x[box], y[box], a)
            for hole in r.get("huecos", []):
                ins[box] &= ~T.point_in_poly(x[box], y[box], np.array(hole))
            plot[ins] = r["estado"]
    out["parcela_alto"] = plot
    sitio = np.full(x.shape, "", dtype=object)
    for r in places:
        if r.get("tipo") == "sitio" and r.get("area"):
            inside = T.point_in_poly(x, y, np.array(r["area"]))
            for hole in r.get("huecos", []):
                inside &= ~T.point_in_poly(x, y, np.array(hole))
            sitio[inside] = r["sitio"]
    out["sitio"] = sitio
    for r in rules:
        if r.get("tipo") == "entrada" and "celda_m" in r:
            out[r["id"]] = value_noise(grid, r["celda_m"], r["semilla"])
    return out


def holds(cond, inp):
    v = inp[cond["entrada"]]
    ok = np.ones(np.shape(v), bool)
    if "en" in cond:
        ok &= np.isin(v, cond["en"])
    if "min" in cond:
        ok &= v >= cond["min"]
    if "max" in cond:
        ok &= v <= cond["max"]
    return ok


def classify(records, inp, shape):
    """Highest priority first; a record with no rules is the default."""
    out = np.full(shape, "", dtype=object)
    for rec in sorted(records, key=lambda r: -r["prioridad"]):
        free = out == ""
        if not rec["reglas"]:
            hit = free
        else:
            hit = np.zeros(shape, bool)
            for rule in rec["reglas"]:
                ok = np.ones(shape, bool)
                for cond in rule:
                    ok &= holds(cond, inp)
                hit |= ok
            hit &= free
        out[hit] = rec.get("capa", rec["id"])
    return out


def species_density(sp, inp):
    """Per cell: trees and shrubs as feet per hectare, mats and grass as cover (0-1); variants apart."""
    shape = inp["cobertura"].shape
    dens = np.zeros(shape)
    for rule in sp["reglas"]:
        if rule.get("variante"):
            continue
        ok = np.isin(inp["cobertura"], rule["coberturas"])
        for cond in rule["condiciones"]:
            ok &= holds(cond, inp)
        v = rule.get("pies_ha", rule.get("cubierta"))
        dens = np.where(ok & (dens == 0), v, dens)
    return dens


def main():
    rules = json.load(open(RULES, encoding="utf-8"))["registros"]
    places = json.load(open(PLACES, encoding="utf-8"))["registros"]
    grid = T.Grid(4.0)
    inp = inputs(grid, places, rules)
    shape = grid.h.shape
    covers = [r for r in rules if r.get("tipo") == "cobertura"]
    layers = [r for r in rules if r.get("tipo") == "capa"]
    species = [r for r in rules if r.get("tipo") == "especie"]
    inp["borde_bosque"] = np.zeros(shape)
    inp["borde_campo"] = np.zeros(shape)
    inp["cobertura"] = classify(covers, inp, shape)
    inp["borde_bosque"] = L.distance_to(grid, inp["cobertura"] == "bosque")
    inp["borde_campo"] = L.distance_to(grid, inp["cobertura"] == "campo")
    soil = classify(layers, inp, shape)
    total = shape[0] * shape[1]
    share = {r["id"]: float((inp["cobertura"] == r["id"]).sum()) / total * 100 for r in covers}
    soil_share = {r["capa"]: float((soil == r["capa"]).sum()) / total * 100 for r in layers}
    dens = {s["id"]: species_density(s, inp) for s in species}
    print("Coberturas (%% del recorte de 2 x 2 km):")
    for k, v in sorted(share.items(), key=lambda kv: -kv[1]):
        print("  %-8s %5.1f %%" % (k, v))
    grouped = {"bosque": share["bosque"] + 0, "brezal": share["brezal"], "campo+prado": share["campo"] + share["prado"] + share.get("barbecho", 0.0)}
    print("  campo %.1f %%, barbecho %.1f %% (Iria: parecidos)" % (share["campo"], share.get("barbecho", 0.0)))
    for k, (lo, hi, aim) in BIBLE.items():
        print("  biblia %-12s %5.1f %% (propuesta %d %%, rango %d-%d)%s" % (
            k, grouped[k], aim, lo, hi, "" if lo <= grouped[k] <= hi else "  FUERA DEL RANGO"))
    print("Capas de suelo:")
    for k, v in sorted(soil_share.items(), key=lambda kv: -kv[1]):
        print("  %-16s %5.1f %%" % (k, v))
    print("Especies (% de celdas donde aparecen):")
    for s in species:
        print("  %-10s %-28s %5.1f %%" % (s["id"], s["cientifico"], float((dens[s["id"]] > 0).mean()) * 100))
    draw(grid, inp, soil, layers, covers, species, dens, share, soil_share, grouped)
    print("escrita", OUT_IMG)
    return 0


def draw(grid, inp, soil, layers, covers, species, dens, share, soil_share, grouped):
    from PIL import Image, ImageDraw, ImageFont
    n = grid.n
    gy, gx = np.gradient(grid.h, grid.step)
    shade = np.clip((-gx * 0.6 + gy * 0.8) / np.sqrt(1 + gx ** 2 + gy ** 2) * 1.3 + 0.72, 0.35, 1.15)

    left = np.zeros((n, n, 3))
    for r in layers:
        left[soil == r["capa"]] = np.array(r["color_previa"]) / 255.0
    water = inp["cobertura"] == "agua"
    left[water] = (40 / 255, 90 / 255, 200 / 255)
    # species: the leading one per cell (trees count 1/300 ha, cover as it is)
    keys = [s["id"] for s in species if s["id"] != "hierba"]
    score = np.stack([dens[k] / (300.0 if s["forma"] in ("arbol", "arbusto") else 1.0)
                      for k, s in zip(keys, [s for s in species if s["id"] != "hierba"])], -1)
    lead = np.argmax(score, -1)
    best = np.max(score, -1)
    right = np.full((n, n, 3), 0.80)
    for i, k in enumerate(keys):
        s = next(s for s in species if s["id"] == k)
        m = (lead == i) & (best > LEAD_MIN)
        right[m] = np.array(s["color_previa"]) / 255.0
    right[(best <= LEAD_MIN) & (dens["hierba"] > 0)] = np.array(next(s for s in species if s["id"] == "hierba")["color_previa"]) / 255.0
    right[water] = (40 / 255, 90 / 255, 200 / 255)
    imgs = []
    for arr in (left, right):
        arr = arr * shade[..., None]
        c = np.floor(grid.h / 10) % 2
        edge = (np.abs(np.diff(c, axis=0, prepend=c[:1])) + np.abs(np.diff(c, axis=1, prepend=c[:, :1]))) > 0
        arr[edge] *= 0.85
        im = Image.fromarray((np.clip(arr, 0, 1) * 255).astype(np.uint8)).resize((760, 760), Image.NEAREST)
        imgs.append(im)
    ring = T.croa_ring()
    S = 760 / n

    def px(x, y):
        return ((x - grid.x[0, 0]) / grid.step * S + S / 2, (grid.y[0, 0] - y) / grid.step * S + S / 2)
    for im in imgs:
        d = ImageDraw.Draw(im)
        d.polygon([px(a, b) for a, b in ring], outline=(20, 20, 20))
    W, H = 760 * 2 + 30, 760 + 330
    out = Image.new("RGB", (W, H), (244, 240, 230))
    out.paste(imgs[0], (10, 40))
    out.paste(imgs[1], (780, 40))
    dr = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("DejaVuSans-Bold.ttf", 16)
        small = ImageFont.truetype("DejaVuSans.ttf", 13)
    except OSError:
        font = small = ImageFont.load_default()
    dr.text((10, 12), "Capas de suelo por reglas (cada 4 m)", fill=(20, 20, 20), font=font)
    dr.text((780, 12), "Especie que domina en cada celda", fill=(20, 20, 20), font=font)
    y0 = 40 + 760 + 12
    for i, r in enumerate(sorted(layers, key=lambda r: -soil_share[r["capa"]])):
        x = 10 + (i % 2) * 380
        y = y0 + (i // 2) * 20
        dr.rectangle([x, y + 2, x + 14, y + 14], fill=tuple(r["color_previa"]), outline=(0, 0, 0))
        dr.text((x + 20, y), "%s · %.0f %%" % (r["capa"].replace("_", " "), soil_share[r["capa"]]), fill=(20, 20, 20), font=small)
    yb = y0 + 4 * 20 + 6
    dr.text((10, yb), "Coberturas: " + ", ".join("%s %.0f %%" % (k, v) for k, v in sorted(share.items(), key=lambda kv: -kv[1])),
            fill=(20, 20, 20), font=small)
    dr.text((10, yb + 18), "Biblia §3.1: bosque %.0f %% (25-55), monte abierto %.0f %% (≈30), campos y prados %.0f %% (10-15)" % (
        grouped["bosque"], grouped["brezal"], grouped["campo+prado"]), fill=(20, 20, 20), font=small)
    for i, s in enumerate(species):
        x = 780 + (i % 2) * 380
        y = y0 + (i // 2) * 19
        dr.rectangle([x, y + 2, x + 14, y + 14], fill=tuple(s["color_previa"]), outline=(0, 0, 0))
        dr.text((x + 20, y), "%s (%s)" % (s["nombre"].split(" (")[0], s["cientifico"].split(" (")[0]), fill=(20, 20, 20), font=small)
    cap = ("Castrolandín, año 1 (300 a. C.): reparto de las capas de suelo y de la vegetación que sale de las reglas de "
           "data/suelo_vegetacion.json sobre el relieve del año 1 (MDT05 © IGN, retocado; ríos del mapa IGN Base) y los sitios "
           "de data/lugares_terreno.json. Recorte de 2 × 2 km, norte arriba, curvas cada 10 m; el contorno negro es la croa. "
           "Sin ortofoto (R2). Reparto, densidades y umbrales: reconstrucción y propuesta de arte.")
    words, lines, cur = cap.split(), [], ""
    for wd in words:
        if dr.textlength(cur + " " + wd, font=small) > W - 20:
            lines.append(cur)
            cur = wd
        else:
            cur = (cur + " " + wd).strip()
    lines.append(cur)
    dr.rectangle([0, H - 70, W, H], fill=(20, 18, 15))
    for i, line in enumerate(lines[:4]):
        dr.text((10, H - 64 + i * 16), line, fill=(235, 230, 215), font=small)
    os.makedirs(os.path.dirname(OUT_IMG), exist_ok=True)
    out.save(OUT_IMG, quality=87)


if __name__ == "__main__":
    sys.exit(main())
