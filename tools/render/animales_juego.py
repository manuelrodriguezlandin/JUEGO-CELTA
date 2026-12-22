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
LOD_SCREEN = (1.0, 0.12, 0.04)   # second pass: LOD1 still at 30 m from the management camera
LOD_SIDES = {0: 1.0, 1: 1.0, 2: 1.0}   # the builders give the sides of each LOD
LOD_BALL = {0: 1.0, 1: 0.7, 2: 0.5}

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
        k = LOD_BALL[self.lod]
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


def catmull(points, per):
    """Catmull-Rom through the rows of points (N, D), `per` samples per span, ends included."""
    P = np.asarray(points, float)
    if per <= 1 or len(P) < 3:
        return P
    ext = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]])
    out = []
    for i in range(1, len(ext) - 2):
        p0, p1, p2, p3 = ext[i - 1], ext[i], ext[i + 1], ext[i + 2]
        for k in range(per):
            t = k / per
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(P[-1])
    return np.array(out)


DENSE = {0: 3, 1: 2, 2: 1}


def barrel(m, xs, top, bot, hw, chan, sides, lod, square=2.3, wobble=None, slot="pelo"):
    """Body along X through the stations, resampled smooth (Catmull-Rom) by LOD."""
    S = catmull(np.stack([xs, top, bot, hw], axis=1), DENSE[lod])
    pts = [(x, 0, (t + b) / 2) for x, t, b, _w in S]
    m.tube("body", slot, pts, S[:, 3], (S[:, 1] - S[:, 2]) / 2, chan, sides, square=square, wobble=wobble)
    return S


def leg_path(J, stations):
    """Stations (segment, fraction, side radius, front radius) along the joints J0-J3 -> points and radii."""
    pts, ra, rb = [], [], []
    for seg, frac, a, b in stations:
        pts.append(J[seg] + (J[seg + 1] - J[seg]) * frac if frac > 0 else J[seg].copy())
        ra.append(a)
        rb.append(b)
    return pts, np.array(ra), np.array(rb)


def build_leg(m, leg, J, stations, chan, sides, hoof, lod):
    """Hair from the top to the fetlock, a slanted pastern, and a cloven hoof: two claws with a gap between
    them (hoof = (height, length, half-width of a claw)); dewclaws behind the fetlock on LOD0."""
    pts, ra, rb = leg_path(J, stations)
    m.tube(leg, "pelo", pts, ra, rb, lambda i, t, p: chan(p), sides, ref=(1, 0, 0), cap0=False)
    hh, hl, cw = hoof
    toe = J[4]
    coronet = np.array([toe[0] - hl * 0.8, toe[1], hh])
    m.tube(leg, "pelo", [J[3], 0.5 * (J[3] + coronet), coronet],
           np.array([ra[-1], ra[-1] * 0.85, cw * 1.55]), np.array([rb[-1], rb[-1] * 0.85, hl * 0.34]),
           lambda i, t, p: chan(p), sides, ref=(1, 0, 0))
    for s in (-1, 1):
        heel = np.array([coronet[0] - hl * 0.15, toe[1] + s * cw * 1.05, hh * 0.95])
        mid = np.array([toe[0] - hl * 0.45, toe[1] + s * cw * 1.0, hh * 0.5])
        tip = np.array([toe[0], toe[1] + s * cw * 0.65, hh * 0.12])
        m.tube(leg, "pezuna", [heel, mid, tip], np.array([cw * 0.85, cw * 0.8, cw * 0.3]),
               np.array([hl * 0.32, hl * 0.26, hl * 0.07]), lambda i, t, p: (0.0, 0.6, 0.0), max(6, sides - 2))
        if lod == 0:
            m.ball(leg, "pezuna", J[3] + np.array([-rb[-1] * 0.9, s * cw * 0.9, -hh * 0.2]), (hl * 0.12, cw * 0.5, hh * 0.25),
                   (0.0, 0.5, 0.0), lat=3, lon=6)


def head_dir(deg):
    a = math.radians(deg)
    return np.array([math.cos(a), 0, math.sin(a)]), np.array([-math.sin(a), 0, math.cos(a)])


def head_loft(m, poll, hd, L, ts, ra, rb, chan, sides, slot="pelo", cap1=True):
    pts = [poll + hd * L * t for t in ts]
    m.tube("head", slot, pts, np.array(ra), np.array(rb), chan, sides, cap1=cap1)
    return pts


def leaf(m, part, base, tip, width, thick, chan, sides, ref=(0, 0, 1)):
    """A flat ear: tube from base to tip, wide on its side axis and thin on `ref`."""
    mid = 0.5 * (np.asarray(base) + np.asarray(tip))
    m.tube(part, "pelo", [base, mid, tip], np.array([width * 0.6, width, width * 0.25]),
           np.array([thick, thick, thick * 0.6]), chan, max(6, sides), ref=ref)


def legr_of(stations):
    """Mean radius at the joints J0-J3 (for the ground contact of the lying poses) and 0 at the toe."""
    out = []
    for j in range(4):
        r = [0.5 * (a + b) for s, f, a, b in stations if s == j and f == 0]
        r = r or [0.5 * (a + b) for s, f, a, b in stations if s == j - 1 and f == 0]
        out.append(r[0] if r else 0.03)
    return out


# ------------------------------------------------------------------------------------------- the four
def build_cow(lod):
    """Small cow, 1.08 m at the withers (second pass, 21-12): deep ribs and belly, square rump, short broad
    head with a wide mealy muzzle, short lyre horns, ears, dewlap, udder, tail with a switch, ruminant legs
    with the knee, the hock, a slanted pastern and a cloven hoof."""
    W = 1.08
    m = AnimalMesh(lod)
    cp = chan_pos(W)
    sides = (32, 20, 12)[lod]

    def hide(p, b=0.0):
        r = float(np.clip((p[0] - 0.25) / 0.4, 0, 0.6)) * 0.55     # darker forequarters (aurochs-like coats)
        return cp(p, r, b)

    xs = np.array([-0.69, -0.63, -0.52, -0.38, -0.16, 0.08, 0.28, 0.44, 0.56, 0.66])
    top = np.array([0.92, 0.99, 1.01, 0.99, 0.97, 0.98, 1.00, 1.01, 0.97, 0.87]) * W
    bot = np.array([0.80, 0.63, 0.52, 0.47, 0.44, 0.43, 0.46, 0.50, 0.55, 0.62]) * W
    hw = np.array([0.08, 0.17, 0.23, 0.27, 0.31, 0.31, 0.27, 0.22, 0.17, 0.12])
    barrel(m, xs, top, bot, hw, lambda i, t, p: hide(p), sides, lod, square=2.4)
    if lod < 2:   # udder with four teats (B: lighter, the mealy colour of the coat)
        m.ball("body", "pelo", (-0.37, 0, 0.465 * W), (0.12, 0.10, 0.07 * W), lambda p: hide(p, 0.9), lat=6, lon=12)
        if lod == 0:
            for dx in (-0.04, 0.04):
                for dy in (-0.04, 0.04):
                    c = np.array([-0.37 + dx, dy, 0.43 * W])
                    m.tube("body", "pelo", [c, c + (0, 0, -0.055)], np.array([0.014, 0.008]),
                           np.array([0.014, 0.008]), (0, 0, 0.9), 6)
    legs, st = {}, {}
    for leg in LEGS:
        y = (0.13 if leg[1] == "l" else -0.13) if leg[0] == "f" else (0.15 if leg[1] == "l" else -0.15)
        if leg[0] == "f":
            legs[leg] = np.array([(0.42, y, 0.66 * W), (0.37, y, 0.47 * W), (0.40, y * 0.97, 0.25 * W),
                                  (0.40, y * 0.97, 0.10 * W), (0.52, y * 0.97, 0.0)])
            st[leg] = [(0, 0, 0.10, 0.15), (0, 0.5, 0.095, 0.14), (1, 0, 0.075, 0.10), (1, 0.3, 0.068, 0.085),
                       (1, 0.8, 0.046, 0.054), (2, 0, 0.05, 0.06), (2, 0.5, 0.035, 0.041), (3, 0, 0.042, 0.05)]
        else:
            legs[leg] = np.array([(-0.42, y, 0.78 * W), (-0.30, y, 0.52 * W), (-0.50, y * 0.92, 0.32 * W),
                                  (-0.49, y * 0.88, 0.10 * W), (-0.37, y * 0.88, 0.0)])
            st[leg] = [(0, 0, 0.13, 0.22), (0, 0.5, 0.115, 0.19), (1, 0, 0.085, 0.14), (1, 0.4, 0.06, 0.10),
                       (1, 0.85, 0.04, 0.06), (2, 0, 0.045, 0.07), (2, 0.5, 0.034, 0.045), (3, 0, 0.04, 0.05)]
        build_leg(m, leg, legs[leg], st[leg], cp, (14, 10, 6)[lod], (0.055, 0.095, 0.026), lod)
        if lod < 2 and leg[0] == "h":   # point of the hock
            m.ball(leg, "pelo", legs[leg][2] + (-0.045, 0, 0.02), (0.035, 0.03, 0.04), lambda p: cp(p), lat=4, lon=8)
    tail = [(-0.675, 0, 0.90 * W), (-0.715, 0, 0.84 * W), (-0.735, 0, 0.65 * W), (-0.73, 0, 0.42 * W)]
    m.tube("tail", "pelo", tail, np.array([0.034, 0.026, 0.019, 0.016]), np.array([0.034, 0.026, 0.019, 0.016]),
           lambda i, t, p: hide(p), (8, 6, 5)[lod], ref=(1, 0, 0))
    rng = np.random.default_rng(3101)
    for k in range((6, 3, 1)[lod]):   # the switch: a tuft of long dark hair
        c = np.array([-0.73 + rng.normal(0, 0.012), rng.normal(0, 0.012), 0.30 * W + rng.normal(0, 0.02)])
        m.ball("tail", "pelo", c, (0.028, 0.028, 0.12 * W), (0.95, 0.25, 0.0), lat=5, lon=8)
    poll = np.array([0.84, 0, 1.00 * W])
    neck = catmull([(0.47, 0, 0.80 * W), (0.62, 0, 0.88 * W), (0.74, 0, 0.94 * W), tuple(poll + (-0.04, 0, -0.03 * W))],
                   DENSE[lod])
    nr = catmull(np.array([[0.17, 0.27], [0.15, 0.22], [0.12, 0.17], [0.10, 0.13]]), DENSE[lod])
    m.tube("neck", "pelo", neck, nr[:, 0], nr[:, 1] * W, lambda i, t, p: hide(p), (24, 16, 10)[lod])
    hd, up = head_dir(-62)
    L = 0.37
    ts = (0.0, 0.15, 0.35, 0.6, 0.82, 0.95, 1.0)
    ring = [(0.5, 0, 0), (0.5, 0, 0), (0.55, 0, 0), (0.65, 0, 0), (0.3, 0, 0.9), (0.2, 0, 1.0), (0.5, 0, 0.6)]
    hp = head_loft(m, poll, hd, L, ts, (0.095, 0.105, 0.095, 0.074, 0.074, 0.08, 0.062),
                   (0.10, 0.112, 0.105, 0.084, 0.075, 0.07, 0.05), lambda i, t, p: ring[i], (24, 16, 10)[lod], cap1=False)
    m.ball("head", "mucosa", hp[-1] - hd * 0.006, (0.06, 0.075, 0.05), (0, 0, 0), lat=5, lon=12)   # broad moist nose
    m.ball("head", "pelo", poll + hd * L * 0.4 - up * 0.07, (0.07, 0.08, 0.06), (0.55, 0, 0), lat=5, lon=10)  # cheeks
    # dewlap: a deep thin fold from under the jaw to the brisket
    dew = [poll + hd * L * 0.3 - up * 0.09, np.array([0.74, 0, 0.68 * W]), np.array([0.62, 0, 0.55 * W]),
           np.array([0.52, 0, 0.47 * W])]
    m.tube("neck", "pelo", dew, np.array([0.025, 0.035, 0.035, 0.03]), np.array([0.04, 0.09, 0.08, 0.04]),
           lambda i, t, p: hide(p), (10, 8, 6)[lod])
    for side in (-1, 1):
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.25 + np.array([0, side * 0.1, 0]) + up * 0.03, (0.022, 0.016, 0.022),
                   (0, 0, 0), lat=4, lon=6)
        leaf(m, "head", poll + np.array([-0.01, side * 0.09, -0.02]), poll + np.array([-0.04, side * 0.25, -0.07]),
             0.05, 0.012, lambda i, t, p: (0.55, 0, 0), (10, 8, 6)[lod])
        b0 = poll + np.array([0, side * 0.075, 0.04])
        horn = [b0 + np.array([fx, side * fy, fz]) for fx, fy, fz in
                ((0, 0, 0), (0.0, 0.07, 0.025), (0.02, 0.13, 0.07), (0.04, 0.165, 0.13), (0.035, 0.17, 0.19), (0.01, 0.19, 0.23))]
        rr = np.array([0.036, 0.030, 0.024, 0.018, 0.011, 0.004])
        m.tube("head", "cuerno", catmull(horn, DENSE[lod]), catmull(rr[:, None], DENSE[lod])[:, 0],
               catmull(rr[:, None], DENSE[lod])[:, 0], lambda i, t, p: (float(np.clip((p[2] - b0[2]) / 0.23, 0, 1)) ** 2, 0, 0),
               (10, 8, 6)[lod], ref=(1, 0, 0))
    joints = dict(pelvis=((-0.22, 0, 0.80 * W), (-0.62, 0, 0.86 * W)), spine_01=((-0.22, 0, 0.80 * W), (0.15, 0, 0.80 * W)),
                  spine_02=((0.15, 0, 0.80 * W), (0.47, 0, 0.82 * W)), neck_01=((0.47, 0, 0.82 * W), (0.68, 0, 0.92 * W)),
                  neck_02=((0.68, 0, 0.92 * W), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.675, 0, 0.90 * W), (-0.735, 0, 0.65 * W)), tail_02=((-0.735, 0, 0.65 * W), (-0.73, 0, 0.16 * W)))
    return m, joints, legs, {leg: legr_of(st[leg]) for leg in LEGS}, W


def fleece_wobble(seed, amp):
    ph = np.random.default_rng(seed).uniform(0, 6.28, 6)

    def f(i, t):
        return 1.0 + amp * (0.45 * math.sin(5 * t + ph[0] + i * 1.3) + 0.3 * math.sin(9 * t + ph[1] - i * 2.1)
                            + 0.25 * math.sin(14 * t + ph[2] + i * 3.7) * math.sin(i * 0.9 + ph[3]))
    return f


def build_sheep(lod, ram=False):
    """Primitive sheep, 0.50 m at the withers: a lumpy fleece that hangs below the belly line, thin dark legs with
    knee, hock and cloven hooves, a narrow face with a Roman nose, ears out sideways; the ram with curled horns."""
    W = 0.50
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.55, dark=0.9)
    xs = np.array([-0.33, -0.29, -0.20, -0.08, 0.05, 0.17, 0.26, 0.32])
    top = np.array([0.92, 1.04, 1.09, 1.09, 1.08, 1.07, 1.03, 0.93]) * W
    bot = np.array([0.70, 0.52, 0.44, 0.41, 0.41, 0.44, 0.52, 0.66]) * W
    hw = np.array([0.09, 0.17, 0.215, 0.225, 0.225, 0.205, 0.165, 0.10])
    barrel(m, xs, top, bot, hw, lambda i, t, p: (0, 0, 0.45 if math.sin(t) < -0.75 else 0.0), (36, 22, 12)[lod], lod,
           square=2.1, wobble=fleece_wobble(611, (0.09, 0.07, 0.04)[lod]), slot="lana")
    legs, st = {}, {}
    for leg in LEGS:
        y = 0.075 if leg[1] == "l" else -0.075
        if leg[0] == "f":
            legs[leg] = np.array([(0.20, y, 0.60 * W), (0.17, y, 0.44 * W), (0.20, y, 0.24 * W),
                                  (0.205, y, 0.085 * W), (0.25, y, 0.0)])
            st[leg] = [(0, 0, 0.045, 0.05), (0, 0.5, 0.04, 0.045), (1, 0, 0.028, 0.032), (1, 0.4, 0.022, 0.026),
                       (1, 0.85, 0.016, 0.019), (2, 0, 0.019, 0.021), (2, 0.5, 0.013, 0.015), (3, 0, 0.016, 0.018)]
        else:
            legs[leg] = np.array([(-0.21, y, 0.66 * W), (-0.15, y, 0.48 * W), (-0.25, y, 0.30 * W),
                                  (-0.235, y, 0.085 * W), (-0.19, y, 0.0)])
            st[leg] = [(0, 0, 0.05, 0.07), (0, 0.5, 0.045, 0.06), (1, 0, 0.03, 0.04), (1, 0.4, 0.022, 0.03),
                       (1, 0.85, 0.015, 0.02), (2, 0, 0.017, 0.024), (2, 0.5, 0.012, 0.015), (3, 0, 0.015, 0.017)]
        build_leg(m, leg, legs[leg], st[leg], cp, (10, 8, 6)[lod], (0.026, 0.045, 0.011), lod)
    m.tube("tail", "lana", [(-0.31, 0, 0.90 * W), (-0.335, 0, 0.81 * W), (-0.36, 0, 0.70 * W)],
           np.array([0.04, 0.032, 0.022]), np.array([0.04, 0.032, 0.022]), (0, 0, 0), (8, 6, 5)[lod])
    base = np.array([0.24, 0, 0.84 * W])
    poll = np.array([0.37, 0, 1.10 * W])
    mid = 0.5 * (base + poll) + np.array([0.02, 0, 0.02])
    m.tube("neck", "lana", [base, mid, poll], np.array([0.09, 0.07, 0.048]), np.array([0.105, 0.08, 0.052]),
           (0, 0, 0), (16, 12, 8)[lod], wobble=fleece_wobble(612, (0.07, 0.05, 0.0)[lod]))
    m.ball("neck", "lana", poll + (-0.01, 0, 0.012), (0.05, 0.055, 0.04), (0, 0, 0), lat=5, lon=10)   # wool cap
    hd, up = head_dir(-55)
    L = 0.16
    ring = [(0.45, 0, 0), (0.45, 0, 0), (0.5, 0, 0), (0.35, 0, 0.4), (1.0, 0, 0)]
    hp = head_loft(m, poll, hd, L, (0.0, 0.2, 0.5, 0.82, 1.0), (0.042, 0.044, 0.034, 0.026, 0.016),
                   (0.05, 0.054, 0.044, 0.033, 0.018), lambda i, t, p: ring[i], (16, 12, 8)[lod])
    m.ball("head", "mucosa", hp[-1], (0.012, 0.017, 0.012), (0, 0, 0), lat=4, lon=6)
    for side in (-1, 1):
        leaf(m, "head", poll + np.array([-0.005, side * 0.04, 0.0]), poll + np.array([-0.02, side * 0.12, -0.015]),
             0.022, 0.006, lambda i, t, p: (0.45, 0, 0), (8, 6, 6)[lod])
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.3 + np.array([0, side * 0.037, 0.015]), (0.008,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        if ram:
            c = poll + np.array([-0.01, side * 0.045, 0.03])
            d0 = np.array([-0.5, 0, 0.85])
            nrm = np.array([-0.85, 0, -0.5])
            r = 0.05
            a = np.linspace(0, 1.65 * math.pi, (13, 9, 7)[lod])
            horn = [c + r * nrm + r * (1 - 0.15 * ak) * (-nrm * math.cos(ak) + d0 * math.sin(ak))
                    + np.array([0, side * 0.05 * ak / a[-1], 0]) for ak in a]
            rr = np.linspace(0.022, 0.007, len(a))
            m.tube("head", "cuerno", horn, rr, rr, lambda i, t, p: (min(1.0, i / len(a) * 0.8), 0, 0),
                   (8, 6, 5)[lod], ref=(0, 1, 0))
    joints = dict(pelvis=((-0.12, 0, 0.76 * W), (-0.30, 0, 0.82 * W)), spine_01=((-0.12, 0, 0.76 * W), (0.08, 0, 0.77 * W)),
                  spine_02=((0.08, 0, 0.77 * W), (0.24, 0, 0.80 * W)), neck_01=(tuple(base), tuple(mid)),
                  neck_02=(tuple(mid), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.31, 0, 0.90 * W), (-0.335, 0, 0.81 * W)), tail_02=((-0.335, 0, 0.81 * W), (-0.36, 0, 0.68 * W)))
    return m, joints, legs, {leg: legr_of(st[leg]) for leg in LEGS}, W


def build_goat(lod):
    """Rustic hill goat, 0.64 m at the withers: lean, straight back with the hip bones showing, tail held up,
    long ears out sideways, beard, scimitar horns, legs with knee, hock and cloven hooves."""
    W = 0.64
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.45, dark=0.6)
    xs = np.array([-0.35, -0.31, -0.22, -0.08, 0.06, 0.18, 0.27, 0.33])
    top = np.array([0.92, 0.99, 1.00, 0.97, 0.97, 1.00, 1.01, 0.93]) * W
    bot = np.array([0.75, 0.60, 0.52, 0.49, 0.48, 0.52, 0.58, 0.66]) * W
    hw = np.array([0.07, 0.12, 0.15, 0.165, 0.165, 0.15, 0.12, 0.08])
    barrel(m, xs, top, bot, hw, lambda i, t, p: cp(p, 0, 0.8 if math.sin(t) < -0.6 else 0.0), (28, 18, 12)[lod], lod,
           square=2.2)
    legs, st = {}, {}
    for leg in LEGS:
        y = 0.065 if leg[1] == "l" else -0.065
        if leg[0] == "f":
            legs[leg] = np.array([(0.22, y, 0.70 * W), (0.19, y, 0.50 * W), (0.22, y, 0.26 * W),
                                  (0.225, y, 0.085 * W), (0.27, y, 0.0)])
            st[leg] = [(0, 0, 0.05, 0.06), (0, 0.5, 0.045, 0.055), (1, 0, 0.032, 0.038), (1, 0.4, 0.026, 0.03),
                       (1, 0.85, 0.018, 0.021), (2, 0, 0.021, 0.024), (2, 0.5, 0.015, 0.017), (3, 0, 0.018, 0.02)]
        else:
            legs[leg] = np.array([(-0.24, y, 0.76 * W), (-0.17, y, 0.54 * W), (-0.29, y, 0.32 * W),
                                  (-0.275, y, 0.085 * W), (-0.23, y, 0.0)])
            st[leg] = [(0, 0, 0.06, 0.09), (0, 0.5, 0.05, 0.075), (1, 0, 0.035, 0.05), (1, 0.4, 0.026, 0.036),
                       (1, 0.85, 0.017, 0.022), (2, 0, 0.019, 0.027), (2, 0.5, 0.014, 0.017), (3, 0, 0.017, 0.019)]
        build_leg(m, leg, legs[leg], st[leg], cp, (10, 8, 6)[lod], (0.03, 0.05, 0.012), lod)
    m.tube("tail", "pelo", [(-0.33, 0, 0.93 * W), (-0.355, 0, 0.975 * W), (-0.38, 0, 1.02 * W)],
           np.array([0.022, 0.018, 0.012]), np.array([0.022, 0.018, 0.012]), (0.6, 0, 0), (6, 5, 4)[lod])
    base = np.array([0.27, 0, 0.88 * W])
    poll = np.array([0.38, 0, 1.16 * W])
    mid = 0.5 * (base + poll) + np.array([0.02, 0, 0.01])
    m.tube("neck", "pelo", [base, mid, poll], np.array([0.065, 0.048, 0.037]), np.array([0.095, 0.065, 0.047]),
           (0, 0, 0), (16, 12, 8)[lod])
    hd, up = head_dir(-50)
    L = 0.20
    ring = [(0, 0, 0), (0, 0, 0), (0.15, 0, 0), (0.45, 0, 0), (1.0, 0, 0)]
    hp = head_loft(m, poll, hd, L, (0.0, 0.25, 0.55, 0.85, 1.0), (0.042, 0.04, 0.03, 0.022, 0.014),
                   (0.052, 0.048, 0.036, 0.027, 0.016), lambda i, t, p: ring[i], (16, 12, 8)[lod])
    m.ball("head", "mucosa", hp[-1], (0.01, 0.014, 0.01), (0, 0, 0), lat=4, lon=6)
    chin = poll + hd * L * 0.8 - up * 0.025
    m.tube("head", "pelo", [chin, chin - up * 0.045 - hd * 0.01, chin - up * 0.085 - hd * 0.02],
           np.array([0.014, 0.011, 0.004]), np.array([0.014, 0.011, 0.004]), (1.0, 0, 0), (6, 5, 4)[lod])
    for side in (-1, 1):
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.3 + up * 0.03 + np.array([0, side * 0.037, 0]), (0.008,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        leaf(m, "head", poll + np.array([0, side * 0.04, -0.005]), poll + np.array([-0.02, side * 0.15, -0.04]),
             0.028, 0.006, lambda i, t, p: (0.1, 0, 0), (8, 6, 6)[lod])
        b0 = poll + up * 0.035 + np.array([0, side * 0.025, 0]) + hd * 0.02
        horn = [b0 + (up * a + (-hd) * b + np.array([0, side * c, 0]))
                for a, b, c in ((0, 0, 0), (0.045, 0.02, 0.01), (0.075, 0.055, 0.02), (0.085, 0.10, 0.032),
                                (0.07, 0.145, 0.04))]
        rr = np.array([0.022, 0.018, 0.013, 0.008, 0.002])
        m.tube("head", "cuerno", catmull(horn, DENSE[lod]), catmull(rr[:, None], DENSE[lod])[:, 0],
               catmull(rr[:, None] * 1.2, DENSE[lod])[:, 0], lambda i, t, p: (0.4, 0, 0), (8, 6, 5)[lod], ref=(0, 1, 0))
    joints = dict(pelvis=((-0.12, 0, 0.78 * W), (-0.32, 0, 0.84 * W)), spine_01=((-0.12, 0, 0.78 * W), (0.10, 0, 0.78 * W)),
                  spine_02=((0.10, 0, 0.78 * W), (0.26, 0, 0.82 * W)), neck_01=(tuple(base), tuple(mid)),
                  neck_02=(tuple(mid), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.33, 0, 0.93 * W), (-0.355, 0, 0.975 * W)), tail_02=((-0.355, 0, 0.975 * W), (-0.385, 0, 1.03 * W)))
    return m, joints, legs, {leg: legr_of(st[leg]) for leg in LEGS}, W


def build_pig(lod):
    """Iron Age pig like a wild boar, 0.58 m at the withers (reconstruction): high withers with a mane of
    bristles, the back falling to a narrow rump, a long wedge head with the snout disc, ears half up, legs with
    knee and hock and cloven trotters on all four feet."""
    W = 0.58
    m = AnimalMesh(lod)
    cp = chan_pos(W, dark_below=0.40, dark=0.7)
    xs = np.array([-0.42, -0.38, -0.28, -0.12, 0.04, 0.16, 0.26, 0.33])
    top = np.array([0.78, 0.86, 0.89, 0.92, 0.98, 1.02, 1.01, 0.92]) * W
    bot = np.array([0.60, 0.50, 0.45, 0.43, 0.43, 0.45, 0.50, 0.58]) * W
    hw = np.array([0.07, 0.12, 0.14, 0.15, 0.155, 0.15, 0.13, 0.10])

    def bristle(i, t):
        return 1.0 + 0.04 * math.sin(9 * t + 1.3 + i * 2.1)

    S = barrel(m, xs, top, bot, hw, lambda i, t, p: cp(p, 0, 1.0 if math.sin(t) > 0.3 and (i + int(t * 3)) % 3 == 0 else 0.0),
               (26, 18, 12)[lod], lod, square=2.3, wobble=bristle)
    # The mane: a jagged fin of bristles along the spine, highest over the shoulders (reads at 30 m).
    step = (0.02, 0.035, 0.07)[lod]
    fx = np.arange(-0.22, 0.34, step)
    zt = np.interp(fx, S[:, 0], S[:, 1])
    h = (0.02 + 0.06 * np.exp(-((fx - 0.14) / 0.17) ** 2)) * np.where(np.arange(len(fx)) % 2 == 0, 1.0, 0.6 if lod < 2 else 1.0)
    m.tube("body", "pelo", [(x, 0, z + hh / 2 - 0.012) for x, z, hh in zip(fx, zt, h)], np.full(len(fx), 0.009),
           h / 2 + 0.012, (0.85, 0, 0), 6, ref=(0, 0, 1))
    legs, st = {}, {}
    for leg in LEGS:
        y = 0.075 if leg[1] == "l" else -0.075
        if leg[0] == "f":
            legs[leg] = np.array([(0.22, y, 0.60 * W), (0.19, y, 0.43 * W), (0.215, y, 0.22 * W),
                                  (0.22, y, 0.075 * W), (0.26, y, 0.0)])
            st[leg] = [(0, 0, 0.06, 0.075), (0, 0.5, 0.055, 0.068), (1, 0, 0.038, 0.046), (1, 0.4, 0.032, 0.038),
                       (1, 0.85, 0.022, 0.026), (2, 0, 0.025, 0.028), (2, 0.5, 0.019, 0.022), (3, 0, 0.021, 0.024)]
        else:
            legs[leg] = np.array([(-0.28, y, 0.64 * W), (-0.22, y, 0.46 * W), (-0.31, y, 0.26 * W),
                                  (-0.295, y, 0.075 * W), (-0.255, y, 0.0)])
            st[leg] = [(0, 0, 0.07, 0.10), (0, 0.5, 0.06, 0.085), (1, 0, 0.042, 0.056), (1, 0.4, 0.032, 0.042),
                       (1, 0.85, 0.022, 0.028), (2, 0, 0.024, 0.03), (2, 0.5, 0.018, 0.022), (3, 0, 0.02, 0.023)]
        build_leg(m, leg, legs[leg], st[leg], cp, (10, 8, 6)[lod], (0.03, 0.05, 0.014), lod)
    m.tube("tail", "pelo", [(-0.40, 0, 0.78 * W), (-0.43, 0, 0.66 * W), (-0.43, 0, 0.52 * W)],
           np.array([0.016, 0.011, 0.009]), np.array([0.016, 0.011, 0.009]), (0.7, 0, 0), (6, 5, 4)[lod])
    m.ball("tail", "pelo", (-0.43, 0, 0.49 * W), (0.014, 0.014, 0.04 * W), (0.95, 0, 0), lat=4, lon=6)
    poll = np.array([0.36, 0, 0.84 * W])
    nb = np.array([0.24, 0, 0.76 * W])
    nm = np.array([0.31, 0, 0.81 * W])
    m.tube("neck", "pelo", [nb, nm, poll], np.array([0.125, 0.115, 0.10]), np.array([0.16, 0.15, 0.125]), (0, 0, 0),
           (20, 14, 10)[lod])
    hd, up = head_dir(-25)
    L = 0.30
    ring = [(0, 0, 0), (0, 0, 0), (0.15, 0, 0), (0.5, 0, 0), (0.75, 0, 0), (0.8, 0, 0)]
    hp = head_loft(m, poll, hd, L, (0.0, 0.2, 0.45, 0.7, 0.9, 1.0), (0.10, 0.095, 0.075, 0.055, 0.045, 0.044),
                   (0.13, 0.12, 0.09, 0.062, 0.049, 0.047), lambda i, t, p: ring[i], (20, 14, 10)[lod], cap1=False)
    m.tube("head", "mucosa", [hp[-1] - hd * 0.004, hp[-1] + hd * 0.013], np.array([0.046, 0.044]),
           np.array([0.049, 0.047]), (0, 0, 1.0), (14, 10, 8)[lod])
    for side in (-1, 1):
        if lod < 2:
            m.ball("head", "mucosa", poll + hd * L * 0.3 + up * 0.05 + np.array([0, side * 0.062, 0]), (0.01,) * 3,
                   (0, 0, 0), lat=3, lon=6)
        leaf(m, "head", poll + up * 0.07 + np.array([0, side * 0.05, 0]),
             poll + up * 0.17 + np.array([-0.035, side * 0.095, 0]), 0.035, 0.007, lambda i, t, p: (0.8, 0, 0),
             (8, 6, 6)[lod], ref=(1, 0, 0))
    joints = dict(pelvis=((-0.16, 0, 0.72 * W), (-0.38, 0, 0.76 * W)), spine_01=((-0.16, 0, 0.72 * W), (0.08, 0, 0.74 * W)),
                  spine_02=((0.08, 0, 0.74 * W), (0.24, 0, 0.76 * W)), neck_01=(tuple(nb), tuple(nm)),
                  neck_02=(tuple(nm), tuple(poll)), head=(tuple(poll), tuple(poll + hd * L)),
                  tail_01=((-0.40, 0, 0.78 * W), (-0.43, 0, 0.66 * W)), tail_02=((-0.43, 0, 0.66 * W), (-0.43, 0, 0.45 * W)))
    return m, joints, legs, {leg: legr_of(st[leg]) for leg in LEGS}, W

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
# Lying (second pass): legs folded flat under and beside the body, not splayed out: the upper bone nearly
# straight down, the forearm forward on the ground, the cannon folded back along it; the hind cannon forward
# along the belly with the hock behind.
LIE_F = [(-0.30, 0.04, -0.95), (0.98, 0.03, -0.12), (-0.97, 0.16, -0.05), (-0.55, 0.10, -0.83)]
LIE_H = [(0.50, 0.20, -0.84), (-0.93, 0.10, -0.35), (0.97, 0.22, -0.05), (0.75, 0.10, -0.65)]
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
    me.shade_smooth()   # smooth everywhere: hide and wool have no hard edges (second pass, 21-12)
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
        "presupuesto_triangulos": {
            "LOD0": 7000, "LOD1": 3500, "LOD2": 1700,
            "por_que": "Segunda pasada (21-12): cada especie se reconoce a 20-40 m de la cámara de gestión. La vaca "
                       "llega a unos 6 700 en LOD0; el resto, por debajo de 4 200. Con LOD_PANTALLA (1, 0,12, 0,04), a 30 m "
                       "con una lente de 35 mm se ve el LOD1. Antía fija el tope por rebaño en Unreal."},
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
