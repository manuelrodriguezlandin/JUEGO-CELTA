"""The close view of Castrolandín in year 1 (persona-ano1.jpg, ano1.py --cam 10 -36 3.8
--target -4 -9 1.0 --lens 26) in other seasons, for the backgrounds of the person screens
(S9: the slaughter talk is in November) and of the hill (M1, the winter burning; stage 4,
nights of theft). Same relief (IGN MDT), same layout, same random streams as ano1.py: only the
plants, the ground, the light, the air and the clothes change.

- otono (November, the slaughter, conversacion.md §13.3): oaks turning yellow-brown and russet
  with some green left and a quarter of the leaf already down (Quercus robur turns late in
  Galicia, late October-November), hazel and ash yellow, alder still dull green; bracken
  russet, heather flowers over (rust), broom without flowers, gorse with a few; pasture olive,
  grass tips dry; trodden earth wet and dark after the first rains (rain peaks October-January,
  paleoambiente.md §1.3); smoke from both huts; low warm sun.
- invierno (December-February): the winter plants of inicio.py (bare oaks with a few dry
  leaves, bare hazel with catkins, dead bracken, gorse in flower, broom and heather without
  flowers), green winter pasture, wet dark earth; overcast sky and Atlantic mist (no snow: snow
  only on the high ground and rare; Lugo has about 94 days of fog a year, paleoambiente.md).
- --quemado (with invierno): a slope of heath on the hill opposite, burnt a few days before at
  the end of winter (the burning of M1, monte.md; fire as the tool that opens pasture,
  paleoambiente.md §2.2 and §2.5): black ground, charred gorse and heather stems, a thread of
  smoke still rising from the edge. Where and how big: reconstruction.

Adults wear the cloak in autumn and winter (Strabo III 3, 7: sagum; tipos.py wardrobe).

Usage:
  python estaciones.py --lidar /tmp/castro-datos --estacion otono --res 800x450 --samples 12 --out /tmp/o.png
  python estaciones.py --lidar /tmp/castro-datos --estacion invierno --quemado --res 1600x900 --samples 32 --out /tmp/q.png
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

# From above the north edge of the croa down the slope to the north, where the heath was burnt
# (own view: the close view sees almost no ground beyond the croa).
BURN_VIEW = ["--cam", "5", "40", "20.0", "--target", "430", "700", "0.0", "--lens", "45"]
PERSONA_VIEW = ["--cam", "10", "-36", "3.8", "--target", "-4", "-9", "1.0", "--lens", "26"]

# Autumn leaf palettes (linear), by eye from oak woods in November: (colour, weight).
OAK_AUTUMN = [((0.10, 0.13, 0.035), 0.22), ((0.20, 0.17, 0.04), 0.20), ((0.30, 0.20, 0.045), 0.25),
              ((0.24, 0.12, 0.035), 0.20), ((0.15, 0.075, 0.03), 0.13)]
HAZEL_AUTUMN = [((0.30, 0.25, 0.05), 0.5), ((0.22, 0.20, 0.05), 0.3), ((0.12, 0.14, 0.04), 0.2)]
ASH_AUTUMN = [((0.22, 0.22, 0.07), 0.5), ((0.14, 0.17, 0.06), 0.5)]
ALDER_AUTUMN = [((0.06, 0.10, 0.04), 0.7), ((0.10, 0.10, 0.04), 0.3)]


def _palette_pick(t, palette):
    """t in 0..1 (smooth noise) -> colour from a weighted palette laid along t."""
    cols = np.array([c for c, _w in palette])
    w = np.cumsum([w for _c, w in palette])
    w = w / w[-1]
    idx = np.searchsorted(w, np.clip(t, 0, 0.9999))
    return cols[idx]


def recolour_leaves(arrays, palette, seed, drop=0.0, freq=0.35):
    """Recolour the foliage faces (material 1) of an assets.* mesh with a palette laid on a smooth
    noise of the position (whole branches turn together, not speckled leaf by leaf), and drop a
    share of them (leaf fall) by shrinking them to a point."""
    import assets
    v, f, mi, col = arrays
    v, col = v.copy(), col.copy()
    rng = np.random.default_rng(seed)
    leaf = [k for k in range(len(f)) if mi[k] == 1]
    if not leaf:
        return v, f, mi, col
    # One colour per leaf spray: the faces of a spray share their first vertex (the centre).
    centres = np.array([f[k][0] for k in leaf])
    uniq = np.unique(centres)
    t = assets._noise3(v[uniq], seed, freq)
    t = (t - t.min()) / max(1e-6, t.max() - t.min())
    t = np.clip(t + rng.normal(0, 0.12, len(uniq)), 0, 1)
    cmap = dict(zip(uniq.tolist(), _palette_pick(t, palette) * rng.uniform(0.85, 1.12, (len(uniq), 1))))
    gone = set(uniq[rng.uniform(size=len(uniq)) < drop].tolist())
    for k in leaf:
        c0 = f[k][0]
        for vi in f[k]:
            col[vi] = cmap[c0]
            if c0 in gone:
                v[vi] = v[c0]
    return v, f, mi, np.clip(col, 0, 1)


def autumn_tree(seed, kind="oak", spring=False):
    import assets
    if kind == "hazel":
        return autumn_hazel(seed)
    arr = ORIG["tree"](seed, kind, spring=False)
    pal, drop = {"oak": (OAK_AUTUMN, 0.25), "ash": (ASH_AUTUMN, 0.5), "alder": (ALDER_AUTUMN, 0.1)}.get(kind, (OAK_AUTUMN, 0.25))
    del assets
    return recolour_leaves(arr, pal, 9000 + seed, drop)


def autumn_hazel(seed):
    return recolour_leaves(ORIG["hazel"](seed), HAZEL_AUTUMN, 9100 + seed, 0.35, freq=0.6)


def autumn_shrub(seed, kind):
    """November: bracken russet and lying over, heather flowers over (rust), gorse with a few
    flowers (it flowers a little almost all year)."""
    v, f, mi, col = ORIG["shrub"](seed, kind)
    col = col.copy()
    rng = np.random.default_rng(9200 + seed)
    n = len(col)
    if kind == "bracken":
        col = np.array([0.24, 0.12, 0.04]) * rng.uniform(0.7, 1.2, (n, 1))
        col[rng.uniform(size=n) < 0.15] = (0.12, 0.13, 0.04)
    elif kind == "heather":
        purple = (col[:, 2] > col[:, 1]) & (col[:, 0] > col[:, 1])
        col[purple] = np.array([0.15, 0.085, 0.05]) * rng.uniform(0.8, 1.1, (int(purple.sum()), 1))
    elif kind == "gorse":
        yellow = col[:, 0] > 0.3
        off = yellow & (rng.uniform(size=n) < 0.6)
        col[off] = (0.06, 0.11, 0.03)
    return v, f, mi, np.clip(col, 0, 1)


def autumn_grass(seed):
    """Grass in November: green at the base, a share of the tufts with dry straw tips."""
    v, f, mi, col = ORIG["grass"](seed)
    col = col.copy()
    rng = np.random.default_rng(9300 + seed)
    z = v[:, 2]
    t = np.clip(z / max(1e-6, z.max()), 0, 1)[:, None]
    straw = np.array([0.30, 0.24, 0.11]) * rng.uniform(0.8, 1.1)
    col = col * (1 - 0.7 * t) + straw * 0.7 * t
    return v, f, mi, np.clip(col, 0, 1)


def winter_grass(seed):
    """Galician winter grass: green, a few dead tips."""
    v, f, mi, col = ORIG["grass"](seed)
    col = col.copy()
    z = v[:, 2]
    t = np.clip(z / max(1e-6, z.max()), 0, 1)[:, None]
    col = col * (1 - 0.5 * t) + np.array([0.07, 0.13, 0.035]) * 0.5 * t
    return v, f, mi, np.clip(col, 0, 1)


def charred_shrub(seed):
    """Gorse or heather after the fire: black stems, no foliage, some ash-grey tips."""
    import assets
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    h = rng.uniform(0.35, 0.9)
    for _ in range(int(rng.integers(9, 16))):
        a = rng.uniform(0, 2 * math.pi)
        lean = rng.uniform(0.1, 0.6)
        base = np.array([rng.normal(0, 0.15), rng.normal(0, 0.15), -0.05])
        tip = base + np.array([math.cos(a) * lean * h, math.sin(a) * lean * h, h * rng.uniform(0.5, 1.0)])
        c = np.array([0.018, 0.016, 0.015]) if rng.uniform() < 0.8 else np.array([0.20, 0.19, 0.18])
        assets._tube(buf, base, tip, 0.014, 0.004, 4, 0, c)
    return buf.arrays()


def dense_crown(orig):
    """inicio._winter_crown for a close view: about twice the twig sprays and larger, so a bare
    crown seen from 20-150 m reads as the grey-brown haze of fine twigs it is, not as black
    pepper against the mist."""
    def crown(buf, rng, assets, centre, radius, count, brown_share, squash=0.8):
        import inicio
        old = inicio.TWIG
        orig(buf, rng, assets, centre, radius, int(count * 2.2), brown_share, squash)
        inicio.TWIG = old
    return crown


def ground_season(bpy, season):
    """Retint the colour ramps of the ground material (build.mat_ground) for the season."""
    m = bpy.data.materials.get("ground")
    if m is None:
        return
    for nd in m.node_tree.nodes:
        if nd.type != "VALTORGB":
            continue
        els = nd.color_ramp.elements
        c0 = tuple(els[0].color)[:3]
        if len(els) == 2 and abs(c0[0] - 0.040) < 1e-3:       # pasture
            if season == "otono":
                els[0].color, els[1].color = (0.045, 0.065, 0.020, 1), (0.090, 0.095, 0.032, 1)
            else:
                els[0].color, els[1].color = (0.026, 0.068, 0.018, 1), (0.050, 0.100, 0.026, 1)
        elif len(els) == 2 and abs(c0[0] - 0.10) < 1e-3:      # trodden earth: wet after the rains
            els[0].color, els[1].color = (0.090, 0.058, 0.034, 1), (0.140, 0.092, 0.055, 1)
        elif len(els) == 6:                                    # fields: stubble, ploughed, sown
            cols = ([(0.22, 0.18, 0.09), (0.14, 0.10, 0.06), (0.08, 0.11, 0.03), (0.26, 0.21, 0.10),
                     (0.11, 0.08, 0.05), (0.20, 0.16, 0.08)] if season == "otono" else
                    [(0.12, 0.085, 0.055), (0.16, 0.11, 0.065), (0.07, 0.10, 0.03), (0.10, 0.075, 0.05),
                     (0.09, 0.115, 0.035), (0.24, 0.20, 0.12)])
            for e, c in zip(els, cols):
                e.color = (*c, 1)
    bs = m.node_tree.nodes.get("Principled BSDF")
    if bs is not None:
        bs.inputs["Roughness"].default_value = 0.75 if season == "invierno" else 0.88


def cloaked(person):
    """creatures.person with the cloak on every adult (autumn and winter)."""
    def wrap(seed, sex, age, pose=None, outfit=None):
        o = dict(outfit or {})
        if age >= 15 and not o.get("cloak"):
            o["cloak"] = True
        return person(seed, sex, age, pose, outfit=o)
    return wrap


BURN = (470.0, 740.0, 115.0, 0.5, 0.5)   # burnt slope: centre x, y (local m), radius, squash, heading


def burn_patch(x, y):
    cx, cy, R, e, th = BURN
    x, y = np.asarray(x, float), np.asarray(y, float)
    dx, dy = x - cx, y - cy
    u = dx * math.cos(th) + dy * math.sin(th)
    v = (-dx * math.sin(th) + dy * math.cos(th)) / e
    a = np.arctan2(v, u)
    wob = 0.2 * np.sin(a * 3 + 1.0) + 0.1 * np.sin(a * 7 + 2.0) + 0.05 * np.sin(a * 13)
    d = np.hypot(u, v) / (R * (1 + wob))
    return np.clip((1 - d) / 0.12, 0, 1)


def scorch_vegetation(bpy, build):
    """Hide the plants inside the burnt patch and put charred stems in their place."""
    pts_all = []
    for name in ("moorland", "shrubs", "grass", "slope_scrub", "heath"):
        ob = bpy.data.objects.get(name)
        if ob is None or "scl" not in ob.data.attributes:
            continue
        me = ob.data
        n = len(me.vertices)
        co = np.zeros(n * 3, np.float32)
        me.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3)
        b = burn_patch(co[:, 0], co[:, 1])
        hide = b > 0.35
        scl = np.zeros(n * 3, np.float32)
        me.attributes["scl"].data.foreach_get("vector", scl)
        scl = scl.reshape(-1, 3)
        pts_all.append(co[hide & (scl[:, 0] > 0)])
        scl[hide] = 0.0
        me.attributes["scl"].data.foreach_set("vector", scl.ravel())
        print(name, "burnt", int(hide.sum()))
    if not pts_all:
        return
    P = np.concatenate(pts_all)
    rng = np.random.default_rng(9400)
    P = P[rng.uniform(size=len(P)) < 0.8]
    n = len(P)
    coll = build.variant_collection("charred", [lambda s=s: charred_shrub(9410 + s) for s in range(5)],
                                    [bpy.data.materials.get("bark"), bpy.data.materials.get("leaf")])
    s_ = rng.uniform(0.8, 1.6, n)
    build.point_cloud("charred", P, np.stack([np.zeros(n), np.zeros(n), rng.uniform(0, 6.28, n)], 1),
                      np.stack([s_, s_, s_], 1), rng.integers(0, 5, n), coll)
    print("charred stems", n)


def smoulder(bpy, sc, ano1, z_of):
    """Threads of smoke still rising from the upper edge of the burnt slope (a heath fire runs
    uphill and dies at the top), lit by density like the far smoke of inicio.py (no grain)."""
    import build
    import inicio
    cx, cy, R, e, th = BURN
    rng = np.random.default_rng(9500)
    rim = []
    for t in np.linspace(0, 2 * math.pi, 36, endpoint=False):
        u, v = R * 0.85 * math.cos(t), R * 0.85 * e * math.sin(t)
        x, y = cx + u * math.cos(th) - v * math.sin(th), cy + u * math.sin(th) + v * math.cos(th)
        rim.append((z_of(x, y), x, y))
    rim.sort(reverse=True)
    mat = inicio.mat_smoke_far(build, 0.30)
    for k, (z, x, y) in enumerate(rim[:9:3]):
        x, y = x + rng.normal(0, 6), y + rng.normal(0, 6)
        ano1.roof_smoke(bpy, sc, x, y, z_of(x, y) + 0.3, 0.5, 200.0 + rng.normal(0, 12), 950 + k,
                        spread=4.0, sink=0.0)
        ob = bpy.data.objects[f"roofsmoke_{950 + k}"]
        ob.data.materials[0] = mat
        ob.scale = (5.0, 4.0, 3.5)


def fresh_burn(bpy):
    """A burn of a few days: hardly any green coming through yet (build.mat_ground lets the
    regrowth show over a third of the patch; here a tenth)."""
    m = bpy.data.materials.get("ground")
    if m is None:
        return
    for nd in m.node_tree.nodes:
        if nd.type == "MAP_RANGE" and abs(nd.inputs["To Max"].default_value - 0.35) < 1e-6 \
                and abs(nd.inputs["To Min"].default_value - 1.0) < 1e-6:
            nd.inputs["To Max"].default_value = 0.9


def main(argv):
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--estacion", choices=("otono", "invierno"), required=True)
    ap.add_argument("--quemado", action="store_true", help="winter: own view (BURN_VIEW) of a heath slope burnt a few days ago")
    ap.add_argument("--res", default="800x450")
    ap.add_argument("--samples", type=int, default=12)
    ap.add_argument("--threads", type=int, default=0)
    ap.add_argument("--exposure", type=float)
    ap.add_argument("--sky", type=float, default=1.2, help="winter: strength of the overcast dome")
    ap.add_argument("--fog", type=float, help="winter: maximum share of the mist (0.65)")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)

    import assets
    import ano1
    import build
    import creatures
    import inicio
    global ORIG
    ORIG = {"tree": assets.tree, "hazel": assets.hazel, "shrub": assets.shrub, "grass": assets.grass_clump}
    winter = a.estacion == "invierno"
    if winter:
        assets.tree = inicio.winter_tree
        # Twigs seen from 20-100 m in mist read grey-brown, not as black dots.
        inicio.TWIG = (0.11, 0.095, 0.09) if a.quemado else (0.16, 0.14, 0.13)   # in sun, darker
        inicio._winter_crown = dense_crown(inicio._winter_crown)
        assets.hazel = inicio.winter_hazel
        assets.shrub = inicio.winter_shrub
        assets.grass_clump = winter_grass
        ano1.broom = inicio.winter_broom
    else:
        assets.tree = autumn_tree
        assets.hazel = autumn_hazel
        assets.shrub = autumn_shrub
        assets.grass_clump = autumn_grass
        ano1.broom = inicio.winter_broom          # no flowers after June
    creatures.person = cloaked(creatures.person)
    orig_mist = build.setup_mist

    def season_air(start, depth, color):
        import bpy
        sc = bpy.context.scene
        near, far = build._GRIDS

        def z_of(x, y):
            return float(build.terrain_height(near, far, np.array([x]), np.array([y]))[0])

        ground_season(bpy, a.estacion)
        if a.quemado:
            bpy.context.view_layer.update()
            if os.environ.get("SCAN_BURN"):
                scan_ground(bpy, sc, z_of)
                sys.exit(0)
            scorch_vegetation(bpy, build)
            fresh_burn(bpy)
            smoulder(bpy, sc, ano1, z_of)
            # the burning is done on a dry, clear day: cold low sun, light haze
            orig_mist(140.0, 2600.0, (0.66, 0.70, 0.76))
            return
        # The second hut is lived in by autumn: smoke through its heather roof too.
        fx, fy, fr = ano1.FRAME
        zf = min(z_of(fx + fr * math.cos(t), fy + fr * math.sin(t)) for t in np.linspace(0, 6.28, 16))
        ano1.roof_smoke(bpy, sc, fx, fy, zf + 1.75 + 0.02 + 3.0, 2.0 * 0.32, 200.0 if winter else 160.0, 940)
        if winter:
            import cabana_corte
            cabana_corte.overcast_world(a.sky)
            orig_mist(30.0, 900.0, (0.60, 0.63, 0.66))
            ng = sc.compositing_node_group
            if ng is not None:
                for nd in ng.nodes:
                    if nd.bl_idname == "ShaderNodeMath" and nd.operation == "MULTIPLY":
                        nd.inputs[1].default_value = a.fog if a.fog is not None else 0.65
        else:
            orig_mist(160.0, 3200.0, (0.72, 0.66, 0.58))

    build.setup_mist = season_air
    if a.quemado:
        orig_burnt = ano1.burnt_mask
        ano1.burnt_mask = lambda x, y: np.maximum(orig_burnt(x, y), burn_patch(x, y))
    exposure = a.exposure if a.exposure is not None else (0.5 if winter and not a.quemado else 0.1)
    argv2 = ["--lidar", a.lidar, "--out", a.out, "--res", a.res, "--samples", str(a.samples),
             "--threads", str(a.threads), "--exposure", str(exposure)]
    argv2 += BURN_VIEW if a.quemado else PERSONA_VIEW
    if a.quemado:
        argv2 += ["--wind", "200", "--smoke", "2.6", "--sun-el", "15", "--sun-az", "200"]
    elif winter:
        argv2 += ["--wind", "200", "--smoke", "2.6"]
    else:
        argv2 += ["--sun-el", "11", "--sun-az", "225", "--smoke", "2.6"]
    if a.check:
        argv2.append("--check")
    ano1.main(argv2)


def scan_ground(bpy, sc, z_of):
    """Print the ground points that show in the frame (to place the burnt patch)."""
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector
    for ob in bpy.data.objects:   # volumes (smoke, mist) stop the rays
        if any(k in ob.name for k in ("smoke", "fog", "haze")):
            ob.hide_viewport = True
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    cpos = sc.camera.matrix_world.translation
    for gx in range(-1000, 1000, 40):
        for gy in range(-1000, 1000, 40):
            P = Vector((gx, gy, z_of(gx, gy) + 0.3))
            q = world_to_camera_view(sc, sc.camera, P)
            if not (0.0 < q.x < 1.0 and 0.2 < q.y < 0.85 and q.z > 150):
                continue
            d = P - cpos
            hit, loc, _n, _i, hob, _m = sc.ray_cast(dg, cpos, d.normalized(), distance=d.length + 5)
            print("visible" if hit and (loc - P).length < 15 else "hidden", gx, gy, round(q.x, 2), round(q.y, 2),
                  round(q.z), hob.name if hit else "-", round((loc - P).length) if hit else -1)


ORIG = {}

if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
