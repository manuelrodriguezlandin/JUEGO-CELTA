"""Background of the start menu (S1, docs/diseno/menus.md §3.1 and §15): the view from the croa
of Castrolandín to the south-south-east, with Alto do Castro smoking on its hill at about 840 m
and 27 m higher, in winter (the season of the player's calendar, P198: December, mist in the
valley). Same scene as ano1.py (year 1 of the founding) with three changes:

- winter plants: bare alder, ash and hazel; oaks bare with a few dry leaves; dead bracken;
  gorse in flower, heather and broom without flowers (Iria, menus-campanas-revision-iria.md §3
  point 5: oak wood opened by fields and pasture, gorse and broom scrub, alder and ash by the
  streams, hazel; no eucalyptus, pines, maize, vines, chestnut groves, field walls or hórreos);
- Alto do Castro in its phase 2 (ss. IV-III BC, docs/historia/castros/alto-do-castro.md): a
  croa of about 50 x 40 m on the top found in the MDT, round houses with thatched cones
  (number, size and walls are a reconstruction: the plans are not published in what we read),
  smoke from the roofs, the bank from west to south, and open ground with small fields round
  it instead of wood;
- low mist lying in the stream valley between the two hills.

Position of Alto do Castro: data/yacimientos.json gives UTM 29N (537000, 4719980), which
matches the summit of the MDT once moved from ED50 to ETRS89 (about -110 m E, -207 m N):
local (184, -823), 270 m, against 242.6 m at the centre of Castrolandín.

Usage:
  python inicio.py --lidar /tmp/castro-datos --res 800x450 --samples 12 --out /tmp/i.png
  python inicio.py --lidar /tmp/castro-datos --res 1920x1080 --samples 48 --threads 3 --out /tmp/i.png
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

ALTO = (178.0, -818.0)        # centre of the croa of Alto do Castro, local metres
ALTO_CROA = (25.0, 20.0)      # semi-axes of the 50 x 40 m croa
WRNG = np.random.default_rng(4401)
SMOKE_GLOW = 0.6   # emission per unit density of the far smoke (calibrated by eye)
FOG_GLOW = 0.6  # own stream for everything added here

TWIG = (0.085, 0.072, 0.072)
DRY_OAK = (0.20, 0.10, 0.035)


def _winter_crown(buf, rng, assets, centre, radius, count, brown_share, squash=0.8):
    """Bare crown: a haze of small dark twig sprays, with some dry leaves on the oaks."""
    pts = rng.normal(size=(count, 3))
    pts /= np.linalg.norm(pts, axis=1, keepdims=True)
    pts *= (rng.uniform(0, 1, (count, 1)) ** 0.4) * radius
    pts[:, 2] *= squash
    pts += centre
    for p in pts:
        n = rng.normal(size=3)
        n /= np.linalg.norm(n)
        a = np.array([1.0, 0, 0]) if abs(n[0]) < 0.9 else np.array([0, 1.0, 0])
        u = np.cross(n, a)
        u /= np.linalg.norm(u)
        w = np.cross(n, u)
        brown = rng.uniform() < brown_share
        s = (0.09 if brown else 0.15) * rng.uniform(0.6, 1.3)
        k = 5
        angs = np.linspace(0, 2 * math.pi, k, endpoint=False) + rng.uniform(0, 1)
        # Twig sprays are thin stars, dry leaves small round fans.
        rad = s * (rng.uniform(0.5, 1.1, k) if brown else np.where(np.arange(k) % 2, 0.15, 1.0) * rng.uniform(0.7, 1.2, k))
        rim = [p + (math.cos(a_) * u + math.sin(a_) * w) * r for a_, r in zip(angs, rad)]
        c = np.array(DRY_OAK if brown else TWIG) * rng.uniform(0.75, 1.25)
        buf.add([p] + rim, [[0, 1 + i, 1 + (i + 1) % k] for i in range(k)], 1, np.clip(c, 0, 1))


def winter_tree(seed, kind="oak", spring=False):
    """assets.tree in December: same trunk and branches, no green leaves."""
    import assets
    if kind == "hazel":
        return winter_hazel(seed)
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    if kind == "oak":
        height, trunk_r = rng.uniform(9, 14), rng.uniform(0.25, 0.38)
        n_main, spread, bark = rng.integers(5, 8), 0.75, (0.22, 0.20, 0.17)
    elif kind == "ash":
        height, trunk_r = rng.uniform(12, 17), rng.uniform(0.2, 0.3)
        n_main, spread, bark = rng.integers(5, 7), 0.5, (0.32, 0.31, 0.28)
    else:  # alder
        height, trunk_r = rng.uniform(7, 11), rng.uniform(0.15, 0.22)
        n_main, spread, bark = rng.integers(6, 9), 0.45, (0.20, 0.19, 0.17)
    split = height * rng.uniform(0.25, 0.38)  # lower fork than assets.tree: bare crowns read too high
    lean = rng.normal(0, 0.06, 2)
    top = np.array([lean[0] * split, lean[1] * split, split])
    assets._tube(buf, np.zeros(3) - [0, 0, 0.4], top, trunk_r * 1.15, trunk_r * 0.8, 8, 0, bark)
    ends = []
    for k in range(n_main):
        ang = 2 * math.pi * k / n_main + rng.uniform(-0.4, 0.4)
        out = spread * rng.uniform(0.6, 1.1)
        start = top + np.array([0, 0, rng.uniform(-0.3, 0.8)])
        d = np.array([math.cos(ang) * out, math.sin(ang) * out, 1.0])
        d /= np.linalg.norm(d)
        length = (height - split) * rng.uniform(0.55, 0.8)
        mid = start + d * length * 0.6
        assets._tube(buf, start, mid, trunk_r * 0.5, trunk_r * 0.3, 6, 0, bark)
        for _ in range(4):
            d2 = d + rng.normal(0, 0.5, 3)
            d2[2] = abs(d2[2]) * 0.8 + 0.2
            d2 /= np.linalg.norm(d2)
            end = mid + d2 * length * rng.uniform(0.35, 0.65)
            assets._tube(buf, mid, end, trunk_r * 0.22, trunk_r * 0.06, 5, 0, bark)
            ends.append(end)
    crown_r = (height - split) * (0.48 if kind == "oak" else 0.30)
    brown = 0.14 if kind == "oak" else 0.0
    for e in ends:
        _winter_crown(buf, rng, assets, e, crown_r * rng.uniform(0.7, 1.0), 110, brown, squash=1.0)
    # A rounded haze of fine twigs filling the crown, so bare trees do not read as flat-topped
    # umbrellas from afar.
    centre = top + np.array([0, 0, (height - split) * 0.5])
    _winter_crown(buf, rng, assets, centre, crown_r * 1.3, 900, brown * 0.5, squash=1.15)
    return buf.arrays()


def winter_hazel(seed):
    """Hazel stool in winter: bare grey-brown stems with pale yellow catkins (December-February)."""
    import assets
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    bark = (0.27, 0.22, 0.18)
    height = rng.uniform(4, 7)
    for _ in range(int(rng.integers(6, 10))):
        ang = rng.uniform(0, 2 * math.pi)
        tilt = rng.uniform(0.15, 0.5)
        base = np.array([*(rng.normal(0, 0.25, 2)), -0.2])
        d = np.array([math.cos(ang) * tilt, math.sin(ang) * tilt, 1.0])
        d /= np.linalg.norm(d)
        length = height * rng.uniform(0.7, 1.0)
        mid = base + d * length * 0.55
        end = base + (d + np.array([math.cos(ang), math.sin(ang), 0]) * 0.25) * length
        assets._tube(buf, base, mid, 0.06, 0.04, 5, 0, bark)
        assets._tube(buf, mid, end, 0.04, 0.015, 4, 0, bark)
        _winter_crown(buf, rng, assets, (mid + end) / 2 + [0, 0, 0.4], height * 0.28, 50, 0.0)
        for _k in range(14):  # catkins
            p = mid + (end - mid) * rng.uniform(0.2, 1.0) + rng.normal(0, 0.35, 3)
            c = np.array([0.42, 0.36, 0.12]) * rng.uniform(0.8, 1.1)
            buf.add([p, p + [0.01, 0, -0.06], p + [-0.01, 0, -0.06]], [[0, 1, 2]], 1, c)
    return buf.arrays()


def winter_shrub(seed, kind):
    """assets.shrub in December: dead russet bracken, heather without flowers, gorse in flower."""
    import assets
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    if kind == "gorse":
        r, h, n, leaf, col = rng.uniform(0.6, 1.1), rng.uniform(0.8, 1.5), 700, 0.06, (0.05, 0.09, 0.03)
    elif kind == "heather":
        r, h, n, leaf, col = rng.uniform(0.4, 0.7), rng.uniform(0.3, 0.5), 450, 0.04, (0.10, 0.075, 0.055)
    else:
        r, h, n, leaf, col = rng.uniform(0.5, 0.9), rng.uniform(0.4, 0.8), 260, 0.12, (0.26, 0.11, 0.04)
    pts = rng.normal(size=(n, 3))
    pts /= np.linalg.norm(pts, axis=1, keepdims=True)
    pts *= rng.uniform(0.3, 1.0, (n, 1)) ** 0.5
    pts[:, 2] = np.abs(pts[:, 2])
    pts *= [r, r, h]
    for p in pts:
        nrm = rng.normal(size=3)
        nrm /= np.linalg.norm(nrm)
        a = np.array([1.0, 0, 0]) if abs(nrm[0]) < 0.9 else np.array([0, 1.0, 0])
        u = np.cross(nrm, a)
        u /= np.linalg.norm(u)
        w = np.cross(nrm, u)
        s = leaf * rng.uniform(0.7, 1.4)
        c = np.array(col) * (1 + rng.uniform(-0.25, 0.25))
        if kind == "gorse" and rng.uniform() < 0.18:
            c = np.array([0.55, 0.42, 0.02])  # gorse flowers through the winter
        buf.add([p - u * s, p + w * s * 0.3, p + u * s, p - w * s * 0.3], [[0, 1, 2, 3]], 1, np.clip(c, 0, 1))
    return buf.arrays()


def winter_broom(seed):
    """ano1.broom without its flowers (xesta flowers April-June)."""
    import assets
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    h = rng.uniform(1.2, 2.0)
    for _ in range(26):
        a = rng.uniform(0, 2 * math.pi)
        lean = rng.uniform(0.1, 0.45)
        base = np.array([rng.normal(0, 0.12), rng.normal(0, 0.12), 0.0])
        tip = base + np.array([math.cos(a) * lean * h, math.sin(a) * lean * h, h * rng.uniform(0.7, 1.0)])
        assets._tube(buf, base, tip, 0.012, 0.004, 4, 1, np.array([0.035, 0.06, 0.02]))
        for t in np.linspace(0.3, 1.0, 14):
            p = base + (tip - base) * t + rng.normal(0, 0.035, 3)
            s = 0.02 * rng.uniform(0.6, 1.3)
            c = np.array([0.04, 0.07, 0.02]) * rng.uniform(0.8, 1.15)
            u = np.array([s, 0, 0])
            w = np.array([0, s * 0.6, s * 0.3])
            buf.add([p - u, p + w, p + u, p - w], [[0, 1, 2, 3]], 1, np.clip(c, 0, 1))
    return buf.arrays()


def mat_smoke_far(build, density):
    """ano1.mat_smoke for plumes seen from 800 m: broader, softer noise (the fine noise of the
    near hearth turns into a dotted comb at this distance), and a bluish wood-smoke grey."""
    import ano1
    m = ano1.mat_smoke(density)
    m.name = "smoke_far"
    m.cycles.volume_step_rate = 0.5
    nt = m.node_tree
    for nd in nt.nodes:
        if nd.type == "TEX_NOISE":
            nd.inputs["Scale"].default_value = 0.45
            nd.inputs["Detail"].default_value = 2.0
        if nd.type == "MAP_RANGE":
            nd.inputs["From Min"].default_value = 0.30
            nd.inputs["From Max"].default_value = 0.75
    lit_by_density(m, (0.55, 0.57, 0.62), SMOKE_GLOW)
    return m


def lit_by_density(m, colour, k):
    """Replace the scattering of a volume by emission proportional to its density (plus its
    absorption): without scattered light to sample there is no grain, and seen from far off in
    the diffuse light of a winter morning, smoke and mist glow about evenly anyway."""
    nt = m.node_tree
    vol = next(nd for nd in nt.nodes if nd.type == "PRINCIPLED_VOLUME")
    src = vol.inputs["Density"].links[0].from_socket
    vol.inputs["Color"].default_value = (0, 0, 0, 1)
    vol.inputs["Emission Color"].default_value = (*colour, 1)
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY"
    mul.inputs[1].default_value = k
    nt.links.new(src, mul.inputs[0])
    nt.links.new(mul.outputs[0], vol.inputs["Emission Strength"])


def winter_ground(bpy):
    """Greener winter pasture (Galicia is green in December) and fields in winter tones: brown
    ploughed or sown earth, the green haze of the autumn-sown cereal and pale stubble."""
    m = bpy.data.materials.get("ground")
    if m is None:
        return
    for nd in m.node_tree.nodes:
        if nd.type != "VALTORGB":
            continue
        els = nd.color_ramp.elements
        if len(els) == 2 and abs(els[0].color[0] - 0.040) < 1e-3:
            els[0].color = (0.026, 0.068, 0.018, 1)
            els[1].color = (0.050, 0.100, 0.026, 1)
        elif len(els) == 6:
            cols = [(0.12, 0.085, 0.055), (0.16, 0.11, 0.065), (0.07, 0.10, 0.03), (0.10, 0.075, 0.05),
                    (0.09, 0.115, 0.035), (0.24, 0.20, 0.12)]
            for e, c in zip(els, cols):
                e.color = (*c, 1)


def in_croa(x, y, grow=0.0):
    ax, ay = ALTO_CROA
    return ((x - ALTO[0]) / (ax + grow)) ** 2 + ((y - ALTO[1]) / (ay + grow)) ** 2 < 1.0


def add_alto(bpy, build, ano1, z_of, mats, smoke_density):
    """Round houses with thatch, smoke from the roofs and the bank from west to south."""
    houses = []
    tries = 0
    while len(houses) < 11 and tries < 2000:
        tries += 1
        x = ALTO[0] + WRNG.uniform(-ALTO_CROA[0], ALTO_CROA[0])
        y = ALTO[1] + WRNG.uniform(-ALTO_CROA[1], ALTO_CROA[1])
        r = WRNG.uniform(2.3, 3.0)
        if not in_croa(x, y, -r - 1.0):
            continue
        if any(math.hypot(x - hx, y - hy) < r + hr + 2.2 for hx, hy, hr in houses):
            continue
        houses.append((x, y, r))
    print("alto houses", len(houses))
    for k, (x, y, r) in enumerate(houses):
        zg = min(z_of(x + r * math.cos(a), y + r * math.sin(a)) for a in np.linspace(0, 6.28, 8))
        wall_h = WRNG.uniform(1.4, 1.8)
        v, f = ano1.cylinder((x, y, zg - 0.4), (x, y, zg + wall_h), r, r, 16)
        me = bpy.data.meshes.new(f"alto_wall_{k}")
        me.from_pydata(v.tolist(), [], [list(ff) for ff in f])
        me.materials.append(mats["wall"])
        ob = bpy.data.objects.new(f"alto_wall_{k}", me)
        bpy.context.scene.collection.objects.link(ob)
        build.roof_cone(f"alto_roof_{k}", x, y, r, r, 0, zg + wall_h, WRNG.uniform(2.6, 3.2), mats["thatch"], overhang=0.5)
        # Smoke seeps through the thatch of most houses (no chimneys); one volume per house.
        if WRNG.uniform() < 0.65:
            sm = bpy.data.meshes.new(f"alto_smoke_{k}")
            bx = np.array([[-3.0, -4.0, 0.0], [22.0, -4.0, 0.0], [22.0, 4.0, 0.0], [-3.0, 4.0, 0.0],
                           [-3.0, -4.0, 9], [22.0, -4.0, 9], [22.0, 4.0, 9], [-3.0, 4.0, 9]])
            sm.from_pydata(bx.tolist(), [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6],
                                             [3, 0, 4, 7]])
            sm.materials.append(mats["smoke"])
            so = bpy.data.objects.new(f"alto_smoke_{k}", sm)
            bpy.context.scene.collection.objects.link(so)
            s = WRNG.uniform(3.8, 5.0)
            so.scale = (s, s, s)
            so.location = (x, y, zg + wall_h + 1.2)
            so.rotation_euler = (0, 0, math.radians(200.0 + WRNG.normal(0, 8)))
    # Optional (--haze): under a winter inversion the smoke stops rising and spreads into a thin
    # layer over the village, a flat soft volume some 20 m above the roofs. Off by default: at
    # this distance it read as a band, not as smoke.
    if mats.get("haze") is not None:
        hz = bpy.data.meshes.new("alto_haze")
        bx = np.array([[-1, -1, 0], [1, -1, 0], [1, 1, 0], [-1, 1, 0], [-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]],
                      float)
        hz.from_pydata(bx.tolist(), [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6],
                                         [3, 0, 4, 7]])
        hz.materials.append(mats["haze"])
        ho = bpy.data.objects.new("alto_haze", hz)
        bpy.context.scene.collection.objects.link(ho)
        ho.location = (ALTO[0] + 60.0, ALTO[1] - 10.0, z_of(*ALTO) + 16.0)
        ho.scale = (120.0, 55.0, 18.0)
    # Earth bank from west to south (Cobas y Parcero 2006: 12): a low ridge just outside the croa.
    pts = []
    for a in np.linspace(math.radians(160), math.radians(300), 60):
        x = ALTO[0] + (ALTO_CROA[0] + 4.0) * math.cos(a)
        y = ALTO[1] + (ALTO_CROA[1] + 4.0) * math.sin(a)
        pts.append((x, y, z_of(x, y)))
    verts, faces = [], []
    prof = [(-4.0, -0.3), (-1.5, 1.6), (0.0, 2.2), (1.5, 1.6), (4.0, -0.3)]
    for i, (x, y, z) in enumerate(pts):
        a = math.atan2(y - ALTO[1], x - ALTO[0])
        for d, hgt in prof:
            verts.append((x + d * math.cos(a), y + d * math.sin(a), z + hgt))
        if i:
            b0, b1 = (i - 1) * len(prof), i * len(prof)
            for j in range(len(prof) - 1):
                faces.append([b0 + j, b0 + j + 1, b1 + j + 1, b1 + j])
    me = bpy.data.meshes.new("alto_bank")
    me.from_pydata(verts, [], faces)
    me.materials.append(mats["bank"])
    ob = bpy.data.objects.new("alto_bank", me)
    bpy.context.scene.collection.objects.link(ob)
    return houses


def clear_round_alto(bpy):
    """Open land round Alto do Castro (a century of fields and grazing): hide the trees and
    shrubs of the scatter within about 150 m of its croa, with a ragged edge, and those that
    fall on the croa itself."""
    for name in ("trees", "shrubs"):
        ob = bpy.data.objects.get(name)
        if ob is None:
            continue
        me = ob.data
        n = len(me.vertices)
        co = np.zeros(n * 3, np.float32)
        me.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3)
        dx, dy = co[:, 0] - ALTO[0], co[:, 1] - ALTO[1]
        ang = np.arctan2(dy, dx)
        edge = (150.0 if name == "trees" else 70.0) + 35.0 * np.sin(ang * 3 + 0.7) + 20.0 * np.sin(ang * 7 + 2.1)
        hide = np.hypot(dx, dy) < edge
        if name == "shrubs":  # gorse and broom keep to the field edges and the slopes
            hide &= WRNG.uniform(size=n) < 0.85
        scl = np.zeros(n * 3, np.float32)
        me.attributes["scl"].data.foreach_get("vector", scl)
        scl = scl.reshape(-1, 3)
        scl[hide] = 0.0
        me.attributes["scl"].data.foreach_set("vector", scl.ravel())
        print(name, "hidden round Alto do Castro", int(hide.sum()))


def clear_view(bpy, cam, target):
    """Oaks felled in the first months for the huts and the fire (reconstruction): thin the near
    wood on the slope below the croa in the direction of the view, out to about 220 m."""
    vx, vy = target[0] - cam[0], target[1] - cam[1]
    vn = math.hypot(vx, vy)
    vx, vy = vx / vn, vy / vn
    for name in ("near_oaks", "trees"):
        ob = bpy.data.objects.get(name)
        if ob is None:
            continue
        me = ob.data
        n = len(me.vertices)
        co = np.zeros(n * 3, np.float32)
        me.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3)
        dx, dy = co[:, 0] - cam[0], co[:, 1] - cam[1]
        along = dx * vx + dy * vy
        across = np.abs(-dx * vy + dy * vx)
        hide = (along > 0) & (along < 220) & (across < 25 + along * 0.35) & (WRNG.uniform(size=n) < 0.85)
        scl = np.zeros(n * 3, np.float32)
        me.attributes["scl"].data.foreach_get("vector", scl)
        scl = scl.reshape(-1, 3)
        scl[hide] = 0.0
        me.attributes["scl"].data.foreach_set("vector", scl.ravel())
        print(name, "felled in the view", int(hide.sum()))


def fields_round_alto(bpy):
    """Small fields (winter cereal sown in autumn, fallow) on the gentle ground round Alto do
    Castro: written into the 'field' attribute of the middle terrain tier."""
    ob = bpy.data.objects.get("terrain_1")
    if ob is None:
        return
    me = ob.data
    n = len(me.vertices)
    co = np.zeros(n * 3, np.float32)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    slope = np.zeros(n, np.float32)
    me.attributes["slope"].data.foreach_get("value", slope)
    field = np.zeros(n, np.float32)
    me.attributes["field"].data.foreach_get("value", field)
    key = np.zeros(n, np.float32)
    me.attributes["fieldkey"].data.foreach_get("value", key)
    seeds = np.stack([ALTO[0] + WRNG.uniform(-240, 240, 90), ALTO[1] + WRNG.uniform(-240, 240, 90)], 1)
    keep = WRNG.uniform(size=90) < 0.55
    d = ((co[:, None, :2] - seeds[None, :, :]) ** 2).sum(-1)
    idx = d.argmin(1)
    dist = np.hypot(co[:, 0] - ALTO[0], co[:, 1] - ALTO[1])
    m = (dist > 45) & (dist < 230) & (slope < 0.12) & keep[idx]
    field[m] = 1.0
    key[m] = ((idx[m] * 0.6180339) % 1.0)
    me.attributes["field"].data.foreach_set("value", field)
    me.attributes["fieldkey"].data.foreach_set("value", key)
    print("field vertices round Alto do Castro", int(m.sum()))


def mat_fog(build, density, colour=(0.85, 0.87, 0.9), radial=False):
    """Valley mist: dense at the bottom, fading out by its top (object Z from 0 to 1)."""
    m, nt, _b = build.mat_nodes("fog")
    nt.nodes.remove(nt.nodes["Principled BSDF"])
    out = nt.nodes["Material Output"]
    vol = nt.nodes.new("ShaderNodeVolumePrincipled")
    vol.inputs["Color"].default_value = (*colour, 1)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Generated"], sep.inputs[0])
    mr = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(sep.outputs[2], mr.inputs["Value"])
    if radial:  # bell in height: zero at the bottom and the top, full in the middle
        mr.interpolation_type = "SMOOTHSTEP"
        ab = nt.nodes.new("ShaderNodeMath")
        ab.operation = "ABSOLUTE"
        sb = nt.nodes.new("ShaderNodeMath")
        sb.operation = "SUBTRACT"
        sb.inputs[1].default_value = 0.5
        nt.links.new(sep.outputs[2], sb.inputs[0])
        nt.links.new(sb.outputs[0], ab.inputs[0])
        nt.links.remove(mr.inputs["Value"].links[0])
        nt.links.new(ab.outputs[0], mr.inputs["Value"])
        mr.inputs["From Min"].default_value = 0.5
        mr.inputs["From Max"].default_value = 0.0
    else:
        mr.inputs["From Min"].default_value = 1.0
        mr.inputs["From Max"].default_value = 0.35
    nz = build.noise(nt, 0.004, 3, 0.5, tc.outputs["Object"])
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY"
    nt.links.new(mr.outputs["Result"], mul.inputs[0])
    nt.links.new(nz.outputs["Fac"], mul.inputs[1])
    src = mul.outputs[0]
    if radial:  # soft round edge in plan (generated X, Y from 0 to 1)
        vm = nt.nodes.new("ShaderNodeVectorMath")
        vm.operation = "DISTANCE"
        vm.inputs[1].default_value = (0.5, 0.5, 0.0)
        cz = nt.nodes.new("ShaderNodeCombineXYZ")
        nt.links.new(sep.outputs[0], cz.inputs[0])
        nt.links.new(sep.outputs[1], cz.inputs[1])
        nt.links.new(cz.outputs[0], vm.inputs[0])
        rr = nt.nodes.new("ShaderNodeMapRange")
        nt.links.new(vm.outputs["Value"], rr.inputs["Value"])
        rr.inputs["From Min"].default_value = 0.5
        rr.inputs["From Max"].default_value = 0.1
        m3 = nt.nodes.new("ShaderNodeMath")
        m3.operation = "MULTIPLY"
        nt.links.new(src, m3.inputs[0])
        nt.links.new(rr.outputs["Result"], m3.inputs[1])
        src = m3.outputs[0]
    mul2 = nt.nodes.new("ShaderNodeMath")
    mul2.operation = "MULTIPLY"
    mul2.inputs[1].default_value = density
    nt.links.new(src, mul2.inputs[0])
    nt.links.new(mul2.outputs[0], vol.inputs["Density"])
    nt.links.new(vol.outputs[0], out.inputs["Volume"])
    return m


def main(argv):
    global SMOKE_GLOW, FOG_GLOW
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--res", default="800x450")
    ap.add_argument("--samples", type=int, default=12)
    ap.add_argument("--threads", type=int, default=0)
    ap.add_argument("--cam", type=float, nargs=3, default=[0.0, -12.0, 9.0])
    ap.add_argument("--target", type=float, nargs=3, default=[229.0, -810.0, 17.0])
    ap.add_argument("--lens", type=float, default=75.0)
    ap.add_argument("--sun-el", type=float, default=13.0)
    ap.add_argument("--sun-az", type=float, default=215.0)
    ap.add_argument("--exposure", type=float, default=-0.2)
    ap.add_argument("--fog-top", type=float, default=228.0, help="height of the top of the valley mist (m)")
    ap.add_argument("--fog", type=float, default=0.015)
    ap.add_argument("--alto-smoke", type=float, default=0.35)
    ap.add_argument("--haze", type=float, default=0.0, help="density of the smoke layer over Alto do Castro")
    ap.add_argument("--summer", action="store_true", help="keep the spring plants of ano1.py")
    ap.add_argument("--glow", type=float, nargs=2, default=[SMOKE_GLOW, FOG_GLOW], help="emission of smoke and mist")
    a = ap.parse_args(argv)

    import assets
    import build
    import ano1
    SMOKE_GLOW, FOG_GLOW = a.glow

    if not a.summer:
        assets.tree = winter_tree
        assets.hazel = winter_hazel
        assets.shrub = winter_shrub
        ano1.broom = winter_broom

    orig_mist = build.setup_mist

    def mist_and_more(start, depth, color):
        import bpy
        near, far = build._GRIDS

        def z_of(x, y):
            return float(build.terrain_height(near, far, np.array([x]), np.array([y]))[0])

        mats = {"wall": build.mat_simple("alto_wall", (0.16, 0.14, 0.12), 0.95),
                "thatch": build.mat_simple("alto_thatch", (0.20, 0.15, 0.08), 0.9),
                "bank": build.mat_simple("alto_bank", (0.06, 0.075, 0.03), 0.95),
                "smoke": mat_smoke_far(build, a.alto_smoke),
                "haze": mat_fog(build, a.haze, (0.62, 0.62, 0.64), radial=True) if a.haze > 0 else None}
        add_alto(bpy, build, ano1, z_of, mats, a.alto_smoke)
        clear_round_alto(bpy)
        clear_view(bpy, a.cam, a.target)
        if not a.summer:
            winter_ground(bpy)
        fields_round_alto(bpy)
        if a.fog > 0:
            fz0 = 150.0
            me = bpy.data.meshes.new("fog")
            L = 2600.0
            bx = [[-L, -L, 0], [L, -L, 0], [L, L, 0], [-L, L, 0], [-L, -L, 1], [L, -L, 1], [L, L, 1], [-L, L, 1]]
            me.from_pydata(bx, [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]])
            fm = mat_fog(build, a.fog)
            lit_by_density(fm, (0.80, 0.82, 0.86), FOG_GLOW)
            me.materials.append(fm)
            fo = bpy.data.objects.new("fog", me)
            bpy.context.scene.collection.objects.link(fo)
            fo.location = (0, -400, fz0)
            fo.scale = (1, 1, a.fog_top - fz0)
            fo.data.materials[0].cycles.volume_step_rate = 4.0  # coarse steps for the big mist box only
        # Winter air: more haze, colder colour.
        orig_mist(120.0, 2600.0, (0.66, 0.70, 0.76))

    build.setup_mist = mist_and_more
    args = ano1.argparse.Namespace(lidar=a.lidar, out=a.out, res=a.res, samples=a.samples, cam=a.cam,
                                   target=a.target, lens=a.lens, sun_el=a.sun_el, sun_az=a.sun_az,
                                   exposure=a.exposure, threads=a.threads, smoke=2.0, wind=200.0,
                                   caption=None, title="", check=False)
    ano1.scene(args)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
