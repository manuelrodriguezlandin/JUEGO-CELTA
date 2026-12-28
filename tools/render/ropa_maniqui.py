"""Provisional clothes over Epic's mannequin (docs/arte/demo-arte.md, point 5, and Iria's §2.11): the studio's own.

Six garments, made here from scratch and released with the project (docs/licencias.md):
- Tunica_H: the short wool tunic of the men, to the knee, girt with a leather belt;
- Sayo_H: the men's sayo, a coarse cloak over the shoulders pinned on the right shoulder with a plain bronze brooch,
  with no hood, no collar and no lining (Strabo III 3, 7; Iria §2.11);
- Vestido_M: the long tunic of the women, to mid-calf, with a woven sash;
- Manto_M: the women's long mantle, pinned at the breast (a [RECONSTRUCCION]: the Greek does not name it);
- Tunica_Nino and Tunica_Nina: the undyed tunic of the children with a cord, to the knee and to mid-calf.
The colours and the patterns (bands, checks, a border at the hem) are not in the meshes: the material of Unreal draws
them from the position at rest (M_Lethes_Ropa, tools/unreal/ropa_crear.py) and ALethesPerson chooses them per person.

How they fit the mannequin. The cloud has no Unreal and no mannequin, so each garment is made over a stand-in body of
the same height (the CC0 MakeHuman base of humano.py: 180 cm for Manny, 170 for Quinn [SIN VERIFICAR], in the A pose of
the mannequin) and written as a static FBX in the mannequin's space (cm, looking along +Y in Unreal, the left on +X).
The manifest carries the joints of the stand-in; on the PC, tools/unreal/ropa_crear.py moves every vertex from those
joints to the real ones of SKM_Manny_Simple or SKM_Quinn_Simple (tools/unreal/ropa_ajuste.py, the same code tested
here), takes the skin weights from the body and applies the rules of the manifest (a skirt that does not split between
the legs, a cloak that follows the shoulders and not the hands). The cloaks are laid on the stand-in with the arms down
and taken back to the A pose with the same weights, so that they hang right when the idle animation lowers the arms.

  python tools/render/ropa_maniqui.py                 # FBX and manifest in game/Fuentes/Ropa
  python tools/render/ropa_maniqui.py --comprobar     # read the FBX again, the fit and the budget
  python tools/render/ropa_maniqui.py --render [--prueba]   # docs/capturas/render/ropa-maniqui.jpg (plano B)
  python tools/render/ropa_maniqui.py --lamina [--prueba]   # docs/capturas/render/ropa-maniqui-lamina.jpg (for Iria)

Needs bpy (Blender as a Python module) and numpy; the MakeHuman base is downloaded once by humano.py.
"""
import argparse
import json
import math
import os
import sys
import time

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools", "unreal"))
import humano  # noqa: E402
import ropa_ajuste  # noqa: E402

OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Ropa")
RENDER = os.path.join(ROOT, "docs", "capturas", "render", "ropa-maniqui.jpg")
LAMINA = os.path.join(ROOT, "docs", "capturas", "render", "ropa-maniqui-lamina.jpg")

# The two mannequins of the 5.9 pack (docs/tareas-pc.md 3.22): Manny stands 180 cm (the material of the people,
# cabanas_importar.py PEOPLE_CODE); Quinn's height is a guess until the PC measures it (the fit corrects it anyway).
BODIES = {
    "H": dict(sex="M", height=1.80, meshes=["SKM_Manny_Simple", "SKM_Manny"]),
    "M": dict(sex="F", height=1.70, meshes=["SKM_Quinn_Simple", "SKM_Quinn"]),
}

# Bones of Epic's mannequin used by the garments, and the MakeHuman bone whose transform stands for each.
UE_BONES = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head",
            "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
            "thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r"]
REP = {"pelvis": "root", "spine_01": "spine05", "spine_02": "spine04", "spine_03": "spine03", "spine_04": "spine02",
       "spine_05": "spine01", "neck_01": "neck01", "neck_02": "neck02", "head": "head"}
for _s, _S in (("l", "L"), ("r", "R")):
    REP.update({f"clavicle_{_s}": f"clavicle.{_S}", f"upperarm_{_s}": f"upperarm01.{_S}",
                f"lowerarm_{_s}": f"lowerarm01.{_S}", f"hand_{_s}": f"wrist.{_S}", f"thigh_{_s}": f"upperleg01.{_S}",
                f"calf_{_s}": f"lowerleg01.{_S}", f"foot_{_s}": f"foot.{_S}", f"ball_{_s}": f"toe1-1.{_S}"})

# The joints the fit moves the garments by (heads of these bones), in the order of ropa_ajuste.SEGMENTS.
FIT_JOINTS = ropa_ajuste.JOINTS

# Garment rules (the manifest carries them to Unreal): bones folded into others, the skirt mixed between the legs.
ARMS_TO_UPPER = {"lowerarm_l": "upperarm_l", "hand_l": "upperarm_l", "lowerarm_r": "upperarm_r", "hand_r": "upperarm_r"}
LEGS_TO_THIGH = {"calf_l": "thigh_l", "foot_l": "thigh_l", "ball_l": "thigh_l",
                 "calf_r": "thigh_r", "foot_r": "thigh_r", "ball_r": "thigh_r"}
HEAD_TO_CHEST = {"neck_01": "spine_05", "neck_02": "spine_05", "head": "spine_05"}
LEGS_TO_PELVIS = {k: "pelvis" for k in ("thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r")}
TUNIC_FOLD = {**ARMS_TO_UPPER, **LEGS_TO_THIGH, **HEAD_TO_CHEST}
CLOAK_FOLD = {"hand_l": "lowerarm_l", "hand_r": "lowerarm_r", **LEGS_TO_PELVIS, **HEAD_TO_CHEST,
              "spine_01": "spine_03", "spine_02": "spine_03"}
# the cloak over the arm follows the forearm only half: the hand does not tear through it at every step, and a raised
# forearm does not pull it like a sleeve
CLOAK_HALF = {"lowerarm_l": ("upperarm_l", 0.5), "lowerarm_r": ("upperarm_r", 0.5)}

# hem, sleeve, belt: heights in cm of the stand-in (the fit moves them with the knees and the waist).
PIECES = [
    dict(name="Tunica_H", body="H", kind="tunic", layer="debajo", hem=56.0, sleeve=0.48, belt="Cinto", belt_z=104.0,
         flare=0.20, folds=1.0,
         ficha="Túnica corta de lana hasta la rodilla, con manga corta y ceñida con un cinturón de cuero (biblia §2.2). "
               "[RECONSTRUCCIÓN]: Estrabón deja sitio a una prenda bajo el sayo; las estatuas llevan una ceñida."),
    dict(name="Sayo_H", body="H", kind="cloak", layer="encima", z_top=152.5, hem=60.0, back_drop=7.0, gap_deg=95.0,
         gap_centre=-92.0, gap_centre_hem=-48.0, top_gap=0.22, brooch=True, offset=1.0, over="Tunica_H",
         ficha="Sayo: paño de lana basta sobre los hombros, prendido en el hombro derecho con una fíbula de bronce "
               "de arco y resorte, sin capucha, sin cuello y sin forro (Estrabón III 3, 7; Iria §2.11). La medida, por "
               "la capa de Gerum [RECONSTRUCCIÓN]."),
    dict(name="Vestido_M", body="M", kind="tunic", layer="debajo", hem=27.0, sleeve=0.42, belt="Faja", belt_z=99.0,
         flare=0.34, folds=1.2,
         ficha="Vestido: túnica larga de lana a media pierna, de manga corta, con faja tejida (Estrabón III 3, 7, "
               "«vestidos»; el corte es [RECONSTRUCCIÓN], biblia §2.3). El color o el dibujo, en el material."),
    dict(name="Manto_M", body="M", kind="cloak", layer="encima", z_top=142.0, hem=40.0, back_drop=8.0, gap_deg=58.0,
         gap_centre=0.0, top_gap=0.18, brooch=True, offset=1.0, over="Vestido_M",
         ficha="Manto largo sobre los hombros, prendido delante con una fíbula de bronce. [RECONSTRUCCIÓN]: el "
               "griego de Estrabón no lo nombra; hace falta un abrigo en Galicia (biblia §2.3, Iria §2.11)."),
    dict(name="Tunica_Nino", body="H", kind="tunic", layer="debajo", hem=52.0, sleeve=0.40, belt="Faja", belt_z=104.0,
         belt_h=1.2, flare=0.18, folds=0.8,
         ficha="Túnica de niño de lana sin teñir hasta la rodilla, con un cordón (biblia §2.4, Iria §2.11). Sin "
               "fíbula. Va sobre el maniquí de él, a escala de la edad."),
    dict(name="Tunica_Nina", body="M", kind="tunic", layer="debajo", hem=30.0, sleeve=0.40, belt="Faja", belt_z=99.0,
         belt_h=1.2, flare=0.26, folds=0.9,
         ficha="Túnica de niña de lana sin teñir a media pierna, con un cordón (biblia §2.4, Iria §2.11). Sin "
               "fíbula. Va sobre el maniquí de ella, a escala de la edad."),
]

# LOD: Unreal reduces the LOD0 of the FBX (SkeletalMeshEditorSubsystem) to these shares; screen sizes as the huts.
LOD_SHARE = [1.0, 0.4, 0.15]
LOD_SCREEN = [1.0, 0.3, 0.1]
# Budget per person at LOD0 (tunic or dress + cloak): 55 people (decision 0097) on the laptop (0090).
BUDGET_PERSON = 4500

# The palette (sRGB), the same as ALethesPerson::Dress (LethesPersonClothes.cpp); no blue, no white, no linen.
WOOL_NATURAL = {"negro_pardo": "2b2420", "pardo_oscuro": "4a3628", "pardo": "6b4f37", "gris_pardo": "736e66",
                "crudo": "b3a68c"}
WOOL_DYED = {"teja": "7e4230", "rosado_teja": "977064", "pardo_rojizo": "6c3d28", "ocre": "957040"}
LEATHER = "4a3020"
BRONZE = "8c6a3a"


def hexrgb(h):
    """sRGB hex -> linear RGB."""
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple((x / 12.92) if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


# ----------------------------------------------------------------------------- the stand-in body
MH2B = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)


def ue_bone(mh):
    """The mannequin's bone a MakeHuman bone folds into."""
    side = "_l" if mh.endswith(".L") else "_r" if mh.endswith(".R") else ""
    base = mh.split(".")[0]
    if base in ("root", "pelvis"):
        return "pelvis"
    if base.startswith("spine"):
        return {"spine05": "spine_01", "spine04": "spine_02", "spine03": "spine_03", "spine02": "spine_04"}.get(base, "spine_05")
    if base == "breast":
        return "spine_05"
    if base == "neck01":
        return "neck_01"
    if base in ("neck02", "neck03"):
        return "neck_02"
    if base == "clavicle":
        return "clavicle" + side
    if base in ("shoulder01", "upperarm01", "upperarm02"):
        return "upperarm" + side
    if base in ("lowerarm01", "lowerarm02"):
        return "lowerarm" + side
    if base in ("wrist",) or base.startswith(("finger", "metacarpal")):
        return "hand" + side
    if base in ("upperleg01", "upperleg02"):
        return "thigh" + side
    if base in ("lowerleg01", "lowerleg02"):
        return "calf" + side
    if base == "foot":
        return "foot" + side
    if base.startswith("toe"):
        return "ball" + side
    return "head"


class Body:
    """The stand-in at rest (A pose) and with the arms down, in Blender metres (Z up, looking along -Y)."""

    def __init__(self, key):
        spec = BODIES[key]
        self.key = key
        self.height = spec["height"]
        B = humano.base()
        self.shape = humano.shape(spec["sex"], 30, lean=0.35)
        self.rest = humano.pose(self.shape, {})
        self.V, self.conv = humano.to_blender(self.rest, self.height)
        G = B["groups"]
        self.body_ids = humano.group_verts("body")
        self.body_faces = G["body"]
        # Blender <- MakeHuman, as an affine map (for the pose transforms).
        P0 = self.conv(np.zeros(3))
        Px = self.conv(np.array([1.0, 0, 0]))
        k = float(np.linalg.norm(Px - P0))
        self.A = np.eye(4)
        self.A[:3, :3] = k * MH2B
        self.A[:3, 3] = P0
        self.Ainv = np.linalg.inv(self.A)
        # Weights of every base vertex folded into the mannequin's bones.
        idx = {b: i for i, b in enumerate(UE_BONES)}
        C = np.zeros((len(B["order"]), len(UE_BONES)), np.float32)
        for i, b in enumerate(B["order"]):
            C[i, idx[ue_bone(b)]] = 1.0
        self.W = B["W"] @ C
        self.down_spec = humano.arms_down(self.shape, out_deg=9.0, fwd_deg=5.0, elbow_deg=10.0)
        self.down = self.posed(self.down_spec)

    def joint_mh(self, V_mh, ue):
        return humano._joint(V_mh, humano.base()["bones"][REP[ue]]["head"])

    def joints(self, V_mh=None):
        """Heads of the fit joints, Blender metres."""
        V_mh = self.rest["V"] if V_mh is None else V_mh
        return {j: self.conv(self.joint_mh(V_mh, j)) for j in FIT_JOINTS}

    def posed(self, spec):
        """Posed base vertices (Blender) and the pose transform of each mannequin bone (Blender, 4x4)."""
        p = humano.pose(self.shape, spec)
        T = {}
        for ue in UE_BONES:
            Tm = p["T"][REP[ue]]
            T[ue] = self.A @ Tm @ self.Ainv
        return dict(V=self.conv(p["V"]), T=T)


# ----------------------------------------------------------------------------- weights
def weights_from_body(P, body_V, body_W, k=8):
    """Skin weights of points P from the k nearest body vertices (inverse squared distance)."""
    out = np.zeros((len(P), body_W.shape[1]), np.float32)
    for s in range(0, len(P), 256):
        Q = P[s:s + 256]
        d = ((Q[:, None, :] - body_V[None, :, :]) ** 2).sum(-1)
        nn = np.argpartition(d, k, axis=1)[:, :k]
        dn = np.take_along_axis(d, nn, 1)
        w = 1.0 / (dn + 1e-6)
        out[s:s + 256] = (w[:, :, None] * body_W[nn]).sum(1) / w.sum(1, keepdims=True)
    return out


def apply_rules(W, P, rules):
    """The rules of the manifest, as Unreal applies them (ropa_ajuste.apply_rules on each vertex)."""
    out = np.zeros_like(W)
    for i in range(len(W)):
        d = {UE_BONES[j]: float(W[i, j]) for j in np.nonzero(W[i] > 1e-4)[0]}
        d = ropa_ajuste.apply_rules(d, float(P[i, 2] * 100.0), rules)
        for b, w in d.items():
            out[i, UE_BONES.index(b)] = w
    return out


def skin(P, W, T):
    """Linear blend skinning of points P (rest) with weights W and transforms T (dict by bone)."""
    M = np.zeros((len(P), 4, 4))
    for j, b in enumerate(UE_BONES):
        if W[:, j].any():
            M += W[:, j, None, None] * T[b][None]
    Ph = np.c_[P, np.ones(len(P))]
    return np.einsum("nij,nj->ni", M, Ph)[:, :3]


def unskin(P, W, T):
    """The inverse: points laid on the posed body taken back to rest."""
    M = np.zeros((len(P), 4, 4))
    for j, b in enumerate(UE_BONES):
        if W[:, j].any():
            M += W[:, j, None, None] * T[b][None]
    Ph = np.c_[P, np.ones(len(P))]
    return np.einsum("nij,nj->ni", np.linalg.inv(M), Ph)[:, :3]


# ----------------------------------------------------------------------------- mesh helpers
def vertex_normals(V, F):
    T = []
    for f in F:
        T += [[f[0], f[i], f[i + 1]] for i in range(1, len(f) - 1)]
    T = np.array(T)
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    N = np.zeros_like(V)
    for c in range(3):
        np.add.at(N, T[:, c], n)
    return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)


def compact(V, F):
    ids = np.unique(np.concatenate([np.array(f) for f in F]))
    remap = -np.ones(len(V), int)
    remap[ids] = np.arange(len(ids))
    return V[ids], [[int(remap[i]) for i in f] for f in F], ids


def boundary_loops(F):
    from collections import defaultdict
    cnt = defaultdict(int)
    for f in F:
        for k in range(len(f)):
            cnt[tuple(sorted((f[k], f[(k + 1) % len(f)])))] += 1
    adj = defaultdict(list)
    for (a, b), c in cnt.items():
        if c == 1:
            adj[a].append(b)
            adj[b].append(a)
    loops, seen = [], set()
    for start in sorted(adj):
        if start in seen:
            continue
        loop, prev, cur = [start], None, start
        seen.add(start)
        while True:
            nxt = [x for x in adj[cur] if x != prev and x not in seen]
            if not nxt:
                break
            prev, cur = cur, nxt[0]
            loop.append(cur)
            seen.add(cur)
        if len(loop) > 4:
            loops.append(loop)
    return loops


def relax_out(V, F, N, iters=20, rate=0.5, cap=0.03):
    """Laplacian relaxation that never moves a vertex inwards: the cloth bridges the hollows of the body."""
    E = []
    for f in F:
        for i in range(len(f)):
            E.append((f[i], f[(i + 1) % len(f)]))
    E = np.array(E)
    a, b = np.concatenate([E[:, 0], E[:, 1]]), np.concatenate([E[:, 1], E[:, 0]])
    deg = np.maximum(np.bincount(a, minlength=len(V)).astype(float), 1)
    V0 = V.copy()
    pin = np.zeros(len(V), bool)
    for loop in boundary_loops(F):
        pin[list(loop)] = True
    for _ in range(iters):
        acc = np.zeros_like(V)
        np.add.at(acc, a, V[b])
        d = (acc / deg[:, None] - V) * rate
        d[pin] = 0.0
        V = V + d
        dv = V - V0
        V = V - N * np.minimum((dv * N).sum(1), 0.0)[:, None]
        dv = V - V0
        ln = np.linalg.norm(dv, axis=1)
        V = V0 + dv * np.minimum(1.0, cap / np.maximum(ln, 1e-9))[:, None]
    return V


def smooth_loops(V, F, iters=6):
    """Even out the ragged open edges (neck, sleeves, hem) along themselves."""
    V = V.copy()
    for loop in boundary_loops(F):
        L = np.array(loop)
        for _ in range(iters):
            P = V[L]
            V[L] = 0.5 * P + 0.25 * (np.roll(P, 1, 0) + np.roll(P, -1, 0))
    return V


class Mesh:
    """Quads and triangles with a material slot each."""

    def __init__(self):
        self.V = np.zeros((0, 3))
        self.F = []
        self.S = []

    def add(self, V, F, slot):
        base = len(self.V)
        self.V = np.vstack([self.V, np.asarray(V, float)])
        self.F += [[int(i) + base for i in f] for f in F]
        self.S += [slot] * len(F)

    def tris(self):
        return sum(len(f) - 2 for f in self.F)


# ----------------------------------------------------------------------------- garments
def tunic(body, p, rng):
    """Tunic or dress from the tights and skirt helpers of the base mesh, at rest (A pose)."""
    V = body.V
    j = body.joints()
    sh, el = j["upperarm_l"], j["lowerarm_l"]
    neck = j["neck_01"]
    hip_z = j["thigh_l"][2]
    hem = p["hem"] / 100.0
    skirt_top = 1.06 * body.height / 1.80
    arm_bones = [UE_BONES.index(b) for b in UE_BONES if b.startswith(("upperarm", "lowerarm", "hand"))]
    arm = body.W[:, arm_bones].sum(1) > 0.5
    faces = []
    for f in humano.group_faces("helper-tights"):
        P = V[f]
        if P[:, 2].min() < max(hip_z - 0.02, skirt_top - 0.04):
            continue
        # the sleeve: as far down the upper arm as `sleeve`, measured along the arm (it is not level in the A pose)
        # only the faces of the arm (their bones) are cut, never the side of the torso under it
        if arm[f].all():
            Q = P.copy()
            Q[:, 0] = np.abs(Q[:, 0])
            t = ((Q - sh) @ (el - sh)) / float((el - sh) @ (el - sh))
            if (t > p["sleeve"]).any():
                continue
        # the neckline: an oval round the base of the neck, a little forward, so it is lower at the front (-Y)
        dy = P[:, 1] - neck[1]
        front = dy < 0
        oval = (P[:, 0] / 0.086) ** 2 + (dy / np.where(front, 0.080, 0.056)) ** 2
        deep = np.where(front, 0.12, 0.05)
        if ((oval < 1.0) & (P[:, 2] > neck[2] - deep)).any() or (P[:, 2] > neck[2] - 0.005).any():
            continue
        faces.append(f)
    top_V, top_F, _ = compact(V, faces)
    sk = []
    for f in humano.group_faces("helper-skirt"):
        if V[f][:, 2].min() >= hem - 0.005:
            sk.append(f)
    sk_V, sk_F, _ = compact(V, sk)
    # The skirt: wider downwards from the waist (it hangs from the hips, never between the legs), with soft folds.
    z = sk_V[:, 2]
    ztop = z.max()
    t = np.clip((ztop - z) / max(ztop - hem, 1e-6), 0, 1)
    cx = 0.0
    cy = float(np.median(sk_V[:, 1]))
    theta = np.arctan2(sk_V[:, 0] - cx, -(sk_V[:, 1] - cy))
    ph = rng.uniform(0, 6.28, 3)
    fold = p["folds"] * (0.003 + 0.016 * t) * (0.6 * np.sin(7 * theta + ph[0]) + 0.4 * np.sin(11 * theta + ph[1]))
    kx = 1.0 + p["flare"] * t ** 1.3
    sk_V[:, 0] = cx + (sk_V[:, 0] - cx) * kx
    sk_V[:, 1] = cy + (sk_V[:, 1] - cy) * (1.0 + 0.6 * p["flare"] * t ** 1.3)
    r = np.hypot(sk_V[:, 0] - cx, sk_V[:, 1] - cy)
    out = np.stack([(sk_V[:, 0] - cx) / np.maximum(r, 1e-6), (sk_V[:, 1] - cy) / np.maximum(r, 1e-6), np.zeros_like(r)], 1)
    sk_V = sk_V + out * (0.012 + 0.008 * t + fold)[:, None]
    # The top: a little ease off the tights, the hollows bridged, the open edges evened out.
    N = vertex_normals(top_V, top_F)
    top_V = relax_out(top_V + N * 0.006, top_F, N, iters=20)
    top_V = smooth_loops(top_V, top_F)
    sk_V = smooth_loops(sk_V, sk_F, iters=4)
    m = Mesh()
    m.add(top_V, top_F, "Lana")
    m.add(sk_V, sk_F, "Lana")
    # The belt (leather) or the sash or cord (wool): a band round the waist over the cloth.
    belt_z = p["belt_z"] / 100.0
    band(m, m.V, belt_z, p.get("belt_h", 3.2) / 100.0, p["belt"])
    return m


def band(m, cloth, z, h, slot, n=28):
    """A band round the cloth at height z: its outline there, 6 mm proud."""
    sel = np.abs(cloth[:, 2] - z) < 0.03
    P = cloth[sel]
    cx, cy = float(P[:, 0].mean()), float(P[:, 1].mean())
    ang = np.arctan2(P[:, 0] - cx, -(P[:, 1] - cy))
    rad = np.hypot(P[:, 0] - cx, P[:, 1] - cy)
    V, F = [], []
    rows = (z - h / 2, z + h / 2)
    for i in range(n):
        a = 2 * math.pi * i / n
        da = np.abs(np.angle(np.exp(1j * (ang - a))))
        near = da < 0.4
        r = float(rad[near].max()) if near.any() else float(rad.max())
        r += 0.004
        for zz in rows:
            V.append([cx + r * math.sin(a), cy - r * math.cos(a), zz])
    for i in range(n):
        a0, a1 = 2 * i, 2 * ((i + 1) % n)
        F.append([a0, a1, a1 + 1, a0 + 1])
    m.add(np.array(V), F, slot)


def cloak(body, p, rng, res, under=None):
    """The sayo or the mantle: a sheet on the outline of the body with the arms down at each height, open where the
    garment is pinned. Returned laid on the arms-down body; cloth_rest() takes it back to the A pose."""
    nz, nc = res
    Vb = body.down["V"][body.body_ids]
    if under is not None:
        Vb = np.vstack([Vb, under])
    jd = {j: body.conv(body.joint_mh(humano.pose(body.shape, body.down_spec)["V"], j)) for j in ("neck_01",)}
    neck = jd["neck_01"]
    cx, cy = neck[0], neck[1] + 0.01
    z_top, z_bot = p["z_top"] / 100.0, p["hem"] / 100.0
    zs = z_top - (z_top - z_bot) * np.linspace(0.0, 1.0, nz) ** 1.45
    na = 96
    ang = np.linspace(-math.pi, math.pi, na, endpoint=False)
    dx, dy = Vb[:, 0] - cx, Vb[:, 1] - cy
    a_v = np.arctan2(dx, -dy)              # 0 = front (-Y), +pi/2 = the figure's left (+X)
    r_v = np.hypot(dx, dy)
    R = np.zeros((nz, na))
    for i, zz in enumerate(zs):
        band_h = 0.015 if i < 3 else 0.04
        sel = (Vb[:, 2] > zz - band_h) & (Vb[:, 2] < zz + band_h)
        for jj, a in enumerate(ang):
            da = np.abs(np.angle(np.exp(1j * (a_v[sel] - a))))
            k = da < 0.3
            R[i, jj] = (r_v[sel][k] * np.cos(da[k])).max() if k.any() else 0.0
    # it hangs from the shoulders: never narrower below than 0.92 of the row above, and smooth round
    for i in range(1, nz):
        R[i] = np.maximum(R[i], R[i - 1] * (0.97 - 0.07 * i / nz))
    for _ in range(4):
        R = 0.5 * R + 0.25 * (np.roll(R, 1, 1) + np.roll(R, -1, 1))
    ph = rng.uniform(0, 6.28, 2)
    V = []
    for i, zz in enumerate(zs):
        t = i / (nz - 1)
        gh = math.radians(p["gap_deg"] * (p["top_gap"] + (1 - p["top_gap"]) * min(1.0, t * 2.2))) / 2
        # the opening may turn as it goes down (the sayo: from the pin on the right shoulder towards the front)
        gc = math.radians(p["gap_centre"] + (p.get("gap_centre_hem", p["gap_centre"]) - p["gap_centre"]) * min(1.0, t * 1.6))
        a_lo, a_hi = gc + gh, gc + 2 * math.pi - gh
        for jc in range(nc):
            a = a_lo + (a_hi - a_lo) * jc / (nc - 1)
            jj = int(np.argmin(np.abs(np.angle(np.exp(1j * (ang - a))))))
            # folds that deepen downwards and wander a little, so they are not ruled
            wave = (0.55 * math.sin(6 * a + ph[0] + 0.9 * t) + 0.3 * math.sin(11 * a + ph[1] - 1.3 * t)
                    + 0.15 * math.sin(19 * a + 2.0 * ph[0] + 2.1 * t))
            # folds only outwards: the sheet never dips into the garment underneath
            rr = R[i, jj] + p["offset"] / 100.0 + (0.004 + 0.042 * t) * (0.5 + 0.5 * wave)
            back = 0.5 * (1 - math.cos(a)) * p["back_drop"] / 100.0 * t
            hem = 0.012 * t ** 4 * math.sin(5 * a + ph[1])
            V.append([cx + rr * math.sin(a), cy - rr * math.cos(a), zz - back + hem])
    V = np.array(V)
    F = []
    for i in range(nz - 1):
        for jc in range(nc - 1):
            a0 = i * nc + jc
            F.append([a0, a0 + 1, a0 + nc + 1, a0 + nc])
    m = Mesh()
    m.add(V, F, "Lana")
    if p.get("brooch"):
        # where the two edges meet at the top: the pin
        top_l, top_r = V[nc + 0], V[nc + nc - 1]
        pin = 0.5 * (top_l + top_r)
        gc = math.radians(p["gap_centre"])
        outward = np.array([math.sin(gc), -math.cos(gc), 0.0])
        brooch(m, pin + outward * 0.006, outward)
    return m


def brooch(m, at, outward):
    """A plain bronze brooch of bow and spring (no named type, Iria §2.11): about 6 cm, a hundred triangles."""
    up = np.array([0, 0, 1.0])
    side = np.cross(up, outward)
    side /= np.linalg.norm(side)
    V, F = [], []
    # the bow: a flattened arc of 8 sections, 4 sides each
    n, s = 9, 4
    for i in range(n):
        u = i / (n - 1)
        x = (u - 0.5) * 0.055
        lift = 0.012 * math.sin(math.pi * u)
        c = at + side * x + outward * lift
        r = 0.0028 * (1.2 - 0.5 * abs(u - 0.5))
        for k in range(s):
            a = 2 * math.pi * k / s
            V.append(c + outward * r * math.cos(a) + up * r * math.sin(a))
    for i in range(n - 1):
        for k in range(s):
            a0, a1 = i * s + k, i * s + (k + 1) % s
            F.append([a0, a1, a1 + s, a0 + s])
    # the spring: a short coil at one end (a ring), and the pin back along under the bow
    base = len(V)
    for i in range(6):
        a = 2 * math.pi * i / 6
        V.append(at + side * 0.03 + up * 0.004 * math.cos(a) + outward * 0.004 * math.sin(a))
    F.append([base + i for i in range(6)])
    m.add(np.array(V), F, "Bronce")


# ----------------------------------------------------------------------------- building and weights
def rules_of(p):
    fold = CLOAK_FOLD if p["kind"] == "cloak" else TUNIC_FOLD
    r = {"juntar": dict(sorted(fold.items())), "max_huesos": 4}
    if p["kind"] == "cloak":
        r["juntar_parte"] = {k: list(v) for k, v in sorted(CLOAK_HALF.items())}
    if p["kind"] == "tunic":
        # below the crotch the two thighs share each vertex, so the skirt does not split between the legs
        r["falda_bajo_cm"] = 88.0 if p["body"] == "H" else 82.0
        r["falda_mezcla"] = 0.25
    return r


def build_piece(p, bodies, lod=0, done=None):
    """The garment at rest (A pose), its weights and its laid shape (for the cloaks)."""
    body = bodies[p["body"]]
    done = done or {}
    rng = np.random.default_rng(sum(map(ord, p["name"])))
    rules = rules_of(p)
    if p["kind"] == "cloak":
        res = {0: (20, 44), 1: (12, 24), 2: (7, 14)}[lod]
        under = None
        if p.get("over") in done:
            um, uW, _ur = done[p["over"]]
            under = skin(um.V, uW, body.down["T"])
        m = cloak(body, p, rng, res, under)
        W = weights_from_body(m.V, body.down["V"][body.body_ids], body.W[body.body_ids])
        W = apply_rules(W, m.V, rules)
        m.V = unskin(m.V, W, body.down["T"])
    else:
        m = tunic(body, p, rng)
        W = weights_from_body(m.V, body.V[body.body_ids], body.W[body.body_ids])
        W = apply_rules(W, m.V, rules)
    return m, W, rules


def build_all(lod=0):
    bodies = {k: Body(k) for k in BODIES}
    done = {}
    for p in PIECES:
        done[p["name"]] = build_piece(p, bodies, lod, done)
    return bodies, done


# ----------------------------------------------------------------------------- Blender
def uv_of(V):
    """Cylindrical UV: round the body (0..1 from the back, through the left, the front and the right) and the height."""
    return np.stack([np.arctan2(V[:, 0], -V[:, 1]) / (2 * math.pi) + 0.5, V[:, 2]], 1)


def to_object(name, m, mats, rest=None):
    """A Blender object of the mesh, slot by slot; `rest` (the same vertices at rest) goes to the attribute «reposo»
    in cm, what the material of Unreal reads as the pre-skinned position."""
    import bpy
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in m.V], [], [tuple(f) for f in m.F])
    used = [s for s in ("Lana", "Cinto", "Faja", "Bronce") if s in set(m.S)]
    for s in used:
        me.materials.append(mats[s])
    me.polygons.foreach_set("material_index", [used.index(s) for s in m.S])
    uv = me.uv_layers.new(name="UVMap")
    UV = uv_of(m.V if rest is None else rest)
    flat = []
    for f in m.F:
        u_face = UV[f, 0].copy()
        # do not wrap the seam at the back across a face
        if u_face.max() - u_face.min() > 0.5:
            u_face[u_face < 0.5] += 1.0
        for k, i in enumerate(f):
            flat += [float(u_face[k]), float(UV[i, 1])]
    uv.data.foreach_set("uv", flat)
    R = (m.V if rest is None else rest) * 100.0
    at = me.attributes.new("reposo", "FLOAT_VECTOR", "POINT")
    at.data.foreach_set("vector", R.astype(np.float32).ravel())
    me.validate(clean_customdata=False)
    me.shade_smooth()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _math(nt, op, a, b=None, value=None):
    n = nt.nodes.new("ShaderNodeMath")
    n.operation = op
    for k, src in enumerate((a, b)):
        if src is None:
            continue
        if isinstance(src, (int, float)):
            n.inputs[k].default_value = float(src)
        else:
            nt.links.new(src, n.inputs[k])
    if value is not None:
        n.inputs[1].default_value = value
    return n.outputs[0]


def mat_cloth(name, lana, lana2=None, dibujo=0, bajo=0.0, metal=0.0, rough=0.92, worn=0.25):
    """The look of M_Lethes_Ropa (tools/unreal/ropa_crear.py, CLOTH_CODE) in Cycles: the wool and its pattern from the
    position at rest (bands, checks or a border at the hem), coarse, uneven and faded; or leather and bronze."""
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    L = nt.links
    at = nt.nodes.new("ShaderNodeAttribute")
    at.attribute_type = "GEOMETRY"
    at.attribute_name = "reposo"
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    L.new(at.outputs["Vector"], sep.inputs[0])
    x, y, z = sep.outputs[0], sep.outputs[1], sep.outputs[2]
    a = lana
    b = lana2 or lana
    # around: the angle from the front (-Y in Blender, +Y in Unreal) times 20 cm; up: the height over the hem
    ny = _math(nt, "MULTIPLY", y, -1.0)
    around = _math(nt, "MULTIPLY", _math(nt, "ARCTAN2", x, ny), 20.0)
    up = _math(nt, "SUBTRACT", z, float(bajo))
    if dibujo == 1:      # three bands of 2.7 cm near the hem, one every 9 cm (Iria, demo-arte.md 2.12)
        fac = _math(nt, "LESS_THAN", _math(nt, "FRACT", _math(nt, "DIVIDE", _math(nt, "SUBTRACT", up, 4.0), 9.0)), 0.3)
        fac = _math(nt, "MULTIPLY", fac, _math(nt, "MULTIPLY", _math(nt, "LESS_THAN", up, 28.0), _math(nt, "GREATER_THAN", up, 4.0)))
    elif dibujo == 2:    # checks of two threads: three tones
        s = _math(nt, "GREATER_THAN", _math(nt, "FRACT", _math(nt, "DIVIDE", around, 5.5)), 0.5)
        t = _math(nt, "GREATER_THAN", _math(nt, "FRACT", _math(nt, "DIVIDE", up, 5.5)), 0.5)
        fac = _math(nt, "MULTIPLY", _math(nt, "ADD", s, t), 0.22)
    elif dibujo == 3:    # a border at the hem: a band of 7 cm and a thin line over it
        band = _math(nt, "MULTIPLY", _math(nt, "LESS_THAN", up, 7.0), _math(nt, "GREATER_THAN", up, -3.0))
        line = _math(nt, "LESS_THAN", _math(nt, "ABSOLUTE", _math(nt, "SUBTRACT", up, 9.5)), 0.8)
        fac = _math(nt, "MAXIMUM", band, line)
    else:
        fac = None
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*a, 1.0)
    mix.inputs[7].default_value = (*b, 1.0)
    if fac is not None:
        L.new(fac, mix.inputs[0])
    else:
        mix.inputs[0].default_value = 0.0
    # uneven dye and wear: a big blotch noise, paler and greyer where worn
    tc = nt.nodes.new("ShaderNodeTexCoord")
    nz = nt.nodes.new("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value = 3.0
    nz.inputs["Detail"].default_value = 4.0
    L.new(at.outputs["Vector"], nz.inputs["Vector"])
    sc = nt.nodes.new("ShaderNodeVectorMath")
    sc.operation = "SCALE"
    sc.inputs[3].default_value = 0.02
    L.new(at.outputs["Vector"], sc.inputs[0])
    L.new(sc.outputs[0], nz.inputs["Vector"])
    grey = nt.nodes.new("ShaderNodeMix")
    grey.data_type = "RGBA"
    L.new(mix.outputs[2], grey.inputs[6])
    g = sum(a) / 3
    grey.inputs[7].default_value = (g * 1.25, g * 1.2, g * 1.15, 1.0)
    w = _math(nt, "MULTIPLY", nz.outputs["Fac"], worn * 2.0)
    L.new(w, grey.inputs[0])
    # the weave: fine crossing waves and fuzz as a darker speckle
    fine = nt.nodes.new("ShaderNodeTexNoise")
    fine.inputs["Scale"].default_value = 900.0
    fine.inputs["Detail"].default_value = 2.0
    L.new(tc.outputs["Object"], fine.inputs["Vector"])
    speck = nt.nodes.new("ShaderNodeMix")
    speck.data_type = "RGBA"
    speck.blend_type = "MULTIPLY"
    L.new(grey.outputs[2], speck.inputs[6])
    rr = nt.nodes.new("ShaderNodeValToRGB")
    rr.color_ramp.elements[0].position, rr.color_ramp.elements[0].color = 0.35, (0.8, 0.8, 0.8, 1)
    rr.color_ramp.elements[1].position, rr.color_ramp.elements[1].color = 0.65, (1.08, 1.08, 1.08, 1)
    L.new(fine.outputs["Fac"], rr.inputs[0])
    L.new(rr.outputs[0], speck.inputs[7])
    speck.inputs[0].default_value = 1.0 if metal == 0 else 0.2
    L.new(speck.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    if metal == 0 and rough > 0.85:
        bsdf.inputs["Sheen Weight"].default_value = 0.35
        bsdf.inputs["Sheen Roughness"].default_value = 0.5
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    bump.inputs["Distance"].default_value = 0.001
    L.new(fine.outputs["Fac"], bump.inputs["Height"])
    L.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def mat_skin(name, rgb, hair):
    """The mannequin painted as in Unreal (M_Lethes_Gente): skin, and the hair painted on the head; no face."""
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = "col"
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*rgb, 1.0)
    mix.inputs[7].default_value = (*hair, 1.0)
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(a.outputs["Color"], sep.inputs[0])
    nt.links.new(sep.outputs[0], mix.inputs[0])
    nt.links.new(mix.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.6
    bsdf.inputs["Subsurface Weight"].default_value = 0.2
    bsdf.inputs["Subsurface Radius"].default_value = (1.0, 0.42, 0.25)
    bsdf.inputs["Subsurface Scale"].default_value = 0.004
    return m


def body_object(name, body, Vposed, skin_rgb, hair_rgb, hair_low):
    """The stand-in, posed, with the hair painted like the material of the people (top and back of the head)."""
    import bpy
    V, F, ids = compact(Vposed, body.body_faces)
    rest = body.V[ids]
    head = body.joints()["head"]
    hair = (rest[:, 2] > head[2] + 0.07) | ((rest[:, 2] > hair_low) & (rest[:, 1] > head[1] + 0.02)
                                             & (np.abs(rest[:, 0]) < 0.12))
    cols = np.zeros((len(V), 4), np.float32)
    cols[:, 0] = hair.astype(np.float32)
    cols[:, 3] = 1
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in V], [], [tuple(f) for f in F])
    at = me.color_attributes.new("col", "FLOAT_COLOR", "POINT")
    at.data.foreach_set("color", cols.ravel())
    me.materials.append(mat_skin(name + "_piel", skin_rgb, hair_rgb))
    me.shade_smooth()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    sub = ob.modifiers.new("sub", "SUBSURF")
    sub.levels = sub.render_levels = 1
    return ob


def tris_after_decimate(ob, ratio):
    import bpy
    mod = ob.modifiers.new("dec", "DECIMATE")
    mod.ratio = ratio
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = ev.to_mesh()
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    ev.to_mesh_clear()
    ob.modifiers.remove(mod)
    return n


def write_all():
    """The six FBX (LOD0, at rest, cm) and the manifest of game/Fuentes/Ropa."""
    import bpy
    import cabanas_juego as cj
    t0 = time.time()
    bodies, built = build_all()
    os.makedirs(OUT_DIR, exist_ok=True)
    pieces = []
    for p in PIECES:
        m, W, rules = built[p["name"]]
        cj.reset_scene()
        mats = {s: bpy.data.materials.new(s) for s in ("Lana", "Cinto", "Faja", "Bronce")}
        ob = to_object("SM_Ropa_" + p["name"], m, mats)
        lods = [m.tris()] + [tris_after_decimate(ob, r) for r in LOD_SHARE[1:]]
        fbx = "SM_Ropa_%s.fbx" % p["name"]
        cj.export_fbx(ob, os.path.join(OUT_DIR, fbx))
        hem = m.V[:, 2].min() * 100.0
        pieces.append(dict(
            nombre=p["name"], fbx=fbx, asset="SKM_Ropa_" + p["name"], cuerpo=p["body"], capa=p["layer"],
            slots=sorted(set(m.S), key=["Lana", "Cinto", "Faja", "Bronce"].index),
            triangulos=lods, vertices=len(m.V),
            caja_cm=[[round(float(c) * 100, 1) for c in (m.V * np.array([1, -1, 1])).min(0)],
                     [round(float(c) * 100, 1) for c in (m.V * np.array([1, -1, 1])).max(0)]],
            bajo_cm=round(float(hem), 1), pesos=rules, ficha=p["ficha"], certeza="[RECONSTRUCCIÓN]"))
        print("  %-12s %5d triangulos (LOD1 %d, LOD2 %d)" % (p["name"], lods[0], lods[1], lods[2]))
    joints = {}
    for k, b in bodies.items():
        J = b.joints()
        joints[k] = {j: [round(float(v[0]) * 100, 2), round(float(-v[1]) * 100, 2), round(float(v[2]) * 100, 2)]
                     for j, v in J.items()}
    manifest = dict(
        que="Ropa provisional sobre el maniquí de Epic (demo-arte.md, punto 5; dictamen de Iria en §2.11). Propia, "
            "hecha por guion en Blender; licencia del proyecto (docs/licencias.md).",
        generado_por="tools/render/ropa_maniqui.py", certeza="[RECONSTRUCCIÓN]",
        fuentes=["docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md §2.2–§2.5, §2.11, §2.13",
                 "docs/arte/demo-arte.md §2.5 y §2.11"],
        unidades="cm; espacio del maniquí: mira a +Y, su izquierda en +X, Z arriba (el FBX va así tras el espejo Y "
                 "del importador de Unreal)",
        cuerpos={k: dict(mallas=BODIES[k]["meshes"], altura_cm=round(BODIES[k]["height"] * 100),
                         articulaciones=joints[k],
                         nota="el cuerpo sustituto de la nube (MakeHuman CC0) en la pose A; ropa_crear.py mueve cada "
                              "vértice a las articulaciones de verdad del maniquí") for k in BODIES},
        holgura_cm=0.8,
        lod=dict(porcentaje=[round(r * 100) for r in LOD_SHARE], pantalla=LOD_SCREEN, nanite=False),
        presupuesto=dict(por_persona_lod0=BUDGET_PERSON, personas=55, decision="0097 y 0090"),
        materiales=dict(Lana="M_Lethes_Ropa", Cinto="MI_Ropa_Cinto", Faja="MI_Ropa_Faja", Bronce="MI_Ropa_Bronce"),
        colores=dict(lana_natural=WOOL_NATURAL, lana_tenida=WOOL_DYED, cuero=LEATHER, bronce=BRONZE,
                     nota="sRGB; sin azul, sin blanco, sin lino, sin oro (Iria §2.11)"),
        dibujos={"0": "liso", "1": "tres bandas de 2,7 cm junto al bajo, una cada 9 cm", "2": "cuadros de dos hilos, 5,5 cm, de poco contraste (tres tonos)",
                 "3": "cenefa en el bajo: 7 cm y una línea encima"},
        piezas=pieces)
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print("ROPA: %d prendas en %s (%.0f s)" % (len(pieces), OUT_DIR, time.time() - t0))
    return manifest


# ----------------------------------------------------------------------------- the people of the renders
def pose_spec(body, kind):
    """A few poses of the stand-in (MakeHuman axes: Y up, +Z front, +X her left)."""
    s = body.shape
    if kind == "A":
        return {}
    if kind == "estar":
        return dict(body.down_spec)
    if kind == "andar":
        spec = humano.arms_down(s, out_deg=8.0, fwd_deg=20.0, elbow_deg=16.0, sides=(1,))
        spec.update(humano.arms_down(s, out_deg=8.0, fwd_deg=-14.0, elbow_deg=8.0, sides=(-1,)))
        spec.update({"upperleg01.R": ("rot", (1, 0, 0), -21.0), "lowerleg01.R": ("rot", (1, 0, 0), 8.0),
                     "upperleg01.L": ("rot", (1, 0, 0), 13.0), "lowerleg01.L": ("rot", (1, 0, 0), 24.0)})
        return spec
    if kind == "faena":
        spec = humano.arms_down(s, out_deg=8.0, fwd_deg=5.0, elbow_deg=10.0, sides=(1,))
        spec.update(humano.arms_down(s, out_deg=14.0, fwd_deg=50.0, elbow_deg=45.0, sides=(-1,)))
        return spec
    raise ValueError(kind)


SKIN = ["b98a68", "a87856", "c49a78"]          # LethesPersonClothes.cpp: Skin
HAIR = ["1c1511", "2e2018", "3a281c", "6b4a2e"]


def person(name, bodies, built, mats, who, at=(0, 0), heading=0.0, scale=1.0):
    """One person of the render: the stand-in posed and the garments skinned with the same pose."""
    import bpy
    body = bodies[who["body"]]
    pose = body.posed(pose_spec(body, who.get("pose", "estar")))
    obs = [body_object(name, body, pose["V"], hexrgb(who.get("skin", SKIN[0])), hexrgb(who.get("hair", HAIR[0])),
                       body.joints()["neck_01"][2] - 0.02)]
    for piece in who["pieces"]:
        m, W, _r = built[piece]
        posed = Mesh()
        posed.V, posed.F, posed.S = skin(m.V, W, pose["T"]), m.F, m.S
        local = {s: mats[(name, piece, s)] for s in set(m.S)}
        obs.append(to_object(name + "_" + piece, posed, local, rest=m.V))
    root = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(root)
    for ob in obs:
        ob.parent = root
    root.location = (at[0], at[1], 0.0)
    root.rotation_euler = (0, 0, math.radians(heading))
    root.scale = (scale, scale, scale)
    return root


def cloth_mats(name, who):
    """The materials of one person, as ALethesPerson chooses them (colours, pattern, hem)."""
    out = {}
    for piece in who["pieces"]:
        p = next(q for q in PIECES if q["name"] == piece)
        col = who["colours"][piece]
        out[(name, piece, "Lana")] = mat_cloth("%s_%s" % (name, piece), hexrgb(col[0]), hexrgb(col[1]) if len(col) > 1 else None,
                                               dibujo=who.get("dibujo", {}).get(piece, 0), bajo=p["hem"])
        out[(name, piece, "Cinto")] = mat_cloth(name + "_cinto", hexrgb(LEATHER), rough=0.7)
        out[(name, piece, "Faja")] = mat_cloth(name + "_faja", hexrgb(who.get("faja", col[-1])))
        out[(name, piece, "Bronce")] = mat_cloth(name + "_bronce", hexrgb(BRONZE), metal=1.0, rough=0.45)
    return out


def setup_render(res, samples, threads, exposure=-0.6):
    import bpy
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = exposure
    return sc


def overcast(sc, sun_az=200.0, sun_el=28.0, strength=1.0):
    """The Galician overcast morning of the plano B: a grey sky that lights almost everything and a weak sun."""
    import bpy
    world = bpy.data.worlds.new("cielo")
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.52, 0.56, 0.62, 1)
    bg.inputs[1].default_value = 1.1 * strength
    sun = bpy.data.lights.new("sol", "SUN")
    sun.energy = 1.6 * strength
    sun.angle = math.radians(12)
    sun.color = (1.0, 0.95, 0.88)
    so = bpy.data.objects.new("sol", sun)
    so.rotation_euler = (math.radians(90 - sun_el), 0, math.radians(sun_az))
    sc.collection.objects.link(so)


def camera(sc, pos, target, lens=35.0, ortho=None):
    import bpy
    cam = bpy.data.cameras.new("cam")
    if ortho:
        cam.type = "ORTHO"
        cam.ortho_scale = ortho
    else:
        cam.lens = lens
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    d = np.array(target, float) - np.array(pos, float)
    co.location = pos
    co.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0, math.atan2(d[1], d[0]) - math.pi / 2)
    sc.camera = co
    return co


# ----------------------------------------------------------------------------- checks
def fit_test(bodies, built):
    """ropa_ajuste on the stand-in itself (nothing may move) and on a skeleton with the arms 8 degrees nearer the
    horizontal, the shoulders 1.5 cm wider and the legs 3 % longer (each sleeve must keep its place on the arm)."""
    problems = []
    for p in PIECES:
        m, W, _r = built[p["name"]]
        body = bodies[p["body"]]
        J = {k: tuple(float(c) * 100 for c in v) for k, v in body.joints().items()}
        P = [tuple(float(c) * 100 for c in v) for v in m.V]
        same = ropa_ajuste.move(P, J, J)
        err = max(math.dist(a, b) for a, b in zip(P, same))
        if err > 0.01:
            problems.append("%s: el ajuste sin cambio mueve %.3f cm" % (p["name"], err))
        D = dict(J)
        for side, s in (("l", 1.0), ("r", -1.0)):
            sh = np.array(J["upperarm_" + side])
            for k in ("clavicle_", "upperarm_", "lowerarm_", "hand_"):
                D[k + side] = tuple(np.array(D[k + side]) + np.array([s * 1.5, 0, 0]))
            ang = math.radians(8.0) * s
            R = np.array([[math.cos(ang), 0, -math.sin(ang)], [0, 1, 0], [math.sin(ang), 0, math.cos(ang)]])
            shn = np.array(D["upperarm_" + side])
            for k in ("lowerarm_", "hand_"):
                D[k + side] = tuple(shn + R @ (np.array(J[k + side]) - sh))
            for k in ("calf_", "foot_"):
                hip = np.array(J["thigh_" + side])
                D[k + side] = tuple(hip + 1.03 * (np.array(J[k + side]) - hip))
        moved = ropa_ajuste.move(P, J, D)
        arm = [UE_BONES.index("upperarm_l"), UE_BONES.index("upperarm_r")]
        worst = 0.0
        for i in range(len(P)):
            for j, side in zip(arm, ("l", "r")):
                if W[i, j] > 0.9 and p["kind"] == "tunic":
                    a0, b0 = np.array(J["upperarm_" + side]), np.array(J["lowerarm_" + side])
                    a1, b1 = np.array(D["upperarm_" + side]), np.array(D["lowerarm_" + side])
                    d0 = np.linalg.norm(np.cross(np.array(P[i]) - a0, b0 - a0)) / np.linalg.norm(b0 - a0)
                    d1 = np.linalg.norm(np.cross(np.array(moved[i]) - a1, b1 - a1)) / np.linalg.norm(b1 - a1)
                    worst = max(worst, abs(d1 - d0))
        if worst > 1.0:
            problems.append("%s: la manga se separa %.1f cm del brazo al girarlo" % (p["name"], worst))
        allowed = set(UE_BONES) - set(rules_of(p)["juntar"])
        nb = (W > 1e-4).sum(1)
        if nb.max() > 4 or abs(W.sum(1) - 1).max() > 1e-3:
            problems.append("%s: pesos con más de 4 huesos o que no suman 1" % p["name"])
        used = {UE_BONES[j] for j in np.nonzero(W.max(0) > 1e-4)[0]}
        if used - allowed:
            problems.append("%s: pesos en huesos que la regla junta: %s" % (p["name"], sorted(used - allowed)))
        print("  %-12s ajuste: sin cambio %.4f cm; manga al girar el brazo %.2f cm; huesos %s" % (
            p["name"], err, worst, ",".join(sorted(used))))
    return problems


def comprobar():
    import cabanas_juego as cj
    problems = []
    with open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8") as f:
        man = json.load(f)
    names = [p["name"] for p in PIECES]
    if [p["nombre"] for p in man["piezas"]] != names:
        problems.append("el manifiesto no tiene las prendas de PIECES")
    for piece in man["piezas"]:
        path = os.path.join(OUT_DIR, piece["fbx"])
        if not os.path.isfile(path):
            problems.append("falta " + piece["fbx"])
            continue
        unit, lo, hi, tris = cj.check_fbx(path)
        if abs(unit - 1.0) > 1e-6:
            problems.append("%s: unidad %s, no 1 cm" % (piece["fbx"], unit))
        # the vertices of the FBX are Blender's (the axes go in the transform); Unreal mirrors Y: (x, -y, z)
        box = [[float(lo[0]), -float(hi[1]), float(lo[2])], [float(hi[0]), -float(lo[1]), float(hi[2])]]
        want = piece["caja_cm"]
        if max(abs(a - b) for r, s in zip(box, want) for a, b in zip(r, s)) > 0.6:
            problems.append("%s: caja %s, el manifiesto dice %s" % (piece["fbx"], box, want))
        if tris != piece["triangulos"][0]:
            problems.append("%s: %d triángulos, el manifiesto dice %d" % (piece["fbx"], tris, piece["triangulos"][0]))
    by = {p["nombre"]: p for p in man["piezas"]}
    for under, over in (("Tunica_H", "Sayo_H"), ("Vestido_M", "Manto_M")):
        n = by[under]["triangulos"][0] + by[over]["triangulos"][0]
        print("  por persona: %s + %s = %d triángulos en LOD0 (tope %d)" % (under, over, n, BUDGET_PERSON))
        if n > BUDGET_PERSON:
            problems.append("%s + %s: %d triángulos, más que el tope %d" % (under, over, n, BUDGET_PERSON))
    bodies, built = build_all()
    problems += fit_test(bodies, built)
    for p in problems:
        print("  PROBLEMA: " + p)
    print("ROPA: %s" % ("OK" if not problems else "%d problemas" % len(problems)))
    return not problems


# ----------------------------------------------------------------------------- renders
# The group of the plano B (the croa on foot, demo-unreal.md §15.1): who wears what, as ALethesPerson would choose it.
GROUP = [
    ("Burnus", dict(body="H", pose="estar", pieces=["Tunica_H", "Sayo_H"], skin=SKIN[1], hair="3a281c",
                    colours={"Tunica_H": ["6b4f37"], "Sayo_H": ["2b2420"]}), (-0.6, 1.6), 15, 1.0),
    ("Comea", dict(body="M", pose="estar", pieces=["Vestido_M", "Manto_M"], skin=SKIN[0], hair=HAIR[1],
                   colours={"Vestido_M": ["7e4230", "957040"], "Manto_M": ["4a3628"]}, dibujo={"Vestido_M": 3}),
     (0.3, 1.9), -20, 1.0),
    ("Reburrus", dict(body="H", pose="andar", pieces=["Tunica_H", "Sayo_H"], skin=SKIN[0], hair=HAIR[0],
                      colours={"Tunica_H": ["736e66"], "Sayo_H": ["4a3628"]}), (-2.6, 0.2), -70, 1.0),
    ("Albura", dict(body="M", pose="andar", pieces=["Vestido_M", "Manto_M"], skin=SKIN[2], hair=HAIR[0],
                    colours={"Vestido_M": ["977064", "6c3d28"], "Manto_M": ["6b4f37"]}, dibujo={"Vestido_M": 2}),
     (2.3, 0.6), 60, 1.0),
    ("Praenia", dict(body="M", pose="faena", pieces=["Vestido_M", "Manto_M"], skin=SKIN[1], hair=HAIR[2],
                     colours={"Vestido_M": ["6c3d28"], "Manto_M": ["736e66"]}), (3.3, 3.4), 35, 1.0),
    ("Veroblius", dict(body="H", pose="faena", pieces=["Tunica_H", "Sayo_H"], skin=SKIN[2], hair=HAIR[1],
                       colours={"Tunica_H": ["4a3628"], "Sayo_H": ["2b2420"]}), (-3.4, 3.8), -40, 1.0),
    ("Cloutia", dict(body="M", pose="estar", pieces=["Tunica_Nina"], skin=SKIN[0], hair=HAIR[1], faja="7e4230",
                     colours={"Tunica_Nina": ["b3a68c"]}), (0.9, 0.5), 10, 0.62),
    ("Camalus", dict(body="H", pose="andar", pieces=["Tunica_Nino"], skin=SKIN[1], hair=HAIR[0], faja="6b4f37",
                     colours={"Tunica_Nino": ["736e66"]}), (-1.5, -0.4), -95, 0.74),
    ("Meiduena", dict(body="M", pose="estar", pieces=["Vestido_M", "Manto_M"], skin=SKIN[2], hair=HAIR[0],
                      colours={"Vestido_M": ["957040", "7e4230"], "Manto_M": ["2b2420"]}, dibujo={"Vestido_M": 1}),
     (1.6, 4.6), 160, 1.0),
    ("Boutius", dict(body="H", pose="estar", pieces=["Tunica_Nino"], skin=SKIN[2], hair=HAIR[2], faja="b3a68c",
                     colours={"Tunica_Nino": ["b3a68c"]}), (-0.2, 4.2), 25, 0.8),
]


def ground_and_hut():
    """A trodden croa with a dwelling of game/Fuentes/Cabanas behind (its LOD0 FBX, with the look of the huts)."""
    import bpy
    import cabanas_juego as cj
    bpy.ops.mesh.primitive_plane_add(size=80, location=(0, 10, 0))
    g = bpy.context.active_object
    gm = bpy.data.materials.new("suelo")
    nt = gm.node_tree
    bs = nt.nodes["Principled BSDF"]
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = 0.6
    n.inputs["Detail"].default_value = 8.0
    r = nt.nodes.new("ShaderNodeValToRGB")
    r.color_ramp.elements[0].position, r.color_ramp.elements[0].color = 0.42, (0.115, 0.095, 0.060, 1)
    r.color_ramp.elements[1].position, r.color_ramp.elements[1].color = 0.62, (0.110, 0.125, 0.055, 1)
    nt.links.new(n.outputs["Fac"], r.inputs[0])
    nt.links.new(r.outputs[0], bs.inputs["Base Color"])
    bs.inputs["Roughness"].default_value = 1.0
    g.data.materials.append(gm)
    mats = cj.materials()
    src = os.path.join(ROOT, "game", "Fuentes", "Cabanas")
    for piece, at, rot in (("SM_Vivienda_D5_Postes", (2.5, 9.5), 200), ("SM_Vivienda_D5_Entramado", (2.5, 9.5), 200),
                           ("SM_Vivienda_D5_Barro", (2.5, 9.5), 200), ("SM_Vivienda_D5_Cubierta", (2.5, 9.5), 200),
                           ("SM_Vivienda_D5_Puerta", (2.5, 9.5), 200), ("SM_Lenera", (-3.2, 8.0), 15)):
        path = os.path.join(src, piece + "_LOD0.fbx")
        if not os.path.isfile(path):
            continue
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=path)
        for ob in set(bpy.data.objects) - before:
            if ob.type != "MESH":
                continue
            for k, slot in enumerate(ob.material_slots):
                name = slot.material.name.split(".")[0] if slot.material else ""
                if name in mats:
                    ob.material_slots[k].material = mats[name]
            ob.location = (at[0], at[1], 0)
            ob.rotation_euler = (ob.rotation_euler[0], 0, math.radians(rot))


def render(prueba, threads):
    """The plano B: the croa on foot, a morning of overcast, ten people of three houses dressed."""
    import bpy
    import cabanas_juego as cj
    bodies, built = build_all()
    cj.reset_scene()
    res, samples = ((800, 450), 12) if prueba else ((1920, 1080), 64)
    sc = setup_render(res, samples, threads, exposure=-0.5)
    overcast(sc, sun_az=215, sun_el=30)
    ground_and_hut()
    marks = []
    from bpy_extras.object_utils import world_to_camera_view
    import mathutils
    for name, who, at, heading, scale in GROUP:
        person(name, bodies, built, cloth_mats(name, who), who, at, heading, scale)
    co = camera(sc, (0.4, -7.2, 1.62), (0.2, 2.6, 0.62), lens=30)
    bpy.context.view_layer.update()
    for name, who, at, heading, scale in GROUP:
        q = world_to_camera_view(sc, co, mathutils.Vector((at[0], at[1], 0.0)))
        marks.append((name, int(q.x * res[0]), int((1 - q.y) * res[1])))
    tmp = os.path.join(os.path.dirname(RENDER), "_ropa.png")
    sc.render.filepath = tmp
    t = time.time()
    bpy.ops.render.render(write_still=True)
    print("render %.0f s" % (time.time() - t))
    cap = ("Ropa provisional (U2a), plano B a la altura de los ojos: túnica y sayo prendido al hombro derecho; vestido "
           "(cenefa, cuadros o bandas) y manto; túnica sin teñir de niñas y niños. Todo [RECONSTRUCCIÓN] (biblia "
           "§2.2–§2.5). Cuerpo sustituto de la nube (MakeHuman, CC0) con el pelo pintado como el maniquí de Unreal.")
    cj.label(tmp, RENDER, res[0], res[1], [] if prueba else [], cap)
    os.remove(tmp)
    return RENDER


def lamina(prueba, threads):
    """For Iria: each set from the front, the side and the back, with the A pose of the FBX and the LOD by distance."""
    import bpy
    import cabanas_juego as cj
    from bpy_extras.object_utils import world_to_camera_view
    import mathutils
    bodies, built = build_all()
    cj.reset_scene()
    res, samples = ((1200, 600), 12) if prueba else ((2400, 1200), 40)
    sc = setup_render(res, samples, threads, exposure=-0.4)
    overcast(sc, sun_az=150, sun_el=35, strength=1.1)
    sets = [
        ("Ellos", dict(body="H", pose="estar", pieces=["Tunica_H", "Sayo_H"], colours={"Tunica_H": ["6b4f37"], "Sayo_H": ["4a3628"]}), 1.0),
        ("Túnica sola", dict(body="H", pose="estar", pieces=["Tunica_H"], colours={"Tunica_H": ["6b4f37"]}), 1.0),
        ("Ellas", dict(body="M", pose="estar", pieces=["Vestido_M", "Manto_M"], colours={"Vestido_M": ["7e4230", "957040"], "Manto_M": ["6b4f37"]}, dibujo={"Vestido_M": 3}), 1.0),
        ("Vestido: bandas", dict(body="M", pose="estar", pieces=["Vestido_M"], colours={"Vestido_M": ["957040", "7e4230"]}, dibujo={"Vestido_M": 1}), 1.0),
        ("Vestido: cuadros", dict(body="M", pose="estar", pieces=["Vestido_M"], colours={"Vestido_M": ["977064", "4a3628"]}, dibujo={"Vestido_M": 2}), 1.0),
        ("Niño", dict(body="H", pose="estar", pieces=["Tunica_Nino"], faja="6b4f37", colours={"Tunica_Nino": ["b3a68c"]}), 0.72),
        ("Niña", dict(body="M", pose="estar", pieces=["Tunica_Nina"], faja="7e4230", colours={"Tunica_Nina": ["736e66"]}), 0.75),
    ]
    marks = []
    slots = [(k % 4, k // 4) for k in range(8)]
    for k, (label_text, who, scale) in enumerate(sets):
        col, row = slots[k]
        x, z = -3.6 + col * 2.45, -row * 2.45
        for heading in (0, 90, 180):
            name = "p%d_%d" % (k, heading)
            root = person(name, bodies, built, cloth_mats(name, who), who, (x + (heading / 90 - 1) * 0.66, 0.0),
                          heading, scale)
            root.location.z = z
        marks.append((label_text, x, z))
    # the FBX as it goes to Unreal: the A pose (cloaks lifted with the arms)
    col, row = slots[7]
    x, z = -3.6 + col * 2.45, -row * 2.45
    for k, (key, pieces) in enumerate((("H", ["Tunica_H", "Sayo_H"]), ("M", ["Vestido_M", "Manto_M"]))):
        who = dict(body=key, pose="A", pieces=pieces, colours={p: ["6b4f37"] for p in pieces})
        root = person("A%d" % k, bodies, built, cloth_mats("A%d" % k, who), who, (x - 0.55 + 1.1 * k, 0.0), 0, 1.0)
        root.location.z = z
    marks.append(("FBX en pose A", x, z))
    fm = bpy.data.materials.new("fondo")
    fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.31, 0.29, 1)
    for row in (0, 1):
        bpy.ops.mesh.primitive_plane_add(size=1, location=(1.0, 0.6, -row * 2.45))
        floor = bpy.context.active_object
        floor.scale = (11.0, 2.6, 1.0)
        floor.data.materials.append(fm)
    co = camera(sc, (0.08, -30.0, -0.33), (0.08, 0.0, -0.33), ortho=10.4)
    bpy.context.view_layer.update()
    pix = []
    for text, mx, mz in marks:
        q = world_to_camera_view(sc, co, mathutils.Vector((mx, 0.0, mz + 1.86)))
        pix.append((text, int(q.x * res[0]), int((1 - q.y) * res[1]) - int(0.06 * res[1])))
    tmp = os.path.join(os.path.dirname(LAMINA), "_lamina.png")
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    cap = ("Lámina para Iria: cada juego de frente, de lado y de espaldas, con el maniquí pintado como en Unreal. Sayo "
           "sin capucha ni cuello, prendido al hombro derecho con fíbula de bronce; manto prendido delante (manto: "
           "[RECONSTRUCCIÓN]); dibujos del material: cenefa, bandas y cuadros. A la derecha, la pose A de los FBX: "
           "el sayo y el manto suben con los brazos y caen al bajarlos la animación.")
    cj.label(tmp, LAMINA, res[0], res[1], pix, cap)
    os.remove(tmp)
    return LAMINA


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--comprobar", action="store_true", help="read the FBX again, the fit and the budget")
    ap.add_argument("--render", action="store_true", help="docs/capturas/render/ropa-maniqui.jpg")
    ap.add_argument("--lamina", action="store_true", help="docs/capturas/render/ropa-maniqui-lamina.jpg")
    ap.add_argument("--prueba", action="store_true", help="low resolution, few samples")
    ap.add_argument("--threads", type=int, default=4)
    a = ap.parse_args(argv)
    if a.comprobar:
        return 0 if comprobar() else 1
    if a.render or a.lamina:
        if a.render:
            print("render:", render(a.prueba, a.threads))
        if a.lamina:
            print("lámina:", lamina(a.prueba, a.threads))
        return 0
    write_all()
    return 0 if comprobar() else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
