"""Human figures for close-ups (portraits and the «Tú» figure, maqueta v4, menus.md §21).

The low-detail people of creatures.py are fine at 20 m, but a bust needs a real face. This module
builds people on the MakeHuman base mesh (hm08) and its default skeleton and weights, which the
MakeHuman project released as CC0 (docs/licencias.md). Nothing else of MakeHuman is used: the
skin, eyes, hair, beard, clothes and props are made here, procedurally, after
docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md (all of it a reconstruction).

The assets are downloaded once into a cache (MH_CACHE, default /tmp/mh-cache) from
raw.githubusercontent.com; they are not stored in the repository.

Pipeline (numpy, then Blender):
  shape(sex, age, ...)   base mesh + macro targets (sex, age, lean build) + small face warps
  pose(fig, spec)        linear blend skinning with the MakeHuman weights (arms down, stoop...)
  to_blender(fig)        metres, Z up, facing -Y, feet on the ground
Coordinates of the base mesh: decimetres, Y up, facing +Z, the character's left on +X.
"""
import json
import math
import os
import urllib.request

import numpy as np

CACHE = os.environ.get("MH_CACHE", "/tmp/mh-cache")
RAW = "https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/"
MACRO = "targets/macrodetails/"


def _files():
    out = ["3dobjs/base.obj", "rigs/default.mhskel", "rigs/default_weights.mhw"]
    for g in ("female", "male"):
        for a in ("child", "young", "old"):
            out.append(f"{MACRO}caucasian-{g}-{a}.target")
        for a in ("young", "old"):
            out.append(f"{MACRO}universal-{g}-{a}-maxmuscle-minweight.target")
    return out


def fetch():
    """Download the CC0 assets into the cache if they are not there yet."""
    os.makedirs(CACHE, exist_ok=True)
    for rel in _files():
        dst = os.path.join(CACHE, os.path.basename(rel))
        if not os.path.exists(dst):
            with urllib.request.urlopen(RAW + rel, timeout=120) as r:
                data = r.read()
            open(dst, "wb").write(data)
    return CACHE


_BASE = None


def base():
    """Parsed base mesh, skeleton and weights (cached)."""
    global _BASE
    if _BASE is not None:
        return _BASE
    fetch()
    V, groups, g = [], {}, None
    for line in open(os.path.join(CACHE, "base.obj")):
        if line.startswith("v "):
            V.append([float(x) for x in line.split()[1:4]])
        elif line.startswith("g "):
            g = line.split()[1]
        elif line.startswith("f "):
            groups.setdefault(g, []).append([int(t.split("/")[0]) - 1 for t in line.split()[1:]])
    V = np.array(V)
    sk = json.load(open(os.path.join(CACHE, "default.mhskel")))
    wt = json.load(open(os.path.join(CACHE, "default_weights.mhw")))["weights"]
    names = list(sk["bones"].keys())
    # Topological order: parents first.
    order, seen = [], set()

    def visit(b):
        if b in seen:
            return
        p = sk["bones"][b]["parent"]
        if p:
            visit(p)
        seen.add(b)
        order.append(b)
    for b in names:
        visit(b)
    idx = {b: i for i, b in enumerate(order)}
    W = np.zeros((len(V), len(order)), np.float32)
    for b, lst in wt.items():
        if b in idx:
            for vi, w in lst:
                W[vi, idx[b]] = w
    s = W.sum(1, keepdims=True)
    W /= np.where(s > 0, s, 1)
    _BASE = dict(V=V, groups=groups, joints=sk["joints"], bones=sk["bones"], order=order, W=W)
    return _BASE


def _target(name):
    path = os.path.join(CACHE, name + ".target")
    d = np.zeros((len(base()["V"]), 3))
    for line in open(path):
        if line[:1] in "#\n" or not line.strip():
            continue
        p = line.split()
        d[int(p[0])] = [float(p[1]), float(p[2]), float(p[3])]
    return d


_TCACHE = {}


def target(name):
    if name not in _TCACHE:
        _TCACHE[name] = _target(name)
    return _TCACHE[name]


def _age_weights(age):
    """MakeHuman's age axis: child 11, young 25, old 90 (no baby target here: under 11, child)."""
    if age <= 11:
        return {"child": 1.0}
    if age < 25:
        t = (age - 11) / 14
        return {"child": 1 - t, "young": t}
    t = min(1.0, (age - 25) / 65)
    return {"young": 1 - t, "old": t}


def gauss(P, c, s):
    """Anisotropic Gaussian window: s = (sx, sy, sz) in decimetres."""
    d = (P - np.asarray(c)) / np.asarray(s)
    return np.exp(-0.5 * (d * d).sum(1))


def landmarks(V):
    """A few face landmarks of a shaped mesh, from its helper groups (decimetres)."""
    G = base()["groups"]

    def centre(g):
        ids = np.unique(np.concatenate([np.array(f) for f in G[g]]))
        return V[ids].mean(0), ids
    le, lids = centre("helper-l-eye")
    re_, _ = centre("helper-r-eye")
    ut, _ = centre("helper-upper-teeth")
    lt, _ = centre("helper-lower-teeth")
    body = np.unique(np.concatenate([np.array(f) for f in G["body"]]))
    P = V[body]
    eye = (le + re_) / 2
    near = (np.abs(P[:, 0]) < 0.06) & (P[:, 1] > eye[1] - 0.9) & (P[:, 1] < eye[1])
    nose = P[near][np.argmax(P[near][:, 2])]
    mouth = (ut + lt) / 2
    eye_r = float(np.ptp(V[lids][:, 1]) / 2)
    return dict(eye_l=le, eye_r=re_, eye=eye, nose=nose, mouth=mouth, eye_radius=eye_r)


def shape(sex, age, lean=0.35, face=None):
    """Shaped rest mesh (decimetres). face: dict of small warps, each about -1..1:
    nose_w, nose_len, jaw_w, cheek, brow, lips, face_len, chin."""
    B = base()
    g = "male" if sex == "M" else "female"
    V = B["V"].copy()
    aw = _age_weights(age)
    for a, w in aw.items():
        V += w * target(f"caucasian-{g}-{a}")
    # Wiry build: "gente baja y fibrosa" (indumentaria-y-aspecto.md §2.7).
    for a, w in aw.items():
        a2 = "young" if a == "child" else a
        V += lean * w * (0.5 if a == "child" else 1.0) * target(f"universal-{g}-{a2}-maxmuscle-minweight")
    f = {k: 1.8 * v for k, v in (face or {}).items()}   # warps strong enough to tell people apart
    if f:
        L = landmarks(V)
        e, n, m = L["eye"], L["nose"], L["mouth"]
        head = (V[:, 1] > m[1] - 1.6) & (V[:, 2] > e[2] - 2.0)
        P = V
        dz = np.zeros(len(V))
        if f.get("nose_w"):
            w = gauss(P, n + [0, 0.15, -0.25], (0.35, 0.45, 0.35)) * head
            V[:, 0] += f["nose_w"] * 0.22 * w * V[:, 0] / 0.2 * 0.2
        if f.get("nose_len"):
            w = gauss(P, n + [0, 0.1, -0.1], (0.25, 0.4, 0.3)) * head
            dz += f["nose_len"] * 0.08 * w
        if f.get("brow"):
            w = gauss(P, e + [0, 0.3, 0.25], (0.7, 0.18, 0.3)) * head
            dz += f["brow"] * 0.06 * w
        if f.get("cheek"):
            for sgn in (-1, 1):
                w = gauss(P, e + [sgn * 0.55, -0.35, -0.05], (0.3, 0.3, 0.3)) * head
                V[:, 0] += sgn * f["cheek"] * 0.07 * w
                dz += f["cheek"] * 0.03 * w
        if f.get("lips"):
            w = gauss(P, m + [0, 0, 0.12], (0.35, 0.14, 0.2)) * head
            dz += f["lips"] * 0.05 * w
        if f.get("jaw_w"):
            w = gauss(P, m + [0, -0.35, -0.6], (1.2, 0.45, 0.6)) * head
            V[:, 0] += f["jaw_w"] * 0.12 * w * np.clip(V[:, 0] / 0.6, -1, 1)
        if f.get("chin"):
            w = gauss(P, m + [0, -0.55, 0.0], (0.4, 0.3, 0.35)) * head
            dz += f["chin"] * 0.07 * w
        if f.get("face_len"):
            k = np.clip((e[1] - V[:, 1]) / 1.4, 0, 1) * head * (V[:, 1] > m[1] - 1.2)
            V[:, 1] -= f["face_len"] * 0.12 * k
        V[:, 2] += dz
    return dict(V=V, sex=sex, age=age)


def _joint(V, name):
    return V[base()["joints"][name]].mean(0)


def _rot(axis, ang):
    axis = np.asarray(axis, float)
    axis = axis / np.linalg.norm(axis)
    x, y, z = axis
    c, s = math.cos(ang), math.sin(ang)
    C = 1 - c
    return np.array([[c + x * x * C, x * y * C - z * s, x * z * C + y * s],
                     [y * x * C + z * s, c + y * y * C, y * z * C - x * s],
                     [z * x * C - y * s, z * y * C + x * s, c + z * z * C]])


def _align(a, b):
    a = a / np.linalg.norm(a)
    b = b / np.linalg.norm(b)
    v = np.cross(a, b)
    s = np.linalg.norm(v)
    if s < 1e-9:
        return np.eye(3)
    return _rot(v, math.atan2(s, float(a @ b)))


def pose(fig, spec):
    """Pose a shaped figure. spec: {bone: ("aim", end_joint, direction) | ("rot", axis, degrees)},
    all in base-mesh world axes; rotations are about the bone head. Returns a new figure with
    the posed vertices and the bone transforms (for props)."""
    B = base()
    V = fig["V"]
    T = {}
    for b in B["order"]:
        info = B["bones"][b]
        h = _joint(V, info["head"])
        P = T[info["parent"]] if info["parent"] else np.eye(4)
        R = np.eye(3)
        if b in spec:
            sp = spec[b]
            if sp[0] == "aim":
                d_rest = _joint(V, sp[1]) - h
                want = P[:3, :3].T @ np.asarray(sp[2], float)
                R = _align(d_rest, want)
            else:
                R = _rot(sp[1], math.radians(sp[2]))
        A = np.eye(4)
        A[:3, :3] = R
        A[:3, 3] = h - R @ h
        T[b] = P @ A
    order = B["order"]
    W = B["W"]
    Vh = np.c_[V, np.ones(len(V))]
    out = np.zeros_like(V)
    for i, b in enumerate(order):
        w = W[:, i]
        nz = w > 0
        if nz.any():
            out[nz] += w[nz, None] * (Vh[nz] @ T[b].T)[:, :3]
    g = dict(fig)
    g["V"] = out
    g["T"] = T
    g["V_rest"] = V
    return g


def arms_down(fig, out_deg=7.0, fwd_deg=8.0, elbow_deg=12.0, sides=(1, -1), extra=None):
    """Spec for arms hanging by the sides (the base mesh is in an A pose)."""
    spec = {}
    for s in sides:
        L = "L" if s > 0 else "R"
        a = math.radians(out_deg)
        f = math.radians(fwd_deg)
        up = np.array([s * math.sin(a), -math.cos(a) * math.cos(f), math.sin(f) * math.cos(a)])
        spec[f"upperarm01.{L}"] = ("aim", f"lowerarm01.{L}____head", up)
        e = math.radians(fwd_deg + elbow_deg)
        lo = np.array([s * math.sin(a) * 0.6, -math.cos(e), math.sin(e)])
        spec[f"lowerarm01.{L}"] = ("aim", f"wrist.{L}____head", lo)
    if extra:
        spec.update(extra)
    return spec


def to_blender(fig, height=None):
    """Vertices in Blender metres (Z up, facing -Y, feet at Z=0), scaled to `height` (m) if given;
    also maps the bone transforms. Returns (V, scale function for any MH point array)."""
    V = fig["V"]
    G = base()["groups"]
    body = np.unique(np.concatenate([np.array(f) for f in G["body"]]))
    y0 = V[body, 1].min()
    top = V[body, 1].max()
    k = 0.1 if height is None else height / (top - y0)

    def conv(P):
        P = np.asarray(P, float)
        return np.stack([P[..., 0] * k, -P[..., 2] * k, (P[..., 1] - y0) * k], -1)
    return conv(V), conv


def group_faces(name):
    return base()["groups"][name]


def group_verts(name):
    return np.unique(np.concatenate([np.array(f) for f in base()["groups"][name]]))
