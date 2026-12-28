"""Our own hairstyles, beards and the woollen band of the 36 people, as hair cards (docs/arte/demo-arte.md 2.4, 2.6).

Iria keeps her veto on MetaHuman's stock hair and clothes (demo-arte 2.11 point 7 and 2.13 point 5):
tools/unreal/metahuman_gente.py takes them off and tools/unreal/pelo_poner.py puts these on. They are CARDS (textured
strips), not strands: the budget of 2.6 for the laptop and the shot A is cards for everyone.

1. The reference head: MakeHuman hm08 (CC0, humano.py) as an adult man, scaled to 23.2 cm from crown to chin (an
   adult man's head; MetaHuman does not publish the size of its heads: [SIN VERIFICAR] until the PC, where the offset
   of the manifest is tuned). The measures go to the manifest ("cabeza_referencia").
2. The strands of each style are those of the portraits (figura.hair: middle parting, pulled back over the crown and
   gathered at the nape, Iria 16-12), turned into cards: one strip per guide strand, lying on the scalp and turning
   freely where the hair hangs (tails, braids, loose hair), plus a "casquete" (a thin shell over the scalp, so no
   skin shows between the cards). The braid is two crossed cards with a braid drawn in the atlas. The beards are short
   cards on a shell with stubble whose density is in the vertex colour (R); the band, a woollen strip with its knot.
3. Three LOD per piece (LOD1 about 40 % of the cards and wider, LOD2 about 15 % and the shell simplified), one FBX
   per LOD, 1 unit = 1 cm, pivot between the ears (tragion, approximate), the face to Blender -Y = Unreal +Y (as a
   MetaHuman), material slots "Pelo" (hair, beard, shells) and "Lana" (ties and band).
4. The atlas, drawn here with numpy (2048 x 2048, our own): T_Pelo_Color (the grey value of each strand: the
   material tints it with the person's colour), T_Pelo_Alfa and T_Pelo_RaizPunta (R root to tip, G one number per
   strand: the grey hairs and the stubble's density, B clump occlusion). Vertex colour "Pelo": R density (1 on the
   cards), G a number per card, B root to tip along the card.
5. manifiesto.json: pieces, LODs, triangles, boxes, who wears each, the hairstyle each band is fitted to, and the hook.
6. --lamina: docs/capturas/render/peinados.jpg, every piece on the reference head with three lights and angles.

Which pieces: tools/unreal/pelo_poner.pieces_for(person) (single definition, from reparto.json). Everything is
[RECONSTRUCCIÓN] after Strabo III 3, 7 (long hair, tied to the forehead to fight) and Iria's rules (demo-arte 2.4,
2.11 point 4-5, 3.1): no shaved sides, no perfect parting, no fringe but on one boy, no dreadlocks, no Gaulish
moustache, no long plaited beard.

Needs Blender as a Python module (tools/render/README.md; /tmp/blendenv/bin/python). Usage:
  python tools/render/pelo_juego.py                    # FBX, textures and manifest (about 2 min)
  python tools/render/pelo_juego.py --lamina           # and the sheet (about 15 min with 4 threads)
  python tools/render/pelo_juego.py --lamina --prueba --solo SM_Pelo_Trenza   # a quick look at one piece
  python tools/render/pelo_juego.py --comprobar        # re-read the FBX: units, LODs, triangles, boxes
"""
from __future__ import annotations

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
import pelo_poner  # noqa: E402

OUT_DIR = pelo_poner.PELO_DIR
SHEET = os.path.join(ROOT, "docs", "capturas", "render", "peinados.jpg")
ATLAS = 2048
HEAD_H = 0.232                        # crown to chin of the reference head, m
LOD_SCREEN = (1.0, 0.3, 0.1)
LODS = (0, 1, 2)
BUDGET = {"peinado": (15000, 6000, 2200), "barba": (7000, 2400, 900), "cinta": (1200, 600, 300)}
HOOK_CM = (0.0, -1.0, 2.8)            # (measured on MH_01 on the laptop, 28-12-2026) head bone -> tragion in the skeletal mesh's space (Unreal: +Y forward, +Z up)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FONT_B = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

# Atlas regions: (u0, v0, u1, v1) in image coordinates (v down), columns, metres that a full column stands for.
REG = {
    "largo": ((0.0, 0.0, 0.5, 1.0), 8, 0.42),
    "fino": ((0.5, 0.0, 0.625, 1.0), 2, 0.42),
    "trenza": ((0.625, 0.0, 0.75, 1.0), 2, 0.42),
    "corto": ((0.75, 0.0, 1.0, 0.5), 4, 0.05),
    "casquete": ((0.75, 0.5, 1.0, 0.75), 1, None),
    "sombra": ((0.75, 0.75, 1.0, 1.0), 1, None),
}

# The hairstyles of the cast (reparto.json pelo.peinado): figura.hair's style and what changes.
STYLES = {
    "atado_atras": dict(base="tied", tail=0.08, length=0.30, n=430, w=0.024, wisps=(3, 2),
                        ficha="Recogido atrás: todo el pelo a la nuca, atado con una cinta o cordón de lana y una cola "
                              "corta (unos 8 cm), con algún mechón suelto en las sienes y la nuca. Ellos, para trabajar "
                              "(Iria §2.11, 4; §2.14)."),
    "coleta": dict(base="tied", tail=0.24, length=0.30, n=430, w=0.024, wisps=(3, 2),
                   ficha="Coleta: recogido en la nuca y la cola suelta por la espalda (unos 24 cm), con algún mechón "
                         "suelto en las sienes y la nuca. Ellos (Iria §2.11, 4; §2.14)."),
    "mono_bajo": dict(base="bun", length=0.30, n=430, w=0.024, loose_bun=True, wisps=(0, 2),
                      ficha="Moño bajo: recogido y enrollado en la nuca, flojo y algo aplastado, con alguna punta "
                            "suelta, para moler y cocinar. Ellas (Iria §2.11, 4; §2.14)."),
    "recogido_bajo_manto": dict(base="bun", length=0.30, n=380, w=0.024, flatten=0.45, wisps=(6, 0),
                                ficha="Recogido bajo el manto: moño pequeño y pegado a la nuca, con pocos mechones finos "
                                      "sueltos en las sienes. Es solo lo que asoma: nunca sale sin el manto o el paño "
                                      "encima; sin manto, el moño bajo (pelo_poner.pieces_for; Iria §2.11, 4 y §2.14; "
                                      "biblia §3.6)."),
    "trenza": dict(base="plait", length=0.42, n=430, w=0.024, low_plait=0.035,
                   ficha="Trenza: el pelo a la nuca y trenzado por la espalda desde abajo de la nuca, con un cordón al "
                         "final. Ellas y alguna niña (Iria §2.11, 4; §2.14)."),
    "suelto": dict(base="loose", length=0.30, n=380, w=0.028, broken_part=True,
                   ficha="Suelto: largo hasta los hombros, con la raya torcida y rota, el pelo cayendo más a un lado "
                         "(nunca raya recta y limpia). Algún hombre (Estrabón III 3, 7; Iria §2.14)."),
    "suelto_revuelto": dict(base="loose", messy=True, length=0.22, n=420, w=0.026,
                            ficha="Suelto y revuelto, sin cortar: niñas y niños (Iria §2.11, 4)."),
    "suelto_sin_cortar": dict(base="loose", messy=True, length=0.13, n=380, w=0.024,
                              ficha="Suelto sin cortar, más corto: criaturas de 2 a 4 años (sobre la cabeza adulta; en "
                                    "el juego se escala, pelo_poner.head_scale)."),
    "flequillo": dict(base="loose", messy=True, length=0.17, n=380, w=0.026, fringe=70,
                      ficha="Revuelto con flequillo desigual, de puntas de distinto largo (cortado a cuchillo o "
                            "crecido): uno solo, en un niño de 7 años (Iria §2.11, 4; §2.14)."),
}
ENTRADAS = {"line_front": 0.62}       # figura.scalp_mask's default is 0.42: the forehead corners and the front recede
BEARDS = {
    "corta_desigual": dict(cards=650, length=0.016, width=0.011, shell="full",
                           ficha="Barba corta y desigual, con bigote: más larga a parches, rala en lo alto de las "
                                 "mejillas y con el borde irregular (de 3 a 8 de cada 10 hombres adultos, Iria §2.11, 5 "
                                 "y §2.14)."),
    "rala": dict(cards=170, length=0.008, width=0.007, shell="patchy",
                 ficha="Barba rala a parches: los de 17 a 24 años (Iria §3.1, 2)."),
    # In the skin (Iria §2.14): MetaHuman's skin gets the shadow (metahuman_gente.skin_beard); these shells are the
    # fallback only if the skin does not take it (pelo_poner.pieces_for(person, skin_beard=False)): very short, dark.
    "rasurado_malo": dict(cards=0, shell="bad_shave", skin=True,
                          ficha="Rasurado mal, EN LA PIEL: sombra con zonas más largas bajo la mandíbula y junto a las "
                                "orejas y dos o tres marcas de corte pequeñas, sin sangre (Iria §3.1, 2 y §2.14; con qué "
                                "se rasuraban, [SIN VERIFICAR]). Esta malla es solo la reserva si la piel de MetaHuman "
                                "no lo admite: sin tarjetas, muy corta y más oscura que el pelo."),
    "sombra_desigual": dict(cards=0, shell="shadow", skin=True,
                            ficha="Sin barba, con sombra desigual, EN LA PIEL (Iria §3.1, 2 y §2.14). Esta malla es "
                                  "solo la reserva si la piel de MetaHuman no lo admite."),
}
# Small shaving nicks of the bad shave (Iria §2.14: small, no blood): where (side +1 left, height from the mouth in
# m, sideways from the mouth in m) and length in mm. The sheet draws them on the reference head; on the PC they go
# into the skin with the shadow (metahuman_gente.skin_beard), [SIN VERIFICAR] until there.
NICKS = ((1, -0.045, 0.045, 4.0), (-1, -0.052, 0.030, 3.0), (1, -0.020, 0.058, 2.5))
BAND_FICHA = ("Cinta de lana a la frente, con su nudo atrás y las puntas colgando; nunca de cuero (Iria §3.1, 1). Una de "
              "cada tres personas de 14 años o más, más entre los hombres jóvenes (Estrabón III 3, 7: «se atan el pelo a "
              "la frente antes de combatir»).")


# ------------------------------------------------------------------------------------------------ the head
class Head:
    """The reference figure, its head frame and a quick lookup of the skin around the head."""

    def __init__(self):
        import figura
        # Built at the size figura's thresholds were tuned for (a 1.70 m man: about 22 cm of head) and scaled to
        # HEAD_H only when written (self.k): figura.scalp_mask keeps the scalp within 15 cm of the skull centre.
        fig = figura.Figure("M", 35, 1.70)
        self.k = HEAD_H / self.measure(fig)["alto"]
        self.fig = fig
        self.C, (self.fwd, self.up, self.left), self.radii = figura.head_frame(fig)
        self.pivot = self.C - self.up * 0.04
        ids = fig.body_ids
        d = fig.V[ids] - self.C
        r = np.linalg.norm(d, axis=1)
        near = r < 0.17
        self.hv = fig.V[ids][near]
        self.hn = fig.N[ids][near]
        self.hu = d[near] / r[near, None]
        self.hr = r[near]
        self.size = {key: v * self.k for key, v in self.measure(fig).items()}

    def measure(self, fig):
        import figura
        V = fig.V[fig.body_ids]
        e, m = fig.lm["eye"], fig.lm["mouth"]
        top = V[:, 2].max()
        front = (np.abs(V[:, 0] - e[0]) < 0.015) & (V[:, 1] < e[1]) & (V[:, 2] < m[2]) & (V[:, 2] > m[2] - 0.08)
        chin = V[front, 2].min()
        C, (fwd, up, left), _r = figura.head_frame(fig)
        z0 = e[2] + 0.02
        ring = V[(np.abs(V[:, 2] - z0) < 0.006) & (np.linalg.norm(V[:, :2] - C[:2], axis=1) < 0.13)][:, :2]
        hull = convex_hull(ring)
        per = float(np.sum(np.linalg.norm(hull - np.roll(hull, 1, 0), axis=1)))
        return {"alto": float(top - chin), "ancho": float(np.ptp(ring[:, 0])), "largo": float(np.ptp(ring[:, 1])),
                "perimetro": per}

    def skin_r(self, P):
        """Radius of the skin from the skull centre in the direction of each point."""
        d = P - self.C
        u = d / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9)
        out = np.empty(len(P))
        for i in range(0, len(P), 4000):
            k = np.argmax(u[i:i + 4000] @ self.hu.T, axis=1)
            out[i:i + 4000] = self.hr[k]
        return out

    def push(self, p, off):
        """Push a point out of the skin of the head to `off` above it (nearest vertex and its normal)."""
        k = int(np.argmin(np.sum((self.hv - p) ** 2, axis=1)))
        h = float((p - self.hv[k]) @ self.hn[k])
        return p + self.hn[k] * (off - h) if h < off else p


def convex_hull(P):
    P = sorted(map(tuple, P))
    if len(P) < 3:
        return np.array(P)

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in P:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(P):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return np.array(lower[:-1] + upper[:-1])


# ------------------------------------------------------------------------------------------------ mesh buffer
class Buf:
    """Triangles in chunks: per-vertex position, normal, UV (Blender convention), colour; one slot per chunk."""

    def __init__(self):
        self.chunks = []

    def add(self, V, N, UV, COL, F, slot):
        """Each triangle is wound so that its face looks where its vertex normals look: Cycles and a two-sided
        material in Unreal flip the shading normal of a back face, and a card wound the other way goes black."""
        V, N, F = np.asarray(V, float), np.asarray(N, float), np.asarray(F, int).reshape(-1, 3)
        if len(F):
            g = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
            back = np.sum(g * (N[F[:, 0]] + N[F[:, 1]] + N[F[:, 2]]), axis=1) < 0
            F = F.copy()
            F[back] = F[back][:, ::-1]
        self.chunks.append([V, N, np.asarray(UV, float), np.asarray(COL, float), F, slot])

    def extend(self, other):
        self.chunks += [[c[0].copy(), c[1], c[2], c[3], c[4], c[5]] for c in other.chunks]

    def arrays(self):
        if not self.chunks:
            return np.zeros((0, 3)), np.zeros((0, 3)), np.zeros((0, 2)), np.zeros((0, 4)), np.zeros((0, 3), int), []
        F, slots, base = [], [], 0
        for c in self.chunks:
            F.append(c[4] + base)
            slots += [c[5]] * len(c[4])
            base += len(c[0])
        return (np.concatenate([c[0] for c in self.chunks]), np.concatenate([c[1] for c in self.chunks]),
                np.concatenate([c[2] for c in self.chunks]), np.concatenate([c[3] for c in self.chunks]),
                np.concatenate(F), slots)

    def tris(self):
        return sum(len(c[4]) for c in self.chunks)


def region_uv(name, col, u, v_img):
    """UV (Blender, v up) of a point at fractions u (across) and v_img (down) of column col of a region."""
    (u0, v0, u1, v1), ncols, _len = REG[name]
    w = (u1 - u0) / ncols
    uu = u0 + w * (col + 0.04 + 0.92 * np.asarray(u))
    vv = v0 + (v1 - v0) * np.asarray(v_img)
    return np.stack([uu, 1.0 - vv], -1)


def resample(P, n):
    seg = np.linalg.norm(np.diff(P, axis=0), axis=1)
    s = np.concatenate([[0.0], np.cumsum(seg)])
    t = np.linspace(0.0, s[-1], n)
    return np.stack([np.interp(t, s, P[:, k]) for k in range(3)], 1), float(s[-1])


def card(buf, head, P, width, seg, kmax, region, rng, twist=0.0, flat=False, kmin=3, tip=0.45, gather=None, lie=False,
         root=0.0):
    """One strip along the strand P: lying on the scalp, free (and turned by `twist`) where the hair hangs.
    `lie`: pulled-back hair lies on the head everywhere above the nape, however far it stands off over the crown
    (a strip turned there shows its edge against the sky: the hard lines at the crown, demo-arte §2.9).
    `root`: where along root-to-tip the card starts (vertex B; the material darkens the root): the fluff over the
    crown is not darkened, or its roots draw a dark rim on the crown's outline."""
    L = float(np.sum(np.linalg.norm(np.diff(P, axis=0), axis=1)))
    if L < 0.004:
        return
    K = int(np.clip(L / seg + 2, kmin, kmax))
    Q, L = resample(P, K)
    T = np.gradient(Q, axis=0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    C = head.C
    off = np.linalg.norm(Q - C, axis=1) - head.skin_r(Q)
    w = np.zeros(K) if lie else np.clip((off - 0.02) / 0.03, 0, 1)
    w = np.maximum(w, np.clip((C[2] - 0.05 - Q[:, 2]) / 0.06, 0, 1))
    if flat:
        w = np.zeros(K)
    nh = Q - C
    nh /= np.linalg.norm(nh, axis=1, keepdims=True)
    nf = np.zeros_like(Q)
    nf[:, :2] = Q[:, :2] - C[:2]
    ln = np.linalg.norm(nf, axis=1, keepdims=True)
    nf = np.where(ln > 1e-4, nf / np.maximum(ln, 1e-9), -head.fwd)
    R = (1 - w)[:, None] * nh + w[:, None] * nf
    B = np.cross(T, R)
    B /= np.maximum(np.linalg.norm(B, axis=1, keepdims=True), 1e-9)
    th = (w * twist)[:, None]
    B = B * np.cos(th) + np.cross(T, B) * np.sin(th)
    t = np.linspace(0, 1, K)
    prof = (0.35 + 0.65 * np.minimum(t / 0.15, 1.0)) * (1 - (1 - tip) * t ** 2)
    if gather is not None:     # thinner where the hair is gathered at the nape (no crumpled bunch of wide strips)
        prof = prof * (0.3 + 0.7 * np.clip(np.linalg.norm(Q - gather, axis=1) / 0.06, 0, 1))
    half = (width * prof / 2)[:, None]
    V = np.concatenate([Q - B * half, Q + B * half])
    N0 = np.cross(B, T)
    N0 *= np.sign(np.sum(N0 * nh, axis=1, keepdims=True) + 1e-9)
    Nv = 0.55 * nh + 0.45 * N0
    Nv /= np.linalg.norm(Nv, axis=1, keepdims=True)
    N = np.concatenate([Nv, Nv])
    _box, ncols, reg_len = REG[region]
    col = int(rng.integers(ncols))
    frac = 1.0 if reg_len is None else min(1.0, L / reg_len)
    vimg = (1 - frac) + frac * t
    flip = rng.uniform() < 0.5
    ua, ub = (1.0, 0.0) if flip else (0.0, 1.0)
    UV = np.concatenate([region_uv(region, col, np.full(K, ua), vimg), region_uv(region, col, np.full(K, ub), vimg)])
    g = rng.uniform()
    COL = np.concatenate([np.stack([np.ones(K), np.full(K, g), root + (1 - root) * t, np.ones(K)], 1)] * 2)
    F = []
    for i in range(K - 1):
        a, b, c, d = i, i + 1, K + i + 1, K + i
        F += [[a, b, c], [a, c, d]]
    buf.add(V, N, UV, COL, F, "Pelo")


# ------------------------------------------------------------------------------------------------ strands
def curve_strands(ob):
    c = ob.data
    P = np.zeros(len(c.points) * 3, np.float32)
    c.attributes["position"].data.foreach_get("vector", P)
    P = P.reshape(-1, 3).astype(float)
    try:
        off = np.zeros(len(c.curves) + 1, np.int32)
        c.curve_offset_data.foreach_get("value", off)
    except Exception:  # noqa: BLE001 - another way to read the offsets
        off = np.array([cv.first_point_index for cv in c.curves] + [len(c.points)])
    return [P[off[i]:off[i + 1]] for i in range(len(off) - 1)]


def mesh_arrays(ob, evaluated=True):
    import bpy
    if evaluated:
        dg = bpy.context.evaluated_depsgraph_get()
        ev = ob.evaluated_get(dg)
        me = ev.to_mesh()
    else:
        me = ob.data
    me.calc_loop_triangles()
    V = np.array([tuple(ob.matrix_world @ v.co) for v in me.vertices])
    F = np.array([tuple(t.vertices) for t in me.loop_triangles], int)
    if evaluated:
        ev.to_mesh_clear()
    return V, F


def clear_objects():
    import bpy
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.hair_curves, bpy.data.materials):
        for item in list(coll):
            if item.users == 0:
                coll.remove(item)


def grow(head, name, spec, entradas, seed):
    """The strands (list of arrays), the thin loose locks (cards of their own, narrower) and the ties (list of (V, F)
    by LOD detail) of one hairstyle."""
    import figura
    rng = np.random.default_rng(seed)
    ob, extras = figura.hair(head.fig, spec["base"], rng, n=spec["n"], length=spec["length"],
                             messy=spec.get("messy", False), tail=spec.get("tail"),
                             hairline=ENTRADAS if entradas else None)
    strands = curve_strands(ob)
    ties = [(mesh_arrays(e, True), mesh_arrays(e, False)) for e in extras]
    clear_objects()
    if spec.get("flatten"):
        strands = flatten(head, strands, spec["flatten"])
    if spec.get("loose_bun"):
        strands = loosen_bun(head, strands, rng)
    if spec.get("broken_part"):
        strands = break_parting(head, strands, rng)
    thin = []
    if spec.get("wisps"):
        temples, napes = spec["wisps"]
        thin = wisps(head, rng, temples, napes, entradas, soft=bool(spec.get("flatten")))
    if spec.get("fringe"):
        strands = [s for s in strands if not front_root(head, s[0])] + fringe(head, rng, spec["fringe"])
    return strands, thin, ties


def front_root(head, p):
    u = (p - head.C) / np.linalg.norm(p - head.C)
    return u @ head.fwd > 0.45 and abs(u @ head.left) < 0.55


def flatten(head, strands, k):
    """Bring the hair close to the head (a small bun under the cloak): what stands off the skin by less than 7 cm
    is pulled in to `k` of its height."""
    out = []
    for s in strands:
        r = np.linalg.norm(s - head.C, axis=1)
        rs = head.skin_r(s)
        h = r - rs
        u = (s - head.C) / r[:, None]
        h2 = np.where(h < 0.07, np.maximum(0.0015, h * k), h)
        out.append(head.C + u * (rs + h2)[:, None])
    return out


BUN_POINTS = 26        # figura.hair winds the last 26 points of each strand of 'bun' round the knot


def loosen_bun(head, strands, rng):
    """The low bun, loose and lived in (Iria §2.14: «menos redondo y apretado, con alguna punta suelta»): wider than
    tall and flatter against the nape, every turn at its own radius, and one strand in eight with its end out."""
    nape = nape_point(head)
    bc = nape - head.fwd * 0.016 - head.up * 0.004
    out = []
    for s in strands:
        if len(s) <= BUN_POINTS + 2:
            out.append(s)
            continue
        s = s.copy()
        b = s[-BUN_POINTS:] - bc
        x, y, z = b @ head.left, b @ head.up, b @ -head.fwd
        wob = 1.0 + rng.normal(0, 0.16) + 0.14 * np.sin(np.linspace(0, rng.uniform(4, 9), BUN_POINTS) + rng.uniform(0, 6))
        x, y, z = x * 1.32 * wob, (y * 0.68 - 0.004) * wob, z * 0.6
        s[-BUN_POINTS:] = bc + np.outer(x, head.left) + np.outer(y, head.up) - np.outer(z, head.fwd)
        if rng.uniform() < 0.2:            # a loose end: out of the knot and down a few centimetres
            p, d = s[-1].copy(), s[-1] - s[-2]
            d = d / max(np.linalg.norm(d), 1e-9) - head.up * 1.2
            tail = []
            for _k in range(int(rng.integers(4, 9))):
                d = d / np.linalg.norm(d)
                p = p + d * 0.009
                d = d - head.up * 0.35 + rng.normal(0, 0.15, 3)
                tail.append(p.copy())
            s = np.vstack([s, tail])
        out.append(s)
    return out


def break_parting(head, strands, rng):
    """No clean middle parting (Iria §2.4 and §2.14): the parting runs crooked, off the middle and broken, and the
    hair falls more to one side. Strands rooted between the middle and that crooked line cross over: their path is
    the mirror of their own, reached from their real root in a few points; near the line some cross at random."""
    C, fwd, up, left = head.C, head.fwd, head.up, head.left
    ph = rng.uniform(0, 6.3)
    out = []
    for s in strands:
        u0 = (s[0] - C) / np.linalg.norm(s[0] - C)
        x, f, y = float(u0 @ left), float(u0 @ fwd), float(u0 @ up)
        if y < 0.15 or len(s) < 6:
            out.append(s)
            continue
        line = 0.16 + 0.07 * math.sin(ph + f * 7.0) + 0.04 * math.sin(ph * 2.3 + f * 17.0)   # to the left, crooked
        cross = 0.0 < x < line or (abs(x - line) < 0.05 and rng.uniform() < 0.35)
        if not cross:
            out.append(s)
            continue
        d = s - C
        m = s - 2.0 * np.outer(d @ left, left)            # the mirror through the middle of the head
        k = min(5, len(s) - 1)
        w = np.clip(np.arange(len(s)) / k, 0, 1)[:, None]
        w = w * w * (3 - 2 * w)
        q = s * (1 - w) + m * w
        q[1:k + 1] = np.array([head.push(p, 0.002) for p in q[1:k + 1]])
        out.append(q)
    return out


def wisps(head, rng, n_temple, n_nape, entradas, soft=False):
    """A few thin loose locks at the temples and the nape (Iria §2.14): each its own length and way, never a
    combed fan of parallel strands. `soft`: under the cloak, finer and shorter."""
    import figura
    fig = head.fig
    mask = figura.scalp_mask(fig, **(ENTRADAS if entradas else {}))
    roots, _nr = figura.sample_surface(fig.V, fig.body_faces, mask, (n_temple + n_nape + 1) * 200, rng)
    mg = figura.hair_margin(fig, roots, **(ENTRADAS if entradas else {}))
    u = (roots - head.C) / np.linalg.norm(roots - head.C, axis=1, keepdims=True)
    temple = (mg < 0.14) & (np.abs(u @ head.left) > 0.45) & (u @ head.fwd > -0.2)
    nape = (mg < 0.25) & (u @ head.fwd < -0.25) & (u @ head.up < 0.05)
    picks = []
    for sel, n in ((temple, n_temple), (nape, n_nape)):
        cand = roots[sel]
        if n and len(cand):        # spread round the edge: no two locks from the same spot
            order = rng.permutation(len(cand))
            chosen = []
            for i in order:
                if all(np.linalg.norm(cand[i] - c) > 0.015 for c in chosen):
                    chosen.append(cand[i])
                if len(chosen) == n:
                    break
            picks += [(c, sel is nape) for c in chosen]
    out = []
    for r0, at_nape in picks:
        side = head.left * np.sign((r0 - head.C) @ head.left)
        d = -head.up + side * rng.uniform(0.0, 0.45) + head.fwd * rng.normal(0, 0.35 if not at_nape else 0.2)
        if at_nape:
            d = d - head.fwd * 0.3
        p = r0.copy()
        pts = [p.copy()]
        L = rng.uniform(0.03, 0.06) if soft else rng.uniform(0.04, 0.09)
        ph, amp = rng.uniform(0, 6.3), rng.uniform(0.2, 0.6)
        for s_ in range(int(L / 0.006)):
            d = d / np.linalg.norm(d)
            p = p + d * 0.006 + side * math.sin(ph + s_ * 0.9) * amp * 0.002 + rng.normal(0, 0.0008, 3)
            p = head.push(p, 0.003)
            d = d - head.up * 0.15
            pts.append(p.copy())
        out.append(np.array(pts))
    return out


def fringe(head, rng, n):
    """The fringe (Iria §2.14): from the front of the scalp forward and down over the forehead, ending unevenly above
    the brows, in locks of different length (cut with a knife, or grown), never a straight scissor line."""
    import figura
    fig = head.fig
    mask = figura.scalp_mask(fig, line_front=0.36)
    roots, _nr = figura.sample_surface(fig.V, fig.body_faces, mask, n * 12, rng)
    roots = np.array([r for r in roots if front_root(head, r)])[:n]
    brow = fig.lm["eye"][2] + 0.022
    ph = rng.uniform(0, 6.3)
    out = []
    for r0 in roots:
        p = r0.copy()
        x = float((r0 - head.C) @ head.left)
        d = head.fwd * 0.8 + head.up * 0.2 + head.left * rng.normal(0, 0.22)
        # locks: a slow wave across the forehead, a lock-sized jump, and some much shorter or longer
        stop = brow + 0.014 + 0.010 * math.sin(ph + x * 70.0) + 0.008 * math.sin(ph * 3.1 + x * 190.0) \
            + rng.uniform(-0.006, 0.006)
        r = rng.uniform()
        stop += 0.022 if r < 0.15 else (-0.012 if r > 0.9 else 0.0)
        pts = [p.copy()]
        for _s in range(40):
            d = d * 0.82 - head.up * 0.32 + head.fwd * 0.04
            d /= np.linalg.norm(d)
            p = head.push(p + d * 0.006, 0.004 + rng.uniform(0, 0.003))
            pts.append(p.copy())
            if p[2] < stop:
                break
        out.append(np.array(pts))
    return out


def tidy_back(head, strands, nape, rng):
    """Pulled-back hair: the strands rooted on the back of the head go straight down to the nape. figura.hair takes
    them over the crown first (fine with 20 000 hairs); as cards those loops cross into a scribble."""
    out = []
    ug = (nape - head.C) / np.linalg.norm(nape - head.C)
    for s_ in strands:
        u0 = (s_[0] - head.C) / np.linalg.norm(s_[0] - head.C)
        if u0 @ head.fwd > -0.15:
            out.append(s_)
            continue
        k = int(np.argmin(np.linalg.norm(s_ - nape, axis=1)))
        ang = math.acos(float(np.clip(u0 @ ug, -1, 1)))
        n = max(3, int(ang / 0.08))
        t = np.linspace(0, 1, n)
        so = max(math.sin(ang), 1e-6)
        dirs = np.array([(math.sin((1 - x) * ang) * u0 + math.sin(x * ang) * ug) / so for x in t]) if ang > 1e-3 \
            else np.tile(u0, (n, 1))
        dirs /= np.linalg.norm(dirs, axis=1, keepdims=True)
        rs = head.skin_r(head.C + dirs * 0.1)
        off = rng.uniform(0.003, 0.011) * (0.4 + 0.6 * np.sin(math.pi * t))
        pts = head.C + dirs * (rs + 0.0015 + off)[:, None]
        out.append(np.vstack([pts, s_[k + 1:]]))
    return out


def nape_point(head):
    rx, ry, rzb, rzf = head.radii
    return head.C - head.fwd * (rzb * 0.95) - head.up * (ry * 0.55)


def braid_path(head, length, start=None):
    import figura
    prof = figura.body_profile(head.fig)
    nape = nape_point(head) if start is None else start
    d = -head.up * 0.92 - head.fwd * 0.38
    d /= np.linalg.norm(d)
    pts = [nape + d * s for s in np.linspace(0, length, 18)]
    return np.array([figura.out_of_body(prof, q, 0.02) if q[2] < head.C[2] - 0.08 else q for q in pts])


# ------------------------------------------------------------------------------------------------ pieces
def lod_params(lod):
    return [dict(keep=1.0, wk=1.0, seg=0.032, kmax=12), dict(keep=0.40, wk=1.5, seg=0.05, kmax=8),
            dict(keep=0.15, wk=2.4, seg=0.09, kmax=5)][lod]


def subset(n, keep, seed):
    rng = np.random.default_rng(seed)
    idx = np.arange(n)
    if keep >= 1.0:
        return idx
    return np.sort(rng.choice(n, max(3, int(round(n * keep))), replace=False))


def cap_buf(head, entradas, lod, value=0.1):
    """The shell over the scalp (1.8 mm off the skin), its texture streaked from the crown down to a soft hairline."""
    import figura
    fig = head.fig
    kw = ENTRADAS if entradas else {}
    mask = figura.scalp_mask(fig, **kw)
    T = figura.tri_faces(fig.body_faces)
    T = T[mask[T].all(1)]
    ids = np.unique(T)
    remap = -np.ones(len(fig.V), int)
    remap[ids] = np.arange(len(ids))
    V = fig.V[ids] + fig.N[ids] * 0.0018
    F = remap[T]
    mg = figura.hair_margin(fig, V, **kw)
    d = V - head.C
    az = np.abs(np.arctan2(d @ head.left, d @ head.fwd)) / math.pi
    vimg = np.clip(1 - mg / 0.45, 0.03, 1)
    UV = region_uv("casquete", 0, az, vimg)
    rng = np.random.default_rng(7)
    COL = np.stack([np.ones(len(V)), rng.uniform(size=len(V)), np.full(len(V), value), np.ones(len(V))], 1)
    N = fig.N[ids]
    b = Buf()
    b.add(V, N, UV, COL, F, "Pelo")
    ratio = (1.0, 0.45, 0.18)[lod]
    return decimate(b, ratio) if ratio < 1 else b


def decimate(b, ratio):
    """Collapse-decimate a buffer in Blender (UV and colour follow); one slot only."""
    import bpy
    ob = to_object("tmp_dec", b, {"Pelo": None, "Lana": None}, normals=False)
    m = ob.modifiers.new("dec", "DECIMATE")
    m.ratio = ratio
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = ev.to_mesh()
    me.calc_loop_triangles()
    V = np.array([tuple(v.co) for v in me.vertices])
    F = np.array([tuple(t.vertices) for t in me.loop_triangles], int)
    uvl = me.uv_layers["UV_Pelo"].data
    UV = np.zeros((len(V), 2))
    for loop in me.loops:
        UV[loop.vertex_index] = uvl[loop.index].uv
    col = np.zeros(len(V) * 4, np.float32)
    me.color_attributes["Pelo"].data.foreach_get("color", col)
    N = np.array([tuple(v.normal) for v in me.vertices])
    ev.to_mesh_clear()
    slot = b.chunks[0][5]
    bpy.data.objects.remove(ob, do_unlink=True)
    out = Buf()
    out.add(V, N, UV, col.reshape(-1, 4), F, slot)
    return out


def ties_buf(ties, lod):
    import figura
    b = Buf()
    for (dense, coarse) in ties:
        V, F = dense if lod < 2 else coarse
        n = len(V)
        b.add(V, figura.vertex_normals(V, F), np.zeros((n, 2)), np.ones((n, 4)), F, "Lana")
    return b


def low_nape(head, drop):
    """Where a plait starts when it starts low (Iria §2.14: «desde la nuca»): `drop` below the gathering point,
    close to the neck."""
    return nape_point(head) - head.up * drop + head.fwd * (drop * 0.3)


def to_low_nape(head, strands, nape, low):
    """Every strand cut where it reaches the gathering point and taken on, close to the head, to the low one."""
    out = []
    for s in strands:
        k = np.nonzero(np.linalg.norm(s - nape, axis=1) < 0.025)[0]
        s = s[:k[0] + 1] if len(k) and k[0] >= 2 else s
        a = s[-1]
        ext = [head.push(a + (low - a) * t, 0.002) for t in (0.25, 0.5, 0.75)] + [low + (a - low) * 0.1]
        out.append(np.vstack([s, ext]))
    return out


def hair_piece(head, name, value, entradas, seed):
    spec = STYLES[value]
    strands, thin, ties = grow(head, name, spec, entradas, seed)
    nape = nape_point(head)
    gathered = spec["base"] in ("tied", "plait", "bun")
    if gathered:
        strands = tidy_back(head, strands, nape, np.random.default_rng(seed + 2))
    braid = None
    gather = nape if gathered else None
    if spec["base"] == "plait":
        low = low_nape(head, spec.get("low_plait", 0.0))
        strands = to_low_nape(head, strands, nape, low)
        shift = low - nape                       # the ties of figura.hair go down with the plait
        ties = [((d[0] + shift, d[1]), (c[0] + shift, c[1])) for d, c in ties]
        braid = braid_path(head, spec["length"], low)
        gather = low
    rng0 = np.random.default_rng(seed + 1)
    turn = 1.3 if gathered else 0.45
    twists = rng0.uniform(-turn, turn, len(strands))
    tip = 0.2 if spec.get("fringe") else 0.45
    bufs = []
    for lod in LODS:
        lp = lod_params(lod)
        b = Buf()
        rng = np.random.default_rng(seed + 10 + lod)
        for i in subset(len(strands), lp["keep"], seed + 20):
            card(b, head, strands[i], spec["w"] * lp["wk"], lp["seg"], lp["kmax"], "largo", rng, twist=twists[i],
                 gather=gather, lie=gathered, tip=tip)
        if lod == 0:      # a sparse outer layer of stray hairs: the hair has some fluff, it is not a painted cap
            for i in subset(len(strands), 0.12, seed + 30):
                s_ = strands[i]
                out = (s_ - head.C) / np.linalg.norm(s_ - head.C, axis=1, keepdims=True)
                card(b, head, s_ + out * 0.004, spec["w"] * 0.8, 0.03, 12, "fino", rng, twist=twists[i] * 0.5,
                     gather=gather, lie=gathered, root=0.5)
        if lod < 2:       # the loose locks: thin cards of the fine strands (Iria §2.14)
            wk = 0.42 if spec.get("flatten") else 0.6
            for s_ in thin:
                card(b, head, s_, spec["w"] * wk * lp["wk"], 0.012, 8, "largo", rng, twist=rng.uniform(-0.8, 0.8),
                     tip=0.3, kmin=4, root=0.3)
        if braid is not None:
            braid_cards(b, head, braid, lod)
        b.extend(cap_buf(head, entradas, lod))
        b.extend(ties_buf(ties, lod))
        bufs.append(b)
    return bufs


def braid_cards(b, head, path, lod):
    """The braid: two crossed strips along its path with the braid drawn in the atlas (3.4 cm wide, thinner down)."""
    K = (18, 10, 6)[lod]
    Q, L = resample(path, K)
    T = np.gradient(Q, axis=0)
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    side = head.left - T * (T @ head.left)[:, None]
    side /= np.linalg.norm(side, axis=1, keepdims=True)
    outv = np.cross(T, side)
    t = np.linspace(0, 1, K)
    wid = np.interp(t, [0, 0.8, 0.86, 1.0], [0.036, 0.022, 0.016, 0.026])
    for k, (bv, col) in enumerate(((side, 0), (outv, 1))):
        V = np.concatenate([Q - bv * wid[:, None] / 2, Q + bv * wid[:, None] / 2])
        nv = outv if k == 0 else -side
        N = np.concatenate([0.5 * nv + 0.5 * (Q - head.C) / np.linalg.norm(Q - head.C, axis=1, keepdims=True)] * 2)
        UV = np.concatenate([region_uv("trenza", col, np.zeros(K), t), region_uv("trenza", col, np.ones(K), t)])
        COL = np.concatenate([np.stack([np.ones(K), np.full(K, 0.3 + 0.4 * k), 0.4 + 0.6 * t, np.ones(K)], 1)] * 2)
        F = []
        for i in range(K - 1):
            F += [[i, i + 1, K + i + 1], [i, K + i + 1, K + i]]
        b.add(V, N, UV, COL, F, "Pelo")


def beard_piece(head, value, seed):
    """Short cards on the jaw, chin, cheeks and upper lip (figura.beard's zones) over a shell with stubble."""
    import figura
    spec = BEARDS[value]
    fig = head.fig
    fwd, up, left = head.fwd, head.up, head.left
    C = head.C
    m = fig.lm["mouth"]
    d = fig.V - C
    r = np.linalg.norm(d, axis=1)
    u = d / np.maximum(r[:, None], 1e-9)
    y, f, x = u @ up, u @ fwd, u @ left
    dm = fig.V - m
    ly, lf, lx = dm @ up, dm @ fwd, dm @ left
    lip = (np.abs(lx) < 0.026) & (ly > -0.008) & (ly < 0.008) & (lf > -0.02)
    jaw = (y < -0.18) & (f > -0.45) & (r < 0.16) & (ly < 0.02) & (fig.V[:, 2] > m[2] - 0.10)
    upper = (ly > 0.006) & (ly < 0.022) & (np.abs(lx) < 0.03) & (lf > -0.01)
    cheek = (ly < 0.03) & (ly > -0.01) & (np.abs(lx) > 0.035) & (np.abs(lx) < 0.07) & (lf < 0.0) & (f > -0.3)
    inbody = np.zeros(len(fig.V), bool)
    inbody[fig.body_ids] = True
    zone = (jaw | upper | cheek) & ~lip & inbody
    # soft edge: average over the mesh's neighbours
    T = figura.tri_faces(fig.body_faces)
    dens = zone.astype(float)
    for _ in range(4):
        acc = np.zeros(len(fig.V))
        cnt = np.zeros(len(fig.V))
        for k in range(3):
            for j in range(3):
                np.add.at(acc, T[:, k], dens[T[:, j]])
                np.add.at(cnt, T[:, k], 1)
        dens = np.where(cnt > 0, acc / np.maximum(cnt, 1), dens)
    dens[lip] = 0.0
    rng = np.random.default_rng(seed)
    zp = fig.V[zone]
    centres = zp[rng.choice(len(zp), 14)]
    sig = rng.uniform(0.014, 0.026, 14)
    noise = np.zeros(len(fig.V))
    for c, s in zip(centres, sig):
        noise += np.exp(-np.sum((fig.V - c) ** 2, axis=1) / (2 * s * s))
    noise = noise / max(noise[zone].max(), 1e-9)
    below_ear = np.clip(1 - np.abs(ly + 0.03) / 0.05, 0, 1) * np.clip((np.abs(lx) - 0.05) / 0.03, 0, 1)
    shell = spec["shell"]
    if shell == "full":
        # Iria §2.14: not a scouring pad. A ragged edge (a finer noise eats into the soft border), thinner high on
        # the cheeks, and the patches of the coarse noise thicker and thinner.
        fine = np.zeros(len(fig.V))
        for c, s_ in zip(zp[rng.choice(len(zp), 60)], rng.uniform(0.005, 0.011, 60)):
            fine += np.exp(-np.sum((fig.V - c) ** 2, axis=1) / (2 * s_ * s_))
        fine = fine / max(np.percentile(fine[zone], 95), 1e-9)
        edge = np.clip((dens - 0.42 + 0.35 * (np.clip(fine, 0, 1.2) - 0.5)) * 2.6, 0, 1)
        high = np.clip((ly - 0.0) / 0.03, 0, 1) * np.clip((np.abs(lx) - 0.035) / 0.02, 0, 1)
        R = edge * (1.0 - 0.55 * high) * (0.72 + 0.25 * noise)
    elif shell == "patchy":
        R = dens * np.clip((noise - 0.3) * 2.0, 0, 1) * 0.75
    elif shell == "bad_shave":
        R = dens * (0.38 + 0.52 * np.clip(np.maximum(noise - 0.55, below_ear - 0.3) * 3.0, 0, 1))
    else:
        R = dens * (0.22 + 0.33 * noise)
    sel = R > 0.02
    tri = T[sel[T].any(1)]
    ids = np.unique(tri)
    remap = -np.ones(len(fig.V), int)
    remap[ids] = np.arange(len(ids))
    V = fig.V[ids] + fig.N[ids] * 0.0007
    dd = V - C
    az = np.arctan2(dd @ left, dd @ fwd)
    uu = np.clip(0.5 + az / (math.pi * 0.95), 0, 1)
    vv = np.clip(0.5 - ((V - m) @ up) / 0.17, 0, 1)
    # B darkens the root in M_Lethes_Pelo: the stubble of the skin fallbacks is darker than the hair of the head,
    # never lighter (Iria §2.14); the short beard a little darker too
    COL = np.stack([R[ids], rng.uniform(size=len(ids)), np.full(len(ids), 0.05 if spec.get("skin") else 0.3),
                    np.ones(len(ids))], 1)
    shell_b = Buf()
    shell_b.add(V, fig.N[ids], region_uv("sombra", 0, uu, vv), COL, remap[tri], "Pelo")
    roots, normals = (None, None)
    if spec["cards"]:
        weight = (R * (noise + 0.3)) if shell == "patchy" else R * rng.uniform(0.6, 1.4, len(R))
        mask = (weight > (0.25 if shell == "patchy" else 0.45))
        roots, normals = figura.sample_surface(fig.V, fig.body_faces, mask, spec["cards"], rng)
    bufs = []
    for lod in LODS:
        b = Buf()
        if roots is not None:
            keep = subset(len(roots), (1.0, 0.3, 0.08)[lod], seed + 5)
            rl = np.random.default_rng(seed + 40 + lod)
            for i in keep:
                p, nrm = roots[i], normals[i]
                g = np.array([0, 0, -1.0])
                tang = g - nrm * (g @ nrm)
                tang = tang / max(np.linalg.norm(tang), 1e-6)
                k = int(np.argmin(np.sum((fig.V - p) ** 2, axis=1)))
                patch = 0.55 + 0.8 * noise[k]
                L = spec["length"] * patch * rl.uniform(0.7, 1.15) * (0.6 if upper[k] else 1.0)
                dirn = 0.6 * tang + 0.4 * nrm + rl.normal(0, 0.2, 3)
                dirn /= np.linalg.norm(dirn)
                pts = np.array([p - nrm * 0.0008, p + dirn * L * 0.5, p + (0.7 * tang + 0.3 * dirn) * L])
                beard_card(b, pts, nrm, spec["width"] * (1.0, 1.5, 2.4)[lod], rl, head,
                           dark=shell == "full")
        b.extend(shell_b if lod == 0 else decimate(shell_b, (1.0, 0.35, 0.15)[lod]))
        bufs.append(b)
    return bufs


def beard_card(b, P, nrm, width, rng, head, dark=False):
    T = np.gradient(P, axis=0)
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    B = np.cross(T, nrm)
    B /= np.maximum(np.linalg.norm(B, axis=1, keepdims=True), 1e-9)
    K = len(P)
    t = np.linspace(0, 1, K)
    half = (width * (1 - 0.5 * t) / 2)[:, None]
    V = np.concatenate([P - B * half, P + B * half])
    N = np.tile(nrm, (2 * K, 1))
    L = float(np.sum(np.linalg.norm(np.diff(P, axis=0), axis=1)))
    col = int(rng.integers(REG["corto"][1]))
    frac = min(1.0, L / REG["corto"][2])
    vimg = (1 - frac) + frac * t
    UV = np.concatenate([region_uv("corto", col, np.zeros(K), vimg), region_uv("corto", col, np.ones(K), vimg)])
    g = rng.uniform()
    rt = (0.2 + 0.5 * t) if dark else t        # darker from root to tip: a beard darker than a scouring pad
    COL = np.concatenate([np.stack([np.ones(K), np.full(K, g), rt, np.ones(K)], 1)] * 2)
    F = []
    for i in range(K - 1):
        F += [[i, i + 1, K + i + 1], [i, K + i + 1, K + i]]
    b.add(V, N, UV, COL, F, "Pelo")


BAND_SKIN = 0.004          # the band over bare skin (the forehead): 4 mm off it
BAND_HAIR = 0.0015         # over the hair: 1.5 mm off the 80th percentile of the hair at that angle and height


def band_ring(head, K, hairV):
    """The band's line, fitted to one hairstyle (each hairstyle with a band has its own, pelo_poner.pieces_for):
    across the top of the forehead and lower at the back, at each angle on whichever is further out, the skin or the
    hair."""
    C = head.C
    fx, lx = head.fwd[:2] / np.linalg.norm(head.fwd[:2]), head.left[:2] / np.linalg.norm(head.left[:2])
    ts = np.linspace(0, 2 * math.pi, 64, endpoint=False)
    zs = C[2] + 0.02 + 0.02 * np.cos(ts)

    def radius(P, pct, off):
        d = P[:, :2] - C[:2]
        rh = np.linalg.norm(d, axis=1)
        az = np.arctan2(d @ lx, d @ fx)
        out = np.full(len(ts), np.nan)
        for k, (t, z) in enumerate(zip(ts, zs)):
            near = (np.abs(np.angle(np.exp(1j * (az - t)))) < 0.2) & (np.abs(P[:, 2] - z) < 0.01)
            if near.sum() >= 3:
                out[k] = np.percentile(rh[near], pct) + off
        return out
    skin = radius(head.hv, 100, BAND_SKIN)
    hair = radius(hairV, 80, BAND_HAIR)
    r = np.fmax(skin, hair)
    good = ~np.isnan(r)
    r = np.interp(ts, ts[good], r[good], period=2 * math.pi)
    for _ in range(3):                                   # smooth round the ring
        r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4
    tk = np.linspace(0, 2 * math.pi, K, endpoint=False)
    rk = np.interp(tk, ts, r, period=2 * math.pi)
    zk = C[2] + 0.02 + 0.02 * np.cos(tk)
    xy = C[:2] + rk[:, None] * (np.cos(tk)[:, None] * fx + np.sin(tk)[:, None] * lx)
    return np.column_stack([xy, zk])


def loft_box(b, Q, closed, wid, thick, head, up_hint=None):
    K = len(Q)
    T = (np.roll(Q, -1, 0) - np.roll(Q, 1, 0)) if closed else np.gradient(Q, axis=0)
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    nrad = Q - head.C
    nrad -= T * np.sum(nrad * T, axis=1, keepdims=True)
    nrad /= np.linalg.norm(nrad, axis=1, keepdims=True)
    bw = np.cross(T, nrad)
    corners = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    wid = np.broadcast_to(np.asarray(wid, float), (K,))[:, None]
    thick = np.broadcast_to(np.asarray(thick, float), (K,))[:, None]
    V, N = [], []
    for sx, sy in corners:
        V.append(Q + bw * (sx * wid / 2) + nrad * (sy * thick / 2))
        N.append(bw * sx * 0.5 + nrad * sy)
    V = np.concatenate(V)
    N = np.concatenate(N)
    N /= np.linalg.norm(N, axis=1, keepdims=True)
    F = []
    segs = K if closed else K - 1
    for c in range(4):
        c2 = (c + 1) % 4
        for i in range(segs):
            j = (i + 1) % K
            a, bb, cc, d = c * K + i, c * K + j, c2 * K + j, c2 * K + i
            F += [[a, bb, cc], [a, cc, d]]
    n = len(V)
    b.add(V, N, np.zeros((n, 2)), np.ones((n, 4)), F, "Lana")


def band_piece(head, hairV):
    bufs = []
    for lod in LODS:
        b = Buf()
        K = (64, 32, 16)[lod]
        ring = band_ring(head, K, hairV)
        loft_box(b, ring, True, 0.013, 0.0025, head)
        back = ring[K // 2]
        out = (back - head.C) / np.linalg.norm(back - head.C)
        knot = back + out * 0.005
        # the knot: a small lumpy box
        kr = np.array([0.011, 0.008, 0.009])
        ax = (head.left, head.up, -head.fwd)
        n_ = (10, 8, 6)[lod]
        sph = []
        for i in range(n_ // 2 + 1):
            th = math.pi * i / (n_ // 2)
            for j in range(n_):
                ph = 2 * math.pi * j / n_
                e = np.array([math.sin(th) * math.cos(ph), math.cos(th), math.sin(th) * math.sin(ph)])
                sph.append(knot + sum(ax[k] * e[k] * kr[k] for k in range(3)))
        sph = np.array(sph)
        F = []
        rows = n_ // 2 + 1
        for i in range(rows - 1):
            for j in range(n_):
                a, bb = i * n_ + j, i * n_ + (j + 1) % n_
                c, d = (i + 1) * n_ + (j + 1) % n_, (i + 1) * n_ + j
                F += [[a, bb, c], [a, c, d]]
        Nk = (sph - knot) / np.maximum(np.linalg.norm(sph - knot, axis=1, keepdims=True), 1e-9)
        b.add(sph, Nk, np.zeros((len(sph), 2)), np.ones((len(sph), 4)), F, "Lana")
        # The two ends (Iria §2.14): hanging only 5-10 cm, narrower than the band, a woven strip with some
        # thickness (not a flat ribbon), a little twisted; one ends in a small knot, the other frays into threads.
        rk = np.random.default_rng(31 + lod)
        for s, L, end in ((-1, 0.065, "nudo"), (1, 0.09, "hilos")):
            kpts = (7, 5, 3)[lod]
            t = np.linspace(0, 1, kpts)
            tail = np.array([knot + head.left * s * (0.005 + 0.007 * x + 0.003 * math.sin(3 * x))
                             - head.up * (L * x) - head.fwd * (0.010 * x + 0.004 * x * x) for x in t])
            loft_box(b, tail, False, 0.0075 * (1 - 0.25 * t), 0.0032 * (1 - 0.15 * t), head)
            tip, d = tail[-1], tail[-1] - tail[-2]
            d = d / np.linalg.norm(d)
            if end == "nudo":
                kn = []
                n2 = (6, 5, 4)[lod]
                for i in range(n2 // 2 + 1):
                    th = math.pi * i / (n2 // 2)
                    for j in range(n2):
                        ph = 2 * math.pi * j / n2
                        e = np.array([math.sin(th) * math.cos(ph), math.cos(th), math.sin(th) * math.sin(ph)])
                        kn.append(tip + d * 0.002 + head.left * e[0] * 0.0045 + d * e[1] * 0.004
                                  - head.fwd * e[2] * 0.004)
                kn = np.array(kn)
                F = []
                for i in range(n2 // 2):
                    for j in range(n2):
                        a_, bb = i * n2 + j, i * n2 + (j + 1) % n2
                        F += [[a_, bb, (i + 1) * n2 + (j + 1) % n2], [a_, (i + 1) * n2 + (j + 1) % n2, (i + 1) * n2 + j]]
                c0 = kn.mean(0)
                b.add(kn, (kn - c0) / np.maximum(np.linalg.norm(kn - c0, axis=1, keepdims=True), 1e-9),
                      np.zeros((len(kn), 2)), np.ones((len(kn), 4)), F, "Lana")
            elif lod < 2:
                for _k in range(5):
                    spread = head.left * rk.normal(0, 0.35) - head.fwd * rk.normal(0, 0.2)
                    tl = rk.uniform(0.008, 0.018)
                    th_ = np.array([tip + (d + spread * x) * tl * x for x in np.linspace(0, 1, 3)])
                    loft_box(b, th_, False, 0.0011, 0.0011, head)
        bufs.append(b)
    return bufs


# ------------------------------------------------------------------------------------------------ textures
def splat(acc, X, Y, Wt, vals, sig):
    """Add points with a small gaussian footprint into flat buffers (bincount: fast)."""
    H, W = acc[0].shape
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            xi = np.floor(X).astype(int) + dx
            yi = np.floor(Y).astype(int) + dy
            fx = X - (xi + 0.5)
            fy = Y - (yi + 0.5)
            w = Wt * np.exp(-(fx * fx + fy * fy) / (2 * sig * sig))
            ok = (xi >= 0) & (xi < W) & (yi >= 0) & (yi < H)
            idx = yi[ok] * W + xi[ok]
            ww = w[ok]
            acc[0] += np.bincount(idx, ww, H * W).reshape(H, W)
            for k, v in enumerate(vals):
                acc[k + 1] += np.bincount(idx, ww * v[ok], H * W).reshape(H, W)


def strands_tex(W, H, n, rng, clump=0.6, wave=2.0, freq=1.0, curl=0.0, spread=0.22, wrap=False, tipfade=True,
                lmin=0.55):
    """Coverage, grey value and strand number of n strands from the top (root) to the bottom (tip)."""
    acc = [np.zeros((H, W)) for _ in range(3)]
    xc = W / 2
    xs, ys, ws, ls, ids = [], [], [], [], []
    for _s in range(n):
        x0 = rng.normal(xc, W * spread) if not wrap else rng.uniform(0, W)
        lenf = rng.uniform(lmin, 1.0)
        y0 = rng.uniform(-0.08, 0.0) * H if wrap else rng.uniform(0, 0.04) * H
        y = np.arange(y0, H * lenf, 0.6)
        t = np.clip((y - y0) / max(H * lenf - y0, 1), 0, 1)
        ph = rng.uniform(0, 6.3)
        amp = rng.uniform(0.3, 1.0) * wave
        fq = freq * rng.uniform(0.6, 1.4) * 2 * math.pi / H * 6
        x = x0 + (xc - x0) * clump * t ** 1.5 + amp * np.sin(ph + y * fq) + curl * np.sin(ph * 2 + y * fq * 7) * t
        a = rng.uniform(0.55, 0.95) * np.ones_like(y)
        if tipfade:
            a *= np.clip((1 - t) / 0.12, 0, 1) ** 0.7
        lum = rng.uniform(0.35, 1.0) * (0.92 + 0.08 * np.sin(ph + y * 0.01))
        if wrap:
            x = np.mod(x, W)
        xs.append(x)
        ys.append(y)
        ws.append(a)
        ls.append(lum * np.ones_like(y))
        ids.append(np.full_like(y, rng.uniform()))
    splat(acc, np.concatenate(xs), np.concatenate(ys), np.concatenate(ws), [np.concatenate(ls), np.concatenate(ids)],
          0.55)
    return acc


def braid_tex(W, H, rng):
    """A three-strand braid seen from behind: lobes slanting in turn, tied at 86 % and a tuft below."""
    alpha = np.zeros((H, W))
    lum = np.zeros((H, W))
    sid = np.zeros((H, W))
    tie = int(0.86 * H)
    y = 0.0
    k = 0
    while y < tie:
        t = y / H
        wid = np.interp(t, [0, 0.8, 0.86], [0.92, 0.6, 0.44]) * W
        per = wid * 0.78
        side = 1 if k % 2 == 0 else -1
        cx = W / 2 + side * wid * 0.17
        cy = y + per * 0.4
        ang = side * math.radians(42)
        a_, b_ = wid * 0.6, wid * 0.27
        acc = [np.zeros((H, W)) for _ in range(3)]
        xs, ys, ws, ls, ids = [], [], [], [], []
        for _s in range(40):
            o = rng.uniform(-1, 1)
            s = np.linspace(-1, 1, 160)
            px = s * a_
            py = o * b_ * (0.7 + 0.3 * np.sqrt(np.maximum(1 - s * s, 0))) + 0.08 * a_ * s * s \
                + rng.uniform(0.3, 1.2) * np.sin(rng.uniform(0, 6.3) + s * 9.0)
            X = cx + px * math.cos(ang) - py * math.sin(ang)
            Y = cy + px * math.sin(ang) + py * math.cos(ang)
            xs.append(X)
            ys.append(Y)
            ws.append(rng.uniform(0.6, 0.95) * np.ones_like(s))
            ls.append(rng.uniform(0.45, 1.0) * (0.4 + 0.6 * (1 - s * s) ** 0.7))
            ids.append(np.full_like(s, rng.uniform()))
        splat(acc, np.concatenate(xs), np.concatenate(ys), np.concatenate(ws), [np.concatenate(ls), np.concatenate(ids)], 0.6)
        a = 1 - np.exp(-acc[0] * 1.6)
        lm = acc[1] / np.maximum(acc[0], 1e-6)
        idv = acc[2] / np.maximum(acc[0], 1e-6)
        lum = lm * a + lum * (1 - a)
        sid = idv * a + sid * (1 - a)
        alpha = a + alpha * (1 - a)
        y += per * 0.5
        k += 1
    tuft = strands_tex(W, H - tie, 90, rng, clump=-0.5, wave=1.5, spread=0.1, lmin=0.4)
    ta = 1 - np.exp(-tuft[0] * 1.4)
    alpha[tie:] = np.maximum(alpha[tie:], ta)
    lum[tie:] = np.where(ta > 0, tuft[1] / np.maximum(tuft[0], 1e-6), lum[tie:])
    sid[tie:] = np.where(ta > 0, tuft[2] / np.maximum(tuft[0], 1e-6), sid[tie:])
    return alpha, lum, sid


def fill_holes(img, alpha):
    """Spread colour into the transparent pixels (so mipmaps do not bleed dark edges)."""
    have = (alpha > 0.05).astype(float)
    res = img.copy()
    filled = have > 0
    for r in (2, 6, 16, 40):
        den = blur(have, r)
        est = blur(img * have, r) / np.maximum(den, 1e-6)
        mask = (~filled) & (den > 1e-4)
        res[mask] = est[mask]
        filled |= mask
    res[~filled] = img[have > 0].mean() if have.any() else 0.5
    return res


def blur(a, r):
    k = 2 * r + 1
    p = np.pad(a, ((r, r), (r, r)), mode="edge")
    c = np.cumsum(np.cumsum(p, 0), 1)
    c = np.pad(c, ((1, 0), (1, 0)))
    return (c[k:, k:] - c[:-k, k:] - c[k:, :-k] + c[:-k, :-k]) / (k * k)


def make_textures(out_dir):
    from PIL import Image
    S = ATLAS
    A = np.zeros((S, S))
    L = np.zeros((S, S))
    G = np.zeros((S, S))
    Rr = np.zeros((S, S))
    rng = np.random.default_rng(2027)

    def put(name, col, a, lum, sid, rootfrac=True):
        (u0, v0, u1, v1), ncols, _len = REG[name]
        x0 = int(round(u0 * S)) + col * int(round((u1 - u0) * S / ncols))
        y0 = int(round(v0 * S))
        h, w = a.shape
        A[y0:y0 + h, x0:x0 + w] = a
        L[y0:y0 + h, x0:x0 + w] = lum
        G[y0:y0 + h, x0:x0 + w] = sid
        if rootfrac:
            Rr[y0:y0 + h, x0:x0 + w] = np.linspace(0, 1, h)[:, None]

    def from_acc(acc, gain=1.3, edges=True):
        a = 1 - np.exp(-acc[0] * gain)
        if edges:      # no strand reaches the side of a card: its straight edge must never show
            x = np.linspace(0, 1, a.shape[1])
            a = a * np.clip(np.minimum(x, 1 - x) / 0.16, 0, 1)[None, :] ** 1.5
        return a, acc[1] / np.maximum(acc[0], 1e-6), acc[2] / np.maximum(acc[0], 1e-6)
    cw = S // 16
    for c in range(8):
        put("largo", c, *from_acc(strands_tex(cw, S, 150 if c % 2 == 0 else 110, rng, clump=0.55 if c < 4 else 0.25,
                                              wave=1.6 + c * 0.3, spread=0.2 if c < 6 else 0.26)))
    for c in range(2):
        put("fino", c, *from_acc(strands_tex(cw, S, 26, rng, clump=0.1, wave=6.0, freq=0.7, spread=0.3), 1.1))
    for c in range(2):
        put("trenza", c, *braid_tex(cw, S, rng))
    for c in range(4):
        put("corto", c, *from_acc(strands_tex(S // 16, S // 2, 120, rng, clump=0.4, wave=3.0, freq=1.5, curl=2.5,
                                              spread=0.22, lmin=0.45)))
    q = S // 4
    acc = strands_tex(q, q, 900, rng, clump=0.0, wave=1.2, spread=0.0, wrap=True, tipfade=False, lmin=0.82)
    a, lum, sid = from_acc(acc, 2.2, edges=False)
    v = np.linspace(0, 1, q)[:, None]
    a = a * np.clip((1 - v) / 0.18, 0, 1) ** 0.8
    put("casquete", 0, a, lum, sid)
    # stubble: short dark dashes, each with its number (the material shows those below the vertex density)
    acc = [np.zeros((q, q)) for _ in range(3)]
    n = 40000
    X = rng.uniform(0, q, n)
    Y = rng.uniform(0, q, n)
    xs, ys, ws, ls, ids = [], [], [], [], []
    for k in range(4):
        xs.append(X + rng.normal(0, 0.25, n) + k * 0.3)
        ys.append(Y + k * 0.6)
        ws.append(np.full(n, 0.9))
        ls.append(rng.uniform(0.2, 0.7, n))
        ids.append(np.linspace(0, 1, n)[rng.permutation(n)])
    splat(acc, np.concatenate(xs), np.concatenate(ys), np.concatenate(ws), [np.concatenate(ls), np.concatenate(ids)], 0.5)
    a, lum, sid = from_acc(acc, 1.8, edges=False)
    put("sombra", 0, a, lum, sid, rootfrac=False)
    Rr[int(0.75 * S):, int(0.75 * S):] = 0.5
    occl = 1 - 0.55 * blur(A, 3)
    Lf = fill_holes(L, A)
    Gf = fill_holes(G, A)
    os.makedirs(out_dir, exist_ok=True)
    grey = np.clip(Lf * 0.8 + 0.1, 0, 1)
    Image.fromarray((grey * 255).astype(np.uint8)).save(os.path.join(out_dir, "T_Pelo_Color.png"))   # one grey channel
    Image.fromarray((np.clip(A, 0, 1) * 255).astype(np.uint8)).save(os.path.join(out_dir, "T_Pelo_Alfa.png"))
    rp = np.stack([Rr, Gf, occl], -1)
    Image.fromarray((np.clip(rp, 0, 1) * 255).astype(np.uint8)).save(os.path.join(out_dir, "T_Pelo_RaizPunta.png"))


# ------------------------------------------------------------------------------------------------ Blender
def to_object(name, b, mats, normals=True):
    import bpy
    V, N, UV, COL, F, slots = b.arrays()
    me = bpy.data.meshes.new(name)
    me.from_pydata(V.tolist(), [], F.tolist())
    used = [s for s in ("Pelo", "Lana") if s in set(slots)]
    for s in used:
        me.materials.append(mats.get(s) or bpy.data.materials.get(s) or bpy.data.materials.new(s))
    if len(F):
        me.polygons.foreach_set("material_index", [used.index(s) for s in slots])
    uvs = UV            # Blender's convention already (region_uv flips v; decimated UVs come back from Blender)
    uvl = me.uv_layers.new(name="UV_Pelo")
    loops = np.zeros(len(me.loops), int)
    me.loops.foreach_get("vertex_index", loops)
    uvl.data.foreach_set("uv", uvs[loops].astype(np.float32).ravel())
    col = me.color_attributes.new("Pelo", "FLOAT_COLOR", "POINT")
    col.data.foreach_set("color", COL.astype(np.float32).ravel())
    me.validate(clean_customdata=False)
    me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
    if normals and len(V):
        try:
            me.normals_split_custom_set_from_vertices(N.tolist())
        except Exception:  # noqa: BLE001 - keep the computed normals
            pass
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def shift(b, pivot, k=1.0):
    for c in b.chunks:
        c[0] = (c[0] - pivot) * k
    return b


def build_all(head, only=None):
    """{piece name: dict(kind, value, entradas, ids, bufs=[LOD0..2])} for every piece the cast needs (with --solo,
    those and the hairstyles their bands sit on). Hairstyles first: each band is fitted to its hairstyle."""
    reparto = pelo_poner.load(pelo_poner.REPARTO)
    need = pelo_poner.needed(reparto["personas"])
    want = set(only or need)
    want |= {need[n][1] for n in list(want) if n in need and need[n][0] == "cinta"}
    out = {}
    rank = {"peinado": 0, "barba": 1, "cinta": 2}
    for name, (kind, value, entradas, ids) in sorted(need.items(), key=lambda kv: (rank[kv[1][0]], kv[0])):
        if name not in want:
            continue
        seed = 1000 + 97 * sum(ord(c) for c in name)
        t0 = time.time()
        if kind == "peinado":
            bufs = hair_piece(head, name, value, entradas, seed)
        elif kind == "barba":
            bufs = beard_piece(head, value, seed)
        else:
            bufs = band_piece(head, out[value]["bufs"][0].arrays()[0])
        out[name] = dict(kind=kind, value=value, entradas=entradas, ids=ids, bufs=bufs)
        print("  %-30s %s triángulos (%.0f s)" % (name, [b.tris() for b in bufs], time.time() - t0))
    return out


def write_all(head, built, only=None):
    import bpy
    import cabanas_juego as cj
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = {s: bpy.data.materials.new(s) for s in ("Pelo", "Lana")}
    old = {}
    path = os.path.join(OUT_DIR, "manifiesto.json")
    if only and os.path.isfile(path):
        old = {p["nombre"]: p for p in pelo_poner.load(path)["piezas"]}
    pieces = dict(old)
    for name, v in sorted(built.items()):
        lods = []
        for lod, b in enumerate(v["bufs"]):
            bb = Buf()
            bb.extend(b)
            shift(bb, head.pivot, head.k)
            ob = to_object("%s_LOD%d" % (name, lod), bb, mats)
            fbx = "%s_LOD%d.fbx" % (name, lod)
            tris = len(ob.data.polygons)
            V = np.array([tuple(v.co) for v in ob.data.vertices]) * 100.0
            cj.export_fbx(ob, os.path.join(OUT_DIR, fbx))
            lods.append({"archivo": fbx, "triangulos": tris, "slots": sorted(set(bb.arrays()[5])),
                         "caja_cm": [np.round(V.min(0), 2).tolist(), np.round(V.max(0), 2).tolist()]})
            bpy.data.objects.remove(ob, do_unlink=True)
        ficha = {"peinado": STYLES.get(v["value"], {}).get("ficha", ""), "barba": BEARDS.get(v["value"], {}).get("ficha", ""),
                 "cinta": BAND_FICHA + " Ajustada sobre %s." % v["value"]}[v["kind"]]
        if v.get("entradas"):
            ficha += " Con entradas: la frente y sus esquinas despejadas (hombres mayores, §2.4)."
        entry = {"nombre": name, "tipo": v["kind"], "dato": v["value"], "entradas": v["entradas"], "quien": v["ids"],
                 "ficha": ficha, "certeza": "reconstruccion", "colision": False, "lods": lods}
        if v["kind"] == "cinta":
            entry["sobre"] = v["value"]
        pieces[name] = entry
    s = head.size
    manifest = {
        "que": "Peinados, barbas y cinta propios del reparto de las 36 personas, en tarjetas de pelo (demo-arte §2.4 y §2.6). "
               "Generado por tools/render/pelo_juego.py; los pone tools/unreal/pelo_poner.py tras quitar el pelo de serie "
               "(metahuman_gente.py, veto de Iria §2.11, 7 y §2.13, 5).",
        "certeza": "reconstruccion",
        "fuentes": "Estrabón III 3, 7 (pelo largo; atado a la frente para combatir); docs/historia/04-hierro-castreno/"
                   "indumentaria-y-aspecto.md §2.7 y §2.12; Iria en demo-arte §2.11 (4 y 5), §2.13 (6) y §3.1",
        "unidades": "1 unidad = 1 cm; Z arriba; la cara mira a -Y de Blender = +Y de Unreal (como un MetaHuman); pivote "
                    "entre las orejas (tragion, aproximado), 4 cm bajo el centro del cráneo",
        "cabeza_referencia": {
            "malla": "hm08 de MakeHuman (CC0), hombre adulto, escalada a %.1f cm de coronilla a mentón" % (HEAD_H * 100),
            "medidas_cm": {"coronilla_menton": round(s["alto"] * 100, 1), "ancho_cejas": round(s["ancho"] * 100, 1),
                           "largo_cejas": round(s["largo"] * 100, 1), "perimetro_cejas": round(s["perimetro"] * 100, 1)},
            "talla_metahuman": "[SIN VERIFICAR] Epic no publica la talla de sus cabezas; en el PC se mide la de Jorge y "
                               "Jelena y, si no casa, se corrige «enganche.desplazamiento_cm» (y la escala) sin rehacer "
                               "las mallas (tareas-pc §10.6)"},
        "enganche": {
            "hueso": "head", "desplazamiento_cm": list(HOOK_CM),
            "como": "StaticMeshActor movible en el hueso head + el desplazamiento (en el espacio de la malla esquelética), "
                    "con el giro del componente y pegado conservando su transformación (KEEP_WORLD): no depende de los "
                    "ejes del hueso; hay que pegarlo con la persona en reposo (pelo_poner.put_on). [SIN VERIFICAR] hasta el PC",
            "escala_cabeza": "pelo_poner.head_scale: la cabeza de los niños y de las mujeres, en fracción de la del hombre "
                             "adulto (perímetros de la OMS de memoria, [SIN VERIFICAR])"},
        "texturas": {
            "T_Pelo_Color": {"archivo": "T_Pelo_Color.png", "tipo": "color",
                             "que": "valor de gris de cada mechón (un canal, sRGB); el material lo tiñe con el color de la persona"},
            "T_Pelo_Alfa": {"archivo": "T_Pelo_Alfa.png", "tipo": "alfa", "que": "cobertura (lineal); recorte a 0,33"},
            "T_Pelo_RaizPunta": {"archivo": "T_Pelo_RaizPunta.png", "tipo": "datos",
                                 "que": "lineal: R raíz (0) a punta (1), G un número por mechón (canas y densidad de la "
                                        "sombra de barba), B oclusión del mechón"}},
        "atlas": {k: {"caja": list(r[0]), "columnas": r[1], "metros_por_columna": r[2]} for k, r in REG.items()},
        "color_vertice": "«Pelo»: R densidad (1 en las tarjetas; la de la sombra de barba en su capa), G un número por "
                         "tarjeta, B raíz a punta a lo largo de la tarjeta",
        "slots": {"Pelo": "pelo, barba y capas (M_Lethes_Pelo)", "Lana": "atadura y cinta (M_Lethes_PeloLana)"},
        "lod_pantalla": list(LOD_SCREEN),
        "nanite": False,
        "presupuesto_triangulos": {k: list(v) for k, v in BUDGET.items()},
        "presupuesto_por_que": "Portátil y plano A: todo en tarjetas, sin hebras ni física (§2.6). LOD0 de un peinado "
                               "largo hasta 15 000 triángulos; con barba y cinta, una persona de cerca queda por debajo de "
                               "unos 22 000 en el pelo. Antía fija el tope por escena.",
        "piezas": [pieces[k] for k in sorted(pieces)],
    }
    with open(path, "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return manifest


def comprobar():
    import cabanas_juego as cj
    man = pelo_poner.load(os.path.join(OUT_DIR, "manifiesto.json"))
    bad = 0
    total = 0
    for p in man["piezas"]:
        tri = []
        for lod in p["lods"]:
            path = os.path.join(OUT_DIR, lod["archivo"])
            total += os.path.getsize(path)
            unit, lo, hi, tris = cj.check_fbx(path)
            ok = abs(unit - 1.0) < 1e-4 and np.allclose(lo, lod["caja_cm"][0], atol=0.5) \
                and np.allclose(hi, lod["caja_cm"][1], atol=0.5) and tris == lod["triangulos"]
            bad += not ok
            tri.append(tris)
            if not ok:
                print("MAL", lod["archivo"], unit, lo.round(1), hi.round(1), lod["caja_cm"], tris, lod["triangulos"])
        print("%-30s LOD0-2 %6d %6d %5d triángulos" % (p["nombre"], *tri))
    problems = pelo_poner.check(pelo_poner.load(pelo_poner.REPARTO), man)
    for text in problems:
        print("MAL", text)
    bad += len(problems)
    print("FBX: %d archivos, %.2f MB" % (sum(len(p["lods"]) for p in man["piezas"]), total / 1e6))
    print("COMPROBAR:", "OK" if not bad else "%d problemas" % bad)
    return bad == 0


# ------------------------------------------------------------------------------------------------ the sheet
LIGHTS = (("Sol de mañana", (0.86, 0.88, 0.90)), ("Nublado", (0.74, 0.75, 0.76)), ("Lumbre", (0.13, 0.10, 0.08)))


EDGE_FADE = (0.06, 0.22)     # |true normal . view| below which a hair card fades out (the same in pelo_poner.HAIR_CODE)


def srgb_lin(hexrgb):
    h = hexrgb.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


def mat_cards(name, colour, canas, out_dir):
    """The same sums as M_Lethes_Pelo (pelo_poner.HAIR_CODE), with the masked cut at 0.33."""
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    out = nt.nodes["Material Output"]

    def img(fn, colour_space):
        n = nt.nodes.new("ShaderNodeTexImage")
        key = os.path.join(out_dir, fn)
        im = bpy.data.images.get(fn) or bpy.data.images.load(key)
        im.colorspace_settings.name = colour_space
        n.image = im
        uvn = nt.nodes.new("ShaderNodeUVMap")
        uvn.uv_map = "UV_Pelo"
        nt.links.new(uvn.outputs[0], n.inputs[0])
        return n

    def math_(op, a, b=None, c=None):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        for k, v in enumerate((a, b, c)):
            if v is None:
                continue
            if isinstance(v, (int, float)):
                n.inputs[k].default_value = v
            else:
                nt.links.new(v, n.inputs[k])
        return n.outputs[0]

    def mixc(fac, a, b, blend="MIX"):
        n = nt.nodes.new("ShaderNodeMix")
        n.data_type = "RGBA"
        n.blend_type = blend
        if isinstance(fac, (int, float)):
            n.inputs["Factor"].default_value = fac
        else:
            nt.links.new(fac, n.inputs["Factor"])
        for slot, v in ((6, a), (7, b)):
            if isinstance(v, tuple):
                n.inputs[slot].default_value = (*v, 1.0)
            else:
                nt.links.new(v, n.inputs[slot])
        return n.outputs[2]
    col = img("T_Pelo_Color.png", "sRGB")
    alf = img("T_Pelo_Alfa.png", "Non-Color")
    rp = img("T_Pelo_RaizPunta.png", "Non-Color")
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(rp.outputs["Color"], sep.inputs[0])
    vc = nt.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "Pelo"
    vsep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(vc.outputs["Color"], vsep.inputs[0])
    colr = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(col.outputs["Color"], colr.inputs[0])
    strand = math_("FRACT", math_("MULTIPLY_ADD", vsep.outputs[1], 7.31, sep.outputs[1]))
    grey = math_("LESS_THAN", strand, canas + 1e-4)
    k_base = math_("MULTIPLY_ADD", colr.outputs[0], 1.0, 0.6)
    base = mixc(1.0, srgb_lin(colour), _rgb(nt, k_base), "MULTIPLY")
    k_grey = math_("MULTIPLY_ADD", colr.outputs[0], 0.4, 0.75)
    greyc = mixc(1.0, srgb_lin(pelo_poner.GREY_HAIR), _rgb(nt, k_grey), "MULTIPLY")
    c = mixc(grey, base, greyc)
    root = math_("MULTIPLY_ADD", math_("MINIMUM", math_("MULTIPLY", vsep.outputs[2], 3.0), 1.0), 0.35, 0.65)
    occ = math_("MULTIPLY_ADD", sep.outputs[2], 0.28, 0.72)
    c = mixc(1.0, c, _rgb(nt, math_("MULTIPLY", root, occ)), "MULTIPLY")
    nt.links.new(c, bsdf.inputs["Base Color"])
    vis = math_("LESS_THAN", sep.outputs[1], math_("ADD", vsep.outputs[0], 0.001))
    # a card seen edge-on fades out (demo-arte §2.9: the hard dark lines on the crown's outline): with the true
    # normal of the strip, not its shading normal, which leans towards the head's
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    dot = nt.nodes.new("ShaderNodeVectorMath")
    dot.operation = "DOT_PRODUCT"
    nt.links.new(geo.outputs["True Normal"], dot.inputs[0])
    nt.links.new(geo.outputs["Incoming"], dot.inputs[1])
    face = math_("ABSOLUTE", dot.outputs["Value"])
    fade = nt.nodes.new("ShaderNodeMapRange")
    fade.interpolation_type = "SMOOTHSTEP"
    nt.links.new(face, fade.inputs["Value"])
    fade.inputs["From Min"].default_value = EDGE_FADE[0]
    fade.inputs["From Max"].default_value = EDGE_FADE[1]
    a = math_("GREATER_THAN", math_("MULTIPLY", math_("MULTIPLY", alf.outputs["Color"], vis), fade.outputs["Result"]),
              0.33)
    nt.links.new(a, bsdf.inputs["Alpha"])
    bsdf.inputs["Roughness"].default_value = 0.6
    bsdf.inputs["Specular IOR Level"].default_value = 0.25
    try:
        m.blend_method = "HASHED"
    except Exception:  # noqa: BLE001
        pass
    _ = out
    return m


def _rgb(nt, scalar):
    n = nt.nodes.new("ShaderNodeCombineColor")
    for k in range(3):
        nt.links.new(scalar, n.inputs[k])
    return n.outputs[0]


def mat_wool(name, colour):
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*srgb_lin(colour), 1.0)
    # mate wool (Iria §2.14): no gloss, a little fuzz (a grey sheen at grazing angles), the tone of the cast
    b.inputs["Roughness"].default_value = 1.0
    b.inputs["Specular IOR Level"].default_value = 0.1
    try:
        b.inputs["Sheen Weight"].default_value = 0.5
        b.inputs["Sheen Roughness"].default_value = 0.6
        b.inputs["Sheen Tint"].default_value = (0.55, 0.53, 0.50, 1.0)
    except (KeyError, TypeError):  # older Blender: no sheen
        pass
    return m


def mat_skin_shadow(name, colour, out_dir):
    """The sheet's picture of the stubble IN THE SKIN (Iria §2.14): a soft darkening of the skin from the shell's
    density (vertex R) and the fine stubble of the atlas, never a cut card. In the game it goes into MetaHuman's skin
    (metahuman_gente.skin_beard)."""
    import bpy
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    tex = nt.nodes.new("ShaderNodeTexImage")
    im = bpy.data.images.get("T_Pelo_Alfa.png") or bpy.data.images.load(os.path.join(out_dir, "T_Pelo_Alfa.png"))
    im.colorspace_settings.name = "Non-Color"
    tex.image = im
    uvn = nt.nodes.new("ShaderNodeUVMap")
    uvn.uv_map = "UV_Pelo"
    nt.links.new(uvn.outputs[0], tex.inputs[0])
    vc = nt.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "Pelo"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(vc.outputs["Color"], sep.inputs[0])
    spk = nt.nodes.new("ShaderNodeMath")
    spk.operation = "MULTIPLY_ADD"
    nt.links.new(tex.outputs["Color"], spk.inputs[0])
    spk.inputs[1].default_value = 0.45
    spk.inputs[2].default_value = 0.45
    a = nt.nodes.new("ShaderNodeMath")
    a.operation = "MULTIPLY"
    nt.links.new(spk.outputs[0], a.inputs[0])
    nt.links.new(sep.outputs[0], a.inputs[1])
    a2 = nt.nodes.new("ShaderNodeMath")
    a2.operation = "MULTIPLY"
    nt.links.new(a.outputs[0], a2.inputs[0])
    a2.inputs[1].default_value = 1.0
    nt.links.new(a2.outputs[0], bsdf.inputs["Alpha"])
    c = srgb_lin(colour)
    bsdf.inputs["Base Color"].default_value = (c[0] * 0.35, c[1] * 0.35, c[2] * 0.35, 1.0)
    bsdf.inputs["Roughness"].default_value = 0.7
    bsdf.inputs["Specular IOR Level"].default_value = 0.3
    return m


def nick_objects(head):
    """The small shaving nicks of the bad shave (NICKS): thin dark scabs a few millimetres long, no blood."""
    fig = head.fig
    m = fig.lm["mouth"]
    b = Buf()
    for side, h, x, mm in NICKS:
        c = head.push(m + head.up * h + head.left * side * x + head.fwd * 0.0, 0.0006)
        k = int(np.argmin(np.sum((head.hv - c) ** 2, axis=1)))
        nrm = head.hn[k]
        along = head.left * 0.8 + head.up * 0.6 * side
        along = along - nrm * (along @ nrm)
        along /= np.linalg.norm(along)
        acr = np.cross(nrm, along)
        L, W = mm / 1000.0, 0.0005
        V = np.array([c - along * L / 2 - acr * W, c + along * L / 2 - acr * W, c + along * L / 2 + acr * W,
                      c - along * L / 2 + acr * W])
        b.add(V, np.tile(nrm, (4, 1)), np.zeros((4, 2)), np.ones((4, 4)), [[0, 1, 2], [0, 2, 3]], "Lana")
    return b


def sheet_items(built, reparto):
    """(label, pieces, person) for every tile row of the sheet: each piece on a person of the cast who wears it."""
    by_id = {p["id"]: p for p in reparto["personas"]}
    items = []
    order = sorted(built, key=lambda n: ({"peinado": 0, "barba": 1, "cinta": 2}[built[n]["kind"]], n))
    for name in order:
        v = built[name]
        ids = v["ids"]
        # a wearer with some grey if there is one (the grey strands show), never all white; the band on the first
        grey = ((lambda i: 0.1 < by_id[i]["piel"]["canas"] <= 0.6) if v["kind"] == "peinado"
                else (lambda i: by_id[i]["piel"]["canas"] <= 0.2))
        who = by_id[max(ids, key=lambda i: (grey(i), by_id[i]["edad"]))] if v["kind"] != "cinta" else by_id[ids[0]]
        pieces = [name]
        if v["kind"] != "peinado":
            pieces = [pelo_poner.hair_piece(who)] + pieces
        items.append((name, pieces, who))
    return items


def render_sheet(head, built, prueba, threads, only=None):
    import bpy
    import figura
    from PIL import Image, ImageDraw, ImageFont
    reparto = pelo_poner.load(pelo_poner.REPARTO)
    items = sheet_items(built, reparto)
    if only:
        items = [it for it in items if it[0] in only]
    tw, th = (180, 225) if prueba else (360, 450)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 8 if prueba else 28
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 64
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = tw, th
    sc.render.film_transparent = True
    sc.view_settings.view_transform = "AgX"
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    fig = head.fig
    rng = np.random.default_rng(5)
    figura.body_object(fig, np.array([0.60, 0.43, 0.32]), flush=0.8, sun=0.6, dirt=0.2)
    figura.eyes(fig, fig.lm["eye"] + head.fwd * 1.0)
    figura.lashes(fig, (0.03, 0.022, 0.016))
    try:
        figura.garment(fig, "tunic", np.array(srgb_lin("#756c60")), rng, sleeve=0.4, neck_drop=0.25, skirt=False,
                       thickness=0.003)
    except Exception as error:  # noqa: BLE001 - the sheet is about the hair
        print("  (sin túnica en la lámina: %s)" % error)
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sc.collection.objects.link(sun)
    fire = bpy.data.objects.new("fire", bpy.data.lights.new("fire", "POINT"))
    sc.collection.objects.link(fire)
    fire.data.shadow_soft_size = 0.15
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.lens = 85
    cam.data.sensor_fit = "VERTICAL"
    cam.data.sensor_height = 24
    import mathutils
    tmp = os.path.join(os.environ.get("PELO_TMP", os.environ.get("TMPDIR", "/tmp")), "pelo_lamina")
    os.makedirs(tmp, exist_ok=True)
    tiles = []
    for name, pieces, who in items:
        objs = []
        for pn in [q for q in pieces if q in built]:
            v = built[pn]
            b = v["bufs"][0]
            if v["kind"] == "barba" and BEARDS[v["value"]].get("skin"):      # the skin version, not the cards
                mats = {"Pelo": mat_skin_shadow("piel_" + pn, who["pelo"]["muestra"], OUT_DIR), "Lana": None}
                objs.append(to_object("o_" + pn, b, mats))
                if v["value"] == "rasurado_malo":
                    objs.append(to_object("o_cortes", nick_objects(head), {"Lana": mat_wool("costra", "#5e3426")}))
                continue
            mats = {"Pelo": mat_cards("pelo_" + pn, who["pelo"]["muestra"], float(who["piel"]["canas"]), OUT_DIR),
                    "Lana": mat_wool("lana_" + pn, (who.get("cinta") or {}).get("color", "#5a4030"))}
            objs.append(to_object("o_" + pn, b, mats))
        kind = built[name]["kind"]
        views = (40, 150, -90) if kind != "barba" else (35, 0, -70)
        row = []
        for li, (lname, bgc) in enumerate(LIGHTS):
            yaw = math.radians(views[li])
            dirv = head.fwd * math.cos(yaw) + head.left * math.sin(yaw)
            low = 0.10 if (kind == "peinado" and views[li] in (150, -90) and built[name]["value"] in
                           ("trenza", "coleta", "suelto")) else 0.05
            target = head.C - head.up * low
            dist = 0.46 * 85 / 24
            cam.location = mathutils.Vector(target + dirv * dist + head.up * 0.12)
            d = mathutils.Vector(target) - cam.location
            cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
            sun.hide_render = li != 0
            fire.hide_render = li != 2
            if li == 0:
                sdir = -(head.fwd * 0.7 + head.left * 0.55 + head.up * 0.55)
                sun.rotation_euler = mathutils.Vector(sdir).to_track_quat("-Z", "Y").to_euler()
                sun.data.energy = 4.0
                sun.data.color = (1.0, 0.93, 0.82)
                sun.data.angle = math.radians(2)
                bg.inputs[0].default_value = (0.42, 0.50, 0.62, 1)
                bg.inputs[1].default_value = 0.55
                sc.view_settings.exposure = -0.3
            elif li == 1:
                bg.inputs[0].default_value = (0.80, 0.82, 0.85, 1)
                bg.inputs[1].default_value = 1.0
                sc.view_settings.exposure = -0.1
            else:
                side = math.radians(views[li])
                fdir = head.fwd * math.cos(side) + head.left * math.sin(side)
                fire.location = mathutils.Vector(head.C + fdir * 0.75 - head.up * 0.85)
                fire.data.energy = 140
                fire.data.color = (1.0, 0.55, 0.25)
                bg.inputs[0].default_value = (0.20, 0.22, 0.30, 1)
                bg.inputs[1].default_value = 0.05
                sc.view_settings.exposure = 0.3
            fn = os.path.join(tmp, "%s_%d.png" % (name, li))
            sc.render.filepath = fn
            t0 = time.time()
            bpy.ops.render.render(write_still=True)
            im = Image.open(fn).convert("RGBA")
            back = Image.new("RGBA", im.size, tuple(int(c * 255) for c in bgc) + (255,))
            row.append(Image.alpha_composite(back, im).convert("RGB"))
            print("  %s %s (%.0f s)" % (name, lname, time.time() - t0))
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)
        tiles.append((name, who, row))
    # compose: two pieces per row, each with its three tiles and a caption
    font = ImageFont.truetype(FONT, 22 if not prueba else 12)
    fsmall = ImageFont.truetype(FONT, 17 if not prueba else 10)
    fbold = ImageFont.truetype(FONT_B, 24 if not prueba else 13)
    ftitle = ImageFont.truetype(FONT_B, 34 if not prueba else 18)
    per_row = 2
    gap = 24 if not prueba else 12
    cap_h = 64 if not prueba else 34
    W = per_row * (3 * tw) + (per_row + 1) * gap
    rows = (len(tiles) + per_row - 1) // per_row
    head_h = 150 if not prueba else 80
    foot_h = 120 if not prueba else 60
    H = head_h + rows * (th + cap_h + gap) + foot_h
    sheet = Image.new("RGB", (W, H), (236, 230, 218))
    dr = ImageDraw.Draw(sheet)
    dr.text((gap, 18), "Peinados, barbas y cinta propios de las 36 personas (tarjetas de pelo, LOD0)", font=ftitle,
            fill=(40, 30, 22))
    dr.text((gap, 18 + (48 if not prueba else 26)),
            "Cabeza de referencia: hm08 de MakeHuman (CC0), hombre adulto a %.1f cm de coronilla a mentón; la talla de "
            "MetaHuman está [SIN VERIFICAR] hasta el PC. Cada pieza, sobre una persona que la lleva (su color y sus canas)."
            % (HEAD_H * 100), font=fsmall, fill=(60, 48, 36))
    dr.text((gap, 18 + (78 if not prueba else 42)),
            "Tres luces y tres ángulos: sol de mañana (3/4 de frente), nublado (3/4 de espalda; las barbas, de frente) y "
            "lumbre (perfil). Los peinados de niños, sobre la cabeza adulta: en el juego se escalan.", font=fsmall,
            fill=(60, 48, 36))
    for k, (name, who, row) in enumerate(tiles):
        r, c = divmod(k, per_row)
        x = gap + c * (3 * tw + gap)
        y = head_h + r * (th + cap_h + gap)
        v = built[name]
        tris = [b.tris() for b in v["bufs"]]
        label = "%s" % name.replace("SM_", "")
        dr.text((x, y), label, font=fbold, fill=(40, 30, 22))
        skin = v["kind"] == "barba" and BEARDS[v["value"]].get("skin")
        if skin:
            label += "  (en la piel)"
        what = v["value"] if v["kind"] != "cinta" else "cinta de lana %s" % (who.get("cinta") or {}).get("color", "")
        sub = "%s · %d personas (sobre %s, %d años) · %s" % (
            what, len(v["ids"]), who["id"], who["edad"],
            "sombra en la piel; tarjetas de reserva: " if skin else "LOD0–2: ") + \
            " / ".join("{:,}".format(t).replace(",", " ") for t in tris) + " triángulos"
        dr.text((x, y + (30 if not prueba else 16)), sub, font=fsmall, fill=(70, 56, 42))
        if v["kind"] == "cinta":        # the cast's tone beside the render (Iria §2.14: the render must not saturate)
            sw = 22 if not prueba else 12
            dr.rectangle((x + 3 * tw - sw - 4, y + 2, x + 3 * tw - 4, y + 2 + sw),
                         fill=tuple(int((who.get("cinta") or {}).get("color", "#6b4f37")[i:i + 2], 16) for i in (1, 3, 5)),
                         outline=(40, 30, 22))
        for li, im in enumerate(row):
            sheet.paste(im, (x + li * tw, y + cap_h))
            dr.text((x + li * tw + 8, y + cap_h + th - (26 if not prueba else 14)), LIGHTS[li][0], font=fsmall,
                    fill=(250, 245, 235) if li == 2 else (40, 30, 22))
    dr.text((gap, H - foot_h + 16),
            "Todo es [RECONSTRUCCIÓN]: pelo largo en los dos sexos (Estrabón III 3, 7), trenza, moño bajo, coleta y atado "
            "atrás para trabajar, cinta de lana a la frente (Iria, demo-arte §2.11 y §3.1); el color del pelo, [SIN VERIFICAR].",
            font=fsmall, fill=(60, 48, 36))
    dr.text((gap, H - foot_h + (46 if not prueba else 26)),
            "Material propio (tools/render/pelo_juego.py): mallas y texturas hechas por código; ninguna pieza de MetaHuman "
            "ni de otros juegos. Render de Blender (Cycles) con el recorte de máscara a 0,33, como en Unreal.",
            font=fsmall, fill=(60, 48, 36))
    _ = font
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    dest = SHEET if not prueba else os.path.join(tmp, "peinados_prueba.jpg")
    sheet.save(dest, quality=88)
    print("LÁMINA:", dest, sheet.size)
    return dest


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--prueba", action="store_true")
    ap.add_argument("--solo", default="")
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--sin-fbx", action="store_true", help="solo la lámina, con las texturas que ya hay")
    a = ap.parse_args(argv)
    if a.comprobar:
        return 0 if comprobar() else 1
    only = [s for s in a.solo.split(",") if s] or None
    t0 = time.time()
    if not a.sin_fbx:
        make_textures(OUT_DIR)
        print("texturas (%.0f s)" % (time.time() - t0))
    import cabanas_juego as cj
    cj.reset_scene()
    head = Head()
    print("cabeza de referencia:", {k: round(v * 100, 1) for k, v in head.size.items()}, "cm")
    built = build_all(head, only)
    if not a.sin_fbx:
        man = write_all(head, built, only)
        print("manifiesto: %d piezas" % len(man["piezas"]))
    if a.lamina:
        render_sheet(head, built, a.prueba, a.threads, only)
    print("HECHO (%.0f s)" % (time.time() - t0))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
