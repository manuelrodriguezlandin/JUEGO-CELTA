"""Cutaway of a post-and-daub hut of Castrolandín, year 1 (c. 300 BC), for the layered view of
the menus mock-up v3 (decision 0042 §8, docs/diseno/menus.md §20.4): the same hut and camera in
the three states of the Z key.

  1 entera   as it stands: heather-thatched cone on the wall plate, door, firewood outside;
  2 techo    the roof (thatch, rafters) removed: wall at full height with its wall plate;
  3 paredes  the wall cut at knee height, its section showing posts and wattle stakes in the daub.

Inside, only what the bible gives for a house of the 300 BC (indumentaria-y-aspecto.md §5.2-5.3,
arquitectura-y-yacimientos.md §3.2, decoracion-y-objetos-personales.md §2.5): a hearth on the
floor (clay plate ringed with stones, no chimney), an earth bench along the wall (Strabo III 3, 7)
to sit and eat on, beds of litter and sheepskins on the floor beside it (Strabo:
on the ground), a saddle quern near the door, a warp-weighted loom against
the wall by the light of the door, dark handmade pots for the grain on the floor by the wall, a
lidded basket, a wooden spade, a goatskin bag and a leather satchel. No central post (it is only
in a popular source for Castrolandín, [SIN VERIFICAR]), no iron in sight, no stone carving.
Flat ground: this is a diagram of one hut, not the relief (the caption says so).

  /tmp/blendenv/bin/python tools/render/cabana_corte.py --res 800x450 --samples 12 --threads 2 --out /tmp/corte
  /tmp/blendenv/bin/python tools/render/cabana_corte.py --res 1600x900 --samples 40 --threads 2 --out /tmp/corte
  -> /tmp/corte-1-entera.png, /tmp/corte-2-techo.png, /tmp/corte-3-paredes.png (one scene, three renders)
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

RNG = np.random.default_rng(4201)

R = 2.3          # outer radius of the wall (interior diameter ~4.3 m: bible, "unos 4 m")
T = 0.16         # wall thickness (daub over wattle)
H = 1.75         # eave height
KNEE = 0.45      # cut height of state 3 (menus.md §20.4: "a la altura de la rodilla")
DOOR = -78.0     # door bearing in degrees (faces the camera side)
PEAK = 3.2       # roof height above the eave
HEARTH = (0.12, 0.18)


def P(r, deg, z=0.0):
    a = math.radians(deg)
    return np.array([r * math.cos(a), r * math.sin(a), z])


class Group:
    """Meshes per material for one visibility group; build() returns the objects made."""

    def __init__(self, name):
        self.name, self.v, self.f, self.c, self.n = name, {}, {}, {}, {}

    def add(self, key, v, f, colours=None):
        v = np.asarray(v, float)
        self.v.setdefault(key, []).append(v)
        self.c.setdefault(key, []).append(colours if colours is not None else np.full((len(v), 3), 0.5))
        base = self.n.get(key, 0)
        self.f.setdefault(key, []).extend([[base + i for i in face] for face in f])
        self.n[key] = base + len(v)

    def build(self, mats):
        import build
        obs = []
        for key in self.v:
            obs.append(build.new_mesh_object(f"{self.name}_{key}", np.concatenate(self.v[key]), self.f[key],
                                             mats=[mats[key]], colors=np.concatenate(self.c[key])))
        return obs


def pole(g, key, p0, p1, r, sides=8):
    from ano1 import cylinder
    v, f = cylinder(np.asarray(p0, float), np.asarray(p1, float), r, r * 0.9, sides)
    g.add(key, v, f)


def wall(g, sect, top, seg=72):
    """Daub wall from the ground to `top`, door gap at DOOR. The top face goes to `sect` when the
    wall is cut (state 3), so the section reads as a cut and not as the top of a low wall."""
    door = math.radians(DOOR)
    half_gap = 0.48 / R
    cut = top < H - 0.01
    if cut:
        prof = [(R, -0.1), (R, top * 0.5), (R, top), (R - T, top), (R - T, -0.1)]
    else:
        prof = [(R, -0.1), (R, H * 0.2), (R * 1.004, H * 0.6), (R * 0.995, H), (R - T, H), (R - T, -0.1)]
    cap_k = 2 if cut else -1   # profile edge index of the top face
    v, f, cols, rings = [], [], [], []
    for j in range(seg + 1):
        a = door + half_gap + (2 * math.pi - 2 * half_gap) * j / seg
        wob = 1 + 0.012 * math.sin(a * 7) + 0.008 * math.sin(a * 13 + 1)
        ring = []
        for rr, zz in prof:
            ring.append(len(v))
            v.append([rr * wob * math.cos(a), rr * wob * math.sin(a), zz])
            splash = np.clip((0.4 - zz) / 0.45, 0, 1)
            base = np.array([0.25, 0.20, 0.145]) * (1 + 0.06 * math.sin(a * 5 + zz * 3))
            if rr < R - 0.01:  # inside face: smoke-darkened upwards (new hut: only a little)
                base = base * (1 - 0.18 * np.clip(zz / H, 0, 1))
            cols.append(base * (1 - 0.45 * splash))
        rings.append(ring)
    sv, sf = [], []
    for j in range(seg):
        a, b = rings[j], rings[j + 1]
        for k in range(len(a) - 1):
            if k == cap_k:
                n0 = len(sv)
                sv += [v[a[k]], v[b[k]], v[b[k + 1]], v[a[k + 1]]]
                sf.append([n0, n0 + 1, n0 + 2, n0 + 3])
                continue
            f.append([a[k], b[k], b[k + 1], a[k + 1]])
    for ring in (rings[0], rings[-1]):  # door jambs
        f.append(ring[::-1])
    g.add("daub", v, f, np.array(cols))
    if sv:
        sect.add("section", sv, sf)
    # Door posts (cut with the wall).
    for s in (-1, 1):
        a = door + s * half_gap
        p = np.array([(R - 0.08) * math.cos(a), (R - 0.08) * math.sin(a)])
        pole(g, "wood", (*p, -0.1), (*p, top + (0.05 if not cut else 0.012)), 0.07)
    if not cut:
        # Lintel over the door.
        a0, a1 = door - half_gap - 0.05, door + half_gap + 0.05
        pole(g, "wood", P(R - 0.08, math.degrees(a0), H - 0.05), P(R - 0.08, math.degrees(a1), H - 0.05), 0.06)
    else:
        # Section: the posts of the frame (every ~0.9 m) and the wattle stakes between them show
        # as rounds of wood in the clay (menus.md §20.4: the cut tells how the wall is made).
        n_posts = 16
        for k in range(n_posts):
            a = door + half_gap + 0.12 + (2 * math.pi - 2 * half_gap - 0.24) * k / (n_posts - 1)
            p = (R - T / 2) * np.array([math.cos(a), math.sin(a)])
            pole(sect, "wood_end", (*p, top - 0.05), (*p, top + 0.012), 0.062, 10)
            for s in (0.33, 0.66):
                if k == n_posts - 1:
                    break
                b = a + (2 * math.pi - 2 * half_gap - 0.24) / (n_posts - 1) * s
                q = (R - T / 2) * np.array([math.cos(b), math.sin(b)])
                pole(sect, "wood_end", (*q, top - 0.05), (*q, top + 0.010), 0.022, 6)
        # The rod cut lengthwise at this height, weaving in front of one stake and behind the next
        # (only every other stake shows the rod in front: the clay hides the rest of it).
        n_st = (n_posts - 1) * 3
        span = 2 * math.pi - 2 * half_gap - 0.24
        pts = []
        for k in range(n_st + 1):
            a = door + half_gap + 0.12 + span * k / n_st
            rr = R - T / 2 + (0.035 if k % 2 else -0.035)
            pts.append(np.array([rr * math.cos(a), rr * math.sin(a), top + 0.004]))
        for p0, p1 in zip(pts[:-1], pts[1:]):
            pole(sect, "rods", p0, p1, 0.011, 6)


def bowl(g, key, centre, r, h, seed):
    from ano1 import lathe
    v, f = lathe([(0.0, 0.0), (r * 0.55, 0.0), (r * 0.95, h * 0.6), (r, h), (r * 0.9, h), (r * 0.5, h * 0.25),
                  (0.0, h * 0.2)], seg=16, jitter=0.01, seed=seed)
    g.add(key, v + centre, f)


def pot(g, key, centre, r, seed, lid=False):
    from ano1 import lathe
    prof = [(0.0, 0.0), (r * 0.55, 0.0), (r, r * 1.0), (r * 0.95, r * 1.8), (r * 0.68, r * 2.25), (r * 0.74, r * 2.4)]
    if lid:
        prof += [(r * 0.45, r * 2.42), (0.0, r * 2.45)]
    v, f = lathe(prof, seg=20, jitter=0.012, seed=seed)
    g.add(key, v + centre, f)


def ellipsoid(g, key, centre, radii, yaw=0.0, seg=14, rings=8, cols=None, squash_top=None):
    v, f = [], []
    for i in range(rings + 1):
        th = math.pi * i / rings
        for j in range(seg):
            ph = 2 * math.pi * j / seg
            x, y, z = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            if squash_top is not None and z > 0:
                z *= squash_top
            v.append([x * radii[0], y * radii[1], z * radii[2]])
    for i in range(rings):
        for j in range(seg):
            j1 = (j + 1) % seg
            f.append([i * seg + j, (i + 1) * seg + j, (i + 1) * seg + j1, i * seg + j1])
    v = np.array(v)
    c, s = math.cos(yaw), math.sin(yaw)
    v = v @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]) + centre
    g.add(key, v, f, cols)


def quern(g, centre, yaw):
    """Saddle quern: an elongated granite slab with a hollowed top, and its rubbing stone."""
    nx, ny = 14, 8
    L, W = 0.30, 0.17
    v, f = [], []
    for i in range(nx + 1):
        for j in range(ny + 1):
            x, y = -L + 2 * L * i / nx, -W + 2 * W * j / ny
            e = (x / L) ** 2 + (y / W) ** 2
            top = 0.13 + 0.035 * (x / L) ** 2 - 0.03 * max(0.0, 1 - (y / W) ** 2) * (1 - 0.6 * (x / L) ** 2)
            v.append([x * (1 - 0.15 * e), y * (1 - 0.1 * e), top * (1 - 0.5 * max(0.0, e - 0.6))])
    for i in range(nx):
        for j in range(ny):
            a = i * (ny + 1) + j
            f.append([a, a + ny + 1, a + ny + 2, a + 1])
    v = np.array(v)
    # Skirt down to the floor.
    n0 = len(v)
    edge = [i * (ny + 1) for i in range(nx + 1)] + [nx * (ny + 1) + j for j in range(1, ny + 1)] + \
           [i * (ny + 1) + ny for i in range(nx - 1, -1, -1)] + [j for j in range(ny - 1, 0, -1)]
    low = v[edge] * [1.02, 1.02, 0] + [0, 0, -0.02]
    v = np.concatenate([v, low])
    for k in range(len(edge)):
        k1 = (k + 1) % len(edge)
        f.append([edge[k], edge[k1], n0 + k1, n0 + k])
    c, s = math.cos(yaw), math.sin(yaw)
    v = v @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]) + centre
    g.add("granite_q", v, f)
    ellipsoid(g, "granite_q", centre + np.array([0.05 * c, 0.05 * s, 0.155]), (0.075, 0.13, 0.045), yaw)


def loom(g, people_spot):
    """Warp-weighted loom leaning on the wall by the door: two uprights, the cloth beam with the
    woven cloth rolled on it, a heddle rod on brackets, the warp, and clay weights in a row."""
    import math as m
    # Right beside the door, in its light (Iria, 17-12: the bible puts it "junto a la luz de la
    # puerta"): the door gap is +-12 degrees, the loom some +-17 at this radius.
    ang = DOOR - 33.0            # bearing of its middle along the wall, left of the door from inside
                                 # (the side the camera sees across, so the weaver is not hidden)
    a = m.radians(ang)
    radial = np.array([m.cos(a), m.sin(a), 0.0])
    tang = np.array([-m.sin(a), m.cos(a), 0.0])
    foot_r = R - T - 0.56
    width = 1.15
    lean = 0.46                   # leaning on the wall: the top of the uprights rests against it
    tall = 1.68                   # just under the eave (1.75), so it rests on the daub
    tops = []
    for s in (-1, 1):
        p0 = radial * foot_r + tang * s * width / 2
        p1 = radial * (foot_r + lean) + tang * s * width / 2 + np.array([0, 0, tall])
        pole(g, "wood_old", p0, p1, 0.04)
        tops.append(p1)
    ctr = (tops[0] + tops[1]) / 2
    beam0, beam1 = tops[0] - tang * 0.12 - [0, 0, 0.08], tops[1] + tang * 0.12 - [0, 0, 0.08]
    pole(g, "wood_old", beam0, beam1, 0.045)
    # Woven cloth hanging from the beam (a band of 0.45 m), slightly in front of the uprights.
    up = (tops[0] - (radial * foot_r - tang * width / 2))
    up /= np.linalg.norm(up)
    face = np.cross(up, tang)
    c0 = ctr - [0, 0, 0.08] - face * 0.03
    cloth_h = 0.48
    wv, wf, wc = [], [], []
    nx, ny = 20, 6
    for i in range(nx + 1):
        for j in range(ny + 1):
            x = -width / 2 + 0.09 + (width - 0.18) * i / nx
            y = cloth_h * j / ny
            stripe = (0.36, 0.13, 0.07) if 0.30 < y < 0.36 else (0.30, 0.25, 0.17)
            wv.append(c0 + tang * x - up * y - face * 0.01 * math.sin(i * 1.3))
            wc.append(np.array(stripe) * (1 + 0.05 * math.sin(i * 2.1 + j)))
    for i in range(nx):
        for j in range(ny):
            q = i * (ny + 1) + j
            wf.append([q, q + ny + 1, q + ny + 2, q + 1])
            wf.append([q + 1, q + ny + 2, q + ny + 1, q])
    g.add("wool", wv, wf, np.array(wc))
    # Heddle rod on two short brackets, then the warp threads down to the weights.
    hz = 0.95
    h0 = radial * (foot_r + lean * hz / tall) - face * 0.12 + [0, 0, hz]
    pole(g, "wood_old", h0 - tang * (width / 2 + 0.05), h0 + tang * (width / 2 + 0.05), 0.017, 6)
    top_y = c0 - up * cloth_h
    n_w = 11
    for k in range(n_w):
        x = -width / 2 + 0.12 + (width - 0.24) * k / (n_w - 1)
        wz = 0.24 + 0.02 * (k % 2)       # a clear row low down, below the knee cut
        weight = radial * (foot_r + lean * wz / tall - 0.02 + 0.03 * (k % 2)) + tang * x + [0, 0, wz]
        for t in (-0.035, 0.0, 0.035):   # a bundle of warp threads per weight
            start = top_y + tang * (x + t)
            pole(g, "yarn", start, weight + tang * t * 0.3 + [0, 0, 0.08], 0.0035, 4)
        # Weight: a squat pyramid of fired clay with its hole (bible: clay loom weights).
        # Iria, 17-12: they must read as a row hanging at the bottom, so a bit larger and in a
        # lighter fired-clay colour than the floor (about 12 x 7 x 16 cm).
        ellipsoid(g, "clay_w", weight, (0.06, 0.035, 0.08), yaw=a + math.pi / 2, seg=4, rings=4)
    # Sword-beater: plain flat wood, no iron, no decoration (Iria, 17-12), held across the warp in the open shed at the fell (where the woven
    # cloth ends, about 1.1 m up), so the weaver's hands have something to hold: what she does
    # reads at a glance (Iria, 17-12: «Comea teje» and she only stood beside it).
    fz = tops[0][2] - 0.08 - cloth_h - 0.06
    fell = radial * (foot_r + lean * fz / tall) - face * 0.05 + [0, 0, fz]
    ellipsoid(g, "wood", fell, (0.30, 0.022, 0.006), yaw=a + math.pi / 2, seg=10, rings=4)
    # The weaver stands close, a forearm and a bit from the warp: her hands reach the beater.
    return radial * (foot_r + lean * fz / tall - 0.50) + tang * 0.0


def bench(g, a0, a1):
    """Earth bench against the wall (Strabo III 3, 7: they eat sitting on benches built round the
    walls), 0.38 m high and 0.5 m deep, faced with clay; returns points for the bedding."""
    seg = 40
    ri, ro, h = R - T - 0.5, R - T + 0.02, 0.38
    v, f, cols = [], [], []
    for j in range(seg + 1):
        a = math.radians(a0 + (a1 - a0) * j / seg)
        for rr, zz in ((ro, -0.05), (ro, h), (ri + 0.03, h), (ri, h - 0.04), (ri, -0.05)):
            v.append([rr * math.cos(a), rr * math.sin(a), zz])
            cols.append(np.array([0.22, 0.17, 0.12]) * (1 + 0.08 * math.sin(j * 1.7 + zz * 9)))
    for j in range(seg):
        for k in range(4):
            q = j * 5 + k
            f.append([q, q + 5, q + 6, q + 1])
    for j in (0, seg):
        f.append([j * 5 + k for k in range(5)][::(1 if j else -1)])
    g.add("daub", v, f, np.array(cols))
    return ri, ro, h


# Undyed wool between the portrait's crudo (#b3a68c) and gris (#736e66), in linear RGB.
DRAB = np.array([0.30, 0.27, 0.215])


def mat_daub_wattle(R_out):
    """Daub pressed by hand into the wattle (director, 17-12: walls of clay and wattle, not smooth):
    the woven rods show through as low horizontal ridges that go in and out round the stakes, the
    clay has lumps and finger marks, fine drying cracks, and here and there (mostly high up, under
    the eave, where it was thrown last) the daub is thin or gone and the rods are bare. All of it in
    the shader, from object coordinates (the hut is centred on the origin). Reconstruction: a rod
    every 2.5-3 cm in height, nearly touching (Iria, 17-12; trabajo-tiempos-y-rendimientos.md
    §7.1 bis), stakes every ~30 cm; bare patches only high under the eave and on the lee side
    (north-east, away from the south-westerly rain), few of them."""
    import build
    m, nt, bsdf = build.mat_nodes("daub_wattle")
    L = nt.links

    def mth(op, a, b=None, clamp=False):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        n.use_clamp = clamp
        for i, x in enumerate((a, b)):
            if x is None:
                continue
            if isinstance(x, (int, float)):
                n.inputs[i].default_value = float(x)
            else:
                L.new(x, n.inputs[i])
        return n.outputs[0]

    tc = nt.nodes.new("ShaderNodeTexCoord")
    co = tc.outputs["Object"]
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    L.new(co, sep.inputs[0])
    x, y, z = sep.outputs[0], sep.outputs[1], sep.outputs[2]
    ang = mth("ARCTAN2", y, x)
    arc = mth("MULTIPLY", ang, R_out)                      # metres along the wall
    # rods: one every 0.028 m in height, nearly touching; each passes in front of one stake and behind the next,
    # the next rod the other way round
    # rods are bent by hand and not level: warp the height with a soft noise (a few cm)
    n_warp = build.noise(nt, 2.6, 2, 0.5, co)
    zw = mth("ADD", z, mth("MULTIPLY", mth("SUBTRACT", n_warp.outputs["Fac"], 0.5), 0.09))
    row = mth("SINE", mth("MULTIPLY", zw, math.pi / 0.028))
    rod = mth("POWER", mth("ABSOLUTE", row), 0.5)
    alt = mth("SIGN", mth("SINE", mth("MULTIPLY", zw, math.pi / 0.056)))
    stake = mth("SINE", mth("MULTIPLY", arc, math.pi / 0.30))
    weave = mth("ADD", 0.40, mth("MULTIPLY", 0.60, mth("MULTIPLY", stake, alt)))
    rods = mth("MULTIPLY", rod, weave)                     # 0..1 relief of the wattle
    # bare patches (Iria, 17-12): few, only high up under the eave, and not on the rain side
    # (+y is north; the wet winds come from the south-west, so only the north-east half is bare)
    n_bare = build.noise(nt, 1.3, 3, 0.5, co)
    hi = mth("MULTIPLY", mth("SUBTRACT", z, 1.30), 4.0, clamp=True)
    lee = mth("ADD", mth("MULTIPLY", x, 0.7071), mth("MULTIPLY", y, 0.7071))
    lee = mth("MULTIPLY", mth("SUBTRACT", mth("DIVIDE", lee, R_out), 0.15), 3.0, clamp=True)
    bare = mth("MULTIPLY", mth("SUBTRACT", n_bare.outputs["Fac"], 0.52), 10.0, clamp=True)
    bare = mth("MULTIPLY", bare, mth("MULTIPLY", hi, lee))
    # lumps and fingers in the clay
    n_lump = build.noise(nt, 3.5, 5, 0.6, co)
    n_fine = build.noise(nt, 22.0, 4, 0.55, co)
    # drying cracks: edges of a Voronoi, only where a second noise allows
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.feature = "DISTANCE_TO_EDGE"
    vor.inputs["Scale"].default_value = 7.0
    L.new(co, vor.inputs["Vector"])
    crack = mth("SUBTRACT", 1.0, mth("MULTIPLY", vor.outputs["Distance"], 45.0, clamp=True))
    n_cm = build.noise(nt, 2.2, 2, 0.5, co)
    crack = mth("MULTIPLY", crack, mth("MULTIPLY", mth("SUBTRACT", n_cm.outputs["Fac"], 0.52), 5.0, clamp=True))
    # height for the bump: under the daub the rods are soft ridges; bare, they stand out
    daub_h = mth("ADD", mth("MULTIPLY", rods, 0.10), mth("ADD", mth("MULTIPLY", n_lump.outputs["Fac"], 0.55),
                                                         mth("MULTIPLY", n_fine.outputs["Fac"], 0.18)))
    daub_h = mth("SUBTRACT", daub_h, mth("MULTIPLY", crack, 0.35))
    bare_h = mth("MULTIPLY", rods, 1.2)
    h = mth("ADD", mth("MULTIPLY", daub_h, mth("SUBTRACT", 1.0, bare)), mth("MULTIPLY", bare_h, bare))
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.75
    bump.inputs["Distance"].default_value = 0.02
    L.new(h, bump.inputs["Height"])
    L.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    # colour: the vertex colour (splash, smoke inside) times clay mottling; darker in the ridges'
    # hollows and the cracks; bare rods brown-grey with dark gaps between them
    vc = nt.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "col"
    clay = build.ramp(nt, n_lump.outputs["Fac"], [(0.35, (0.70, 0.66, 0.60)), (0.65, (1.08, 1.02, 0.93))])
    shade = mth("ADD", 0.86, mth("MULTIPLY", rods, 0.08))
    shade = mth("SUBTRACT", shade, mth("MULTIPLY", crack, 0.22))
    sh_rgb = nt.nodes.new("ShaderNodeCombineXYZ")
    for i in range(3):
        L.new(shade, sh_rgb.inputs[i])
    c1 = nt.nodes.new("ShaderNodeMix")
    c1.data_type = "RGBA"
    c1.blend_type = "MULTIPLY"
    c1.inputs["Factor"].default_value = 1.0
    L.new(vc.outputs["Color"], c1.inputs[6])
    L.new(clay.outputs["Color"], c1.inputs[7])
    c2 = nt.nodes.new("ShaderNodeMix")
    c2.data_type = "RGBA"
    c2.blend_type = "MULTIPLY"
    c2.inputs["Factor"].default_value = 1.0
    L.new(c1.outputs[2], c2.inputs[6])
    L.new(sh_rgb.outputs[0], c2.inputs[7])
    rodcol = build.ramp(nt, rods, [(0.15, (0.12, 0.095, 0.07)), (0.55, (0.22, 0.17, 0.11)), (0.9, (0.31, 0.25, 0.17))])
    col = build.mix(nt, bare, c2.outputs[2], rodcol.outputs["Color"])
    L.new(col, bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.95
    return m


def overcast_world(strength):
    """Rain-day sky: no sun, a grey dome brighter at the zenith than at the horizon (about 3 to 1,
    as the CIE overcast sky), so the light is soft and the shadows are only contact shadows."""
    import bpy
    sc = bpy.context.scene
    w = bpy.data.worlds.new("overcast")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Generated"], sep.inputs[0])
    mr = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(sep.outputs[2], mr.inputs["Value"])
    mr.inputs["From Min"].default_value = -0.1
    mr.inputs["From Max"].default_value = 1.0
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = (0.20, 0.21, 0.22, 1)
    ramp.color_ramp.elements[1].color = (0.62, 0.65, 0.68, 1)
    nt.links.new(mr.outputs["Result"], ramp.inputs["Fac"])
    bg = nt.nodes["Background"]
    bg.inputs["Strength"].default_value = strength
    nt.links.new(ramp.outputs["Color"], bg.inputs[0])


def scene(args):
    import bpy

    import assets
    import build
    from ano1 import mat_daub, mat_fire, mat_smoke, mat_tinted, mat_wood

    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    if args.threads > 0:
        sc.render.threads_mode = "FIXED"
        sc.render.threads = args.threads
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 8
    sc.cycles.volume_bounces = 0
    rx, ry = map(int, args.res.split("x"))
    sc.render.resolution_x, sc.render.resolution_y = rx, ry
    sc.view_settings.view_transform = "AgX"
    try:
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    sc.view_settings.exposure = args.exposure

    mats = {"ground": build.mat_ground(), "granite": build.mat_granite(), "granite_q": build.mat_granite(),
            "daub": mat_daub_wattle(R), "section": build.mat_simple("section", (0.30, 0.17, 0.10), 0.95),
            "wood": mat_wood("wood_new", (0.30, 0.21, 0.12)), "wood_end": mat_wood("wood_end", (0.46, 0.33, 0.19)),
            "wood_old": mat_wood("wood_old", (0.16, 0.11, 0.07)),
            # Year 1: heather roof, no straw stored yet (Iria, trabajo-tiempos-y-rendimientos.md §7.1 bis).
            "thatch": build.mat_simple("heather_base", (0.075, 0.062, 0.050), 0.95),
            "straw": build.mat_vertex_color("heather", 0.92),
            "litter": build.mat_vertex_color("litter", 0.95),
            "hide": build.mat_vertex_color("hide", 0.85), "wool": build.mat_vertex_color("wool", 0.95),
            "yarn": build.mat_simple("yarn", (0.42, 0.36, 0.26), 0.95),
            "clay_w": build.mat_simple("clay_w", (0.50, 0.32, 0.19), 0.9),
            "floor": build.mat_vertex_color("floor", 0.9),
            "pot": build.mat_simple("pot", (0.035, 0.03, 0.026), 0.55),
            "basket": mat_wood("basket", (0.20, 0.14, 0.07), 0.9),
            "logs": mat_wood("logs", (0.10, 0.085, 0.07), 0.9), "cut": mat_wood("cut", (0.42, 0.30, 0.17)),
            "fire": mat_fire(), "ember": mat_fire(),
            "brush": build.mat_vertex_color("brush", 0.9), "rods": mat_wood("rods", (0.17, 0.12, 0.07)),
            "grass": build.mat_vertex_color("grassblade", 0.6), "bark": build.mat_simple("bark", (0.2, 0.18, 0.15), 0.9),
            "leaf": build.mat_vertex_color("leaf", 0.6)}
    mats["ember"].node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 3.0
    people_mats = [build.mat_vertex_color("skin", 0.55, sss=0.15), build.mat_vertex_color("cloth", 0.95),
                   build.mat_vertex_color("hair", 0.55), build.mat_vertex_color("metal", 0.4)]

    # Ground: 60 m square, flat, trodden around the door (attribute used by build.mat_ground).
    n = 160
    xs = np.linspace(-120, 120, n + 1)
    X, Y = np.meshgrid(xs, xs)
    Z = 0.03 * np.sin(X * 0.7) * np.cos(Y * 0.5) - 0.02
    gv = np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1)
    ob = build.new_mesh_object("ground", gv, build.grid_faces(n + 1, n + 1), mats=[mats["ground"]])
    door_p = P(R + 1.2, DOOR)
    d_door = np.hypot(X - door_p[0], Y - door_p[1]).ravel()
    d_hut = np.hypot(X, Y).ravel()
    trod = np.clip(1.0 - (d_door - 1.4) / 2.6, 0, 1) + np.clip(1.0 - (d_hut - R) / 1.6, 0, 1) * 0.9
    a = ob.data.attributes.new("trodden", "FLOAT", "POINT")
    a.data.foreach_set("value", np.clip(trod, 0, 1).astype(np.float32))
    # Heath over most of the croa (year 1: heather and bracken, not a lawn), in patches.
    heath = 0.55 + 0.35 * np.sin(X * 0.45 + 1.0) * np.cos(Y * 0.38) + 0.1 * np.sin(X * 1.7 + Y * 1.3)
    a = ob.data.attributes.new("heath", "FLOAT", "POINT")
    a.data.foreach_set("value", np.clip(heath.ravel(), 0, 1).astype(np.float32))

    always, roof, full, knee, plate, sect = (Group(k) for k in ("always", "roof", "full", "knee", "plate", "sect"))
    wall(full, sect, H)
    wall(knee, sect, KNEE)
    # Wall plate on top of the wall (the roof rests on it): seen in state 2, cut away in 3.
    ring_pts = [P(R - T / 2, d, H + 0.05) for d in np.linspace(0, 360, 49)]
    for p0, p1 in zip(ring_pts[:-1], ring_pts[1:]):
        pole(plate, "wood", p0, p1, 0.065, 6)
    # Rafters: only with the roof (state 1); seen from inside through the door.
    for k, d in enumerate(np.linspace(0, 360, 16, endpoint=False)):
        pole(roof, "wood", P(R + 0.3, d, H - 0.12), P(0.12, d, H + PEAK - 0.15), 0.045, 6)

    # Floor of trodden clay, darker round the hearth (ash and soot), litter by the bench.
    fr = R - T + 0.01
    fv, ff, fc = [], [], []
    nr, na = 12, 64
    fv.append([0, 0, 0.0])
    fc.append([0.12, 0.09, 0.06])
    for i in range(1, nr + 1):
        for j in range(na):
            rr = fr * i / nr
            aa = 2 * math.pi * j / na
            x, y = rr * math.cos(aa), rr * math.sin(aa)
            dh = math.hypot(x - HEARTH[0], y - HEARTH[1])
            soot = np.clip(1 - (dh - 0.5) / 0.7, 0, 1)
            base = np.array([0.19, 0.145, 0.10]) * (1 + 0.1 * math.sin(x * 9) * math.cos(y * 7))
            fv.append([x, y, 0.004 * math.sin(x * 5 + y * 3)])
            fc.append(base * (1 - 0.55 * soot))
    for j in range(na):
        ff.append([0, 1 + j, 1 + (j + 1) % na])
    for i in range(nr - 1):
        for j in range(na):
            a0 = 1 + i * na + j
            a1 = 1 + i * na + (j + 1) % na
            ff.append([a0, a0 + na, a1 + na, a1])
    always.add("floor", fv, ff, np.array(fc))
    # Threshold: a flat stone in the door.
    always.add("granite", *[(np.asarray(x[0]) * [0.35, 0.22, 0.05] + P(R - 0.05, DOOR, -0.01), x[1])
                            for x in [assets.stone(31)[:2]]][0])

    # Hearth: clay plate on the floor ringed with upright stones; fire, embers, a pot on three stones.
    hz = 0.0
    hv, hf = [], []
    for i in range(3):
        for j in range(24):
            aa = 2 * math.pi * j / 24
            rr = [0.0, 0.40, 0.46][i]
            hv.append([HEARTH[0] + rr * math.cos(aa), HEARTH[1] + rr * math.sin(aa), [0.045, 0.04, 0.0][i]])
    for i in range(2):
        for j in range(24):
            q0, q1 = i * 24 + j, i * 24 + (j + 1) % 24
            hf.append([q0, q0 + 24, q1 + 24, q1])
    always.add("floor", hv, hf, np.full((len(hv), 3), [0.30, 0.20, 0.13]))
    stone_pos, stone_rot, stone_scl = [], [], []
    for aa in np.linspace(0, 2 * math.pi, 13, endpoint=False):
        stone_pos.append([HEARTH[0] + 0.52 * math.cos(aa), HEARTH[1] + 0.52 * math.sin(aa), 0.02])
        stone_rot.append([RNG.normal(0, 0.15), RNG.normal(0, 0.15) + 0.2, aa])
        s_ = RNG.uniform(0.13, 0.18)
        stone_scl.append([s_ * 0.6, s_ * 0.9, s_ * 0.9])
    for k, aa in enumerate((0.3, 2.4, 4.4)):  # pot stand
        stone_pos.append([HEARTH[0] + 0.17 * math.cos(aa), HEARTH[1] + 0.17 * math.sin(aa), 0.03])
        stone_rot.append([0, 0, aa])
        stone_scl.append([0.08, 0.08, 0.10])
    for fx, fy, frr in ((-0.05, -0.12, 0.09), (0.08, -0.16, 0.06), (-0.14, -0.03, 0.05)):
        from ano1 import lathe
        v, f = lathe([(frr, 0.0), (frr * 0.8, frr * 1.2), (frr * 0.3, frr * 2.4), (0.0, frr * 3.0)], seg=10)
        always.add("fire", v + [HEARTH[0] + fx, HEARTH[1] + fy, hz + 0.04], f)
    for k in range(14):
        aa, rr = RNG.uniform(0, 6.28), RNG.uniform(0.05, 0.3)
        ellipsoid(always, "ember", np.array([HEARTH[0] + rr * math.cos(aa), HEARTH[1] + rr * math.sin(aa), 0.045]),
                  (0.03, 0.02, 0.012), RNG.uniform(0, 3), seg=6, rings=3)
    for k in range(5):  # half-burnt billets pointing into the fire
        aa = 0.6 + k * 1.1
        p0 = np.array([HEARTH[0] + 0.12 * math.cos(aa), HEARTH[1] + 0.12 * math.sin(aa), 0.06])
        p1 = np.array([HEARTH[0] + 0.48 * math.cos(aa), HEARTH[1] + 0.48 * math.sin(aa), 0.07])
        pole(always, "logs", p0, p1, 0.035, 6)
    pot(always, "pot", np.array([HEARTH[0], HEARTH[1], 0.10]), 0.13, 7)

    # Bench against the back wall, to sit and eat on (Strabo III 3, 7); the beds are on the floor
    # along the wall beside it, litter of bracken and heather with fleeces (Strabo: they sleep on
    # the ground; Iria, 16-12: beds on the floor in every view, the bench only to sit and eat).
    b0, b1 = DOOR + 190.0, DOOR + 255.0
    ri, ro, bh = bench(always, b0, b1)
    bed_r = R - T - 0.45
    for k in range(260):
        d = RNG.uniform(DOOR + 118, DOOR + 182)
        rr = RNG.uniform(bed_r - 0.33, bed_r + 0.30)
        p = P(rr, d, RNG.uniform(0.01, 0.07))
        c = np.array([0.24, 0.13, 0.05]) * RNG.uniform(0.7, 1.2) if RNG.uniform() < 0.6 else \
            np.array([0.13, 0.10, 0.07]) * RNG.uniform(0.7, 1.2)
        ellipsoid(always, "litter", p, (0.11, 0.012, 0.01), RNG.uniform(0, 6.28), seg=4, rings=2,
                  cols=np.tile(c, (12, 1)))
    for d, col in ((DOOR + 135, (0.30, 0.25, 0.18)), (DOOR + 165, (0.14, 0.10, 0.08))):  # sheepskins
        p = P(bed_r, d, 0.06)
        ellipsoid(always, "hide", p, (0.34, 0.22, 0.05), math.radians(d + 90) + RNG.normal(0, 0.15), seg=16,
                  rings=6, cols=np.tile(np.array(col), (16 * 7, 1)) * RNG.uniform(0.75, 1.15, (16 * 7, 1)),
                  squash_top=0.7)
    # Wooden bowls and a ladle-sized spoon on the free end of the bench.
    for k, d in enumerate((DOOR + 228, DOOR + 236)):
        bowl(always, "wood", P((ri + ro) / 2, d, bh), 0.09, 0.06, 40 + k)
    # Leather satchel (zurrón) and goatskin bag (odre) on the bench end.
    ellipsoid(always, "hide", P((ri + ro) / 2, DOOR + 200, bh + 0.08), (0.16, 0.06, 0.12),
              math.radians(DOOR + 200 + 90), cols=np.tile([0.22, 0.13, 0.07], (14 * 9, 1)))
    ellipsoid(always, "hide", P((ri + ro) / 2 - 0.02, DOOR + 211, bh + 0.11), (0.20, 0.12, 0.11),
              math.radians(DOOR + 211), cols=np.tile([0.30, 0.25, 0.20], (14 * 9, 1)))

    # Grain: big handmade dark pots on the floor against the wall, a lidded basket.
    for k, (d, r_) in enumerate(((DOOR + 262, 0.22), (DOOR + 274, 0.19), (DOOR + 286, 0.21))):
        pot(always, "pot", P(R - T - 0.3, d, 0.0), r_, 11 + k, lid=(k == 1))
    from ano1 import lathe
    v, f = lathe([(0.0, 0.0), (0.2, 0.0), (0.24, 0.22), (0.22, 0.42), (0.0, 0.46)], seg=16)
    always.add("basket", v + P(R - T - 0.32, DOOR + 299, 0.0), f)
    pot(always, "pot", P(R - T - 0.7, DOOR + 245, 0.0), 0.11, 19)   # off the loom's line of sight
    # Saddle quern near the door, on the floor.
    quern(always, P(1.2, DOOR + 32, 0.0), math.radians(DOOR + 32))   # right of the door, clear of the loom
    # Wooden spade lying along the wall, right of the door (the loom is on the left).
    pole(always, "wood_old", P(R - T - 0.1, DOOR + 18, 0.03), P(R - T - 0.12, DOOR + 47, 0.03), 0.02, 6)
    ellipsoid(always, "wood_old", P(R - T - 0.12, DOOR + 50.5, 0.03), (0.14, 0.07, 0.015),
              math.radians(DOOR + 50.5 + 90))
    # Loom by the door, with the weaver.
    weaver = loom(always, None)

    # Outside: split wood stacked against the wall, right of the door; grass and a little heath.
    for row in range(5):
        for k in range(7 - row):
            d = DOOR + 38 + k * 4.2 + 2.1 * (row % 2)
            r_ = RNG.uniform(0.05, 0.075)
            p0, p1 = P(R + 0.12, d, r_ + row * 0.12), P(R + 0.85, d + RNG.normal(0, 1.5), r_ + row * 0.12)
            pole(always, "cut" if RNG.uniform() < 0.4 else "logs", p0, p1, r_, 5)

    obs = {g.name: g.build(mats) for g in (always, roof, full, knee, plate, sect)}
    roof_ob = build.roof_cone("roof", 0, 0, R, R, 0, H + 0.02, PEAK, mats["thatch"])
    thatch_coll = build.variant_collection("thatch", [lambda s=s: assets.heather_tuft(s) for s in range(700, 706)],
                                           [mats["straw"]])
    tufts = build.point_cloud("thatch_tufts", *build.thatch_cone(0, 0, R, R, 0, H + 0.02, PEAK, 911), thatch_coll)
    # Apex: the heather of the last course folded over the top and tied (ano1.roof_cap), not a bare
    # cone (Iria, 17-12: "un nudo de brezo o un tepe"). Own stream (4403): nothing else moves.
    from ano1 import roof_cap
    cap_parts, cap_tufts = Group("roofcap"), []
    roof_cap(cap_parts, cap_tufts, 0.0, 0.0, R, H + 0.02, PEAK, (0.065, 0.052, 0.04), 4403)
    # Seen from above here the smooth collar still read as clay: drop it and lay heather down the top
    # of the cone instead, under the two withies, so the knot reads as fibre.
    for dct in (cap_parts.v, cap_parts.f, cap_parts.c, cap_parts.n):
        dct.pop("brush", None)
    for arr in cap_parts.v["rods"]:          # the withies tight on the heather, not on the old collar
        t_z = np.clip((arr[:, 2] - H - 0.02) / PEAK, 0, 1)
        want = (R + 0.45) * (1 - t_z) + 0.06
        arr[:, :2] *= (want / np.maximum(np.hypot(arr[:, 0], arr[:, 1]), 1e-6))[:, None]
    from ano1 import cone_point
    crng = np.random.default_rng(4404)
    for k in range(140):
        t_ = 2 * math.pi * k / 140 + crng.normal(0, 0.04)
        q = cone_point(0.0, 0.0, R, H + 0.02, PEAK, crng.uniform(0.84, 0.985), t_)
        dv = np.array([0.6 * math.cos(t_), 0.6 * math.sin(t_), -0.8])
        dv /= np.linalg.norm(dv)
        s_ = crng.uniform(0.22, 0.34)
        cap_tufts.append(([q[0] - 0.03 * math.cos(t_), q[1] - 0.03 * math.sin(t_), q[2] + 0.04],
                          [crng.normal(0, 0.2), math.asin(-dv[2]), math.atan2(dv[1], dv[0])], [s_, s_ * 1.1, s_ * 0.6]))
    cap_cloud = build.point_cloud("cap_tufts", [t[0] for t in cap_tufts], [t[1] for t in cap_tufts],
                                  [t[2] for t in cap_tufts], np.arange(len(cap_tufts)) % 6, thatch_coll)
    obs["roof"] += [roof_ob, tufts, cap_cloud] + cap_parts.build(mats)
    stone_coll = build.variant_collection("stone", [lambda k=k: (lambda v, f: (v, f, np.zeros(len(f), int),
                                                                                np.ones((len(v), 3))))(*assets.stone(100 + k))
                                                    for k in range(10)], [mats["granite"]])
    build.point_cloud("hearth_stones", stone_pos, stone_rot, stone_scl, RNG.integers(0, 10, len(stone_pos)), stone_coll)
    grass_coll = build.variant_collection("grass", [lambda s=s: assets.grass_clump(s) for s in range(20, 26)],
                                          [mats["grass"]])
    gp, gr, gs = [], [], []
    for _ in range(5000):
        x, y = RNG.uniform(-24, 24, 2)
        dd, dh = math.hypot(x - door_p[0], y - door_p[1]), math.hypot(x, y)
        if dh < R + 0.5 or dd < 1.6 or (dd < 3.0 and RNG.uniform() < 0.7):
            continue
        gp.append([x, y, 0.0])
        gr.append([0, 0, RNG.uniform(0, 6.28)])
        s_ = RNG.uniform(0.6, 1.2)
        gs.append([s_, s_, s_])
    build.point_cloud("grass", gp, gr, gs, RNG.integers(0, 6, len(gp)), grass_coll)
    shrub_coll = build.variant_collection("heath", [lambda s=s, k=k: assets.shrub(s, k) for s, k in
                                                   ((51, "heather"), (52, "bracken"), (53, "bracken"))],
                                          [mats["bark"], mats["leaf"]])
    hp, hr_, hs = [], [], []
    for _ in range(170):
        x, y = RNG.uniform(-16, 16, 2)
        if math.hypot(x, y) < 4.6 or math.hypot(x - door_p[0], y - door_p[1]) < 3.4:
            continue
        hp.append([x, y, 0.0])
        hr_.append([0, 0, RNG.uniform(0, 6.28)])
        s_ = RNG.uniform(0.5, 0.9)
        hs.append([s_, s_, s_])
    build.point_cloud("heath", hp, hr_, hs, RNG.integers(0, 3, len(hp)), shrub_coll)

    # People: Comea weaving at the loom and the boy Alluquius (8) crouched by the fire, the same
    # people as the menu portraits (figura_sentada.py: face, hair and year-1 clothes, no metal).
    import figura_sentada as FS
    people = []
    if not args.maniqui:
        tgt = weaver[:2] * 1.6
        people.append(FS.place("comea", "weave", (float(weaver[0]), float(weaver[1]), 0.0),
                               math.atan2(tgt[1] - weaver[1], tgt[0] - weaver[0])))
        spot = P(0.95, DOOR + 205)
        # Undyed wool, a grubby grey-fawn (Iria, 17-12: in the portrait's crudo it read white here).
        people.append(FS.place("alluquius", "crouch", (float(spot[0]), float(spot[1]), 0.0),
                               math.atan2(HEARTH[1] - spot[1], HEARTH[0] - spot[0]),
                               over={"dress": tuple(float(c) for c in DRAB)}))
    else:
        import creatures
        from paleta import col
        from tipos import _types
        Ty = _types()
        for ti, seed, spot, face in ((2, 311, weaver, None), (1, 312, P(0.95, DOOR + 205), HEARTH)):
            o = dict(Ty[ti]["trabajo"])
            o.pop("pose", None)
            o["props"] = []
            o["no_basket"] = True
            o.setdefault("band", tuple(np.asarray(o["tunic"]) * 0.85))
            if o.get("brooch"):
                o["brooch_col"] = col("hueso")
            age = 8 if ti == 1 else Ty[ti]["age"]   # Alluquius is 8 (the type sheet's boy is 10)
            v, f, mi, cc = creatures.person(seed, Ty[ti]["sex"], age, "stand", outfit=o)
            pob = build.new_mesh_object(f"person_{ti}", v, f, mats=people_mats, mat_idx=mi, colors=cc)
            pob.location = (float(spot[0]), float(spot[1]), 0.0)
            tgt = (spot[:2] * 1.6) if face is None else np.array(face)
            pob.rotation_euler = (0, 0, math.atan2(tgt[1] - spot[1], tgt[0] - spot[0]))
            people.append(pob)

    # Smoke: through the thatch with the roof on; a thin column from the hearth without it.
    def smoke_box(name, origin, height, density):
        me = bpy.data.meshes.new(name)
        bx = np.array([[-1.5, -1.2, 0.2], [3.0, -1.2, 0.2], [3.0, 1.2, 0.2], [-1.5, 1.2, 0.2],
                       [-1.5, -1.2, height], [3.0, -1.2, height], [3.0, 1.2, height], [-1.5, 1.2, height]])
        me.from_pydata(bx.tolist(), [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6],
                                        [3, 0, 4, 7]])
        me.materials.append(mat_smoke(density))
        so = bpy.data.objects.new(name, me)
        sc.collection.objects.link(so)
        so.location = origin
        so.rotation_euler = (0, 0, math.radians(30))
        return so

    smoke_roof = smoke_box("smoke_roof", (0, 0, H + PEAK - 0.9), 7.0, 1.5)
    smoke_open = smoke_box("smoke_open", (HEARTH[0], HEARTH[1], 0.15), 7.0, 0.8)

    if args.sol:
        build.setup_world(args.sun_el, args.sun_az, 0.0)
    else:
        overcast_world(args.sky)
    cam = bpy.data.cameras.new("cam")
    cam.lens = args.lens
    cam.clip_start = 0.1
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = tuple(args.cam)
    build.look_at(co, tuple(args.target))

    states = [("1-entera", {"roof", "full"}, smoke_roof), ("2-techo", {"full", "plate"}, smoke_open),
              ("3-paredes", {"knee", "sect"}, smoke_open)]
    only = set(args.only.split(",")) if args.only else None
    for tag, groups, smoke in states:
        if only and tag[0] not in only:
            continue
        for gname in ("roof", "full", "knee", "plate", "sect"):
            for o in obs[gname]:
                o.hide_render = gname not in groups
        smoke_roof.hide_render = smoke is not smoke_roof
        smoke_open.hide_render = smoke is not smoke_open
        sc.render.filepath = f"{args.out}-{tag}.png"
        t1 = time.time()
        bpy.ops.render.render(write_still=True)
        print("render", tag, round(time.time() - t1, 1), "s")


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default="/tmp/corte", help="prefix: <out>-1-entera.png and so on")
    ap.add_argument("--res", default="800x450")
    ap.add_argument("--samples", type=int, default=12)
    ap.add_argument("--threads", type=int, default=2)
    ap.add_argument("--exposure", type=float, default=-0.2)
    ap.add_argument("--sun-el", type=float, default=42.0)
    ap.add_argument("--sun-az", type=float, default=200.0)
    ap.add_argument("--lens", type=float, default=20.0)
    ap.add_argument("--cam", type=float, nargs=3, default=[3.3, -6.3, 6.4])
    ap.add_argument("--target", type=float, nargs=3, default=[-1.45, -0.25, 1.45])
    ap.add_argument("--sol", action="store_true", help="sunny sky (before 17-12); default overcast, as the bar says rain")
    ap.add_argument("--sky", type=float, default=3.0, help="overcast sky strength")
    ap.add_argument("--maniqui", action="store_true", help="the old low-poly people (before 17-12)")
    ap.add_argument("--only", default="", help="states to render, e.g. 1,3")
    args = ap.parse_args(argv)
    scene(args)


if __name__ == "__main__":
    main(sys.argv[1:])
