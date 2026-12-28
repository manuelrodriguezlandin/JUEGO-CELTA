"""The heather thatch of the huts as a tiling texture (demo-arte point 3): Fab has no heather roof, so it is ours.

Writes game/Fuentes/Texturas/T_Cubierta_Brezo_D.png (colour, sRGB), _N.png (normal, DirectX: green down, as Unreal)
and _ORM.png (R occlusion, G roughness, B 0; linear), 1024 px for 1 x 1 m of roof. The strands run along V: on the
outside of the roof of tools/render/cabanas_juego.py (hut_roof), UV0 v grows up the slope in metres, so the free ends
of the twigs (the butts of the bundles laid from the eave up) point to the top of the image, down the roof.
tools/unreal/fab_montar.py imports them into /Game/Castro/Texturas for the slot "cubierta" (game/Fuentes/Fab/montaje.json).

What it shows [RECONSTRUCCION]: dry heather (Erica, Calluna) laid in bundles, dark grey-brown stems, lighter weathered
tips and a few rusty ones, no straw (the year 1 is roofed with heather: Iria, 16-12; biblia-visual.md). Always the same
texture (fixed seed). numpy and Pillow, about 20 s:

  python3 tools/render/cubierta_brezo.py              # writes the three PNG
  python3 tools/render/cubierta_brezo.py --lamina F   # and a sheet with the tile repeated 3 x 3 (to look at it)
"""
import argparse
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "..", "game", "Fuentes", "Texturas"))
SIZE = 1024             # px for 1 m
SEED = 20261227
BUNDLES = 650
# sRGB of the stems, weathered tips and rusty tips (dry heather on a roof of one year: greys and browns)
STEM = np.array([62, 50, 40])
TIP = np.array([142, 126, 104])
RUST = np.array([112, 74, 46])
GREY = np.array([132, 128, 118])


def draw(seed=SEED, size=SIZE, bundles=BUNDLES):
    """Bundles of twigs fanning out from a common butt, laid in staggered rows: each twig wiry (a few kinked parts),
    dark at the stem and pale at the tip. Drawn on 3 x 3 tiles and cropped, so every bundle wraps round the edges."""
    rng = np.random.default_rng(seed)
    big = size * 3
    colour = Image.new("RGB", (big, big), tuple(int(c * 0.45) for c in STEM))
    height = Image.new("L", (big, big), 0)
    dc, dh = ImageDraw.Draw(colour), ImageDraw.Draw(height)
    for k in range(bundles):
        bx, by = rng.random() * size, rng.random() * size
        spread = size * (0.03 + 0.05 * rng.random())          # 3 to 8 cm wide at the tips
        long = size * (0.16 + 0.14 * rng.random())            # 16 to 30 cm of bundle showing
        level0 = 30 + 200 * k / bundles                       # the later bundles lie on top
        weather = rng.random()                                # how bleached this bundle is
        for t in range(int(18 + 22 * rng.random())):
            length = long * (0.55 + 0.45 * rng.random())
            end = (rng.random() - 0.5) * 2 * spread
            width = 1 + int(rng.random() * 2.2)
            tip_kind = rng.random()
            tip = RUST if tip_kind < 0.10 else (GREY if tip_kind < 0.35 + 0.4 * weather else TIP)
            shade = 0.8 + 0.45 * rng.random()
            parts = 6
            kink = rng.normal(0.0, size * 0.004, parts + 1)
            base = by + (rng.random() - 0.5) * size * 0.08      # the butts never line up (no hard edge)
            pts = [(bx + end * (p / parts) + kink[p], base + length * (1 - p / parts)) for p in range(parts + 1)]
            level = level0 + 25 * rng.random()
            for ox in (0, size, 2 * size):
                for oy in (0, size, 2 * size):
                    for p in range(parts):
                        u = (p + 0.5) / parts
                        rgb = np.clip((STEM * (1 - u ** 1.5) + tip * u ** 1.5) * shade, 0, 255).astype(int)
                        a = (ox + pts[p][0], oy + pts[p][1])
                        b = (ox + pts[p + 1][0], oy + pts[p + 1][1])
                        dc.line([a, b], fill=tuple(rgb), width=width)
                        dh.line([a, b], fill=int(min(255, level * (0.75 + 0.25 * u))), width=width)
                    if rng.random() < 0.3:      # a side sprig near the tip (heather branches)
                        sx, sy = ox + pts[4][0], oy + pts[4][1]
                        side = (1 if rng.random() < 0.5 else -1) * size * 0.014
                        sprig = [(sx, sy), (sx + side, sy - size * 0.025)]
                        dc.line(sprig, fill=tuple(np.clip(tip * shade, 0, 255).astype(int)), width=1)
                        dh.line(sprig, fill=int(min(255, level)), width=1)
    box = (size, size, 2 * size, 2 * size)
    return colour.crop(box), height.crop(box)


def maps(colour, height):
    h = np.asarray(height.filter(ImageFilter.GaussianBlur(0.8)), dtype=np.float64) / 255.0
    dx = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * 0.5
    dy = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * 0.5
    strength = 6.0
    n = np.stack([-dx * strength, dy * strength, np.ones_like(h)], axis=-1)   # DirectX: +y of the map points down
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    normal = Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8), "RGB")
    cavity = np.asarray(height.filter(ImageFilter.GaussianBlur(6)), dtype=np.float64) / 255.0
    occlusion = np.clip(0.55 + 0.6 * (h - cavity) + 0.35 * h, 0.35, 1.0)
    rough = np.clip(0.86 + 0.1 * (1 - h), 0, 1)
    orm = np.stack([occlusion, rough, np.zeros_like(h)], axis=-1)
    orm = Image.fromarray((orm * 255).round().astype(np.uint8), "RGB")
    # the occlusion darkens the colour too: the gaps between the twigs are deep
    c = np.asarray(colour, dtype=np.float64) * (0.7 + 0.3 * occlusion[..., None])
    return Image.fromarray(np.clip(c, 0, 255).round().astype(np.uint8), "RGB"), normal, orm


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--lamina", help="also a sheet of the tile repeated 3 x 3 (path of a JPEG)")
    args = ap.parse_args()
    colour, height = draw()
    colour, normal, orm = maps(colour, height)
    os.makedirs(OUT, exist_ok=True)
    for suffix, image in (("D", colour), ("N", normal), ("ORM", orm)):
        path = os.path.join(OUT, "T_Cubierta_Brezo_%s.png" % suffix)
        image.save(path, optimize=True)
        print("escrito %s (%d KB)" % (os.path.relpath(path), os.path.getsize(path) // 1024))
    if args.lamina:
        sheet = Image.new("RGB", (SIZE * 3, SIZE * 3))
        for i in range(3):
            for j in range(3):
                sheet.paste(colour, (i * SIZE, j * SIZE))
        sheet.resize((1200, 1200), Image.LANCZOS).save(args.lamina, quality=88)
        print("lamina " + args.lamina)


if __name__ == "__main__":
    main()
