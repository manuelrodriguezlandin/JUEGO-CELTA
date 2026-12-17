"""Inside the hut of the house of Burnus, Castrolandín, year 1 (c. 300 BC), at night (and the same
view by day with the light from the door): where and how the people sleep (decision 0044 §3).

Same hut as cabana_corte.py (post-and-daub wall, heather roof on rafters, about 4.3 m inside),
seen from inside by the door. What the bible gives, and how sure it is:
  - sleeping on the floor on bedding, wrapped in their sayos (Strabo III 3, 7, [CONSENSO sobre el
    texto]); in the first year the bedding is bracken and heather, not straw (no straw stored yet:
    trabajo-tiempos-y-rendimientos.md §10.4 and §7.1 bis, [RECONSTRUCCIÓN]);
  - the hearth on the floor in the middle, no chimney, the smoke finding its way out through the
    thatch (arquitectura-y-yacimientos.md: hearth on the floor, roof cone of plants, the roof itself
    a reconstruction accepted by all);
  - at night the embers covered with ash, to light the fire in the morning without making new
    fire (data/necesidades.json, cabaña; §10.4, [RECONSTRUCCIÓN] from European ethnography);
  - someone awake by the hearth, crouched (§10.2: on winter nights, someone up tending the fire);
  - things on the floor by the wall (grain pots, the quern), on wooden pegs (sickle, satchel,
    water skin, a sayo), hanging from the rafters (a basket, out of reach of mice), the bundle of
    heather by the door (decoracion-y-objetos-personales.md §2.5, [RECONSTRUCCIÓN]; no iron
    except the sickle, no hórreo, no chimney).
Who: the house of Burnus in the mock-up (Burnus, Comea, the boys Andergus and Alluquius), with
the clothes of tipos.py; their places in the hut are reconstruction.

  /tmp/blendenv/bin/python tools/render/cabana_noche.py --res 800x450 --samples 16 --threads 4 --out /tmp/noche
  /tmp/blendenv/bin/python tools/render/cabana_noche.py --res 1920x1080 --samples 128 --threads 4 --out /tmp/noche
  -> /tmp/noche-noche.png (and /tmp/noche-dia.png with --dia)
  /tmp/blendenv/bin/python tools/render/cabana_noche.py --caption /tmp/noche-noche.png --out docs/capturas/render/cabana-noche.jpg
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

import cabana_corte as C  # noqa: E402

RNG = np.random.default_rng(5501)
R, T, H, PEAK, DOOR, HEARTH = C.R, C.T, C.H, C.PEAK, C.DOOR, C.HEARTH
P = C.P


def litter_bed(g, centre, yaw, length, width, rng):
    """A bed of cut bracken and heather on the floor: a low loose heap of fronds and sprigs."""
    c, s = math.cos(yaw), math.sin(yaw)
    for _ in range(int(380 * length * width)):
        u, v = rng.uniform(-0.5, 0.5) * length, rng.uniform(-0.5, 0.5) * width
        e = (2 * u / length) ** 2 + (2 * v / width) ** 2
        if e > 1.0:
            continue
        p = centre + np.array([u * c - v * s, u * s + v * c, 0.015 + 0.06 * (1 - e) * rng.uniform(0.3, 1.0)])
        fern = rng.uniform() < 0.6
        col = (np.array([0.24, 0.13, 0.05]) if fern else np.array([0.13, 0.10, 0.07])) * rng.uniform(0.7, 1.2)
        C.ellipsoid(g, "litter", p, (0.12 if fern else 0.08, 0.02, 0.008), yaw + rng.normal(0, 0.6), seg=4, rings=2,
                    cols=np.tile(col, (12, 1)))


def sleeper(buf, creatures, base, yaw, L, sayo, skin, hair, rng, curl=0.15, face_up=False):
    """A person asleep on the side, wrapped in the sayo up to the ear: a long soft bundle with the
    knees a little drawn up, the head on the fleece, the hair out over the wool. Lying along +x
    of its own frame (feet at 0, head at L), turned by `yaw` and placed at `base`."""
    c, s = math.cos(yaw), math.sin(yaw)

    def w(p):
        p = np.asarray(p, float)
        return base + np.array([p[0] * c - p[1] * s, p[0] * s + p[1] * c, p[2]])
    k = L / 1.6
    # feet, knees (drawn up a little), hip, waist, shoulder, neck: on the side the hip and the
    # shoulder stand up and the waist dips, which is what tells a sleeper from a bolster
    path = [(0.02 * k, curl * 0.6 * k, 0.08 * k), (0.32 * k, curl * k, 0.11 * k), (0.66 * k, curl * 0.3 * k, 0.17 * k),
            (0.88 * k, 0.0, 0.13 * k), (1.18 * k, -0.02 * k, 0.17 * k), (1.40 * k, -0.01 * k, 0.12 * k)]
    ra = np.array([0.07, 0.12, 0.16, 0.12, 0.15, 0.08]) * k     # front-to-back
    rb = np.array([0.07, 0.11, 0.19, 0.14, 0.19, 0.10]) * k     # height when lying on the side
    ph = rng.uniform(0, 6.28)
    sayo = np.asarray(sayo, float)
    creatures.loft(buf, [w(p) for p in path], ra, rb, creatures.CLOTH,
                   lambda i, t, q: sayo * (0.75 + 0.25 * math.sin(5 * t + ph + i)), sides=18, ref=(0, 0, 1),
                   wobble=lambda i, t: 1.0 + 0.09 * math.sin(6 * t + ph + 1.3 * i) + 0.04 * math.sin(13 * t + i))
    # the edge of the sayo spread over the bedding round the body, with a woven border
    flat = [(p[0], p[1], 0.035 * k) for p in path[:-1]]
    border = np.asarray(sayo, float) * np.array([1.5, 1.15, 0.9])
    creatures.loft(buf, [w(p) for p in flat], ra[:-1] * 1.9, np.full(len(flat), 0.03 * k), creatures.CLOTH,
                   lambda i, t, q: border if abs(math.cos(t)) > 0.93 else sayo * (0.8 + 0.2 * math.sin(4 * t + ph)),
                   sides=24, ref=(0, 0, 1), wobble=lambda i, t: 1.0 + 0.12 * math.sin(5 * t + 2 * i + ph))
    # a fold of the sayo pulled over the shoulder towards the head
    creatures.loft(buf, [w((1.30 * k, 0.0, 0.25 * k)), w((1.46 * k, 0.01, 0.22 * k))], np.array([0.10, 0.07]) * k,
                   np.array([0.06, 0.05]) * k, creatures.CLOTH, sayo * 0.85, sides=10, ref=(0, 0, 1))
    head = w((1.53 * k, -0.02 * k, 0.14 * k + 0.012))
    creatures.blob(buf, head, (0.105 * k, 0.09 * k, 0.12 * k), creatures.SKIN, np.asarray(skin, float), lat=6, lon=10)
    # hair: over the crown and spread on the fleece behind the head
    creatures.blob(buf, w((1.58 * k, 0.03 * k, 0.16 * k)), (0.10 * k, 0.09 * k, 0.10 * k), creatures.HAIR,
                   np.asarray(hair, float), lat=6, lon=10)
    creatures.loft(buf, [w((1.60 * k, 0.05 * k, 0.15 * k)), w((1.64 * k, 0.14 * k, 0.07 * k)),
                         w((1.56 * k, 0.24 * k, 0.03 * k))],
                   np.array([0.08, 0.08, 0.06]) * k, np.array([0.04, 0.03, 0.015]) * k, creatures.HAIR,
                   np.asarray(hair, float), sides=8, ref=(0, 0, 1))
    # a hand out of the sayo, under the cheek
    creatures.blob(buf, w((1.47 * k, -0.10 * k, 0.09 * k)), (0.05 * k, 0.03 * k, 0.025 * k), creatures.SKIN,
                   np.asarray(skin, float), lat=4, lon=8)


def heather_bundle(g, base, lean_to, rng, h=1.25, r=0.22):
    """The bundle of cut heather brought in the evening, standing against the wall by the door,
    tied twice with its cord (as on Comea's back in the «Tú» figure)."""
    axis = np.asarray(lean_to, float) - np.asarray(base, float)
    axis /= np.linalg.norm(axis)
    side = np.cross(axis, [0, 0, 1.0])
    side /= np.linalg.norm(side)
    up = np.cross(side, axis)
    for _ in range(1600):
        a = rng.uniform(0, 2 * math.pi)
        rr = math.sqrt(rng.uniform()) * r
        t = rng.uniform(0.0, h)
        p = base + axis * t * 0.18 + up * t + side * math.cos(a) * rr * (0.8 + 0.4 * t / h) + \
            axis * math.sin(a) * rr * 0.7
        col = (np.array([0.10, 0.085, 0.07]) if rng.uniform() < 0.75 else np.array([0.14, 0.08, 0.06])) * \
            rng.uniform(0.7, 1.25)
        C.ellipsoid(g, "litter", p, (0.007, 0.007, 0.10), rng.uniform(0, 6.28), seg=4, rings=2,
                    cols=np.tile(col, (12, 1)))
    for t in (0.3, 0.75):
        c0 = base + axis * t * h * 0.18 + up * t * h
        ring = [c0 + side * math.cos(a) * r * 0.85 + axis * math.sin(a) * r * 0.62 for a in np.linspace(0, 2 * math.pi, 25)]
        for p0, p1 in zip(ring[:-1], ring[1:]):
            C.pole(g, "yarn", p0, p1, 0.006, 4)


def mat_haze(density):
    """Smoke held under the roof: thin near the floor, thicker up in the cone, in slow swirls."""
    import build
    import bpy
    m, nt, _b = build.mat_nodes("haze")
    nt.nodes.remove(nt.nodes["Principled BSDF"])
    vol = nt.nodes.new("ShaderNodeVolumePrincipled")
    vol.inputs["Color"].default_value = (0.45, 0.44, 0.43, 1)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])
    rz = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(sep.outputs[2], rz.inputs["Value"])
    rz.inputs["From Min"].default_value = 0.9
    rz.inputs["From Max"].default_value = H + PEAK - 0.6
    rz.inputs["To Min"].default_value = 0.08
    rz.inputs["To Max"].default_value = 1.0
    nz = nt.nodes.new("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value = 1.4
    nz.inputs["Detail"].default_value = 3
    nt.links.new(tc.outputs["Object"], nz.inputs["Vector"])
    nr = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(nz.outputs["Fac"], nr.inputs["Value"])
    nr.inputs["From Min"].default_value = 0.3
    nr.inputs["From Max"].default_value = 0.7
    nr.inputs["To Min"].default_value = 0.35
    nr.inputs["To Max"].default_value = 1.3
    mu = nt.nodes.new("ShaderNodeMath")
    mu.operation = "MULTIPLY"
    nt.links.new(rz.outputs["Result"], mu.inputs[0])
    nt.links.new(nr.outputs["Result"], mu.inputs[1])
    mu2 = nt.nodes.new("ShaderNodeMath")
    mu2.operation = "MULTIPLY"
    nt.links.new(mu.outputs[0], mu2.inputs[0])
    mu2.inputs[1].default_value = density
    nt.links.new(mu2.outputs[0], vol.inputs["Density"])
    nt.links.new(vol.outputs[0], nt.nodes["Material Output"].inputs["Volume"])
    return m


def add_flame(name, base, h, radius, strength, seed):
    """A flame as glowing gas, not a solid cone: an emissive volume in a small closed domain,
    shaped by a radius that narrows with height and torn into tongues by noise stretched
    upwards; the colour is black-body light, hotter (yellow) at the root, red at the tips."""
    import bpy
    import build
    from ano1 import lathe
    m, nt, _b = build.mat_nodes(name)
    nt.nodes.remove(nt.nodes["Principled BSDF"])
    L = nt.links

    def node(kind, **inputs):
        n_ = nt.nodes.new(kind)
        for k, v in inputs.items():
            if k == "op":
                n_.operation = v
            else:
                n_.inputs[k].default_value = v
        return n_

    def math_(op, a, b):
        n_ = node("ShaderNodeMath", op=op)
        for i, x in enumerate((a, b)):
            if isinstance(x, (int, float)):
                n_.inputs[i].default_value = x
            else:
                L.new(x, n_.inputs[i])
        return n_.outputs[0]
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    L.new(tc.outputs["Object"], sep.inputs[0])
    hz = math_("DIVIDE", sep.outputs[2], h)
    cx = nt.nodes.new("ShaderNodeCombineXYZ")
    L.new(sep.outputs[0], cx.inputs[0])
    L.new(sep.outputs[1], cx.inputs[1])
    ln = node("ShaderNodeVectorMath", op="LENGTH")
    L.new(cx.outputs[0], ln.inputs[0])
    # radius at this height: full at the root, to nothing at the top
    rz = math_("MULTIPLY", math_("POWER", math_("MAXIMUM", math_("SUBTRACT", 1.0, hz), 0.0), 0.75), radius)
    d = math_("DIVIDE", ln.outputs["Value"], math_("ADD", rz, 0.002))
    # tongues: noise stretched upwards, drifting up through the flame (4D, a different slice each)
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (2.2 / radius, 2.2 / radius, 0.9 / h)
    L.new(tc.outputs["Object"], mp.inputs["Vector"])
    nz = nt.nodes.new("ShaderNodeTexNoise")
    nz.noise_dimensions = "4D"
    nz.inputs["W"].default_value = seed * 1.37
    nz.inputs["Detail"].default_value = 4.0
    nz.inputs["Roughness"].default_value = 0.55
    nz.inputs["Distortion"].default_value = 0.6
    L.new(mp.outputs[0], nz.inputs["Vector"])
    tear = math_("MULTIPLY", math_("SUBTRACT", nz.outputs["Fac"], 0.5), math_("ADD", 0.6, math_("MULTIPLY", hz, 1.6)))
    d2 = math_("ADD", d, tear)
    mask = node("ShaderNodeMapRange", **{"From Min": 1.0, "From Max": 0.45, "To Min": 0.0, "To Max": 1.0})
    mask.interpolation_type = "SMOOTHSTEP"
    L.new(d2, mask.inputs["Value"])
    temp = node("ShaderNodeMapRange", **{"From Min": 0.0, "From Max": 1.0, "To Min": 2100.0, "To Max": 1250.0})
    L.new(hz, temp.inputs["Value"])
    bb = nt.nodes.new("ShaderNodeBlackbody")
    L.new(temp.outputs["Result"], bb.inputs["Temperature"])
    st = math_("MULTIPLY", mask.outputs["Result"], math_("MULTIPLY", math_("SUBTRACT", 1.15, hz), strength))
    em = nt.nodes.new("ShaderNodeEmission")
    L.new(bb.outputs[0], em.inputs["Color"])
    L.new(st, em.inputs["Strength"])
    L.new(em.outputs[0], nt.nodes["Material Output"].inputs["Volume"])
    v, f = lathe([(0.0, 0.0), (radius * 1.25, 0.0), (radius * 1.25, h * 1.02), (0.0, h * 1.02)], seg=16)
    me = bpy.data.meshes.new(name)
    me.from_pydata(v.tolist() if hasattr(v, "tolist") else v, [], f)
    me.materials.append(m)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = tuple(float(c) for c in base)
    ob.rotation_euler = (0.0, 0.0, seed * 0.9)
    return ob


def sickle(g, peg_tip, deg, side=1.0):
    """An iron sickle hanging by its handle from a peg, the blade flat to the wall: a wooden handle
    of about 14 cm in line with the tang, then the blade curving out to one side (`side`, along the
    wall) in an open crescent, the edge on the inside, about 30 cm in all, as the iron sickles of
    the castros (RECONSTRUCTION of the exact shape). The blade is near-black worn iron with a bright
    honed edge, so it reads on the daub through the smoke."""
    a = math.radians(deg)
    t_hat = side * np.array([-math.sin(a), math.cos(a), 0.0])  # along the wall, away from the door
    n_hat = -np.array([math.cos(a), math.sin(a), 0.0])        # into the hut
    top = np.asarray(peg_tip) + np.array([0, 0, -0.02])
    hb = top + np.array([0, 0, -0.14])
    C.pole(g, "cut", top + [0, 0, 0.012], hb, 0.018, 8)                       # the handle
    C.pole(g, "wood_old", top + [0, 0, 0.006], top + [0, 0, 0.026], 0.020, 7)  # the knob it hangs by
    C.pole(g, "iron", hb + [0, 0, 0.012], hb + [0, 0, -0.012], 0.020, 8)       # the ferrule on the tang
    Rx, Ry = 0.13, 0.12
    th = np.linspace(0, 0.80 * math.pi, 28)
    V, F, E = [], [], []
    for k, tk in enumerate(th):
        u, v = Rx * (1 - math.cos(tk)), -Ry * math.sin(tk)
        dn = np.array([Rx - u, -v])          # the edge looks into the curve
        dn /= max(np.linalg.norm(dn), 1e-9)
        w = 0.008 + 0.034 * (1 - tk / th[-1]) ** 0.5 * min(1.0, 0.45 + tk * 2.0)
        back = hb + t_hat * u + np.array([0, 0, v])
        edge = back + t_hat * (dn[0] * w) + np.array([0, 0, dn[1] * w])
        hone = back + t_hat * (dn[0] * w * 0.72) + np.array([0, 0, dn[1] * w * 0.72])
        for sd in (-0.0016, 0.0016):
            V.append(back + n_hat * sd)
            V.append(edge + n_hat * (sd * 0.3))
        E.append(hone + n_hat * 0.0022)
        E.append(edge + n_hat * 0.0022)
    for k in range(len(th) - 1):
        b = 4 * k
        F += [[b, b + 1, b + 5, b + 4], [b + 2, b + 6, b + 7, b + 3],      # the two faces
              [b, b + 4, b + 6, b + 2], [b + 1, b + 3, b + 7, b + 5]]      # back and edge
    g.add("blade", np.array(V), F)
    EF = []
    for k in range(len(th) - 1):
        b = 2 * k
        EF += [[b, b + 1, b + 3, b + 2], [b + 2, b + 3, b + 1, b]]
    g.add("edge", np.array(E), EF)


def scene(args):
    import bpy

    import assets
    import build
    import creatures
    from ano1 import lathe, mat_daub, mat_fire, mat_wood
    from paleta import col
    from tipos import _types

    day = args.dia
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    if args.threads > 0:
        sc.render.threads_mode = "FIXED"
        sc.render.threads = args.threads
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 8
    sc.cycles.diffuse_bounces = 4
    sc.cycles.volume_bounces = 1
    sc.cycles.transparent_max_bounces = 8
    rx, ry = map(int, args.res.split("x"))
    sc.render.resolution_x, sc.render.resolution_y = rx, ry
    sc.view_settings.view_transform = "AgX"
    try:
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    sc.view_settings.exposure = args.exposure if args.exposure is not None else (2.0 if day else 2.7)

    mats = {"ground": build.mat_ground(), "granite": build.mat_granite(), "granite_q": build.mat_granite(),
            "daub": mat_daub(), "wood": mat_wood("wood_new", (0.20, 0.14, 0.08)),
            "wood_old": mat_wood("wood_old", (0.12, 0.085, 0.055)),
            "thatch": build.mat_simple("heather_base", (0.045, 0.037, 0.030), 0.95),
            "straw": build.mat_vertex_color("heather", 0.92),
            "litter": build.mat_vertex_color("litter", 0.95),
            "hide": build.mat_vertex_color("hide", 0.85), "wool": build.mat_vertex_color("wool", 0.95),
            "yarn": build.mat_simple("yarn", (0.30, 0.24, 0.16), 0.95),
            "floor": build.mat_vertex_color("floor", 0.9),
            "ash": build.mat_vertex_color("ash", 0.97),
            "pot": build.mat_simple("pot", (0.035, 0.03, 0.026), 0.55),
            "basket": mat_wood("basket", (0.20, 0.14, 0.07), 0.9),
            "logs": mat_wood("logs", (0.08, 0.065, 0.05), 0.9), "cut": mat_wood("cut", (0.42, 0.30, 0.17)),
            "iron": build.mat_simple("iron", (0.03, 0.028, 0.027), 0.45),
            "blade": build.mat_simple("blade", (0.018, 0.017, 0.016), 0.7),
            "edge": build.mat_simple("edge", (0.62, 0.60, 0.57), 0.28),
            "fire": mat_fire(), "ember": mat_fire(),
            "grass": build.mat_vertex_color("grassblade", 0.6)}
    mats["blade"].node_tree.nodes["Principled BSDF"].inputs["Metallic"].default_value = 0.3   # dark worn iron: a silhouette on the daub
    mats["edge"].node_tree.nodes["Principled BSDF"].inputs["Metallic"].default_value = 1.0    # the honed edge catches the door light
    em = mats["ember"].node_tree.nodes["Principled BSDF"]
    em.inputs["Emission Strength"].default_value = 0.3 if not day else 2.0   # banked: a dull red glow (AgX turns strong red to white; exposure 2.7)
    if not day:   # charred, not bright orange: lit from just above, an orange base colour read as white
        em.inputs["Base Color"].default_value = (0.025, 0.012, 0.008, 1)
    if day:   # small flames, orange, not white at the day exposure
        mats["fire"].node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 0.45
    em.inputs["Emission Color"].default_value = (1.0, 0.16 if not day else 0.28, 0.025 if not day else 0.05, 1)
    people_mats = [build.mat_vertex_color("skin", 0.55, sss=0.15), build.mat_vertex_color("cloth", 0.95),
                   build.mat_vertex_color("hair", 0.55), build.mat_vertex_color("metal", 0.4)]

    # Outside ground (seen through the door), flat, trodden by the door.
    n = 80
    xs = np.linspace(-40, 40, n + 1)
    X, Y = np.meshgrid(xs, xs)
    gv = np.stack([X.ravel(), Y.ravel(), np.full(X.size, -0.02)], 1)
    ob = build.new_mesh_object("ground", gv, build.grid_faces(n + 1, n + 1), mats=[mats["ground"]])
    door_p = P(R + 1.2, DOOR)
    trod = np.clip(1.0 - (np.hypot(X - door_p[0], Y - door_p[1]).ravel() - 1.4) / 2.6, 0, 1)
    a = ob.data.attributes.new("trodden", "FLOAT", "POINT")
    a.data.foreach_set("value", trod.astype(np.float32))

    g = C.Group("hut")
    C.wall(g, C.Group("sect"), H)
    ring_pts = [P(R - T / 2, d, H + 0.05) for d in np.linspace(0, 360, 49)]
    for p0, p1 in zip(ring_pts[:-1], ring_pts[1:]):
        C.pole(g, "wood", p0, p1, 0.065, 6)
    for d in np.linspace(0, 360, 16, endpoint=False):
        C.pole(g, "wood", P(R + 0.3, d, H - 0.12), P(0.12, d, H + PEAK - 0.15), 0.045, 6)
    # Two rings of withies tied across the rafters (they hold the heather).
    for zf, rr in ((0.35, 0.68), (0.65, 0.37)):
        pts = [P(rr * (R + 0.2), d, H + PEAK * zf - 0.12) for d in np.linspace(0, 360, 33)]
        for p0, p1 in zip(pts[:-1], pts[1:]):
            C.pole(g, "wood_old", p0, p1, 0.018, 5)

    # Floor: trodden clay, dark round the hearth.
    fr = R - T + 0.01
    fv, ff, fc = [[0, 0, 0.0]], [], [[0.12, 0.09, 0.06]]
    nr, na = 12, 64
    for i in range(1, nr + 1):
        for j in range(na):
            rr, aa = fr * i / nr, 2 * math.pi * j / na
            x, y = rr * math.cos(aa), rr * math.sin(aa)
            soot = np.clip(1 - (math.hypot(x - HEARTH[0], y - HEARTH[1]) - 0.5) / 0.7, 0, 1)
            base = np.array([0.19, 0.145, 0.10]) * (1 + 0.1 * math.sin(x * 9) * math.cos(y * 7))
            fv.append([x, y, 0.004 * math.sin(x * 5 + y * 3)])
            fc.append(base * (1 - 0.55 * soot))
    for j in range(na):
        ff.append([0, 1 + j, 1 + (j + 1) % na])
    for i in range(nr - 1):
        for j in range(na):
            a0, a1 = 1 + i * na + j, 1 + i * na + (j + 1) % na
            ff.append([a0, a0 + na, a1 + na, a1])
    g.add("floor", fv, ff, np.array(fc))

    # Hearth: stone ring; at night a low mound of grey ash with a few embers showing through;
    # by day a small fire. The pot stands on its three stones.
    hx, hy = HEARTH
    stone_pos, stone_rot, stone_scl = [], [], []
    for aa in np.linspace(0, 2 * math.pi, 13, endpoint=False):
        stone_pos.append([hx + 0.52 * math.cos(aa), hy + 0.52 * math.sin(aa), 0.02])
        stone_rot.append([RNG.normal(0, 0.15), RNG.normal(0, 0.15) + 0.2, aa])
        s_ = RNG.uniform(0.13, 0.18)
        stone_scl.append([s_ * 0.6, s_ * 0.9, s_ * 0.9])
    for aa in (0.3, 2.4, 4.4):
        stone_pos.append([hx + 0.30 * math.cos(aa), hy + 0.30 * math.sin(aa), 0.03])
        stone_rot.append([0, 0, aa])
        stone_scl.append([0.08, 0.08, 0.10])
    # The ash: a lumpy heap raked over the embers (higher at night, when it is banked), fine grey
    # with paler crusts and dark charcoal crumbs, and loose ash spilt towards the stones.
    arng = np.random.default_rng(5503)
    bumps = [(arng.uniform(-0.25, 0.25), arng.uniform(-0.25, 0.25), arng.uniform(0.05, 0.12), arng.uniform(-0.02, 0.03))
             for _ in range(14)]
    av, af, ac = [], [], []
    nr_, na_ = 26, 96
    peak = 0.075 if day else 0.11
    RA = 0.62                # the ash runs out between and past the stones, thinning to a dusting

    def rim(aa):             # ragged outline of the heap (radius of its body, not of the dusting)
        return 0.40 * (1 + 0.13 * math.sin(3 * aa + 1.1) + 0.07 * math.sin(7 * aa + 2.3) + 0.04 * math.sin(13 * aa))

    def ash_h(x, y):
        rr, aa = math.hypot(x, y), math.atan2(y, x)
        t = min(rr / rim(aa), 1.6)
        hgt = peak * max(0.0, 1 - t ** 1.6)
        for bx, by, br, bh in bumps:
            hgt += bh * math.exp(-((x - bx) ** 2 + (y - by) ** 2) / br ** 2) * max(0.0, 1 - t)
        hgt += 0.004 * math.sin(x * 61 + y * 37) * math.sin(y * 53 - x * 29) * max(0.0, 1 - t)
        return 0.006 + max(0.0, hgt)
    for i in range(nr_ + 1):
        for j in range(na_):
            rr, aa = RA * i / nr_, 2 * math.pi * j / na_
            x, y = rr * math.cos(aa), rr * math.sin(aa)
            t = rr / rim(aa)
            # the last ring goes just under the clay, so the edge of the ash has no step
            av.append([hx + x, hy + y, ash_h(x, y) if i < nr_ else -0.003])
            n1 = math.sin(x * 40 + 1.3) * math.sin(y * 35 + 0.4) + 0.6 * math.sin(x * 97 - y * 83)
            grey = 0.15 + 0.035 * n1 + (0.05 if n1 > 1.05 else 0.0)        # pale crust in places
            ashc = np.array([grey * 0.97, grey * 0.97, grey])              # cool grey against the clay
            # beyond the body of the heap the ash is a thin, patchy dusting over the trodden clay
            # (same colour as the floor there, from the floor's own formula)
            fx_, fy_ = hx + x, hy + y
            soot = np.clip(1 - (rr - 0.5) / 0.7, 0, 1)
            clay = np.array([0.19, 0.145, 0.10]) * (1 + 0.1 * math.sin(fx_ * 9) * math.cos(fy_ * 7)) * (1 - 0.55 * soot)
            cover = np.clip(1.5 - t + 0.25 * math.sin(x * 23 + 0.7) * math.sin(y * 19 - 0.3), 0, 1) ** 1.5
            if i == nr_:
                cover = 0.0
            ac.append(clay * (1 - cover) + ashc * cover)
    for i in range(nr_):
        for j in range(na_):
            q0, q1 = i * na_ + j, i * na_ + (j + 1) % na_
            af.append([q0, q1, q1 + na_, q0 + na_])
    g.add("ash", av, af, np.array(ac))

    for _ in range(70):      # charcoal bits (mostly near the middle, where the fire was) and ash lumps
        aa = arng.uniform(0, 6.28)
        coal = arng.uniform() < 0.6
        rr = (0.28 if coal else 0.40) * math.sqrt(arng.uniform())
        x, y = rr * math.cos(aa), rr * math.sin(aa)
        sz = arng.uniform(0.006, 0.016) if coal else arng.uniform(0.012, 0.03)
        colr = np.array([0.012, 0.011, 0.010]) if coal else np.array([0.145, 0.145, 0.15]) * arng.uniform(0.85, 1.1)
        C.ellipsoid(g, "ash", np.array([hx + x, hy + y, ash_h(x, y) + sz * 0.1]),
                    (sz, sz * arng.uniform(0.5, 0.9), sz * (0.5 if coal else 0.3)),
                    arng.uniform(0, 6.28), seg=4 if coal else 6, rings=2 if coal else 3,
                    cols=np.tile(colr, ((4 * 3) if coal else (6 * 4), 1)))
    if day:
        flames = [(-0.03, -0.04, 0.28, 0.08), (0.07, -0.09, 0.20, 0.06), (-0.10, 0.04, 0.17, 0.05),
                  (0.05, 0.07, 0.13, 0.04)]      # a small fire
        for k in range(4):
            aa = 0.6 + k * 1.5
            C.pole(g, "logs", (hx + 0.06 * math.cos(aa), hy + 0.06 * math.sin(aa), 0.09),
                   (hx + 0.42 * math.cos(aa), hy + 0.42 * math.sin(aa), 0.06), 0.035, 6)
    else:
        for k in range(9):   # embers: half buried in the ash, a dull glow
            aa, rr = RNG.uniform(0, 6.28), RNG.uniform(0.0, 0.16)
            C.ellipsoid(g, "ember", np.array([hx + rr * math.cos(aa), hy + rr * math.sin(aa),
                                              ash_h(rr * math.cos(aa), rr * math.sin(aa)) - 0.004]),
                        (0.028, 0.02, 0.014), RNG.uniform(0, 3), seg=6, rings=3)
        flames = []   # banked: the embers under the ash, a dull red glow and no flames (Iria, 17-12)
        for k in range(2):   # two billets pushed into the ash, for the morning
            aa = 1.0 + k * 2.7
            C.pole(g, "logs", (hx + 0.10 * math.cos(aa), hy + 0.10 * math.sin(aa), 0.07),
                   (hx + 0.55 * math.cos(aa), hy + 0.55 * math.sin(aa), 0.05), 0.04, 6)
    C.pot(g, "pot", np.array([hx + 0.30 * math.cos(2.4) + 0.12, hy + 0.30 * math.sin(2.4) + 0.05, 0.10]), 0.12, 7)

    # Beds on the floor along the back wall (Strabo: on the ground), heads to the wall.
    beds = [(DOOR + 140, 1.95, 0.85), (DOOR + 180, 1.95, 0.95), (DOOR + 222, 1.75, 0.80)]
    rng = np.random.default_rng(5502)
    bed_c = []
    for d, ln, wd in beds:
        c0 = P(R - T - 0.55, d)
        yaw = math.radians(d + 90)                       # lying along the wall
        litter_bed(g, c0, yaw, ln, wd, rng)
        bed_c.append((c0, yaw, ln))
    # Fleeces at the head end of two beds.
    for (c0, yaw, ln), colr in zip(bed_c[:2], ((0.30, 0.25, 0.18), (0.14, 0.10, 0.08))):
        p = c0 + np.array([math.cos(yaw), math.sin(yaw), 0]) * (ln * 0.32) + [0, 0, 0.05]
        C.ellipsoid(g, "hide", p, (0.30, 0.22, 0.04), yaw + 0.2, seg=16, rings=6,
                    cols=np.tile(np.array(colr), (16 * 7, 1)) * RNG.uniform(0.75, 1.15, (16 * 7, 1)), squash_top=0.7)

    # Along the wall on the right of the door: grain pots, a lidded basket, the quern.
    for k, (d, r_) in enumerate(((DOOR + 262, 0.22), (DOOR + 276, 0.19), (DOOR + 290, 0.21))):
        C.pot(g, "pot", P(R - T - 0.3, d, 0.0), r_, 11 + k, lid=(k == 1))
    v, f = lathe([(0.0, 0.0), (0.2, 0.0), (0.24, 0.22), (0.22, 0.42), (0.0, 0.46)], seg=16)
    g.add("basket", v + P(R - T - 0.32, DOOR + 304, 0.0), f)
    C.quern(g, P(1.2, DOOR + 60, 0.0), math.radians(DOOR + 60))
    # Wooden bowls by the hearth, the day's.
    for k, aa in enumerate((3.3, 3.6)):
        C.bowl(g, "wood_old", np.array([hx + 0.75 * math.cos(aa), hy + 0.75 * math.sin(aa), 0.0]), 0.08, 0.05, 40 + k)

    # Pegs on the posts by the door: the sickle, the satchel, the water skin and a spare sayo.
    def peg(d, z):
        p0, p1 = P(R - T + 0.02, d, z), P(R - T - 0.12, d, z + 0.03)
        C.pole(g, "wood_old", p0, p1, 0.015, 5)
        return p1
    pk = peg(DOOR + 28, 1.35)
    C.ellipsoid(g, "hide", pk + P(0.06, DOOR + 28 + 180, -0.16), (0.15, 0.06, 0.13), math.radians(DOOR + 28 + 90),
                cols=np.tile([0.20, 0.12, 0.065], (14 * 9, 1)))
    pk = peg(DOOR + 40, 1.30)
    C.ellipsoid(g, "hide", pk + P(0.08, DOOR + 40 + 180, -0.20), (0.11, 0.10, 0.19), math.radians(DOOR + 40),
                cols=np.tile([0.30, 0.25, 0.20], (14 * 9, 1)))
    # The iron sickle on a peg on the wall just beside the door post, out of the doorway, the blade
    # turned away from the door.
    d_s = DOOR - math.degrees(0.48 / R) - 7.0
    C.pole(g, "wood_old", P(R - T + 0.02, d_s, 1.42), P(R - T - 0.07, d_s, 1.45), 0.015, 5)
    sickle(g, P(R - T - 0.07, d_s, 1.45), d_s, side=-1.0)
    pk = peg(DOOR - 46, 1.45)
    sv, sf, scol = [], [], []
    nu, nv = 10, 12
    base_d = math.radians(DOOR - 46)
    for i in range(nu + 1):
        for j in range(nv + 1):
            u, vv = (i / nu - 0.5) * 0.55, j / nv * 1.05
            ang = base_d + u / (R - T - 0.08)
            rr = R - T - 0.08 - 0.05 * math.sin(i * 1.7) * (vv / 1.05)
            sv.append([rr * math.cos(ang), rr * math.sin(ang), pk[2] - vv + 0.02 * math.cos(i * 2.1) * vv])
            scol.append(np.array([0.06, 0.05, 0.045]) * (0.85 + 0.15 * math.sin(i * 2.3 + j)))
    for i in range(nu):
        for j in range(nv):
            q = i * (nv + 1) + j
            sf.append([q, q + nv + 1, q + nv + 2, q + 1])
            sf.append([q + 1, q + nv + 2, q + nv + 1, q])
    g.add("wool", sv, sf, np.array(scol))
    # A basket hanging from a rafter on a cord (food out of reach of mice).
    hang = P(1.25, DOOR + 22, H + 0.45)      # near the door, in the second view
    C.pole(g, "yarn", hang, hang - [0, 0, 0.55], 0.005, 4)
    v, f = lathe([(0.0, 0.0), (0.12, 0.0), (0.16, 0.12), (0.15, 0.24), (0.0, 0.26)], seg=14)
    g.add("basket", v + hang - [0, 0, 0.82], f)
    # The bundle of heather standing by the door, inside.
    heather_bundle(g, P(R - T - 0.25, DOOR + 78, 0.0), P(R - T + 0.2, DOOR + 78, 1.0), rng)

    obs = g.build(mats)
    for k, (fx, fy, fh, fr) in enumerate(flames):
        add_flame(f"flame{k}", (hx + fx, hy + fy, 0.07), fh, fr, (9.0 if day else 14.0), k + 1)
    roof_ob = build.roof_cone("roof", 0, 0, R, R, 0, H + 0.02, PEAK, mats["thatch"])
    thatch_coll = build.variant_collection("thatch", [lambda s=s: assets.heather_tuft(s) for s in range(700, 706)],
                                           [mats["straw"]])
    build.point_cloud("thatch_tufts", *build.thatch_cone(0, 0, R, R, 0, H + 0.02, PEAK, 911), thatch_coll)
    stone_coll = build.variant_collection("stone", [lambda k=k: (lambda v, f: (v, f, np.zeros(len(f), int),
                                                                                np.ones((len(v), 3))))(*assets.stone(100 + k))
                                                    for k in range(10)], [mats["granite"]])
    build.point_cloud("hearth_stones", stone_pos, stone_rot, stone_scl, RNG.integers(0, 10, len(stone_pos)), stone_coll)

    # People (tipos.py year-1 wardrobe).
    Ty = _types()
    buf = creatures.Buf()
    sayo_dark, sayo_brown = np.array(col("pardo oscuro")), np.array(col("pardo"))
    skins = [(0.42, 0.27, 0.19), (0.45, 0.30, 0.21), (0.50, 0.34, 0.25)]
    hairs = [(0.05, 0.035, 0.025), (0.03, 0.022, 0.018), (0.06, 0.04, 0.028)]
    sayo_grey = np.array(col("gris")) if True else None
    asleep = [(0, 1.62, sayo_dark, 0.12), (1, 1.30, sayo_grey, 0.22), (2, 1.15, sayo_brown, 0.28)]
    if day:
        asleep = []
    for bi, L, colr, curl in asleep:
        c0, yaw, ln = bed_c[bi]
        yw = yaw if bi != 1 else yaw + math.pi        # heads not all the same way
        start = c0 - np.array([math.cos(yw), math.sin(yw), 0]) * (L * 0.55) + [0, 0, 0.04]
        sleeper(buf, creatures, start, yw, L, colr, skins[bi], hairs[bi], rng, curl=curl)
    if day:
        # by day the sayos lie folded on the beds
        for c0, yaw, ln in bed_c:
            C.ellipsoid(g2 := C.Group("day"), "wool", c0 + [0, 0, 0.09], (0.30, 0.22, 0.06), yaw, seg=12, rings=5,
                        cols=np.tile(sayo_brown, (12 * 6, 1)), squash_top=0.6)
            obs += g2.build(mats)
    if asleep:
        v, f, mi, cc = buf.arrays()
        build.new_mesh_object("sleepers", v, f, mats=people_mats, mat_idx=mi, colors=cc)
    # Comea, crouched by the hearth: at night banking the embers, by day feeding the fire.
    # (Not in the door view: from there she and Burnus are only heads cut by the frame.)
    people_on = args.vista != 2
    import figura_sentada as FS
    # The same people as the menu portraits (retratos.py: face, hair, clothes), posed.
    if people_on:
        # (not in front of the heather bundle by the door, which read as hair round her head)
        spot = np.array([hx + 0.95 * math.cos(math.radians(DOOR + 95)), hy + 0.95 * math.sin(math.radians(DOOR + 95))])
        FS.place("comea", "crouch", (spot[0], spot[1], 0.0), math.atan2(hy - spot[1], hx - spot[0]))
    # Burnus sits on a log by the fire, awake (the night watch of §10.2), his sayo over his back.
    if (day or args.sentado) and people_on:
        ang2 = math.radians(DOOR + 238)
        spot2 = np.array([hx + 1.22 * math.cos(ang2), hy + 1.22 * math.sin(ang2)])
        root = FS.place("burnus", "sit", (spot2[0], spot2[1], 0.0), math.atan2(hy - spot2[1], hx - spot2[0]))
        seat = max(0.20, float(root["seat"]) if "seat" in root else 0.40)
        lg = C.Group("log")
        tng = np.array([-math.sin(ang2), math.cos(ang2), 0])
        back = -np.array([math.cos(ang2), math.sin(ang2), 0]) * -0.04     # a little behind the hips
        r_log = seat / 2
        sp3 = np.array([spot2[0], spot2[1], r_log]) + back
        C.pole(lg, "logs", sp3 - tng * 0.32, sp3 + tng * 0.30, r_log, 12)
        lg.build(mats)

    # Haze of smoke under the roof (no chimney: it seeps out through the heather).
    v, f = lathe([(0.0, 0.25), (R - T - 0.05, 0.25), (R - T - 0.05, H), (0.25, H + PEAK - 0.35), (0.0, H + PEAK - 0.3)],
                 seg=40)
    me = bpy.data.meshes.new("haze")
    me.from_pydata(v.tolist() if hasattr(v, "tolist") else v, [], f)
    me.materials.append(mat_haze(2.5 if not day else 1.2))
    hz_ob = bpy.data.objects.new("haze", me)
    sc.collection.objects.link(hz_ob)

    # Light: night, the glow of the embers (a weak warm light at the hearth for what the ember
    # meshes cannot carry) and a little moonlight through the door; day, the sun outside.
    if day:
        build.setup_world(args.sun_el, args.sun_az, 0.0)
        fire = bpy.data.lights.new("fire", "POINT")      # the small fire (the flames carry little)
        fire.energy = 30.0
        fire.color = (1.0, 0.55, 0.25)
        fire.shadow_soft_size = 0.2
        fo = bpy.data.objects.new("fire", fire)
        sc.collection.objects.link(fo)
        fo.location = (hx, hy, 0.30)
    else:
        w = bpy.data.worlds.new("night")
        sc.world = w
        w.use_nodes = True
        w.node_tree.nodes["Background"].inputs["Color"].default_value = (0.012, 0.016, 0.03, 1)
        w.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.6
        moon = bpy.data.lights.new("moon", "SUN")
        moon.energy = 0.05
        moon.color = (0.62, 0.72, 1.0)
        mo = bpy.data.objects.new("moon", moon)
        sc.collection.objects.link(mo)
        mo.rotation_euler = (math.radians(55), 0, math.radians(DOOR + 90 + 10))
        glow = bpy.data.lights.new("embers", "POINT")
        glow.energy = 15.0
        glow.color = (1.0, 0.34, 0.10)
        glow.shadow_soft_size = 0.35
        go = bpy.data.objects.new("embers", glow)
        sc.collection.objects.link(go)
        go.location = (hx, hy, 0.55)      # above the hearth stones (lower, it burnt the ash white), or the beds stay in their shadow

    cam = bpy.data.cameras.new("cam")
    cam.lens = args.lens
    cam.clip_start = 0.05
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = tuple(args.cam)
    build.look_at(co, tuple(args.target))
    sc.render.filepath = f"{args.out}-{'dia' if day else 'noche'}{'-puerta' if args.vista == 2 else ''}.png"
    t1 = time.time()
    bpy.ops.render.render(write_still=True)
    print("render", round(time.time() - t1, 1), "s")


CAPTION_NIGHT = [
    "Dato (Estrabón III 3, 7, que escribe desde Roma con noticias de otros): duermen en el suelo, sobre un lecho, envueltos en sus sayos.",
    "Dato (arqueología de los castros): hogar en el suelo; no hay chimeneas antes de Roma. RECONSTRUCCIÓN, todo lo demás: la cabaña",
    "de postes y barro con techo de brezo y lo que hay dentro; el lecho de helecho y brezo (el primer año no hay paja guardada); las brasas",
    "tapadas con ceniza para la mañana (analogía etnográfica); el humo que se queda bajo el tejado y sale entre el brezo;",
    "quién duerme dónde; las vasijas, el molino de vaivén y el haz de brezo junto a la pared; la ropa y la gente.",
]
CAPTION_DAY = [
    "Dato (Estrabón III 3, 7, que escribe desde Roma con noticias de otros): duermen en el suelo, sobre un lecho, envueltos en sus sayos.",
    "Dato (arqueología de los castros): hogar en el suelo; no hay chimeneas antes de Roma. RECONSTRUCCIÓN, todo lo demás: la cabaña",
    "de postes y barro con techo de brezo y lo que hay dentro; el lecho de helecho y brezo con los sayos doblados; el fuego pequeño y el humo",
    "que se queda bajo el tejado y sale entre el brezo; las vasijas, el molino de vaivén y el haz de brezo; quién hace qué; la ropa y la gente.",
]
CAPTION_DOOR = [
    "Dato (arqueología de los castros): no hay chimeneas antes de Roma (el humo sale por el techo); hay hierro en castros gallegos desde",
    "finales del s. VII a. C. (Torroso) y se generaliza en los ss. V–IV a. C. RECONSTRUCCIÓN, todo lo demás: que la hoz sea de hierro; la cabaña",
    "de postes y barro con techo de brezo; dónde se guardan las cosas: la hoz (forma de la hoja), el zurrón, el odre y un sayo junto a la puerta,",
    "en clavijas de madera, sin clavos de hierro; el cesto colgado de un cabrio por los ratones, el haz de brezo y las vasijas; la luz de la puerta en el humo.",
]


def caption(args):
    from PIL import Image, ImageDraw, ImageFont
    img = Image.open(args.caption).convert("RGB")
    W, Hh = img.size
    s = W / 1920
    sans = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
    sans_sb = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"
    if args.vista == 2:
        title = "Castrolandín, año 1 (hacia el 300 a. C.): la puerta de la cabaña de la casa de Burnus, por dentro"
        body = CAPTION_DOOR
    elif args.dia:
        title, body = "Castrolandín, año 1 (hacia el 300 a. C.): de día en la cabaña de la casa de Burnus", CAPTION_DAY
    else:
        title, body = "Castrolandín, año 1 (hacia el 300 a. C.): de noche en la cabaña de la casa de Burnus", CAPTION_NIGHT
    lines = [(title, sans_sb, 26)] + [(t, sans, 21) for t in body]
    pad = int(22 * s)
    hbox = pad * 2 + int(sum(sz * 1.42 for _t, _f, sz in lines) * s)
    over = Image.new("RGBA", (W, hbox), (16, 14, 12, 200))
    out = img.copy()
    out.paste(over, (0, Hh - hbox), over)
    d = ImageDraw.Draw(out)
    y = Hh - hbox + pad
    for t, fnt, sz in lines:
        d.text((pad, y), t, font=ImageFont.truetype(fnt, int(sz * s)), fill=(236, 228, 214))
        y += int(sz * 1.42 * s)
    out.save(args.out, quality=90)
    print(args.out)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default="/tmp/noche")
    ap.add_argument("--res", default="800x450")
    ap.add_argument("--samples", type=int, default=16)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--exposure", type=float, default=None)
    ap.add_argument("--dia", action="store_true", help="the same view by day, light from the door")
    ap.add_argument("--vista", type=int, default=1, help="1: beds and hearth; 2: towards the door (pegs, basket)")
    ap.add_argument("--sentado", action="store_true", help="Burnus awake, sitting on a log by the fire")
    ap.add_argument("--sun-el", type=float, default=28.0)
    ap.add_argument("--sun-az", type=float, default=200.0)
    ap.add_argument("--lens", type=float, default=17.0)
    ap.add_argument("--cam", type=float, nargs=3, default=None)
    ap.add_argument("--target", type=float, nargs=3, default=None)
    ap.add_argument("--caption", default="", help="put the caption on this render and write --out")
    args = ap.parse_args(argv)
    if args.caption:
        caption(args)
        return
    # From the grain pots on the right of the door, at standing eye height bent a little: the
    # beds along the back wall on the left, the hearth in the middle, the one awake on the right.
    if args.vista == 2:
        # Second view: from the beds towards the door, for the pegs on the door posts (sickle,
        # satchel, water skin, a spare sayo), the basket hanging from a rafter and the bundle.
        args.cam = args.cam or list(P(0.95, DOOR + 175, 1.45))
        args.target = args.target or list(P(R - T - 0.3, DOOR - 8, 0.95))
        if args.lens == 17.0:
            args.lens = 26.0       # closer on the door and the pegs, so the sickle reads
    if args.cam is None:
        args.cam = list(P(1.75, DOOR + 292, 1.35))
    if args.target is None:
        args.target = list(P(1.25, DOOR + 170, -0.15))
    scene(args)


if __name__ == "__main__":
    main(sys.argv[1:])
