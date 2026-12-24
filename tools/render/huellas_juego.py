#!/usr/bin/env python3
"""Footprints in mud that the rain wipes, for Unreal decals (U3c, the theft).

Own procedural work (numpy + PIL, no Blender, no third-party textures):
hoof prints of cow, sheep, goat and pig, a bare human foot and the low
leather shoe of the Iron Age (Durrnberg analogy, biblia
indumentaria-y-aspecto.md 2.6), each in three wipe steps (fresh, half
wiped, almost lost), a trail strip of cattle with two people behind, and
the sample sheet (not Unreal: a top-down shading of the same maps).

Usage:
  python3 tools/render/huellas_juego.py                 # maps + manifest
  python3 tools/render/huellas_juego.py --lamina docs/capturas/render/huellas-barro.jpg
  python3 tools/render/huellas_juego.py --comprobar     # check the files on disk

Every map is a pure function of the fixed seeds below.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "game", "Fuentes", "Huellas")

# Wipe steps: 0 fresh, 1 half wiped, 2 almost lost.
STEPS = [("Fresca", "fresca"), ("Media", "medio borrada"), ("Perdida", "casi perdida")]

# One print (one foot: both claws of a hoof). Sizes in mm, the toe looks to
# the top of the image (-V), the decal box is square (box_mm) unless noted.
KINDS = {
    "Vaca": dict(label="Vaca", len=95, wid=90, box=160, res=256, depth=22.0, seed=11,
                 alzada="108 cm a la cruz (101-116), biblia ganado-rebanos-y-manejo.md",
                 certeza="reconstruccion: forma de pezuña de vacuno; tamaño escalado a la alzada del castro (que la vaca Dexter de 97-107 cm deje unos 9-10 cm es [SIN VERIFICAR])"),
    "Oveja": dict(label="Oveja", len=52, wid=40, box=100, res=256, depth=12.0, seed=12,
                  alzada="50 cm a la cruz (45-60), biblia",
                  certeza="reconstruccion: pezuña de oveja primitiva (tipo Soay); tamaño escalado a la alzada"),
    "Cabra": dict(label="Cabra", len=54, wid=40, box=100, res=256, depth=12.0, seed=13,
                  alzada="sin alzada prerromana en la biblia (64 cm es un solo animal de un castro romanizado): como la oveja, 5-5,5 cm",
                  certeza="reconstruccion: pezuña de cabra, puntas romas y abiertas; tamaño como el de la oveja (Iria)"),
    "Cerdo": dict(label="Cerdo", len=50, wid=42, box=100, res=256, depth=14.0, seed=14,
                  alzada="sin dato en la biblia; el modelo del juego mide 58 cm y unos 40 kg, «como un jabalí» (tools/render/README.md, reconstrucción)",
                  certeza="reconstruccion: pezuña de cerdo primitivo, puntas romas y algo abiertas, con las accesorias marcadas por fuera en barro blando, como el jabalí"),
    "Pie": dict(label="Pie descalzo", len=245, wid=96, box=320, res=512, depth=14.0, seed=15,
                alzada="varón de 163 cm (biblia indumentaria-y-aspecto.md); pie ~15 % de la estatura",
                certeza="reconstruccion: pie adulto descalzo; la estatura es reconstrucción de la biblia"),
    "Zapato": dict(label="Zapato de cuero", len=260, wid=100, box=320, res=512, depth=11.0, seed=16,
                   alzada="el mismo pie con zapato bajo de cuero de una pieza (1,5 cm más largo; la correa va por el empeine)",
                   certeza="RECONSTRUCCION (Durrnberg; indumentaria-y-aspecto.md 2.6): una pieza, sin costura ni correa en la planta, sin tacón ni clavos; la huella copia el pie (más ancha delante, punta hacia el dedo gordo); ningún zapato castreño conservado"),
}

# Trail strip: 6.4 m x 0.8 m, 2 mm per pixel while building.
STRIP_M = (6.4, 0.8)
STRIP_MM_PX = 2.0
STRIP_RES = (2048, 256)

MUD = np.array([0.120, 0.086, 0.056])       # wet Galician mud on granite (linear albedo)
MUD_DARK = np.array([0.062, 0.044, 0.030])  # squeezed, wet floor of the print
WATER = np.array([0.050, 0.046, 0.040])


# ---------------------------------------------------------------- helpers

def blur(img: np.ndarray, sigma: float) -> np.ndarray:
    """Separable Gaussian blur with reflected borders (sigma in pixels)."""
    if sigma <= 0.05:
        return img.copy()
    r = max(1, int(math.ceil(3.0 * sigma)))
    x = np.arange(-r, r + 1, dtype=np.float64)
    k = np.exp(-0.5 * (x / sigma) ** 2)
    k /= k.sum()
    out = img.astype(np.float64)
    for axis in (0, 1):
        pad = [(0, 0), (0, 0)]
        pad[axis] = (r, r)
        p = np.pad(out, pad, mode="reflect")
        acc = np.zeros_like(out)
        n = out.shape[axis]
        for i, w in enumerate(k):
            acc += w * (p[i:i + n, :] if axis == 0 else p[:, i:i + n])
        out = acc
    return out


def fbm(shape, rng: np.random.Generator, cells: float, octaves: int = 4) -> np.ndarray:
    """Value-noise fBm in [-1, 1]; `cells` = size of the first octave in pixels."""
    h, w = shape
    out = np.zeros(shape)
    amp, total = 1.0, 0.0
    c = cells
    for _ in range(octaves):
        gh, gw = max(2, int(h / c) + 2), max(2, int(w / c) + 2)
        g = rng.random((gh, gw)).astype(np.float32)
        im = Image.fromarray(g, mode="F").resize((int(gw * c), int(gh * c)), Image.BICUBIC)
        a = np.asarray(im, dtype=np.float64)[:h, :w]
        out += amp * (a - 0.5) * 2.0
        total += amp
        amp *= 0.5
        c = max(1.0, c / 2.0)
    return out / total


def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def raster(polys, shape, mm_px, centre_mm, ss=4) -> np.ndarray:
    """Polygons in mm (x right, y down, origin at the decal centre) -> soft mask."""
    h, w = shape
    im = Image.new("L", (w * ss, h * ss), 0)
    d = ImageDraw.Draw(im)
    cx, cy = centre_mm
    for poly, val in polys:
        pts = [((x + cx) / mm_px * ss, (y + cy) / mm_px * ss) for x, y in poly]
        d.polygon(pts, fill=int(val))
    im = im.resize((w, h), Image.BOX)
    return np.asarray(im, dtype=np.float64) / 255.0


def ellipse(cx, cy, rx, ry, n=48, rot=0.0):
    c, s = math.cos(rot), math.sin(rot)
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        x, y = rx * math.cos(a), ry * math.sin(a)
        pts.append((cx + c * x - s * y, cy + s * x + c * y))
    return pts


# ---------------------------------------------------------------- shapes

def claw(length, width, tip, side, gap):
    """One claw of a cloven hoof, the toe up (-y). side = -1 left, +1 right.

    tip: 0 = rounded (cow), 1 = pointed (sheep, pig), 2 = blunt and splayed (goat).
    """
    pts = []
    n = 40
    for i in range(n + 1):
        t = i / n                       # 0 heel .. 1 toe along the outer wall
        y = length * (0.5 - t)
        if tip == 0:
            half = width * (0.62 + 0.38 * math.sin(math.pi * min(1.0, t * 1.15)) ** 0.7)
            half *= 1.0 if t < 0.8 else math.sqrt(max(0.0, 1 - ((t - 0.8) / 0.2) ** 2)) * 0.75 + 0.25
        elif tip == 1:
            half = width * (0.75 * math.sin(math.pi * (0.15 + 0.85 * t)) ** 0.8 + 0.25 * (1 - t))
        else:
            half = width * (0.80 + 0.2 * math.sin(math.pi * t)) * (1.0 if t < 0.88 else 0.75)
        x = side * (gap / 2 + half)
        pts.append((x, y))
    # inner edge: almost straight, a little concave towards the cleft
    for i in range(n, -1, -1):
        t = i / n
        y = length * (0.5 - t)
        bulge = (0.10 if tip != 2 else 0.04) * width * math.sin(math.pi * t)
        splay = (0.18 * width * t ** 3) if tip == 2 else 0.0
        x = side * (gap / 2 + bulge + splay)
        pts.append((x, y))
    return pts


def hoof_polys(k):
    L, W = k["len"], k["wid"]
    name = k["label"]
    tip = {"Vaca": 0, "Oveja": 1, "Cabra": 2, "Cerdo": 0}[name]   # pig: blunt (Iria, change 4)
    gap = {"Vaca": 0.10, "Oveja": 0.09, "Cabra": 0.12, "Cerdo": 0.14}[name] * W
    cw = (W - gap) / 2 * (0.78 if tip != 2 else 0.74)
    polys = [(claw(L, cw, tip, s, gap), 255) for s in (-1, 1)]
    press = []
    if name == "Cerdo":
        # dewclaws behind and outside, in soft mud (wild-boar-like)
        for s in (-1, 1):
            press.append(ellipse(s * W * 0.50, L * 0.62, W * 0.10, L * 0.11, rot=s * 0.30))
    if name == "Vaca":
        # dewclaws only as faint dimples (deep mud)
        for s in (-1, 1):
            press.append(ellipse(s * W * 0.30, L * 0.78, W * 0.07, L * 0.06))
    return polys, press


def foot_polys(k, shoe: bool):
    L, W = k["len"], k["wid"]
    polys = []
    if not shoe:
        # sole: heel, outer band and ball; the arch does not touch the ground
        sole = []
        n = 60
        for i in range(n + 1):  # outer (lateral, +x for a right foot) edge, heel -> ball
            t = i / n
            y = L * (0.5 - 0.70 * t)
            half = W * (0.30 + 0.12 * math.sin(math.pi * t * 0.9))
            sole.append((0.04 * W + half * 0.95, y))
        for i in range(n + 1):  # inner edge back, with the arch cut out
            t = 1 - i / n
            y = L * (0.5 - 0.70 * t)
            arch = 0.30 * W * math.exp(-((t - 0.48) / 0.17) ** 2)
            half = W * (0.30 + 0.16 * math.sin(math.pi * t * 0.9))
            sole.append((0.04 * W - half + arch, y))
        polys.append((sole, 255))
        polys.append((ellipse(0.0, L * 0.36, W * 0.30, L * 0.15), 255))       # heel
        polys.append((ellipse(-0.04 * W, -L * 0.17, W * 0.50, L * 0.115), 255))  # ball (wide: often barefoot)
        toes = [(-0.31, -0.40, 0.15, 0.085), (-0.07, -0.385, 0.075, 0.05), (0.10, -0.365, 0.065, 0.045),
                (0.25, -0.335, 0.06, 0.04), (0.38, -0.295, 0.055, 0.037)]
        for tx, ty, rx, ry in toes:
            polys.append((ellipse(tx * W, ty * L, rx * W, ry * L), 255))
    else:
        # low one-piece leather shoe (Iria, README of the prints, change 3): the soft
        # leather copies the foot: wide forefoot (~W), narrow heel (~0.68 W), round
        # toe leaning to the big toe (-x on a right foot), no seam nor strap mark.
        def width(t):
            base = 0.68 + 0.32 * smoothstep(0.30, 0.72, t)
            heel = math.sqrt(max(0.0, min(1.0, t / 0.13)) * (2 - max(0.0, min(1.0, t / 0.13))))
            toe = math.sqrt(max(0.0, min(1.0, (1 - t) / 0.22)) * (2 - max(0.0, min(1.0, (1 - t) / 0.22))))
            return W * base * heel * toe

        def centre(t):
            return -0.12 * W * smoothstep(0.62, 1.0, t) + 0.03 * W * (1 - smoothstep(0.0, 0.4, t))

        n = 70
        lateral, medial = [], []
        for i in range(n + 1):
            t = i / n
            y = L * (0.5 - t)
            w = width(t)
            lateral.append((centre(t) + 0.52 * w * (1 - 0.30 * smoothstep(0.70, 1.0, t)), y))   # the little-toe side rounds off first
            medial.append((centre(t) - 0.48 * w, y))
        polys.append((lateral + medial[::-1], 255))
    return polys


def pressure(k, shape, mm_px, centre_mm, shoe=False):
    """Where the weight goes (0..1): deeper at the heel and ball, or at the hoof tips."""
    h, w = shape
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float64)
    x = (xx + 0.5) * mm_px - centre_mm[0]
    y = (yy + 0.5) * mm_px - centre_mm[1]
    L, W = k["len"], k["wid"]
    if k["label"] in ("Pie descalzo", "Zapato de cuero"):
        heel = np.exp(-(((y - 0.34 * L) / (0.16 * L)) ** 2 + (x / (0.32 * W)) ** 2))
        ball = np.exp(-(((y + 0.17 * L) / (0.14 * L)) ** 2 + ((x + 0.05 * W) / (0.45 * W)) ** 2))
        toes = np.exp(-(((y + 0.38 * L) / (0.07 * L)) ** 2)) * (0.6 if not shoe else 0.3)
        p = 0.45 + 0.55 * np.clip(heel + 0.9 * ball + toes, 0, 1)
    else:
        # hoof: the wall and the tip carry the weight, the heel bulbs sink round
        tip = np.exp(-((y + 0.35 * L) / (0.25 * L)) ** 2)
        bulb = np.exp(-((y - 0.32 * L) / (0.22 * L)) ** 2)
        p = 0.55 + 0.35 * tip + 0.30 * bulb
    return np.clip(p, 0, 1)


# ---------------------------------------------------------------- one print

def print_height(name, rng_seed=None, shape_override=None):
    """Relative height (mm, 0 = undisturbed mud), soft mask of the print, opacity."""
    k = KINDS[name]
    res, box = k["res"], k["box"]
    mm_px = box / res
    shape = (res, res)
    centre = (box / 2, box / 2)
    rng = np.random.default_rng(k["seed"] if rng_seed is None else rng_seed)
    shoe = name == "Zapato"
    if name in ("Pie", "Zapato"):
        polys = foot_polys(k, shoe)
        press_polys = []
    else:
        polys, press_polys = hoof_polys(k)
    M = raster(polys, shape, mm_px, centre)
    # wobble the outline a little so no two prints are perfect
    wob = fbm(shape, rng, cells=max(4.0, 6.0 / mm_px), octaves=3)
    M = np.clip(blur(M, 0.6 / mm_px) + 0.18 * wob * smoothstep(0.05, 0.5, blur(M, 2.5 / mm_px)) * (1 - M), 0, 1)
    M = smoothstep(0.35, 0.65, M)
    wall = 1.2 if name in ("Pie", "Zapato") else 0.9      # mm of wall slope
    D = k["depth"] * pressure(k, shape, mm_px, centre, shoe)
    floor_ = blur(M, wall / mm_px)
    Hrel = -D * smoothstep(0.0, 1.0, floor_ * 1.6) * (0.75 + 0.25 * M)
    if press_polys:
        P = blur(raster([(p, 255) for p in press_polys], shape, mm_px, centre), 0.8 / mm_px)
        dep = 0.55 if name == "Cerdo" else 0.18
        Hrel = np.minimum(Hrel, -k["depth"] * dep * P)
    if name in ("Pie", "Zapato"):
        if shoe:
            # gathered leather: faint creases at the toe and heel
            yy, xx = np.mgrid[0:res, 0:res].astype(np.float64)
            x = (xx + 0.5) * mm_px - centre[0]
            y = (yy + 0.5) * mm_px - centre[1]
            ang = np.arctan2(y + 0.35 * k["len"], x)
            creases = np.sin(ang * 22.0) * np.exp(-((y + 0.40 * k["len"]) / (0.08 * k["len"])) ** 2)
            ang2 = np.arctan2(y - 0.40 * k["len"], x)
            creases += 0.7 * np.sin(ang2 * 18.0) * np.exp(-((y - 0.44 * k["len"]) / (0.06 * k["len"])) ** 2)
            Hrel += M * 0.25 * creases   # no seam nor strap on the sole (Iria, change 3)
        else:
            # skin ridges are invisible in mud; toe pads only
            pass
    else:
        # hoof sole: the hard wall rim is a little deeper than the sole
        rim_in = np.clip(M - smoothstep(0.6, 1.0, blur(M, 2.2 / mm_px) * 1.15), 0, 1)
        Hrel -= 0.12 * k["depth"] * rim_in
    # pushed-up mud ridge around the print, stronger at the toe (the step drives forward)
    out = np.clip(blur(M, 3.5 / mm_px * (k["len"] / 60) ** 0.5) * 1.8 - M * 1.8, 0, 1)
    yy = (np.mgrid[0:res, 0:res][0] + 0.5) * mm_px - centre[1]
    fwd = 0.7 + 0.6 * smoothstep(0.2 * k["len"], -0.5 * k["len"], yy)
    Hrel += out * fwd * k["depth"] * 0.22 * (0.8 + 0.4 * wob)
    # crumbs thrown out of the print (fresh only; erosion smooths them)
    n = int(18 * (k["len"] / 60))
    crumbs = np.zeros(shape)
    ring = np.argwhere(out > 0.15)
    if len(ring):
        for idx in rng.integers(0, len(ring), n):
            cy, cx = ring[idx]
            r = rng.uniform(0.8, 2.2) / mm_px
            y0, y1 = int(max(0, cy - 3 * r)), int(min(res, cy + 3 * r + 1))
            x0, x1 = int(max(0, cx - 3 * r)), int(min(res, cx + 3 * r + 1))
            gy, gx = np.mgrid[y0:y1, x0:x1]
            crumbs[y0:y1, x0:x1] = np.maximum(crumbs[y0:y1, x0:x1],
                                               rng.uniform(0.6, 1.6) * np.exp(-((gy - cy) ** 2 + (gx - cx) ** 2) / (r * r)))
    Hrel += crumbs
    # the mud's own grain (also on the surface around)
    Hrel += 0.35 * fbm(shape, rng, cells=1.5 / mm_px, octaves=3) + 0.6 * fbm(shape, rng, cells=8 / mm_px, octaves=2)
    # opacity: the disturbed area, fading to 0 well inside the box
    A = np.clip(blur(np.maximum(M, out * 0.8), 4.0 / mm_px * (k["len"] / 60) ** 0.5) * 1.6, 0, 1)
    yy2, xx2 = np.mgrid[0:res, 0:res]
    edge = np.minimum.reduce([yy2, xx2, res - 1 - yy2, res - 1 - xx2]) / (0.06 * res)
    A *= np.clip(edge, 0, 1)
    return Hrel, M, A, mm_px


# ---------------------------------------------------------------- erosion

def erode(Hrel, M, A, mm_px, step, depth, rng):
    """Rain on the print: rounder walls, shallower floor, drop pits, water in the bottom.

    Returns height, water mask, wetness (0..1) and the opacity of this step.
    """
    if step == 0:
        return Hrel, np.zeros_like(Hrel), np.zeros_like(Hrel), A
    sig_mm = (2.0, 5.5)[step - 1] * (depth / 14.0) ** 0.5
    keep = (0.55, 0.24)[step - 1]
    H = blur(Hrel, sig_mm / mm_px) * keep
    # the silt the rain carries settles flat in the bottom
    if step == 2:
        floor_level = np.percentile(H, 4)
        H = np.maximum(H, floor_level + 0.40 * (0 - floor_level))
    # drop pits, dense enough to stipple
    dens = (0.9, 2.2)[step - 1]        # pits per cm2
    area_cm2 = (H.shape[0] * mm_px / 10.0) * (H.shape[1] * mm_px / 10.0)
    n = int(dens * area_cm2)
    pits = np.zeros_like(H)
    hh, ww = H.shape
    ys = rng.integers(0, hh, n)
    xs = rng.integers(0, ww, n)
    for cy, cx in zip(ys, xs):
        R = rng.uniform(0.6, 1.7) / mm_px
        d = rng.uniform(0.12, 0.35)
        y0, y1 = int(max(0, cy - 1.6 * R)), int(min(hh, cy + 1.6 * R + 1))
        x0, x1 = int(max(0, cx - 1.6 * R)), int(min(ww, cx + 1.6 * R + 1))
        gy, gx = np.mgrid[y0:y1, x0:x1]
        rr = np.sqrt((gy - cy) ** 2 + (gx - cx) ** 2) / R
        crater = np.where(rr < 1, -d * (1 - rr ** 2), 0.08 * d * np.exp(-((rr - 1.15) / 0.25) ** 2))
        pits[y0:y1, x0:x1] += crater
    H = H + blur(pits, 0.3 / mm_px)
    # water stands in what is left of the hollow
    lo = np.percentile(H, 1.5)
    level = lo + (0.30, 0.30)[step - 1] * (0 - lo)
    water = smoothstep(0.0, 0.5, level - H) * smoothstep(0.1, 0.4, blur(M, 2 / mm_px))
    if step == 2:
        water *= 0.6
    wet = np.full_like(H, (0.55, 0.85)[step - 1])
    Ast = np.clip(A * (0.90, 0.55)[step - 1], 0, 1)
    return H, water, wet, Ast


# ---------------------------------------------------------------- material maps

def material(H, M, water, wet, mm_px, step, rng):
    """Albedo (linear), roughness, AO, normal (DirectX, Unreal) from the height."""
    shape = H.shape
    grit = rng.random(shape)
    specks = (grit > 0.985).astype(np.float64) * rng.uniform(0.6, 1.0, shape)   # quartz and mica of the granite
    tone = 1.0 + 0.10 * fbm(shape, rng, cells=12 / mm_px, octaves=3)
    alb = MUD[None, None, :] * tone[..., None]
    alb = alb * (1 - 0.65 * specks[..., None]) + np.array([0.42, 0.40, 0.36]) * 0.65 * specks[..., None]
    depth_term = smoothstep(0.0, 6.0, -H)
    squeeze = depth_term * (1.0 if step == 0 else (0.6, 0.35)[step - 1])
    alb = alb * (1 - squeeze[..., None]) + MUD_DARK * squeeze[..., None]
    # the tops of the fresh ridge dry a touch lighter
    if step == 0:
        top = smoothstep(0.8, 3.0, H)
        alb = alb * (1 + 0.20 * top[..., None])
    alb = alb * (1 - 0.25 * wet[..., None])
    alb = alb * (1 - water[..., None]) + (0.45 * alb + WATER * 0.4) * water[..., None]
    rough = 0.66 - 0.10 * squeeze - 0.20 * wet   # xabre is sandy: the fresh walls barely shine (Iria)
    rough = rough * (1 - water) + 0.06 * water
    rough = np.clip(rough + 0.06 * fbm(shape, rng, cells=5 / mm_px, octaves=2), 0.04, 0.95)
    gy, gx = np.gradient(blur(H, 0.5), mm_px)
    n = np.stack([-gx, -gy, np.ones(shape)], axis=-1)   # +y = down the image (DirectX green)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    flat = np.array([0.0, 0.0, 1.0])
    n = n * (1 - water[..., None]) + flat * water[..., None]
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    cav = np.clip(blur(H, 4.0 / mm_px) - H, 0, None)
    ao = np.clip(1.0 - 0.06 * cav, 0.45, 1.0)
    return alb, rough, ao, n


def to_srgb(lin):
    lin = np.clip(lin, 0, 1)
    return np.where(lin <= 0.0031308, 12.92 * lin, 1.055 * np.power(lin, 1 / 2.4) - 0.055)


def save_maps(base, alb, rough, ao, n, H, A, hscale):
    """BC (sRGB, alpha = opacity), N (DirectX), ORM (AO, rough, metal 0), H (16 bit)."""
    bc = np.dstack([to_srgb(alb), A])
    Image.fromarray((bc * 255 + 0.5).astype(np.uint8), "RGBA").save(base + "_BC.png", optimize=True)
    nn = (n * 0.5 + 0.5)
    Image.fromarray((nn * 255 + 0.5).astype(np.uint8), "RGB").save(base + "_N.png", optimize=True)
    orm = np.dstack([ao, rough, np.zeros_like(ao)])
    Image.fromarray((orm * 255 + 0.5).astype(np.uint8), "RGB").save(base + "_ORM.png", optimize=True)
    h16 = np.clip(0.5 + H / (2 * hscale), 0, 1) * 65535
    Image.fromarray(h16.astype(np.uint16)).save(base + "_H.png")


# ---------------------------------------------------------------- trail

def stamp(canvas, Hrel, M, cx, cy, ang, mm_px_src, mirror=False):
    """Place a print on the trail canvas (2 mm/px), rotated `ang` rad; later prints win."""
    src = Hrel[:, ::-1] if mirror else Hrel
    msk = M[:, ::-1] if mirror else M
    scale = mm_px_src / STRIP_MM_PX
    size = max(4, int(round(src.shape[1] * scale)))
    def rs(a):
        lo, hi = a.min(), a.max()
        im = Image.fromarray(((a - lo) / (hi - lo + 1e-9)).astype(np.float32), "F")
        im = im.resize((size, size), Image.BILINEAR).rotate(math.degrees(-ang), Image.BILINEAR, expand=True, fillcolor=float((0 - lo) / (hi - lo + 1e-9)))
        return np.asarray(im, dtype=np.float64) * (hi - lo) + lo
    h = rs(src)
    m = np.clip(rs(msk), 0, 1)
    H, W = canvas["H"].shape
    s = h.shape[0]
    x0, y0 = int(cx / STRIP_MM_PX - s / 2), int(cy / STRIP_MM_PX - s / 2)
    xa, ya, xb, yb = max(0, x0), max(0, y0), min(W, x0 + s), min(H, y0 + s)
    if xa >= xb or ya >= yb:
        return
    hs = h[ya - y0:yb - y0, xa - x0:xb - x0]
    ms = m[ya - y0:yb - y0, xa - x0:xb - x0]
    cur = canvas["H"][ya:yb, xa:xb]
    inside = smoothstep(0.2, 0.7, blur(ms, 1.0))
    canvas["H"][ya:yb, xa:xb] = cur * (1 - inside) + np.minimum(cur, hs) * inside + np.clip(hs, 0, None) * (1 - inside) * (hs > cur)
    canvas["M"][ya:yb, xa:xb] = np.maximum(canvas["M"][ya:yb, xa:xb], ms)


def build_trail(rng):
    W = int(STRIP_M[0] * 1000 / STRIP_MM_PX)
    H = int(STRIP_M[1] * 1000 / STRIP_MM_PX)
    canvas = {"H": np.zeros((H, W)), "M": np.zeros((H, W))}
    prints = {n: [print_height(n, rng_seed=KINDS[n]["seed"] * 100 + j) for j in range(4)] for n in KINDS}
    # three cows walking to the right (+x), driven away; hind feet overstep the fronts
    lanes = [(260.0, 0.0), (430.0, 180.0), (560.0, 420.0)]
    for lane_y, start in lanes:
        step = 1100.0 * rng.uniform(0.95, 1.05)      # stride (same foot to same foot) of a 108 cm cow driven at a walk
        straddle = 200.0
        x = start + rng.uniform(-40, 40)
        j = 0
        while x < W * STRIP_MM_PX + 200:
            for side in (-1, 1):
                ang = math.pi / 2 + side * 0.10 + rng.normal(0, 0.05)
                yy = lane_y + side * straddle / 2 + rng.normal(0, 12)
                xx = x + (side + 1) * step / 4
                for hind in (0, 1):
                    Hr, Mm, _, mmpx = prints["Vaca"][(j + hind) % 4]
                    stamp(canvas, Hr * (0.9 if hind else 1.0), Mm, xx + hind * rng.uniform(15, 45),
                          yy + rng.normal(0, 4), ang + rng.normal(0, 0.04), mmpx, mirror=side > 0)
                j += 1
            x += step
    # two people behind, walking the same way: one barefoot, one in leather shoes
    for who, lane_y, start in (("Pie", 330.0, 60.0), ("Zapato", 520.0, 0.0)):
        step = 1160.0 * rng.uniform(0.95, 1.05)     # stride (two steps of ~58 cm: mud, night, driving cattle)
        x = start
        side = -1
        j = 0
        while x < W * STRIP_MM_PX + 300:
            Hr, Mm, _, mmpx = prints[who][j % 4]
            ang = math.pi / 2 + side * 0.12 + rng.normal(0, 0.04)   # toe out ~7 degrees
            stamp(canvas, Hr, Mm, x, lane_y + side * 55 + rng.normal(0, 6), ang, mmpx, mirror=side > 0)
            side = -side
            x += step / 2 + rng.normal(0, 15)
            j += 1
    Hc = canvas["H"] + 0.5 * fbm(canvas["H"].shape, rng, cells=6, octaves=4) + 1.5 * fbm(canvas["H"].shape, rng, cells=120, octaves=3)
    A = np.clip(blur(canvas["M"], 25) * 2.5, 0, 1)
    yy, xx = np.mgrid[0:H, 0:W]
    edge = np.minimum.reduce([yy, xx, H - 1 - yy, W - 1 - xx]) / (0.12 * H)
    return Hc, canvas["M"], A * np.clip(edge, 0, 1)


# ---------------------------------------------------------------- sheet shading

def shade(alb, rough, ao, n):
    """Top-down view under an overcast morning sky (cool, soft, low contrast)."""
    sky = np.array([0.86, 0.90, 0.96])
    l = np.array([-0.45, -0.55, 0.70])        # brighter part of the cloud deck, upper left
    l /= np.linalg.norm(l)
    ndl = np.clip((n * l).sum(-1), 0, 1)
    hemi = 0.55 + 0.45 * n[..., 2]
    diff = (0.70 * hemi + 0.45 * ndl) * ao
    v = np.array([0.0, 0.0, 1.0])
    hv = (l + v) / np.linalg.norm(l + v)
    ndh = np.clip((n * hv).sum(-1), 0, 1)
    gloss = (1 - rough) ** 3
    spec = gloss * (ndh ** (8 + 200 * gloss)) * 0.9 + 0.035 * gloss * hemi
    col = alb * diff[..., None] * sky + spec[..., None] * sky
    return col * 1.55   # exposure


def render_item(name, step):
    k = KINDS[name]
    Hrel, M, A, mm_px = print_height(name)
    rng = np.random.default_rng(k["seed"] * 10 + step)
    H, water, wet, Ast = erode(Hrel, M, A, mm_px, step, k["depth"], rng)
    alb, rough, ao, n = material(H, M, water, wet, mm_px, step, np.random.default_rng(k["seed"] * 7 + step))
    return H, Ast, alb, rough, ao, n, mm_px


def build(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    for name, k in KINDS.items():
        for si, (tag, _) in enumerate(STEPS):
            H, Ast, alb, rough, ao, n, mm_px = render_item(name, si)
            save_maps(os.path.join(out_dir, f"T_Huella_{name}_{tag}"), alb, rough, ao, n, H, Ast, hscale=k["depth"] * 1.5)
        print(f"  {name}: 3 pasos")
    trail = build_trail(np.random.default_rng(777))
    for si, (tag, _) in enumerate(STEPS):
        H, M, A = trail
        rng = np.random.default_rng(900 + si)
        He, water, wet, Ast = erode(H, M, A, STRIP_MM_PX, si, 18.0, rng)
        alb, rough, ao, n = material(He, M, water, wet, STRIP_MM_PX, si, np.random.default_rng(950 + si))
        base = os.path.join(out_dir, f"T_Rastro_Tira_{tag}")
        tmp = [alb, rough, ao, n, He, Ast]
        def rz(a, mode=Image.BILINEAR):
            if a.ndim == 2:
                return np.asarray(Image.fromarray(a.astype(np.float32), "F").resize(STRIP_RES, mode), dtype=np.float64)
            return np.dstack([rz(a[..., c]) for c in range(a.shape[2])])
        alb, rough, ao, n, He, Ast = (rz(a) for a in tmp)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        save_maps(base, alb, rough, ao, n, He, Ast, hscale=27.0)
    print("  tira de rastro: 3 pasos")
    write_manifest(out_dir)


def write_manifest(out_dir):
    piezas = []
    for name, k in KINDS.items():
        piezas.append({
            "nombre": name, "rotulo": k["label"],
            "huella_mm": [k["len"], k["wid"]],
            "calca_cm": [k["box"] / 10, k["box"] / 10],
            "resolucion": [k["res"], k["res"]],
            "profundidad_fresca_mm": k["depth"],
            "escala_altura_mm": round(k["depth"] * 1.5, 1),
            "tamano_de": k["alzada"],
            "certeza": k["certeza"],
            "texturas": {tag: f"T_Huella_{name}_{tag}_{{BC,N,ORM,H}}" for tag, _ in STEPS},
        })
    m = {
        "que": "Huellas en el barro que borra la lluvia (U3c, el robo; demo-unreal.md 15.1). Calcas propias de pezuña (vaca, oveja, cabra, cerdo), pie descalzo y zapato bajo de cuero, en 3 pasos de borrado, y una tira de rastro (3 vacas y 2 personas) para verla de lejos. Generado por tools/render/huellas_juego.py (no editar a mano).",
        "certeza": "reconstruccion (formas y profundidades); tamaños escalados a las alzadas de la biblia; el calzado, por analogía de Dürrnberg sin ningún zapato castreño",
        "fuentes": "docs/historia/04-hierro-castreno/ganado-rebanos-y-manejo.md (alzadas); indumentaria-y-aspecto.md 2.6 (calzado) y estatura; sim/src/conflicts_theft.cpp open_case y conflicts_text.cpp dawn_trail_words (estados del rastro)",
        "licencia": "material propio (docs/licencias.md)",
        "orientacion": "la punta del pie o de la pezuña mira arriba en la imagen (-V); un pie derecho (para el izquierdo, espejar U); en la tira, el ganado y la gente van hacia +U",
        "mapas": {
            "BC": "color base sRGB; alfa = opacidad de la calca (0 en el borde)",
            "N": "normal en convención DirectX, la de Unreal (no invertir el verde)",
            "ORM": "lineal (sRGB apagado): R oclusión, G rugosidad, B metal (0)",
            "H": "altura de 16 bits lineal: 0,5 = barro sin pisar; ±escala_altura_mm (para POM o desplazamiento; la calca DBuffer no la necesita)",
        },
        "material": "M_Lethes_Huella: calca DBuffer (color, normal y rugosidad) con la opacidad del alfa de BC; la oclusión multiplica el color. El barro de alrededor lo pone la capa «barro» del terreno (terreno.json).",
        "pasos": {
            "Fresca": "sin lluvia la noche del robo ni a la mañana: bordes vivos, reborde levantado y migas; sin agua",
            "Media": "llovió (noche o mañana) pero el rastro se sigue: bordes redondos, la mitad de hondo, picado de gotas y agua en el fondo",
            "Perdida": "la lluvia lo borró: un hueco lleno de limo y agua, apenas se adivina la forma",
        },
        "estado_del_rastro": {
            "nota": "Lo que ve el jugador al alba sale del caso del robo (TheftCase: dawn = theft_code::kHow..., night_rain). El núcleo no tiene más grados de lluvia que estos: un paso por estado.",
            "kHowTrail (0) y kHowSeveral (7), sin night_rain": "Fresca en todo el rastro",
            "kHowTrail (0) y kHowSeveral (7), con night_rain": "Media en todo el rastro (llovió y aun así se siguió)",
            "kHowRain (4)": "Perdida en todo el rastro (\"llovió de madrugada: no hay huellas que seguir\")",
            "kHowRiver (5)": "Fresca (o Media con night_rain) hasta la orilla del río; ninguna calca al otro lado",
            "kHowNoTrail (6)": "como kHowTrail en el cercado y los primeros metros (las huellas están, nadie las siguió)",
            "dias_despues": "si la escena se ve días después y llueve, bajar un paso por día de lluvia (propuesta de arte, sin núcleo)",
        },
        "tira": {
            "texturas": {tag: f"T_Rastro_Tira_{tag}_{{BC,N,ORM,H}}" for tag, _ in STEPS},
            "calca_cm": [STRIP_M[0] * 100, STRIP_M[1] * 100],
            "resolucion": list(STRIP_RES),
            "uso": "de lejos (más de unos 15 m de la cámara) en lugar de las calcas sueltas; de cerca, calcas sueltas con la cadencia de abajo",
            "escala_altura_mm": 27.0,
        },
        "cadencia": {
            "vaca": "zancada (de una pata a la misma pata) de unos 110 cm (1,0-1,2 m), es decir, una huella de cada lado cada ~55 cm; separación entre manos unos 20 cm; la pata trasera pisa a 1,5-4,5 cm de la delantera. [SIN VERIFICAR]: orden de magnitud de Iria (la alzada o algo más, arreada) y escala de vacas lecheras de ~145 cm, cuya zancada se mide en huellas en Telezhenko (2009, animal 3(12): 1746-1753, doi 10.1017/S1751731109990644); la cifra absoluta de ese artículo no se ha leído (texto de pago)",
            "persona": "paso de unos 58 cm (55-65; zancada 1,16 m), pies a ±5,5 cm de la línea y la punta abierta unos 7 grados. [RECONSTRUCCIÓN]: regla del paso ~0,4 × estatura [SIN VERIFICAR], algo menos en barro, de noche y arreando",
            "calzado": "en un robo de otoño o invierno, dos de cada tres con zapato (indumentaria-y-aspecto.md 2.6); en verano, al revés",
            "variacion": "rotar ±3 grados, escalar 0,92-1,06 y elegir paso al azar; no repetir la misma calca dos veces seguidas",
        },
        "presupuesto": "Calcas DBuffer de 256 px (pezuñas) y 512 px (pie y zapato): 18 juegos de 4 texturas, unos pocos MB. Antía fija cuántas calcas por robo (se propone un tope de ~300 en pantalla y la tira de lejos).",
        "piezas": piezas,
    }
    with open(os.path.join(out_dir, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(m, f, ensure_ascii=False, indent=1)
        f.write("\n")


# ---------------------------------------------------------------- the sheet

def font(size, bold=False):
    for p in (f"/usr/share/fonts/truetype/dejavu/DejaVuSans{'-Bold' if bold else ''}.ttf",):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def to_img(col):
    return Image.fromarray((to_srgb(col) * 255 + 0.5).astype(np.uint8), "RGB")


def lamina(path):
    CELL = 300
    LEFT = 175
    W = LEFT + 6 * CELL + 30
    head = 120
    strip_h = int(1800 * STRIP_M[1] / STRIP_M[0])
    H = head + 3 * CELL + 70 + 3 * (strip_h + 34) + 210
    sheet = Image.new("RGB", (W, H), (28, 26, 23))
    d = ImageDraw.Draw(sheet)
    d.text((24, 18), "Huellas en el barro que borra la lluvia · calcas propias para Unreal (U3c, el robo)", font=font(30, True), fill=(235, 228, 214))
    d.text((24, 62), "Barro de granito con luz de mañana nublada, visto desde arriba. Cada fila, un paso de borrado; cada columna, una huella con su escala.",
           font=font(19), fill=(200, 192, 178))
    order = ["Vaca", "Oveja", "Cabra", "Cerdo", "Pie", "Zapato"]
    for ci, name in enumerate(order):
        k = KINDS[name]
        d.text((LEFT + ci * CELL + 8, head - 26), f"{k['label']} · {k['len'] / 10:g}×{k['wid'] / 10:g} cm", font=font(17, True), fill=(235, 228, 214))
    for si, (tag, words) in enumerate(STEPS):
        y0 = head + si * CELL
        d.text((16, y0 + CELL // 2 - 30), words.capitalize().replace(" ", "\n", 1) if si else words.capitalize(), font=font(20, True), fill=(235, 228, 214))
        d.text((16, y0 + CELL // 2 + (26 if si else 0)), ("sin lluvia", "llovió, se sigue", "la lluvia lo borró")[si], font=font(15), fill=(190, 182, 168))
        for ci, name in enumerate(order):
            Hh, Ast, alb, rough, ao, n, mm_px = render_item(name, si)
            # show the mud around too (the terrain), not only the decal
            col = shade(alb, rough, ao, n)
            im = to_img(col).resize((CELL - 8, CELL - 8), Image.LANCZOS)
            x0 = LEFT + ci * CELL
            sheet.paste(im, (x0, y0 + 4))
            # scale bar
            box = KINDS[name]["box"]
            bar_mm = 50 if box >= 300 else 20
            px = (CELL - 8) * bar_mm / box
            by = y0 + CELL - 22
            d.rectangle([x0 + 10, by, x0 + 10 + px, by + 5], fill=(240, 236, 228))
            d.text((x0 + 16 + px, by - 7), f"{bar_mm // 10} cm", font=font(14), fill=(240, 236, 228))
    ys = head + 3 * CELL + 30
    d.text((24, ys), "Tira de rastro (6,4 × 0,8 m): tres vacas robadas (zancada ~1,1 m) y, detrás, dos personas (paso ~58 cm), una descalza y otra con zapato de cuero; van hacia la derecha.",
           font=font(19, True), fill=(235, 228, 214))
    ys += 40
    Ht, Mt, At = build_trail(np.random.default_rng(777))
    for si, (tag, words) in enumerate(STEPS):
        He, water, wet, Ast = erode(Ht, Mt, At, STRIP_MM_PX, si, 18.0, np.random.default_rng(900 + si))
        alb, rough, ao, n = material(He, Mt, water, wet, STRIP_MM_PX, si, np.random.default_rng(950 + si))
        im = to_img(shade(alb, rough, ao, n)).resize((1800, strip_h), Image.LANCZOS)
        sheet.paste(im, (LEFT, ys))
        d.text((16, ys + strip_h // 2 - 10), words.capitalize(), font=font(18, True), fill=(235, 228, 214))
        px = 1800 / (STRIP_M[0] * 100) * 50
        d.rectangle([LEFT + 12, ys + strip_h - 16, LEFT + 12 + px, ys + strip_h - 11], fill=(240, 236, 228))
        d.text((LEFT + 18 + px, ys + strip_h - 24), "50 cm", font=font(14), fill=(240, 236, 228))
        ys += strip_h + 34
    cap = [
        "Qué es: calcas (decals) propias hechas por código (numpy), con sus mapas de color, normal, rugosidad y altura; esta lámina las sombrea desde arriba. NO es Unreal ni una captura del juego.",
        "Tamaños: vaca y oveja escaladas a las alzadas de la biblia (108 y 50 cm); cabra como la oveja; cerdo sin dato en la biblia (modelo de 58 cm); pie de varón de 163 cm. Formas y hondura: reconstrucción.",
        "Calzado: RECONSTRUCCIÓN por analogía (zapatos de cuero de Dürrnberg, Austria, s. II a. C.): zapato bajo de una pieza, sin costura ni correa en la planta, sin tacón ni clavos. No se conserva ningún zapato castreño (revisado por Iria).",
        "Pasos y núcleo: fresca = sin lluvia; medio borrada = llovió la noche o la mañana y el rastro se sigue; casi perdida = «llovió de madrugada: no hay huellas que seguir» (kHowRain).",
        "Tabla completa en game/Fuentes/Huellas/manifiesto.json. Generado por tools/render/huellas_juego.py (Xoán, 24-12-2026; cambios de Iria del mismo día).",
    ]
    for i, line in enumerate(cap):
        d.text((24, ys + 6 + i * 30), line, font=font(16), fill=(214, 206, 192))
    sheet.save(path, quality=90)
    print("lámina:", path)


def comprobar(out_dir):
    ok = True
    m = json.load(open(os.path.join(out_dir, "manifiesto.json"), encoding="utf-8"))
    names = [p["nombre"] for p in m["piezas"]]
    for name in names:
        for tag, _ in STEPS:
            for mp in ("BC", "N", "ORM", "H"):
                f = os.path.join(out_dir, f"T_Huella_{name}_{tag}_{mp}.png")
                if not os.path.exists(f):
                    print("falta", f)
                    ok = False
                    continue
                im = Image.open(f)
                res = KINDS[name]["res"]
                if im.size != (res, res):
                    print("tamaño", f, im.size)
                    ok = False
                if mp == "BC":
                    a = np.asarray(im)[..., 3]
                    if a[0, :].max() > 0 or a[:, 0].max() > 0 or a.max() < 100:
                        print("alfa del borde o vacía", f)
                        ok = False
    for tag, _ in STEPS:
        for mp in ("BC", "N", "ORM", "H"):
            f = os.path.join(out_dir, f"T_Rastro_Tira_{tag}_{mp}.png")
            if not os.path.exists(f) or Image.open(f).size != STRIP_RES:
                print("tira", f)
                ok = False
    print("comprobación:", "bien" if ok else "MAL")
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--lamina", help="ruta del JPEG de la lámina (en vez de los mapas)")
    ap.add_argument("--comprobar", action="store_true")
    a = ap.parse_args()
    if a.comprobar:
        sys.exit(0 if comprobar(a.out) else 1)
    if a.lamina:
        lamina(a.lamina)
    else:
        build(a.out)


if __name__ == "__main__":
    main()
