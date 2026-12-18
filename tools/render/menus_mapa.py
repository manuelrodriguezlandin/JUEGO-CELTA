"""Ink cloud banks for the menus drawn in the style of the illustrated map (decision 0072).

The director likes the frame of the map (paper, ink, the clouds of what nobody knows) and wants the
menus to look like it. The menus keep their renders, but as plates that come out of the same cloud bank
as the map: `mapa_ilustrado.ink_clouds` (flat strata, scalloped edges, hatching, spiral curls and the
bank's shadow), drawn here on black and on white and turned into a transparent overlay by difference
matting (alpha = 1 - (white - black)), so the shadow falls on whatever is underneath in the page.

  python3 tools/render/menus_mapa.py        # writes docs/maquetas/menus/v11/nubes-*.png (about 20 s)

Every overlay is the whole 1600 x 900 stage at 2x (3200 x 1800), cropped to the bank's box; the CSS
places it with the offsets printed at the end (`left`, `top`, `width`, `height` in CSS px).
Standard numpy and Pillow, like the rest of tools/render; deterministic.
"""
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import acuarela  # noqa: E402
import mapa_ilustrado as mi  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "docs", "maquetas", "menus", "v11")
W, H = mi.W, mi.H          # 3200 x 1800: the 1600 x 900 stage at 2x
K = W / 1600               # CSS px -> image px

yy, xx = np.mgrid[0:H, 0:W].astype(float) / K      # CSS px of every image pixel


def roundrect_sdf(x0, y0, x1, y1, r):
    """Signed distance (CSS px, negative inside) to a rounded rectangle."""
    cx, cy, hx, hy = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2 - r, (y1 - y0) / 2 - r
    qx, qy = np.abs(xx - cx) - hx, np.abs(yy - cy) - hy
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r


def disc(cx, cy, r):
    return np.hypot(xx - cx, yy - cy) < r


def ragged(sdf, amp, seed):
    """The same shape with a hand-drawn edge: low and middle frequency noise on the distance."""
    n = amp * (0.65 * acuarela.noise(H, W, 300, seed) + 0.35 * acuarela.noise(H, W, 110, seed + 1))
    return sdf + n


def matte(cloud, strata=None):
    """The bank over black and over white -> RGBA (colour, alpha), shadow included."""
    outs = []
    for v in (0, 255):
        base = Image.new("RGBA", (W, H), (v, v, v, 255))
        outs.append(np.asarray(mi.ink_clouds(base, cloud.astype(float), strata=strata)).astype(float)[..., :3] / 255)
    a_, b_ = outs
    alpha = np.clip(1 - (b_ - a_).mean(axis=2), 0, 1)
    col = np.where(alpha[..., None] > 1e-3, a_ / np.maximum(alpha[..., None], 1e-3), 0)
    rgba = np.dstack([np.clip(col, 0, 1), alpha])
    return (rgba * 255 + 0.5).astype(np.uint8)


def save(name, rgba, pad=6):
    a = rgba[..., 3]
    ys, xs = np.nonzero(a > 2)
    y0, y1 = max(0, ys.min() - pad), min(H, ys.max() + pad)
    x0, x1 = max(0, xs.min() - pad), min(W, xs.max() + pad)
    # x0, y0 even so the CSS offsets are whole pixels
    x0, y0 = x0 - x0 % 2, y0 - y0 % 2
    im = Image.fromarray(rgba[y0:y1, x0:x1], "RGBA")
    # few colours (paper grey, ink, hatching, shadow): a palette keeps the data URI small
    im = im.quantize(colors=128, method=Image.FASTOCTREE, dither=Image.NONE)
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, f"nubes-{name}.png")
    im.save(path, optimize=True)
    print(f"{path}: left {x0 / K:.0f}px top {y0 / K:.0f}px width {(x1 - x0) / K:.0f}px height {(y1 - y0) / K:.0f}px,"
          f" {os.path.getsize(path) / 1e6:.2f} MB")


# Strata of the menus: the map's, a little smaller (the banks are narrower than on the map)
STRATA = ((-18.0, 60, (22, 40), 0.0), (60.0, 76, (18, 32), 0.02), (150.0, 92, (16, 28), 0.035))


def inicio():
    """Start menu: the paper column on the left (x < 470), the render of the old castro behind a window
    that the bank leaves open; the bank fills the strip next to the column and bites the corners."""
    window = ragged(roundrect_sdf(588, -80, 1720, 980, 140), 30, 71) < 0
    cloud = (xx >= 470) & ~window
    cloud |= disc(1640, 40, 190) | disc(1450, -40, 120)          # over the sky, top right
    cloud |= disc(540, 930, 230) | disc(860, 960, 120)           # over the woods, bottom left
    cloud |= disc(1640, 900, 120)                                # bottom right, under the version
    cloud &= xx >= 470
    save("inicio", matte(cloud, STRATA[:2]))


def lamina(name, x0, y0, x1, y1, seed, bites=(), inset=20, amp=24):
    """A plate (a render inside a sheet of paper) whose edges are a cloud bank: clouds inside the plate's
    box, round a ragged window that shows the picture. The window comes close to the box in places, so
    the picture reaches its inked edge there, as the land reaches the frame on the map."""
    box = roundrect_sdf(x0, y0, x1, y1, 4) < 0
    window = ragged(roundrect_sdf(x0 + inset, y0 + inset, x1 - inset, y1 - inset, 40), amp, seed) < 0
    cloud = box & ~window
    for cx, cy, r in bites:
        cloud |= disc(cx, cy, r) & box
    save(name, matte(cloud, STRATA[:1]))


def main():
    inicio()
    # pause: the chapter plate (right column of the sheet)
    lamina("pausa", 650, 172, 1480, 500, 81, bites=((1480, 172, 80), (650, 500, 70)))
    # new game · settings: the place on the left of the sheet
    lamina("ajustes", 40, 40, 596, 590, 91, bites=((596, 40, 96), (40, 590, 84)))


if __name__ == "__main__":
    main()
