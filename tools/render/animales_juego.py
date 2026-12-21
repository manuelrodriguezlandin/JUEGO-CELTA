"""Game-ready livestock for Unreal (U2-U3, docs/diseno/demo-unreal.md 3 and 4.2): cow, sheep (ewe and ram),
goat and pig, with their own skeleton and simple animations.

The shapes are the ones of the renders (tools/render/creatures.py, docs/arte/animales-300ac.jpg) and the sizes
those of the bible (docs/arte/biblia-visual.md 3.4): cow 1.08 m at the withers, sheep 0.50 m, goat 0.64 m, pig
0.58 m (the pig's height is a reconstruction). No bells, marks or tags. Built again here in a neutral standing
pose and in parts, so that every vertex knows which bones may move it.

Contract with Unreal (the same as the huts, tools/render/cabanas_juego.py, with what a skeleton adds):
* one FBX per mesh and LOD (LOD0-2), 1 unit = 1 cm, Z up, the animal looks to +X (Blender +X = Unreal +X; Unreal
  flips the Y), pivot on the ground between the four hooves; armature object "Armature" (Unreal drops it) with
  the root bone "root" at the origin;
* one skeleton per species (the ram shares the sheep's): 25 bones, legs fl, fr, hl, hr (l = the animal's left);
* one material slot per surface (pelo, lana, cuerno, pezuna, mucosa); the coat colour is not in the mesh but in
  the material (Color and ColorClaro), so one mesh gives every coat of the bible ("capas" in the manifest);
* UV0 "UV_Metros" (box projection in metres, for 1 m tiles of hair or wool), UV1 "UV_Cuerpo" (u along the body,
  v height, 0-1) and the colour attribute "Canales" (linear): R dark parts (legs, face, horn tips), G mud
  splashed up the legs, B light parts (belly, mealy muzzle, the pig's grizzle), A = 1;
* animations in place (no root motion), one FBX each, 30 fps: Estar, Andar, Pastar (Hozar in the pig), Tumbarse,
  Tumbado and Levantarse; the loops end on their first frame; "velocidad_cm_s" says how fast the actor must
  move with Andar so that the hooves do not slide.

Everything is reconstruction except the withers heights of cow, sheep and goat (docs/historia/04-hierro-castreno/
ganado-rebanos-y-manejo.md) and the hornless ewes (La Campa Torres); the gaits and the way of lying down and
getting up follow modern cattle, sheep, goats and pigs (ruminants kneel in front first and rise hind first; the
pig rises in front first, sitting like a dog).

Needs Blender as a Python module (tools/render/README.md). Usage:
  python tools/render/animales_juego.py                  # FBX + manifest (about 1 min)
  python tools/render/animales_juego.py --comprobar      # re-read the FBX files: units, boxes, bones, skin, takes
  python tools/render/animales_juego.py --lamina         # check sheet docs/capturas/render/animales-juego.jpg
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import cabanas_juego as cj  # noqa: E402  (FBX reader and scene helpers)
from creatures import Buf, blob, loft  # noqa: E402

OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Animales")
SHEET = os.path.join(ROOT, "docs", "capturas", "render", "animales-juego.jpg")
FPS = 30
LODS = (0, 1, 2)
LOD_SCREEN = (1.0, 0.3, 0.1)
LOD_SIDES = {0: 1.0, 1: 0.6, 2: 0.36}

# Slot -> (what it is, preview colour linear RGB, roughness). The names are the contract with Unreal.
SLOTS = {
    "pelo": ("pelo corto: vaca, cabra y cerdo; la cara y las patas de la oveja", (0.06, 0.03, 0.015), 0.85),
    "lana": ("vellón de la oveja, corto y desigual", (0.075, 0.045, 0.028), 0.95),
    "cuerno": ("cuerno de la vaca, del carnero y de la cabra (R oscurece la punta)", (0.30, 0.26, 0.20), 0.55),
    "pezuna": ("pezuña", (0.03, 0.025, 0.02), 0.6),
    "mucosa": ("ojos y morro, húmedos (B: el disco del hocico del cerdo)", (0.02, 0.015, 0.012), 0.3),
}
MUD = (0.10, 0.075, 0.05)
HORN = ((0.30, 0.26, 0.20), (0.30, 0.26, 0.20))
FIXED = {"cuerno": HORN, "pezuna": ((0.03, 0.025, 0.02), (0.05, 0.04, 0.03)),
         "mucosa": ((0.025, 0.018, 0.015), (0.12, 0.075, 0.065))}

# Coats (linear Color, ColorClaro), after creatures.py and the bible 3.4. Sheep: mixed colours (brown, black,
# white and grey), not white sheep; cattle: red-brown to dark brown (Iria, year-1 review); pig: dark like a boar.
COATS = {
    "Vaca": [((0.070, 0.026, 0.011), (0.34, 0.28, 0.20)), ((0.050, 0.022, 0.011), (0.34, 0.28, 0.20)),
             ((0.036, 0.019, 0.012), (0.30, 0.25, 0.18)), ((0.085, 0.033, 0.013), (0.34, 0.28, 0.20)),
             ((0.018, 0.013, 0.011), (0.26, 0.22, 0.17)), ((0.060, 0.030, 0.017), (0.34, 0.28, 0.20))],
    "Oveja": [((0.055, 0.033, 0.020), (0.12, 0.09, 0.06)), ((0.030, 0.025, 0.020), (0.08, 0.065, 0.05)),
              ((0.12, 0.08, 0.05), (0.22, 0.17, 0.12)), ((0.075, 0.045, 0.028), (0.16, 0.12, 0.08)),
              ((0.34, 0.30, 0.23), (0.40, 0.36, 0.29)), ((0.15, 0.14, 0.13), (0.24, 0.22, 0.20))],
    "Cabra": [((0.030, 0.024, 0.020), (0.15, 0.12, 0.09)), ((0.085, 0.055, 0.032), (0.19, 0.15, 0.10)),
              ((0.14, 0.11, 0.08), (0.24, 0.20, 0.15)), ((0.055, 0.040, 0.030), (0.17, 0.14, 0.10))],
    "Cerdo": [((0.035, 0.028, 0.022), (0.080, 0.066, 0.051)), ((0.050, 0.038, 0.028), (0.093, 0.075, 0.057)),
              ((0.028, 0.024, 0.022), (0.074, 0.061, 0.049)), ((0.065, 0.045, 0.030), (0.10, 0.08, 0.06))],
}

PARTS = ("body", "neck", "head", "tail", "fl", "fr", "hl", "hr")
LEGS = ("fl", "fr", "hl", "hr")
SEGS = ("upper", "lower", "cannon", "hoof")
BONES = [("root", None), ("pelvis", "root"), ("spine_01", "pelvis"), ("spine_02", "spine_01"),
         ("neck_01", "spine_02"), ("neck_02", "neck_01"), ("head", "neck_02"),
         ("tail_01", "pelvis"), ("tail_02", "tail_01")]
for _leg in LEGS:
    _par = "spine_02" if _leg[0] == "f" else "pelvis"
    for _k, _seg in enumerate(SEGS):
        BONES.append(("%s_%s" % (_leg, _seg), _par if _k == 0 else "%s_%s" % (_leg, SEGS[_k - 1])))
BONE_NAMES = [b for b, _p in BONES]
PARENT = dict(BONES)
ALLOWED = {"body": ("pelvis", "spine_01", "spine_02", "neck_01"),
           "neck": ("spine_02", "neck_01", "neck_02", "head"),
           "head": ("head",), "tail": ("pelvis", "tail_01", "tail_02")}
for _leg in LEGS:
    ALLOWED[_leg] = ("spine_02" if _leg[0] == "f" else "pelvis",) + tuple("%s_%s" % (_leg, s) for s in SEGS)


# -------------------------------------------------------------------------------------------- mesh parts
class AnimalMesh:
    """Faces with a slot; vertices with a part (which bones may move them) and the Canales channels."""

    def __init__(self, lod):
        self.lod = lod
        self.v, self.f, self.slot, self.part, self.ch = [], [], [], [], []
        self.n = 0

    def take(self, buf, slot, part):
        if buf.n == 0:
            return
        v, f, _m, c = buf.arrays()
        self.v.append(v)
        self.ch.append(np.clip(c, 0, 1))
        self.part += [part] * len(v)
        for face in f:
            self.f.append([self.n + i for i in face])
            self.slot.append(slot)
        self.n += len(v)

    def tube(self, part, slot, pts, ra, rb, chan, sides, **kw):
        b = Buf()
        sides = max(4, int(round(sides * LOD_SIDES[self.lod])))
        loft(b, [np.asarray(p, float) for p in pts], np.asarray(ra, float), np.asarray(rb, float), 0, chan,
             sides=sides, **kw)
        self.take(b, slot, part)

    def ball(self, part, slot, c, r, chan, lat=6, lon=10):
        b = Buf()
        k = LOD_SIDES[self.lod]
        blob(b, c, r, 0, chan, lat=max(3, int(round(lat * k))), lon=max(4, int(round(lon * k))))
        self.take(b, slot, part)

    def arrays(self):
        return np.concatenate(self.v), self.f, self.slot, np.array(self.part), np.concatenate(self.ch)


def chan_pos(W, dark_below=0.42, dark=0.8):
    """Default channels by height: legs darker below dark_below*W, mud splashed up to 0.25 W."""
    def f(p, extra_r=0.0, b=0.0):
        z = p[2]
        r = max(extra_r, float(np.clip((dark_below * W - z) / (0.25 * W), 0, 1)) * dark)
        g = float(np.clip((0.25 * W - z) / (0.2 * W), 0, 1)) * 0.75
        return np.array([min(r, 1.0), g, b])
    return f


def legs_generic(fx, bx, half_y, top_f, top_b, W, hock):
    """Five points per leg (top, elbow or stifle, knee or hock, fetlock, toe on the ground), as creatures._legs."""
    out = {}
    for leg in LEGS:
        y = half_y if leg[1] == "l" else -half_y
        if leg[0] == "f":
            out[leg] = [(fx, y, top_f * W), (fx - 0.01, y, 0.45 * W), (fx, y * 0.95, 0.22 * W),
                        (fx + 0.01, y * 0.95, 0.04 * W), (fx + 0.02, y * 0.95, 0.0)]
        else:
            out[leg] = [(bx, y, top_b * W), (bx + 0.05, y, 0.50 * W), (bx - hock, y * 0.92, 0.27 * W),
                        (bx - hock * 0.6, y * 0.9, 0.04 * W), (bx - hock * 0.4, y * 0.9, 0.0)]
    return {k: np.array(v, float) for k, v in out.items()}


def add_legs(m, legs, radii_f, radii_b, chan, sides=8):
    """Hair from the top to the fetlock, hoof from the fetlock to the toe."""
    for leg, pts in legs.items():
        r = np.asarray(radii_f if leg[0] == "f" else radii_b, float)
        m.tube(leg, "pelo", pts[:4], r[:4, 0], r[:4, 1], lambda i, t, p: chan(p), sides, ref=(1, 0, 0), cap0=False)
        m.tube(leg, "pezuna", [pts[3] + (0, 0, 0.004), pts[4]], r[3:, 0] * 1.04, r[3:, 1] * 1.04,
               lambda i, t, p: (0.0, 0.6, 0.0), sides, ref=(1, 0, 0))


def head_dir(deg):
    a = math.radians(deg)
    return np.array([math.cos(a), 0, math.sin(a)]), np.array([-math.sin(a), 0, math.cos(a)])


# ------------------------------------------------------------------------------------------- the four
def build_cow(lod):
    W, s = 1.08, 1.0
    m = AnimalMesh(lod)
    cp = chan_pos(W)

    def hide(p, b=0.0):
        r = float(np.clip((p[0] - 0.25) / 0.4, 0, 0.6)) * 0.55     # darker forequarters (aurochs-like coats)
        return cp(p, r, b)

    xs = np.array([-0.66, -0.58, -0.42, -0.15, 0.12, 0.35, 0.52, 0.64])
    top = np.array([0.97, 1.00, 1.00, 0.97, 0.97, 1.00, 1.00, 0.92]) * W
    bot = np.array([0.80, 0.66, 0.55, 0.47, 0.46, 0.48, 0.52, 0.56]) * W
    hw = np.array([0.09, 0.19, 0.24, 0.29, 0.29, 0.25, 0.19, 0.13])
    m.tube("body", "pelo", [(x, 0, (t + b) / 2) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2,
           lambda i, t, p: hide(p), 18, square=2.6)
    if lod < 2:
        m.ball("body", "pelo", (-0.33, 0, 0.44 * W), (0.12, 0.10, 0.07 * W), lambda p: hide(p, 0.8))  # udder
    legs = {}
    for leg in LEGS:
        y = 0.13 if leg == "fl" else -0.13 if leg == "fr" else 0.15 if leg == "hl" else -0.15
        if leg[0] == "f":
            legs[leg] = np.array([(0.42, y, 0.66 * W), (0.40, y, 0.47 * W), (0.43, y * 0.95, 0.27 * W),
                                  (0.45, y * 0.95, 0.07 * W), (0.47, y * 0.95, 0.0)])
        else:
            legs[leg] = np.array([(-0.42, y, 0.75 * W), (-0.36, y, 0.47 * W), (-0.52, y * 0.9, 0.30 * W),
                                  (-0.47, y * 0.85, 0.07 * W), (-0.45, y * 0.85, 0.0)])
    radii_f = [(0.11, 0.13), (0.08, 0.095), (0.05, 0.06), (0.046, 0.05), (0.05, 0.055)]
    radii_b = [(0.13, 0.21), (0.085, 0.13), (0.05, 0.07), (0.046, 0.05), (0.05, 0.055)]
    add_legs(m, legs, radii_f, radii_b, cp, 10)
    tail = [(-0.66, 0, 0.95 * W), (-0.71, 0, 0.86 * W), (-0.72, 0, 0.55 * W), (-0.70, 0.0, 0.33 * W)]
    m.tube("tail", "pelo", tail, np.array([0.035, 0.022, 0.016, 0.014]), np.array([0.035, 0.022, 0.016, 0.014]),
           lambda i, t, p: hide(p), 6, ref=(1, 0, 0))
    m.ball("tail", "pelo", (-0.70, 0.0, 0.28 * W), (0.035, 0.035, 0.08 * W), lambda p: (0.9, 0.3, 0.0), lat=5, lon=8)
    poll = np.array([0.86, 0, 1.02 * W])
    neck = [(0.50, 0, 0.80 * W), (0.70, 0, 0.92 * W), tuple(poll + (-0.04, 0, -0.02 * W))]
    m.tube("neck", "pelo", neck, np.array([0.15, 0.12, 0.09]), np.array([0.24, 0.17, 0.12]) * W,
           lambda i, t, p: hide(p), 14)
    dew = [(0.62, 0, 0.58 * W), tuple(0.5 * (np.array(neck[1]) + np.array(neck[2])) + (0, 0, -0.12 * W))]
    m.tube("neck", "pelo", dew, np.array([0.035, 0.025]), np.array([0.08, 0.05]) * W, lambda i, t, p: hide(p), 8)
    hd, up = head_dir(-60)
    L = 0.42
    hp = [poll + hd * L * t for t in (0.0, 0.22, 0.55, 0.85, 1.0)]
    ring = [(0.55, 0, 0), (0.55, 0, 0), (0.75, 0, 0), (0.3, 0, 1.0), (0.9, 0, 0.3)]
    m.tube("head", "pelo", hp, np.array([0.085, 0.10, 0.075, 0.068, 0.045]), np.array([0.10, 0.10, 0.085, 0.078, 0.05]),
           lambda i, t, p: ring[i], 14, cap1=False)
    m.ball("head", "mucosa", hp[-1] - hd * 0.005, (0.045, 0.05, 0.05), (0, 0, 0), lat=5, lon=10)
    brow = up
    for side in (-1, 1):
        if lod < 2:
            eye = poll + hd * L * 0.28 + np.array([0, side * 0.095, 0]) + brow * 0.03
            m.ball("head", "mucosa", eye, (0.02, 0.015, 0.02), (0, 0, 0), lat=4, lon=6)
        m.ball("head", "pelo", poll + np.array([0, side * 0.15, 0]) + up * 0.02 - hd * 0.02, (0.035, 0.075, 0.022),
               lambda p: (0.6, 0, 0), lat=4, lon=8)
        b0 = poll + np.array([0, side * 0.07, 0]) + up * 0.05
        horn = [b0] + [b0 + np.array([fx, side * fy, fz]) for fx, fy, fz in
                       ((0.0, 0.09, 0.02), (0.01, 0.16, 0.10), (0.04, 0.17, 0.20), (0.07, 0.13, 0.27))]
        rr = np.array([0.030, 0.024, 0.018, 0.012, 0.004])
        m.tube("head", "cuerno", horn, rr, rr, lambda i, t, p: (min(1.0, max(0.0, (i - 1) / 3.0)), 0, 0), 8,
               ref=(1, 0, 0))
    joints = dict(pelvis=((-0.22, 0, 0.80 * W), (-0.62, 0, 0.86 * W)), spine_01=((-0.22, 0, 0.80 * W), (0.15, 0, 0.80 * W)),
                  spine_02=((0.15, 0, 0.80 * W), (0.50, 0, 0.82 * W)), neck_01=((0.50, 0, 0.82 * W), (0.70, 0, 0.92 * W)),
                  neck_02=((0.70, 0, 0.92 * W), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.66, 0, 0.95 * W), (-0.72, 0, 0.62 * W)), tail_02=((-0.72, 0, 0.62 * W), (-0.70, 0, 0.24 * W)))
    legr = {leg: [float(np.mean(r)) for r in (radii_f if leg[0] == "f" else radii_b)] for leg in LEGS}
    return m, joints, legs, legr, W


def build_sheep(lod, ram=False):
    W = 0.50
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.55, dark=0.9)
    xs = np.array([-0.32, -0.27, -0.15, 0.0, 0.15, 0.26, 0.31])
    top = np.array([0.90, 1.02, 1.06, 1.05, 1.05, 1.02, 0.92]) * W
    bot = np.array([0.70, 0.56, 0.48, 0.46, 0.48, 0.56, 0.70]) * W
    hw = np.array([0.08, 0.16, 0.20, 0.21, 0.20, 0.16, 0.09])
    ph = (0.7, 2.9)

    def fleece(i, t):
        return 1.0 + 0.07 * math.sin(5 * t + ph[0] + i * 1.7) + 0.04 * math.sin(11 * t + ph[1] - 2 * i)

    m.tube("body", "lana", [(x, 0, (t + b) / 2) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2,
           lambda i, t, p: (0, 0, 0.5 if math.sin(t) < -0.75 else 0.0), 20, square=2.2, wobble=fleece)
    rng = np.random.default_rng(611)
    for k in range((7, 4, 0)[lod]):  # tufts that break the outline
        x = rng.uniform(-0.25, 0.22)
        a = rng.uniform(0.15, math.pi - 0.15)
        r = rng.uniform(0.04, 0.055)
        m.ball("body", "lana", (x, math.cos(a) * 0.14, (0.76 + 0.20 * math.sin(a)) * W), (r * 1.5, r, r * 0.7),
               (0, 0, 0), lat=6, lon=10)
    legs = legs_generic(0.20, -0.21, 0.075, 0.60, 0.64, W, 0.05)
    radii_f = [(0.040, 0.045), (0.022, 0.026), (0.016, 0.019), (0.015, 0.017), (0.017, 0.019)]
    radii_b = [(0.045, 0.060), (0.026, 0.034), (0.017, 0.020), (0.015, 0.017), (0.017, 0.019)]
    add_legs(m, legs, radii_f, radii_b, cp, 8)
    m.tube("tail", "lana", [(-0.31, 0, 0.90 * W), (-0.335, 0, 0.81 * W), (-0.36, 0, 0.72 * W)],
           np.array([0.035, 0.028, 0.02]), np.array([0.035, 0.028, 0.02]), (0, 0, 0), 6)
    base = np.array([0.25, 0, 0.84 * W])
    poll = np.array([0.38, 0, 1.10 * W])
    mid = 0.5 * (base + poll) + np.array([0.02, 0, 0.02])
    m.tube("neck", "lana", [base, mid, poll], np.array([0.075, 0.055, 0.04]), np.array([0.09, 0.065, 0.045]),
           (0, 0, 0), 10)
    hd, up = head_dir(-50)
    L = 0.15
    hp = [poll + hd * L * t for t in (0.0, 0.4, 0.85, 1.0)]
    ring = [(0.4, 0, 0), (0.4, 0, 0), (0.3, 0, 0.35), (1.0, 0, 0)]
    m.tube("head", "pelo", hp, np.array([0.040, 0.038, 0.026, 0.015]), np.array([0.050, 0.045, 0.030, 0.017]),
           lambda i, t, p: ring[i], 10)
    m.ball("head", "mucosa", hp[-1], (0.012, 0.016, 0.012), (0, 0, 0), lat=4, lon=6)
    for side in (-1, 1):
        m.ball("head", "pelo", poll + np.array([-0.01, side * 0.055, 0.005]), (0.018, 0.04, 0.01), (0.4, 0, 0),
               lat=3, lon=6)
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.35 + np.array([0, side * 0.035, 0.015]), (0.008,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        if ram:
            c = poll + np.array([-0.01, side * 0.04, 0.03])
            d0 = np.array([-0.5, 0, 0.85])
            nrm = np.array([-0.85, 0, -0.5])
            r = 0.045
            a = np.linspace(0, 1.6 * math.pi, 9)
            horn = [c + r * nrm + r * (1 - 0.15 * ak) * (-nrm * math.cos(ak) + d0 * math.sin(ak))
                    + np.array([0, side * 0.045 * ak / a[-1], 0]) for ak in a]
            m.tube("head", "cuerno", horn, np.linspace(0.018, 0.006, 9), np.linspace(0.018, 0.006, 9),
                   lambda i, t, p: (min(1.0, i / 8.0 * 0.8), 0, 0), 6, ref=(0, 1, 0))
    joints = dict(pelvis=((-0.12, 0, 0.76 * W), (-0.30, 0, 0.82 * W)), spine_01=((-0.12, 0, 0.76 * W), (0.08, 0, 0.77 * W)),
                  spine_02=((0.08, 0, 0.77 * W), (0.24, 0, 0.80 * W)), neck_01=(tuple(base), tuple(mid)),
                  neck_02=(tuple(mid), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.31, 0, 0.90 * W), (-0.335, 0, 0.81 * W)), tail_02=((-0.335, 0, 0.81 * W), (-0.36, 0, 0.70 * W)))
    legr = {leg: [float(np.mean(r)) for r in (radii_f if leg[0] == "f" else radii_b)] for leg in LEGS}
    return m, joints, legs, legr, W


def build_goat(lod):
    W = 0.64
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.45, dark=0.6)
    xs = np.array([-0.34, -0.30, -0.18, 0.0, 0.16, 0.26, 0.32])
    top = np.array([0.90, 0.98, 0.98, 0.96, 0.99, 1.00, 0.92]) * W
    bot = np.array([0.72, 0.58, 0.52, 0.50, 0.52, 0.57, 0.66]) * W
    hw = np.array([0.07, 0.12, 0.15, 0.16, 0.15, 0.12, 0.08])
    m.tube("body", "pelo", [(x, 0, (t + b) / 2) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2,
           lambda i, t, p: cp(p, 0, 0.8 if math.sin(t) < -0.6 else 0.0), 14, square=2.2)
    legs = legs_generic(0.22, -0.24, 0.065, 0.70, 0.74, W, 0.05)
    radii_f = [(0.05, 0.06), (0.03, 0.035), (0.02, 0.022), (0.018, 0.019), (0.02, 0.022)]
    radii_b = [(0.06, 0.09), (0.035, 0.05), (0.02, 0.024), (0.018, 0.019), (0.02, 0.022)]
    add_legs(m, legs, radii_f, radii_b, cp, 8)
    m.tube("tail", "pelo", [(-0.33, 0, 0.93 * W), (-0.355, 0, 0.975 * W), (-0.38, 0, 1.02 * W)],
           np.array([0.02, 0.016, 0.012]), np.array([0.02, 0.016, 0.012]), (0.6, 0, 0), 5)
    base = np.array([0.27, 0, 0.88 * W])
    poll = np.array([0.38, 0, 1.16 * W])
    mid = 0.5 * (base + poll) + np.array([0.02, 0, 0.01])
    m.tube("neck", "pelo", [base, mid, poll], np.array([0.06, 0.045, 0.035]), np.array([0.09, 0.06, 0.045]),
           (0, 0, 0), 10)
    hd, up = head_dir(-50)
    L = 0.20
    hp = [poll + hd * L * t for t in (0.0, 0.4, 0.85, 1.0)]
    ring = [(0, 0, 0), (0, 0, 0), (0.4, 0, 0), (1.0, 0, 0)]
    m.tube("head", "pelo", hp, np.array([0.040, 0.035, 0.022, 0.014]), np.array([0.050, 0.042, 0.028, 0.016]),
           lambda i, t, p: ring[i], 10)
    m.ball("head", "mucosa", hp[-1], (0.01, 0.014, 0.01), (0, 0, 0), lat=4, lon=6)
    chin = poll + hd * L * 0.8 - up * 0.025
    m.tube("head", "pelo", [chin, chin - up * 0.04 - hd * 0.01, chin - up * 0.075 - hd * 0.015],
           np.array([0.012, 0.010, 0.004]), np.array([0.012, 0.010, 0.004]), (1.0, 0, 0), 5)
    for side in (-1, 1):
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.3 + up * 0.03 + np.array([0, side * 0.035, 0]), (0.008,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        m.tube("head", "pelo", [poll + np.array([0, side * 0.04, 0]), poll + np.array([0, side * 0.10, -0.02]) - hd * 0.01],
               np.array([0.02, 0.006]), np.array([0.008, 0.003]), (0, 0, 0), 6)
        b0 = poll + up * 0.035 + np.array([0, side * 0.025, 0]) + hd * 0.02
        horn = [b0 + (up * a + (-hd) * b + np.array([0, side * c, 0]))
                for a, b, c in ((0, 0, 0), (0.045, 0.02, 0.01), (0.07, 0.055, 0.02), (0.075, 0.095, 0.03), (0.06, 0.13, 0.035))]
        m.tube("head", "cuerno", horn, np.array([0.018, 0.015, 0.011, 0.007, 0.002]),
               np.array([0.022, 0.017, 0.012, 0.008, 0.002]), lambda i, t, p: (i / 4.0 * 0.8, 0, 0), 6, ref=(0, 1, 0))
    joints = dict(pelvis=((-0.12, 0, 0.78 * W), (-0.32, 0, 0.84 * W)), spine_01=((-0.12, 0, 0.78 * W), (0.10, 0, 0.78 * W)),
                  spine_02=((0.10, 0, 0.78 * W), (0.26, 0, 0.82 * W)), neck_01=(tuple(base), tuple(mid)),
                  neck_02=(tuple(mid), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.33, 0, 0.93 * W), (-0.355, 0, 0.975 * W)), tail_02=((-0.355, 0, 0.975 * W), (-0.385, 0, 1.03 * W)))
    legr = {leg: [float(np.mean(r)) for r in (radii_f if leg[0] == "f" else radii_b)] for leg in LEGS}
    return m, joints, legs, legr, W


def build_pig(lod):
    W = 0.58
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.40, dark=0.7)
    xs = np.array([-0.40, -0.36, -0.25, -0.08, 0.10, 0.24, 0.32])
    top = np.array([0.80, 0.88, 0.91, 0.95, 1.00, 1.00, 0.90]) * W
    bot = np.array([0.62, 0.52, 0.46, 0.44, 0.45, 0.50, 0.58]) * W
    hw = np.array([0.07, 0.13, 0.15, 0.155, 0.15, 0.13, 0.09])

    def bristle(i, t):
        return 1.0 + 0.05 * math.sin(9 * t + 1.3 + i * 2.1)

    m.tube("body", "pelo", [(x, 0, (t + b) / 2) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2,
           lambda i, t, p: cp(p, 0, 1.0 if math.sin(t) > 0.2 and (i + int(t * 3)) % 3 == 0 else 0.0), 16,
           square=2.3, wobble=bristle)
    if lod == 0:  # crest of long bristles along the spine, highest over the shoulders
        rng = np.random.default_rng(811)
        for k in range(22):
            x = -0.30 + k * 0.028 + rng.normal(0, 0.006)
            h = (0.02 + 0.035 * math.exp(-((x - 0.12) / 0.16) ** 2)) * rng.uniform(0.7, 1.2)
            zt = float(np.interp(x, xs, top))
            m.tube("body", "pelo", [(x, 0, zt - 0.01), (x - 0.025, rng.normal(0, 0.006), zt + h)],
                   np.array([0.008, 0.002]), np.array([0.016, 0.004]), (0.8, 0, 0), 4, ref=(1, 0, 0))
    legs = legs_generic(0.22, -0.27, 0.075, 0.62, 0.66, W, 0.04)
    radii_f = [(0.06, 0.07), (0.035, 0.04), (0.022, 0.026), (0.02, 0.022), (0.022, 0.026)]
    radii_b = [(0.07, 0.10), (0.04, 0.055), (0.022, 0.028), (0.02, 0.022), (0.022, 0.026)]
    add_legs(m, legs, radii_f, radii_b, cp, 8)
    m.tube("tail", "pelo", [(-0.39, 0, 0.80 * W), (-0.43, 0, 0.66 * W), (-0.43, 0, 0.52 * W)],
           np.array([0.014, 0.010, 0.008]), np.array([0.014, 0.010, 0.008]), (0.7, 0, 0), 5)
    m.ball("tail", "pelo", (-0.43, 0, 0.50 * W), (0.012, 0.012, 0.035 * W), (0.9, 0, 0), lat=4, lon=6)
    poll = np.array([0.36, 0, 0.84 * W])
    nb = np.array([0.24, 0, 0.76 * W])
    nm = np.array([0.31, 0, 0.81 * W])
    m.tube("neck", "pelo", [nb, nm, poll], np.array([0.12, 0.11, 0.095]), np.array([0.15, 0.14, 0.12]), (0, 0, 0), 12)
    hd, up = head_dir(-25)
    L = 0.29
    hp = [poll + hd * L * t for t in (0.0, 0.25, 0.55, 0.85, 1.0)]
    ring = [(0, 0, 0), (0, 0, 0), (0.2, 0, 0), (0.7, 0, 0), (0.8, 0, 0)]
    m.tube("head", "pelo", hp, np.array([0.10, 0.09, 0.065, 0.045, 0.042]), np.array([0.13, 0.11, 0.075, 0.05, 0.045]),
           lambda i, t, p: ring[i], 12, cap1=False)
    m.tube("head", "mucosa", [hp[-1] - hd * 0.004, hp[-1] + hd * 0.012], np.array([0.044, 0.042]),
           np.array([0.047, 0.045]), (0, 0, 1.0), 12)
    for side in (-1, 1):
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.3 + up * 0.05 + np.array([0, side * 0.06, 0]), (0.01,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        ear = [poll + up * 0.07 + np.array([0, side * 0.05, 0]), poll + up * 0.15 + np.array([-0.03, side * 0.08, 0])]
        m.tube("head", "pelo", ear, np.array([0.03, 0.004]), np.array([0.012, 0.003]), (0.8, 0, 0), 6)
    joints = dict(pelvis=((-0.16, 0, 0.72 * W), (-0.38, 0, 0.76 * W)), spine_01=((-0.16, 0, 0.72 * W), (0.08, 0, 0.74 * W)),
                  spine_02=((0.08, 0, 0.74 * W), (0.24, 0, 0.76 * W)), neck_01=(tuple(nb), tuple(nm)),
                  neck_02=(tuple(nm), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.39, 0, 0.80 * W), (-0.43, 0, 0.66 * W)), tail_02=((-0.43, 0, 0.66 * W), (-0.43, 0, 0.47 * W)))
    legr = {leg: [float(np.mean(r)) for r in (radii_f if leg[0] == "f" else radii_b)] for leg in LEGS}
    return m, joints, legs, legr, W


# Species: skeleton name -> builder, walk (cycle s, stride m), grazing verb, lying (s), rises in front first?
SPECIES = {
    "Vaca": dict(build=build_cow, walk=(1.15, 1.20), graze="Pastar", down=3.2, up=2.6, front_first=False,
                 what="vaca pequeña, 1,08 m a la cruz", consenso="alzada 101-116 cm (castros prerromanos del Noroeste)"),
    "Oveja": dict(build=build_sheep, walk=(0.80, 0.62), graze="Pastar", down=2.4, up=2.0, front_first=False,
                  what="oveja primitiva, 0,50 m a la cruz", consenso="alzada 45-60 cm; ovejas mochas (La Campa Torres, Asturias)"),
    "Cabra": dict(build=build_goat, walk=(0.80, 0.72), graze="Pastar", down=2.4, up=2.0, front_first=False,
                  what="cabra de monte, 0,64 m a la cruz", consenso="alzada 64 cm (un hueso de un castro romanizado)"),
    "Cerdo": dict(build=build_pig, walk=(0.72, 0.52), graze="Hozar", down=2.6, up=2.2, front_first=True,
                  what="cerdo con aire de jabalí, 0,58 m a la cruz", consenso="ninguna medida: alzada y forma, reconstrucción"),
}
# Meshes: name -> (skeleton, builder kwargs, suggested scale in the game, what)
MESHES = [("SK_Vaca", "Vaca", {}, (0.95, 1.05), "vaca (con cuernos de lira)"),
          ("SK_Oveja", "Oveja", {}, (0.92, 1.08), "oveja (mocha)"),
          ("SK_Carnero", "Oveja", {"ram": True}, (1.04, 1.10), "carnero (cuernos enroscados; mismo esqueleto que la oveja)"),
          ("SK_Cabra", "Cabra", {}, (0.94, 1.05), "cabra (cuernos de cimitarra y barba)"),
          ("SK_Cerdo", "Cerdo", {}, (0.92, 1.06), "cerdo (cresta de cerdas)")]


def build_mesh(skel, lod, kw=None):
    return SPECIES[skel]["build"](lod, **(kw or {}))


# ------------------------------------------------------------------------------------------------ rig
def unit(v):
    v = np.asarray(v, float)
    n = np.linalg.norm(v)
    return v / n if n > 1e-12 else v


def rot_axis(axis, ang):
    x, y, z = unit(axis)
    c, s = math.cos(ang), math.sin(ang)
    C = 1 - c
    return np.array([[c + x * x * C, x * y * C - z * s, x * z * C + y * s],
                     [y * x * C + z * s, c + y * y * C, y * z * C - x * s],
                     [z * x * C - y * s, z * y * C + x * s, c + z * z * C]])


def Ry(a):  # positive: +X towards -Z (nose down)
    return rot_axis((0, 1, 0), a)


def Rz(a):
    return rot_axis((0, 0, 1), a)


def Rx(a):
    return rot_axis((1, 0, 0), a)


def rot_between(a, b):
    a, b = unit(a), unit(b)
    v = np.cross(a, b)
    c = float(np.dot(a, b))
    if np.linalg.norm(v) < 1e-9:
        if c > 0:
            return np.eye(3)
        return rot_axis(np.cross(a, (0, 1, 0)) if abs(a[1]) < 0.9 else np.cross(a, (1, 0, 0)), math.pi)
    return rot_axis(v, math.atan2(np.linalg.norm(v), c))


class Rig:
    """Rest skeleton (metres) and a pose solver: body, spine, neck, head and tail by angles; legs by world
    directions or by IK to a toe target."""

    def __init__(self, joints, legs, legr, W):
        self.W = W
        self.h, self.t = {}, {}
        self.h["root"], self.t["root"] = np.zeros(3), np.array([0.25 * W, 0, 0])
        for b in ("pelvis", "spine_01", "spine_02", "neck_01", "neck_02", "head", "tail_01", "tail_02"):
            self.h[b], self.t[b] = np.array(joints[b][0], float), np.array(joints[b][1], float)
        self.legs = legs
        self.legr = legr
        for leg in LEGS:
            for k, seg in enumerate(SEGS):
                n = "%s_%s" % (leg, seg)
                self.h[n], self.t[n] = legs[leg][k].copy(), legs[leg][k + 1].copy()
        self.d = {b: unit(self.t[b] - self.h[b]) for b in BONE_NAMES}
        self.len = {b: float(np.linalg.norm(self.t[b] - self.h[b])) for b in BONE_NAMES}
        self.pivot = self.h["spine_01"].copy()

    def solve(self, P):
        """P: dict of pose parameters -> {bone: (G 3x3 world rotation from rest, H head position)}."""
        g = P.get
        out = {"root": (np.eye(3), np.zeros(3))}
        Rb = Rz(g("yaw", 0.0)) @ Ry(g("pitch", 0.0)) @ Rx(g("roll", 0.0))
        shift = np.array([g("dx", 0.0), 0.0, g("dz", 0.0)])
        out["pelvis"] = (Rb, self.pivot + Rb @ (self.h["pelvis"] - self.pivot) + shift)

        def child(b, R):
            Gp, Hp = out[PARENT[b]]
            out[b] = (Gp @ R, Hp + Gp @ (self.h[b] - self.h[PARENT[b]]))

        child("spine_01", Ry(g("sp1", 0.0)))
        child("spine_02", Ry(g("sp2", 0.0)))
        child("neck_01", Rz(0.5 * g("ny", 0.0)) @ Ry(g("n1", 0.0)))
        child("neck_02", Rz(0.5 * g("ny", 0.0)) @ Ry(g("n2", 0.0)))
        child("head", Rz(g("hy", 0.0)) @ Ry(g("hd", 0.0)) @ Rx(g("hr", 0.0)))
        child("tail_01", Rz(g("tsw", 0.0)) @ Ry(g("tl", 0.0)))
        child("tail_02", Rz(0.8 * g("tsw", 0.0)) @ Ry(0.5 * g("tl", 0.0)))
        dirs = g("dirs", {}) or {}
        ik = g("ik", {}) or {}
        for leg in LEGS:
            top = "%s_upper" % leg
            Gp, Hp = out[PARENT[top]]
            H = Hp + Gp @ (self.h[top] - self.h[PARENT[top]])
            if leg in dirs:
                ds = [unit(d) for d in dirs[leg]]
            else:
                toe, fc, fd = ik.get(leg, (self.legs[leg][4], 0.0, 0.0))
                ds = self.leg_ik(leg, H, np.asarray(toe, float), fc, fd, Rb)
            G = Gp
            for k, seg in enumerate(SEGS):
                b = "%s_%s" % (leg, seg)
                G = rot_between(G @ self.d[b], ds[k]) @ G
                out[b] = (G, H.copy())
                H = H + self.len[b] * ds[k]
        return out

    def leg_ik(self, leg, top, toe, fc, fd, Rb):
        """Leg as a pendulum swung to the toe, then upper and lower bent (2-bone IK) to keep the length."""
        names = ["%s_%s" % (leg, s) for s in SEGS]
        L = [self.len[n] for n in names]
        rest = self.legs[leg]
        v0, v1 = rest[4] - rest[0], toe - top
        th = math.atan2(v0[0], -v0[2]) - math.atan2(v1[0], -v1[2])   # swing about the lateral axis
        dC = Ry(th + fc) @ self.d[names[2]]
        dD = Ry(th + fd) @ self.d[names[3]]
        j2 = toe - L[3] * dD - L[2] * dC
        dv = j2 - top
        dist = float(np.linalg.norm(dv))
        dist_c = min(max(dist, abs(L[0] - L[1]) + 1e-4), L[0] + L[1] - 1e-4)
        u = dv / max(dist, 1e-9)
        n0 = Rb @ ((rest[1] - rest[0]) - np.dot(rest[1] - rest[0], unit(rest[2] - rest[0])) * unit(rest[2] - rest[0]))
        if np.linalg.norm(n0) < 1e-5:
            n0 = np.array([-1.0 if leg[0] == "f" else 1.0, 0, 0])
        n = unit(n0 - np.dot(n0, u) * u)
        ca = (L[0] ** 2 + dist_c ** 2 - L[1] ** 2) / (2 * L[0] * dist_c)
        a = math.acos(max(-1.0, min(1.0, ca)))
        j1 = top + L[0] * (math.cos(a) * u + math.sin(a) * n)
        j2c = top + u * dist_c
        return [unit(j1 - top), unit(j2c - j1), dC, dD]

    def points(self, sol):
        """Joint positions of the legs (with their radius) and the muzzle tip, from a solved pose."""
        pts = {}
        for leg in LEGS:
            row = []
            for k, seg in enumerate(SEGS):
                b = "%s_%s" % (leg, seg)
                G, H = sol[b]
                row.append((H, self.legr[leg][k]))
            G, H = sol["%s_hoof" % leg]
            row.append((H + self.len["%s_hoof" % leg] * (G @ self.d["%s_hoof" % leg]), 0.0))
            pts[leg] = row
        G, H = sol["head"]
        pts["muzzle"] = H + self.len["head"] * (G @ self.d["head"])
        return pts


# ------------------------------------------------------------------------------------- the animations
def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3 - 2 * x)


def mirror(dirs):
    return [np.array([d[0], -d[1], d[2]]) for d in dirs]


# World directions of the leg segments (upper, lower, cannon, hoof) for the left legs; right legs mirrored.
KNEEL_F = [(-0.15, 0.02, -0.99), (0.40, 0.02, -0.92), (-0.99, 0.03, -0.12), (-0.75, 0.0, -0.66)]
LIE_F = [(-0.55, 0.08, -0.83), (0.97, 0.05, -0.22), (-0.98, 0.06, -0.15), (-0.55, 0.02, -0.83)]
LIE_H = [(0.62, 0.22, -0.75), (-0.88, 0.10, -0.46), (0.97, 0.07, -0.12), (0.70, 0.02, -0.71)]
SIT_H = [(0.70, 0.12, -0.70), (-0.90, 0.10, -0.42), (0.98, 0.05, -0.10), (0.70, 0.0, -0.71)]


def leg_set(f_dirs, h_dirs, rig):
    out = {}
    for leg in LEGS:
        src = f_dirs if leg[0] == "f" else h_dirs
        d = [np.array(x, float) for x in src] if src is not None else [rig.d["%s_%s" % (leg, s)] for s in SEGS]
        out[leg] = d if leg[1] == "l" else mirror(d)
    return out


def blend_dirs(a, b, t):
    out = {}
    for leg in LEGS:
        row = []
        for da, db in zip(a[leg], b[leg]):
            da, db = unit(da), unit(db)
            ang = math.acos(max(-1.0, min(1.0, float(np.dot(da, db)))))
            if ang < 1e-6:
                row.append(db)
                continue
            row.append(unit(math.sin((1 - t) * ang) / math.sin(ang) * da + math.sin(t * ang) / math.sin(ang) * db)
                       if ang < math.pi - 1e-3 else unit((1 - t) * da + t * db))
        out[leg] = row
    return out


def ground(rig, P, iters=5):
    """Pitch and lower the body so the lowest point of the front legs and of the hind legs touch the ground."""
    P = dict(P)
    for _ in range(iters):
        sol = rig.solve(P)
        pts = rig.points(sol)
        clear = {}
        xs = {}
        for pair in ("f", "h"):
            best = None
            for leg in (pair + "l", pair + "r"):
                for H, r in pts[leg]:
                    c = H[2] - r * 0.85
                    if best is None or c < best:
                        best = c
            clear[pair] = best
            xs[pair] = sol["%sl_upper" % pair][1][0]
        span = xs["f"] - xs["h"]
        dp = (clear["f"] - clear["h"]) / span
        P["pitch"] = P.get("pitch", 0.0) + dp
        P["dz"] = P.get("dz", 0.0) - (clear["h"] + (xs["h"] - rig.pivot[0]) * dp)
    return P


def head_world_delta(rig, pig):
    """How much the head must turn (nose down) from its rest angle to graze at -85 degrees (-65 the pig)."""
    rest = math.degrees(math.atan2(rig.d["head"][2], rig.d["head"][0]))
    return math.radians(rest - (-65 if pig else -85))


def head_to_ground(rig, base, target_z, pig, split=(0.55, 0.45)):
    """Neck pitched down by k (split among neck_01 and neck_02) while the head keeps its grazing angle in the
    world, until the muzzle is at target_z."""
    hw = head_world_delta(rig, pig)
    lo, hi = 0.0, math.radians(150)
    for _ in range(30):
        k = 0.5 * (lo + hi)
        P = dict(base, n1=split[0] * k, n2=split[1] * k, hd=hw - k)
        z = rig.points(rig.solve(P))["muzzle"][2]
        if z > target_z:
            lo = k
        else:
            hi = k
    return k, hw


def anim_frames(skel, rig, name):
    """List of pose dicts at 30 fps and whether the animation loops."""
    sp = SPECIES[skel]
    W = rig.W
    frames = []
    if name == "Estar":
        T = 4.0
        n = int(T * FPS)
        for f in range(n + 1):
            a = 2 * math.pi * f / n
            frames.append(dict(roll=math.radians(0.8) * math.sin(a), dz=-0.004 * W * (1 - math.cos(2 * a)),
                               sp1=math.radians(0.6) * math.sin(2 * a), n1=math.radians(3) * math.sin(a + 0.6),
                               ny=math.radians(14) * math.sin(a), hy=math.radians(6) * math.sin(a - 0.4),
                               hd=math.radians(2) * math.sin(3 * a), tsw=math.radians(14) * math.sin(3 * a),
                               tl=math.radians(3) * (1 + math.sin(3 * a))))
        return frames, True, None
    if name == "Andar":
        T, S = sp["walk"]
        n = int(round(T * FPS))
        beta = 0.62
        phase = {"hl": 0.0, "fl": 0.25, "hr": 0.5, "fr": 0.75}
        lift = 0.10 * W
        for f in range(n + 1):
            t = f / n
            ik = {}
            for leg in LEGS:
                p = (t + phase[leg]) % 1.0
                x0 = rig.legs[leg][4].copy()
                if p < beta:
                    dx, z, fl = S * beta * (0.5 - p / beta), 0.0, 0.0
                else:
                    q = (p - beta) / (1 - beta)
                    dx = S * beta * (-0.5 + smooth(q))
                    z = lift * math.sin(math.pi * q)
                    fl = math.sin(math.pi * q)
                front = leg[0] == "f"
                ik[leg] = (x0 + np.array([dx, 0, z]), math.radians(55 if front else 30) * fl,
                           math.radians(75 if front else 45) * fl)
            a = 2 * math.pi * t
            frames.append(dict(ik=ik, dz=-0.03 * W - 0.012 * W * math.cos(2 * a), pitch=math.radians(0.8) * math.sin(2 * a),
                               roll=math.radians(1.6) * math.sin(a), n1=math.radians(4) * math.sin(2 * a - 0.5),
                               hd=math.radians(-3) * math.sin(2 * a - 0.5), tsw=math.radians(6) * math.sin(a),
                               tl=math.radians(4)))
        return frames, True, S / T
    if name in ("Pastar", "Hozar"):
        T = 4.0 if name == "Pastar" else 3.0
        n = int(T * FPS)
        pig = name == "Hozar"
        k, hw = head_to_ground(rig, dict(dz=-0.01 * W), -0.006 if pig else 0.018, pig)
        split = (0.55, 0.45)
        for f in range(n + 1):
            a = 2 * math.pi * f / n
            if pig:  # pushes with the snout: down and forward, three times a loop
                bite = math.radians(5) * max(0.0, math.sin(3 * a)) - math.radians(3)
                dx = 0.015 * W * math.sin(3 * a)
            else:   # bites, five a loop, with a slow sweep
                bite = math.radians(3.5) * (0.5 + 0.5 * math.sin(5 * a)) - math.radians(2.5)
                dx = 0.0
            frames.append(dict(dz=-0.01 * W, dx=dx, n1=split[0] * k, n2=split[1] * k - bite * 0.3,
                               hd=hw - k + bite, ny=math.radians(12) * math.sin(a), hy=math.radians(4) * math.sin(a + 1),
                               roll=math.radians(0.6) * math.sin(a), tsw=math.radians(12) * math.sin(2 * a + 0.4),
                               tl=math.radians(2)))
        return frames, True, None
    stand = leg_set(None, None, rig)
    lie = leg_set(LIE_F, LIE_H, rig)
    kneel = leg_set(KNEEL_F, None, rig)
    sit = leg_set(None, SIT_H, rig)
    lie_head = dict(n1=math.radians(8), n2=math.radians(-4), hd=math.radians(-6), ny=math.radians(16), roll=math.radians(5))
    if name == "Tumbado":
        T = 6.0
        n = int(T * FPS)
        base = ground(rig, dict(dirs=lie, roll=lie_head["roll"]))
        for f in range(n + 1):
            a = 2 * math.pi * f / n
            P = dict(base, n1=lie_head["n1"] + math.radians(2) * math.sin(a), n2=lie_head["n2"],
                     hd=lie_head["hd"] + math.radians(1.5) * math.sin(9 * a), hr=math.radians(1.5) * math.sin(9 * a),
                     ny=lie_head["ny"] + math.radians(14) * math.sin(a), sp1=math.radians(0.8) * math.sin(2 * a),
                     tsw=math.radians(6) * math.sin(2 * a), tl=math.radians(-6))
            frames.append(P)
        return frames, True, None
    # Tumbarse and Levantarse: keyframes of legs and head, the body found by ground() at every frame.
    if name == "Tumbarse":
        D = sp["down"]
        keys = [(0.0, stand, {}), (0.35, kneel, dict(n1=math.radians(22), hd=math.radians(6))),
                (0.72, lie, dict(n1=math.radians(14), roll=math.radians(3))), (1.0, lie, lie_head)]
    else:
        D = sp["up"]
        mid = sit if sp["front_first"] else kneel
        keys = [(0.0, lie, lie_head), (0.15, lie, dict(n1=math.radians(-4), ny=math.radians(4))),
                (0.55, mid, dict(n1=math.radians(-6) if sp["front_first"] else math.radians(18))), (1.0, stand, {})]
    n = int(round(D * FPS))
    for f in range(n + 1):
        t = f / n
        for j in range(len(keys) - 1):
            if keys[j][0] <= t <= keys[j + 1][0]:
                break
        t0, a, ha = keys[j]
        t1, b, hb = keys[j + 1]
        u = smooth((t - t0) / (t1 - t0))
        P = {"dirs": blend_dirs(a, b, u)}
        for key in ("n1", "n2", "hd", "ny", "roll"):
            P[key] = (1 - u) * ha.get(key, 0.0) + u * hb.get(key, 0.0)
        P["tl"] = math.radians(-6) * (t if name == "Tumbarse" else 1 - t)
        frames.append(ground(rig, P))
    return frames, False, None


ANIMS = ("Estar", "Andar", "PASTAR", "Tumbarse", "Tumbado", "Levantarse")


def anim_names(skel):
    return [SPECIES[skel]["graze"] if a == "PASTAR" else a for a in ANIMS]


# ---------------------------------------------------------------------------------------- skin and UVs
def seg_dist(p, a, b):
    ab = b - a
    t = np.clip(((p - a) @ ab) / max(float(ab @ ab), 1e-12), 0, 1)
    return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)


def skin_weights(v, part, rig):
    """{bone: (vertex ids, weights)}: inverse distance to the bone segments the part allows, best 3, normalised."""
    n = len(v)
    W = np.zeros((n, len(BONE_NAMES)))
    eps = 0.015 * rig.W
    for p in PARTS:
        idx = np.where(part == p)[0]
        if len(idx) == 0:
            continue
        for b in ALLOWED[p]:
            j = BONE_NAMES.index(b)
            d = seg_dist(v[idx], rig.h[b], rig.t[b])
            W[idx, j] = 1.0 / (d + eps) ** 5
    order = np.argsort(-W, axis=1)
    keep = np.zeros_like(W, dtype=bool)
    rows = np.arange(n)[:, None]
    keep[rows, order[:, :3]] = True
    W = np.where(keep, W, 0.0)
    W /= W.sum(axis=1, keepdims=True)
    W = np.where(W < 0.01, 0.0, W)
    W /= W.sum(axis=1, keepdims=True)
    out = {}
    for j, b in enumerate(BONE_NAMES):
        ids = np.where(W[:, j] > 0)[0]
        if len(ids):
            out[b] = (ids, W[ids, j])
    return out


def face_uvs(v, faces):
    lo, hi = v.min(axis=0), v.max(axis=0)
    uv0, uv1 = [], []
    for f in faces:
        p = v[f]
        nrm = np.cross(p[1] - p[0], p[2] - p[0])
        if len(f) > 3:
            nrm = nrm + np.cross(p[2] - p[0], p[3] - p[0])
        ax = int(np.argmax(np.abs(nrm)))
        a, b = [(1, 2), (0, 2), (0, 1)][ax]
        uv0.append([(float(q[a]), float(q[b])) for q in p])
        uv1.append([(float((q[0] - lo[0]) / (hi[0] - lo[0])), float(np.clip(q[2] / hi[2], 0, 1))) for q in p])
    return uv0, uv1


# -------------------------------------------------------------------------------------------- blender
def make_materials(coat=None, tag=""):
    """One material per slot, like M_Lethes_Animal in Unreal: mix(Color, ColorClaro, B) * (1 - 0.65 R), mud by G."""
    import bpy
    mats = {}
    for s, (_w, rgb, rough) in SLOTS.items():
        col, pale = (coat if coat and s in ("pelo", "lana") else FIXED.get(s, (rgb, rgb)))
        name = s + tag
        mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
        try:
            mat.use_nodes = True
        except Exception:  # noqa: BLE001
            pass
        nt = mat.node_tree
        for nd in list(nt.nodes):
            if nd.type not in ("BSDF_PRINCIPLED", "OUTPUT_MATERIAL"):
                nt.nodes.remove(nd)
        bsdf = nt.nodes.get("Principled BSDF")
        attr = nt.nodes.new("ShaderNodeAttribute")
        attr.attribute_name = "Canales"
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(attr.outputs["Color"], sep.inputs["Color"])
        light = nt.nodes.new("ShaderNodeMix")
        light.data_type = "RGBA"
        light.inputs[6].default_value = (*col, 1.0)
        light.inputs[7].default_value = (*pale, 1.0)
        nt.links.new(sep.outputs[2], light.inputs["Factor"])
        dk = nt.nodes.new("ShaderNodeMath")
        dk.operation = "MULTIPLY_ADD"
        dk.inputs[1].default_value = -0.65
        dk.inputs[2].default_value = 1.0
        nt.links.new(sep.outputs[0], dk.inputs[0])
        mul = nt.nodes.new("ShaderNodeMix")
        mul.data_type = "RGBA"
        mul.blend_type = "MULTIPLY"
        mul.inputs["Factor"].default_value = 1.0
        nt.links.new(light.outputs[2], mul.inputs[6])
        nt.links.new(dk.outputs[0], mul.inputs[7])
        mud = nt.nodes.new("ShaderNodeMix")
        mud.data_type = "RGBA"
        mud.inputs[7].default_value = (*MUD, 1.0)
        nt.links.new(sep.outputs[1], mud.inputs["Factor"])
        nt.links.new(mul.outputs[2], mud.inputs[6])
        nt.links.new(mud.outputs[2], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = rough
        if s in ("pelo", "lana"):
            try:
                bsdf.inputs["Sheen Weight"].default_value = 0.4
            except KeyError:
                pass
        mat.diffuse_color = (*col, 1.0)
        mats[s] = mat
    return mats


def make_armature(rig, name="Armature"):
    import bpy
    arm = bpy.data.armatures.new(name)
    ob = bpy.data.objects.new(name, arm)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    for b, parent in BONES:
        eb = arm.edit_bones.new(b)
        eb.head = tuple(rig.h[b] * 100)
        eb.tail = tuple(rig.t[b] * 100)
        eb.roll = 0.0
        eb.use_connect = False
        eb.use_deform = b != "root"
        if parent:
            eb.parent = arm.edit_bones[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    rest = {b.name: np.array(b.matrix_local) for b in arm.bones}
    return ob, rest


def make_mesh(name, m, rig, mats, arm_ob):
    import bpy
    v, faces, slots, part, ch = m.arrays()
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(p * 100) for p in v], [], [tuple(f) for f in faces])
    used = [s for s in SLOTS if s in set(slots)]
    for s in used:
        me.materials.append(mats[s])
    me.polygons.foreach_set("material_index", [used.index(s) for s in slots])
    uv0, uv1 = face_uvs(v, faces)
    for layer, data in (("UV_Metros", uv0), ("UV_Cuerpo", uv1)):
        uv = me.uv_layers.new(name=layer)
        uv.data.foreach_set("uv", [c for face in data for uvc in face for c in uvc])
    col = me.color_attributes.new("Canales", "FLOAT_COLOR", "POINT")
    col.data.foreach_set("color", [c for rgb in ch for c in (*rgb, 1.0)])
    me.validate(clean_customdata=False)
    me.shade_smooth()
    try:
        me.set_sharp_from_angle(angle=math.radians(50))
    except Exception:  # noqa: BLE001
        pass
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for b, (ids, w) in skin_weights(v, part, rig).items():
        vg = ob.vertex_groups.new(name=b)
        for i, wi in zip(ids.tolist(), w.tolist()):
            vg.add([i], wi, "REPLACE")
    ob.parent = arm_ob
    mod = ob.modifiers.new("Armature", "ARMATURE")
    mod.object = arm_ob
    return ob


def basis_of(rig, rest, sol):
    """Pose-bone matrix_basis (cm) of every bone from a solved pose."""
    P = {}
    for b in BONE_NAMES:
        G, H = sol[b]
        M = np.eye(4)
        M[:3, :3] = G @ rest[b][:3, :3]
        M[:3, 3] = H * 100
        P[b] = M
    out = {}
    for b in BONE_NAMES:
        p = PARENT[b]
        if p is None:
            out[b] = np.linalg.inv(rest[b]) @ P[b]
        else:
            out[b] = np.linalg.inv(np.linalg.inv(rest[p]) @ rest[b]) @ np.linalg.inv(P[p]) @ P[b]
    return out


def quat(Rm):
    from mathutils import Matrix
    return np.array(Matrix(Rm.tolist()).to_quaternion())


def set_pose(arm_ob, basis):
    for b in BONE_NAMES:
        pb = arm_ob.pose.bones[b]
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = tuple(quat(basis[b][:3, :3]))
        pb.location = tuple(basis[b][:3, 3])


def make_action(arm_ob, rig, rest, name, frames):
    """Keys on every frame (linear), quaternions kept on one hemisphere; location only where it moves."""
    import bpy
    act = bpy.data.actions.new(name)
    arm_ob.animation_data_create()
    arm_ob.animation_data.action = act
    if hasattr(arm_ob.animation_data, "action_slot") and arm_ob.animation_data.action_slot is None and len(act.slots):
        arm_ob.animation_data.action_slot = act.slots[0]
    series = {b: ([], []) for b in BONE_NAMES}
    for P in frames:
        bas = basis_of(rig, rest, rig.solve(P))
        for b in BONE_NAMES:
            q = quat(bas[b][:3, :3])
            qs = series[b][0]
            if qs and float(np.dot(qs[-1], q)) < 0:
                q = -q
            qs.append(q)
            series[b][1].append(bas[b][:3, 3].copy())
    moved = 0.0
    for b in BONE_NAMES:
        pb = arm_ob.pose.bones[b]
        pb.rotation_mode = "QUATERNION"
        locs = np.array(series[b][1])
        if b not in ("root", "pelvis"):
            moved = max(moved, float(np.abs(locs).max()))
        chans = [("rotation_quaternion", np.array(series[b][0]))]
        if b == "pelvis":
            chans.append(("location", locs))
        for path, arr in chans:
            for i in range(arr.shape[1]):
                dp = 'pose.bones["%s"].%s' % (b, path)
                fc = None
                if hasattr(act, "fcurve_ensure_for_datablock"):
                    fc = act.fcurve_ensure_for_datablock(arm_ob, dp, index=i, group_name=b)
                else:  # older Blender
                    fc = act.fcurves.new(dp, index=i, action_group=b)
                fc.keyframe_points.add(len(arr))
                co = np.empty(2 * len(arr))
                co[0::2] = np.arange(len(arr))
                co[1::2] = arr[:, i]
                fc.keyframe_points.foreach_set("co", co.tolist())
                fc.keyframe_points.foreach_set("interpolation", [1] * len(arr))  # LINEAR
                fc.update()
    if moved > 0.05:
        print("  aviso %s: un hueso que no es la pelvis se desplaza %.3f cm" % (name, moved))
    return act


def export(path, objs, anim):
    import bpy
    sc = bpy.context.scene
    for o in sc.objects:
        o.select_set(o in objs)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"ARMATURE", "MESH"} if not anim else {"ARMATURE"},
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS", global_scale=1.0, axis_forward="-Z", axis_up="Y",
        mesh_smooth_type="FACE", use_mesh_modifiers=False, add_leaf_bones=False, primary_bone_axis="Y",
        secondary_bone_axis="X", use_armature_deform_only=False, armature_nodetype="NULL", bake_anim=anim,
        bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True, bake_anim_step=1.0, bake_anim_simplify_factor=0.0,
        colors_type="LINEAR", use_tspace=False, path_mode="STRIP", embed_textures=False)


def scene_cm():
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    sc.unit_settings.scale_length = 0.01
    sc.render.fps = FPS
    return sc


def rig_of(skel):
    _m, joints, legs, legr, W = build_mesh(skel, 0)
    return Rig(joints, legs, legr, W)


def write_all():
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    manifest = {
        "que": "Ganado del castro para Unreal (U2-U3): vaca, oveja, carnero, cabra y cerdo con esqueleto propio y "
               "animaciones sencillas. Generado por tools/render/animales_juego.py.",
        "certeza": "reconstruccion; consenso solo en las alzadas de vaca, oveja y cabra y en las ovejas mochas",
        "fuentes": "docs/arte/biblia-visual.md 3.4; docs/historia/04-hierro-castreno/ganado-rebanos-y-manejo.md; "
                   "formas de tools/render/creatures.py (docs/arte/animales-300ac.jpg)",
        "tipo": "esqueletica",
        "unidades": "1 unidad = 1 cm (FBX UnitScaleFactor 1); Z arriba; el animal mira a +X (Blender +X = Unreal +X; "
                    "Unreal invierte la Y: caja_unreal_cm es la que debe dar la importacion); pivote en el suelo "
                    "entre las pezuñas; objeto de armadura «Armature» (Unreal lo quita) y hueso raíz «root».",
        "canales": {"UV_Metros": "UV0, proyección en caja en metros (textura de pelo o lana de 1 m)",
                    "UV_Cuerpo": "UV1: u a lo largo del cuerpo (0 cola, 1 hocico), v altura (0 suelo, 1 lo más alto)",
                    "Canales": "color de vértice lineal: R partes oscuras (patas, cara, punta del cuerno), G barro "
                               "salpicado en las patas, B partes claras (vientre, morro harinoso, cerdas grises), A = 1"},
        "material": "M_Lethes_Animal: mezcla(Color, ColorClaro, B) × (1 − 0,65 R), y barro por G. La capa va en el "
                    "material (MI_<Especie>_Capa<n>), no en la malla: una malla da todas las capas de «capas».",
        "slots": {s: w for s, (w, _c, _r) in SLOTS.items()},
        "fijos": {s: {"Color": list(c), "ColorClaro": list(p)} for s, (c, p) in FIXED.items()},
        "lod_pantalla": list(LOD_SCREEN),
        "fps": FPS,
        "sin": "Sin cencerros, marcas, crotales ni herraduras (biblia 3.4).",
        "esqueletos": [],
        "piezas": [],
    }
    for skel in SPECIES:
        sc = scene_cm()
        rig = rig_of(skel)
        mats = make_materials()
        arm_ob, rest = make_armature(rig)
        sk_entry = {"nombre": skel, "huesos": len(BONE_NAMES), "lista_huesos": BONE_NAMES,
                    "capas": [{"Color": list(c), "ColorClaro": list(p)} for c, p in COATS[skel]],
                    "que": SPECIES[skel]["what"], "consenso": SPECIES[skel]["consenso"], "animaciones": []}
        for mname, mskel, kw, scale, what in MESHES:
            if mskel != skel:
                continue
            entry = {"nombre": mname, "esqueleto": skel, "que": what, "escala_juego": list(scale), "lods": []}
            for lod in LODS:
                m = build_mesh(skel, lod, kw)[0]
                ob = make_mesh("%s_LOD%d" % (mname, lod), m, rig, mats, arm_ob)
                me = ob.data
                me.calc_loop_triangles()
                co = np.array([v.co[:] for v in me.vertices])
                lo, hi = co.min(axis=0), co.max(axis=0)
                fname = "%s_LOD%d.fbx" % (mname, lod)
                export(os.path.join(OUT_DIR, fname), [arm_ob, ob], anim=False)
                entry["lods"].append({
                    "archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
                    "slots": [mt.name for mt in me.materials],
                    "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]],
                    "caja_unreal_cm": [[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                                       [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)]]})
                bpy.data.objects.remove(ob)
            manifest["piezas"].append(entry)
            print("%-11s LOD0-2 %s triángulos" % (mname, [l["triangulos"] for l in entry["lods"]]))
        for an in anim_names(skel):
            frames, loop, speed = anim_frames(skel, rig, an)
            act = make_action(arm_ob, rig, rest, "A_%s_%s" % (skel, an), frames)
            sc.frame_start, sc.frame_end = 0, len(frames) - 1
            fname = "A_%s_%s.fbx" % (skel, an)
            export(os.path.join(OUT_DIR, fname), [arm_ob], anim=True)
            arm_ob.animation_data.action = None
            info = {"nombre": "A_%s_%s" % (skel, an), "archivo": fname, "fotogramas": len(frames),
                    "segundos": round((len(frames) - 1) / FPS, 4), "bucle": loop}
            if speed:
                info["velocidad_cm_s"] = round(speed * 100, 1)
            sk_entry["animaciones"].append(info)
            del act
        manifest["esqueletos"].append(sk_entry)
        print("%-6s animaciones: %s" % (skel, ", ".join("%s %.2f s" % (a["nombre"][2:], a["segundos"])
                                                          for a in sk_entry["animaciones"])))
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


# ------------------------------------------------------------------------------------- reading it back
KTIME = 46186158000


def fbx_summary(path):
    nodes = cj.fbx_nodes(path)
    out = {"unit": None, "verts": None, "polys": None, "limbs": 0, "clusters": 0, "stacks": 0, "stop": None,
           "start": None, "curves": 0}
    for name, props in nodes:
        if name.endswith("/GlobalSettings/Properties70/P") and props and props[0] == b"UnitScaleFactor":
            out["unit"] = props[-1]
        elif name.endswith("/Geometry/Vertices"):
            out["verts"] = props[0]
        elif name.endswith("/Geometry/PolygonVertexIndex"):
            out["polys"] = props[0]
        elif name == "/Objects/Model" and len(props) > 2 and props[2] == b"LimbNode":
            out["limbs"] += 1
        elif name == "/Objects/Deformer" and len(props) > 2 and props[2] == b"Cluster":
            out["clusters"] += 1
        elif name == "/Objects/AnimationStack":
            out["stacks"] += 1
        elif name == "/Objects/AnimationCurve":
            out["curves"] += 1
        elif name.endswith("/AnimationStack/Properties70/P") and props and props[0] in (b"LocalStop", b"LocalStart"):
            out["stop" if props[0] == b"LocalStop" else "start"] = props[-1]
    return out


def comprobar():
    with open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8") as f:
        man = json.load(f)
    bad = 0
    total = 0
    nb = len(BONE_NAMES)
    for p in man["piezas"]:
        tri = []
        for lod in p["lods"]:
            path = os.path.join(OUT_DIR, lod["archivo"])
            total += os.path.getsize(path)
            s = fbx_summary(path)
            v = s["verts"].reshape(-1, 3)
            lo, hi = v.min(axis=0), v.max(axis=0)
            polys = s["polys"]
            tris = len(polys) - 2 * int((polys < 0).sum())
            ok = (abs(s["unit"] - 1.0) < 1e-4 and np.allclose(lo, lod["caja_cm"][0], atol=0.5)
                  and np.allclose(hi, lod["caja_cm"][1], atol=0.5) and tris == lod["triangulos"]
                  and s["limbs"] == nb and 0 < s["clusters"] <= nb)
            if not ok:
                bad += 1
                print("MAL", lod["archivo"], s["unit"], lo.round(1), hi.round(1), tris, lod["triangulos"], "huesos",
                      s["limbs"], "grupos", s["clusters"])
            tri.append(tris)
        if not tri[0] > tri[1] > tri[2]:
            bad += 1
            print("MAL", p["nombre"], "los LOD no bajan:", tri)
        print("%-11s LOD0-2 %5d %5d %5d triángulos, %d huesos, caja %s cm" % (
            p["nombre"], *tri, nb, " x ".join("%.0f" % (b - a) for a, b in zip(*p["lods"][0]["caja_cm"]))))
    for sk in man["esqueletos"]:
        for a in sk["animaciones"]:
            path = os.path.join(OUT_DIR, a["archivo"])
            total += os.path.getsize(path)
            s = fbx_summary(path)
            secs = (s["stop"] - (s["start"] or 0)) / KTIME if s["stop"] is not None else -1
            ok = (abs(s["unit"] - 1.0) < 1e-4 and s["stacks"] == 1 and s["limbs"] == nb and s["curves"] > 0
                  and abs(secs - a["segundos"]) < 0.5 / FPS and s["verts"] is None)
            if not ok:
                bad += 1
                print("MAL", a["archivo"], s["unit"], s["stacks"], s["limbs"], s["curves"], secs, a["segundos"])
        print("%-6s %s" % (sk["nombre"], ", ".join("%s %.2f s%s" % (a["nombre"].split("_")[-1], a["segundos"],
                                                                    " (bucle)" if a["bucle"] else "")
                                                   for a in sk["animaciones"])))
    n = sum(len(p["lods"]) for p in man["piezas"]) + sum(len(s["animaciones"]) for s in man["esqueletos"])
    print("FBX: %d archivos, %.2f MB" % (n, total / 1e6))
    print("COMPROBAR:", "OK" if not bad else "%d problemas" % bad)
    return bad == 0


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    args = ap.parse_args(argv)
    if args.comprobar:
        sys.exit(0 if comprobar() else 1)
    if args.lamina:
        import animales_lamina
        animales_lamina.main(args)
    else:
        write_all()
        comprobar()
