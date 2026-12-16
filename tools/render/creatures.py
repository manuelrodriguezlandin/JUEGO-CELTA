"""People and cattle for the Castrolandín renders, built from lofted sections.

Each body part is a tube through a few landmarks with an elliptical (or squarer) section,
so silhouettes read as bodies rather than as stacked cylinders. Everything is a
reconstruction for illustration (see tools/render/README.md); the measurable parts come
from the history bible:

- Clothing after Strabo III 3, 7 (men mostly in black cloaks, sagum; women in long, coloured
  garments) and his note that the northern men wear their hair long. Undyed and plant-dyed
  wool; the colours and cut are a reconstruction (docs/historia/04-hierro-castreno/
  oficios-y-artesania.md §7).
- Cattle 101-116 cm at the withers in pre-Roman castros of the northwest (Fernández
  Rodríguez 2003, via the bible: ganado-rebanos-y-manejo.md). Horn shape and coat are an
  aesthetic choice after small rustic cattle in general, not checked against any breed standard.

Builders return (vertices, faces, per-face material, per-vertex colour) like assets.py.
Forward is +x, up is +z, the origin is between the feet (or hooves) on the ground.
"""
import math

import numpy as np


class Buf:
    def __init__(self):
        self.v, self.f, self.mat, self.col = [], [], [], []
        self.n = 0

    def add(self, verts, faces, mat, cols):
        verts = np.asarray(verts, float)
        cols = np.asarray(cols, float)
        if cols.ndim == 1:
            cols = np.tile(cols, (len(verts), 1))
        self.v.append(verts)
        self.col.append(cols)
        for f in faces:
            self.f.append([self.n + i for i in f])
            self.mat.append(mat)
        self.n += len(verts)

    def merge(self, other, xform=None):
        if other.n == 0:
            return
        v, f, m, c = other.arrays()
        if xform is not None:
            v = xform(v)
        self.v.append(v)
        self.col.append(c)
        for face, mi in zip(f, m):
            self.f.append([self.n + i for i in face])
            self.mat.append(int(mi))
        self.n += len(v)

    def arrays(self):
        return np.concatenate(self.v), self.f, np.array(self.mat, int), np.concatenate(self.col)


def _unit(v):
    n = np.linalg.norm(v)
    return v / n if n > 1e-9 else v


def _frames(pts, ref):
    """Tangent, side and 'ref' axes at each point of a polyline."""
    pts = np.asarray(pts, float)
    n = len(pts)
    out = []
    for i in range(n):
        d = _unit(pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)])
        u = np.asarray(ref, float) - d * np.dot(ref, d)
        if np.linalg.norm(u) < 1e-6:
            a = np.array([1.0, 0, 0]) if abs(d[0]) < 0.9 else np.array([0, 1.0, 0])
            u = np.cross(d, a)
        u = _unit(u)
        out.append((d, np.cross(d, u), u))
    return out


def loft(buf, pts, ra, rb, mat, cols, sides=12, ref=(0, 0, 1), cap0=True, cap1=True, square=2.0,
         wobble=None, arc=None, face_mat=None):
    """Tube through pts. ra: half-width along the side axis; rb: half-size along `ref`.

    cols: one colour, one per ring, or a function (ring, theta, point) -> colour.
    square > 2 makes squarer sections (superellipse). wobble(ring, theta) -> radius factor.
    arc=(a0, a1) builds an open sheet over that angle range (cloaks) instead of a closed tube.
    face_mat(ring, theta) -> material of the quad starting there (default: mat for all).
    """
    pts = np.asarray(pts, float)
    fr = _frames(pts, ref)
    closed = arc is None
    if closed:
        thetas = np.linspace(0, 2 * math.pi, sides, endpoint=False)
    else:
        thetas = np.linspace(arc[0], arc[1], sides)
    e = 2.0 / square
    verts, colours = [], []
    for i, (p, (d, s, u)) in enumerate(zip(pts, fr)):
        for t in thetas:
            c, sn = math.cos(t), math.sin(t)
            c = math.copysign(abs(c) ** e, c)
            sn = math.copysign(abs(sn) ** e, sn)
            k = wobble(i, t) if wobble else 1.0
            q = p + (ra[i] * c * s + rb[i] * sn * u) * k
            verts.append(q)
            if callable(cols):
                colours.append(cols(i, t, q))
            elif np.ndim(cols) == 2:
                colours.append(cols[i])
            else:
                colours.append(cols)
    m = len(thetas)
    faces = []
    fmats = []
    span = m if closed else m - 1
    for i in range(len(pts) - 1):
        for j in range(span):
            j1 = (j + 1) % m
            faces.append([i * m + j, i * m + j1, (i + 1) * m + j1, (i + 1) * m + j])
            fmats.append(face_mat(i, thetas[j]) if face_mat else mat)
    if closed and cap0:
        verts.append(pts[0])
        colours.append(colours[0])
        c0 = len(verts) - 1
        faces += [[c0, (j + 1) % m, j] for j in range(m)]
    if closed and cap1:
        verts.append(pts[-1])
        colours.append(colours[-m])
        c1 = len(verts) - 1
        b = (len(pts) - 1) * m
        faces += [[c1, b + j, b + (j + 1) % m] for j in range(m)]
    if face_mat is None:
        buf.add(verts, faces, mat, colours)
        return
    n_side = len(fmats)
    last = len(pts) - 2
    fmats += [face_mat(0, t) for t in thetas] * int(closed and cap0)
    fmats += [face_mat(last, t) for t in thetas] * int(closed and cap1)
    base = buf.n
    buf.add(verts, [], mat, colours)
    for f, mi in zip(faces, fmats):
        buf.f.append([base + k for k in f])
        buf.mat.append(mi)
    del n_side


def blob(buf, c, r, mat, col, lat=7, lon=12):
    """Axis-aligned ellipsoid with centre c and radii r."""
    c = np.asarray(c, float)
    v, f, cols = [], [], []
    for i in range(lat + 1):
        th = math.pi * i / lat
        for j in range(lon):
            ph = 2 * math.pi * j / lon
            p = c + np.array([r[0] * math.sin(th) * math.cos(ph), r[1] * math.sin(th) * math.sin(ph),
                              r[2] * math.cos(th)])
            v.append(p)
            cols.append(col(p) if callable(col) else col)
    for i in range(lat):
        for j in range(lon):
            f.append([i * lon + j, (i + 1) * lon + j, (i + 1) * lon + (j + 1) % lon, i * lon + (j + 1) % lon])
    buf.add(v, f, mat, cols)


def _rot_y(v, pivot, ang):
    """Rotate points about the y axis through pivot (positive angle tips +x downwards)."""
    c, s = math.cos(ang), math.sin(ang)
    p = v - pivot
    x = p[:, 0] * c + p[:, 2] * s
    z = -p[:, 0] * s + p[:, 2] * c
    out = p.copy()
    out[:, 0], out[:, 2] = x, z
    return out + pivot


def _mix(a, b, t):
    return np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t


def _jit(rng, col, amount):
    return np.clip(np.asarray(col, float) * rng.uniform(1 - amount, 1 + amount, 3), 0, 1)


# ----------------------------------------------------------------------------- people
SKIN, CLOTH, HAIR = 0, 1, 2

# Linear (scene-referred) wool colours. Men's cloaks: dark undyed or black (Strabo III 3, 7).
CLOAK_MEN = [(0.030, 0.026, 0.024), (0.045, 0.038, 0.032), (0.055, 0.048, 0.044), (0.038, 0.034, 0.034)]
TUNIC_NATURAL = [(0.40, 0.34, 0.25), (0.24, 0.18, 0.12), (0.29, 0.28, 0.25), (0.13, 0.11, 0.09),
                 (0.33, 0.27, 0.19)]
# Women's coloured wool: plant dyes plausible for the region (madder-type reds, weld-type yellows,
# woad-type blues); the actual dyes of the castros are unknown.
DRESS_COLOURED = [(0.36, 0.11, 0.06), (0.46, 0.36, 0.13), (0.13, 0.19, 0.29), (0.29, 0.13, 0.08),
                  (0.20, 0.25, 0.13), (0.40, 0.34, 0.25)]
HAIR_COLS = [(0.020, 0.015, 0.012), (0.035, 0.024, 0.016), (0.06, 0.04, 0.025), (0.10, 0.06, 0.035),
             (0.14, 0.06, 0.03)]
LEATHER = (0.09, 0.06, 0.04)


def person(seed, sex, age, pose=None, outfit=None):
    """A person in wool clothing. Materials: 0 skin, 1 cloth (and leather), 2 hair.

    outfit: optional dict that fixes the clothing instead of drawing it at random (the random
    draws still happen, so the scenes that pass no outfit are unchanged). Keys are documented
    in tools/render/tipos.py; props and bronze use material 3 (metal) when given.
    """
    rng = np.random.default_rng(seed)
    o = outfit or {}
    male = sex == "M"
    adult = age >= 15
    growth = 1.0 if age >= 16 else 0.45 + age / 16 * 0.55
    H = (1.66 if male else 1.55) * growth * rng.uniform(0.96, 1.04)
    w = (H / (1.66 if male else 1.55)) ** 1.15 * rng.uniform(0.93, 1.08)  # width factor
    head_frac = 0.133 + 0.067 * float(np.clip((14 - age) / 11, 0, 1))
    head_h = head_frac * H
    body = (H - head_h) / (1 - 0.133)  # landmark scale below the chin

    def z(f):
        return f * body

    if pose is None:
        options = ["stand", "walk", "carry"] if adult else ["stand", "walk"]
        pose = options[rng.integers(0, len(options))]
    stride = {"stand": 0.0, "walk": math.radians(16 if male else 12), "carry": math.radians(4),
              "sit": 0.0, "crouch": 0.0}[pose]
    seated = pose in ("sit", "crouch")   # built standing, then folded at hip and knee (_fold_seated)

    skin = _jit(rng, (0.50, 0.33, 0.23) if adult else (0.55, 0.37, 0.27), 0.08)
    hair = np.asarray(HAIR_COLS[min(rng.integers(0, 5), rng.integers(0, 5))], float)
    if "skin" in o:
        skin = np.asarray(o["skin"], float)
    if "hair" in o:
        hair = np.asarray(o["hair"], float)
    if age > 45:
        hair = _mix(hair, (0.38, 0.37, 0.35), float(np.clip((age - 45) / 25, 0, 0.9)))
    if male:
        tunic = _jit(rng, TUNIC_NATURAL[rng.integers(0, len(TUNIC_NATURAL))], 0.1)
    else:
        tunic = _jit(rng, DRESS_COLOURED[rng.integers(0, len(DRESS_COLOURED))], 0.1)
    if "tunic" in o:
        tunic = np.asarray(o["tunic"], float)
    band = _mix(tunic, (0.45, 0.40, 0.30) if np.mean(tunic) < 0.2 else (0.05, 0.04, 0.03), 0.6)
    if "band" in o:
        band = np.asarray(o["band"], float)
    mud = float(o.get("mud", 0.0))  # 0..1, mud on the hem and the bare shins
    soot = float(o.get("soot", 0.0))  # 0..1, blackened hands and forearms
    MUD = np.array([0.075, 0.055, 0.035])
    belt_col = np.asarray(o.get("belt", LEATHER), float)
    shoes = bool(o.get("shoes", adult))

    buf = Buf()
    # Legs: hip -> knee -> calf -> ankle, swung for the stride (front leg forward, back leg bent).
    hip_z, knee_z, ankle_z = z(0.47), z(0.285), z(0.045)
    bare = male or not adult
    wraps = male and adult and rng.uniform() < 0.5
    wraps = bool(o.get("wraps", wraps))
    for side, swing in ((-1, stride), (1, -stride)):
        y = side * 0.085 * w
        hip = np.array([0.0, y, hip_z])
        thigh = hip_z - knee_z
        shin = knee_z - ankle_z
        bend = 0.25 if swing < 0 else 0.05
        knee = hip + thigh * np.array([math.sin(swing), 0, -math.cos(swing)])
        a2 = swing - bend
        ankle = knee + shin * np.array([math.sin(a2), 0, -math.cos(a2)])
        lift = max(0.0, -ankle[2] + 0.04 * body)
        ankle[2] += lift
        calf = knee + 0.45 * (ankle - knee)
        pts = [hip + [0, 0, 0.02], hip + 0.55 * (knee - hip), knee, calf, ankle]
        ra = np.array([0.085, 0.068, 0.050, 0.055, 0.035]) * w
        rb = np.array([0.090, 0.070, 0.052, 0.062, 0.038]) * w
        shin_skin = _mix(skin, MUD, 0.55 * mud)
        leg_cols = [tunic, skin if bare else tunic, skin if bare else tunic,
                    (_mix(LEATHER, tunic, 0.3) if wraps else (shin_skin if bare else tunic)),
                    (_mix(LEATHER, tunic, 0.3) if wraps else (shin_skin if bare else tunic))]
        loft(buf, pts, ra, rb, SKIN if bare else CLOTH, np.array(leg_cols), sides=10, ref=(1, 0, 0))
        if wraps and "wrap_col" in o:
            # Leg wraps (outfits only): a band of wool or hide round the shin, tied with thongs
            # (Diodorus V 33, 3 for the Celtiberians; reconstruction for the north-west).
            wc = np.asarray(o["wrap_col"], float)
            wp = [knee + 0.08 * (ankle - knee), calf, ankle + 0.06 * (knee - ankle)]
            loft(buf, wp, np.array([0.062, 0.068, 0.045]) * w, np.array([0.064, 0.074, 0.048]) * w, CLOTH,
                 lambda i, t, q: wc * (0.85 + 0.15 * math.sin(7 * t + 3 * i)), sides=10, ref=(1, 0, 0))
            for f in (0.2, 0.5, 0.8):
                c0 = knee + f * (ankle - knee)
                r0 = (0.068 if f < 0.6 else 0.058) * w + 0.004
                ring = [c0 + np.array([r0 * math.sin(t), r0 * math.cos(t), 0.03 * math.sin(t)])
                        for t in np.linspace(0, 2 * math.pi, 13)]
                loft(buf, ring, np.full(13, 0.004), np.full(13, 0.005), CLOTH, np.asarray(LEATHER) * 0.8, sides=5,
                     ref=(0, 0, 1), cap0=False, cap1=False)
        # Foot: a leather shoe (children barefoot).
        foot_len = 0.125 * body
        fc = ankle + np.array([0.05 * body, 0, -0.012 * body])
        blob(buf, fc, (foot_len * 0.62, 0.042 * w, 0.032 * body), CLOTH if shoes else SKIN,
             LEATHER if shoes else _mix(skin, MUD, 0.7 * mud), lat=5, lon=10)

    # Tunic or dress, from the hem to the neck, with soft vertical folds below the belt.
    if male:
        hem = 0.31 if adult else 0.26
    else:
        hem = 0.035 if adult else 0.10
    hem = o.get("hem", hem)
    levels = [hem, (hem + 0.47) / 2, 0.47, 0.565, 0.60, 0.64, 0.72, 0.775, 0.808, 0.828, 0.84]
    if male:
        rA = [0.245, 0.21, 0.185, 0.165, 0.155, 0.165, 0.180, 0.192, 0.165, 0.110, 0.070]
        rB = [0.195, 0.16, 0.130, 0.115, 0.105, 0.112, 0.122, 0.112, 0.095, 0.075, 0.062]
    else:
        rA = [0.235, 0.205, 0.190, 0.160, 0.140, 0.150, 0.165, 0.172, 0.145, 0.095, 0.062]
        rB = [0.215, 0.170, 0.135, 0.110, 0.098, 0.110, 0.126, 0.106, 0.088, 0.068, 0.056]
    if not adult:
        rA = [r * 0.95 for r in rA]
    narrow = "band" in o  # outfits: a narrow woven border at the hem instead of a wide gradient
    if narrow:
        k = 0.06 / max(1e-6, levels[1] - levels[0])
        levels = [levels[0], levels[0] + 0.03, levels[0] + 0.06] + levels[1:]
        rA = [rA[0], rA[0] + (rA[1] - rA[0]) * k * 0.5, rA[0] + (rA[1] - rA[0]) * k] + rA[1:]
        rB = [rB[0], rB[0] + (rB[1] - rB[0]) * k * 0.5, rB[0] + (rB[1] - rB[0]) * k] + rB[1:]
    off = 2 if narrow else 0
    pts = [np.array([0.0, 0, z(f)]) for f in levels]
    pts[0][0] += 0.01 * stride * 20
    ra = np.array(rA) * w
    rb = np.array(rB) * w
    phase = rng.uniform(0, 6.28)

    def folds(i, t):
        i = max(0, i - off)
        if i > 2:
            return 1.0
        amp = (0.07, 0.04, 0.012)[i]
        return 1.0 + amp * math.sin(9 * t + phase) + 0.4 * amp * math.sin(4 * t + 2 * phase)

    patches = o.get("patches", [])  # [(ring, theta centre, colour)]: mended places

    def dress_col(i, t, p):
        c = tunic
        if narrow:
            if i <= 1:
                c = band
        elif i == 0 or (i == 1 and not male and abs(math.sin(10 * t)) > 0.85):
            c = band  # hem band and, on women's dresses, a simple lozenge row above it
        if i == len(levels) - 1:
            c = band
        for pi, pt, pc in patches:
            if i == pi and abs(math.atan2(math.sin(t - pt), math.cos(t - pt))) < 0.35:
                c = np.asarray(pc, float)
        if i <= 1 + off and mud:
            c = _mix(c, MUD, mud * (0.6 if i <= off else 0.3))
        return c * (0.75 + 0.25 * min(1.0, max(0, i - off) / 2.0))  # darker inside the hem

    loft(buf, pts, ra, rb, CLOTH, dress_col, sides=24, ref=(1, 0, 0), cap0=False, cap1=True, wobble=folds)
    # Belt.
    bz = z(0.60)
    ring = [np.array([0.0, 0, bz]) + np.array([1.05 * rB[4 + off] * w * math.sin(t),
                                                1.05 * rA[4 + off] * w * math.cos(t), 0])
            for t in np.linspace(0, 2 * math.pi, 17)]
    loft(buf, ring, np.full(17, 0.012), np.full(17, 0.018 * body), CLOTH, belt_col, sides=6, ref=(0, 0, 1),
         cap0=False, cap1=False)

    # Arms: sleeve to the elbow, skin below; swing opposite to the legs.
    sh_z = z(0.775)
    carry_side = 1 if rng.uniform() < 0.5 else -1
    carry_side = o.get("carry_side", carry_side)
    hands, elbows, shoulders = {}, {}, {}
    arm_skin = _mix(skin, (0.035, 0.03, 0.028), 0.65 * soot)
    for side in (-1, 1):
        y = side * (rA[7 + off] * w - 0.035)
        shoulder = np.array([0.0, y, sh_z])
        upper = 0.175 * body
        fore = 0.155 * body
        swing = -stride * side * 1.2
        if pose == "carry" and side == carry_side:
            elbow = shoulder + upper * np.array([0.05, side * 0.25, -0.97])
            wrist = elbow + fore * _unit(np.array([0.75, side * 0.35, 0.15]))
        elif seated:
            # forearms forward, resting on the knees (or held out to the fire)
            elbow = shoulder + upper * _unit(np.array([0.45, side * 0.10, -1.0]))
            wrist = elbow + fore * _unit(np.array([1.0, -side * 0.18, -0.05 if pose == "sit" else 0.10]))
        else:
            abd = side * 0.12
            elbow = shoulder + upper * _unit(np.array([math.sin(swing), abd, -1.0]))
            wrist = elbow + fore * _unit(np.array([math.sin(swing) + 0.25, abd * 0.8, -1.0]))
        s_end = elbow + 0.25 * (wrist - elbow)
        loft(buf, [shoulder + [0, -side * 0.05, 0.0], shoulder, 0.5 * (shoulder + elbow), s_end],
             np.array([0.050, 0.056, 0.050, 0.046]) * w, np.array([0.055, 0.060, 0.052, 0.048]) * w, CLOTH,
             tunic, sides=10, ref=(1, 0, 0), cap0=True, cap1=True)
        loft(buf, [elbow, 0.5 * (elbow + wrist), wrist], np.array([0.040, 0.036, 0.026]) * w,
             np.array([0.042, 0.040, 0.030]) * w, SKIN, [_mix(skin, arm_skin, 0.4), arm_skin, arm_skin], sides=8,
             ref=(1, 0, 0))
        hand = wrist + 0.045 * body * _unit(wrist - elbow)
        blob(buf, hand, (0.024 * w, 0.020 * w, 0.040 * body), SKIN, arm_skin, lat=5, lon=8)
        hands[side], elbows[side], shoulders[side] = hand, elbow, shoulder
        if pose == "carry" and side == carry_side and not o.get("no_basket"):
            # A wicker basket held at the hip.
            bc = hand + np.array([0.02, side * 0.06, -0.02])
            bpts = [bc + [0, 0, -0.10 * body], bc + [0, 0, -0.04 * body], bc + [0, 0, 0.05 * body]]
            straw = _jit(rng, (0.30, 0.22, 0.11), 0.1)
            loft(buf, bpts, np.array([0.065, 0.085, 0.095]) * body, np.array([0.055, 0.075, 0.085]) * body, CLOTH,
                 lambda i, t, p: straw * (0.8 + 0.2 * (math.sin(18 * t) > 0)), sides=18, cap0=True, cap1=False)

    # Neck and head (lofted from chin to crown, chin forward), nose and ears.
    neck_top = H - head_h * 0.92
    loft(buf, [np.array([0.0, 0, z(0.81)]), np.array([0.01, 0, neck_top + 0.02 * head_h])],
         np.array([0.050, 0.046]) * w * (1.0 if male else 0.9), np.array([0.052, 0.048]) * w, SKIN, skin,
         sides=10, ref=(1, 0, 0), cap0=False, cap1=False)
    hh = head_h / 2
    hc_z = H - hh
    prof_t = [0.0, 0.10, 0.28, 0.48, 0.68, 0.84, 0.95, 1.0]
    prof_w = [0.30, 0.52, 0.62, 0.66, 0.67, 0.58, 0.40, 0.08]
    prof_d = [0.40, 0.64, 0.80, 0.86, 0.88, 0.80, 0.56, 0.10]
    prof_x = [0.30, 0.20, 0.08, 0.02, -0.02, -0.05, -0.06, -0.06]
    hpts = [np.array([x * hh, 0, H - head_h + t * head_h]) for t, x in zip(prof_t, prof_x)]

    def face_col(i, t, p):
        c = skin
        if 2 <= i <= 4 and math.cos(t) > 0.5:  # cheeks a little warmer
            c = c * np.array([1.05, 0.97, 0.95])
        return c

    fine_t = np.linspace(0, 1, 21)
    fw = np.interp(fine_t, prof_t, prof_w)
    fd = np.interp(fine_t, prof_t, prof_d)
    fx = np.interp(fine_t, prof_t, prof_x)
    hpts = [np.array([x * hh, 0, H - head_h + t * head_h]) for t, x in zip(fine_t, fx)]
    bald = male and age > 50 and rng.uniform() < 0.3
    front_line = 0.80 + (0.08 if bald else 0.0) - 0.04 * (age < 12)

    def hairline(t):
        """Height fraction of the hairline at angle t (pi/2 is the face, 3pi/2 the nape)."""
        f = math.sin(t)
        return 0.60 + (front_line - 0.60) * f if f > 0 else 0.60 + 0.32 * f

    def is_hair(i, t):
        return fine_t[i] >= hairline(t) - 0.02

    def head_col(i, t, p):
        if is_hair(i, t):
            return hair
        c = skin
        if 0.3 <= fine_t[i] <= 0.6 and math.sin(t) > 0.5:  # cheeks a little warmer
            c = c * np.array([1.05, 0.97, 0.95])
        return c

    def scalp(i, t):
        k = float(np.clip((fine_t[i] - hairline(t) + 0.04) / 0.10, 0, 1))
        return 1.0 + 0.11 * k

    # One material with vertex colour, so the hairline is a soft gradient rather than a staircase.
    loft(buf, hpts, fw * hh, fd * hh, SKIN, head_col, sides=28, ref=(1, 0, 0), wobble=scalp)
    eye_z = H - head_h + 0.55 * head_h
    blob(buf, (0.86 * hh, 0, eye_z - 0.17 * hh), (0.16 * hh, 0.10 * hh, 0.20 * hh), SKIN, skin, lat=4, lon=8)
    blob(buf, (0.78 * hh, 0, eye_z + 0.08 * hh), (0.10 * hh, 0.40 * hh, 0.07 * hh), SKIN, skin * 0.92, lat=3, lon=8)
    for side in (-1, 1):
        blob(buf, (0.80 * hh, side * 0.26 * hh, eye_z), (0.05 * hh, 0.09 * hh, 0.05 * hh), SKIN,
             np.array([0.03, 0.025, 0.02]), lat=3, lon=6)
        blob(buf, (0.0, side * 0.66 * hh, eye_z - 0.05 * hh), (0.10 * hh, 0.05 * hh, 0.20 * hh), SKIN, skin,
             lat=4, lon=6)

    # Hair: a cap over the crown and, for most, long hair down the back (Strabo III 3, 7); women
    # often with a plait. Some adult men with a short beard (reconstruction).
    long_hair = rng.uniform() < (0.85 if male else 0.6) and age >= 6
    long_hair = o.get("long_hair", long_hair)
    if o.get("hood"):
        long_hair = False  # covered by the mantle
    if long_hair:
        top = np.array([-0.45 * hh, 0, hc_z + 0.35 * hh])
        end_z = z(0.79) if male else z(0.68)
        hp = [top, np.array([-0.70 * hh, 0, hc_z - 0.3 * hh]), np.array([-0.80 * hh, 0, hc_z - 1.0 * hh]),
              np.array([-0.85 * hh, 0, end_z])]
        loft(buf, hp, np.array([0.55, 0.62, 0.55, 0.42]) * hh, np.array([0.40, 0.32, 0.20, 0.10]) * hh, HAIR, hair,
             sides=12, ref=(1, 0, 0))
    elif not male and age >= 6:
        hp = [np.array([-0.85 * hh, 0, hc_z]), np.array([-0.95 * hh, 0, z(0.80)]), np.array([-0.88 * hh, 0, z(0.66)])]
        loft(buf, hp, np.array([0.18, 0.15, 0.10]) * hh, np.array([0.18, 0.15, 0.10]) * hh, HAIR, hair, sides=8,
             ref=(1, 0, 0))
    beard = male and age >= 20 and rng.uniform() < 0.5
    beard = o.get("beard", beard)
    if beard:
        blob(buf, (0.62 * hh, 0, H - head_h + 0.08 * head_h), (0.32 * hh, 0.52 * hh, 0.30 * hh), HAIR, hair,
             lat=5, lon=10)

    # Cloak: a sheet over the back and shoulders, open at the front, pinned on the right shoulder.
    cloak = (male and adult and rng.uniform() < 0.75) or (not male and adult and rng.uniform() < 0.35)
    if "cloak" in o:
        cloak = bool(o["cloak"])
    if cloak:
        ccol = (np.asarray(CLOAK_MEN[rng.integers(0, len(CLOAK_MEN))]) if male
                else _jit(rng, DRESS_COLOURED[rng.integers(0, len(DRESS_COLOURED))], 0.1) * 0.7)
        bottom = 0.36 if male else 0.22
        cfg = o["cloak"] if isinstance(o.get("cloak"), dict) else {}
        ccol = np.asarray(cfg.get("colour", ccol), float)
        bottom = cfg.get("bottom", bottom)
        edge = cfg.get("edge")  # coloured border woven along the front edges
        fur = cfg.get("fur", False)
        cl = [0.86, 0.80, 0.70, 0.55, bottom]
        cpts = [np.array([-0.01, 0, z(f)]) for f in cl]
        ca = np.array([0.10, 0.225, 0.215, 0.215, 0.26]) * w
        cb = np.array([0.085, 0.135, 0.150, 0.165, 0.21]) * w
        ph2 = rng.uniform(0, 6.28)

        a0, a1 = math.pi / 2 + 0.75, math.pi / 2 + 2 * math.pi - 0.75
        if fur:
            frng = np.random.default_rng(seed + 991)
            shag = frng.uniform(-1, 1, (len(cl), 64))

            def cfold(i, t):
                k = int((t - a0) / (a1 - a0) * 63)
                return 1.04 + 0.035 * shag[i, max(0, min(63, k))] * (i > 0)

            def ccolf(i, t, p):
                k = int((t - a0) / (a1 - a0) * 63)
                return ccol * (0.85 + 0.25 * shag[(i + 2) % len(cl), max(0, min(63, k))])
            sides = 48
        else:
            def cfold(i, t):
                amp = (0.0, 0.01, 0.03, 0.05, 0.08)[i]
                return 1.0 + amp * math.sin(7 * t + ph2)

            def ccolf(i, t, p):
                c = ccol * (0.85 + 0.15 * math.sin(7 * t + ph2))
                if edge is not None and (t - a0 < 0.22 or a1 - t < 0.22):
                    c = np.asarray(edge, float)
                return c
            sides = 30 if edge is not None else 22

        loft(buf, cpts, ca, cb, CLOTH, ccolf, sides=sides, ref=(1, 0, 0), arc=(a0, a1), wobble=cfold)
        brooch = o.get("brooch")
        if brooch is None:
            blob(buf, (0.06 * w, -0.13 * w, z(0.79)), (0.02, 0.025, 0.025), CLOTH, np.array([0.30, 0.22, 0.12]),
                 lat=4, lon=8)
        elif brooch:
            # A simple spring fibula of bronze: bow and catch on the right shoulder.
            bz0 = z(0.79)
            loft(buf, [np.array([0.07 * w, -0.11 * w, bz0 - 0.03]), np.array([0.095 * w, -0.13 * w, bz0]),
                       np.array([0.07 * w, -0.15 * w, bz0 + 0.03])], np.full(3, 0.006), np.full(3, 0.006 * brooch),
                 METAL, np.asarray(o.get("brooch_col", (0.33, 0.17, 0.05)), float), sides=6, ref=(1, 0, 0))
    if o.get("hood"):
        _hood(buf, o["hood"], H, head_h, hh, hc_z, z, w)

    ctx = dict(H=H, body=body, w=w, z=z, hands=hands, elbows=elbows, shoulders=shoulders, hh=hh, hc_z=hc_z,
               head_h=head_h, rA=rA[off:], rB=rB[off:], fine_t=fine_t, fw=fw, fd=fd, fx=fx, seed=seed, male=male)
    for prop in o.get("props", []):
        _prop(buf, prop, ctx)

    v, f, m, c = buf.arrays()
    if age >= 62:
        # Stoop: bend the upper body forward progressively above the hips.
        stoop = math.radians(10 + (age - 62) * 0.5)
        hz = hip_z
        sel = v[:, 2] > hz
        k = (v[sel, 2] - hz) / (H - hz)
        for idx, kk in zip(np.nonzero(sel)[0], k):
            v[idx] = _rot_y(v[idx:idx + 1], np.array([0, 0, hz]), stoop * kk)[0]
    if seated:
        v = _fold_seated(v, pose, hip_z, knee_z, ankle_z)
    return v, f, m, c


def _fold_seated(v, pose, hip_z, knee_z, ankle_z):
    """Fold a standing person at the hip and the knee: 'sit' on a low seat (a log, a stone, the
    edge of the bench) with the thighs level and the shins down; 'crouch' on the heels, knees up,
    trunk leaning over them (cuclillas by the hearth). Each vertex keeps its forward offset from
    the body line and is carried along a bent skeleton by its height (arc length from the hip);
    the joints are blended over a few cm so the mesh stretches instead of tearing. The feet keep
    upright and stay on the ground."""
    L1, L2 = hip_z - knee_z, knee_z - ankle_z
    if pose == "sit":
        lean, a = math.radians(12), math.radians(4)
        b = -math.pi / 2
        h = ankle_z - L1 * math.sin(a) - L2 * math.sin(b)
    else:
        lean, a = math.radians(32), math.radians(38)
        cb = float(np.clip((0.06 - L1 * math.cos(a)) / L2, -0.95, 0.95))
        b = -math.acos(cb)                          # pointing down and back to the heels
        h = ankle_z - L1 * math.sin(a) - L2 * math.sin(b)
    th_torso = math.atan2(-math.cos(lean), -math.sin(lean))   # 'down' direction of the trunk
    joints = [(0.0, th_torso, a), (L1, a, b), (L1 + L2, b, -math.pi / 2)]
    width = 0.06

    def theta(sv):
        t = np.full_like(sv, th_torso)
        for s0, t0, t1 in joints:
            k = np.clip((sv - s0 + width / 2) / width, 0, 1)
            k = k * k * (3 - 2 * k)
            d = math.atan2(math.sin(t1 - t0), math.cos(t1 - t0))
            t = np.where(sv > s0 - width / 2, t0 + d * k, t)
        return t
    smin, smax = float(hip_z - v[:, 2].max()) - 0.01, float(hip_z - v[:, 2].min()) + 0.01
    grid = np.linspace(smin, smax, 600)
    th = theta(grid)
    ds = np.diff(grid)
    dx, dz = np.cos(th), np.sin(th)
    px = np.concatenate([[0], np.cumsum(0.5 * (dx[1:] + dx[:-1]) * ds)])
    pz = np.concatenate([[0], np.cumsum(0.5 * (dz[1:] + dz[:-1]) * ds)])
    i0 = int(np.searchsorted(grid, 0.0))
    px, pz = px - px[i0], pz - pz[i0]
    sv = hip_z - v[:, 2]
    X = np.interp(sv, grid, px)
    Z = np.interp(sv, grid, pz) + h
    T = np.interp(sv, grid, th)
    out = v.copy()
    out[:, 0] = X + v[:, 0] * (-np.sin(T))
    out[:, 2] = Z + v[:, 0] * np.cos(T)
    return out


METAL = 3
WOOD = np.array([0.075, 0.050, 0.030])
WOOD_PALE = np.array([0.16, 0.11, 0.065])
IRON = np.array([0.035, 0.033, 0.032])


def _hood(buf, colour, H, head_h, hh, hc_z, z, w):
    """The long mantle drawn up over the head (old women, rain): an open sheet round the back."""
    colour = np.asarray(colour, float)
    pts = [np.array([-0.02, 0, z(0.80)]), np.array([-0.03, 0, z(0.86)]), np.array([-0.05, 0, hc_z - 0.3 * hh]),
           np.array([-0.06, 0, hc_z + 0.3 * hh]), np.array([-0.07, 0, H + 0.02])]
    ra = np.array([0.20 * w, 0.15 * w, 0.82 * hh, 0.80 * hh, 0.35 * hh])
    rb = np.array([0.15 * w, 0.12 * w, 0.95 * hh, 0.92 * hh, 0.40 * hh])
    loft(buf, pts, ra, rb, CLOTH, lambda i, t, p: colour * (0.88 + 0.12 * math.sin(5 * t)), sides=20,
         ref=(1, 0, 0), arc=(math.pi / 2 + 0.95, math.pi / 2 + 2 * math.pi - 0.95))


def _pole(buf, a, b, r, colour, mat=CLOTH, sides=6):
    a, b = np.asarray(a, float), np.asarray(b, float)
    ref = (1, 0, 0) if abs(_unit(b - a)[0]) < 0.9 else (0, 0, 1)
    loft(buf, [a, 0.5 * (a + b), b], np.full(3, r), np.full(3, r), mat, np.asarray(colour, float), sides=sides,
         ref=ref)


def _prop(buf, prop, c):
    """Things people carry: names as in tools/render/tipos.py. Right hand is side -1, left +1."""
    name = prop if isinstance(prop, str) else prop[0]
    arg = None if isinstance(prop, str) else prop[1]
    z, w, body, H = c["z"], c["w"], c["body"], c["H"]
    rh, lh = c["hands"][-1], c["hands"][1]
    if name in ("staff", "cane", "goad"):
        # Shepherd's staff, walking stick, or the long goad used to drive the oxen, resting on the ground.
        top = {"staff": H * 0.98, "cane": rh[2] + 0.04, "goad": H * 1.18}[name]
        foot = rh + np.array([0.10 if name != "goad" else 0.22, -0.02, 0.0])
        foot[2] = 0.0
        _pole(buf, foot, rh + np.array([-0.02 if name == "goad" else 0.0, 0, top - rh[2]]),
              0.016 if name != "cane" else 0.014, WOOD_PALE if name == "goad" else WOOD)
    elif name == "hoe":
        # Wooden hoe: shaft from the hand down to a flat blade on the ground in front.
        blade = rh + np.array([0.45, -0.03, -rh[2] + 0.06])
        top = rh + _unit(rh - blade) * 0.35
        _pole(buf, blade, top, 0.016, WOOD)
        blob(buf, blade + np.array([0.06, 0, -0.03]), (0.10, 0.07, 0.025), CLOTH, WOOD_PALE * 0.9, lat=4, lon=8)
    elif name == "javelins":
        for k, dy in enumerate((-0.025, 0.025)):
            base = rh + np.array([0.02 + 0.02 * k, dy, -0.55])
            tip = rh + np.array([0.10 + 0.03 * k, dy * 2, 1.30])
            _pole(buf, base, tip, 0.011, WOOD_PALE)
            d = _unit(tip - base)
            loft(buf, [tip, tip + d * 0.07, tip + d * 0.16], np.array([0.006, 0.017, 0.001]),
                 np.array([0.004, 0.006, 0.001]), METAL, IRON, sides=6, ref=(1, 0, 0))
    elif name == "caetra":
        # Small round shield (~60 cm, Strabo III 3, 6), wood under leather, slung on the left side.
        n = _unit(np.array([0.75, 0.66, 0.0]))
        cc = np.array([0.02, 0.0, z(0.60)]) + n * (c["rA"][6] * w + 0.07)
        R = 0.30
        rings = [cc - n * 0.03, cc - n * 0.005, cc + n * 0.02, cc + n * 0.035, cc + n * 0.05, cc + n * 0.075]
        rr = np.array([R * 0.97, R, R * 0.93, 0.10, 0.075, 0.001])
        leather = np.array([0.11, 0.072, 0.042])

        def scol(i, t, p):
            if i <= 1:
                return leather * 0.6
            if i == 2:
                return leather * (0.9 + 0.1 * math.sin(16 * t))
            return leather * 1.25
        loft(buf, rings, rr, rr, CLOTH, scol, sides=36, ref=(0, 0, 1))
        _pole(buf, c["shoulders"][-1] + np.array([0.02, 0.02, 0.02]), cc + np.array([0, 0, R * 0.9]), 0.008,
              leather * 0.7)  # strap over the right shoulder
    elif name == "dagger":
        # Antenna-hilt dagger in a leather sheath at the belt, front left.
        bz = z(0.60)
        top = np.array([0.15 * w, 0.06, bz + 0.05])
        _pole(buf, top, top + np.array([0.02, 0.01, -0.24]), 0.017, np.array([0.06, 0.04, 0.025]))
        _pole(buf, top, top + np.array([0, 0, 0.09]), 0.009, IRON, mat=METAL)
        for dy in (-0.022, 0.022):
            blob(buf, top + np.array([0, dy, 0.10]), (0.010, 0.010, 0.010), METAL, IRON, lat=3, lon=6)
    elif name == "spindle":
        sp_top = rh + np.array([0.01, 0, -0.03])
        _pole(buf, sp_top, sp_top + np.array([0, 0, -0.26]), 0.005, WOOD_PALE)
        loft(buf, [sp_top + np.array([0, 0, -0.17]), sp_top + np.array([0, 0, -0.19])], np.full(2, 0.022),
             np.full(2, 0.022), CLOTH, np.array([0.16, 0.08, 0.04]), sides=10, ref=(1, 0, 0))
        # The wool to spin (copo), on a short distaff under the left arm.
        wool = np.asarray(arg if arg is not None else (0.30, 0.26, 0.20), float)
        dst = c["shoulders"][1] + np.array([0.10, -0.04, -0.06])
        _pole(buf, dst + np.array([-0.05, 0, -0.30]), dst + np.array([0.02, 0, 0.12]), 0.007, WOOD)
        # An elongated, loosely wound mass round the top of the distaff, ragged at the edges
        # (Iria, 16-12: not a round white disc).
        wrng = np.random.default_rng(c["seed"] + 4321)
        cp = [dst + np.array([0.004 * k, 0, -0.02 + 0.045 * k]) for k in range(5)]
        loft(buf, cp, np.array([0.016, 0.040, 0.046, 0.036, 0.012]), np.array([0.014, 0.034, 0.040, 0.030, 0.010]),
             CLOTH, lambda i, t, p: wool * (0.82 + 0.3 * wrng.uniform()), sides=12, ref=(1, 0, 0),
             wobble=lambda i, t: 1.0 + 0.18 * math.sin(5 * t + 2 * i) * math.sin(3 * t + i) + 0.08 * wrng.normal())
        _pole(buf, dst + np.array([0.01, 0, 0.03]), sp_top, 0.0015, wool)  # the thread
    elif name == "hammer":
        _pole(buf, rh + np.array([0.0, 0, -0.06]), rh + np.array([0.04, 0, 0.18]), 0.011, WOOD)
        blob(buf, rh + np.array([0.05, 0, 0.20]), (0.035, 0.022, 0.022), METAL, IRON, lat=4, lon=8)
    elif name == "herbs":
        g = np.asarray(arg if arg is not None else (0.10, 0.11, 0.05), float)
        blob(buf, lh + np.array([0.03, 0, 0.09]), (0.04, 0.04, 0.09), CLOTH, g, lat=5, lon=8)
        blob(buf, lh + np.array([0.04, 0.01, 0.18]), (0.06, 0.05, 0.04), CLOTH, g * 1.3, lat=5, lon=8)
    elif name == "bag":
        # Leather bag (zurrón) on the right hip, strap across the chest from the left shoulder.
        bc = np.array([0.0, -(c["rA"][4] * w + 0.06), z(0.53)])
        col = np.asarray(arg if arg is not None else (0.10, 0.065, 0.04), float)
        blob(buf, bc, (0.09, 0.05, 0.12), CLOTH, col, lat=5, lon=10)
        s = c["shoulders"][1] + np.array([0.0, -0.02, 0.03])
        _pole(buf, s, np.array([0.11 * w, 0.0, z(0.70)]), 0.010, col * 0.8)
        _pole(buf, np.array([0.11 * w, 0.0, z(0.70)]), bc + np.array([0.02, 0.02, 0.10]), 0.010, col * 0.8)
    elif name == "back_basket":
        bc = np.array([-(c["rB"][6] * w + 0.17), 0.0, z(0.55)])
        wick = np.array([0.20, 0.14, 0.07])
        loft(buf, [bc, bc + np.array([-0.02, 0, 0.42])], np.array([0.15, 0.19]), np.array([0.12, 0.16]), CLOTH,
             lambda i, t, p: wick * (0.75 + 0.25 * (math.sin(30 * t) > 0)), sides=24, cap0=True, cap1=False)
        blob(buf, bc + np.array([-0.02, 0, 0.45]), (0.13, 0.16, 0.10), CLOTH, np.array([0.12, 0.10, 0.08]),
             lat=5, lon=10)  # the sack of salt
        for side in (-1, 1):
            _pole(buf, c["shoulders"][side] + np.array([0.02, 0, 0.02]), bc + np.array([0.12, side * 0.12, 0.38]),
                  0.009, np.array([0.09, 0.06, 0.035]))
    elif name in ("beads", "glass_beads", "glass_bead"):
        cols = {"beads": [(0.55, 0.50, 0.38)], "glass_beads": [(0.03, 0.15, 0.42), (0.04, 0.20, 0.50)],
                "glass_bead": [(0.03, 0.15, 0.42)]}[name]
        nz = z(0.805)
        rA, rB = c["rA"][9] * w * 1.15, c["rB"][9] * w * 1.25
        angs = np.linspace(-1.1, 1.1, 9) if name != "glass_bead" else [0.0]
        for k, a in enumerate(angs):
            p = np.array([rB * math.cos(a), rA * math.sin(a), nz - 0.05 * math.cos(a)])
            blob(buf, p, (0.011, 0.011, 0.011), METAL if name != "beads" else CLOTH,
                 np.asarray(cols[k % len(cols)], float), lat=4, lon=6)
        if name == "glass_bead":
            _pole(buf, np.array([rB * 0.2, rA, nz + 0.02]), np.array([rB, 0, nz - 0.04]), 0.002,
                  np.array([0.15, 0.10, 0.06]))
            _pole(buf, np.array([rB * 0.2, -rA, nz + 0.02]), np.array([rB, 0, nz - 0.04]), 0.002,
                  np.array([0.15, 0.10, 0.06]))
    elif name == "armring":
        s, e = c["shoulders"][1], c["elbows"][1]
        p = s + 0.62 * (e - s)
        d = _unit(e - s)
        loft(buf, [p - d * 0.012, p + d * 0.012], np.full(2, 0.052 * w), np.full(2, 0.052 * w), METAL,
             np.array([0.33, 0.17, 0.05]), sides=14, ref=(1, 0, 0))
    elif name == "headband":
        col = np.asarray(arg if arg is not None else (0.25, 0.06, 0.03), float)
        t = 0.80
        i = int(t * 20)
        hz = c["H"] - c["head_h"] + t * c["head_h"]
        r1, r2 = c["fw"][i] * c["hh"] * 1.07, c["fd"][i] * c["hh"] * 1.07
        cx = c["fx"][i] * c["hh"]
        ring = [np.array([cx + r2 * math.sin(a), r1 * math.cos(a), hz]) for a in np.linspace(0, 2 * math.pi, 25)]
        loft(buf, ring, np.full(25, 0.008), np.full(25, 0.014), CLOTH, col, sides=6, ref=(0, 0, 1), cap0=False,
             cap1=False)
    elif name == "fur_cap":
        col = np.asarray(arg if arg is not None else (0.13, 0.10, 0.07), float)
        hh, H = c["hh"], c["H"]
        base = H - c["head_h"] * 0.42
        pts = [np.array([-0.06 * hh, 0, base]), np.array([-0.07 * hh, 0, H - 0.1 * hh]),
               np.array([-0.12 * hh, 0, H + 0.25 * hh]), np.array([-0.2 * hh, 0, H + 0.55 * hh])]
        loft(buf, pts, np.array([0.72, 0.68, 0.42, 0.04]) * hh, np.array([0.95, 0.88, 0.50, 0.04]) * hh, CLOTH,
             lambda i, t, p: col * (0.85 + 0.2 * math.sin(11 * t + i)), sides=16, ref=(1, 0, 0))
    elif name == "apron":
        rA, rB = c["rA"], c["rB"]
        lv = [0.74, 0.66, 0.60, 0.50, 0.40, 0.32]
        idx = [6, 5, 4, 3, 2, 2]
        pts = [np.array([0.0, 0, z(f)]) for f in lv]
        ra = np.array([rA[k] for k in idx]) * w * 0.95
        rb = np.array([rB[k] for k in idx]) * w * 1.12 + 0.012
        leather = np.array([0.10, 0.065, 0.040])
        loft(buf, pts, ra, rb, CLOTH, lambda i, t, p: leather * (0.8 + 0.2 * math.sin(3 * t + i)), sides=12,
             ref=(1, 0, 0), arc=(math.pi / 2 - 1.0, math.pi / 2 + 1.0))
    else:
        raise ValueError(f"unknown prop {name}")


# ----------------------------------------------------------------------------- cattle
HIDE = [(0.15, 0.085, 0.045), (0.20, 0.12, 0.065), (0.075, 0.05, 0.035), (0.24, 0.16, 0.095)]
# Aurochs-like coats (Iria, year-1 review; reconstruction): red-chestnut to dark brown, one
# nearly black. Used only with coat="aurochs" so older scenes keep their colours.
HIDE_AUROCHS = [(0.070, 0.026, 0.011), (0.050, 0.022, 0.011), (0.036, 0.019, 0.012), (0.085, 0.033, 0.013),
                (0.018, 0.013, 0.011), (0.060, 0.030, 0.017)]


def cow(seed, pose=None, young=None, coat=None):
    """Small cattle, 1.08 m at the withers on average (bible: 101-116 cm). Material 0 hide.
    coat="aurochs": darker red-brown coats, darker forequarters and head, mealy muzzle."""
    rng = np.random.default_rng(seed)
    if young is None:
        young = seed % 4 == 3
    if pose is None:
        pose = "graze" if seed % 2 == 0 else "up"
    W = 1.08 * rng.uniform(0.95, 1.05) * (0.82 if young else 1.0)
    s = W / 1.08
    base = np.asarray(HIDE[rng.integers(0, len(HIDE))], float) * rng.uniform(0.9, 1.1)
    light = _mix(base, (0.45, 0.36, 0.25), 0.55)
    dark = base * 0.45
    aurochs = coat == "aurochs"
    if aurochs:
        crng = np.random.default_rng(seed + 9001)  # own stream: shape stays as with the old coat
        base = np.asarray(HIDE_AUROCHS[crng.integers(0, len(HIDE_AUROCHS))], float) * crng.uniform(0.88, 1.12)
        light = np.array([0.34, 0.28, 0.20])  # mealy muzzle
        dark = base * 0.4

    def hide(p):
        """Darker legs and head front, lighter belly; mealy ring round the muzzle comes later."""
        c = base
        zr = p[2] / W
        if aurochs and p[0] > 0.25 * s:  # forequarters and neck darker
            c = _mix(base, dark, float(np.clip((p[0] / s - 0.25) / 0.4, 0, 0.6)))
        if zr < 0.42:
            c = _mix(c, dark, float(np.clip((0.42 - zr) / 0.25, 0, 1)))
        return c

    buf = Buf()
    # Barrel: squarer sections, deepest behind the girth.
    xs = np.array([-0.66, -0.58, -0.42, -0.15, 0.12, 0.35, 0.52, 0.64]) * s
    top = np.array([0.97, 1.00, 1.00, 0.97, 0.97, 1.00, 1.00, 0.92]) * W
    bot = np.array([0.80, 0.66, 0.55, 0.47, 0.46, 0.48, 0.52, 0.56]) * W
    half_w = np.array([0.09, 0.19, 0.24, 0.29, 0.29, 0.25, 0.19, 0.13]) * s
    pts = [np.array([x, 0, (t + b) / 2]) for x, t, b in zip(xs, top, bot)]

    def body_col(i, t, p):
        c = hide(p)
        if math.sin(t) < -0.6 and not aurochs:  # belly
            c = _mix(c, light, 0.35)
        return c

    loft(buf, pts, half_w, (top - bot) / 2, 0, body_col, sides=18, ref=(0, 0, 1), square=2.6)
    for side in (-1, 1):  # hooks (hip bones) and shoulder blades under the skin
        blob(buf, (-0.42 * s, side * 0.18 * s, 0.92 * W), (0.07 * s, 0.06 * s, 0.05 * W), 0, base)

    # Legs (front: straight; hind: angled hock), hooves dark.
    def leg(p0, joints, radii):
        path = [np.asarray(p0, float)] + [np.asarray(j, float) for j in joints]
        r = np.asarray(radii, float) * s
        cols = [hide(p) for p in path[:-1]] + [np.array([0.03, 0.025, 0.02])]
        loft(buf, path, r[:, 0], r[:, 1], 0, np.array(cols), sides=10, ref=(1, 0, 0))

    for side in (-1, 1):
        y = side * 0.13 * s
        jig = rng.normal(0, 0.02, 4) * s
        leg((0.42 * s, y, 0.66 * W), [(0.40 * s + jig[0], y, 0.47 * W), (0.43 * s + jig[1], y * 0.95, 0.27 * W),
                                      (0.45 * s + jig[1], y * 0.95, 0.07 * W), (0.47 * s + jig[1], y * 0.95, 0.0)],
            [(0.11, 0.13), (0.08, 0.095), (0.05, 0.06), (0.046, 0.05), (0.05, 0.055)])
        y = side * 0.15 * s
        leg((-0.42 * s, y, 0.75 * W), [(-0.36 * s, y, 0.47 * W), (-0.52 * s + jig[2], y * 0.9, 0.30 * W),
                                       (-0.47 * s + jig[3], y * 0.85, 0.07 * W), (-0.45 * s + jig[3], y * 0.85, 0.0)],
            [(0.13, 0.21), (0.085, 0.13), (0.05, 0.07), (0.046, 0.05), (0.05, 0.055)])
    if not young:
        blob(buf, (-0.33 * s, 0, 0.44 * W), (0.12 * s, 0.10 * s, 0.07 * W), 0, _mix(base, (0.45, 0.28, 0.22), 0.6))
    # Tail with a switch.
    tail = [(-0.66 * s, 0, 0.95 * W), (-0.71 * s, 0, 0.86 * W), (-0.72 * s, 0, 0.55 * W), (-0.70 * s, 0.02, 0.33 * W)]
    loft(buf, tail, np.array([0.035, 0.022, 0.016, 0.014]) * s, np.array([0.035, 0.022, 0.016, 0.014]) * s, 0,
         base, sides=6, ref=(1, 0, 0))
    blob(buf, (-0.70 * s, 0.02, 0.28 * W), (0.035 * s, 0.035 * s, 0.08 * W), 0, dark, lat=5, lon=8)

    # Neck from the shoulder to the poll, with a dewlap below.
    if pose == "graze":
        poll = np.array([0.90 * s, 0, 0.46 * W])
        head_ang = math.radians(-85)
        neck = [np.array([0.50 * s, 0, 0.80 * W]), np.array([0.70 * s, 0, 0.68 * W]), poll + [-0.04 * s, 0, 0.06 * W]]
    else:
        poll = np.array([0.86 * s, 0, 1.02 * W])
        head_ang = math.radians(-58 + rng.normal(0, 6))
        neck = [np.array([0.50 * s, 0, 0.80 * W]), np.array([0.70 * s, 0, 0.92 * W]), poll + [-0.04 * s, 0, -0.02 * W]]
    loft(buf, neck, np.array([0.15, 0.12, 0.09]) * s, np.array([0.24, 0.17, 0.12]) * W, 0, lambda i, t, p: hide(p),
         sides=14, ref=(0, 0, 1))
    dew = [np.array([0.62 * s, 0, 0.58 * W]), 0.5 * (neck[1] + neck[2]) + [0, 0, -0.12 * W]]
    loft(buf, dew, np.array([0.035, 0.025]) * s, np.array([0.08, 0.05]) * W, 0, base, sides=8, ref=(0, 0, 1))

    # Head built at a reference angle of -60 degrees, then turned to head_ang about the poll.
    head = Buf()
    ref_ang = math.radians(-60)
    hd = np.array([math.cos(ref_ang), 0, math.sin(ref_ang)])
    L = 0.42 * s
    hp = [poll + hd * L * t for t in (0.0, 0.22, 0.55, 0.85, 1.0)]
    hw = np.array([0.085, 0.10, 0.075, 0.068, 0.045]) * s
    hb = np.array([0.10, 0.10, 0.085, 0.078, 0.05]) * s

    def head_col(i, t, p):
        if i >= 4:
            return np.array([0.035, 0.03, 0.03])  # nose
        if i == 3:
            return light  # light muzzle ring (aesthetic choice, see the module docstring)
        if aurochs:
            return _mix(base, dark, 0.55)
        return _mix(base, dark, 0.25 * (i == 2))

    loft(head, hp, hw, hb, 0, head_col, sides=14, ref=(0, 0, 1))
    up = np.array([0.0, 0, 1])
    brow = np.array([math.cos(ref_ang + math.pi / 2), 0, math.sin(ref_ang + math.pi / 2)])
    for side in (-1, 1):
        eye = poll + hd * L * 0.28 + np.array([0, side * 0.095 * s, 0]) + brow * 0.03 * s
        blob(head, eye, (0.02 * s, 0.015 * s, 0.02 * s), 0, np.array([0.02, 0.015, 0.012]), lat=4, lon=6)
        blob(head, poll + np.array([0, side * 0.15 * s, 0]) + up * 0.02 * s - hd * 0.02,
             (0.035 * s, 0.075 * s, 0.022 * s), 0, base, lat=4, lon=8)
        hl = (0.6 if young else 1.0) * s * rng.uniform(0.85, 1.1)
        b0 = poll + np.array([0, side * 0.07 * s, 0]) + up * 0.05 * s
        # Lyre-shaped: out sideways, then up and a little forward.
        horn = [b0] + [b0 + np.array([fx, side * fy, fz]) * hl
                       for fx, fy, fz in ((0.0, 0.09, 0.02), (0.01, 0.16, 0.10), (0.04, 0.17, 0.20), (0.07, 0.13, 0.27))]
        hc = [_mix((0.50, 0.44, 0.34), (0.03, 0.025, 0.02), t) for t in (0.0, 0.2, 0.5, 0.8, 1.0)]
        loft(head, horn, np.array([0.030, 0.024, 0.018, 0.012, 0.004]) * s,
             np.array([0.030, 0.024, 0.018, 0.012, 0.004]) * s, 0, np.array(hc), sides=8, ref=(1, 0, 0))
    buf.merge(head, lambda v: _rot_y(v, poll, -(head_ang - ref_ang)))
    return buf.arrays()


# ----------------------------------------------------------------------------- sheep
FLEECE = [(0.055, 0.033, 0.020), (0.030, 0.025, 0.020), (0.12, 0.08, 0.05), (0.075, 0.045, 0.028)]


def sheep(seed, pose=None):
    """Small primitive sheep, 0.50 m at the withers (bible: 45-60 cm in pre-Roman castros).

    Ewes hornless, as at La Campa Torres; rams with curled horns. Dark brown fleece with a
    lighter belly, like the Soay sheep, is a reconstruction (ganado-rebanos-y-manejo.md).
    Material 0 with vertex colour.
    """
    rng = np.random.default_rng(seed)
    ram = seed % 5 == 0
    if pose is None:
        pose = "graze" if rng.uniform() < 0.65 else "up"
    W = 0.50 * rng.uniform(0.92, 1.08) * (1.08 if ram else 1.0)
    s = W / 0.50
    wool = np.asarray(FLEECE[rng.integers(0, len(FLEECE))], float) * rng.uniform(0.9, 1.1)
    belly = _mix(wool, (0.25, 0.20, 0.14), 0.35)
    dark = np.array([0.03, 0.024, 0.02])
    buf = Buf()
    # Barrel of wool: short and round, lumpy.
    xs = np.array([-0.32, -0.27, -0.15, 0.0, 0.15, 0.26, 0.31]) * s
    top = np.array([0.90, 1.02, 1.06, 1.05, 1.05, 1.02, 0.92]) * W
    bot = np.array([0.70, 0.56, 0.48, 0.46, 0.48, 0.56, 0.70]) * W
    hw = np.array([0.08, 0.16, 0.20, 0.21, 0.20, 0.16, 0.09]) * s
    pts = [np.array([x, 0, (t + b) / 2]) for x, t, b in zip(xs, top, bot)]
    ph = rng.uniform(0, 6.28, 3)

    def fleece(i, t):
        return 1.0 + 0.07 * math.sin(5 * t + ph[0] + i * 1.7) + 0.04 * math.sin(11 * t + ph[1] - 2 * i)

    loft(buf, pts, hw, (top - bot) / 2, 0, lambda i, t, p: belly if math.sin(t) < -0.75 else wool, sides=20,
         square=2.2, wobble=fleece)
    for _ in range(7):  # tufts that break the outline
        x = rng.uniform(-0.25, 0.22) * s
        a = rng.uniform(0.15, math.pi - 0.15)
        y = math.cos(a) * 0.19 * s
        z = (0.76 + 0.27 * math.sin(a)) * W
        r = rng.uniform(0.05, 0.08) * s
        blob(buf, (x, y, z), (r * 1.3, r, r * 0.8), 0, wool * rng.uniform(0.85, 1.15), lat=4, lon=8)
    for fx, side in ((0.20, -1), (0.20, 1), (-0.21, -1), (-0.21, 1)):
        x0, y0 = fx * s + rng.normal(0, 0.01), side * 0.075 * s
        leg = [np.array([x0, y0, 0.55 * W]), np.array([x0 + 0.01, y0, 0.28 * W]), np.array([x0 + 0.015, y0, 0.0])]
        loft(buf, leg, np.array([0.04, 0.018, 0.016]) * s, np.array([0.045, 0.02, 0.018]) * s, 0,
             np.array([wool, dark, dark * 0.6]), sides=8, ref=(1, 0, 0))
    loft(buf, [np.array([-0.31 * s, 0, 0.90 * W]), np.array([-0.36 * s, 0, 0.72 * W])], np.array([0.035, 0.02]) * s,
         np.array([0.035, 0.02]) * s, 0, wool, sides=6)
    if pose == "graze":
        poll = np.array([0.38 * s, 0, 0.34 * W])
        ang = math.radians(-82)
    else:
        poll = np.array([0.38 * s, 0, 1.10 * W])
        ang = math.radians(-48 + rng.normal(0, 5))
    base = np.array([0.25 * s, 0, 0.84 * W])
    loft(buf, [base, 0.5 * (base + poll) + np.array([0.02, 0, 0.02]) * s, poll],
         np.array([0.075, 0.055, 0.04]) * s, np.array([0.09, 0.065, 0.045]) * s, 0, wool, sides=10)

    # Head, ears and horns at a reference angle of -50 degrees, then turned about the poll.
    head = Buf()
    ref_ang = math.radians(-50)
    hd = np.array([math.cos(ref_ang), 0, math.sin(ref_ang)])
    L = 0.15 * s
    face = _mix(wool, dark, 0.4)
    loft(head, [poll + hd * L * t for t in (0.0, 0.4, 0.85, 1.0)], np.array([0.040, 0.038, 0.026, 0.015]) * s,
         np.array([0.050, 0.045, 0.030, 0.017]) * s, 0,
         np.array([face, face, _mix(face, (0.30, 0.26, 0.21), 0.35), dark]), sides=10)
    for side in (-1, 1):
        blob(head, poll + np.array([-0.01, side * 0.055 * s, 0.005]), (0.018 * s, 0.04 * s, 0.01 * s), 0, face,
             lat=3, lon=6)
        blob(head, poll + hd * L * 0.35 + np.array([0, side * 0.035 * s, 0.015 * s]), (0.008 * s,) * 3, 0,
             dark * 0.5, lat=3, lon=6)
        if ram:
            c = poll + np.array([-0.01, side * 0.04 * s, 0.03 * s])
            d0 = np.array([-0.5, 0, 0.85])
            nrm = np.array([-0.85, 0, -0.5])
            r = 0.045 * s
            a = np.linspace(0, 1.6 * math.pi, 9)
            horn = [c + r * nrm + r * (1 - 0.15 * ak) * (-nrm * math.cos(ak) + d0 * math.sin(ak))
                    + np.array([0, side * 0.045 * s * ak / a[-1], 0]) for ak in a]
            loft(head, horn, np.linspace(0.018, 0.006, 9) * s, np.linspace(0.018, 0.006, 9) * s, 0,
                 np.array([_mix((0.30, 0.26, 0.20), (0.10, 0.08, 0.06), t) for t in np.linspace(0, 1, 9)]),
                 sides=6, ref=(0, 1, 0))
    buf.merge(head, lambda v: _rot_y(v, poll, -(ang - ref_ang)))
    return buf.arrays()


# ----------------------------------------------------------------------------- pig, goat, dog
# docs/arte/biblia-visual.md §3.4. None has a pre-Roman size from the north-west except the goat
# (64.4 cm in one Romanised castro, ganado-rebanos-y-manejo.md); the rest is a reconstruction.
PIG_COAT = [(0.035, 0.028, 0.022), (0.050, 0.038, 0.028), (0.028, 0.024, 0.022), (0.065, 0.045, 0.030)]
GOAT_COAT = [(0.030, 0.024, 0.020), (0.085, 0.055, 0.032), (0.14, 0.11, 0.08), (0.055, 0.040, 0.030)]
DOG_COAT = [(0.16, 0.10, 0.05), (0.07, 0.05, 0.035), (0.20, 0.15, 0.09), (0.035, 0.03, 0.027)]


def _legs(buf, rng, s, W, fx, bx, half_y, top_f, top_b, radii_f, radii_b, cols, hock=0.06):
    """Four legs: straight front, angled hock behind. radii are per-joint (side, front) pairs."""
    for side in (-1, 1):
        y = side * half_y
        j = rng.normal(0, 0.012, 2) * s
        front = [(fx, y, top_f * W), (fx - 0.01 * s, y, 0.45 * W), (fx + j[0], y * 0.95, 0.22 * W),
                 (fx + j[0] + 0.01 * s, y * 0.95, 0.04 * W), (fx + j[0] + 0.02 * s, y * 0.95, 0.0)]
        back = [(bx, y, top_b * W), (bx + 0.05 * s, y, 0.50 * W), (bx - hock * s + j[1], y * 0.92, 0.27 * W),
                (bx - hock * s * 0.6 + j[1], y * 0.9, 0.04 * W), (bx - hock * s * 0.4 + j[1], y * 0.9, 0.0)]
        for path, radii in ((front, radii_f), (back, radii_b)):
            r = np.asarray(radii, float) * s
            loft(buf, [np.asarray(p, float) for p in path], r[:, 0], r[:, 1], 0, np.asarray(cols, float),
                 sides=8, ref=(1, 0, 0))


def pig(seed, pose=None):
    """Iron Age pig 'like a wild boar': dark, bristly, with a crest, long snout and long legs,
    about 40 kg (bible §3.4). 0.58 m at the withers is a reconstruction (no measurement).
    Material 0 with vertex colour."""
    rng = np.random.default_rng(seed)
    if pose is None:
        pose = "root" if rng.uniform() < 0.6 else "up"
    W = 0.58 * rng.uniform(0.92, 1.06)
    s = W / 0.58
    coat = np.asarray(PIG_COAT[rng.integers(0, len(PIG_COAT))], float) * rng.uniform(0.9, 1.15)
    grizzle = _mix(coat, (0.16, 0.13, 0.10), 0.35)
    dark = coat * 0.55
    buf = Buf()
    # Deep, narrow forequarters and a back that falls to the rump (boar silhouette).
    xs = np.array([-0.40, -0.36, -0.25, -0.08, 0.10, 0.24, 0.32]) * s
    top = np.array([0.80, 0.88, 0.91, 0.95, 1.00, 1.00, 0.90]) * W
    bot = np.array([0.62, 0.52, 0.46, 0.44, 0.45, 0.50, 0.58]) * W
    hw = np.array([0.07, 0.13, 0.15, 0.155, 0.15, 0.13, 0.09]) * s
    pts = [np.array([x, 0, (t + b) / 2]) for x, t, b in zip(xs, top, bot)]
    ph = rng.uniform(0, 6.28)

    def bristle(i, t):
        return 1.0 + 0.05 * math.sin(9 * t + ph + i * 2.1)

    loft(buf, pts, hw, (top - bot) / 2, 0, lambda i, t, p: grizzle if math.sin(t) > 0.2 and (i + int(t * 3)) % 3 == 0
         else coat, sides=16, square=2.3, wobble=bristle)
    # Crest of long bristles along the spine, highest over the shoulders.
    for k in range(22):
        x = (-0.30 + k * 0.028 + rng.normal(0, 0.006)) * s
        h = (0.02 + 0.035 * math.exp(-((x / s - 0.12) / 0.16) ** 2)) * s * rng.uniform(0.7, 1.2)
        zt = float(np.interp(x, xs, top))
        loft(buf, [np.array([x, 0, zt - 0.01 * s]), np.array([x - 0.025 * s, rng.normal(0, 0.006), zt + h])],
             np.array([0.008, 0.002]) * s, np.array([0.016, 0.004]) * s, 0, dark, sides=4, ref=(1, 0, 0))
    _legs(buf, rng, s, W, 0.22 * s, -0.27 * s, 0.075 * s, 0.62, 0.66,
          [(0.06, 0.07), (0.035, 0.04), (0.022, 0.026), (0.02, 0.022), (0.022, 0.026)],
          [(0.07, 0.10), (0.04, 0.055), (0.022, 0.028), (0.02, 0.022), (0.022, 0.026)],
          [coat, coat, dark, dark, (0.02, 0.018, 0.016)], hock=0.04)
    # Straight tail with a tuft.
    loft(buf, [np.array([-0.39 * s, 0, 0.80 * W]), np.array([-0.43 * s, 0, 0.66 * W]), np.array([-0.43 * s, 0, 0.52 * W])],
         np.array([0.014, 0.010, 0.008]) * s, np.array([0.014, 0.010, 0.008]) * s, 0, dark, sides=5)
    blob(buf, (-0.43 * s, 0, 0.50 * W), (0.012 * s, 0.012 * s, 0.035 * W), 0, dark, lat=4, lon=6)
    # Head: long wedge to a flat snout disc; rooting heads go down to the ground.
    poll = np.array([0.36 * s, 0, 0.84 * W])
    ang = math.radians(-62 if pose == "root" else -22 + rng.normal(0, 5))
    head = Buf()
    ref_ang = math.radians(-30)
    hd = np.array([math.cos(ref_ang), 0, math.sin(ref_ang)])
    L = 0.29 * s
    hp = [poll + hd * L * t for t in (0.0, 0.25, 0.55, 0.85, 1.0)]
    loft(head, hp, np.array([0.10, 0.09, 0.065, 0.045, 0.042]) * s, np.array([0.13, 0.11, 0.075, 0.05, 0.045]) * s,
         0, np.array([coat, coat, coat, dark, (0.10, 0.07, 0.06)]), sides=12)
    up = np.array([-math.sin(ref_ang), 0, math.cos(ref_ang)])
    for side in (-1, 1):
        blob(head, poll + hd * L * 0.3 + up * 0.05 * s + np.array([0, side * 0.06 * s, 0]), (0.01 * s,) * 3, 0,
             np.array([0.01, 0.008, 0.007]), lat=3, lon=6)
        ear = [poll + up * 0.07 * s + np.array([0, side * 0.05 * s, 0]),
               poll + up * 0.15 * s + np.array([-0.03 * s, side * 0.08 * s, 0])]
        loft(head, ear, np.array([0.03, 0.004]) * s, np.array([0.012, 0.003]) * s, 0, dark, sides=6)
    buf.merge(head, lambda v: _rot_y(v, poll, -(ang - ref_ang)))
    return buf.arrays()


def goat(seed, pose=None):
    """Rustic hill goat, 0.64 m at the withers (64.4 cm, one animal from a Romanised castro:
    Pérez Rama et al. 2015, via ganado-rebanos-y-manejo.md). Scimitar horns, beard and coat
    colours are a reconstruction. Material 0 with vertex colour."""
    rng = np.random.default_rng(seed)
    if pose is None:
        pose = "graze" if rng.uniform() < 0.5 else "up"
    kid = seed % 6 == 5
    W = 0.64 * rng.uniform(0.94, 1.05) * (0.65 if kid else 1.0)
    s = W / 0.64
    coat = np.asarray(GOAT_COAT[rng.integers(0, len(GOAT_COAT))], float) * rng.uniform(0.9, 1.1)
    pale = _mix(coat, (0.30, 0.25, 0.19), 0.45)
    dark = coat * 0.5
    two_tone = rng.uniform() < 0.4
    buf = Buf()
    xs = np.array([-0.34, -0.30, -0.18, 0.0, 0.16, 0.26, 0.32]) * s
    top = np.array([0.90, 0.98, 0.98, 0.96, 0.99, 1.00, 0.92]) * W
    bot = np.array([0.72, 0.58, 0.52, 0.50, 0.52, 0.57, 0.66]) * W
    hw = np.array([0.07, 0.12, 0.15, 0.16, 0.15, 0.12, 0.08]) * s

    def col(i, t, p):
        if math.sin(t) < -0.6:
            return pale
        if two_tone and p[0] > 0.12 * s:
            return pale
        return coat

    loft(buf, [np.array([x, 0, (t + b) / 2]) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2, 0, col,
         sides=14, square=2.2)
    _legs(buf, rng, s, W, 0.22 * s, -0.24 * s, 0.065 * s, 0.70, 0.74,
          [(0.05, 0.06), (0.03, 0.035), (0.02, 0.022), (0.018, 0.019), (0.02, 0.022)],
          [(0.06, 0.09), (0.035, 0.05), (0.02, 0.024), (0.018, 0.019), (0.02, 0.022)],
          [coat, coat, dark, dark, (0.02, 0.018, 0.016)], hock=0.05)
    # Short tail held up.
    loft(buf, [np.array([-0.33 * s, 0, 0.93 * W]), np.array([-0.38 * s, 0, 1.02 * W])], np.array([0.02, 0.012]) * s,
         np.array([0.02, 0.012]) * s, 0, dark, sides=5)
    if pose == "graze":
        poll = np.array([0.42 * s, 0, 0.42 * W])
        ang = math.radians(-80)
    else:
        poll = np.array([0.38 * s, 0, 1.16 * W])
        ang = math.radians(-50 + rng.normal(0, 6))
    base = np.array([0.27 * s, 0, 0.88 * W])
    loft(buf, [base, 0.5 * (base + poll) + np.array([0.02, 0, 0.01]) * s, poll], np.array([0.06, 0.045, 0.035]) * s,
         np.array([0.09, 0.06, 0.045]) * s, 0, pale if two_tone else coat, sides=10)
    head = Buf()
    ref_ang = math.radians(-50)
    hd = np.array([math.cos(ref_ang), 0, math.sin(ref_ang)])
    up = np.array([-math.sin(ref_ang), 0, math.cos(ref_ang)])
    L = 0.20 * s
    face = pale if two_tone else coat
    loft(head, [poll + hd * L * t for t in (0.0, 0.4, 0.85, 1.0)], np.array([0.040, 0.035, 0.022, 0.014]) * s,
         np.array([0.050, 0.042, 0.028, 0.016]) * s, 0, np.array([face, face, _mix(face, dark, 0.4), dark]), sides=10)
    # Beard under the chin.
    chin = poll + hd * L * 0.8 - up * 0.025 * s
    loft(head, [chin, chin - up * 0.04 * s + hd * -0.01 * s, chin - up * 0.075 * s - hd * 0.015 * s],
         np.array([0.012, 0.010, 0.004]) * s, np.array([0.012, 0.010, 0.004]) * s, 0, dark, sides=5)
    for side in (-1, 1):
        blob(head, poll + hd * L * 0.3 + up * 0.03 * s + np.array([0, side * 0.035 * s, 0]), (0.008 * s,) * 3, 0,
             np.array([0.02, 0.015, 0.01]), lat=3, lon=6)
        ear = [poll + np.array([0, side * 0.04 * s, 0]), poll + np.array([0, side * 0.10 * s, -0.02 * s]) - hd * 0.01]
        loft(head, ear, np.array([0.02, 0.006]) * s, np.array([0.008, 0.003]) * s, 0, face, sides=6)
        if not kid:
            b0 = poll + up * 0.035 * s + np.array([0, side * 0.025 * s, 0]) + hd * 0.02 * s
            horn = [b0 + (up * a + (-hd) * b + np.array([0, side * c, 0])) * s
                    for a, b, c in ((0, 0, 0), (0.045, 0.02, 0.01), (0.07, 0.055, 0.02), (0.075, 0.095, 0.03), (0.06, 0.13, 0.035))]
            hc = [_mix((0.28, 0.24, 0.18), (0.06, 0.05, 0.04), t) for t in np.linspace(0, 1, 5)]
            loft(head, horn, np.array([0.018, 0.015, 0.011, 0.007, 0.002]) * s,
                 np.array([0.022, 0.017, 0.012, 0.008, 0.002]) * s, 0, np.array(hc), sides=6, ref=(0, 1, 0))
    buf.merge(head, lambda v: _rot_y(v, poll, -(ang - ref_ang)))
    return buf.arrays()


def dog(seed, pose=None):
    """Medium-sized dog with no recognisable modern breed: present but sporadic at La Campa Torres,
    'of medium size' (Liesau and García 2005, via ganado-rebanos-y-manejo.md). 0.50 m at the
    withers, coat and ears are a reconstruction. Material 0 with vertex colour."""
    rng = np.random.default_rng(seed)
    if pose is None:
        pose = "stand"
    W = 0.50 * rng.uniform(0.94, 1.06)
    s = W / 0.50
    coat = np.asarray(DOG_COAT[rng.integers(0, len(DOG_COAT))], float) * rng.uniform(0.9, 1.1)
    pale = _mix(coat, (0.32, 0.27, 0.20), 0.4)
    dark = coat * 0.5
    buf = Buf()
    # Deep chest, tucked-up loin.
    xs = np.array([-0.30, -0.26, -0.14, 0.02, 0.16, 0.25, 0.30]) * s
    top = np.array([0.90, 0.95, 0.95, 0.96, 1.00, 1.00, 0.93]) * W
    bot = np.array([0.74, 0.66, 0.66, 0.60, 0.50, 0.50, 0.62]) * W
    hw = np.array([0.06, 0.09, 0.09, 0.10, 0.11, 0.10, 0.07]) * s
    loft(buf, [np.array([x, 0, (t + b) / 2]) for x, t, b in zip(xs, top, bot)], hw, (top - bot) / 2, 0,
         lambda i, t, p: pale if math.sin(t) < -0.6 else coat, sides=14, square=2.1)
    _legs(buf, rng, s, W, 0.20 * s, -0.22 * s, 0.06 * s, 0.66, 0.74,
          [(0.05, 0.06), (0.03, 0.034), (0.022, 0.025), (0.02, 0.022), (0.026, 0.034)],
          [(0.06, 0.09), (0.035, 0.05), (0.022, 0.026), (0.02, 0.022), (0.026, 0.034)],
          [coat, coat, coat, pale, pale], hock=0.05)
    # Tail: low, then curving up.
    tail = [np.array([-0.30 * s, 0, 0.90 * W]), np.array([-0.38 * s, 0, 0.78 * W]), np.array([-0.45 * s, 0, 0.74 * W]),
            np.array([-0.50 * s, 0, 0.82 * W])]
    loft(buf, tail, np.array([0.03, 0.04, 0.035, 0.01]) * s, np.array([0.03, 0.04, 0.035, 0.01]) * s, 0, coat,
         sides=6)
    neck0 = np.array([0.26 * s, 0, 0.92 * W])
    poll = np.array([0.40 * s, 0, (1.12 if pose == "stand" else 0.92) * W])
    loft(buf, [neck0, 0.5 * (neck0 + poll) + np.array([0.01, 0, 0]) * s, poll], np.array([0.08, 0.065, 0.055]) * s,
         np.array([0.10, 0.08, 0.06]) * s, 0, coat, sides=10)
    head = Buf()
    ang = math.radians(-12 + rng.normal(0, 5))
    hd = np.array([math.cos(ang), 0, math.sin(ang)])
    up = np.array([-math.sin(ang), 0, math.cos(ang)])
    L = 0.20 * s
    loft(head, [poll - hd * 0.04 * s + hd * L * t for t in (0.0, 0.3, 0.55, 0.85, 1.0)],
         np.array([0.055, 0.06, 0.04, 0.03, 0.022]) * s, np.array([0.06, 0.06, 0.04, 0.03, 0.024]) * s, 0,
         np.array([coat, coat, coat, dark, (0.015, 0.012, 0.01)]), sides=10)
    for side in (-1, 1):
        blob(head, poll + hd * L * 0.3 + up * 0.03 * s + np.array([0, side * 0.035 * s, 0]), (0.008 * s,) * 3, 0,
             np.array([0.015, 0.01, 0.008]), lat=3, lon=6)
        ear = [poll + up * 0.04 * s + np.array([0, side * 0.035 * s, 0]),
               poll + up * 0.10 * s + np.array([0, side * 0.045 * s, 0]) - hd * 0.01 * s]
        loft(head, ear, np.array([0.03, 0.003]) * s, np.array([0.012, 0.003]) * s, 0, dark, sides=6)
    buf.merge(head)
    return buf.arrays()
