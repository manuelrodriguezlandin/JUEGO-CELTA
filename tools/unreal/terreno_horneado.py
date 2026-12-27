"""Bakes the ground, plants, places, paths, plots and banks of Castrolandin for Unreal (U1; decision 0081).

Runs in the cloud (or anywhere with numpy), not in the editor: it evaluates the rules of
data/suelo_vegetacion.json with the same functions as tools/render/suelo_vegetacion.py (Xoan) on the
year-1 relief, and writes what the editor script tools/unreal/terreno_nivel.py only has to place:

  game/Fuentes/Terreno/capas_a.png, capas_b.png  ground layers as weights (RGBA 8 bit, one channel per
                                                 layer, in the order of terreno.json "capas"), one pixel
                                                 per 4 m cell, row 0 to the north;
  game/Fuentes/Terreno/terreno.json              the grid (how a world position maps to the textures),
                                                 the layers with their preview colour, the plants as
                                                 instances by species, the sites with their work point,
                                                 the granite rocks by group, the paths, the building
                                                 plots (solares) with a small turn and offset each,
                                                 and the banks (lindes) of the
                                                 plots of Alto do Castro, everything in Unreal
                                                 centimetres (X = x * 100, Y = -y * 100, Z = height).

Deterministic (fixed seed): the same data give the same files byte for byte (--comprobar checks that the
committed files are those of today's data). Nothing here is drawn from the orthophoto (R2 of Iria).

  python3 tools/unreal/terreno_horneado.py              # about 15 s; needs numpy
  python3 tools/unreal/terreno_horneado.py --comprobar  # exit 1 if the committed bake is stale
"""
from __future__ import annotations

import argparse
import json
import math
import os
import struct
import sys
import zlib

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "render"))
import suelo_vegetacion as SV  # noqa: E402
import terreno_ano1 as T  # noqa: E402
import lugares_terreno as L  # noqa: E402

OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Terreno")
STEP_M = 4.0
SEED = 20261221
# Presentation choices of this bake (not of the simulation; to review with Xoan and Iria):
MAT_CLUMP_M2 = 4.0        # a clump of a mat (gorse, heather, bramble, fern) covers about 2 x 2 m
MATS_RADIUS_M = 450.0     # mats are placed this far from the croa; beyond, the ground layer carries them
TREES_RADIUS_M = 1100.0   # trees and shrubs: the whole fine relief (the crop reaches ~1.1 km from the croa)
BANK_HEIGHT_CM = 60       # earth bank (talud) between the plots of Alto do Castro: height and width at the
BANK_WIDTH_CM = 150       # foot; reconstruction (field banks of the area, Iria R-review pending)
PLOT_TURN_DEG = 20.0      # building plots: the door looks south-east, give or take this much (Iria, 22-12)
DOOR_BEARING = 135.0      # the door's bearing (clockwise from north): south-east, away from the western storms
DOWNHILL_FROM, DOWNHILL_TO = 90.0, 180.0   # a plot that falls east to south: the door looks down the slope
FORBIDDEN_FROM, FORBIDDEN_TO = 225.0, 315.0  # never between south-west and north-west
DOWNHILL_MIN_SLOPE = 0.03  # below this the plot counts as flat
PLOT_SHIFT_CM = 40        # and moves up to this much from the plot centre (Iria: not a grid)
SKIP_SPECIES = ("hierba",)  # the grass is the ground layer (and Unreal's grass later), not instances
# The granite of the hill (Xoan 27-12, demo-arte point 6; Iria's rule G of the granite, fab-fichas.md): rounded
# boulders (bolo) and flat slabs (losa) where the ground layer is rock, a few boulders in the heath, and broken angular
# rock (pena_rota) only where stone is taken (the site pena_suelta). Per 4 m cell; sizes in m. Presentation choices
# (reconstruction), drawn with their own seed so that no plant moves.
ROCK_SEED = SEED + 7
ROCKS = {
    # group: (ground layers, rocks per cell, size range m, max slope, radius from the croa m)
    "bolo": ({"roca": 0.45, "brezal": 0.006}, (0.6, 2.4), None, TREES_RADIUS_M),
    "losa": ({"roca": 0.18}, (1.5, 3.0), 0.35, TREES_RADIUS_M),
}
BROKEN_ROCK = {"sitio": "pena_suelta", "radio_m": 22.0, "por_celda": 0.35, "tamano_m": (0.8, 2.0)}


def png_rgba(path, rgba):
    """Writes an 8-bit RGBA PNG with the standard library (no Pillow on the PC)."""
    h, w, _ = rgba.shape
    raw = b"".join(b"\x00" + rgba[r].astype(np.uint8).tobytes() for r in range(h))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    data = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(data)
    return data


def heights(grid, x, y):
    """Bilinear height (m) of the 2 m year-1 grid at arrays of local metres (as Grid.z, vectorised)."""
    fc, fr = x / T.STEP + T.COL0, T.ROW0 - y / T.STEP
    c0 = np.clip(np.floor(fc).astype(int), 0, grid.n2 - 2)
    r0 = np.clip(np.floor(fr).astype(int), 0, grid.n2 - 2)
    tc, tr = fc - c0, fr - r0
    a = grid.h2
    return ((a[r0, c0] * (1 - tc) + a[r0, c0 + 1] * tc) * (1 - tr)
            + (a[r0 + 1, c0] * (1 - tc) + a[r0 + 1, c0 + 1] * tc) * tr)


def door_yaw(name, slope_east, slope_north):
    """The yaw (Unreal degrees, 0 = +X east) of a hut's door with no bearing of its own: south-east +-20 deg,
    or down the slope when the plot falls east to south; never between south-west and north-west (Iria,
    reconstruction: shelter from the western storms; construccion.md). The same rule as door_yaw of
    game/Source/Lethes/LethesHut.cpp, which reads the slopes from the relief with four ground traces."""
    bearing = DOOR_BEARING + (stable_unit(name + "/giro") * 2 - 1) * PLOT_TURN_DEG
    if math.hypot(slope_east, slope_north) >= DOWNHILL_MIN_SLOPE:
        down = math.degrees(math.atan2(-slope_east, -slope_north)) % 360.0
        if DOWNHILL_FROM <= down <= DOWNHILL_TO:
            bearing = down
    if FORBIDDEN_FROM <= bearing <= FORBIDDEN_TO:
        bearing = FORBIDDEN_FROM if bearing < 270.0 else FORBIDDEN_TO
    return round(bearing - 90.0, 1)


def cm(x, y, z):
    return [int(round(x * 100)), int(round(-y * 100)), int(round(z * 100))]


def stable_unit(text):
    """A number in [0, 1) from a name: the turn of a plot does not move when another one is added. FNV-1a 32
    of the UTF-8 bytes, the same as FLethesPlaces::StableUnit (game/Source/Lethes/LethesPlaces.cpp), so that
    the preview huts of the editor stand where the game puts the huts of the core."""
    h = 2166136261
    for b in text.encode("utf-8"):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h / 2.0 ** 32


RESERVE = os.path.join(ROOT, "game", "Fuentes", "Vegetacion", "manifiesto.json")


def meshes_for(species_id, key, variant):
    """Meshes to try in order: the Fab one (/Game/Vegetacion/<species>/SM_<key>, when bought or downloaded)
    and Xoan's reserve mat of game/Fuentes/Vegetacion ("alta" variant), imported by cabanas.ps1 into
    /Game/Castro/Vegetacion. The editor takes the first that exists; with none, an engine stand-in."""
    out = ["/Game/Vegetacion/%s/SM_%s" % (species_id, key)]
    if not variant and os.path.isfile(RESERVE):
        for piece in json.load(open(RESERVE, encoding="utf-8")).get("piezas", []):
            if piece.get("especie") == species_id and piece.get("variante") == "alta":
                out.append("/Game/Castro/Vegetacion/" + piece["nombre"])
    return out


def plant_instances(grid, inp, species, rng, near):
    """Instances of every species: [x, y, z (cm), height (cm), yaw (deg)] flattened, by key."""
    out = {}
    cell_ha = STEP_M * STEP_M / 10000.0
    for sp in species:
        if sp["id"] in SKIP_SPECIES:
            continue
        rules = [(None, r) for r in sp["reglas"] if not r.get("variante")]
        rules += [(r["variante"], r) for r in sp["reglas"] if r.get("variante")]
        for variant in sorted({v for v, _ in rules}, key=lambda v: v or ""):
            dens = np.zeros(grid.h.shape)
            mats = False
            for v, rule in rules:
                if v != variant:
                    continue
                ok = np.isin(inp["cobertura"], rule["coberturas"])
                for cond in rule["condiciones"]:
                    ok &= SV.holds(cond, inp)
                if "pies_ha" in rule:
                    value = rule["pies_ha"] * cell_ha
                else:
                    value = rule["cubierta"] * STEP_M * STEP_M / MAT_CLUMP_M2
                    mats = True
                dens = np.where(ok & (dens == 0), value, dens)
            radius = MATS_RADIUS_M if mats else TREES_RADIUS_M
            dens = np.where(near <= radius, dens, 0.0)
            whole = np.floor(dens).astype(int)
            count = whole + (rng.random(dens.shape) < dens - whole)
            rows, cols = np.nonzero(count)
            reps = count[rows, cols]
            rows, cols = np.repeat(rows, reps), np.repeat(cols, reps)
            n = rows.size
            x = grid.x[rows, cols] + (rng.random(n) - 0.5) * STEP_M
            y = grid.y[rows, cols] + (rng.random(n) - 0.5) * STEP_M
            z = heights(grid, x, y)
            lo, hi = sp["altura_m"]
            if variant == "tocon":
                lo, hi = 0.3, 0.8
            tall = lo + (hi - lo) * rng.random(n)
            yaw = rng.random(n) * 360.0
            flat = np.stack([np.round(x * 100), np.round(-y * 100), np.round(z * 100), np.round(tall * 100),
                             np.round(yaw)], axis=1).astype(np.int64).ravel().tolist()
            key = sp["id"] + ("_" + variant if variant else "")
            out[key] = {"especie": sp["id"], "variante": variant or "", "forma": "tocon" if variant == "tocon" else sp["forma"],
                        "nombre": sp["nombre"], "cientifico": sp["cientifico"], "color_previa": sp["color_previa"],
                        "altura_m": [lo, hi], "sin_verificar": bool(sp.get("sin_verificar")),
                        "mallas": meshes_for(sp["id"], key, variant), "instancias": flat}
    return out


def rock_instances(grid, soil, inp, near, places):
    """The granite boulders, slabs and broken rock: [x, y, z (cm), size (cm), yaw (deg)] flattened, by group."""
    rng = np.random.default_rng(ROCK_SEED)
    out = {}

    def scatter(dens, size):
        whole = np.floor(dens).astype(int)
        count = whole + (rng.random(dens.shape) < dens - whole)
        rows, cols = np.nonzero(count)
        reps = count[rows, cols]
        rows, cols = np.repeat(rows, reps), np.repeat(cols, reps)
        n = rows.size
        x = grid.x[rows, cols] + (rng.random(n) - 0.5) * STEP_M
        y = grid.y[rows, cols] + (rng.random(n) - 0.5) * STEP_M
        z = heights(grid, x, y)
        lo, hi = size
        big = lo + (hi - lo) * rng.random(n) ** 2      # many small, few big
        yaw = rng.random(n) * 360.0
        return np.stack([np.round(x * 100), np.round(-y * 100), np.round(z * 100), np.round(big * 100),
                         np.round(yaw)], axis=1).astype(np.int64).ravel().tolist()

    for group, (layers, size, max_slope, radius) in ROCKS.items():
        dens = np.zeros(grid.h.shape)
        for layer, per_cell in layers.items():
            dens = np.where(soil == layer, per_cell, dens)
        if max_slope is not None:
            dens = np.where(inp["pendiente"] <= max_slope, dens, 0.0)
        dens = np.where(near <= radius, dens, 0.0)
        out[group] = {"forma": "roca", "tamano_m": list(size), "instancias": scatter(dens, size)}
    site = next((r for r in places if r.get("tipo") == "sitio" and r.get("sitio") == BROKEN_ROCK["sitio"]), None)
    dens = np.zeros(grid.h.shape)
    if site is not None:
        sx, sy = site["punto_trabajo"][0], site["punto_trabajo"][1]
        dens = np.where(np.hypot(grid.x - sx, grid.y - sy) <= BROKEN_ROCK["radio_m"], BROKEN_ROCK["por_celda"], 0.0)
    out["pena_rota"] = {"forma": "roca", "tamano_m": list(BROKEN_ROCK["tamano_m"]),
                        "instancias": scatter(dens, BROKEN_ROCK["tamano_m"])}
    return out


def banks(grid, places):
    """The outer edges of the plots of Alto do Castro, each shared edge once: a bank per segment."""
    seen = set()
    out = []
    for r in places:
        if r.get("tipo") != "parcela":
            continue
        ring = [tuple(p[:2]) for p in r["area"]]
        for a, b in zip(ring, ring[1:] + ring[:1]):
            key = tuple(sorted((tuple(round(v, 1) for v in a), tuple(round(v, 1) for v in b))))
            if key in seen or a == b:
                continue
            seen.add(key)
            za, zb = grid.z(*a), grid.z(*b)
            mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
            length = math.hypot(b[0] - a[0], b[1] - a[1])
            yaw = math.degrees(math.atan2(-(b[1] - a[1]), b[0] - a[0]))   # Unreal: Y = -y
            pitch = math.degrees(math.atan2(zb - za, length))
            out.append(cm(mx, my, (za + zb) / 2) + [int(round(length * 100)), int(round(yaw * 10)), int(round(pitch * 10))])
    return out


def bake():
    rules = json.load(open(SV.RULES, encoding="utf-8"))["registros"]
    places = json.load(open(SV.PLACES, encoding="utf-8"))["registros"]
    grid = T.Grid(STEP_M)
    inp = SV.inputs(grid, places, rules)
    shape = grid.h.shape
    covers = [r for r in rules if r.get("tipo") == "cobertura"]
    layers = sorted((r for r in rules if r.get("tipo") == "capa"), key=lambda r: -r["prioridad"])
    species = [r for r in rules if r.get("tipo") == "especie"]
    inp["borde_bosque"] = np.zeros(shape)
    inp["borde_campo"] = np.zeros(shape)
    inp["cobertura"] = SV.classify(covers, inp, shape)
    inp["borde_bosque"] = L.distance_to(grid, inp["cobertura"] == "bosque")
    inp["borde_campo"] = L.distance_to(grid, inp["cobertura"] == "campo")
    soil = SV.classify(layers, inp, shape)
    if len(layers) > 8:
        raise SystemExit("more than 8 ground layers: the material reads two RGBA textures")
    weights = np.zeros((shape[0], shape[1], 8), np.uint8)
    for i, layer in enumerate(layers):
        weights[..., i] = np.where(soil == layer["capa"], 255, 0)
    rng = np.random.default_rng(SEED)
    near = np.hypot(grid.x, grid.y)
    plants = plant_instances(grid, inp, species, rng, near)
    rocks = rock_instances(grid, soil, inp, near, places)

    sites = []
    for r in places:
        if r.get("tipo") == "sitio":
            sites.append({"sitio": r["sitio"], "lugar": r["lugar"], "punto": cm(*r["punto"]),
                          "punto_trabajo": cm(*r["punto_trabajo"]), "fuera_del_recorte": r["fuera_del_recorte"]})
        elif r.get("tipo") == "lugar" and r.get("punto"):
            sites.append({"sitio": "", "lugar": r["lugar"], "punto": cm(*r["punto"]), "punto_trabajo": cm(*r["punto"]),
                          "fuera_del_recorte": False})
    paths = [{"id": r["id"], "desde": r["desde"], "hasta": r["hasta"], "puntos": [cm(*p) for p in r["puntos"]]}
             for r in places if r.get("tipo") == "camino"]
    plots = []
    for r in places:
        if r.get("tipo") != "solar":
            continue
        v, w = stable_unit(r["id"] + "/x"), stable_unit(r["id"] + "/y")
        p = cm(*r["punto"])
        # The slope under the plot from four points at its radius (as the game's ground traces).
        px, py = r["punto"][0], r["punto"][1]
        radius = r["diametro_dm"] / 20.0
        east = (grid.z(px + radius, py) - grid.z(px - radius, py)) / (2 * radius)
        north = (grid.z(px, py + radius) - grid.z(px, py - radius)) / (2 * radius)
        plots.append({"solar": r["id"], "punto": p, "diametro_dm": r["diametro_dm"],
                      "giro_deg": door_yaw(r["id"], float(east), float(north)),
                      "desvio_cm": [int(round((v * 2 - 1) * PLOT_SHIFT_CM)), int(round((w * 2 - 1) * PLOT_SHIFT_CM))]})
    x0 = float(grid.x[0, 0] - STEP_M / 2)
    y_top = float(grid.y[0, 0] + STEP_M / 2)
    doc = {
        "que": "Horneado de tools/unreal/terreno_horneado.py para tools/unreal/terreno_nivel.py (no editar a mano).",
        "unidades": "cm de Unreal: X = x * 100, Y = -y * 100, Z = altura del relieve del ano 1 * 100",
        "rejilla": {"celdas": int(shape[0]), "paso_m": STEP_M, "x0_m": x0, "y_norte_m": y_top,
                    "uv": "u = (X / 100 - x0_m) / (celdas * paso_m); v = (y_norte_m + Y / 100) / (celdas * paso_m)"},
        "capas": [{"capa": l["capa"], "textura": "capas_a" if i < 4 else "capas_b", "canal": "RGBA"[i % 4],
                   "color_previa": l["color_previa"], "material_biblioteca": l["material_biblioteca"],
                   "parte": round(float((soil == l["capa"]).mean()) * 100, 1)} for i, l in enumerate(layers)],
        "plantas": {"formato": "[X, Y, Z, altura_cm, giro_deg] por instancia, seguidos",
                    "radio_matas_m": MATS_RADIUS_M, "radio_arboles_m": TREES_RADIUS_M, "mata_m2": MAT_CLUMP_M2,
                    "sin_instancias": list(SKIP_SPECIES), "especies": plants},
        "rocas": {"formato": "[X, Y, Z, tamano_cm, giro_deg] por instancia, seguidos (granito: regla G de Iria)",
                  "grupos": rocks},
        "sitios": sites,
        "caminos": paths,
        "solares": plots,
        "lindes_alto": {"formato": "[X, Y, Z, largo_cm, giro_deg x 10, pendiente_deg x 10] por tramo",
                        "alto_cm": BANK_HEIGHT_CM, "ancho_cm": BANK_WIDTH_CM, "tramos": banks(grid, places)},
    }
    return doc, weights


def write(doc, weights, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    files = {}
    files["capas_a.png"] = png_rgba(os.path.join(out_dir, "capas_a.png"), weights[..., 0:4])
    files["capas_b.png"] = png_rgba(os.path.join(out_dir, "capas_b.png"), weights[..., 4:8])
    text = json.dumps(doc, ensure_ascii=True, separators=(",", ":")).encode()
    with open(os.path.join(out_dir, "terreno.json"), "wb") as f:
        f.write(text)
    files["terreno.json"] = text
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--comprobar", action="store_true", help="check the committed bake against today's data")
    args = ap.parse_args(argv)
    doc, weights = bake()
    if args.comprobar:
        tmp = os.path.join(ROOT, "build", "terreno_horneado")
        fresh = write(doc, weights, tmp)
        stale = [name for name, data in fresh.items()
                 if not os.path.isfile(os.path.join(OUT_DIR, name)) or open(os.path.join(OUT_DIR, name), "rb").read() != data]
        if stale:
            print("TERRENO: el horneado no es el de los datos de hoy: %s (python3 tools/unreal/terreno_horneado.py)" % ", ".join(stale))
            return 1
        print("TERRENO: horneado al dia")
        return 0
    write(doc, weights, OUT_DIR)
    plants = doc["plantas"]["especies"]
    total = sum(len(p["instancias"]) // 5 for p in plants.values())
    print("capas: " + ", ".join("%s %.1f %%" % (c["capa"], c["parte"]) for c in doc["capas"]))
    print("plantas: %d instancias en %d grupos" % (total, len(plants)))
    for key, p in sorted(plants.items(), key=lambda kv: -len(kv[1]["instancias"])):
        print("  %-16s %7d" % (key, len(p["instancias"]) // 5))
    print("rocas: " + ", ".join("%s %d" % (k, len(g["instancias"]) // 5) for k, g in doc["rocas"]["grupos"].items()))
    print("sitios %d, caminos %d, solares %d, lindes %d tramos" % (
        len(doc["sitios"]), len(doc["caminos"]), len(doc["solares"]), len(doc["lindes_alto"]["tramos"])))
    for name in ("capas_a.png", "capas_b.png", "terreno.json"):
        print("escrito %s (%d KB)" % (os.path.relpath(os.path.join(OUT_DIR, name), ROOT),
                                       os.path.getsize(os.path.join(OUT_DIR, name)) // 1024))
    return 0


if __name__ == "__main__":
    sys.exit(main())
