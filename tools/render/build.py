"""Build and render the Castrolandín scene with Blender (bpy) and Cycles.

Usage: python build.py --lidar DIR --view aerial|ground|top --res 1920x1080 --samples 64 --out file.png
"""
import argparse
import math
import os
import sys
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402

import assets  # noqa: E402
import creatures  # noqa: E402
import geo  # noqa: E402
import planta  # noqa: E402

RNG = np.random.default_rng(20261214)


# ----------------------------------------------------------------------------- helpers
def new_mesh_object(name, verts, faces, coll=None, mats=None, mat_idx=None, colors=None, smooth=True):
    me = bpy.data.meshes.new(name)
    me.from_pydata(np.asarray(verts, float).tolist(), [], [list(map(int, f)) for f in faces])
    me.update()
    if mats:
        for m in mats:
            me.materials.append(m)
        if mat_idx is not None and len(me.polygons):
            me.polygons.foreach_set("material_index", np.asarray(mat_idx, np.int32))
    if colors is not None and len(colors):
        attr = me.color_attributes.new("col", "FLOAT_COLOR", "POINT")
        rgba = np.concatenate([np.asarray(colors, float), np.ones((len(colors), 1))], axis=1)
        attr.data.foreach_set("color", rgba.astype(np.float32).ravel())
    if smooth and len(me.polygons):
        me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
    ob = bpy.data.objects.new(name, me)
    (coll or bpy.context.scene.collection).objects.link(ob)
    return ob


def grid_faces(nx, ny):
    i = np.arange(nx - 1)
    j = np.arange(ny - 1)
    I, J = np.meshgrid(i, j)
    a = (J * nx + I).ravel()
    return np.stack([a, a + 1, a + nx + 1, a + nx], axis=1)


def point_cloud(name, pos, rot, scl, variant, coll_src):
    me = bpy.data.meshes.new(name)
    n = len(pos)
    me.vertices.add(n)
    me.vertices.foreach_set("co", np.asarray(pos, np.float32).ravel())
    for aname, data, kind in (("rot", rot, "FLOAT_VECTOR"), ("scl", scl, "FLOAT_VECTOR")):
        a = me.attributes.new(aname, kind, "POINT")
        a.data.foreach_set("vector", np.asarray(data, np.float32).ravel())
    a = me.attributes.new("variant", "INT", "POINT")
    a.data.foreach_set("value", np.asarray(variant, np.int32))
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    mod = ob.modifiers.new("inst", "NODES")
    mod.node_group = instancer_group(coll_src)
    return ob


_INST = {}


def instancer_group(coll):
    if coll.name in _INST:
        return _INST[coll.name]
    ng = bpy.data.node_groups.new("inst_" + coll.name, "GeometryNodeTree")
    ng.interface.new_socket("Geometry", in_out="INPUT", socket_type="NodeSocketGeometry")
    ng.interface.new_socket("Geometry", in_out="OUTPUT", socket_type="NodeSocketGeometry")
    N = ng.nodes
    gi = N.new("NodeGroupInput")
    go = N.new("NodeGroupOutput")
    ci = N.new("GeometryNodeCollectionInfo")
    ci.inputs["Collection"].default_value = coll
    ci.inputs["Separate Children"].default_value = True
    ci.inputs["Reset Children"].default_value = True
    iop = N.new("GeometryNodeInstanceOnPoints")
    iop.inputs["Pick Instance"].default_value = True

    def named(name, dtype):
        nd = N.new("GeometryNodeInputNamedAttribute")
        nd.data_type = dtype
        nd.inputs["Name"].default_value = name
        return nd.outputs["Attribute"]

    e2r = N.new("FunctionNodeEulerToRotation")
    L = ng.links
    L.new(gi.outputs[0], iop.inputs["Points"])
    L.new(ci.outputs["Instances"], iop.inputs["Instance"])
    L.new(named("variant", "INT"), iop.inputs["Instance Index"])
    L.new(named("rot", "FLOAT_VECTOR"), e2r.inputs[0])
    L.new(e2r.outputs[0], iop.inputs["Rotation"])
    L.new(named("scl", "FLOAT_VECTOR"), iop.inputs["Scale"])
    L.new(iop.outputs["Instances"], go.inputs[0])
    _INST[coll.name] = ng
    return ng


def variant_collection(name, builders, mats):
    coll = bpy.data.collections.new(name)
    for k, b in enumerate(builders):
        v, f, mi, col = b()
        new_mesh_object(f"{name}_{k:02d}", v, f, coll, mats, mi, col)
    return coll


# ----------------------------------------------------------------------------- materials
def mat_nodes(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    return m, nt, bsdf


def mat_vertex_color(name, rough=0.8, sss=0.0, mult=1.0, bump=0.0):
    m, nt, bsdf = mat_nodes(name)
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = "col"
    if mult != 1.0:
        mm = nt.nodes.new("ShaderNodeMix")
        mm.data_type = "RGBA"
        mm.blend_type = "MULTIPLY"
        mm.inputs["Factor"].default_value = 1.0
        mm.inputs[7].default_value = (mult, mult, mult, 1)
        nt.links.new(a.outputs["Color"], mm.inputs[6])
        nt.links.new(mm.outputs[2], bsdf.inputs["Base Color"])
    else:
        nt.links.new(a.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    if sss:
        bsdf.inputs["Subsurface Weight"].default_value = sss
    return m


def mat_simple(name, color, rough=0.8):
    m, nt, bsdf = mat_nodes(name)
    bsdf.inputs["Base Color"].default_value = (*color, 1)
    bsdf.inputs["Roughness"].default_value = rough
    return m


def noise(nt, scale, detail=6, rough=0.55, coord=None):
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = scale
    n.inputs["Detail"].default_value = detail
    n.inputs["Roughness"].default_value = rough
    if coord is not None:
        nt.links.new(coord, n.inputs["Vector"])
    return n


def ramp(nt, src, stops):
    r = nt.nodes.new("ShaderNodeValToRGB")
    el = r.color_ramp.elements
    el[0].position, el[0].color = stops[0][0], (*stops[0][1], 1)
    el[1].position, el[1].color = stops[-1][0], (*stops[-1][1], 1)
    for pos, c in stops[1:-1]:
        e = el.new(pos)
        e.color = (*c, 1)
    nt.links.new(src, r.inputs["Fac"])
    return r


def mix(nt, fac, a, b):
    m = nt.nodes.new("ShaderNodeMix")
    m.data_type = "RGBA"
    nt.links.new(fac, m.inputs["Factor"])
    if isinstance(a, tuple):
        m.inputs[6].default_value = (*a, 1)
    else:
        nt.links.new(a, m.inputs[6])
    if isinstance(b, tuple):
        m.inputs[7].default_value = (*b, 1)
    else:
        nt.links.new(b, m.inputs[7])
    return m.outputs[2]


def attr(nt, name):
    a = nt.nodes.new("ShaderNodeAttribute")
    a.attribute_type = "GEOMETRY"
    a.attribute_name = name
    return a.outputs["Fac"]


def mat_ground():
    m, nt, bsdf = mat_nodes("ground")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    obj = tc.outputs["Object"]
    big = noise(nt, 0.02, 4, 0.6, obj)
    mid = noise(nt, 0.25, 6, 0.6, obj)
    fine = noise(nt, 3.0, 8, 0.7, obj)
    grass_a = ramp(nt, big.outputs["Fac"], [(0.3, (0.040, 0.075, 0.018)), (0.7, (0.085, 0.115, 0.030))])
    grass = mix(nt, mid.outputs["Fac"], grass_a.outputs["Color"], (0.10, 0.11, 0.04))
    dirt_c = ramp(nt, fine.outputs["Fac"], [(0.3, (0.10, 0.075, 0.05)), (0.7, (0.16, 0.12, 0.08))])
    # trodden mask with noisy edge
    tr = nt.nodes.new("ShaderNodeMath")
    tr.operation = "MULTIPLY_ADD"
    nt.links.new(attr(nt, "trodden"), tr.inputs[0])
    tr.inputs[1].default_value = 1.4
    nt.links.new(mid.outputs["Fac"], tr.inputs[2])
    trc = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(tr.outputs[0], trc.inputs["Value"])
    trc.inputs["From Min"].default_value = 0.9
    trc.inputs["From Max"].default_value = 1.4
    c = mix(nt, trc.outputs["Result"], grass, dirt_c.outputs["Color"])
    # fields: per-plot colour from attribute 'field' (0 none, otherwise hue key)
    fk = attr(nt, "fieldkey")
    fcol = ramp(nt, fk, [(0.0, (0.20, 0.19, 0.07)), (0.3, (0.27, 0.22, 0.09)), (0.5, (0.09, 0.13, 0.03)),
                         (0.7, (0.13, 0.10, 0.06)), (0.85, (0.12, 0.16, 0.04)), (1.0, (0.30, 0.25, 0.11))])
    stripes = nt.nodes.new("ShaderNodeTexWave")
    stripes.inputs["Scale"].default_value = 1.2
    stripes.inputs["Distortion"].default_value = 2.0
    nt.links.new(obj, stripes.inputs["Vector"])
    fc2 = mix(nt, stripes.outputs["Fac"], fcol.outputs["Color"], (0.22, 0.19, 0.10))
    fm = nt.nodes.new("ShaderNodeMath")
    fm.operation = "MULTIPLY"
    nt.links.new(attr(nt, "field"), fm.inputs[0])
    fm.inputs[1].default_value = 0.85
    c = mix(nt, fm.outputs[0], c, fc2)
    # heath on steep slopes and forest floor
    hm = attr(nt, "heath")
    c = mix(nt, hm, c, (0.10, 0.08, 0.05))
    # burnt heath (monte quemado; only ano1.py writes 'burnt', elsewhere it reads 0): charred
    # ground, with the green of the regrowth coming through in patches
    rg = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(fine.outputs["Fac"], rg.inputs["Value"])
    rg.inputs["From Min"].default_value = 0.40
    rg.inputs["From Max"].default_value = 0.62
    rg.inputs["To Min"].default_value = 1.0
    rg.inputs["To Max"].default_value = 0.35
    bm = nt.nodes.new("ShaderNodeMath")
    bm.operation = "MULTIPLY"
    nt.links.new(attr(nt, "burnt"), bm.inputs[0])
    nt.links.new(rg.outputs["Result"], bm.inputs[1])
    c = mix(nt, bm.outputs[0], c, (0.032, 0.029, 0.026))
    # rock where very steep
    rk = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(attr(nt, "slope"), rk.inputs["Value"])
    rk.inputs["From Min"].default_value = 0.62
    rk.inputs["From Max"].default_value = 0.75
    c = mix(nt, rk.outputs["Result"], c, (0.30, 0.29, 0.26))
    nt.links.new(c, bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.95
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.35
    nt.links.new(fine.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def mat_granite():
    """Local rock of the hill: the 'migmatitic granitoid' of the MAGNA 152 sheet (IGME), a light grey
    two-mica granite of fine to medium grain with a faint flow banding and dark biotite-rich streaks
    (restitic schlieren), weathered with iron stains and lichen (docs/historia/castros/castrolandin.md §1.3)."""
    m, nt, bsdf = mat_nodes("granite")
    oi = nt.nodes.new("ShaderNodeObjectInfo")
    tc = nt.nodes.new("ShaderNodeTexCoord")

    def map_range(src, lo, hi, top=1.0):
        r = nt.nodes.new("ShaderNodeMapRange")
        nt.links.new(src, r.inputs["Value"])
        r.inputs["From Min"].default_value = lo
        r.inputs["From Max"].default_value = hi
        r.inputs["To Max"].default_value = top
        return r.outputs["Result"]

    # Banded coordinates: the flow fabric runs along local x.
    band = nt.nodes.new("ShaderNodeMapping")
    band.inputs["Scale"].default_value = (0.35, 2.4, 2.4)
    nt.links.new(tc.outputs["Object"], band.inputs["Vector"])

    # Each stone its own tone: grey, warm grey and iron-stained beige.
    base = ramp(nt, oi.outputs["Random"], [(0.0, (0.15, 0.145, 0.13)), (0.35, (0.21, 0.20, 0.18)),
                                           (0.7, (0.235, 0.21, 0.17)), (1.0, (0.18, 0.17, 0.15))])
    # Biotite specks (dark grains) over the light quartz-feldspar ground.
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.inputs["Scale"].default_value = 95
    nt.links.new(tc.outputs["Object"], vor.inputs["Vector"])
    biot = map_range(vor.outputs["Distance"], 0.16, 0.07)
    c = mix(nt, biot, base.outputs["Color"], (0.07, 0.07, 0.07))
    # Faint banding and darker schlieren along the fabric.
    nb = noise(nt, 2.2, 6, 0.6, band.outputs["Vector"])
    c = mix(nt, map_range(nb.outputs["Fac"], 0.40, 0.70, 0.25), c, (0.27, 0.26, 0.24))
    sch = map_range(nb.outputs["Fac"], 0.60, 0.66)
    c = mix(nt, sch, c, (0.17, 0.16, 0.15))
    # Weathering: iron-oxide stains, then crustose lichen, then grime.
    n_fe = noise(nt, 1.4, 4, 0.55, tc.outputs["Object"])
    c = mix(nt, map_range(n_fe.outputs["Fac"], 0.60, 0.74), c, (0.30, 0.22, 0.14))
    n_li = noise(nt, 2.5, 4, 0.6, tc.outputs["Object"])
    c = mix(nt, map_range(n_li.outputs["Fac"], 0.57, 0.63), c, (0.30, 0.31, 0.25))
    # Dark biofilm in broad patches, then fine grime.
    n_bf = noise(nt, 1.1, 3, 0.5, tc.outputs["Object"])
    c = mix(nt, map_range(n_bf.outputs["Fac"], 0.50, 0.72), c, (0.09, 0.09, 0.085))
    n1 = noise(nt, 9.0, 8, 0.7, tc.outputs["Object"])
    c = mix(nt, map_range(n1.outputs["Fac"], 0.45, 0.70), c, (0.13, 0.12, 0.11))
    nt.links.new(c, bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.88
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.6
    bump.inputs["Distance"].default_value = 0.02
    nt.links.new(n1.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def mat_thatch():
    m, nt, bsdf = mat_nodes("thatch")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])
    # Streaks running down the cone: use the angle around the axis as the stripe coordinate.
    at = nt.nodes.new("ShaderNodeMath")
    at.operation = "ARCTAN2"
    nt.links.new(sep.outputs[1], at.inputs[0])
    nt.links.new(sep.outputs[0], at.inputs[1])
    comb = nt.nodes.new("ShaderNodeCombineXYZ")
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY"
    nt.links.new(at.outputs[0], mul.inputs[0])
    mul.inputs[1].default_value = 140
    nt.links.new(mul.outputs[0], comb.inputs[0])
    m2 = nt.nodes.new("ShaderNodeMath")
    m2.operation = "MULTIPLY"
    nt.links.new(sep.outputs[2], m2.inputs[0])
    m2.inputs[1].default_value = 1.5
    nt.links.new(m2.outputs[0], comb.inputs[1])
    n = noise(nt, 1.0, 6, 0.6, comb.outputs[0])
    n.inputs["Scale"].default_value = 1.0
    # stretch: scale x (angle) strongly
    oi = nt.nodes.new("ShaderNodeObjectInfo")
    base = ramp(nt, n.outputs["Fac"], [(0.3, (0.10, 0.08, 0.05)), (0.5, (0.22, 0.17, 0.10)), (0.62, (0.30, 0.25, 0.15)), (0.8, (0.20, 0.18, 0.14))])
    age = ramp(nt, oi.outputs["Random"], [(0.0, (0.55, 0.55, 0.55)), (1.0, (1.0, 1.0, 1.0))])
    mm = nt.nodes.new("ShaderNodeMix")
    mm.data_type = "RGBA"
    mm.blend_type = "MULTIPLY"
    mm.inputs["Factor"].default_value = 1.0
    nt.links.new(base.outputs["Color"], mm.inputs[6])
    nt.links.new(age.outputs["Color"], mm.inputs[7])
    nt.links.new(mm.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.95
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 1.0
    bump.inputs["Distance"].default_value = 0.12
    fine = noise(nt, 40.0, 4, 0.7, comb.outputs[0])
    hsum = nt.nodes.new("ShaderNodeMath")
    hsum.operation = "ADD"
    nt.links.new(n.outputs["Fac"], hsum.inputs[0])
    nt.links.new(fine.outputs["Fac"], hsum.inputs[1])
    nt.links.new(hsum.outputs[0], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


# ----------------------------------------------------------------------------- terrain
RING_SUB = 8  # smoothed ring points per digitised segment


def _catmull_rom_closed(P, per_seg=RING_SUB):
    out = []
    n = len(P)
    for i in range(n):
        p0, p1, p2, p3 = P[(i - 1) % n], P[i], P[(i + 1) % n], P[(i + 2) % n]
        for t in np.linspace(0, 1, per_seg, endpoint=False):
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    return np.array(out)


_RING = None
_GRIDS = (None, None)  # (near, far) elevation grids, set in main()
_CLEAR = None  # (x, y, r): no trees or shrubs within r of the camera (valley view foreground)


def ring_local():
    """Edge of the croa as a smooth closed curve (the digitised points are its control points)."""
    global _RING
    if _RING is None:
        P = np.array([geo.ortho_px_to_local(px, py) for px, py in planta.RING])
        _RING = _catmull_rom_closed(P)
    return _RING


def poly_dist(px, py, poly, closed=True):
    """Unsigned distance from points to a polyline; also returns inside flag for closed polygons."""
    P = np.stack([px, py], axis=-1)
    d = np.full(px.shape, np.inf)
    segs = list(zip(poly, np.roll(poly, -1, axis=0))) if closed else list(zip(poly[:-1], poly[1:]))
    for a, b in segs:
        ab = b - a
        t = np.clip(((P - a) @ ab) / (ab @ ab), 0, 1)
        q = a + t[..., None] * ab
        d = np.minimum(d, np.linalg.norm(P - q, axis=-1))
    inside = None
    if closed:
        inside = np.zeros(px.shape, bool)
        x, y = px, py
        for (x1, y1), (x2, y2) in segs:
            cond = ((y1 > y) != (y2 > y)) & (x < (x2 - x1) * (y - y1) / (y2 - y1 + 1e-12) + x1)
            inside ^= cond
    return d, inside


def terrain_height(near, far, x, y):
    zn = near.sample(x, y)
    # Blend to the far grid outside the 5 m grid coverage.
    lat, lon = geo.to_geo(x, y)
    inside = (lat > 42.6195) & (lat < 42.6545) & (lon > -8.5765) & (lon < -8.5275)
    zf = far.sample(x, y)
    return np.where(inside, zn, zf)


def castro_mods(x, y, z):
    """Reconstruction of the earthworks: parapet bank along the ring and the eastern ditch."""
    ring = ring_local()
    d, inside = poly_dist(x, y, ring)
    # Parapet bank: +1.4 m crest just outside the croa edge, 7 m wide; none on the steep west
    # run, where the parapet "disappears" (Ayán coord. 2002: 51).
    west = ring[planta.NO_PARAPET_FROM * RING_SUB:planta.NO_PARAPET_TO * RING_SUB + 1]
    dw, _ = poly_dist(x, y, west, closed=False)
    keep = np.clip((dw - d) / 6.0, 0, 1)
    bank = 1.4 * np.exp(-((d - 1.5) / 3.2) ** 2) * np.where(inside & (d > 3), 0.0, 1.0) * keep
    z = z + bank
    # Eastern ditch: V section, 5 m wide, 2 m deep, 11 m outside the edge, along RING[4..9].
    seg = ring[planta.DITCH_FROM * RING_SUB:planta.DITCH_TO * RING_SUB + 1]
    seg = seg + np.array([10.0, 0.0])
    dd, _ = poly_dist(x, y, seg, closed=False)
    # Shallower over the last 9 m of each end, so the ditch closes instead of stopping square.
    to_end = np.minimum(np.hypot(x - seg[0, 0], y - seg[0, 1]), np.hypot(x - seg[-1, 0], y - seg[-1, 1]))
    taper = np.clip(to_end / 9.0, 0, 1) ** 0.7
    ditch = np.clip(1 - dd / 2.6, 0, 1) * 2.0 * taper * (~inside)
    z = z - ditch
    return z, d, inside


def build_terrain(near, far, mat):
    objs = []
    tiers = [  # half-size, spacing, push-down region half-size
        (130.0, 0.6, None),
        (900.0, 4.0, 126.0),
        (9000.0, 60.0, 880.0),
    ]
    for k, (half, step, hole) in enumerate(tiers):
        n = int(2 * half / step) + 1
        xs = np.linspace(-half, half, n)
        X, Y = np.meshgrid(xs, xs)
        Z = terrain_height(near, far, X, Y)
        if k < 2:
            Z, d, inside = castro_mods(X, Y, Z)
        else:
            d = np.full(X.shape, 1e9)
            inside = np.zeros(X.shape, bool)
        if hole is not None:
            Z = np.where((np.abs(X) < hole) & (np.abs(Y) < hole), Z - 2.5, Z)
        gy, gx = np.gradient(Z, step)
        slope = np.arctan(np.hypot(gx, gy)) / (math.pi / 2)
        dist = np.hypot(X, Y)
        # Masks
        # Inside the croa: worn ground around houses and along paths; short grazed grass elsewhere.
        hd = np.full(X.shape, np.inf)
        for (hpx, hpy, hdx, hdy, _r, _c) in planta.ROUND_HOUSES:
            hx, hy = geo.ortho_px_to_local(hpx, hpy)
            hd = np.minimum(hd, np.hypot(X - hx, Y - hy) - max(hdx, hdy) / 2)
        for poly in (planta.RECT_BUILDING,):
            pl = np.array([geo.ortho_px_to_local(*q) for q in poly])
            dd_, _ = poly_dist(X, Y, pl)
            hd = np.minimum(hd, dd_)
        wobble = np.sin(X * 0.9 + np.cos(Y * 0.7) * 2) * 0.8
        trodden = np.clip(1.0 - (hd + wobble) / 4.5, 0, 1) * 0.95 * inside
        g0 = np.array(geo.ortho_px_to_local(*planta.GATE))
        s_grp = np.array(geo.ortho_px_to_local(690, 800))
        n_grp = np.array(geo.ortho_px_to_local(620, 560))
        lane = np.array([g0, g0 + (s_grp - g0) * 0.5 + [3, 0], s_grp, (s_grp + n_grp) / 2 + [-4, 0], n_grp])
        ld, _ = poly_dist(X, Y, lane, closed=False)
        trodden = np.maximum(trodden, np.clip(1 - (ld + wobble * 0.5) / 1.8, 0, 1) * 0.9)
        trodden = np.maximum(trodden, inside * 0.12)
        # Paths: from the gate down the slope to the SE and towards the valley.
        gx0, gy0 = geo.ortho_px_to_local(*planta.GATE)
        path = np.array([[gx0, gy0], [gx0 + 12, gy0 - 20], [gx0 + 30, gy0 - 45], [gx0 + 60, gy0 - 70],
                         [gx0 + 110, gy0 - 95], [gx0 + 170, gy0 - 105]])
        pd, _ = poly_dist(X, Y, path, closed=False)
        trodden = np.maximum(trodden, np.clip(1 - pd / 1.6, 0, 1))
        # Fields: Voronoi plots on gentle slopes between 70 and 650 m.
        seeds = RNG.uniform(-700, 700, (900, 2))
        keep = RNG.uniform(size=900)
        from_ok = (dist > 70) & (dist < 650) & (slope < 0.11)
        flat = np.stack([X.ravel(), Y.ravel()], 1)
        best = np.full(len(flat), np.inf)
        idx = np.zeros(len(flat), int)
        for s in range(0, 900, 100):
            dd = ((flat[:, None, :] - seeds[None, s:s + 100, :]) ** 2).sum(-1)
            a = dd.argmin(1)
            v = dd[np.arange(len(flat)), a]
            better = v < best
            best[better] = v[better]
            idx[better] = a[better] + s
        plot_is_field = keep[idx].reshape(X.shape) < 0.38
        field = (from_ok & plot_is_field).astype(float)
        fieldkey = ((idx * 0.6180339) % 1.0).reshape(X.shape)
        heath = np.clip((slope - 0.25) * 3, 0, 1) * (dist > 60) * 0.7
        attrs = {"slope": slope, "trodden": trodden, "field": field, "fieldkey": fieldkey, "heath": heath}
        verts = np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1)
        faces = grid_faces(n, n)
        ob = new_mesh_object(f"terrain_{k}", verts, faces, mats=[mat], smooth=True)
        for name, arr in attrs.items():
            a = ob.data.attributes.new(name, "FLOAT", "POINT")
            a.data.foreach_set("value", arr.astype(np.float32).ravel())
        objs.append((ob, X, Y, Z, attrs, step))
        print(f"terrain tier {k}: {n}x{n}")
    return objs


# ----------------------------------------------------------------------------- walls & houses
def stones_along(path, closed, height, thickness, z_of, faces=(1, -1), course=0.24, gap_at=None, gap_w=0.0):
    """Instance data for dry-stone courses along a polyline (both faces)."""
    pos, rot, scl, var = [], [], [], []
    pts = np.asarray(path, float)
    if closed:
        pts = np.vstack([pts, pts[:1]])
    seglen = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    total = seglen.sum()
    cum = np.concatenate([[0], np.cumsum(seglen)])

    def at(s):
        i = min(np.searchsorted(cum, s, side="right") - 1, len(seglen) - 1)
        t = (s - cum[i]) / max(seglen[i], 1e-9)
        p = pts[i] + (pts[i + 1] - pts[i]) * t
        d = (pts[i + 1] - pts[i]) / max(seglen[i], 1e-9)
        return p, d

    # Courses of uneven height (rubble masonry of local stone, not ashlar).
    heights = []
    while sum(heights) < height - course * 0.5:
        heights.append(course * RNG.uniform(0.6, 1.45))
    heights[-1] = max(course * 0.5, heights[-1] - (sum(heights) - height))
    n_courses = len(heights)
    base = np.concatenate([[0.0], np.cumsum(heights)])
    for c in range(n_courses):
        s = RNG.uniform(0, 0.4)
        while s < total:
            L = RNG.uniform(0.25, 0.9) if RNG.uniform() < 0.8 else RNG.uniform(0.12, 0.24)
            mid = s + L / 2
            if gap_at is not None and abs(mid - gap_at) < gap_w / 2:
                s += L
                continue
            p, d = at(min(mid, total - 1e-6))
            nrm = np.array([-d[1], d[0]])
            for side in faces:
                off = nrm * side * (thickness / 2 - 0.12 + RNG.normal(0, 0.03))
                q = p + off
                zc = z_of(q[0], q[1]) + base[c] + heights[c] * 0.5 + RNG.normal(0, 0.02)
                h = heights[c] * RNG.uniform(0.78, 1.12)
                pos.append([q[0], q[1], zc])
                ang = math.atan2(d[1], d[0]) + RNG.normal(0, 0.09)
                rot.append([RNG.normal(0, 0.08), RNG.normal(0, 0.08), ang])
                scl.append([L * 0.97, RNG.uniform(0.24, 0.36), h])
                var.append(RNG.integers(0, 10))
                # Small wedge stones (calzos) in some of the joints.
                if RNG.uniform() < 0.35 and c + 1 < n_courses:
                    w = p + d * (L / 2) + nrm * side * (thickness / 2 - 0.10)
                    pos.append([w[0], w[1], z_of(w[0], w[1]) + base[c + 1] - RNG.uniform(0.0, 0.05)])
                    rot.append([RNG.normal(0, 0.3), RNG.normal(0, 0.3), RNG.uniform(0, math.pi)])
                    scl.append([RNG.uniform(0.07, 0.14), RNG.uniform(0.10, 0.16), RNG.uniform(0.05, 0.09)])
                    var.append(RNG.integers(0, 10))
            s += L + RNG.uniform(0.0, 0.04)
    # Coping stones on top.
    s = 0.0
    while s < total:
        L = RNG.uniform(0.4, 0.7)
        mid = s + L / 2
        if not (gap_at is not None and abs(mid - gap_at) < gap_w / 2):
            p, d = at(min(mid, total - 1e-6))
            pos.append([p[0], p[1], z_of(p[0], p[1]) + base[-1] + 0.06])
            rot.append([0, 0, math.atan2(d[1], d[0]) + RNG.normal(0, 0.15)])
            scl.append([L, thickness * RNG.uniform(0.5, 0.8), 0.16])
            var.append(RNG.integers(0, 10))
        s += L
    return pos, rot, scl, var


def wall_core(name, path, closed, height, thickness, z_of, mat, gap_at=None, gap_w=0.0):
    """Earth-and-rubble core so that gaps between stones look dark, not see-through."""
    pts = np.asarray(path, float)
    if closed:
        pts = np.vstack([pts, pts[:1]])
    # resample
    seglen = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    cum = np.concatenate([[0], np.cumsum(seglen)])
    total = cum[-1]
    ss = np.arange(0, total, 0.3)
    verts, faces = [], []
    prev = None
    for s in ss:
        if gap_at is not None and abs(s - gap_at) < gap_w / 2:
            prev = None
            continue
        i = min(np.searchsorted(cum, s, side="right") - 1, len(seglen) - 1)
        t = (s - cum[i]) / max(seglen[i], 1e-9)
        p = pts[i] + (pts[i + 1] - pts[i]) * t
        d = (pts[i + 1] - pts[i]) / max(seglen[i], 1e-9)
        nrm = np.array([-d[1], d[0]]) * (thickness / 2 - 0.2)
        z0 = z_of(p[0], p[1]) - 0.3
        base = len(verts)
        for q, zz in ((p + nrm, z0), (p + nrm, z0 + height), (p - nrm, z0 + height), (p - nrm, z0)):
            verts.append([q[0], q[1], zz])
        if prev is not None:
            for a in range(4):
                b = (a + 1) % 4
                faces.append([prev + a, prev + b, base + b, base + a])
        prev = base
    if faces:
        new_mesh_object(name, verts, faces, mats=[mat], smooth=False)


def circle_path(cx, cy, rx, ry, rot_deg=0.0, n=64, a0=0.0, a1=360.0):
    angs = np.radians(np.linspace(a0, a1, n, endpoint=(a1 - a0) < 360))
    pts = np.stack([rx * np.cos(angs), ry * np.sin(angs)], 1)
    c, s = math.cos(math.radians(rot_deg)), math.sin(math.radians(rot_deg))
    pts = pts @ np.array([[c, s], [-s, c]])
    return pts + [cx, cy]


def roof_cone(name, cx, cy, rx, ry, rot_deg, z_eave, height, mat, overhang=0.45):
    seg, rings = 48, 10
    verts, faces = [], []
    c, s = math.cos(math.radians(rot_deg)), math.sin(math.radians(rot_deg))
    for i in range(rings + 1):
        t = i / rings
        for j in range(seg):
            a = 2 * math.pi * j / seg
            rr = (1 - t) + 0.018 * ((t * 11) % 1.0)
            px = (rx + overhang) * rr * math.cos(a)
            py = (ry + overhang) * rr * math.sin(a)
            jitter = 0.04 * math.sin(a * 7 + i) * (1 - t)
            z = z_eave + height * t - 0.25 * (1 - t) ** 3 + jitter
            verts.append([cx + px * c - py * s, cy + px * s + py * c, z])
    for i in range(rings):
        for j in range(seg):
            faces.append([i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j])
    # thickness at the eave
    base = len(verts)
    for j in range(seg):
        v = np.array(verts[j])
        verts.append([v[0], v[1], v[2] - 0.28])
    for j in range(seg):
        faces.append([base + j, base + (j + 1) % seg, (j + 1) % seg, j])
    ob = new_mesh_object(name, verts, faces, mats=[mat])
    return ob



def _cone_point(cx, cy, rx, ry, c, s, z_eave, height, overhang, t, a):
    rr = 1 - t
    px = (rx + overhang) * rr * np.cos(a)
    py = (ry + overhang) * rr * np.sin(a)
    z = z_eave + height * t - 0.25 * (1 - t) ** 3
    return np.stack([cx + px * c - py * s, cy + px * s + py * c, z * np.ones_like(px)], axis=-1)


def _tuft_frame(d, rng, n):
    yaw = np.arctan2(d[:, 1], d[:, 0])
    pitch = np.arcsin(np.clip(-d[:, 2], -1, 1))
    roll = rng.normal(0, 0.08, n)
    return np.stack([roll, pitch, yaw], axis=1)


def thatch_cone(cx, cy, rx, ry, rot_deg, z_eave, height, seed, overhang=0.45, row=0.19, step=0.075):
    """Tufts covering a conical roof in courses, butts facing down the slope."""
    rng = np.random.default_rng(seed)
    c, s = math.cos(math.radians(rot_deg)), math.sin(math.radians(rot_deg))
    R = max(rx, ry) + overhang
    slant = math.hypot(R, height)
    pos, rot = [], []
    # first course: roots 0.28 m above the eave so the butts hang past it
    t = 0.28 / slant
    k = 0
    while t < 0.9:
        circ = 2 * math.pi * (0.5 * (rx + ry) + overhang) * (1 - t)
        n = max(8, int(circ / step))
        a = (np.arange(n) + 0.5 * (k % 2)) * 2 * math.pi / n + rng.normal(0, 0.25 / n, n)
        tt = np.full(n, t) + rng.normal(0, 0.012, n)
        P = _cone_point(cx, cy, rx, ry, c, s, z_eave, height, overhang, tt, a)
        Q = _cone_point(cx, cy, rx, ry, c, s, z_eave, height, overhang, tt - 0.01, a)
        d = Q - P
        d /= np.linalg.norm(d, axis=1, keepdims=True)
        pos.append(P + np.array([0, 0, 0.03]))
        rot.append(_tuft_frame(d, rng, n))
        t += row / slant
        k += 1
    pos = np.concatenate(pos)
    rot = np.concatenate(rot)
    scl = np.stack([rng.uniform(0.85, 1.15, len(pos)), rng.uniform(0.9, 1.3, len(pos)), np.ones(len(pos))], axis=1)
    return pos, rot, scl, rng.integers(0, 6, len(pos))


def thatch_planes(polys, seed, row=0.19, step=0.075):
    """Tufts covering planar roof faces (hip roof)."""
    rng = np.random.default_rng(seed)
    pos, rot = [], []
    for poly in polys:
        P = np.asarray(poly, float)
        nrm = np.cross(P[1] - P[0], P[2] - P[0])
        nrm /= np.linalg.norm(nrm)
        if nrm[2] < 0:
            nrm = -nrm
        d = np.array([0, 0, -1.0]) - nrm * (-nrm[2])
        d /= np.linalg.norm(d)
        u = np.cross(nrm, d)
        top = P[np.argmax(P[:, 2])]
        U = (P - top) @ u
        S = (P - top) @ d
        s_max = S.max()
        uu, ss = np.meshgrid(np.arange(U.min(), U.max(), step), np.arange(-0.0, s_max - 0.28 + 1e-6, row))
        ss = ss + (np.arange(ss.shape[1]) * 0 + 0)  # rows
        uu = uu + (np.arange(uu.shape[0])[:, None] % 2) * step * 0.5
        uu, ss = uu.ravel(), ss.ravel()
        # point in polygon (2D, face coordinates)
        poly2 = np.stack([U, S], axis=1)
        inside = np.zeros(len(uu), bool)
        j = len(poly2) - 1
        for i in range(len(poly2)):
            xi, yi = poly2[i]
            xj, yj = poly2[j]
            cond = ((yi > ss) != (yj > ss)) & (uu < (xj - xi) * (ss - yi) / (yj - yi + 1e-12) + xi)
            inside ^= cond
            j = i
        uu, ss = uu[inside], ss[inside]
        # roots sit one row length above the butt line so the eave course overhangs
        Pts = top + np.outer(uu, u) + np.outer(ss, d)
        pos.append(Pts + nrm * 0.03)
        rot.append(_tuft_frame(np.tile(d, (len(Pts), 1)), rng, len(Pts)))
    pos = np.concatenate(pos)
    rot = np.concatenate(rot)
    scl = np.stack([rng.uniform(0.85, 1.15, len(pos)), rng.uniform(0.9, 1.3, len(pos)), np.ones(len(pos))], axis=1)
    return pos, rot, scl, rng.integers(0, 6, len(pos))


def hip_geometry(corners, z_eave, height, overhang=0.5):
    c = np.mean(corners, axis=0)
    P = np.asarray(corners, float)
    # axis along the long side
    e0 = P[1] - P[0]
    e1 = P[3] - P[0]
    long_axis = e1 if np.linalg.norm(e1) > np.linalg.norm(e0) else e0
    la = long_axis / np.linalg.norm(long_axis)
    ridge_half = 0.3 * np.linalg.norm(long_axis)
    r0 = c - la * ridge_half
    r1 = c + la * ridge_half
    eave = [c + (p - c) * (1 + overhang / np.linalg.norm(p - c)) for p in P]
    verts = [[*e, z_eave] for e in eave] + [[*r0, z_eave + height], [*r1, z_eave + height]]

    def nearest_ridge(p):
        return 4 if np.linalg.norm(p - r0) < np.linalg.norm(p - r1) else 5
    faces = []
    for i in range(4):
        j = (i + 1) % 4
        a, b = nearest_ridge(P[i]), nearest_ridge(P[j])
        if a == b:
            faces.append([i, j, a])
        else:
            faces.append([i, j, b, a])
    return verts, faces



def roof_hip(name, corners, z_eave, height, mat, overhang=0.5):
    verts, faces = hip_geometry(corners, z_eave, height, overhang)
    return new_mesh_object(name, verts, faces, mats=[mat], smooth=False)


def build_castro(z_of, mats, stone_coll, thatch_coll=None):
    pos, rot, scl, var = [], [], [], []
    th = [[], [], [], []]

    def add(data):
        for lst, d in zip((pos, rot, scl, var), data):
            lst.extend(d)

    ring = ring_local()
    # Enclosure wall with a 3 m gate.
    gx, gy = geo.ortho_px_to_local(*planta.GATE)
    ringc = np.vstack([ring, ring[:1]])
    seglen = np.linalg.norm(np.diff(ringc, axis=0), axis=1)
    cum = np.concatenate([[0], np.cumsum(seglen)])
    # arc-length position of the gate
    best, gate_s = 1e9, 0.0
    for i in range(len(seglen)):
        a, b = ringc[i], ringc[i + 1]
        t = np.clip(np.dot([gx, gy] - a, b - a) / np.dot(b - a, b - a), 0, 1)
        q = a + (b - a) * t
        dd = np.linalg.norm(q - [gx, gy])
        if dd < best:
            best, gate_s = dd, cum[i] + t * seglen[i]
    # Stone wall on the parapet: only in popular sources [SIN VERIFICAR]; height and thickness
    # have no published analogue (reconstruction).
    add(stones_along(ring, True, 1.7, 1.4, z_of, gap_at=gate_s, gap_w=3.0))
    wall_core("enclosure_core", ring, True, 1.6, 1.4, z_of, mats["earth"], gap_at=gate_s, gap_w=3.0)
    print("enclosure perimeter m", round(cum[-1], 1))

    houses = []
    for k, (px, py, dx, dy, rdeg, cert) in enumerate(planta.ROUND_HOUSES):
        cx, cy = geo.ortho_px_to_local(px, py)
        rx, ry = dx / 2, dy / 2
        # Door facing roughly SE (towards the open area); gap of 0.9 m
        circ = circle_path(cx, cy, rx - 0.25, ry - 0.25, rdeg, n=72)
        L = np.linalg.norm(np.diff(np.vstack([circ, circ[:1]]), axis=0), axis=1).sum()
        door_s = L * (planta.DOORS.get(k, 300.0) / 360.0)  # default ~ -60 deg from east (SE)
        zg = float(np.min([z_of(*p) for p in circ]))

        def zf(x, y, zg=zg):
            return zg
        add(stones_along(circ, True, 1.9, 0.55, zf, gap_at=door_s, gap_w=0.95))
        wall_core(f"house_core_{k}", circ, True, 1.9, 0.55, zf, mats["earth"], gap_at=door_s, gap_w=0.95)
        roof_cone(f"roof_{k}", cx, cy, rx, ry, rdeg, zg + 1.95, max(dx, dy) * 0.72, mats["thatch"])
        for lst, d in zip(th, thatch_cone(cx, cy, rx, ry, rdeg, zg + 1.95, max(dx, dy) * 0.72, 500 + k)):
            lst.append(d)
        houses.append((cx, cy, rx, ry, zg))
    # Atrium of the big south house
    at = planta.ATRIUM
    acx, acy = geo.ortho_px_to_local(*at["centre"])
    arc = circle_path(acx, acy, at["rx_m"], at["ry_m"], 0, n=40, a0=at["from_deg"], a1=at["to_deg"])
    zg_a = float(np.min([z_of(*p) for p in arc]))
    add(stones_along(arc, False, 1.1, 0.5, lambda x, y: zg_a))
    # Rectangular building
    rect = np.array([geo.ortho_px_to_local(*p) for p in planta.RECT_BUILDING])
    zr = float(np.min([z_of(*p) for p in rect]))
    e = np.vstack([rect, rect[:1]])
    perim = np.linalg.norm(np.diff(e, axis=0), axis=1).sum()
    add(stones_along(rect, True, 1.9, 0.6, lambda x, y: zr, gap_at=perim * 0.62, gap_w=1.0))
    wall_core("rect_core", rect, True, 1.9, 0.6, lambda x, y: zr, mats["earth"], gap_at=perim * 0.62, gap_w=1.0)
    roof_hip("roof_rect", rect, zr + 1.95, 2.6, mats["thatch"])
    hv, hf = hip_geometry(rect, zr + 1.95, 2.6)
    for lst, d in zip(th, thatch_planes([[hv[i] for i in f] for f in hf], 600)):
        lst.append(d)
    room = np.array([geo.ortho_px_to_local(*p) for p in planta.RECT_ROOM])
    zrm = float(np.min([z_of(*p) for p in room]))
    add(stones_along(room, True, 1.0, 0.5, lambda x, y: zrm))
    for wl in planta.LOW_WALLS:
        pl = np.array([geo.ortho_px_to_local(*p) for p in wl])
        zl = float(np.min([z_of(*p) for p in pl]))
        add(stones_along(pl, False, 1.0, 0.5, lambda x, y, zl=zl: zl))
    point_cloud("stones", pos, rot, scl, var, stone_coll)
    if thatch_coll is not None:
        point_cloud("thatch", *[np.concatenate(x) for x in th], thatch_coll)
        print("thatch tufts", sum(len(x) for x in th[0]))
    print("stones", len(pos))
    return houses, ring


# ----------------------------------------------------------------------------- scatter
def scatter_vegetation(tiers, houses, ring, colls):
    ob0, X0, Y0, Z0, A0, s0 = tiers[0]
    ob1, X1, Y1, Z1, A1, s1 = tiers[1]
    ob2, X2, Y2, Z2, A2, s2 = tiers[2]

    def sample(tier, xs, ys):
        ob, X, Y, Z, A, step = tier
        half = X[0, -1]
        n = X.shape[0]
        c = np.clip(((xs + half) / step).astype(int), 0, n - 1)
        r = np.clip(((ys + half) / step).astype(int), 0, n - 1)
        return Z[r, c], {k: v[r, c] for k, v in A.items()}

    def tier_for(xs, ys):
        return np.where((np.abs(xs) < 128) & (np.abs(ys) < 128), 0, np.where((np.abs(xs) < 880) & (np.abs(ys) < 880), 1, 2))

    # Trees: jittered grid, 8 m, out to 2.6 km.
    sp = 8.0
    g = np.arange(-2600, 2600, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    dist = np.hypot(xs, ys)
    zs = np.zeros_like(xs)
    slope = np.zeros_like(xs)
    field = np.zeros_like(xs)
    trod = np.zeros_like(xs)
    tf = tier_for(xs, ys)
    for t, tier in enumerate((tiers[0], tiers[1], tiers[2])):
        m = tf == t
        z, a = sample(tier, xs[m], ys[m])
        zs[m] = z
        slope[m] = a["slope"]
        field[m] = a["field"]
        trod[m] = a["trodden"]
    # forest density: low near the castro, higher far away and on steep slopes; none in fields
    dens = np.clip((dist - 140) / 500, 0, 1) * 0.55 + np.clip((slope - 0.15) * 2.0, 0, 0.35)
    # Woods in patches (several octaves), open pasture and heath between them.
    patch = (np.sin(xs / 210.0 + np.cos(ys / 170.0) * 2) * np.cos(ys / 260.0 - xs / 400.0)
             + 0.6 * np.sin(xs / 83.0 + np.sin(ys / 97.0) * 1.5) * np.cos(ys / 71.0 + xs / 130.0)
             + 0.3 * np.sin(xs / 31.0 - ys / 43.0))
    wood = np.clip((patch - 0.05 + np.clip(slope - 0.2, 0, 1) * 1.5) * 2.5, 0, 1)
    dens = np.where(dist < 140, 0.0, 0.03 + 0.9 * wood) * np.clip((dist - 140) / 120, 0, 1)
    _, inside = poly_dist(xs, ys, ring)
    dring, _ = poly_dist(xs, ys, ring)
    ok = (RNG.uniform(size=len(xs)) < dens) & (field < 0.5) & (trod < 0.2) & (~inside) & (dring > 45)
    if _CLEAR is not None:
        ok &= np.hypot(xs - _CLEAR[0], ys - _CLEAR[1]) > _CLEAR[2]
    n = ok.sum()
    kinds = RNG.uniform(size=n)
    # Valley bottoms (topographic position below the surroundings) count as "by the water".
    tx, ty, tz = xs[ok], ys[ok], zs[ok]
    ring_mean = np.zeros(n)
    for ang in np.linspace(0, 2 * math.pi, 8, endpoint=False):
        ring_mean += terrain_height(_GRIDS[0], _GRIDS[1], tx + 60 * math.cos(ang), ty + 60 * math.sin(ang))
    tpi = tz - ring_mean / 8
    wet = tpi < -3.0
    dry_v = np.where(kinds < 0.78, RNG.integers(0, 4, n), 4 + RNG.integers(0, 2, n))
    wet_v = np.where(kinds < 0.5, 6, np.where(kinds < 0.75, 7, RNG.integers(0, 4, n)))
    variant = np.where(wet, wet_v, dry_v)
    print("trees by water", int(wet.sum()))
    sc = RNG.uniform(0.75, 1.15, n)
    point_cloud("trees", np.stack([xs[ok], ys[ok], zs[ok] - 0.2], 1),
                np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                np.stack([sc, sc, sc * RNG.uniform(0.9, 1.1, n)], 1), variant, colls["trees"])
    print("trees", n)

    # Shrubs: gorse/heather/bracken out to 900 m, 3.5 m grid.
    sp = 3.5
    g = np.arange(-880, 880, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    tf = tier_for(xs, ys)
    zs = np.zeros_like(xs)
    slope = np.zeros_like(xs)
    field = np.zeros_like(xs)
    trod = np.zeros_like(xs)
    for t, tier in enumerate((tiers[0], tiers[1])):
        m = tf == t
        z, a = sample(tier, xs[m], ys[m])
        zs[m], slope[m], field[m], trod[m] = z, a["slope"], a["field"], a["trodden"]
    dist = np.hypot(xs, ys)
    _, inside = poly_dist(xs, ys, ring)
    dens = np.clip((slope - 0.12) * 2.2, 0, 0.6) + (dist > 40) * 0.05
    dring, _ = poly_dist(xs, ys, ring)
    dens = np.where(dring < 25, dens * 0.15, dens)
    ok = (RNG.uniform(size=len(xs)) < dens) & (field < 0.5) & (trod < 0.2) & (~inside) & (tf < 2) & (dring > 4)
    if _CLEAR is not None:
        ok &= np.hypot(xs - _CLEAR[0], ys - _CLEAR[1]) > _CLEAR[2]
    n = ok.sum()
    variant = RNG.integers(0, 6, n)
    sc = RNG.uniform(0.7, 1.3, n)
    point_cloud("shrubs", np.stack([xs[ok], ys[ok], zs[ok] - 0.05], 1),
                np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                np.stack([sc, sc, sc], 1), variant, colls["shrubs"])
    print("shrubs", n)

    # Grass tufts on tier 0, avoiding trodden ground and house interiors.
    sp = 0.2
    g = np.arange(-75, 75, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    z, a = sample(tiers[0], xs, ys)
    # Soft, irregular round edge instead of the square of the grid, which shows from afar.
    r_edge = 60.0 + 9.0 * np.sin(np.arctan2(ys, xs) * 3.0 + 1.3) + 4.0 * np.sin(xs / 7.0) * np.cos(ys / 9.0)
    fade = np.clip((r_edge - np.hypot(xs, ys)) / 12.0, 0.0, 1.0)
    keep = (RNG.uniform(size=len(xs)) < (0.85 - a["trodden"] * 1.3 - a["field"] * 0.6) * fade)
    for (cx, cy, rx, ry, zg) in houses:
        keep &= np.hypot(xs - cx, ys - cy) > max(rx, ry) + 0.2
    n = keep.sum()
    sc = RNG.uniform(0.7, 1.4, n)
    point_cloud("grass", np.stack([xs[keep], ys[keep], z[keep] - 0.02], 1),
                np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                np.stack([sc, sc, sc * RNG.uniform(0.8, 1.3, n)], 1), RNG.integers(0, 6, n), colls["grass"])
    print("grass tufts", n)


def life_spots(tier0, ring, houses, count):
    """Open, trodden ground inside the croa at least 1.2 m from any house and 3 m apart."""
    ob, X, Y, Z, A, step = tier0
    half = X[0, -1]
    n = X.shape[0]
    xs = RNG.uniform(-60, 60, 8000)
    ys = RNG.uniform(-60, 60, 8000)
    _, inside = poly_dist(xs, ys, ring)
    c = np.clip(((xs + half) / step).astype(int), 0, n - 1)
    r = np.clip(((ys + half) / step).astype(int), 0, n - 1)
    clear = inside.copy()
    for (cx, cy, rx, ry, zg) in houses:
        clear &= np.hypot(xs - cx, ys - cy) > max(rx, ry) + 1.2
    spots = []
    for ok in (clear & (A["trodden"][r, c] > 0.3), clear):  # trodden ground first, then any clear ground
        for x, y in zip(xs[ok], ys[ok]):
            if len(spots) >= count:
                return spots
            if all(math.hypot(x - qx, y - qy) > 3.0 for qx, qy in spots):
                spots.append((float(x), float(y)))
    return spots


def scatter_life(z_of, houses, people, colls, tier0=None, ring=None):
    """People on the open ground of the croa (children next to the adult before them) and
    cattle grazing outside the gate. Without tier0/ring, people stand next to the houses."""
    pos, rot, scl, var = [], [], [], []
    spots = life_spots(tier0, ring, houses, len(people)) if tier0 is not None and ring is not None else []
    k = 0
    for i, (sex, age) in enumerate(people):
        if age < 12 and pos:
            a = RNG.uniform(0, 2 * math.pi)
            x, y = pos[-1][0] + 1.0 * math.cos(a), pos[-1][1] + 1.0 * math.sin(a)
        elif k < len(spots):
            x, y = spots[k]
            k += 1
        else:
            h = houses[i % len(houses)]
            ang = RNG.uniform(0, 2 * math.pi)
            rr = max(h[2], h[3]) + RNG.uniform(1.0, 6.0)
            x, y = h[0] + rr * math.cos(ang), h[1] + rr * math.sin(ang)
        pos.append([x, y, z_of(x, y)])
        rot.append([0, 0, RNG.uniform(0, 6.28)])
        scl.append([1, 1, 1])
        var.append(i % len(colls["people_n"]))
    point_cloud("people", pos, rot, scl, var, colls["people"])
    # Cattle grazing outside the gate.
    gx, gy = geo.ortho_px_to_local(*planta.GATE)
    pos, rot, scl, var = [], [], [], []
    for i in range(9):
        x, y = gx + 30 + RNG.normal(0, 14), gy - 55 + RNG.normal(0, 12)
        pos.append([x, y, z_of(x, y)])
        rot.append([0, 0, RNG.uniform(0, 6.28)])
        scl.append([1, 1, 1])
        var.append(i % 4)
    point_cloud("cattle", pos, rot, scl, var, colls["cattle"])
    # A small flock of sheep, loosely bunched beside the cattle.
    pos, rot, scl, var = [], [], [], []
    cx, cy = gx + 12 + RNG.normal(0, 4), gy - 40 + RNG.normal(0, 4)
    for i in range(14):
        x, y = cx + RNG.normal(0, 4.5), cy + RNG.normal(0, 3.5)
        pos.append([x, y, z_of(x, y)])
        rot.append([0, 0, RNG.uniform(0, 6.28)])
        scl.append([1, 1, 1])
        var.append(i % 6)
    point_cloud("sheep", pos, rot, scl, var, colls["sheep"])


# ----------------------------------------------------------------------------- world & camera
def setup_world(sun_elev, sun_az, haze):
    sc = bpy.context.scene
    w = bpy.data.worlds.new("sky")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    sky = nt.nodes.new("ShaderNodeTexSky")
    sky.sky_type = "MULTIPLE_SCATTERING"
    sky.sun_elevation = math.radians(sun_elev)
    sky.sun_rotation = math.radians(sun_az)
    for prop, val in (("altitude", 250.0), ("air_density", 1.0), ("aerosol_density", 1.6), ("ozone_density", 1.0)):
        if hasattr(sky, prop):
            setattr(sky, prop, val)
    bg = nt.nodes["Background"]
    bg.inputs["Strength"].default_value = 0.055
    # Painted cloud layer: noise on the view direction, only above the horizon.
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Generated"], sep.inputs[0])
    div = nt.nodes.new("ShaderNodeVectorMath")
    div.operation = "DIVIDE"
    comb = nt.nodes.new("ShaderNodeCombineXYZ")
    zc = nt.nodes.new("ShaderNodeMath")
    zc.operation = "MAXIMUM"
    zc.inputs[1].default_value = 0.04
    nt.links.new(sep.outputs[2], zc.inputs[0])
    nt.links.new(sep.outputs[0], comb.inputs[0])
    nt.links.new(sep.outputs[1], comb.inputs[1])
    comb2 = nt.nodes.new("ShaderNodeCombineXYZ")
    nt.links.new(zc.outputs[0], comb2.inputs[0])
    nt.links.new(zc.outputs[0], comb2.inputs[1])
    comb2.inputs[2].default_value = 1.0
    nt.links.new(comb.outputs[0], div.inputs[0])
    nt.links.new(comb2.outputs[0], div.inputs[1])
    cn = nt.nodes.new("ShaderNodeTexNoise")
    cn.inputs["Scale"].default_value = 1.3
    cn.inputs["Detail"].default_value = 8
    cn.inputs["Roughness"].default_value = 0.6
    nt.links.new(div.outputs[0], cn.inputs["Vector"])
    cm = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(cn.outputs["Fac"], cm.inputs["Value"])
    cm.inputs["From Min"].default_value = 0.52
    cm.inputs["From Max"].default_value = 0.72
    hz = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(sep.outputs[2], hz.inputs["Value"])
    hz.inputs["From Min"].default_value = 0.0
    hz.inputs["From Max"].default_value = 0.12
    cmul = nt.nodes.new("ShaderNodeMath")
    cmul.operation = "MULTIPLY"
    nt.links.new(cm.outputs["Result"], cmul.inputs[0])
    nt.links.new(hz.outputs["Result"], cmul.inputs[1])
    cmul2 = nt.nodes.new("ShaderNodeMath")
    cmul2.operation = "MULTIPLY"
    cmul2.inputs[1].default_value = 0.85
    nt.links.new(cmul.outputs[0], cmul2.inputs[0])
    cloud_col = nt.nodes.new("ShaderNodeMix")
    cloud_col.data_type = "RGBA"
    nt.links.new(cmul2.outputs[0], cloud_col.inputs["Factor"])
    nt.links.new(sky.outputs[0], cloud_col.inputs[6])
    cloud_col.inputs[7].default_value = (6.0, 5.6, 5.0, 1)
    nt.links.new(cloud_col.outputs[2], bg.inputs[0])
    if haze > 0:
        vs = nt.nodes.new("ShaderNodeVolumeScatter")
        vs.inputs["Density"].default_value = haze
        vs.inputs["Color"].default_value = (0.75, 0.82, 0.95, 1)
        out = nt.nodes["World Output"]
        nt.links.new(vs.outputs[0], out.inputs["Volume"])


def setup_mist(start, depth, color):
    sc = bpy.context.scene
    vl = sc.view_layers[0]
    vl.use_pass_mist = True
    w = sc.world
    w.mist_settings.start = start
    w.mist_settings.depth = depth
    w.mist_settings.falloff = "QUADRATIC"
    try:
        ng = bpy.data.node_groups.new("comp", "CompositorNodeTree")
        ng.interface.new_socket("Image", in_out="OUTPUT", socket_type="NodeSocketColor")
        rl = ng.nodes.new("CompositorNodeRLayers")
        out = ng.nodes.new("NodeGroupOutput")
        mixn = ng.nodes.new("ShaderNodeMix")
        mixn.data_type = "RGBA"
        mixn.inputs[7].default_value = (*color, 1)
        mul = ng.nodes.new("ShaderNodeMath")
        mul.operation = "MULTIPLY"
        mul.inputs[1].default_value = 0.55
        ng.links.new(rl.outputs["Mist"], mul.inputs[0])
        ng.links.new(mul.outputs[0], mixn.inputs["Factor"])
        ng.links.new(rl.outputs["Image"], mixn.inputs[6])
        ng.links.new(mixn.outputs[2], out.inputs[0])
        sc.compositing_node_group = ng
        sc.render.use_compositing = True
        if hasattr(sc.render, "compositor_device"):
            sc.render.compositor_device = "CPU"
        print("mist compositor ok")
    except Exception as e:  # keep rendering without mist
        print("mist compositor failed:", e)


def look_at(ob, target):
    from mathutils import Vector
    d = Vector(target) - ob.location
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()


def camera(view, z_of):
    sc = bpy.context.scene
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    cam.clip_start = 0.1
    cam.clip_end = 20000
    if view == "aerial":
        cam.lens = 32
        co.location = (70.0, -105.0, z_of(0, 0) + 48)
        look_at(co, (-6.0, 2.0, z_of(0, 0) - 4))
    elif view == "ground":
        cam.lens = 24
        x, y = geo.ortho_px_to_local(760, 930)
        co.location = (x, y, z_of(x, y) + 1.65)
        tx, ty = geo.ortho_px_to_local(620, 560)
        look_at(co, (tx, ty, z_of(tx, ty) + 1.5))
    elif view == "top":
        cam.type = "ORTHO"
        cam.ortho_scale = 155.5
        cx, cy = geo.ortho_px_to_local(630, 630)
        co.location = (cx, cy, 600)
        co.rotation_euler = (0, 0, 0)
    elif view == "valley":
        cam.lens = 40
        co.location = (-420.0, 260.0, z_of(-420, 260) + 25)
        look_at(co, (0, 0, z_of(0, 0)))
    elif view == "orbit":
        cam.lens = 30
        orbit_pose(co, z_of, 0.0)
    return co


def orbit_pose(co, z_of, t):
    """Camera of the flyover at t in [0, 1]: a 170-degree arc from the west-south-west round
    the south to the ditch on the east, closing in and coming down. Meant for a sun from the
    south-south-west, high enough (SUN_EL about 32) that the camera never faces it."""
    e = t * t * (3.0 - 2.0 * t)  # ease in and out
    ang = math.radians(-170.0 + 170.0 * e)
    radius = 150.0 - 50.0 * e
    height = 58.0 - 26.0 * e
    top = z_of(0, 0)
    co.location = (radius * math.cos(ang), radius * math.sin(ang), top + height)
    look_at(co, (-6.0 * (1 - e), 2.0 * (1 - e), top - 4.0))


# ----------------------------------------------------------------------------- main
def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar", required=True)
    ap.add_argument("--view", default="aerial")
    ap.add_argument("--res", default="960x540")
    ap.add_argument("--samples", type=int, default=16)
    ap.add_argument("--out", required=True)
    ap.add_argument("--people", default="")
    ap.add_argument("--no-grass", action="store_true")
    ap.add_argument("--haze", type=float, default=0.0)
    ap.add_argument("--save-blend", default="")
    ap.add_argument("--frames", type=int, default=1,
                    help="frames of the orbit view; the output is then a pattern with ####")
    ap.add_argument("--first", type=int, default=0)
    ap.add_argument("--last", type=int, default=-1)
    ap.add_argument("--only", default="", help="comma-separated frame numbers, for checks")
    args = ap.parse_args(argv)
    t0 = time.time()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 8
    sc.cycles.volume_bounces = 0
    rx, ry = map(int, args.res.split("x"))
    sc.render.resolution_x, sc.render.resolution_y = rx, ry
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = "AgX"
    try:
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    sc.render.image_settings.file_format = "PNG"
    sc.render.filepath = args.out

    near, far = geo.load_grids(args.lidar)
    global _GRIDS, _CLEAR
    _GRIDS = (near, far)
    if args.view == "valley":
        _CLEAR = (-420.0, 260.0, 90.0)
    mats = {"ground": mat_ground(), "granite": mat_granite(), "thatch": mat_thatch(),
            "earth": mat_simple("earth", (0.09, 0.075, 0.06), 1.0),
            "bark": mat_simple("bark", (0.20, 0.18, 0.15), 0.9),
            "leaf": mat_vertex_color("leaf", 0.6, 0.0),
            "grass": mat_vertex_color("grassblade", 0.6, 0.0),
            "straw": mat_vertex_color("straw", 0.85, 0.0),
            "skin": mat_vertex_color("skin", 0.55, sss=0.15),
            "cloth": mat_vertex_color("cloth", 0.92),
            "hair": mat_vertex_color("hair", 0.55),
            "hide": mat_vertex_color("hide", 0.8)}
    tiers = build_terrain(near, far, mats["ground"])
    Z0 = tiers[0]

    def z_of(x, y):
        ob, X, Y, Z, A, step = Z0
        half = X[0, -1]
        if abs(x) > half - 2 or abs(y) > half - 2:
            return float(terrain_height(near, far, np.array([x]), np.array([y]))[0])
        c = (x + half) / step
        r = (y + half) / step
        c0, r0 = int(c), int(r)
        fc, fr = c - c0, r - r0
        return float(Z[r0, c0] * (1 - fc) * (1 - fr) + Z[r0, c0 + 1] * fc * (1 - fr)
                     + Z[r0 + 1, c0] * (1 - fc) * fr + Z[r0 + 1, c0 + 1] * fc * fr)

    def stone_b(seed):
        v, f = assets.stone(seed)
        return v, f, np.zeros(len(f), int), np.ones((len(v), 3))
    stone_coll = variant_collection("stone", [lambda k=k: stone_b(100 + k) for k in range(10)], [mats["granite"]])
    thatch_coll = variant_collection("thatch", [lambda s=s: assets.thatch_tuft(s) for s in range(700, 706)], [mats["straw"]])
    houses, ring = build_castro(z_of, mats, stone_coll, thatch_coll)

    def tree_b(seed, kind):
        return lambda: assets.tree(seed, kind)
    colls = {
        # Woody taxa of the charcoal record of Castrolandín (Martín Seijo 2008, by abstract): oak
        # dominant, hazel, alder and ash; no birch. Alder and ash only by the water.
        "trees": variant_collection("tree", [tree_b(1, "oak"), tree_b(2, "oak"), tree_b(3, "oak"), tree_b(4, "oak"),
                                             tree_b(5, "hazel"), tree_b(6, "hazel"), tree_b(7, "alder"),
                                             tree_b(8, "ash")],
                                    [mats["bark"], mats["leaf"]]),
        "shrubs": variant_collection("shrub", [lambda s=s, k=k: assets.shrub(s, k) for s, k in
                                               ((11, "gorse"), (12, "gorse"), (13, "heather"), (14, "heather"),
                                                (15, "bracken"), (16, "gorse"))], [mats["bark"], mats["leaf"]]),
        "grass": variant_collection("grass", [lambda s=s: assets.grass_clump(s) for s in range(20, 26)], [mats["grass"]]),
        "cattle": variant_collection("cattle", [lambda s=s: assets.cow(s) for s in range(30, 34)], [mats["hide"]]),
        "sheep": variant_collection("sheep", [lambda s=s: creatures.sheep(s) for s in range(60, 66)], [mats["hide"]]),
    }
    # 28 people, the size of the founding group of the game's starting situation (ADR 0010).
    people = [("M", 35), ("F", 32), ("M", 14), ("F", 9), ("M", 60), ("F", 58), ("M", 24), ("F", 22),
              ("M", 6), ("F", 40), ("M", 45), ("F", 17), ("M", 28), ("F", 27), ("M", 3), ("F", 65),
              ("M", 31), ("F", 29), ("F", 7), ("M", 52), ("F", 47), ("M", 11), ("M", 19), ("F", 36),
              ("M", 4), ("F", 24), ("M", 40), ("F", 13)]
    if args.people:
        import json
        data = json.load(open(args.people))
        people = [(p.get("sexo", "M")[0].upper(), p.get("edad", 30)) for p in data][:28] or people
    colls["people_n"] = people[:28]
    colls["people"] = variant_collection("person", [lambda s=s, p=p: assets.person(s, *p) for s, p in
                                                    enumerate(people[:28], start=40)],
                                         [mats["skin"], mats["cloth"], mats["hair"]])
    if not args.no_grass:
        scatter_vegetation(tiers, houses, ring, colls)
    scatter_life(z_of, houses, people, colls, tiers[0], ring)
    sun_elev, sun_az = (float(os.environ.get("SUN_EL", 24)), float(os.environ.get("SUN_AZ", 245))) if args.view != "top" else (55, 200)
    setup_world(sun_elev, math.degrees(math.radians(sun_az)), args.haze if args.view != "top" else 0.0)
    camera(args.view, z_of)
    if args.view in ("aerial", "valley", "ground"):
        setup_mist(250.0, 4500.0, (0.62, 0.68, 0.78))
    print("build s", round(time.time() - t0, 1))
    if args.save_blend:
        bpy.ops.wm.save_as_mainfile(filepath=args.save_blend)
    if args.frames > 1:
        render_frames(args, z_of)
        return
    t1 = time.time()
    bpy.ops.render.render(write_still=True)
    print("render s", round(time.time() - t1, 1))


def render_frames(args, z_of):
    """Render frames first..last of the flyover as numbered PNGs, skipping those already
    on disk so an interrupted run can resume. The scene stays loaded between frames."""
    sc = bpy.context.scene
    sc.render.use_persistent_data = True
    last = args.frames - 1 if args.last < 0 else min(args.last, args.frames - 1)
    frames = [int(f) for f in args.only.split(",")] if args.only else range(args.first, last + 1)
    for k in frames:
        path = args.out.replace("####", f"{k:04d}")
        if os.path.exists(path):
            continue
        orbit_pose(sc.camera, z_of, k / (args.frames - 1))
        sc.render.filepath = path
        t1 = time.time()
        bpy.ops.render.render(write_still=True)
        print("frame", k, "render s", round(time.time() - t1, 1), flush=True)


if __name__ == "__main__":
    main()
