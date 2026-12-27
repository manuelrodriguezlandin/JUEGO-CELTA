#!/usr/bin/env python3
"""The map of the person of Una vida (menus.md 20.3, P347): the drawings that ULethesMapWidget puts on screen.

    python3 tools/unreal/mapa_persona.py              # about a minute; writes game/Fuentes/Mapa
    python3 tools/unreal/mapa_persona.py --comprobar  # the files are there and are of these data

Standard library only (it runs on the director's laptop). It draws the relief, the ground, the streams and the paths of
the game's own data (game/Content/Terreno, game/Fuentes/Terreno, data/lugares_terreno.json), as ink and colour on a hide:

    piel.png          the tanned hide under everything, with its ragged edge (transparent outside)
    alrededores.png   the 2 x 2 km of the relief
    castro.png        the hill of the croa
    manifiesto.json   the metres each drawing covers (x east, y north, from the centre of the croa) and the data it is of

What she does not know is not drawn (transparent, over the hide): farther than KNOWN_M from the croa, the old castro, the
sites of the valley and the paths to them. Provisional (Roi): the same for everybody; the names and the marks are the game's.
"""
import hashlib
import json
import math
import random
import struct
import sys
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "game" / "Fuentes" / "Mapa"
HEIGHTS = ROOT / "game" / "Content" / "Terreno" / "castrolandin_1009.png"
LAYERS = [ROOT / "game" / "Fuentes" / "Terreno" / name for name in ("capas_a.png", "capas_b.png")]
PLACES = ROOT / "data" / "lugares_terreno.json"
ALTO = ROOT / "game" / "Fuentes" / "AltoDoCastro" / "manifiesto.json"
SOURCES = [Path(__file__), HEIGHTS, *LAYERS, PLACES, ALTO]

X0, NORTH, CELLS, STEP = -921.0, 601.0, 504, 4.0  # the grid of the layers (terreno.json "rejilla")
KNOWN_M, FADE_M = 190.0, 110.0
SIZE = 1200
VIEWS = {"alrededores": (X0, NORTH, 2016.0, 9.5), "castro": (-190.0, 180.0, 360.0, 8.0)}  # west, north, side, crown spacing (m)
INK = (52, 36, 22)
SKIN = (214, 181, 131)


def read_png(path):
    data = path.read_bytes()
    width, height, depth, kind = struct.unpack(">IIBB", data[16:26])
    at, packed = 8, b""
    while at < len(data):
        size, tag = struct.unpack(">I4s", data[at:at + 8])
        if tag == b"IDAT":
            packed += data[at + 8:at + 8 + size]
        at += 12 + size
    raw = zlib.decompress(packed)
    step = {0: 1, 2: 3, 4: 2, 6: 4}[kind] * depth // 8
    line = width * step
    before = bytearray(line)
    rows = []
    for y in range(height):
        method = raw[y * (line + 1)]
        row = bytearray(raw[y * (line + 1) + 1:(y + 1) * (line + 1)])
        if method:
            for x in range(line):
                left = row[x - step] if x >= step else 0
                up = before[x]
                corner = before[x - step] if x >= step else 0
                if method == 1:
                    guess = left
                elif method == 2:
                    guess = up
                elif method == 3:
                    guess = (left + up) >> 1
                else:
                    p = left + up - corner
                    a, b, c = abs(p - left), abs(p - up), abs(p - corner)
                    guess = left if a <= b and a <= c else up if b <= c else corner
                row[x] = (row[x] + guess) & 255
        rows.append(row)
        before = row
    return rows


def write_png(path, width, height, pixels):
    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    # The difference with the row above packs a drawing much better.
    raw = bytearray()
    before = bytes(width * 4)
    for y in range(height):
        row = bytes(pixels[y * width * 4:(y + 1) * width * 4])
        raw.append(2)
        raw += bytes((a - b) & 255 for a, b in zip(row, before))
        before = row
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


class Noise:
    """Smooth value noise, always the same."""

    def __init__(self, seed):
        draw = random.Random(seed)
        self.table = [draw.random() for _ in range(4096)]

    def at(self, x, y):
        cx, cy = math.floor(x), math.floor(y)
        fx, fy = x - cx, y - cy
        fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
        t = self.table
        a, b = t[(cx * 57 + cy * 131) & 4095], t[((cx + 1) * 57 + cy * 131) & 4095]
        c, d = t[(cx * 57 + (cy + 1) * 131) & 4095], t[((cx + 1) * 57 + (cy + 1) * 131) & 4095]
        return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy


def mix(a, b, share):
    return tuple(p + (q - p) * share for p, q in zip(a, b))


class Drawing:
    def __init__(self, size):
        self.size = size
        self.pixels = bytearray(size * size * 4)

    def blend(self, x, y, colour, share):
        if 0 <= x < self.size and 0 <= y < self.size and share > 0:
            at = (y * self.size + x) * 4
            share = min(share, 1.0)
            for k in range(3):
                self.pixels[at + k] = int(self.pixels[at + k] * (1 - share) + colour[k] * share)

    def disc(self, cx, cy, radius, colour, share=1.0):
        for y in range(int(cy - radius - 1), int(cy + radius + 2)):
            for x in range(int(cx - radius - 1), int(cx + radius + 2)):
                self.blend(x, y, colour, min(1.0, radius + 0.5 - math.hypot(x - cx, y - cy)) * share)

    def line(self, points, radius, colour, share=1.0):
        near = {}
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            dx, dy = bx - ax, by - ay
            long2 = dx * dx + dy * dy or 1.0
            for y in range(int(min(ay, by) - radius - 1), int(max(ay, by) + radius + 2)):
                for x in range(int(min(ax, bx) - radius - 1), int(max(ax, bx) + radius + 2)):
                    t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / long2))
                    far = math.hypot(x - ax - t * dx, y - ay - t * dy)
                    if far < radius + 0.5 and far < near.get((x, y), 1e9):
                        near[(x, y)] = far
        for (x, y), far in near.items():
            self.blend(x, y, colour, min(1.0, radius + 0.5 - far) * share)


def smooth(points):
    """Chaikin, twice: the paths have a point every 20-50 m."""
    for _ in range(2):
        out = [points[0]]
        for a, b in zip(points, points[1:]):
            out += [mix(a, b, 0.25), mix(a, b, 0.75)]
        points = out + [points[-1]]
    return points


def load():
    rows = read_png(HEIGHTS)
    heights = [[((row[4 * x] << 8) | row[4 * x + 1]) / 128.0 for x in range(CELLS)] for row in rows[0:2 * CELLS:2]]
    a, b = (read_png(path) for path in LAYERS)
    # barro, roca, tierra_pisada, tierra_de_labor, hojarasca, brezal, hierba: "capas" of terreno.json.
    layers = [[[row[4 * x + k] for x in range(CELLS)] for row in image] for image, count in ((a, 4), (b, 3)) for k in range(count)]
    records = json.loads(PLACES.read_text(encoding="utf-8"))["registros"]
    paths = {r["hasta"]: [(p[0], p[1]) for p in r["puntos"]] for r in records if r["tipo"] == "camino"}
    sites = [r["punto"][:2] for r in records if r["tipo"] == "sitio"]
    return heights, layers, paths, sites


def streams(wet):
    """The mud of the layers where it is a stream: long, not a wet spot; softened, so that its edge is not of squares."""
    seen = [[False] * CELLS for _ in range(CELLS)]
    kept = [[0] * CELLS for _ in range(CELLS)]
    for y0 in range(CELLS):
        for x0 in range(CELLS):
            if seen[y0][x0] or wet[y0][x0] <= 60:
                continue
            group, at = [(y0, x0)], 0
            seen[y0][x0] = True
            while at < len(group):
                y, x = group[at]
                at += 1
                for v in range(max(y - 1, 0), min(y + 2, CELLS)):
                    for u in range(max(x - 1, 0), min(x + 2, CELLS)):
                        if not seen[v][u] and wet[v][u] > 60:
                            seen[v][u] = True
                            group.append((v, u))
            if len(group) > 60:
                for y, x in group:
                    kept[y][x] = wet[y][x]
    around = [(v, u) for v in (-1, 0, 1) for u in (-1, 0, 1)]
    return [[sum(kept[min(max(y + v, 0), CELLS - 1)][min(max(x + u, 0), CELLS - 1)] for v, u in around) / 9.0 for x in range(CELLS)] for y in range(CELLS)]


def known_field(paths, sites):
    """Metres of each cell of the grid to what she knows (chamfer distance)."""
    far = [[1e9] * CELLS for _ in range(CELLS)]

    def mark(x, y, already=0.0):
        cx, cy = int((x - X0) / STEP), int((NORTH - y) / STEP)
        if 0 <= cx < CELLS and 0 <= cy < CELLS:
            far[cy][cx] = min(far[cy][cx], already)

    for points in paths.values():
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            pieces = max(1, int(math.hypot(bx - ax, by - ay) / STEP))
            for k in range(pieces + 1):
                mark(ax + (bx - ax) * k / pieces, ay + (by - ay) * k / pieces)
    for x, y in sites:
        mark(x, y)
    straight, corner = STEP, STEP * math.sqrt(2)
    for order, side in ((range(CELLS), -1), (range(CELLS - 1, -1, -1), 1)):
        for y in order:
            row = far[y]
            other = far[y + side] if 0 <= y + side < CELLS else None
            for x in (range(CELLS) if side < 0 else range(CELLS - 1, -1, -1)):
                best = row[x]
                if 0 <= x + side < CELLS:
                    best = min(best, row[x + side] + straight)
                if other is not None:
                    best = min(best, other[x] + straight)
                    if x > 0:
                        best = min(best, other[x - 1] + corner)
                    if x + 1 < CELLS:
                        best = min(best, other[x + 1] + corner)
                row[x] = best
    return far


def draw_view(name):
    west, north, side, spacing = VIEWS[name]
    heights, layers, paths, sites = load()
    far = known_field(paths, sites)
    stream = streams(layers[0])
    metres = side / SIZE
    page = Drawing(SIZE)
    noise = Noise(7)
    draw = random.Random(name)
    close = name == "castro"

    def cell(px, py):
        gx = min(max((west + (px + 0.5) * metres - X0) / STEP - 0.5, 0.0), CELLS - 1.001)
        gy = min(max((NORTH - north + (py + 0.5) * metres) / STEP - 0.5, 0.0), CELLS - 1.001)
        return int(gx), int(gy), gx - int(gx), gy - int(gy)

    def sample(field, x, y, fx, fy):
        top, low = field[y], field[y + 1]
        return (top[x] + (top[x + 1] - top[x]) * fx) * (1 - fy) + (low[x] + (low[x + 1] - low[x]) * fx) * fy

    shade = [[0.0] * CELLS for _ in range(CELLS)]
    for y in range(CELLS):
        for x in range(CELLS):
            slope_x = heights[y][min(x + 1, CELLS - 1)] - heights[y][max(x - 1, 0)]
            slope_y = heights[min(y + 1, CELLS - 1)][x] - heights[max(y - 1, 0)][x]
            shade[y][x] = max(-1.0, min(1.0, (slope_x + slope_y) * 0.22))  # light from the north-west

    grounds = ((1, (188, 176, 152)), (2, (226, 201, 152)), (3, (219, 186, 104)), (4, (139, 146, 88)), (5, (172, 150, 116)), (6, (189, 188, 116)))
    for py in range(SIZE):
        for px in range(SIZE):
            x, y, fx, fy = cell(px, py)
            colour, total = [0.0, 0.0, 0.0], 0.0
            for layer, tint in grounds:
                share = sample(layers[layer], x, y, fx, fy)
                if share > 6:
                    share *= share  # the ground that wins, with a narrow edge
                    total += share
                    for k in range(3):
                        colour[k] += tint[k] * share
            colour = [c / total for c in colour] if total else list(SKIN)
            light = 1.0 - 0.32 * sample(shade, x, y, fx, fy) + 0.10 * (noise.at(px / 5.0, py / 5.0) - 0.5)
            water = sample(stream, x, y, fx, fy) - (90 if close else 20)
            colour = [c * light for c in colour]
            if water > 60:
                colour = list(mix(colour, (74, 98, 118), min(1.0, (water - 60) / 25.0)))
            wide = 26.0 * (noise.at(px / 60.0, py / 60.0) * 2 - 1)
            alpha = 1.0 - (sample(far, x, y, fx, fy) * (0.55 if close else 1.0) + wide - KNOWN_M) / FADE_M
            edge = min(px, py, SIZE - 1 - px, SIZE - 1 - py) / 46.0 + 0.4 * (noise.at(px / 30.0, py / 30.0) - 0.5)
            alpha = max(0.0, min(1.0, alpha, edge))
            at = (py * SIZE + px) * 4
            page.pixels[at:at + 4] = bytes((max(0, min(255, int(colour[0]))), max(0, min(255, int(colour[1]))), max(0, min(255, int(colour[2]))),
                                            int(255 * alpha * alpha * (3 - 2 * alpha))))

    def to_page(x, y):
        return (x - west) / metres, (north - y) / metres

    def ground_at(x, y):
        cx, cy = int((x - X0) / STEP), int((NORTH - y) / STEP)
        return [layer[cy][cx] for layer in layers] if 0 <= cx < CELLS and 0 <= cy < CELLS else None

    # The furrows of the tilled land and the tufts of the heath.
    marks = int((side / (7.0 if not close else 3.0)) ** 2)
    for _ in range(marks):
        x, y = west + draw.random() * side, north - draw.random() * side
        ground = ground_at(x, y)
        if ground is None:
            continue
        px, py = to_page(x, y)
        reach = 3.5 if not close else 6.0
        if ground[3] > 140:
            page.line([(px - reach, py + reach * 0.4), (px + reach, py - reach * 0.4)], 0.35, INK, 0.45)
        elif ground[5] > 150 and draw.random() < 0.4:
            page.disc(px, py, 1.0 if not close else 2.0, (112, 78, 92), 0.55)

    # The paths, light with an inked edge.
    broad = 2.2 if not close else 6.0
    lines = [[to_page(*p) for p in smooth(points)] for points in paths.values()]
    for points in lines:
        page.line(points, broad + 1.1, INK, 0.75)
    trodden = set()  # squares of 4 px beside a path: no tree there
    clear = int((broad + 0.55 * spacing / metres) / 4) + 1
    for points in lines:
        page.line(points, broad, (236, 217, 176))
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            pieces = max(1, int(math.hypot(bx - ax, by - ay) / 4))
            for k in range(pieces + 1):
                cx, cy = int((ax + (bx - ax) * k / pieces) / 4), int((ay + (by - ay) * k / pieces) / 4)
                trodden.update((cx + u, cy + v) for u in range(-clear, clear + 1) for v in range(-clear, clear + 1) if u * u + v * v <= clear * clear)

    # The trees, from the north to the south so that each covers the one behind.
    trees = []
    rows = int(side / spacing)
    for row in range(rows):
        for column in range(rows):
            x = west + (column + 0.5 + 0.8 * (draw.random() - 0.5)) * spacing
            y = north - (row + 0.5 + 0.8 * (draw.random() - 0.5)) * spacing
            ground = ground_at(x, y)
            if ground is None or ground[4] < 128 or ground[0] > 60 or max(ground[2], ground[3]) > 60:
                continue
            px, py = to_page(x, y)
            if (int(px / 4), int(py / 4)) in trodden:
                continue
            trees.append((py, px, spacing * (0.52 + 0.2 * draw.random()) / metres))
    for py, px, radius in sorted(trees):
        green = mix((92, 110, 56), (124, 136, 72), draw.random())
        page.disc(px, py, radius + 0.8, INK, 0.8)
        page.disc(px, py, radius - 0.2, green)
        page.disc(px - radius * 0.3, py - radius * 0.35, radius * 0.45, mix(green, (190, 194, 118), 0.6), 0.7)

    # The old castro: its nine huts.
    for piece in json.loads(ALTO.read_text(encoding="utf-8"))["colocacion"]:
        if "casa" not in piece:
            continue
        px, py = to_page(piece["x_cm"] / 100.0, -piece["y_cm"] / 100.0)
        if -20 < px < SIZE + 20 and -20 < py < SIZE + 20:
            page.disc(px, py, 6.2, INK)
            page.disc(px, py, 5.0, (206, 170, 104))
            page.disc(px, py, 1.2, INK)
    write_png(OUT / f"{name}.png", SIZE, SIZE, page.pixels)
    return name


def draw_hide():
    width, height = 1480, 860
    noise = Noise(3)
    pixels = bytearray(width * height * 4)
    for y in range(height):
        for x in range(width):
            wave = 13.0 * noise.at(x / 70.0, y / 70.0) + 5.0 * noise.at(x / 17.0 + 40, y / 17.0)
            corner = math.hypot(max(0, 90 - min(x, width - 1 - x)), max(0, 90 - min(y, height - 1 - y)))
            inside = min(x, y, width - 1 - x, height - 1 - y) - wave - max(0.0, corner - 88.0) * 1.2
            if inside <= 0:
                continue
            stain = noise.at(x / 140.0, y / 140.0) * 0.6 + noise.at(x / 38.0, y / 38.0) * 0.3 + noise.at(x / 3.0, y / 3.0) * 0.1
            colour = mix((190, 151, 99), (229, 201, 154), stain)
            colour = mix((110, 74, 42), colour, min(1.0, 0.25 + inside / 34.0))
            at = (y * width + x) * 4
            pixels[at:at + 4] = bytes((int(colour[0]), int(colour[1]), int(colour[2]), min(255, int(inside * 160))))
    write_png(OUT / "piel.png", width, height, pixels)
    return "piel"


def stamp():
    whole = hashlib.sha256()
    for path in SOURCES:
        data = path.read_bytes()
        whole.update(data if path.suffix == ".png" else data.replace(b"\r\n", b"\n"))
    return whole.hexdigest()[:16]


def job(name):
    return draw_hide() if name == "piel" else draw_view(name)


def main():
    manifest = OUT / "manifiesto.json"
    if "--comprobar" in sys.argv:
        good = manifest.exists() and json.loads(manifest.read_text(encoding="utf-8"))["huella"] == stamp()
        good = good and all((OUT / f"{name}.png").exists() for name in ("piel", *VIEWS))
        print("MAPA: OK" if good else "MAPA: ERROR no es el de estos datos: python3 tools/unreal/mapa_persona.py")
        return 0 if good else 1
    OUT.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor(3) as pool:
        print("MAPA:", ", ".join(pool.map(job, ("alrededores", "castro", "piel"))))
    manifest.write_text(json.dumps({
        "que": "El mapa de la persona de Una vida (menus.md §20.3), dibujado por tools/unreal/mapa_persona.py; no editar a mano.",
        "vistas": {name: {"archivo": f"{name}.png", "oeste_m": v[0], "norte_m": v[1], "lado_m": v[2]} for name, v in VIEWS.items()},
        "piel": "piel.png",
        "huella": stamp()}, ensure_ascii=False, indent=1) + "\n", encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
