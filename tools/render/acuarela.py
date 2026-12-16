"""Watercolour plates for the painted-notebook screens of the menus (ADR 0051, menus.md §22):
«Tú», the codex and the chronicle. Our own renders become a wash on paper: flattened colour,
pigment pooling at the edges of each wash, paper grain, a thin ink underdrawing and ragged,
bleeding edges. Output is RGBA on transparent paper, laid on the page with multiply, so the same
plate works on any paper tone.

  python3 tools/render/acuarela.py        # docs/maquetas/menus/{v4,.} -> docs/maquetas/menus/v5/

Only the standard library, numpy and Pillow. Deterministic (fixed seeds).
"""
import os

import numpy as np
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "docs", "maquetas", "menus")
DEST = os.path.join(SRC, "v5")
INK = np.array([0.20, 0.13, 0.08])


def noise(h, w, cell, seed):
    """Smooth value noise in [-1, 1] with features about `cell` pixels wide."""
    rng = np.random.default_rng(seed)
    gh, gw = max(2, h // cell + 2), max(2, w // cell + 2)
    small = Image.fromarray(((rng.uniform(0, 1, (gh, gw))) * 255).astype(np.uint8), "L")
    big = small.resize((gw * cell, gh * cell), Image.BICUBIC).crop((0, 0, w, h))
    return np.asarray(big).astype(float) / 127.5 - 1.0


def _box(a, k, axis):
    pad = [(0, 0)] * a.ndim
    pad[axis] = (k + 1, k)
    c = np.cumsum(np.pad(a, pad, mode="edge"), axis=axis)
    n = a.shape[axis]
    hi = np.take(c, np.arange(2 * k + 1, 2 * k + 1 + n), axis=axis)
    lo = np.take(c, np.arange(0, n), axis=axis)
    return (hi - lo) / (2 * k + 1)


def blur(a, r):
    """Gaussian-like blur of radius r (three box passes per axis)."""
    k = max(1, int(round(r * 0.85)))
    for axis in (0, 1):
        for _ in range(3):
            a = _box(a, k, axis)
    return a


def wash(rgb, alpha, seed, light=0.78, ink=0.55):
    """rgb, alpha in [0, 1]. Returns (colour, coverage) of the watercolour version."""
    h, w = alpha.shape
    # flat washes: median to merge small detail, then a soft low-pass blended back
    im = Image.fromarray((rgb * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.MedianFilter(5))
    flat = np.asarray(im).astype(float) / 255
    soft = np.asarray(im.resize((w // 3, h // 3), Image.BILINEAR).resize((w, h), Image.BICUBIC)).astype(float) / 255
    flat = 0.6 * flat + 0.4 * soft
    lum = flat.mean(axis=2)
    # pigment density, a little lighter and less saturated than the render
    d = 1 - flat
    d = 0.8 * d + 0.2 * d.mean(axis=2, keepdims=True)
    d = 0.6 * d + 0.4 * np.round(d * 5) / 5                     # layered glazes, not a smooth gradient
    d *= light
    d *= 1 + 0.16 * noise(h, w, 70, seed)[..., None]            # uneven wash
    d *= 1 + 0.09 * noise(h, w, 3, seed + 1)[..., None]          # paper grain (granulation)
    # pigment pools where a wash dries: at the outer edge and at strong changes of tone
    edge = np.clip(alpha - blur(alpha, 4), 0, 1)
    tone_edge = np.abs(lum - blur(lum, 3))
    d *= 1 + 1.4 * edge[..., None] + 2.5 * tone_edge[..., None]
    # thin ink underdrawing from the tone edges and the outline
    gy, gx = np.gradient(blur(lum, 0.8))
    mag = np.hypot(gx, gy)
    line = np.clip((mag - 0.035) / 0.08, 0, 1) * ink
    line = np.maximum(line, np.clip((np.abs(alpha - blur(alpha, 1.2)) - 0.08) / 0.2, 0, 1) * ink * 0.8)
    line *= 0.6 + 0.4 * (noise(h, w, 9, seed + 2) > -0.3)       # the pen skips here and there
    colour = np.clip(1 - d, 0, 1)
    colour = colour * (1 - line[..., None]) + INK * line[..., None]
    # ragged, bleeding edge of the wash
    a_soft = blur(alpha, 2.0)
    rag = noise(h, w, 16, seed + 3) * 0.28 + noise(h, w, 5, seed + 4) * 0.12
    cover = np.clip((a_soft - 0.5 + rag) * 3.5 + 0.5, 0, 1)
    halo = np.clip(blur(alpha, 9) * 1.3, 0, 1) * np.clip(noise(h, w, 28, seed + 5) + 0.2, 0, 1) * 0.35
    halo_col = np.clip(1 - blur(d, 8) * 0.6, 0, 1)
    out_c = colour * cover[..., None] + halo_col * (halo * (1 - cover))[..., None]
    out_a = np.clip(cover + halo * (1 - cover), 0, 1)
    out_c = np.where(out_a[..., None] > 1e-4, out_c / np.maximum(out_a[..., None], 1e-4) * np.where(cover[..., None] > 0, 1, 1), 1)
    out_c = np.clip(out_c, 0, 1)
    return out_c, out_a


def save_rgba(colour, alpha, path):
    rgba = np.dstack([colour, alpha])
    Image.fromarray((rgba * 255).round().astype(np.uint8), "RGBA").save(path, optimize=True)
    print(path)


def figure(src, dest, seed):
    """«Tú»: the cut-out figure, with an earth underwash behind her and a stroke of ground."""
    im = Image.open(src).convert("RGBA")
    pad = 60
    W, H = im.size[0] + 2 * pad, im.size[1] + pad
    canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    canvas.paste(im, (pad, pad // 2), im)
    arr = np.asarray(canvas).astype(float) / 255
    rgb, a = arr[..., :3], arr[..., 3]
    rgb = np.where(a[..., None] > 0.02, rgb, 1.0)
    # the shadow under the feet (left by the render's shadow catcher) becomes the painted ground instead
    rows = np.nonzero(a.max(axis=1) > 0.5)[0]
    if len(rows):
        low = np.arange(a.shape[0])[:, None] > rows[-1] - 0.03 * im.size[1]
        a = np.where(low & (rgb.mean(axis=2) < 0.3), a * 0.25, a)
    colour, cover = wash(rgb, a, seed, light=0.72)
    h, w = a.shape
    yy, xx = np.mgrid[0:h, 0:w]
    # underwash: a pale green-ochre blot behind the figure and a darker earth stroke at the feet
    cx, cy = w * 0.52, h * 0.44
    border = np.clip(np.minimum.reduce([xx, w - 1 - xx, yy, h - 1 - yy]) / 50.0, 0, 1)   # never reach the canvas edge
    blot = np.clip(0.95 - np.hypot((xx - cx) / (w * 0.40), (yy - cy) / (h * 0.40)) + 0.25 * noise(h, w, 45, seed + 7), 0, 1)
    blot = np.clip(blot * 1.8, 0, 1) * 0.22 * border
    rows = np.nonzero(a.max(axis=1) > 0.5)[0]
    feet_y = rows[-1] - 6 if len(rows) else h * 0.95
    ground = np.clip(1 - np.hypot((xx - w * 0.5) / (w * 0.36), (yy - feet_y) / (h * 0.022)) + 0.3 * noise(h, w, 12, seed + 8), 0, 1)
    ground = np.clip(ground * 2.5, 0, 1) * 0.45 * border
    under_c = np.ones((h, w, 3))
    under_c[:] = [0.80, 0.78, 0.62]
    under_c = np.where((ground > blot)[..., None], np.array([0.62, 0.52, 0.38]), under_c)
    under_a = np.maximum(blot, ground)
    under_a *= 1 + 0.15 * noise(h, w, 3, seed + 9)
    under_a = np.clip(under_a, 0, 1)
    # paint the figure over the underwash (multiply, as wet-on-dry glazes do)
    out_a = cover + under_a * (1 - cover)
    mult = colour * (1 - under_a[..., None] * (1 - under_c))
    out_c = (mult * cover[..., None] + under_c * (under_a * (1 - cover))[..., None]) / np.maximum(out_a[..., None], 1e-4)
    save_rgba(np.clip(out_c, 0, 1), np.clip(out_a, 0, 1), dest)


def plate(src, dest, seed, width=1200, margin=0.06):
    """A landscape render as a plate: the wash fades out to ragged edges before the border."""
    im = Image.open(src).convert("RGB")
    im = im.resize((width, int(width * im.size[1] / im.size[0])), Image.LANCZOS)
    rgb = np.asarray(im).astype(float) / 255
    h, w = rgb.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    m = margin * w
    inside = np.minimum.reduce([xx - m, w - 1 - m - xx, yy - m, h - 1 - m - yy]) / m
    inside = inside + 0.55 * noise(h, w, 70, seed + 10) + 0.15 * noise(h, w, 14, seed + 11)
    a = blur(np.clip(inside * 1.4 + 0.3, 0, 1), 3)
    colour, cover = wash(rgb, a, seed, light=0.80, ink=0.30)
    save_rgba(colour, cover, dest)


def main():
    os.makedirs(DEST, exist_ok=True)
    figure(os.path.join(SRC, "v4", "tu-recorte.png"), os.path.join(DEST, "tu-acuarela.png"), 11)
    figure(os.path.join(SRC, "v4", "tu-recorte-espalda.png"), os.path.join(DEST, "tu-acuarela-espalda.png"), 12)
    plate(os.path.join(SRC, "castro-ano1.jpg"), os.path.join(DEST, "castro-acuarela.png"), 13)


if __name__ == "__main__":
    main()
