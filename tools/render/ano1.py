"""Castrolandín in year 1 of the founding game (c. 300 BC): the group from Alto do Castro has
just arrived on the hill. Real relief (IGN MDT05/MDT25, as build.py); everything standing on
it is a reconstruction (docs/arte/biblia-visual.md §4.2, docs/diseno/construccion.md §6):

- provisional shelters of poles covered with heather and bracken (P64; Iria, construccion.md
  §10.1 point 1: reconstruction without a source, built from the plants of the site), with their
  mouths to the south showing what makes them a place to sleep: a bed of bracken and heather with
  hides, a small fire in a ring of stones, pots, and someone at the mouth (shelter_camp);
- the first post-and-daub house, finished, its roof on posts with a wall plate (P65; §10.1
  point 2), smoke seeping through its heather roof, and a second one already lived in (past 55 %
  of the work, construccion.md §6.1 option 3): heather roof on, wattle all round, daub on a bit
  more than half the wall;
- roof apexes finished with a bound collar and a brush of loose ends (roof_cap);
- a sealed pit for the seed corn and pots by the shelters (P66), no granary, no hórreo;
- no defences in year 1 (the enclosure is the goal of chapter 4; Iria 16-12): split wood by the
  first hut instead. With --recinto, the hill some 10-20 years on: the nine houses in three loose
  clusters and the defences begun (a fresh earth bank on the south-east arc, a trench being dug
  outside it and a heap of stone; no stone wall);
- the oak wood in clumps and ragged groves with clearings, young trees and hazel at the edges and
  a few broad old oaks alone (natural_wood), not on a grid (--grid-wood: the old one);
- with --recinto, life round the houses (dress_households): split oak under the eaves, faggots of
  gorse and broom, lean-tos with scrub bedding, storage jars, sealed pits, a hide in its frame and
  wool drying on a rail, and smoke through the thatch of five houses (no chimneys);
- trodden earth where people work and heath everywhere else in the croa; stumps and felled
  oaks; a wattle pen being woven for the stock (finished with --recinto);
- small cattle, sheep, goats, boar-like pigs and dogs (bible §3.4); people in the year-1
  wardrobe of the bible (§2.5-2.6): no gold, no bronze on show, no iron tools in sight.

Usage (see tools/render/README.md):
  python ano1.py --lidar /tmp/castro-datos --res 800x450 --samples 12 --out /tmp/a1.png
  python ano1.py --lidar /tmp/castro-datos --res 1920x1080 --samples 64 --out /tmp/a1.png
  python ano1.py --caption /tmp/a1.png --out docs/capturas/render/castrolandin-ano1.jpg   (Pillow only)
  Close view: --cam 10 -36 3.8 --target -4 -9 1.0 --lens 26; --check prints where people and
  animals fall in the frame without rendering.
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

RNG = np.random.default_rng(3001)

# Layout in local metres (origin at the centre of the croa, x east, y north). Nothing of the
# year-1 settlement is known on the ground: every position below is a reconstruction.
HOUSE = (-8.0, -21.0, 2.3)        # finished post-and-daub hut: centre and outer radius
FRAME = (6.5, -23.5, 2.3)         # hut with posts, wall plate and rafters, no thatch yet
# Ridge heading = the way the open mouth faces: towards the south, where the views look from.
SHELTERS = [(-17.0, -8.0, -64.0), (13.0, -9.0, -95.0), (-3.0, -3.0, -70.0)]  # x, y, ridge heading
HEARTH = (1.5, -13.5)
PIT = (-5.5, -11.5)
STONE_HEAPS = [(13.5, -35.0, 1.9, 0.9), (19.5, -31.0, 1.2, 0.6)]  # x, y, radius, height
LOGS = (17.0, -19.0)
THATCH_HEAP = (11.0, -29.5)
PEN = (4.0, 19.0, 6.0)
FIREWOOD = (-11.6, -24.6, 35.0)   # split oak for the hearth by the first hut: x, y, heading
# Mode of the view (main: --recinto). Year 1 (default): no defences at all, the enclosure is the
# goal of chapter 4 (Iria, 16-12, campana-tutorial-revision-iria.md point 2). With --recinto, the
# same hill some 10-20 years on: the bank and trench being raised and the nine houses standing.
RECINTO = False
WOOD_THR = 0.15       # wood field above this: oak grove (about a third of the land); below: heath, gorse, grass
MOOR_TINT = False      # with the groves: the ground of the moorland between them goes brown (moor_mask)
WIND = 160.0        # direction the smoke drifts to (degrees from east); set from --wind
WOOL_COPO = None
DAUB_DONE = False     # estaciones.py: by autumn the second hut is daubed all round
# Year 10-20: the nine houses of the founding group in three loose clusters (households of
# kin side by side, not in a row). Positions are a reconstruction.
HOUSES_Y10 = [(-10.5, -27.5, 1.9), (-13.0, -15.0, 2.2), (11.0, -17.0, 2.4), (3.0, -30.5, 2.0),
              (2.5, 2.0, 2.1), (-9.5, 0.5, 2.5), (-3.5, -3.0, 2.2)]
BANK_FROM, BANK_TO = 9.25, 12.3   # ring indices (planta.RING) of the bank under construction
TRENCH_FROM, TRENCH_TO = 9.9, 11.4


def build_mods():
    import build
    import planta
    ring = build.ring_local()
    n = len(planta.RING)
    sub = build.RING_SUB

    def ring_run(a, b):
        i0, i1 = int(round(a * sub)), int(round(b * sub))
        idx = [k % (n * sub) for k in range(i0, i1 + 1)]
        return ring[idx]

    return ring, ring_run


def _nearest(px, py, poly):
    """Distance to an open polyline and the arc fraction (0..1) of the nearest point."""
    best = np.full(px.shape, np.inf)
    frac = np.zeros(px.shape)
    seg = np.linalg.norm(np.diff(poly, axis=0), axis=1)
    cum = np.concatenate([[0], np.cumsum(seg)])
    for i in range(len(poly) - 1):
        a, b = poly[i], poly[i + 1]
        ab = b - a
        t = np.clip(((px - a[0]) * ab[0] + (py - a[1]) * ab[1]) / max(ab @ ab, 1e-9), 0, 1)
        qx, qy = a[0] + ab[0] * t, a[1] + ab[1] * t
        d = np.hypot(px - qx, py - qy)
        m = d < best
        best[m] = d[m]
        frac[m] = (cum[i] + t[m] * seg[i]) / cum[-1]
    return best, frac


TRENCH_OFFSET = 5.2   # m outside the croa edge: a narrow berm between the bank's foot and the trench
TRENCH_HALF = 1.5     # half width at the top
BANK_H = 1.0          # crest height before the stretch modulations; with it the bank holds ~54 m3 against
                      # ~47 m3 dug from the trench (x1.17, loose fresh earth), Iria 16-12: no more than the trench gives


def bank_lines():
    """Centre lines of the bank (1.5 m outside the croa edge) and of the trench, and the croa centre."""
    ring, ring_run = build_mods()
    c = ring.mean(axis=0)
    bank = ring_run(BANK_FROM, BANK_TO)
    out = bank - c
    bank = bank + out / np.linalg.norm(out, axis=1, keepdims=True) * 1.5
    trench = ring_run(TRENCH_FROM, TRENCH_TO)
    out = trench - c
    trench = trench + out / np.linalg.norm(out, axis=1, keepdims=True) * TRENCH_OFFSET
    return bank, trench, c


def _along(poly, rng, n, lo=0.0, hi=1.0):
    """n random points on a polyline (arc fractions lo..hi) with the outward unit normal there."""
    seg = np.linalg.norm(np.diff(poly, axis=0), axis=1)
    cum = np.concatenate([[0], np.cumsum(seg)])
    s = rng.uniform(lo, hi, n) * cum[-1]
    i = np.clip(np.searchsorted(cum, s) - 1, 0, len(poly) - 2)
    t = (s - cum[i]) / np.maximum(seg[i], 1e-9)
    p = poly[i] + (poly[i + 1] - poly[i]) * t[:, None]
    tang = (poly[i + 1] - poly[i]) / np.maximum(seg[i], 1e-9)[:, None]
    return p, np.stack([tang[:, 1], -tang[:, 0]], 1)


def earthworks(x, y, z):
    """Year 1: no parapet added on top of today's relief except a fresh bank on the south-east
    arc (varying height, as built in stretches) and a trench being dug outside it."""
    import build
    ring, _ = build_mods()
    d_ring, inside = build.poly_dist(x, y, ring)
    if not RECINTO:   # year 1: today's relief untouched, nothing dug yet
        return z, d_ring, inside, np.zeros_like(z), np.zeros_like(z)
    bank, trench, c = bank_lines()
    db, fb = _nearest(x, y, bank)
    h = BANK_H * np.clip(fb / 0.12, 0, 1) * np.clip((1 - fb) / 0.06, 0, 1)
    h *= 0.75 + 0.25 * np.sin(fb * 23.0)  # stretches at different stages
    h *= np.where(fb > 0.72, 0.45, 1.0)   # the part nearest the gate only just begun
    h *= 0.8 + 0.2 * np.sin(fb * 71.0 + 1.3) * np.sin(fb * 37.0)  # dumped basket by basket: lumpy crest
    # Asymmetric section: steeper on the outside (towards the trench) than inside.
    outside = np.hypot(x - c[0], y - c[1]) > np.hypot(bank[:, 0].mean() - c[0], bank[:, 1].mean() - c[1])
    prof = np.clip(1 - (db / np.where(outside, 1.5, 2.4)) ** 2, 0, 1) ** 0.45
    z = z + h * prof
    # Basket loads tipped on the bank and its toes, not yet rammed flat: separate lumps, with
    # their own random stream so the rest of the scene does not move.
    rng = np.random.default_rng(3101)
    nl = 260
    p, nrm = _along(bank, rng, nl, 0.04, 0.97)
    nrm *= np.sign(((p - c) * nrm).sum(1))[:, None]          # pointing outwards
    off = rng.normal(0.0, 1.1, nl)
    p = p + nrm * off[:, None]
    rad = rng.uniform(0.25, 0.6, nl)
    hl = rng.uniform(0.08, 0.28, nl) * np.where(np.abs(off) > 1.6, 0.7, 1.0)
    lump = np.zeros_like(z)
    for k in range(nl):
        dd = (x - p[k, 0]) ** 2 + (y - p[k, 1]) ** 2
        lump = np.maximum(lump, hl[k] * np.exp(-dd / (rad[k] ** 2)))
    lump *= np.clip(fb / 0.08, 0, 1) * np.clip((1 - fb) / 0.03, 0, 1) * (db < 3.4)
    z = z + lump
    # The trench is dug right at the outer foot of the bank, where its earth comes from: steep
    # sides, a rough floor and ragged ends where the digging has got to.
    dt, ft = _nearest(x, y, trench)
    taper = np.clip(np.minimum(ft, 1 - ft) / 0.05, 0, 1)
    floor = 1.15 + 0.15 * np.sin(ft * 90.0) * np.sin(ft * 41.0 + 0.7)
    walls = np.clip((TRENCH_HALF - dt) / 0.4, 0, 1) ** 1.5
    dig = floor * walls * taper
    z = z - dig
    fresh = np.maximum(np.clip((2.1 - db) / 0.5, 0, 1) * (h > 0.08), np.clip((TRENCH_HALF + 0.5 - dt) / 0.5, 0, 1) * (taper > 0))
    fresh = np.maximum(fresh, np.clip(lump / 0.08, 0, 1))
    # Darker earth: the turf and topsoil cut first (in clods on the bank) and the damp trench floor.
    clod = np.clip((np.sin(x * 2.3 + np.sin(y * 1.7) * 2.0) * np.sin(y * 2.9 - x * 0.8) - 0.35) * 3.0, 0, 1)
    clod = np.maximum(clod, np.clip((np.sin(x * 4.1 - y * 1.3) * np.sin(y * 3.7 + x * 2.2) - 0.55) * 4.0, 0, 1))
    dark = np.maximum(np.clip(dig / 0.25, 0, 1), clod * fresh * 0.75)
    return z, d_ring, inside, fresh, dark


def build_terrain(near, far, mat):
    """Same tiers as build.build_terrain, with the year-1 earthworks and masks: trodden earth
    where people work, heath over the rest of the croa, and almost no fields."""
    import build
    import geo
    import planta
    objs = []
    tiers = [(130.0, 0.4, None), (900.0, 4.0, 126.0), (9000.0, 60.0, 880.0)]
    work = [(HOUSE[0], HOUSE[1], 5.5), (FRAME[0], FRAME[1], 5.5), (HEARTH[0], HEARTH[1], 6.0), (PIT[0], PIT[1], 3.0),
            (LOGS[0], LOGS[1], 4.5), (THATCH_HEAP[0], THATCH_HEAP[1], 3.0)] + \
           [(sx, sy, 4.0) for sx, sy, _h in SHELTERS] + [(hx, hy, r + 0.5) for hx, hy, r, _h in STONE_HEAPS] + \
           [(PEN[0], PEN[1], PEN[2] + 1.5), (FIREWOOD[0], FIREWOOD[1], 2.5)]
    if RECINTO:
        work += [(hx, hy, r + 3.2) for hx, hy, r in HOUSES_Y10]
    gx0, gy0 = geo.ortho_px_to_local(*planta.GATE)
    lanes = [np.array([[gx0, gy0], [gx0 + 1, gy0 + 10], [HEARTH[0], HEARTH[1]], [PEN[0], PEN[1] - 6]]),
             np.array([[HEARTH[0], HEARTH[1]], [HOUSE[0], HOUSE[1]]]),
             np.array([[gx0, gy0], [gx0 + 12, gy0 - 20], [gx0 + 30, gy0 - 45], [gx0 + 60, gy0 - 70],
                       [gx0 + 110, gy0 - 95], [gx0 + 170, gy0 - 105]])]
    for k, (half, step, hole) in enumerate(tiers):
        n = int(2 * half / step) + 1
        xs = np.linspace(-half, half, n)
        X, Y = np.meshgrid(xs, xs)
        Z = build.terrain_height(near, far, X, Y)
        fresh = np.zeros(X.shape)
        dark = np.zeros(X.shape)
        if k < 2:
            Z, d, inside, fresh, dark = earthworks(X, Y, Z)
        else:
            inside = np.zeros(X.shape, bool)
        if hole is not None:
            Z = np.where((np.abs(X) < hole) & (np.abs(Y) < hole), Z - 2.5, Z)
        gy, gx = np.gradient(Z, step)
        slope = np.arctan(np.hypot(gx, gy)) / (math.pi / 2)
        dist = np.hypot(X, Y)
        wobble = np.sin(X * 0.9 + np.cos(Y * 0.7) * 2) * 0.8 + np.sin(Y * 1.7 - X * 0.4) * 0.4
        trodden = np.zeros(X.shape)
        for wx, wy, r in work:
            trodden = np.maximum(trodden, np.clip(1 - (np.hypot(X - wx, Y - wy) + wobble - r) / 2.5, 0, 1))
        for ln in lanes:
            ld, _ = build.poly_dist(X, Y, ln, closed=False)
            trodden = np.maximum(trodden, np.clip(1 - (ld + wobble * 0.4) / 1.6, 0, 1) * 0.95)
        trodden = np.maximum(trodden, fresh)
        # Fields: the founders have none of their own yet; a few plots far down the valley
        # stand for other communities (reconstruction).
        seeds = RNG.uniform(-700, 700, (500, 2))
        keep = RNG.uniform(size=500)
        flat = np.stack([X.ravel(), Y.ravel()], 1)
        best = np.full(len(flat), np.inf)
        idx = np.zeros(len(flat), int)
        for s in range(0, 500, 100):
            dd = ((flat[:, None, :] - seeds[None, s:s + 100, :]) ** 2).sum(-1)
            a = dd.argmin(1)
            v = dd[np.arange(len(flat)), a]
            better = v < best
            best[better] = v[better]
            idx[better] = a[better] + s
        field = ((dist > 420) & (dist < 900) & (slope < 0.09) & (keep[idx].reshape(X.shape) < 0.18)).astype(float)
        fieldkey = ((idx * 0.6180339) % 1.0).reshape(X.shape)
        heath = np.clip((slope - 0.25) * 3, 0, 1) * (dist > 60) * 0.7
        heath = np.maximum(heath, inside * (1 - trodden) * 0.75)
        # Rough heath and gorse on the slopes round the hill, with grazed patches (year 1: no
        # managed pasture yet).
        if k < 2:
            d_out, _ = build.poly_dist(X, Y, build.ring_local())
            patch = np.sin(X / 9.0 + np.cos(Y / 7.0)) * np.cos(Y / 11.0 - X / 17.0)
            rough = (~inside) & (d_out < 90) & (patch > -0.35)
            heath = np.maximum(heath, rough * np.clip(patch + 0.6, 0, 1) * 0.6 * (1 - trodden))
        if MOOR_TINT:
            # the ground of the heath between the oak groves: dark, not lawn green
            d_out2, _ = build.poly_dist(X, Y, build.ring_local())
            heath = np.maximum(heath, moor_mask(X, Y, ground=True) * np.clip((d_out2 - 28) / 12, 0, 1)
                               * 0.85 * (1 - trodden) * (1 - field))
        attrs = {"slope": slope, "trodden": trodden, "field": field, "fieldkey": fieldkey, "heath": heath,
                 "fresh": fresh.astype(float), "dark": dark.astype(float)}
        if MOOR_TINT:
            attrs["burnt"] = burnt_mask(X, Y) * (1 - field)
        verts = np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1)
        ob = build.new_mesh_object(f"terrain_{k}", verts, build.grid_faces(n, n), mats=[mat], smooth=True)
        for name, arr in attrs.items():
            a = ob.data.attributes.new(name, "FLOAT", "POINT")
            a.data.foreach_set("value", arr.astype(np.float32).ravel())
        objs.append((ob, X, Y, Z, attrs, step))
        print(f"terrain tier {k}: {n}x{n}")
    return objs


# ----------------------------------------------------------------------------- materials
def mat_tinted(name, tint, rough=0.85):
    """Vertex colour multiplied by a tint (golden new straw on the grey tufts of assets.py)."""
    import build
    m, nt, bsdf = build.mat_nodes(name)
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = "col"
    mm = nt.nodes.new("ShaderNodeMix")
    mm.data_type = "RGBA"
    mm.blend_type = "MULTIPLY"
    mm.inputs["Factor"].default_value = 1.0
    mm.inputs[7].default_value = (*tint, 1)
    nt.links.new(a.outputs["Color"], mm.inputs[6])
    nt.links.new(mm.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    return m


def mat_ground_y1():
    """build.mat_ground with freshly dug earth (attribute 'fresh'): the yellow-brown weathered
    granite (xabre) of the bank and the trench, colour by eye."""
    import build
    m = build.mat_ground()
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    link = bsdf.inputs["Base Color"].links[0]
    src = link.from_socket
    nt.links.remove(link)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 1.2, 6, 0.6, tc.outputs["Object"])
    soil = build.ramp(nt, n1.outputs["Fac"], [(0.3, (0.17, 0.12, 0.07)), (0.7, (0.27, 0.19, 0.10))])
    # Turf, topsoil clods and the damp trench floor (attribute 'dark'): dark humic brown.
    n2 = build.noise(nt, 4.0, 4, 0.7, tc.outputs["Object"])
    humus = build.ramp(nt, n2.outputs["Fac"], [(0.35, (0.028, 0.021, 0.015)), (0.65, (0.06, 0.044, 0.028))])
    earth = build.mix(nt, build.attr(nt, "dark"), soil.outputs["Color"], humus.outputs["Color"])
    fm = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(build.attr(nt, "fresh"), fm.inputs["Value"])
    fm.inputs["From Min"].default_value = 0.2
    fm.inputs["From Max"].default_value = 0.8
    nt.links.new(build.mix(nt, fm.outputs["Result"], src, earth), bsdf.inputs["Base Color"])
    return m


def mat_daub():
    """Fresh clay daub over wattle: light grey-brown, hand-smoothed, mud splashes low down
    (vertex colour carries the splash and the patchiness)."""
    import build
    m, nt, bsdf = build.mat_nodes("daub")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 2.5, 6, 0.6, tc.outputs["Object"])
    n2 = build.noise(nt, 14.0, 4, 0.5, tc.outputs["Object"])
    vc = nt.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "col"
    r = build.ramp(nt, n1.outputs["Fac"], [(0.35, (0.75, 0.72, 0.66)), (0.65, (1.05, 1.0, 0.92))])
    mm = nt.nodes.new("ShaderNodeMix")
    mm.data_type = "RGBA"
    mm.blend_type = "MULTIPLY"
    mm.inputs["Factor"].default_value = 1.0
    nt.links.new(vc.outputs["Color"], mm.inputs[6])
    nt.links.new(r.outputs["Color"], mm.inputs[7])
    nt.links.new(mm.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.95
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.5
    nt.links.new(n2.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def mat_wood(name, col, rough=0.85):
    import build
    m, nt, bsdf = build.mat_nodes(name)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 6.0, 5, 0.6, tc.outputs["Object"])
    r = build.ramp(nt, n1.outputs["Fac"], [(0.3, tuple(c * 0.75 for c in col)), (0.7, tuple(c * 1.15 for c in col))])
    nt.links.new(r.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    return m


def mat_pottery():
    """Hand-made pots fired in a bonfire (Iria, 16-12, point b): brown to black, with the
    darker and lighter clouds that an open firing leaves, never an even pale buff."""
    import build
    m, nt, bsdf = build.mat_nodes("pot")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 3.5, 4, 0.55, tc.outputs["Object"])
    r = build.ramp(nt, n1.outputs["Fac"], [(0.30, (0.022, 0.018, 0.015)), (0.48, (0.05, 0.035, 0.025)),
                                           (0.60, (0.11, 0.065, 0.038)), (0.72, (0.17, 0.095, 0.05))])
    nt.links.new(r.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.62
    return m


def mat_basket():
    """Wicker: horizontal bands of withies (object Z) over a little noise, so a lidded basket
    does not read as a pale pot."""
    import build
    m, nt, bsdf = build.mat_nodes("basket")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    wv = nt.nodes.new("ShaderNodeTexWave")
    wv.wave_type = "BANDS"
    wv.bands_direction = "Z"
    wv.inputs["Scale"].default_value = 60.0
    wv.inputs["Distortion"].default_value = 2.0
    nt.links.new(tc.outputs["Object"], wv.inputs["Vector"])
    r = build.ramp(nt, wv.outputs["Fac"], [(0.2, (0.05, 0.035, 0.018)), (0.8, (0.15, 0.10, 0.05))])
    nt.links.new(r.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.9
    return m


BARK = np.array([0.038, 0.032, 0.026])
BARK_BARE = np.array([0.15, 0.10, 0.06])
OAK_FRESH = np.array([0.44, 0.31, 0.17])


def hewn(parts, p0, p1, r, rng, taper=1.0, wedge=None, key="hewn"):
    """A length of oak cut with an axe, no saw (trabajo-tiempos-y-rendimientos.md §6; Iria,
    16-12, point a): each end is a blunt wedge of two chopped faces meeting at a ridge, in fresh
    pale wood; the sides keep their dark bark, with a few places where it has come off. With
    wedge=(a0, a1) the section is a split billet (a pie slice of the log: two split faces in pale
    wood and the arc in bark). All from the caller's rng."""
    p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
    d = p1 - p0
    L = float(np.linalg.norm(d))
    d /= L
    e1 = np.cross(d, [0, 0, 1.0])
    if np.linalg.norm(e1) < 1e-6:
        e1 = np.array([1.0, 0, 0])
    e1 /= np.linalg.norm(e1)
    e2 = np.cross(d, e1)
    if wedge is None:
        n = 12
        ang = np.linspace(0, 2 * math.pi, n, endpoint=False)
        sec = [(r * (1 + 0.06 * rng.normal()) * math.cos(a), r * (1 + 0.06 * rng.normal()) * math.sin(a)) for a in ang]
        bark_edge = [True] * n
    else:
        a0, a1 = wedge
        arc = np.linspace(a0, a1, 5)
        sec = [(0.0, 0.0)] + [(r * math.cos(a), r * math.sin(a)) for a in arc]
        bark_edge = [False] + [True] * 4 + [False]
    sec = np.array(sec)
    m = len(sec)
    cen = sec.mean(0)
    chop = [rng.uniform(0, math.pi), rng.uniform(0, math.pi)]   # direction across each ridge
    slope = [rng.uniform(0.7, 1.1), rng.uniform(0.7, 1.1)]

    def end_off(k, q):
        """How far back from the end the chopped surface is at section point q."""
        nrm = np.array([math.cos(chop[k]), math.sin(chop[k])])
        return slope[k] * abs(float((q - cen) @ nrm))

    def P(t_axial, q, scale):
        return p0 + d * t_axial + (e1 * q[0] + e2 * q[1]) * scale

    # Sides: one strip per section edge with its own vertices (bark or split wood).
    for i in range(m):
        j = (i + 1) % m
        qa, qb = sec[i], sec[j]
        is_bark = bark_edge[i]
        v = [P(end_off(0, qa), qa, 1.0), P(end_off(0, qb), qb, 1.0),
             P(L - end_off(1, qb), qb, taper), P(L - end_off(1, qa), qa, taper)]
        if is_bark:
            c = BARK_BARE if rng.uniform() < 0.18 else BARK * rng.uniform(0.8, 1.25)
        else:
            c = OAK_FRESH * rng.uniform(0.75, 1.0)
        cols = np.tile(c, (4, 1)) * rng.uniform(0.85, 1.1, (4, 1))
        parts.add(key, v, [[0, 1, 2, 3]], cols)
    # Chopped ends: a fan from the ridge in fresh, pale wood.
    for k, (t_end, sc, sgn) in enumerate(((0.0, 1.0, 1.0), (L, taper, -1.0))):
        v = [P(t_end, cen, sc)] + [P(t_end + sgn * end_off(k, q), q, sc) for q in sec]
        f = [[0, 1 + (i + 1) % m, 1 + i] if sgn > 0 else [0, 1 + i, 1 + (i + 1) % m] for i in range(m)]
        cols = np.tile(OAK_FRESH, (len(v), 1)) * rng.uniform(0.8, 1.05, (len(v), 1))
        cols[1:] *= 0.8   # the outer rim darker: sapwood and bark edge
        parts.add(key, v, f, cols)


def camp_fire_xy(cx, cy, heading_deg, wind_deg, length=3.6):
    """Where the small fire of a shelter goes (Iria, 16-12, point c): about 2 m out from the
    mouth, and moved to the side the smoke drifts to, so the smoke goes past the shelter and
    not into the heather of its cover."""
    h = math.radians(heading_deg)
    ax = np.array([math.cos(h), math.sin(h)])
    sx = np.array([-ax[1], ax[0]])
    w = np.array([math.cos(math.radians(wind_deg)), math.sin(math.radians(wind_deg))])
    side = 1.4 * (1.0 if float(w @ sx) >= 0 else -1.0)
    q = np.array([cx, cy]) + ax * (length / 2 + 2.0) + sx * side
    return float(q[0]), float(q[1])


def mat_fire():
    import build
    m, nt, bsdf = build.mat_nodes("fire")
    bsdf.inputs["Base Color"].default_value = (1.0, 0.35, 0.05, 1)
    bsdf.inputs["Emission Color"].default_value = (1.0, 0.38, 0.08, 1)
    bsdf.inputs["Emission Strength"].default_value = 1.2
    return m


def mat_smoke(density=0.5):
    """Wood smoke column: noise in object space, widening and thinning with height, drifting
    downwind (+x of the object)."""
    import build
    m, nt, _bsdf = build.mat_nodes("smoke")
    nt.nodes.remove(nt.nodes["Principled BSDF"])
    out = nt.nodes["Material Output"]
    vol = nt.nodes.new("ShaderNodeVolumePrincipled")
    vol.inputs["Color"].default_value = (0.42, 0.41, 0.42, 1)
    vol.inputs["Absorption Color"].default_value = (0.25, 0.24, 0.23, 1)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Object"], sep.inputs[0])
    L = nt.links

    def math_node(op, a, b=None):
        nd = nt.nodes.new("ShaderNodeMath")
        nd.operation = op
        for i, v in enumerate((a, b)):
            if v is None:
                continue
            if isinstance(v, (int, float)):
                nd.inputs[i].default_value = v
            else:
                L.new(v, nd.inputs[i])
        return nd.outputs[0]

    zz = sep.outputs[2]
    # Drift: the axis moves downwind with height (bent plume).
    drift = math_node("MULTIPLY", math_node("POWER", math_node("MAXIMUM", zz, 0.0), 1.5), 0.30)
    dx = math_node("SUBTRACT", sep.outputs[0], drift)
    r = math_node("SQRT", math_node("ADD", math_node("MULTIPLY", dx, dx),
                                    math_node("MULTIPLY", sep.outputs[1], sep.outputs[1])))
    width = math_node("ADD", 0.25, math_node("MULTIPLY", zz, 0.32))
    core = math_node("MAXIMUM", math_node("SUBTRACT", 1.0, math_node("DIVIDE", r, width)), 0.0)
    fade = math_node("EXPONENT", math_node("MULTIPLY", zz, -0.28))
    nz = build.noise(nt, 1.6, 6, 0.65, tc.outputs["Object"])
    nzr = nt.nodes.new("ShaderNodeMapRange")
    L.new(nz.outputs["Fac"], nzr.inputs["Value"])
    nzr.inputs["From Min"].default_value = 0.38
    nzr.inputs["From Max"].default_value = 0.72
    dens = math_node("MULTIPLY", math_node("MULTIPLY", core, fade), nzr.outputs["Result"])
    L.new(math_node("MULTIPLY", dens, density), vol.inputs["Density"])
    L.new(vol.outputs[0], out.inputs["Volume"])
    return m


# ----------------------------------------------------------------------------- builders
def lathe(profile, seg=20, jitter=0.0, seed=0):
    """Surface of revolution from (r, z) pairs, open at the top. Returns verts, faces."""
    rng = np.random.default_rng(seed)
    v, f = [], []
    for i, (r, z) in enumerate(profile):
        for j in range(seg):
            a = 2 * math.pi * j / seg
            rr = r * (1 + jitter * rng.normal())
            v.append([rr * math.cos(a), rr * math.sin(a), z])
    for i in range(len(profile) - 1):
        for j in range(seg):
            j1 = (j + 1) % seg
            f.append([i * seg + j, i * seg + j1, (i + 1) * seg + j1, (i + 1) * seg + j])
    v.append([0, 0, profile[0][1]])
    c = len(v) - 1
    f += [[c, (j + 1) % seg, j] for j in range(seg)]
    return np.array(v), f


def cylinder(p0, p1, r0, r1, sides=10):
    import creatures
    buf = creatures.Buf()
    creatures.loft(buf, [np.asarray(p0, float), np.asarray(p1, float)], np.array([r0, r1]), np.array([r0, r1]), 0,
                   (0.5, 0.5, 0.5), sides=sides, ref=(0, 0, 1) if abs(p1[2] - p0[2]) < 0.9 * np.linalg.norm(
                       np.subtract(p1, p0)) else (1, 0, 0))
    v, f, _m, _c = buf.arrays()
    return v, f


class Parts:
    """Collects meshes per material and builds one object per material at the end."""

    def __init__(self):
        self.v, self.f, self.n = {}, {}, {}

    def add(self, key, v, f, colours=None):
        v = np.asarray(v, float)
        self.v.setdefault(key, []).append((v, colours))
        base = self.n.get(key, 0)
        self.f.setdefault(key, []).extend([[base + i for i in face] for face in f])
        self.n[key] = base + len(v)

    def build(self, mats):
        import build
        for key, chunks in self.v.items():
            verts = np.concatenate([c[0] for c in chunks])
            cols = None
            if any(c[1] is not None for c in chunks):
                cols = np.concatenate([c[1] if c[1] is not None else np.full((len(c[0]), 3), 0.5) for c in chunks])
            build.new_mesh_object(f"y1_{key}", verts, self.f[key], mats=[mats[key]], colors=cols)


def pole(parts, key, p0, p1, r, sides=8):
    v, f = cylinder(p0, p1, r, r * 0.85, sides)
    parts.add(key, v, f)


def daub_house(parts, z_of, cx, cy, R, door_deg):
    """Finished hut: wall of daub over wattle (0.16 m thick) on a ring of posts, door gap.
    Returns the ground level and eave height."""
    zg = min(z_of(cx + R * math.cos(a), cy + R * math.sin(a)) for a in np.linspace(0, 6.28, 16))
    H = 1.75
    seg = 64
    door = math.radians(door_deg)
    half_gap = 0.48 / R
    v, f, cols = [], [], []
    rings = []
    for j in range(seg + 1):
        a = door + half_gap + (2 * math.pi - 2 * half_gap) * j / seg
        wob = 1 + 0.012 * math.sin(a * 7) + 0.008 * math.sin(a * 13 + 1)
        ring = []
        for rr, zz in ((R, -0.2), (R, H * 0.2), (R * 1.004, H * 0.6), (R * 0.995, H), (R - 0.16, H),
                       (R - 0.16, -0.2)):
            ring.append(len(v))
            v.append([cx + rr * wob * math.cos(a), cy + rr * wob * math.sin(a), zg + zz])
            splash = np.clip((0.4 - zz) / 0.45, 0, 1)
            base = np.array([0.25, 0.20, 0.145]) * (1 + 0.06 * math.sin(a * 5 + zz * 3))
            cols.append(base * (1 - 0.45 * splash))
        rings.append(ring)
    for j in range(seg):
        a, b = rings[j], rings[j + 1]
        for k in range(len(a) - 1):
            f.append([a[k], b[k], b[k + 1], a[k + 1]])
    for ring in (rings[0], rings[-1]):  # door jambs
        f.append(ring[::-1])
    parts.add("daub", v, f, np.array(cols))
    # Door posts and lintel, fresh oak.
    for s in (-1, 1):
        a = door + s * half_gap
        p = np.array([cx + (R - 0.08) * math.cos(a), cy + (R - 0.08) * math.sin(a)])
        pole(parts, "wood", (*p, zg - 0.1), (*p, zg + H + 0.05), 0.07)
    return zg, H


def frame_house(parts, z_of, cx, cy, R, rng, door_deg=-120.0):
    """Second hut, already lived in (past 55 % of the work, P65 and construccion.md §6.1 option
    3): posts, wall plate and the heather roof on, wattle woven all round, and the daub done on
    a bit more than half the wall; the rest shows bare wattle, with a stretch of fresh, darker
    daub in between. Returns the ground level and eave height. `rng` is not used (the main
    stream must not move)."""
    zg = min(z_of(cx + R * math.cos(a), cy + R * math.sin(a)) for a in np.linspace(0, 6.28, 16))
    H = 1.75
    door = math.radians(door_deg)
    half_gap = 0.48 / R
    for a in np.linspace(0, 2 * math.pi, 10, endpoint=False) + 0.2:
        p = (cx + (R - 0.06) * math.cos(a), cy + (R - 0.06) * math.sin(a))
        pole(parts, "wood", (*p, zg - 0.3), (*p, zg + H + 0.08), 0.085)
    plate = [(cx + R * math.cos(a), cy + R * math.sin(a), zg + H + 0.03) for a in np.linspace(0, 2 * math.pi, 41)]
    for p0, p1 in zip(plate[:-1], plate[1:]):
        pole(parts, "wood", p0, p1, 0.06, sides=6)
    wrng = np.random.default_rng(3402)
    arc = [(cx + (R - 0.03) * math.cos(a), cy + (R - 0.03) * math.sin(a))
           for a in np.linspace(door + half_gap, door + 2 * math.pi - half_gap, 70)]
    wattle(parts, lambda x, y: zg, arc, False, H, lambda z: 1.0, wrng, post_gap=0.3, rod_gap=0.05)
    # Daub: dry and pale on the first part of the ring, fresh and dark on the next, bare after.
    seg = 72
    v, f, cols = [], [], []
    for j in range(seg + 1):
        t = j / seg
        a = door + half_gap + (2 * math.pi - 2 * half_gap) * t
        if t < 0.52 or DAUB_DONE:
            h, c = H, np.array([0.25, 0.20, 0.145])
        elif t < 0.70:
            h, c = H * (0.45 + 0.35 * math.sin(t * 40) ** 2), np.array([0.15, 0.115, 0.08])
        else:
            h, c = -0.15, np.array([0.15, 0.115, 0.08])
        wob = 1 + 0.01 * math.sin(a * 7)
        for rr in (R + 0.05, R - 0.11):
            for zz in (-0.2, h):
                v.append([cx + rr * wob * math.cos(a), cy + rr * wob * math.sin(a), zg + zz])
                splash = np.clip((0.4 - zz) / 0.45, 0, 1) if zz > -0.2 else 1.0
                cols.append(c * (1 - 0.35 * splash) * (1 + 0.05 * math.sin(a * 5 + zz * 3)))
    for j in range(seg):
        b, n = 4 * j, 4 * (j + 1)
        f += [[b, n, n + 1, b + 1], [b + 3, n + 3, n + 2, b + 2], [b + 1, n + 1, n + 3, b + 3]]
    parts.add("daub", v, f, np.array(cols))
    for sgn in (-1, 1):
        a = door + sgn * half_gap
        p = np.array([cx + (R - 0.03) * math.cos(a), cy + (R - 0.03) * math.sin(a)])
        pole(parts, "wood", (*p, zg - 0.1), (*p, zg + H + 0.05), 0.07)
    # A basket of clay at the end of the fresh daub.
    a = door + half_gap + (2 * math.pi - 2 * half_gap) * 0.72
    x_, y_ = cx + (R + 0.6) * math.cos(a), cy + (R + 0.6) * math.sin(a)
    v, f = lathe([(0.0, 0.0), (0.2, 0.0), (0.26, 0.22), (0.24, 0.30)], seg=14)
    parts.add("basket", v + [x_, y_, z_of(x_, y_)], f)
    v, f = lathe([(0.0, 0.26), (0.22, 0.25), (0.24, 0.24)], seg=14)
    parts.add("clay", v + [x_, y_, z_of(x_, y_)], [face[::-1] for face in f])
    return zg, H


def shelter_camp(parts, stones, fires, z_of, cx, cy, heading_deg, rng, length=3.6, half=1.6, wind_deg=160.0):
    """What makes a shelter read as the place a family sleeps: a bed of bracken and heather inside
    the open mouth with hides and a rolled cloak on it, a small fire in a ring of stones in front,
    a pot by the fire and a jar at the mouth. All a reconstruction (P64)."""
    from paleta import col
    h = math.radians(heading_deg)
    ax = np.array([math.cos(h), math.sin(h)])
    sx = np.array([-ax[1], ax[0]])
    z0 = z_of(cx, cy)

    def Q(u, s_):
        q = np.array([cx, cy]) + ax * u + sx * s_
        return q[0], q[1]
    # Bed of bracken and heather filling the floor, thicker at the back, and spilling out over the
    # mouth where the light reaches it (Iria, 16-12, point f: the bed has to be seen). Dry
    # bracken is russet; heather brown; a little green from the last cut.
    nu, ns = 12, 7
    u0, u1 = -length / 2 + 0.1, length / 2 + 0.32
    v, f, cl = [], [], []
    for i in range(nu + 1):
        u = u0 + (u1 - u0) * i / nu
        for j in range(ns + 1):
            s_ = (j / ns * 2 - 1) * (half - 0.3)
            x_, y_ = Q(u, s_)
            hump = 0.20 * (1 - (abs(s_) / half) ** 2) * (1 - 0.3 * i / nu) + 0.035 * rng.normal()
            if i == nu:
                hump *= 0.4   # the front edge, against the kerb pole
            v.append([x_, y_, z_of(x_, y_) + 0.02 + max(hump, 0.0)])
            k = rng.uniform()
            cl.append(np.array([0.25, 0.12, 0.05]) if k < 0.45 else
                      (np.array([0.14, 0.095, 0.06]) if k < 0.85 else np.array([0.08, 0.095, 0.035])))
    for i in range(nu):
        for j in range(ns):
            a = i * (ns + 1) + j
            f.append([a, a + 1, a + ns + 2, a + ns + 1])
    parts.add("brush", v, f, np.array(cl) * rng.uniform(0.8, 1.2, (len(cl), 1)))
    # A pole along the front keeps the litter in (reconstruction).
    a0 = np.array([*Q(u1 + 0.05, -(half - 0.25)), 0.0])
    a1 = np.array([*Q(u1 + 0.05, half - 0.25), 0.0])
    a0[2] = z_of(a0[0], a0[1]) + 0.06
    a1[2] = z_of(a1[0], a1[1]) + 0.06
    hewn(parts, a0, a1, 0.07, rng)
    # Two hides and a rolled cloak on the bed, towards the mouth where they catch the light.
    for (u, s_, r, c) in ((1.05, -0.35, 0.5, np.array([0.42, 0.36, 0.27])),
                          (1.45, 0.45, 0.42, np.array([0.20, 0.14, 0.09]))):
        x_, y_ = Q(u, s_)
        n = 14
        vv = [[x_, y_, z_of(x_, y_) + 0.24]]
        cc = [c]
        for k in range(n):
            a = 2 * math.pi * k / n
            rr = r * (1 + 0.2 * math.cos(3 * a + u) + 0.06 * rng.normal())
            px, py = x_ + rr * math.cos(a) * 1.25, y_ + rr * math.sin(a) * 0.8
            vv.append([px, py, z_of(px, py) + 0.14])
            cc.append(c * rng.uniform(0.8, 1.15))
        parts.add("hide_cloth", np.array(vv), [[0, 1 + k, 1 + (k + 1) % n] for k in range(n)], np.array(cc))
    a0 = np.array([*Q(0.4, -0.55), 0.0])
    a1 = np.array([*Q(0.4, 0.55), 0.0])
    a0[2] = z_of(a0[0], a0[1]) + 0.30
    a1[2] = z_of(a1[0], a1[1]) + 0.30
    v, f = cylinder(a0, a1, 0.13, 0.13, 10)
    parts.add("hide_cloth", v, f, np.tile(col("pardo rojizo"), (len(v), 1)))
    # Fire about 2 m out from the mouth, on the side the smoke drifts to (Iria, point c).
    fx, fy = camp_fire_xy(cx, cy, heading_deg, wind_deg, length)
    fz = z_of(fx, fy)
    for a in np.linspace(0, 2 * math.pi, 8, endpoint=False):
        stones.append(([fx + 0.38 * math.cos(a), fy + 0.38 * math.sin(a), fz - 0.04],
                       [rng.normal(0, 0.2), rng.normal(0, 0.2), a], rng.uniform(0.13, 0.18)))
    for dx, dy, fr in ((0.0, 0.0, 0.05), (0.05, 0.03, 0.035), (-0.04, 0.03, 0.03)):
        v, f = lathe([(fr, 0.0), (fr * 0.7, fr * 1.4), (fr * 0.25, fr * 2.6), (0.0, fr * 3.2)], seg=8,
                     jitter=0.15, seed=int(rng.integers(1 << 30)))
        parts.add("fire", v + [fx + dx, fy + dy, fz + 0.04], f)
    for k in range(5):   # burnt sticks
        a = rng.uniform(0, 6.28)
        p0 = np.array([fx + 0.05 * math.cos(a), fy + 0.05 * math.sin(a), fz + 0.03])
        p1 = np.array([fx + 0.32 * math.cos(a), fy + 0.32 * math.sin(a), fz + 0.06])
        v, f = cylinder(p0, p1, 0.025, 0.025, 5)
        parts.add("logs", v, f)
    fires.append((fx, fy, fz))
    # The cooking pot by the fire, on the side away from the shelter.
    px, py = fx + 0.55 * math.cos(h) - 0.2 * sx[0], fy + 0.55 * math.sin(h) - 0.2 * sx[1]
    r_ = 0.15
    v, f = lathe([(0.0, 0.0), (r_ * 0.6, 0.0), (r_, r_ * 0.9), (r_ * 0.95, r_ * 1.7), (r_ * 0.7, r_ * 2.1),
                  (r_ * 0.78, r_ * 2.25)], seg=14)
    parts.add("pot", v + [px, py, z_of(px, py) - 0.02], f)


def shelter(parts, brush_pts, z_of, cx, cy, heading_deg, rng, length=3.6, half=1.6, ridge=1.5):
    """A-frame of leaning poles on a ridge pole held by two forked posts, covered with heather
    and bracken; one end open. Adds scattered brush instances on the cover (brush_pts)."""
    h = math.radians(heading_deg)
    ax = np.array([math.cos(h), math.sin(h)])
    sx = np.array([-ax[1], ax[0]])
    z0 = z_of(cx, cy)

    def P(u, s, z):
        q = np.array([cx, cy]) + ax * u + sx * s
        return np.array([q[0], q[1], z0 + z])
    # forked posts and ridge pole
    for u in (-length / 2, length / 2):
        pole(parts, "wood", P(u, 0, -0.2), P(u, 0, ridge + 0.15), 0.05)
    pole(parts, "wood", P(-length / 2 - 0.3, 0, ridge + 0.02), P(length / 2 + 0.4, 0, ridge - 0.05), 0.05)
    # leaning poles at the open end
    for s in (-1, 1):
        for u in (length / 2 - 0.05, length / 2 - 0.35):
            pole(parts, "wood", P(u + 0.1, s * (half + 0.15), -0.05), P(u, 0, ridge + 0.12), 0.03, sides=6)
    # Cover: two sloping faces from the ridge to the ground, closed at the back end.
    v, f, cols = [], [], []
    nu, ns = 18, 10
    palette = [np.array([0.11, 0.075, 0.055]), np.array([0.22, 0.10, 0.04]), np.array([0.07, 0.09, 0.035]),
               np.array([0.16, 0.12, 0.07])]
    for side in (-1, 1):
        base = len(v)
        for i in range(nu + 1):
            u = -length / 2 - 0.1 + (length + 0.0) * i / nu
            for j in range(ns + 1):
                t = j / ns
                s = side * (0.05 + half * t)
                z = ridge * (1 - t) + 0.06 * rng.normal() * (0.3 + t)
                q = P(u, s, z)
                q[2] = max(q[2], z_of(q[0], q[1]) + 0.02)
                v.append(q)
                c = palette[rng.integers(0, 4)] * rng.uniform(0.8, 1.2)
                cols.append(c)
                if rng.uniform() < 0.35:
                    brush_pts.append((q, np.array([0.0, math.atan2(ridge, half) * side * 0.8, h + rng.uniform(0, 6.28)])))
        for i in range(nu):
            for j in range(ns):
                a = base + i * (ns + 1) + j
                f.append([a, a + ns + 1, a + ns + 2, a + 1])
    # closed back: a triangle of brush
    b = len(v)
    v += [P(-length / 2 - 0.1, -half - 0.05, 0.0), P(-length / 2 - 0.1, half + 0.05, 0.0), P(-length / 2 - 0.1, 0, ridge)]
    cols += [palette[0], palette[1], palette[0]]
    f.append([b, b + 1, b + 2])
    parts.add("brush", v, f, np.array(cols))
    return (cx, cy, half + 0.3, length / 2 + 0.3, z0)


def stump_variant(seed):
    """Fresh oak stump felled with an axe: grey-brown bark, four or five root buttresses running
    into the ground, and a pale cut top sloping down from the hinge where the trunk broke off.
    Materials: 0 bark, 1 cut wood."""
    rng = np.random.default_rng(seed)
    r = rng.uniform(0.13, 0.26)
    h = rng.uniform(0.25, 0.5)
    seg = 18
    nroot = int(rng.integers(4, 6))
    phase = rng.uniform(0, 2 * math.pi)
    tilt = rng.uniform(0.25, 0.55) * r          # slope of the axe cut across the trunk
    cut_dir = rng.uniform(0, 2 * math.pi)
    prof = [(1.0, -0.12), (1.0, 0.0), (1.0, 0.07), (1.0, 0.2), (1.0, 0.55), (1.0, 1.0)]
    v, f = [], []
    for i, (_one, zf) in enumerate(prof):
        z = zf * h if zf > 0 else zf
        flare = 1 + 0.45 * max(0.0, 1 - max(z, 0) / (0.35 * h)) ** 2
        for j in range(seg):
            ang = 2 * math.pi * j / seg
            root = max(0.0, math.cos(nroot * (ang - phase))) ** 3 if z < 0.35 * h else 0.0
            rr = r * (1 + 0.05 * math.sin(ang * 3 + seed) + 0.03 * rng.normal())
            rr *= flare if z < 0.35 * h else 1.0
            rr += r * 0.6 * root * max(0.0, 1 - max(z, 0) / (0.3 * h))
            zz = z
            if i == len(prof) - 1:
                zz = h - tilt * math.cos(ang - cut_dir) + 0.015 * rng.normal()
            v.append([rr * math.cos(ang), rr * math.sin(ang), zz])
    for i in range(len(prof) - 1):
        for j in range(seg):
            j1 = (j + 1) % seg
            f.append([i * seg + j, i * seg + j1, (i + 1) * seg + j1, (i + 1) * seg + j])
    mi = [0] * len(f)
    top = (len(prof) - 1) * seg
    # Cut face, with a splintered hinge left standing on the side where the tree fell.
    v.append([0, 0, h + 0.01])
    f += [[len(v) - 1, top + j, top + (j + 1) % seg] for j in range(seg)]
    mi += [1] * seg
    hx, hy = math.cos(cut_dir + math.pi) * r * 0.55, math.sin(cut_dir + math.pi) * r * 0.55
    base = len(v)
    zb = h + tilt * 0.55
    for dx, dy in ((-0.06, -0.03), (0.06, -0.03), (0.06, 0.03), (-0.06, 0.03)):
        ca, sa = math.cos(cut_dir), math.sin(cut_dir)
        v.append([hx + dx * -sa + dy * ca, hy + dx * ca + dy * sa, zb])
    v.append([hx, hy, zb + rng.uniform(0.06, 0.14)])
    f += [[base, base + 1, base + 4], [base + 1, base + 2, base + 4], [base + 2, base + 3, base + 4], [base + 3, base, base + 4]]
    mi += [1] * 4
    return np.array(v), f, np.array(mi), np.full((len(v), 3), 0.5)


def chips(seed):
    """A scatter of pale wood chips and bark flakes from the axe, as one small mesh (cut wood)."""
    rng = np.random.default_rng(seed)
    v, f = [], []
    for _ in range(26):
        d = rng.uniform(0.25, 1.0)
        a = rng.uniform(0, 2 * math.pi)
        cx, cy = d * math.cos(a), d * math.sin(a)
        L, W = rng.uniform(0.05, 0.11), rng.uniform(0.02, 0.04)
        t = rng.uniform(0, math.pi)
        ct, st = math.cos(t), math.sin(t)
        b = len(v)
        for sx, sy in ((-L, -W), (L, -W), (L, W), (-L, W)):
            v.append([cx + sx * ct - sy * st, cy + sx * st + sy * ct, 0.01 + rng.uniform(0, 0.015)])
        f.append([b, b + 1, b + 2, b + 3])
    return np.array(v), f, np.zeros(len(f), int), np.full((len(v), 3), 0.5)


def broom(seed):
    """Xesta (broom) in flower: upright green switches with yellow flowers (April-June, bible
    §3.2). Materials: 0 stem, 1 foliage (vertex colour)."""
    import assets
    rng = np.random.default_rng(seed)
    buf = assets.MeshBuf()
    h = rng.uniform(1.2, 2.0)
    for _ in range(26):
        a = rng.uniform(0, 2 * math.pi)
        lean = rng.uniform(0.1, 0.45)
        base = np.array([rng.normal(0, 0.12), rng.normal(0, 0.12), 0.0])
        tip = base + np.array([math.cos(a) * lean * h, math.sin(a) * lean * h, h * rng.uniform(0.7, 1.0)])
        assets._tube(buf, base, tip, 0.012, 0.004, 4, 1, np.array([0.04, 0.07, 0.02]))  # green switch
        for t in np.linspace(0.3, 1.0, 24):
            p = base + (tip - base) * t + rng.normal(0, 0.035, 3)
            s = 0.026 * rng.uniform(0.6, 1.3)
            c = np.array([0.045, 0.08, 0.02]) if rng.uniform() < 0.7 else np.array([0.36, 0.27, 0.025])
            c = c * rng.uniform(0.8, 1.15)
            u = np.array([s, 0, 0])
            w = np.array([0, s * 0.6, s * 0.3])
            buf.add([p - u, p + w, p + u, p - w], [[0, 1, 2, 3]], 1, np.clip(c, 0, 1))
    return buf.arrays()


# ----------------------------------------------------------------------------- dressing (16-12, 2)
def cone_point(cx, cy, R, z_eave, peak, t, a, overhang=0.45):
    """Point on the roof cone of build.roof_cone at slant fraction t (0 eave, 1 apex)."""
    rr = (R + overhang) * (1 - t)
    return np.array([cx + rr * math.cos(a), cy + rr * math.sin(a), z_eave + peak * t - 0.25 * (1 - t) ** 3])


def roof_cap(parts, tufts, cx, cy, R, z_eave, peak, colour, seed, overhang=0.45):
    """Finish of the cone apex, where the thatch courses stop (build.thatch_cone covers t < 0.9):
    a collar of the same material folded over the top, tied at the neck with two twisted withies
    (no metal), and the ends left standing in a short brush. Reconstruction by building logic
    (Butser-type roundhouses); no apex finish is known from a Galician site. Adds tuft instances
    pointing up and out to `tufts` (list of (pos, rot, scale))."""
    rng = np.random.default_rng(seed)
    top = z_eave + peak
    p80 = cone_point(cx, cy, R, z_eave, peak, 0.80, 0.0, overhang)
    p88 = cone_point(cx, cy, R, z_eave, peak, 0.88, 0.0, overhang)
    r80, r88 = p80[0] - cx, p88[0] - cx
    # Lower and squatter than before (Iria, 16-12, point e): the tie sits just above the apex.
    prof = [(r80 + 0.03, p80[2] - 0.03), (r88 + 0.06, p88[2] + 0.02), (r88 * 0.5 + 0.11, top - 0.12),
            (0.13, top - 0.03), (0.115, top + 0.02), (0.12, top + 0.05), (0.06, top + 0.07)]
    seg = 28
    v, f = lathe(prof, seg=seg, jitter=0.035, seed=seed)
    v = v + [cx, cy, 0.0]
    a = np.arctan2(v[:, 1] - cy, v[:, 0] - cx)
    # Fibrous look: stripes down the collar and a darker, weathered lower lip.
    stripe = 0.8 + 0.2 * np.sin(a * 37 + seed) * np.sin(a * 11 + 2 * seed) + 0.12 * np.sin(a * 83 + v[:, 2] * 9)
    lip = np.clip((v[:, 2] - p80[2]) / 0.35, 0.55, 1.0)
    cols = np.clip(np.outer(stripe * lip * rng.uniform(0.9, 1.1, len(v)), colour), 0, 1)
    parts.add("brush", v, f, cols)
    # Two withies round the neck and the collar.
    for rr, zz in ((0.155, top - 0.04), (r88 * 0.8 + 0.12, (p88[2] + top) / 2 - 0.08)):
        ring = [(cx + rr * math.cos(t), cy + rr * math.sin(t), zz + 0.01 * math.sin(3 * t + seed))
                for t in np.linspace(0, 2 * math.pi, 19)]
        for p0, p1 in zip(ring[:-1], ring[1:]):
            pole(parts, "rods", p0, p1, 0.014, sides=4)
    # A short brush of loose ends above the tie, splayed outwards.
    for k in range(30):
        t_ = 2 * math.pi * k / 30 + rng.normal(0, 0.1)
        d = np.array([0.8 * math.cos(t_), 0.8 * math.sin(t_), 0.6])
        d /= np.linalg.norm(d)
        pos = [cx + 0.06 * math.cos(t_), cy + 0.06 * math.sin(t_), top + 0.01]
        rot = [rng.normal(0, 0.1), math.asin(-d[2]), math.atan2(d[1], d[0])]
        s_ = rng.uniform(0.28, 0.40)
        tufts.append((pos, rot, [s_, s_, s_]))
    # Fibres of the folded collar: short tufts lying down the slope over its lower part, so the
    # collar reads as bound material and not as a smooth cap.
    for k in range(44):
        t_ = 2 * math.pi * k / 44 + rng.normal(0, 0.05)
        tt = rng.uniform(0.86, 0.93)
        q = cone_point(cx, cy, R, z_eave, peak, tt, t_, overhang)
        d = np.array([0.72 * math.cos(t_), 0.72 * math.sin(t_), -0.70])
        d /= np.linalg.norm(d)
        pos = [q[0] - 0.04 * math.cos(t_), q[1] - 0.04 * math.sin(t_), q[2] + 0.07]
        rot = [rng.normal(0, 0.15), math.asin(-d[2]), math.atan2(d[1], d[0])]
        s_ = rng.uniform(0.30, 0.42)
        tufts.append((pos, rot, [s_, s_ * 1.2, s_ * 0.6]))


def wattle(parts, z_of, path, closed, height, done, rng, post_gap=0.45, rod_gap=0.06):
    """Woven fence: stakes driven every `post_gap` m along `path` (x, y points) and rods woven in
    and out of them. `done(z)` gives the share of the length already woven at height z (1: all),
    so a fence in progress shows a stepped front with the bare stakes beyond it."""
    P = np.asarray(path, float)
    if closed:
        P = np.vstack([P, P[:1]])
    seg = np.hypot(*(P[1:] - P[:-1]).T)
    s = np.concatenate([[0], np.cumsum(seg)])
    L = s[-1]

    def at(u):
        i = min(np.searchsorted(s, u, side="right") - 1, len(seg) - 1)
        t = (u - s[i]) / max(seg[i], 1e-9)
        p = P[i] + (P[i + 1] - P[i]) * t
        d = (P[i + 1] - P[i]) / max(seg[i], 1e-9)
        return p, np.array([-d[1], d[0]])

    n_posts = max(2, int(L / post_gap))
    us = np.linspace(0, L, n_posts + (0 if closed else 1), endpoint=not closed)
    for k, u in enumerate(us):
        p, _n = at(u)
        z0 = z_of(*p)
        pole(parts, "wood", (*p, z0 - 0.2), (*p, z0 + height + rng.uniform(0.05, 0.2)), rng.uniform(0.028, 0.04),
             sides=6)
    for i, zz in enumerate(np.arange(0.1, height - 0.02, rod_gap)):
        u1 = L * done(zz) + rng.normal(0, 0.15)
        if u1 <= post_gap:
            continue
        uu = np.arange(0, min(u1, L), post_gap / 3)
        pts = []
        for u in uu:
            p, nrm = at(u)
            w = 0.035 * math.sin(u / post_gap * math.pi + i * math.pi)
            q = p + nrm * w
            pts.append((q[0], q[1], z_of(*p) + zz + 0.01 * math.sin(u * 1.7 + i)))
        for p0, p1 in zip(pts[:-1], pts[1:]):
            pole(parts, "rods", p0, p1, rng.uniform(0.016, 0.022), sides=4)


def rod_bundle(parts, p, heading, rng, n=14, length=2.4):
    """A bundle of hazel rods for the weaving, tied twice, lying on the ground at p (x, y, z)."""
    h = math.radians(heading)
    u = np.array([math.cos(h), math.sin(h), 0.0])
    w = np.array([-u[1], u[0], 0.0])
    base = np.asarray(p, float)
    for _ in range(n):
        off = w * rng.normal(0, 0.05) + np.array([0, 0, abs(rng.normal(0, 0.04)) + 0.03])
        a = base - u * length / 2 + off + u * rng.normal(0, 0.1)
        b = a + u * length * rng.uniform(0.9, 1.05)
        pole(parts, "rods", a, b, rng.uniform(0.012, 0.018), sides=4)
    for t in (-0.6, 0.6):
        c = base + u * t + np.array([0, 0, 0.05])
        ring = [c + w * 0.1 * math.cos(a) + np.array([0, 0, 0.07 * math.sin(a)]) for a in np.linspace(0, 6.3, 9)]
        for p0, p1 in zip(ring[:-1], ring[1:]):
            pole(parts, "wood", p0, p1, 0.01, sides=4)


def woodpile(parts, z_of, cx, cy, R, a0, a1, rng, rows=7, depth=0.5):
    """Split oak stacked against the curved wall of a hut, ends out, between angles a0 and a1."""
    zg = None
    look = np.random.default_rng(int(abs(cx) * 1000 + abs(cy) * 10 + 7))   # look only
    for row in range(rows):
        shrink = 0.06 * row * rng.uniform(0.6, 1.2)
        n = max(2, int((a1 - a0 - 2 * shrink) * (R + 0.3) / 0.13))
        for k in range(n):
            t = a0 + shrink + (k + 0.5 * (row % 2) + rng.normal(0, 0.1)) * (a1 - a0 - 2 * shrink) / n
            if t > a1 - shrink:
                continue
            ca, sa = math.cos(t), math.sin(t)
            if zg is None:
                zg = z_of(cx + (R + 0.3) * ca, cy + (R + 0.3) * sa)
            r_ = rng.uniform(0.045, 0.075)
            zc = zg + r_ + row * 0.125
            p0 = (cx + (R + 0.04) * ca, cy + (R + 0.04) * sa, zc)
            p1 = (cx + (R + 0.04 + depth * rng.uniform(0.85, 1.1)) * ca, cy + (R + 0.04 + depth) * sa,
                  zc + rng.normal(0, 0.015))
            rng.uniform()   # (kept: the old choice of material, so nothing else moves)
            a_ = look.uniform(0, 2 * math.pi)   # split billets chopped to length with the axe
            hewn(parts, p0, p1, r_ * 2.0, look, wedge=(a_, a_ + look.uniform(1.6, 2.4)))


def faggots(parts, z_of, x, y, heading, rng, n=6, colour=(0.075, 0.085, 0.035)):
    """Bundles of cut gorse and broom (fuel, bedding for the stock and manure), stacked loosely:
    each a sheaf of crooked switches tied in the middle, with a dark green-brown core of
    foliage."""
    h = math.radians(heading)
    u = np.array([math.cos(h), math.sin(h), 0.0])
    w = np.array([-u[1], u[0], 0.0])
    up = np.array([0.0, 0.0, 1.0])
    z0 = z_of(x, y)
    for k in range(n):
        layer = 0 if k < 4 else 1
        off = (k - 1.5) * 0.4 if layer == 0 else (k - 4.5) * 0.4
        c = np.array([x, y, z0]) + w * off + up * (0.17 + layer * 0.3) + u * rng.normal(0, 0.12)
        L = rng.uniform(1.0, 1.3)
        # Core: an irregular, dark spindle of foliage.
        prof = [(0.05, -L / 2), (0.15, -L / 4), (0.17, 0.0), (0.2, L / 4), (0.1, L / 2)]
        v, f = lathe(prof, seg=9, jitter=0.3, seed=int(rng.integers(1 << 30)))
        M = np.stack([w, up, u], 1)
        v = v @ M.T + c
        col_ = np.clip(np.outer(rng.uniform(0.5, 1.0, len(v)), colour), 0, 1)
        parts.add("brush", v, f, col_)
        # Switches sticking out of it, splaying at the butt and the tip.
        for _ in range(22):
            a = rng.uniform(0, 2 * math.pi)
            r0 = rng.uniform(0.0, 0.12)
            p0 = c - u * L / 2 * rng.uniform(0.8, 1.05) + (w * math.cos(a) + up * math.sin(a)) * r0
            p1 = c + u * L / 2 * rng.uniform(0.8, 1.1) + (w * math.cos(a) + up * math.sin(a)) * (r0 * 1.8 + 0.08)
            pole(parts, "logs", p0, p1, 0.008, sides=3)
        ring = [c + (w * math.cos(t) + up * math.sin(t)) * 0.14 for t in np.linspace(0, 6.3, 9)]
        for p0, p1 in zip(ring[:-1], ring[1:]):
            pole(parts, "wood", p0, p1, 0.012, sides=3)


def stretched_hide(parts, x, y, z, heading, rng, w=1.3, hgt=1.0, lean=0.28):
    """An ox hide laced into a frame of four poles leaning on a wall: home tanning with oak bark
    (oficios-y-artesania.md §9, reconstruction)."""
    h = math.radians(heading)
    u = np.array([math.cos(h), math.sin(h), 0.0])          # along the frame
    out = np.array([-u[1], u[0], 0.0])                      # away from the wall
    up = np.array([0, 0, 1.0]) - out * lean
    up /= np.linalg.norm(up)
    o = np.array([x, y, z]) + out * lean * hgt * 1.1
    c = [o - u * w / 2, o + u * w / 2, o + u * w / 2 + up * hgt * 1.25, o - u * w / 2 + up * hgt * 1.25]
    for p0, p1 in ((c[0] - u * 0.1, c[1] + u * 0.1), (c[3] - u * 0.1, c[2] + u * 0.1),
                   (c[0] - up * 0.1, c[3] + up * 0.15), (c[1] - up * 0.1, c[2] + up * 0.15)):
        pole(parts, "wood", p0, p1, 0.03, sides=5)
    # Hide: irregular outline (legs and neck), slightly sagging, inset in the frame.
    ctr = o + up * hgt * 0.62
    n = 24
    v, cols = [ctr - out * 0.02], [np.array([0.30, 0.22, 0.14])]
    for k in range(n):
        a = 2 * math.pi * k / n
        lobe = 1 + 0.18 * max(0, math.cos(4 * a + 0.4)) ** 3 - 0.08 * math.cos(2 * a)
        p = ctr + u * (w * 0.4 * lobe * math.cos(a)) + up * (hgt * 0.5 * lobe * math.sin(a))
        v.append(p)
        cols.append(np.array([0.26, 0.17, 0.10]) * rng.uniform(0.75, 1.15))
    f = [[0, 1 + k, 1 + (k + 1) % n] for k in range(n)]
    parts.add("hide_cloth", np.array(v), f, np.array(cols))
    # Lacing: thongs from the hide edge to the frame.
    for k in range(0, n, 2):
        p = np.asarray(v[1 + k])
        q = ctr + (p - ctr) * 1.28
        pole(parts, "rods", p, q, 0.006, sides=3)


def drying_rail(parts, z_of, x, y, heading, rng, cloths):
    """Two forked posts and a pole with wool cloth and fleeces hung over it to dry (wool is
    woven in every house, indumentaria-y-aspecto.md §2.1). `cloths`: list of vertex colours."""
    h = math.radians(heading)
    u = np.array([math.cos(h), math.sin(h), 0.0])
    w = np.array([-u[1], u[0], 0.0])
    L = 2.6
    ends = [np.array([x, y, 0.0]) - u * L / 2, np.array([x, y, 0.0]) + u * L / 2]
    tops = []
    for e in ends:
        z0 = z_of(e[0], e[1])
        pole(parts, "wood", (e[0], e[1], z0 - 0.2), (e[0], e[1], z0 + 1.55), 0.035, sides=6)
        tops.append(np.array([e[0], e[1], z0 + 1.5]))
    pole(parts, "wood", tops[0] - u * 0.15, tops[1] + u * 0.15, 0.025, sides=6)
    # Cloths: a sheet folded over the pole, hanging on both sides with a slight sag.
    n_c = len(cloths)
    for k, col in enumerate(cloths):
        t0 = 0.08 + k * (0.84 / n_c)
        t1 = t0 + 0.84 / n_c - 0.04
        drop = rng.uniform(0.55, 0.85)
        nu, nv = 6, 6
        verts, cols, faces = [], [], []
        for i in range(nu + 1):
            t = t0 + (t1 - t0) * i / nu
            top = tops[0] + (tops[1] - tops[0]) * t
            for j in range(nv + 1):
                s = j / nv * 2 - 1            # -1 one side, +1 the other
                side = math.copysign(1, s) if s != 0 else 0
                d = abs(s)
                p = top + w * side * (0.03 + 0.05 * d) - np.array([0, 0, drop * d ** 1.2]) \
                    + w * side * 0.02 * math.sin(i * 1.3 + j)
                verts.append(p)
                cols.append(np.asarray(col) * (0.85 + 0.15 * math.sin(i * 2.1 + j)))
        for i in range(nu):
            for j in range(nv):
                a = i * (nv + 1) + j
                faces.append([a, a + 1, a + nv + 2, a + nv + 1])
        parts.add("hide_cloth", np.array(verts), faces, np.array(cols))


def sealed_pit(parts, pos, rot, scl, x, y, z, rng, r=0.75):
    """Storage pit sealed with a clay cap and ringed with stones (construccion.md, fosa)."""
    v, f = lathe([(0.0, 0.14), (r * 0.5, 0.11), (r * 0.85, 0.04), (r, -0.1)], seg=18, jitter=0.03,
                 seed=int(rng.integers(1 << 30)))
    parts.add("clay", v + [x, y, z], [face[::-1] for face in f])
    for a in np.linspace(0, 2 * math.pi, 8, endpoint=False) + rng.uniform(0, 0.5):
        pos.append([x + (r + 0.12) * math.cos(a), y + (r + 0.12) * math.sin(a), z - 0.05])
        rot.append([rng.normal(0, 0.3), rng.normal(0, 0.3), a])
        s_ = rng.uniform(0.16, 0.24)
        scl.append([s_, s_ * 0.8, s_ * 0.6])


def storage_pot(parts, x, y, z, rng, lid=True):
    """Large hand-made storage jar, dark, with a wooden lid."""
    r_ = rng.uniform(0.24, 0.32)
    v, f = lathe([(0.0, 0.0), (r_ * 0.55, 0.0), (r_, r_ * 0.9), (r_ * 1.02, r_ * 1.6), (r_ * 0.75, r_ * 2.2),
                  (r_ * 0.8, r_ * 2.35)], seg=16, jitter=0.012, seed=int(rng.integers(1 << 30)))
    parts.add("pot", v + [x, y, z - 0.03], f)
    if lid:
        v, f = lathe([(0.0, 0.05), (r_ * 0.9, 0.03), (r_ * 0.95, 0.0)], seg=14)
        parts.add("wood", v + [x, y, z - 0.03 + r_ * 2.35], [face[::-1] for face in f])


def lean_to(parts, roof_tufts, z_of, cx, cy, R, zg, a0, a1, rng, depth=1.6):
    """Lean-to against the wall of a hut, under its eave: posts, a sloping roof of brush and
    heather tufts, a wattle end and a bed of cut heather and gorse for a calf or the ewes in
    winter (cobertizo of construccion.md; bedding of scrub, ganado-rebanos-y-manejo.md, a
    modern Galician practice used as an analogy)."""
    n = 6
    angs = np.linspace(a0, a1, n + 1)
    lo, hi = 0.85, 1.45
    for a in angs[::2]:
        p = (cx + (R + depth) * math.cos(a), cy + (R + depth) * math.sin(a))
        pole(parts, "wood", (*p, z_of(*p) - 0.2), (*p, zg + lo + 0.02), 0.05, sides=6)
    plate = [(cx + (R + depth) * math.cos(a), cy + (R + depth) * math.sin(a), zg + lo) for a in np.linspace(a0, a1, 13)]
    for p0, p1 in zip(plate[:-1], plate[1:]):
        pole(parts, "wood", p0, p1, 0.04, sides=5)
    polys = []
    for b0, b1 in zip(angs[:-1], angs[1:]):
        q = [(cx + (R + 0.05) * math.cos(b0), cy + (R + 0.05) * math.sin(b0), zg + hi),
             (cx + (R + 0.05) * math.cos(b1), cy + (R + 0.05) * math.sin(b1), zg + hi),
             (cx + (R + depth + 0.3) * math.cos(b1), cy + (R + depth + 0.3) * math.sin(b1), zg + lo - 0.08),
             (cx + (R + depth + 0.3) * math.cos(b0), cy + (R + depth + 0.3) * math.sin(b0), zg + lo - 0.08)]
        polys.append(q)
        v = np.array(q) - [0, 0, 0.04]
        parts.add("brush", v, [[0, 1, 2, 3], [3, 2, 1, 0]], np.tile([0.07, 0.055, 0.04], (4, 1)))
    roof_tufts.append(polys)
    # Wattle at the windward end.
    a = a1
    p_in = (cx + R * math.cos(a), cy + R * math.sin(a))
    p_out = (cx + (R + depth) * math.cos(a), cy + (R + depth) * math.sin(a))
    wattle(parts, z_of, [p_in, p_out], False, lo - 0.05, lambda z: 1.0, rng, post_gap=0.4)
    # Bedding of cut scrub on the floor.
    am = (a0 + a1) / 2
    bx, by = cx + (R + depth * 0.5) * math.cos(am), cy + (R + depth * 0.5) * math.sin(am)
    v, f = lathe([(0.0, 0.18), (0.5, 0.15), (0.9, 0.05), (1.0, -0.05)], seg=16, jitter=0.12,
                 seed=int(rng.integers(1 << 30)))
    v = v * [1.0, 0.55, 1.0]
    c, s = math.cos(am + math.pi / 2), math.sin(am + math.pi / 2)
    v = np.stack([v[:, 0] * c - v[:, 1] * s, v[:, 0] * s + v[:, 1] * c, v[:, 2]], 1) + [bx, by, z_of(bx, by)]
    parts.add("brush", v, [face[::-1] for face in f], np.tile([0.085, 0.07, 0.045], (len(v), 1))
              * rng.uniform(0.7, 1.3, (len(v), 1)))


def roof_smoke(bpy, sc, x, y, z_top, density, wind_deg, seed, spread=1.6, sink=0.55):
    """Smoke from the hearth seeping out through the upper thatch (no chimney: construccion.md
    §5.2): a broad, thin plume starting below the apex."""
    me = bpy.data.meshes.new(f"roofsmoke_{seed}")
    bx = np.array([[-1.2, -1.1, 0.0], [4.0, -1.1, 0.0], [4.0, 1.1, 0.0], [-1.2, 1.1, 0.0],
                   [-1.2, -1.1, 6.5], [4.0, -1.1, 6.5], [4.0, 1.1, 6.5], [-1.2, 1.1, 6.5]])
    me.from_pydata(bx.tolist(), [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]])
    me.materials.append(mat_smoke(density))
    ob = bpy.data.objects.new(f"roofsmoke_{seed}", me)
    sc.collection.objects.link(ob)
    ob.location = (x, y, z_top - sink)
    ob.scale = (spread, spread, 1.0)
    ob.rotation_euler = (0, 0, math.radians(wind_deg))
    ob.data.materials[0].cycles.volume_step_rate = 0.5


def dress_households(bpy, parts, z_of, doors, caps, stone_coll, mats):
    """Life round the houses some 10-20 years on, only with things the bible lists
    (indumentaria-y-aspecto.md §5.2-5.3, construccion.md §6 and the catalogue): oak split and
    stacked under the eaves, faggots of gorse and broom, lean-tos with a bed of cut scrub, large
    storage jars by the doors, a group of sealed storage pits, an ox hide stretched in a frame
    and wool cloth drying on a rail. No granary and no hórreo. All of it is a reconstruction;
    the positions are invented. Own random stream (3301): the rest of the scene does not move."""
    import assets
    import build
    from paleta import col
    rng = np.random.default_rng(3301)
    pos, rot, scl = [], [], []
    lean_polys = []
    for k, (hx, hy, R, zg, door) in enumerate(doors):
        d = math.radians(door)
        # Firewood under the eave, beside the door (most houses).
        if k not in (4, 7):
            side = 1 if k % 2 else -1
            a0 = d + side * math.radians(48)
            a1 = a0 + side * math.radians(rng.uniform(38, 55))
            woodpile(parts, z_of, hx, hy, R, min(a0, a1), max(a0, a1), rng, rows=int(rng.integers(5, 8)))
        # One or two storage jars by the door, on the other side.
        for j in range(int(rng.integers(1, 3))):
            a = d - (1 if k % 2 else -1) * math.radians(30 + 14 * j)
            x_, y_ = hx + (R + 0.38) * math.cos(a), hy + (R + 0.38) * math.sin(a)
            storage_pot(parts, x_, y_, z_of(x_, y_), rng, lid=rng.uniform() < 0.7)
        # Lean-to at the back of three houses, with its faggots of gorse and broom.
        if k in (2, 5, 7):
            b = d + math.pi + math.radians(rng.uniform(-20, 20))
            lean_to(parts, lean_polys, z_of, hx, hy, R, zg, b - math.radians(32), b + math.radians(32), rng)
            a = b + math.radians(58)
            x_, y_ = hx + (R + 1.3) * math.cos(a), hy + (R + 1.3) * math.sin(a)
            faggots(parts, z_of, x_, y_, math.degrees(a) + 90, rng, n=int(rng.integers(4, 7)),
                    colour=(0.055, 0.06, 0.03))
        # An ox hide in its frame against the sunny wall of one house.
        if k == 6:
            a = d - math.radians(80)
            x_, y_ = hx + (R + 0.05) * math.cos(a), hy + (R + 0.05) * math.sin(a)
            stretched_hide(parts, x_, y_, z_of(x_, y_), math.degrees(a) - 90, rng)
    # Faggots by the cluster to the east too.
    faggots(parts, z_of, 9.5, -12.5, 35, rng, n=6, colour=(0.06, 0.055, 0.03))
    # Wool cloth and a fleece drying on a rail between the southern houses.
    drying_rail(parts, z_of, -1.5, -21.0, 18.0, rng,
                [col("crudo"), col("pardo rojizo"), col("pardo oscuro"), col("crudo", 0.85)])
    # Group of sealed storage pits between the northern houses.
    for x_, y_ in ((-4.6, 4.4), (-2.8, 5.9), (-6.1, 6.3)):
        sealed_pit(parts, pos, rot, scl, x_, y_, z_of(x_, y_), rng, r=rng.uniform(0.6, 0.8))
    build.point_cloud("stones_dress", pos, rot, scl, rng.integers(0, 10, len(pos)), stone_coll)
    heather = build.variant_collection("lean_heather", [lambda s=s: assets.heather_tuft(s) for s in range(760, 766)],
                                       [build.mat_vertex_color("lean_heather", 0.92)])
    for k, polys in enumerate(lean_polys):
        build.point_cloud(f"lean_tufts_{k}", *build.thatch_planes(polys, 4500 + k), heather)


def wood_field():
    """The low-frequency field of natural_wood (same stream 5260, same first draws): > 0.05 is
    oak grove, below it heath and gorse (moorland) or grazed grass."""
    rng = np.random.default_rng(5260)
    waves = []
    for lam, amp in ((420, 1.0), (260, 0.8), (150, 0.6), (90, 0.45), (38, 0.25), (17, 0.12)):
        for _ in range(2):
            th = rng.uniform(0, math.pi)
            waves.append((2 * math.pi / lam * math.cos(th), 2 * math.pi / lam * math.sin(th),
                          rng.uniform(0, 2 * math.pi), amp))
    norm = math.sqrt(sum(w[3] ** 2 for w in waves) / 2)

    def field(x, y):
        F = np.zeros_like(np.asarray(x, float))
        for kx, ky, ph, amp in waves:
            F += amp * np.cos(kx * x + ky * y + ph)
        return F / norm
    return field


def moor_mask(x, y, thr=None, ground=False):
    """0..1: how much of a point is heath and gorse (between the groves, outside the grazed
    clearings). ground=True: the colour of the ground, which under the groves is dark forest
    floor too, so that only the grazed clearings stay green."""
    thr = WOOD_THR if thr is None else thr
    field = wood_field()
    F = field(x, y)
    G = field(np.asarray(x) * 0.6 + 517.0, np.asarray(y) * 0.6 - 233.0)
    open_ = np.clip((G + 0.55) / 0.4, 0, 1)
    if ground:
        return open_ * np.where(F > thr, 0.85, 1.0)
    return np.clip((thr + 0.02 - F) / 0.2, 0, 1) * open_


def burnt_mask(x, y):
    """0..1: a few small patches of burnt heath with regrowth (monte quemado, Iria 16-12: few,
    small, far from the heather roofs and with no smoke in June). Fire as the tool that opens
    pasture (paleoambiente.md); where and how big is reconstruction. Fixed patches from stream
    5320, in the heath (not in a grove), 300-1100 m out, on the side the views look at."""
    rng = np.random.default_rng(5320)
    field = wood_field()
    cand = []
    for _ in range(400):
        r = rng.uniform(250, 860)
        a = rng.uniform(math.radians(20), math.radians(160))      # north of the hill
        cx, cy = r * math.cos(a), r * math.sin(a)
        if max(abs(cx), abs(cy)) > 840:                           # the 4 m terrain tier only
            continue
        if moor_mask(np.array([cx]), np.array([cy]))[0] > 0.6 and field(np.array([cx]), np.array([cy]))[0] < WOOD_THR - 0.08:
            if all(math.hypot(cx - px, cy - py) > 150 for px, py, *_ in cand):
                cand.append((cx, cy, rng.uniform(18, 40), rng.uniform(0.45, 0.8), rng.uniform(0, math.pi)))
        if len(cand) >= 8:
            break
    x, y = np.asarray(x, float), np.asarray(y, float)
    out = np.zeros(np.broadcast(x, y).shape)
    for cx, cy, R, e, th in cand:
        dx, dy = x - cx, y - cy
        u = dx * math.cos(th) + dy * math.sin(th)
        v = (-dx * math.sin(th) + dy * math.cos(th)) / e
        wob = 0.18 * np.sin(np.arctan2(v, u) * 3 + cx) + 0.1 * np.sin(np.arctan2(v, u) * 7 + cy)
        d = np.hypot(u, v) / (R * (1 + wob))
        out = np.maximum(out, np.clip((1 - d) / 0.25, 0, 1))
    return out


def natural_wood(bpy, heights):
    """Oak wood without a grid (16-12, 2nd round): trees drawn together in clumps of a few
    crowns, groves with ragged edges and clearings, younger trees and hazel at the edges of the
    groves, a few broad old oaks standing alone. Replaces inicio.irregular_wood for ano1.py
    (the start screen keeps its own pass). Own random stream: nothing else moves."""
    rng = np.random.default_rng(5260)
    # Low-frequency field: sum of plane waves with random directions (groves 60-400 m).
    waves = []
    for lam, amp in ((420, 1.0), (260, 0.8), (150, 0.6), (90, 0.45), (38, 0.25), (17, 0.12)):
        for _ in range(2):
            th = rng.uniform(0, math.pi)
            waves.append((2 * math.pi / lam * math.cos(th), 2 * math.pi / lam * math.sin(th),
                          rng.uniform(0, 2 * math.pi), amp))
    norm = math.sqrt(sum(w[3] ** 2 for w in waves) / 2)

    def field(x, y):
        F = np.zeros_like(x)
        for kx, ky, ph, amp in waves:
            F += amp * np.cos(kx * x + ky * y + ph)
        return F / norm

    for name, thr in (("trees", WOOD_THR), ("near_oaks", WOOD_THR + 0.15)):
        ob = bpy.data.objects.get(name)
        if ob is None:
            continue
        me = ob.data
        n = len(me.vertices)
        co = np.zeros(n * 3, np.float32)
        me.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3).astype(float)
        x, y = co[:, 0] + rng.uniform(-5, 5, n), co[:, 1] + rng.uniform(-5, 5, n)
        # Clumps: pull every tree half-way to the nearest of a set of random centres (one per
        # 13 m cell, anywhere in it), so crowns touch in small groups with gaps between them.
        cell = 13.0
        ix, iy = np.floor(x / cell).astype(int), np.floor(y / cell).astype(int)
        best = np.full(n, 1e18)
        bx, by = x.copy(), y.copy()
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                jx, jy = ix + dx, iy + dy
                h = ((jx * 73856093) ^ (jy * 19349663) ^ 5260) & 0xFFFFFFFF
                hx = ((h * 2654435761) % 4294967296) / 4294967296.0
                hy = (((h ^ 0x5bd1e995) * 2246822519) % 4294967296) / 4294967296.0
                px, py = (jx + hx) * cell, (jy + hy) * cell
                d = (px - x) ** 2 + (py - y) ** 2
                m = d < best
                best[m], bx[m], by[m] = d[m], px[m], py[m]
        pull = rng.uniform(0.35, 0.6, n)
        F0 = field(x, y)
        pull = np.where(F0 > thr + 0.25, pull * 0.35, pull)   # deep in a grove the crowns close up
        x, y = x + (bx - x) * pull, y + (by - y) * pull
        F = field(x, y)
        grove = F > thr
        lone = (~grove) & (rng.uniform(size=n) < 0.012)
        keep = grove | lone
        edge = np.clip((F - thr) / 0.35, 0, 1)           # 0 at the edge of a grove, 1 well inside
        scl = np.zeros(n * 3, np.float32)
        me.attributes["scl"].data.foreach_get("vector", scl)
        scl = scl.reshape(-1, 3).astype(float)
        # A closed wood, not a park: inside a grove the crowns are big enough to touch.
        base = np.where(lone, rng.uniform(1.15, 1.45, n),
                        0.75 + 0.75 * edge + rng.uniform(-0.12, 0.25, n))
        sapling = grove & (rng.uniform(size=n) < 0.12)
        base = np.where(sapling, rng.uniform(0.4, 0.6, n), base)
        broad = np.where(lone, 1.15, 1.0)                 # old open-grown oaks spread wider
        scl[:, 0] *= base * broad
        scl[:, 1] *= base * broad
        scl[:, 2] *= base * np.where(lone, 0.92, 1.0)
        scl[~keep] = 0.0
        var = np.zeros(n, np.int32)
        me.attributes["variant"].data.foreach_get("value", var)
        hazel_edge = grove & (edge < 0.35) & (rng.uniform(size=n) < 0.45)
        var = np.where(hazel_edge, rng.integers(4, 6, n), var).astype(np.int32)
        me.attributes["variant"].data.foreach_set("value", var)
        co[:, 0], co[:, 1] = x, y
        co[:, 2] = heights(x, y) - 0.2
        me.vertices.foreach_set("co", co.astype(np.float32).ravel())
        me.attributes["scl"].data.foreach_set("vector", scl.astype(np.float32).ravel())
        print(name, "natural wood kept", int(keep.sum()), "of", n, "lone", int(lone.sum()))
    return field


def tier_attr(tiers, name, xs, ys):
    """A terrain attribute at (xs, ys), nearest vertex of the finest tier that covers it."""
    out = np.zeros(len(xs))
    t = np.where((np.abs(xs) < 128) & (np.abs(ys) < 128), 0,
                 np.where((np.abs(xs) < 880) & (np.abs(ys) < 880), 1, 2))
    for k in range(3):
        m = t == k
        ob, X, Y, Z, A, step = tiers[k]
        half, n = X[0, -1], X.shape[0]
        c = np.clip(((xs[m] + half) / step).astype(int), 0, n - 1)
        r = np.clip(((ys[m] + half) / step).astype(int), 0, n - 1)
        out[m] = A[name][r, c]
    return out


def grove_fill(bpy, build, heights, field, ring, cam_xy, tiers, coll, thr=None):
    thr = WOOD_THR if thr is None else thr
    """Close the groves (16-12, 3rd round): the tree scatter of build.py is thin near the hill
    and in its own sparse patches, so inside a grove of the wood field there were lawns with a
    few trees. Oaks (hazel at the edge) where the field says grove and no tree stands within a
    cell. Own random stream (5310)."""
    rng = np.random.default_rng(5310)
    taken = set()
    cell = 7.0
    for name in ("trees", "near_oaks"):
        ob = bpy.data.objects.get(name)
        if ob is None:
            continue
        me = ob.data
        n = len(me.vertices)
        co = np.zeros(n * 3, np.float32)
        me.vertices.foreach_get("co", co)
        sc = np.zeros(n * 3, np.float32)
        me.attributes["scl"].data.foreach_get("vector", sc)
        co, sc = co.reshape(-1, 3), sc.reshape(-1, 3)
        live = sc[:, 0] > 0
        taken.update(zip(np.floor(co[live, 0] / cell).astype(int).tolist(),
                         np.floor(co[live, 1] / cell).astype(int).tolist()))
    sp = 8.5
    g = np.arange(-2400, 2400, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + rng.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + rng.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    u = rng.uniform(size=len(xs))
    d = np.hypot(xs, ys)
    F = field(xs, ys)
    m = (d > 60) & (d < 2400) & (F > thr + 0.08) & (u < 0.9)
    m &= np.hypot(xs - cam_xy[0], ys - cam_xy[1]) > 30
    xs, ys, F = xs[m], ys[m], F[m]
    dring, inside = build.poly_dist(xs, ys, ring)
    m = (~inside) & (dring > 110)   # the founders and Alto do Castro before them cut near the hill
    m &= (tier_attr(tiers, "field", xs, ys) < 0.5) & (tier_attr(tiers, "trodden", xs, ys) < 0.2)
    free = np.array([(a, b) not in taken for a, b in zip(np.floor(xs / cell).astype(int).tolist(),
                                                         np.floor(ys / cell).astype(int).tolist())], bool)
    m &= free
    xs, ys, F = xs[m], ys[m], F[m]
    n = len(xs)
    edge = np.clip((F - thr) / 0.35, 0, 1)
    s_ = 0.75 + 0.6 * edge + rng.uniform(-0.12, 0.2, n)
    var = np.where((edge < 0.35) & (rng.uniform(size=n) < 0.45), rng.integers(4, 6, n), rng.integers(0, 4, n))
    # Hazel under and in front of the groves near the hill (Atlantic oak wood: hazel in the
    # understorey and at the margin), low and bushy, so the near groves have no bare trunks.
    sp = 5.0
    g = np.arange(-300, 300, sp)
    HX, HY = np.meshgrid(g, g)
    hx = (HX + rng.uniform(-sp / 2, sp / 2, HX.shape)).ravel()
    hy = (HY + rng.uniform(-sp / 2, sp / 2, HY.shape)).ravel()
    hu = rng.uniform(size=len(hx))
    Fh = field(hx, hy)
    hm = (Fh > thr - 0.03) & (hu < 0.6) & (np.hypot(hx - cam_xy[0], hy - cam_xy[1]) > 30)
    hx, hy = hx[hm], hy[hm]
    dr, ins = build.poly_dist(hx, hy, ring)
    hm = (~ins) & (dr > 42)
    hm &= (tier_attr(tiers, "field", hx, hy) < 0.5) & (tier_attr(tiers, "trodden", hx, hy) < 0.2)
    hx, hy = hx[hm], hy[hm]
    nh = len(hx)
    hs = rng.uniform(0.5, 0.85, nh)
    xs, ys = np.concatenate([xs, hx]), np.concatenate([ys, hy])
    s_ = np.concatenate([s_, hs])
    var = np.concatenate([var, rng.integers(4, 6, nh)])
    n = n + nh
    build.point_cloud("grove_fill", np.stack([xs, ys, heights(xs, ys) - 0.2], 1),
                      np.stack([np.zeros(n), np.zeros(n), rng.uniform(0, 6.28, n)], 1),
                      np.stack([s_, s_, s_ * rng.uniform(0.9, 1.1, n)], 1), var.astype(np.int32), coll)
    print("grove fill", n, "hazel", nh)


def moorland(bpy, build, heights, field, ring, cam_xy, coll, thr=None, tiers=None):
    thr = WOOD_THR if thr is None else thr
    """Heath with gorse and broom between the oak groves (the mosaic of a cleared upland, not a
    lawn with trees on it, 16-12, 3rd round): dense low scrub wherever the wood field is below
    the grove threshold, with some grazed grass clearings, out to about 1 km; the plants grow
    with the distance so the cover holds from afar. Own random stream (5300)."""
    rng = np.random.default_rng(5300)
    pts, scl, var = [], [], []
    for r0, r1, sp, k in ((40, 260, 2.2, 1.0), (260, 1000, 4.5, 1.9)):
        g = np.arange(-r1, r1, sp)
        GX, GY = np.meshgrid(g, g)
        xs = (GX + rng.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
        ys = (GY + rng.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
        d = np.hypot(xs, ys)
        m = (d >= r0) & (d < r1)
        xs, ys, d = xs[m], ys[m], d[m]
        dring, inside = build.poly_dist(xs, ys, ring)
        p = moor_mask(xs, ys, thr)          # grazed clearings stay grass
        # the scrub margin of every grove (gorse, broom, young oak and hazel at the edge), also
        # next to a grazed clearing: it hides the bare trunks that read as a park
        Fx = field(xs, ys)
        p = np.maximum(p, np.clip(1 - np.abs(Fx - thr - 0.02) / 0.06, 0, 1) * 0.9)
        # and where the groves were cut back round the hill (no trees within ~110-140 m): the
        # scrub that grows back on the felled edge
        p = np.where((Fx > thr) & (d < 230), np.maximum(p, 0.55), p)
        bt = burnt_mask(xs, ys)
        p = p * (1 - 0.8 * bt)              # burnt: only a little regrowth
        ok = (~inside) & (dring > 30) & (rng.uniform(size=len(xs)) < 0.92 * p)
        ok &= np.hypot(xs - cam_xy[0], ys - cam_xy[1]) > 14
        if tiers is not None:       # not on the plots of the other communities, not on the paths
            ok[ok] &= (tier_attr(tiers, "field", xs[ok], ys[ok]) < 0.5) & (tier_attr(tiers, "trodden", xs[ok], ys[ok]) < 0.2)
        xs, ys, Fx, bt = xs[ok], ys[ok], Fx[ok], bt[ok]
        n = len(xs)
        u = rng.uniform(size=n)
        v = np.where(u < 0.55, rng.integers(0, 3, n), np.where(u < 0.80, 3, np.where(u < 0.92, rng.integers(4, 6, n), 6)))
        s_ = rng.uniform(0.8, 1.45, n) * k
        margin = Fx > thr - 0.04            # the wood margin: tall gorse, broom, hazel
        v = np.where(margin, np.where(u < 0.5, 3, rng.integers(4, 6, n)), v)
        s_ = np.where(margin, s_ * 1.6, s_)
        s_ = s_ * (1 - 0.6 * bt)            # the regrowth is low
        pts.append(np.stack([xs, ys, heights(xs, ys) - 0.06], 1))
        scl.append(np.stack([s_, s_, s_ * rng.uniform(0.8, 1.15, n)], 1))
        var.append(v)
    P = np.concatenate(pts)
    n = len(P)
    build.point_cloud("moorland", P, np.stack([np.zeros(n), np.zeros(n), rng.uniform(0, 6.28, n)], 1),
                      np.concatenate(scl), np.concatenate(var), coll)
    print("moorland", n)


WOOD = [None]          # the wood field of natural_wood, for the moorland between the groves


# ----------------------------------------------------------------------------- people
def cast():
    """The working group: outfits from tools/render/tipos.py (year-1 wardrobe) with brooches
    removed or in bone, so that no metal shows. (type index, seed, pose, props override, x, y,
    facing target or heading in degrees)."""
    from tipos import _types
    from paleta import col
    T = _types()
    bone = col("hueso")
    # The wool on the distaff: brownish raw wool, not a white ball (Iria, 16-12, point d).
    global WOOL_COPO
    WOOL_COPO = tuple(0.5 * (np.asarray(col("pardo")) + np.asarray(col("crudo"))))
    gx, gy = -1.6, -42.4
    if RECINTO:
        B = STONE_HEAPS[0]
        first = [
            # On the bank: digging with wooden hoes and carrying earth in baskets.
            (3, 201, "stand", ["hoe"], 22.5, -39.0, (24.0, -43.0)),
            (9, 202, "stand", ["hoe"], 16.0, -44.0, (14.0, -47.0)),
            (9, 203, "carry", [], 19.0, -42.5, (12.0, -36.0)),
            (3, 204, "carry", [], 10.5, -46.0, (6.0, -46.5)),
            (1, 205, "carry", [], 20.5, -44.0, (16.0, -39.0)),
            # At the stone heap.
            (10, 206, "carry", [], B[0] + 2.4, B[1] + 0.8, (B[0], B[1])),
            (3, 207, "stand", [], B[0] - 2.2, B[1] - 1.0, (B[0], B[1])),
        ]
    else:
        F = FIREWOOD
        first = [
            # Year 1: no bank. Wood and brush brought up from the clearing below the croa.
            (9, 203, "carry", [], 21.0, -27.0, (LOGS[0], LOGS[1])),
            (3, 204, "carry", [], 9.0, -38.0, (HEARTH[0], HEARTH[1])),
            (1, 205, "carry", [], 18.5, -33.5, (THATCH_HEAP[0], THATCH_HEAP[1])),
            (9, 202, "stand", [], LOGS[0] + 1.0, LOGS[1] - 2.0, (LOGS[0], LOGS[1])),
            # Grubbing heath with wooden hoes to open ground by the shelters.
            (3, 201, "stand", ["hoe"], -21.0, -16.0, (-24.0, -18.0)),
            # Stacking split wood by the first hut.
            (10, 206, "carry", [], F[0] - 1.6, F[1] - 1.0, (F[0], F[1])),
            (3, 207, "stand", [], F[0] + 1.3, F[1] - 1.2, (F[0], F[1])),
        ]
    people = first + [
        # Raising the second hut.
        (9, 208, "stand", [], FRAME[0] + 3.0, FRAME[1] - 1.0, (FRAME[0], FRAME[1])),
        (10, 209, "stand", [], FRAME[0] - 2.8, FRAME[1] + 1.4, (FRAME[0], FRAME[1])),
        (3, 210, "carry", [], THATCH_HEAP[0] - 1.8, THATCH_HEAP[1] + 1.5, (FRAME[0], FRAME[1])),
        # By the finished house and the hearth.
        (2, 211, "carry", [("spindle", WOOL_COPO)], HOUSE[0] + 3.2, HOUSE[1] - 1.5, -60.0),
        (5, 212, "stand", ["cane"], HEARTH[0] - 1.5, HEARTH[1] - 1.0, (HEARTH[0], HEARTH[1])),
        (0, 213, "stand", [("spindle", WOOL_COPO)], HEARTH[0] - 1.8, HEARTH[1] - 0.2, (HEARTH[0], HEARTH[1])),
        (2, 214, "stand", [], HEARTH[0] + 1.3, HEARTH[1] + 0.9, (HEARTH[0], HEARTH[1])),
        (7, 215, "stand", ["bag", "herbs"], PIT[0] + 1.3, PIT[1] - 0.9, (PIT[0], PIT[1])),
        (1, 216, "walk", ["staff"], -12.0, -15.0, (-17.0, -8.0)),
        # Newcomers still arriving up the path from the south-east with their loads.
        (10, 217, "walk", ["back_basket", "staff"], gx + 6.0, gy - 5.0, (gx, gy + 8)),
        (2, 218, "carry", [], gx + 4.0, gy - 2.0, (gx, gy + 8)),
        (0, 219, "walk", [], gx + 2.9, gy - 1.2, (gx, gy + 8)),
        (5, 220, "walk", ["cane"], gx + 1.0, gy + 3.0, (gx + 2, gy + 12)),
        # With the stock.
        (4, 221, "stand", [("fur_cap", col("pardo")), "bag", "staff"], 8.0, 10.0, -100.0),
        (8, 222, "stand", ["goad"], -10.0, -44.5, -150.0),
        (1, 223, "stand", ["staff"], -18.5, -32.5, 160.0),
    ]
    if not RECINTO:
        # At the mouths of two shelters, by their small fires: where those families sleep.
        people += [(2, 224, "stand", [("spindle", WOOL_COPO)], -1.37, -4.86, camp_fire_xy(*SHELTERS[2], WIND)),
                   (5, 225, "stand", ["cane"], -16.8, -10.46, camp_fire_xy(*SHELTERS[0], WIND))]
    out = []
    for ti, seed, pose, props, x, y, face in people:
        ty = T[ti]
        o = dict(ty["trabajo"])
        o.pop("pose", None)
        if props:
            o["props"] = props
        elif pose == "carry":
            o["props"] = []
            o.pop("no_basket", None)
        else:
            o["props"] = [p for p in o.get("props", []) if p not in ("hammer", "apron")]
        if o.get("brooch"):
            o["brooch_col"] = bone
        o.setdefault("band", tuple(np.asarray(o["tunic"]) * 0.85))
        out.append((ty["sex"], ty["age"], seed, pose, o, x, y, face))
    return out


def place_people(z_of, mats):
    import build
    import creatures
    for k, (sex, age, seed, pose, o, x, y, face) in enumerate(cast()):
        v, f, mi, colours = creatures.person(seed, sex, age, pose, outfit=o)
        ob = build.new_mesh_object(f"person_{k}", v, f, mats=mats, mat_idx=mi, colors=colours)
        yaw = math.atan2(face[1] - y, face[0] - x) if isinstance(face, tuple) else math.radians(face)
        ob.location = (x, y, z_of(x, y) - 0.02)
        ob.rotation_euler = (0, 0, yaw)


def place_animals(z_of, mat):
    import build
    import creatures
    RNG = np.random.default_rng(77)  # own stream: the layout does not depend on the vegetation
    herds = []
    # Cattle on the slope below the bank, east of the path; a goad-man among them.
    for i in range(7):
        herds.append(("cow", 300 + i, -15.0 + RNG.normal(0, 3.5), -42.0 + RNG.normal(0, 3), RNG.uniform(0, 6.28)))
    # Sheep and goats on the heath of the croa near the pen, with the shepherdess and a dog.
    for i in range(14):
        herds.append(("sheep", 400 + i, 6.0 + RNG.normal(0, 4.5), 6.0 + RNG.normal(0, 3.0), RNG.uniform(0, 6.28)))
    for i in range(6):
        herds.append(("goat", 500 + i, 12.0 + RNG.normal(0, 3.0), 3.0 + RNG.normal(0, 2.5), RNG.uniform(0, 6.28)))
    # Pigs rooting among the stumps at the wood edge below the bank, a boy keeping them.
    for i in range(5):
        herds.append(("pig", 600 + i, -22.0 + RNG.normal(0, 2.5), -29.0 + RNG.normal(0, 2.5), RNG.uniform(0, 6.28)))
    herds.append(("dog", 700, 9.5, 8.6, math.radians(-120)))
    herds.append(("dog", 701, 2.5, -31.0, math.radians(-80)))
    for k, (kind, seed, x, y, yaw) in enumerate(herds):
        v, f, _mi, colours = (creatures.cow(seed, coat="aurochs") if kind == "cow"
                                 else getattr(creatures, kind)(seed))
        ob = build.new_mesh_object(f"{kind}_{k}", v, f, mats=[mat], colors=colours)
        ob.location = (x, y, z_of(x, y) - 0.02)
        ob.rotation_euler = (0, 0, yaw)


# ----------------------------------------------------------------------------- scene
def scene(args):
    import bpy

    import assets
    import build
    import geo

    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    if args.threads > 0:  # leave CPU for whoever else is working on the machine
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
    sc.render.filepath = args.out

    near, far = geo.load_grids(args.lidar)
    build._GRIDS = (near, far)
    cam_xy = (args.cam[0], args.cam[1])
    build._CLEAR = (cam_xy[0], cam_xy[1], 30.0)
    mats = {"ground": mat_ground_y1(), "granite": build.mat_granite(),
            "bark": build.mat_simple("bark", (0.20, 0.18, 0.15), 0.9),
            "leaf": build.mat_vertex_color("leaf", 0.6, 0.0),
            "grass": build.mat_vertex_color("grassblade", 0.6, 0.0),
            "straw": mat_tinted("straw_new", (1.35, 1.12, 0.62)),
            "thatch": build.mat_simple("thatch_base", (0.22, 0.17, 0.08), 0.9),
            "daub": mat_daub(),
            "wood": mat_wood("wood_new", (0.30, 0.21, 0.12)),
            "rods": mat_wood("rods", (0.17, 0.12, 0.07)),
            "cut": mat_wood("cut", (0.42, 0.30, 0.17)),
            "stump_bark": mat_wood("stump_bark", (0.075, 0.062, 0.05), 0.95),
            "brush": build.mat_vertex_color("brush", 0.9),
            "clay": mat_wood("clay", (0.26, 0.20, 0.14), 0.95),
            "pot": mat_pottery(),
            "hewn": build.mat_vertex_color("hewn", 0.88),
            "logs": mat_wood("logs", (0.10, 0.085, 0.07), 0.9),
            "basket": mat_basket(),
            "fire": mat_fire(),
            "hide": build.mat_vertex_color("hide", 0.85),
            "hide_cloth": build.mat_vertex_color("hide_cloth", 0.9)}
    metal = build.mat_vertex_color("metal", 0.4)
    people_mats = [build.mat_vertex_color("skin", 0.55, sss=0.15), build.mat_vertex_color("cloth", 0.95),
                   build.mat_vertex_color("hair", 0.55), metal]
    tiers = build_terrain(near, far, mats["ground"])
    ob0, X0, Y0, Z0, A0, s0 = tiers[0]

    def z_of(x, y):
        half = X0[0, -1]
        if abs(x) > half - 2 or abs(y) > half - 2:
            return float(build.terrain_height(near, far, np.array([x]), np.array([y]))[0])
        c, r = (x + half) / s0, (y + half) / s0
        c0, r0 = int(c), int(r)
        fc, fr = c - c0, r - r0
        return float(Z0[r0, c0] * (1 - fc) * (1 - fr) + Z0[r0, c0 + 1] * fc * (1 - fr)
                     + Z0[r0 + 1, c0] * (1 - fc) * fr + Z0[r0 + 1, c0 + 1] * fc * fr)

    ring = build.ring_local()
    parts = Parts()
    houses = []
    # Finished hut. Year 1: heather roof, there is no straw stored yet (Iria,
    # trabajo-tiempos-y-rendimientos.md §7.1 bis, point 3); with --recinto, straw after harvests.
    zg, H = daub_house(parts, z_of, HOUSE[0], HOUSE[1], HOUSE[2], door_deg=-40)
    thatch_coll = build.variant_collection("thatch", [lambda s=s: assets.thatch_tuft(s) for s in range(700, 706)],
                                           [mats["straw"]])
    if RECINTO:
        roof_coll, roof_base = thatch_coll, mats["thatch"]
    else:
        roof_coll = build.variant_collection("heather_roof", [lambda s=s: assets.heather_tuft(s)
                                                              for s in range(700, 706)],
                                             [build.mat_vertex_color("heather", 0.92)])
        roof_base = build.mat_simple("heather_base", (0.075, 0.062, 0.050), 0.95)
    build.roof_cone("roof_house", HOUSE[0], HOUSE[1], HOUSE[2], HOUSE[2], 0, zg + H + 0.02, 3.2, roof_base)
    build.point_cloud("thatch_tufts", *build.thatch_cone(HOUSE[0], HOUSE[1], HOUSE[2], HOUSE[2], 0, zg + H + 0.02,
                                                         3.2, 911), roof_coll)
    houses.append((HOUSE[0], HOUSE[1], HOUSE[2] + 0.5, HOUSE[2] + 0.5, zg))
    # Apex finish (own streams: nothing else moves). caps[collection] = tuft instances.
    caps = {roof_coll.name: (roof_coll, [])}
    cap_col = (0.42, 0.30, 0.10) if RECINTO else (0.085, 0.068, 0.054)
    roof_cap(parts, caps[roof_coll.name][1], HOUSE[0], HOUSE[1], HOUSE[2], zg + H + 0.02, 3.2, cap_col, 4401)
    smokes = [(HOUSE[0], HOUSE[1], zg + H + 0.02 + 3.2, 0.45 if RECINTO else 0.35)]
    doors = [(HOUSE[0], HOUSE[1], HOUSE[2], zg, -40.0)]
    if RECINTO:
        # Years on: the frame is a finished hut and the rest of the households have theirs.
        # Own random stream, so the year-1 layout does not move.
        hrng = np.random.default_rng(3201)
        # Roofs of different ages: thatch weathers grey-brown in a few winters.
        # Three ages, so the eye reads that they were built (and rethatched) in different years:
        # new golden straw, a few winters (brown-grey) and old (dark grey, with moss and lichen
        # in green-grey). By eye; thatch greys within a few years in a wet climate.
        mid_coll = build.variant_collection("thatch_mid", [lambda s=s: assets.thatch_tuft(s) for s in range(730, 736)],
                                            [mat_tinted("straw_mid", (0.80, 0.66, 0.44))])
        old_coll = build.variant_collection("thatch_old", [lambda s=s: assets.thatch_tuft(s) for s in range(740, 746)],
                                            [mat_tinted("straw_old", (0.44, 0.44, 0.36))])
        age_of = {0: 0, 3: 0, 8: 0, 1: 1, 5: 1, 7: 1, 2: 2, 4: 2, 6: 2}
        colls = (thatch_coll, mid_coll, old_coll)
        bases = (mats["thatch"], build.mat_simple("thatch_mid_base", (0.15, 0.12, 0.07), 0.9),
                 build.mat_simple("thatch_old_base", (0.08, 0.08, 0.06), 0.95))
        cap_cols = ((0.42, 0.30, 0.10), (0.22, 0.17, 0.09), (0.10, 0.10, 0.075))
        for k, (hx, hy, hr) in enumerate([FRAME] + HOUSES_Y10):
            door = math.degrees(math.atan2(HEARTH[1] - hy, HEARTH[0] - hx)) + hrng.uniform(-35, 35)
            zh, Hh = daub_house(parts, z_of, hx, hy, hr, door_deg=door)
            peak = hrng.uniform(2.9, 3.3)
            age = age_of.get(k, 1)
            build.roof_cone(f"roof_y10_{k}", hx, hy, hr, hr, 0, zh + Hh + 0.02, peak, bases[age])
            build.point_cloud(f"thatch_y10_{k}", *build.thatch_cone(hx, hy, hr, hr, 0, zh + Hh + 0.02, peak,
                                                                    920 + k), colls[age])
            houses.append((hx, hy, hr + 0.5, hr + 0.5, zh))
            cc = colls[age]
            caps.setdefault(cc.name, (cc, []))
            roof_cap(parts, caps[cc.name][1], hx, hy, hr, zh + Hh + 0.02, peak, cap_cols[age], 4410 + k)
            doors.append((hx, hy, hr, zh, door))
            if k in (1, 2, 4, 6):   # fires lit in four of the other houses
                smokes.append((hx, hy, zh + Hh + 0.02 + peak, 0.4))
    else:
        zf, Hf = frame_house(parts, z_of, FRAME[0], FRAME[1], FRAME[2], RNG, door_deg=-60.0)
        houses.append((FRAME[0], FRAME[1], FRAME[2] + 0.5, FRAME[2] + 0.5, zf))
        build.roof_cone("roof_frame", FRAME[0], FRAME[1], FRAME[2], FRAME[2], 0, zf + Hf + 0.02, 3.0, roof_base)
        build.point_cloud("frame_tufts", *build.thatch_cone(FRAME[0], FRAME[1], FRAME[2], FRAME[2], 0,
                                                            zf + Hf + 0.02, 3.0, 912), roof_coll)
        roof_cap(parts, caps[roof_coll.name][1], FRAME[0], FRAME[1], FRAME[2], zf + Hf + 0.02, 3.0, cap_col, 4402)
    # Provisional shelters with brush scattered on them.
    brush = []
    for sx, sy, hd in SHELTERS:
        houses.append(shelter(parts, brush, z_of, sx, sy, hd, RNG))
    # Make the shelters read as where families sleep: bed, hides, a small fire (own stream).
    camp_rng = np.random.default_rng(3501)
    camp_stones, camp_fires = [], []
    for sx, sy, hd in SHELTERS:
        shelter_camp(parts, camp_stones, camp_fires, z_of, sx, sy, hd, camp_rng, wind_deg=args.wind)
    for fx_, fy_, fz_ in camp_fires:
        smokes.append((fx_, fy_, fz_ + 0.2, 0.12, 0.6, 0.0))
        houses.append((fx_, fy_, 0.9, 0.9, fz_))
    shrub_coll = build.variant_collection("brush_shrubs", [lambda s=s, k=k: assets.shrub(s, k) for s, k in
                                                           ((41, "heather"), (42, "heather"), (43, "bracken"),
                                                            (44, "heather"))], [mats["bark"], mats["leaf"]])
    if brush:
        P = np.array([b[0] for b in brush])
        R = np.array([b[1] for b in brush])
        n = len(P)
        sc_ = RNG.uniform(0.5, 0.8, n)
        build.point_cloud("shelter_brush", P, R, np.stack([sc_, sc_, sc_ * 0.45], 1), RNG.integers(0, 4, n), shrub_coll)
    # Hearth: ring of stones, fire, cooking pot, smoke.
    stone_coll = build.variant_collection("stone", [lambda k=k: (lambda v, f: (v, f, np.zeros(len(f), int),
                                                                                 np.ones((len(v), 3))))(*assets.stone(100 + k))
                                                    for k in range(10)], [mats["granite"]])
    if camp_stones:
        build.point_cloud("camp_stones", [c[0] for c in camp_stones], [c[1] for c in camp_stones],
                          [[c[2], c[2] * 0.8, c[2] * 0.7] for c in camp_stones],
                          camp_rng.integers(0, 10, len(camp_stones)), stone_coll)
    hz = z_of(*HEARTH)
    pos, rot, scl = [], [], []
    for a in np.linspace(0, 2 * math.pi, 11, endpoint=False):
        pos.append([HEARTH[0] + 0.55 * math.cos(a), HEARTH[1] + 0.55 * math.sin(a), hz - 0.05])
        rot.append([RNG.normal(0, 0.2), RNG.normal(0, 0.2), a])
        s_ = RNG.uniform(0.2, 0.28)
        scl.append([s_, s_ * 0.8, s_ * 0.7])
    for fx, fy, fr in ((0.0, 0.0, 0.16), (0.12, 0.05, 0.1), (-0.1, 0.08, 0.09)):
        v, f = lathe([(fr, 0.0), (fr * 0.8, fr * 1.2), (fr * 0.3, fr * 2.4), (0.0, fr * 3.0)], seg=10)
        parts.add("fire", v + [HEARTH[0] + fx, HEARTH[1] + fy, hz], f)
    v, f = lathe([(0.0, 0.0), (0.12, 0.02), (0.2, 0.12), (0.19, 0.24), (0.15, 0.30), (0.16, 0.33)], seg=18)
    parts.add("pot", v + [HEARTH[0] + 0.05, HEARTH[1] + 0.02, hz + 0.30], f)
    smoke = bpy.data.meshes.new("smoke")
    bx = np.array([[-2.5, -2.0, 0.3], [5.5, -2.0, 0.3], [5.5, 2.0, 0.3], [-2.5, 2.0, 0.3],
                   [-2.5, -2.0, 11], [5.5, -2.0, 11], [5.5, 2.0, 11], [-2.5, 2.0, 11]])
    smoke.from_pydata(bx.tolist(), [], [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]])
    smoke.materials.append(mat_smoke(args.smoke * (0.6 if RECINTO else 1.0)))
    so = bpy.data.objects.new("smoke", smoke)
    sc.collection.objects.link(so)
    so.location = (HEARTH[0], HEARTH[1], hz)
    so.rotation_euler = (0, 0, math.radians(args.wind))
    # Sealed pit (clay cap with a ring of stones), pots and baskets by the shelters.
    pz = z_of(*PIT)
    v, f = lathe([(0.0, 0.16), (0.4, 0.13), (0.7, 0.05), (0.85, -0.1)], seg=20, jitter=0.03, seed=5)
    parts.add("clay", v[::1] * [1, 1, 1] + [PIT[0], PIT[1], pz], [face[::-1] for face in f])
    for a in np.linspace(0, 2 * math.pi, 9, endpoint=False):
        pos.append([PIT[0] + 0.95 * math.cos(a), PIT[1] + 0.95 * math.sin(a), pz - 0.05])
        rot.append([RNG.normal(0, 0.3), RNG.normal(0, 0.3), a])
        s_ = RNG.uniform(0.18, 0.26)
        scl.append([s_, s_ * 0.8, s_ * 0.6])
    for k, (sx, sy, hd) in enumerate(SHELTERS):
        h = math.radians(hd)
        for j in range(3):
            px_ = sx + math.cos(h) * (1.9 + 0.35 * j) - math.sin(h) * (0.5 + 0.3 * (j % 2))
            py_ = sy + math.sin(h) * (1.9 + 0.35 * j) + math.cos(h) * (0.5 + 0.3 * (j % 2))
            if j == 2:  # a basket with a lid
                v, f = lathe([(0.0, 0.0), (0.18, 0.0), (0.22, 0.2), (0.2, 0.38), (0.0, 0.42)], seg=14)
                parts.add("basket", v + [px_, py_, z_of(px_, py_)], f)
            else:
                r_ = RNG.uniform(0.16, 0.24)
                v, f = lathe([(0.0, 0.0), (r_ * 0.6, 0.0), (r_, r_ * 0.9), (r_ * 0.95, r_ * 1.7), (r_ * 0.7, r_ * 2.1),
                              (r_ * 0.78, r_ * 2.25)], seg=16, jitter=0.01, seed=k * 3 + j)
                parts.add("pot", v + [px_, py_, z_of(px_, py_) - 0.02], f)
    # Stone heaps of irregular granite (only with the bank: the stone comes out of the trench).
    for hx, hy, hr, hh in STONE_HEAPS:
        for _ in range(int(hr * hr * 70)):
            a = RNG.uniform(0, 2 * math.pi)
            r_ = hr * math.sqrt(RNG.uniform())
            x_, y_ = hx + r_ * math.cos(a), hy + r_ * math.sin(a)
            top = hh * (1 - (r_ / hr) ** 2)
            pos.append([x_, y_, z_of(x_, y_) + RNG.uniform(0, top) - 0.1])
            rot.append(RNG.uniform(0, 6.28, 3))
            s_ = RNG.uniform(0.25, 0.5)
            scl.append([s_, s_ * RNG.uniform(0.6, 0.9), s_ * RNG.uniform(0.45, 0.7)])
    build.point_cloud("stones_y1", pos, rot, scl, RNG.integers(0, 10, len(pos)), stone_coll)
    # Split oak for the fire, stacked against two stakes by the first hut (own stream).
    frng = np.random.default_rng(3104)
    look = np.random.default_rng(3601)   # only the look of the billets and trunks
    fx, fy, fh = FIREWOOD
    fz = z_of(fx, fy)
    h_ = math.radians(fh)
    ux, uy = math.cos(h_), math.sin(h_)     # along the stack
    for s_ in (-1, 1):
        p = (fx + ux * 0.85 * s_, fy + uy * 0.85 * s_)
        pole(parts, "wood", (*p, fz - 0.2), (*p, fz + 0.95), 0.04, sides=6)
    for row in range(6):
        for k in range(int(5 - row * 0.4)):
            off = -0.7 + (k + 0.5 * (row % 2)) * 0.3 + frng.normal(0, 0.03)
            cx_, cy_ = fx + ux * off, fy + uy * off
            r_ = frng.uniform(0.05, 0.08)
            L_ = frng.uniform(0.7, 0.9)
            zc = fz + r_ + row * 0.13
            p0 = (cx_ - uy * L_ / 2, cy_ + ux * L_ / 2, zc)
            p1 = (cx_ + uy * L_ / 2, cy_ - ux * L_ / 2, zc + frng.normal(0, 0.02))
            frng.uniform()   # (kept: the old choice of material, so the stack does not move)
            a_ = look.uniform(0, 2 * math.pi)   # split billets, chopped to length (no saw)
            hewn(parts, p0, p1, r_ * 2.0, look, wedge=(a_, a_ + look.uniform(1.6, 2.4)))
    # Granite lumps turned up by the digging: on the bank, in the trench and thrown on its outer
    # lip (own stream, so nothing else in the scene moves).
    srng = np.random.default_rng(3103)
    if not RECINTO:
        sp_ = np.zeros((0, 2))
    else:
        bank, trench, c = bank_lines()
        bp, bn = _along(bank, srng, 110, 0.05, 0.95)
        bn *= np.sign(((bp - c) * bn).sum(1))[:, None]
        bp = bp + bn * srng.normal(0.0, 1.2, len(bp))[:, None]
        tp, tn = _along(trench, srng, 70, 0.06, 0.94)
        tn *= np.sign(((tp - c) * tn).sum(1))[:, None]
        tp = tp + tn * srng.choice([0.0, TRENCH_HALF + 0.5], len(tp), p=[0.3, 0.7])[:, None] \
            + tn * srng.normal(0.0, 0.4, len(tp))[:, None]
        sp_ = np.concatenate([bp, tp])
    spos = [[x_, y_, z_of(x_, y_) - 0.05] for x_, y_ in sp_]
    if len(sp_):
        ss = srng.uniform(0.12, 0.32, len(sp_))
        build.point_cloud("stones_dug", spos, srng.uniform(0, 6.28, (len(sp_), 3)),
                          np.stack([ss, ss * srng.uniform(0.6, 0.9, len(ss)), ss * srng.uniform(0.45, 0.7, len(ss))], 1),
                          srng.integers(0, 10, len(sp_)), stone_coll)
    # Felled oaks: trunks stacked by the second hut, with their bark.
    lz = z_of(*LOGS)
    for k in range(9):
        layer = 0 if k < 5 else 1
        off = (k - 2) * 0.42 if layer == 0 else (k - 6.5) * 0.42
        r_ = RNG.uniform(0.12, 0.19)
        L_ = RNG.uniform(2.8, 4.2)
        p0 = np.array([LOGS[0] - L_ / 2, LOGS[1] + off, lz + r_ + layer * 0.33])
        p1 = p0 + [L_, RNG.normal(0, 0.1), 0]
        hewn(parts, p0, p1, r_, look, taper=0.9)   # felled with the axe: bevelled ends, bark
    # A heap of heather and bracken for the roof of the second hut (no straw of their own yet).
    tz = z_of(*THATCH_HEAP)
    v, f = lathe([(0.0, 0.85), (0.9, 0.7), (1.5, 0.35), (1.7, 0.0), (1.75, -0.1)], seg=24, jitter=0.06, seed=9)
    parts.add("brush", v * [1.25, 0.85, 1] + [THATCH_HEAP[0], THATCH_HEAP[1], tz], [face[::-1] for face in f],
              np.tile([0.10, 0.065, 0.045], (len(v), 1)) * RNG.uniform(0.75, 1.3, (len(v), 1)))
    pts = []
    for _ in range(520):
        a = RNG.uniform(0, 2 * math.pi)
        r_ = math.sqrt(RNG.uniform()) * 1.5
        pts.append([THATCH_HEAP[0] + r_ * math.cos(a) * 1.25, THATCH_HEAP[1] + r_ * math.sin(a) * 0.85,
                    tz + 0.85 * (1 - (r_ / 1.75) ** 2)])
    cut_coll = build.variant_collection("cut_brush", [lambda s=s: assets.thatch_tuft(s) for s in range(720, 726)],
                                        [mat_tinted("cut_brush", (0.55, 0.42, 0.36))])
    build.point_cloud("heap_brush", pts, [RNG.uniform(-0.6, 0.6, 3) * [1, 1, 5] for _ in pts],
                      [[0.9, 0.9, 0.9]] * len(pts), RNG.integers(0, 6, len(pts)), cut_coll)
    # Stakes and cord marking where the bank goes on (west of the gate and north of the
    # finished stretch): the line is laid out before it is dug.
    _r, ring_run = build_mods()
    for a, b in ((12.9, 15.0), (7.6, 9.2)) if RECINTO else ():
        line = ring_run(a, b)
        cen = _r.mean(axis=0)
        out = line - cen
        line = line + out / np.linalg.norm(out, axis=1, keepdims=True) * 1.5
        tops = []
        for p in line[::3]:
            z_ = z_of(*p)
            pole(parts, "wood", (*p, z_ - 0.15), (*p, z_ + 0.75), 0.025, sides=5)
            tops.append((p[0], p[1], z_ + 0.68))
        for p0, p1 in zip(tops[:-1], tops[1:]):
            mid = ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2 - 0.06)
            pole(parts, "rods", p0, mid, 0.006, sides=4)
            pole(parts, "rods", mid, p1, 0.006, sides=4)
    # Wattle pen for the stock at night, with a gap for the gate: half woven in year 1 (a stepped
    # front, bare stakes beyond it and bundles of rods waiting), finished years on (own stream).
    wrng = np.random.default_rng(3401)
    arc = [(PEN[0] + PEN[2] * math.cos(t), PEN[1] + PEN[2] * math.sin(t))
           for t in np.linspace(0.45, 2 * math.pi + 0.1, 90)]
    if RECINTO:
        wattle(parts, z_of, arc, False, 1.15, lambda z: 1.0, wrng)
        # A woven hurdle leaning across the gate.
        g0 = np.array([PEN[0] + PEN[2] * math.cos(0.12), PEN[1] + PEN[2] * math.sin(0.12)])
        g1 = np.array([PEN[0] + PEN[2] * math.cos(0.43), PEN[1] + PEN[2] * math.sin(0.43)])
        wattle(parts, z_of, [g0 + (g1 - g0) * 0.05, g0 + (g1 - g0) * 0.95], False, 1.0, lambda z: 1.0, wrng,
               post_gap=0.35)
    else:
        wattle(parts, z_of, arc, False, 1.15, lambda z: 0.72 - 0.42 * z + 0.05 * math.sin(z * 23), wrng)
        for t, hd in ((4.6, 15.0), (4.9, 30.0), (5.4, -70.0)):
            p = (PEN[0] + (PEN[2] + 1.4) * math.cos(t), PEN[1] + (PEN[2] + 1.4) * math.sin(t))
            rod_bundle(parts, (*p, z_of(*p)), math.degrees(t) + 90 + hd, wrng)
    if RECINTO:
        dress_households(bpy, parts, z_of, doors, caps, stone_coll, mats)
    parts.build(mats)
    for name, (coll, tl) in caps.items():
        if tl:
            build.point_cloud(f"cap_{name}", [t[0] for t in tl], [t[1] for t in tl], [t[2] for t in tl],
                              np.random.default_rng(4400).integers(0, 6, len(tl)), coll)
    if getattr(args, "groves", None) is not None:   # not when inicio.py borrows the scene
        for k, sm in enumerate(smokes):
            roof_smoke(bpy, sc, sm[0], sm[1], sm[2], args.smoke * sm[3], args.wind, k, *sm[4:])
        for k, (x_, y_, z_) in enumerate(camp_fires):   # warm light of the small fires
            ld = bpy.data.lights.new(f"campfire_{k}", "POINT")
            ld.energy = 90.0
            ld.color = (1.0, 0.55, 0.25)
            ld.shadow_soft_size = 0.15
            lo = bpy.data.objects.new(f"campfire_{k}", ld)
            sc.collection.objects.link(lo)
            lo.location = (x_, y_, z_ + 0.3)

    # Vegetation: the general scatter of build.py, then the year-1 additions.
    colls = {
        "trees": build.variant_collection("tree", [(lambda s=s, k=k: assets.tree(s, k, spring=True)) for s, k in
                                                   ((1, "oak"), (2, "oak"), (3, "oak"), (4, "oak"), (5, "hazel"),
                                                    (6, "hazel"), (7, "alder"), (8, "ash"))],
                                          [mats["bark"], mats["leaf"]]),
        "shrubs": build.variant_collection("shrub", [lambda s=s, k=k: assets.shrub(s, k) for s, k in
                                                     ((11, "gorse"), (12, "gorse"), (13, "heather"), (14, "heather"),
                                                      (15, "bracken"), (16, "gorse"))], [mats["bark"], mats["leaf"]]),
        "grass": build.variant_collection("grass", [lambda s=s: assets.grass_clump(s) for s in range(20, 26)],
                                          [mats["grass"]]),
    }
    build.scatter_vegetation(tiers, houses, ring, colls)
    # The oak wood still comes close to the hill: open oaks from 30 m outside the edge, and
    # stumps of the ones felled for the huts nearer in and inside the croa.
    sp = 7.0
    g = np.arange(-170, 170, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    dring, inside = build.poly_dist(xs, ys, ring)
    clear = np.hypot(xs - cam_xy[0], ys - cam_xy[1]) > 30
    gx0, gy0 = -1.6, -42.4
    path = np.array([[gx0, gy0], [gx0 + 12, gy0 - 20], [gx0 + 30, gy0 - 45], [gx0 + 60, gy0 - 70]])
    pd, _ = build.poly_dist(xs, ys, path, closed=False)
    ok = (~inside) & (dring > 28) & (np.hypot(xs, ys) < 150) & clear & (pd > 6) & (RNG.uniform(size=len(xs)) < 0.45)
    n = ok.sum()
    zs = np.array([z_of(x, y) for x, y in zip(xs[ok], ys[ok])])
    s_ = RNG.uniform(0.75, 1.1, n)
    build.point_cloud("near_oaks", np.stack([xs[ok], ys[ok], zs - 0.2], 1),
                      np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                      np.stack([s_, s_, s_], 1), RNG.integers(0, 6, n), colls["trees"])
    if getattr(args, "groves", False):
        # Oaks in ragged groves with clearings, not on the jittered grid that reads as an orchard
        # (Iria, 16-12, point 8). Same pass as the winter start screen (inicio.py).
        WOOD[0] = natural_wood(bpy, lambda xs_, ys_: build.terrain_height(near, far, np.asarray(xs_, float),
                                                                           np.asarray(ys_, float)))
    stumps = build.variant_collection("stump", [lambda s=s: stump_variant(s) for s in range(6)], [mats["stump_bark"], mats["cut"]])
    sp = 3.2
    g = np.arange(-90, 90, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    dring, inside = build.poly_dist(xs, ys, ring)
    near_work = np.zeros(len(xs), bool)
    for hx, hy, hrx, hry, _zz in houses:
        near_work |= np.hypot(xs - hx, ys - hy) < max(hrx, hry) + 1.0
    # No stumps on the bank, its berm and the trench (digging pulls the roots out and the fresh
    # earth buries whatever is left) nor on the floor of the two huts and their trodden ground
    # (Iria, 16-12).
    if RECINTO:
        bank, trench, _c = bank_lines()
        db, _ = _nearest(xs, ys, bank)
        dt, _ = _nearest(xs, ys, trench)
        near_work |= (db < 4.2) | (dt < TRENCH_HALF + 1.8)
    for hx, hy, hr in [HOUSE, FRAME] + (HOUSES_Y10 if RECINTO else []):
        near_work |= np.hypot(xs - hx, ys - hy) < hr + 3.2
    prob = np.where(inside, 0.09, np.where(dring < 30, 0.16, 0.0))
    ok = (RNG.uniform(size=len(xs)) < prob) & ~near_work
    n = ok.sum()
    zs = np.array([z_of(x, y) for x, y in zip(xs[ok], ys[ok])])
    # None right under a low camera (they fill the foreground as pale blobs). Hidden by scale, not
    # removed, so the random streams of the rest of the scene stay the same.
    vis = (np.hypot(xs[ok] - cam_xy[0], ys[ok] - cam_xy[1]) > 6.0)[:, None]
    build.point_cloud("stumps", np.stack([xs[ok], ys[ok], zs], 1),
                      np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1), np.full((n, 3), 1.4) * vis,
                      RNG.integers(0, 6, n), stumps)
    # Axe chips round the stumps felled most recently (own stream: the rest does not move).
    crng = np.random.default_rng(3102)
    fresh_cut = crng.uniform(size=n) < 0.55
    m = int(fresh_cut.sum())
    chip_coll = build.variant_collection("chips", [lambda s=s: chips(s) for s in range(3)], [mats["cut"]])
    build.point_cloud("chips", np.stack([xs[ok][fresh_cut], ys[ok][fresh_cut], zs[fresh_cut]], 1),
                      np.stack([np.zeros(m), np.zeros(m), crng.uniform(0, 6.28, m)], 1), np.full((m, 3), 1.0) * vis[fresh_cut],
                      crng.integers(0, 3, m), chip_coll)
    # Heath in the croa: heather, gorse and broom in flower where nobody works yet.
    heath = build.variant_collection("croa_heath", [lambda: assets.shrub(51, "heather"), lambda: assets.shrub(52, "heather"),
                                                    lambda: assets.shrub(53, "heather"), lambda: assets.shrub(54, "gorse"),
                                                    lambda: broom(55), lambda: broom(56), lambda: assets.shrub(57, "heather")],
                                     [mats["bark"], mats["leaf"]])
    sp = 0.7
    g = np.arange(-35, 35, sp)
    GX, GY = np.meshgrid(g, np.arange(-50, 50, sp))
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    dring, inside = build.poly_dist(xs, ys, ring)
    half = X0[0, -1]
    c = np.clip(((xs + half) / s0).astype(int), 0, X0.shape[0] - 1)
    r = np.clip(((ys + half) / s0).astype(int), 0, X0.shape[0] - 1)
    trod = A0["trodden"][r, c]
    ok = inside & (trod < 0.15) & (RNG.uniform(size=len(xs)) < 0.8)
    for hx, hy, hr, _hr2, _zz in houses:
        ok &= np.hypot(xs - hx, ys - hy) > hr + 0.8
    n = ok.sum()
    zs = Z0[r, c][ok]
    u = RNG.uniform(size=n)
    var = np.where(u < 0.72, RNG.integers(0, 3, n), np.where(u < 0.84, 3, np.where(u < 0.9, RNG.integers(4, 6, n), 6)))
    s_ = RNG.uniform(0.7, 1.25, n)
    build.point_cloud("croa_heath", np.stack([xs[ok], ys[ok], zs - 0.04], 1),
                      np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                      np.stack([s_, s_, s_ * RNG.uniform(0.8, 1.2, n)], 1), var, heath)
    print("croa heath", n)
    sp = 1.6
    g = np.arange(-110, 110, sp)
    GX, GY = np.meshgrid(g, g)
    xs = (GX + RNG.uniform(-sp / 2, sp / 2, GX.shape)).ravel()
    ys = (GY + RNG.uniform(-sp / 2, sp / 2, GY.shape)).ravel()
    c = np.clip(((xs + half) / s0).astype(int), 0, X0.shape[0] - 1)
    r = np.clip(((ys + half) / s0).astype(int), 0, X0.shape[0] - 1)
    hm = A0["heath"][r, c]
    dring, inside = build.poly_dist(xs, ys, ring)
    ok = (~inside) & (dring > 3) & (A0["trodden"][r, c] < 0.2) & (RNG.uniform(size=len(xs)) < hm * 0.9)
    ok &= np.hypot(xs - cam_xy[0], ys - cam_xy[1]) > 12
    n = ok.sum()
    u = RNG.uniform(size=n)
    var = np.where(u < 0.45, RNG.integers(0, 3, n), np.where(u < 0.8, 3, RNG.integers(4, 6, n)))
    s_ = RNG.uniform(0.8, 1.4, n)
    build.point_cloud("slope_scrub", np.stack([xs[ok], ys[ok], Z0[r, c][ok] - 0.05], 1),
                      np.stack([np.zeros(n), np.zeros(n), RNG.uniform(0, 6.28, n)], 1),
                      np.stack([s_, s_, s_], 1), var, heath)
    print("slope scrub", n)
    if WOOD[0] is not None:
        hfun = lambda xs_, ys_: build.terrain_height(near, far, np.asarray(xs_, float), np.asarray(ys_, float))
        moorland(bpy, build, hfun, WOOD[0], ring, cam_xy, heath, tiers=tiers)
        grove_fill(bpy, build, hfun, WOOD[0], ring, cam_xy, tiers, colls["trees"])

    place_people(z_of, people_mats)
    place_animals(z_of, mats["hide"])

    build.setup_world(args.sun_el, args.sun_az, 0.0)
    cam = bpy.data.cameras.new("cam")
    cam.lens = args.lens
    cam.clip_start = 0.1
    cam.clip_end = 20000
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    cx, cy, ch = args.cam
    co.location = (cx, cy, z_of(cx, cy) + ch)
    tx, ty, th = args.target
    build.look_at(co, (tx, ty, z_of(tx, ty) + th))
    build.setup_mist(250.0, 4500.0, (0.62, 0.68, 0.78))
    if args.check:
        from bpy_extras.object_utils import world_to_camera_view
        bpy.context.view_layer.update()
        for ob in sc.objects:
            if ob.name.split("_")[0] in ("person", "cow", "sheep", "goat", "pig", "dog"):
                p = world_to_camera_view(sc, co, ob.location)
                print("frame", ob.name, round(p.x, 2), round(p.y, 2), round(p.z, 1))
        return
    t1 = time.time()
    bpy.ops.render.render(write_still=True)
    print("render s", round(time.time() - t1, 1))


def caption(args):
    from PIL import Image, ImageDraw, ImageFont
    img = Image.open(args.caption).convert("RGB")
    W, H = img.size
    s = W / 1920
    sans = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
    sans_sb = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"

    def f(path, size):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            return ImageFont.load_default()

    # Caption text per view (Iria, 16-12): each view lists only what it shows.
    if args.recinto:
        body = [
            "Dato: el relieve (MDT05 y MDT25 del IGN, CC BY 4.0), que es el de hoy, con el parapeto que se levantó después.",
            "RECONSTRUCCIÓN, todo lo demás: el número, sitio y forma de las casas de postes y barro, sus techos de distinta edad, la leña,",
            "los cobertizos, las vasijas, las fosas selladas, la piel y la lana tendidas, el humo que sale por la paja (no hay chimeneas), el banco",
            "de tierra a medio hacer, la zanja, el cercado tejido, los tocones, la ropa, el ganado y la gente, y el reparto del monte en bosquetes",
            "de roble, brezal con tojo y pasto (RECONSTRUCCIÓN: el tipo de vegetación sale de los carbones de Castrolandín y de los pólenes del",
            "noroeste; el dibujo y las proporciones, no). No se conoce ninguna estructura de Castrolandín de esta fecha.",
        ]
    else:
        body = [
            "Dónde duermen: el que tiene techo, en su cabaña; los demás, en abrigos de varas y brezo o con parientes;",
            "algunos vuelven a dormir al castro viejo. Dato: el relieve (MDT05 y MDT25 del IGN, CC BY 4.0), el de hoy.",
            "RECONSTRUCCIÓN, todo lo demás: los abrigos con su lecho y su fuego (sin fuente), la cabaña de postes y barro con",
            "cubierta de brezo (aún no hay paja) y la segunda, ya habitable, con la pared a medio barrar; la leña, la fosa sellada,",
            "el cercado a medio tejer, los tocones, la ropa, el ganado y la gente, y el reparto del monte en bosquetes de roble, brezal con tojo y pasto",
            "(RECONSTRUCCIÓN: el tipo de vegetación sale de los carbones de Castrolandín y de los pólenes del noroeste; el dibujo y las proporciones, no).",
            "En Castrolandín no se conoce ninguna estructura de esta fecha.",
        ]
    lines = [(args.title, sans_sb, 26)] + [(t, sans, 21) for t in body]
    pad = int(22 * s)
    hbox = pad * 2 + int(sum(sz * 1.42 for _t, _f, sz in lines) * s)
    out = img.copy()
    over = Image.new("RGBA", (W, hbox), (16, 14, 12, 190))
    out.paste(over, (0, H - hbox), over)
    d = ImageDraw.Draw(out)
    y = H - hbox + pad
    for text, fn, sz in lines:
        d.text((int(28 * s), y), text, font=f(fn, int(sz * s)), fill=(236, 228, 214) if fn == sans_sb else (205, 196, 180))
        y += int(sz * 1.42 * s)
    out.save(args.out, quality=90)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar")
    ap.add_argument("--out", required=True)
    ap.add_argument("--res", default="960x540")
    ap.add_argument("--samples", type=int, default=16)
    ap.add_argument("--cam", type=float, nargs=3, default=[14.0, -96.0, 34.0], help="x y height above ground")
    ap.add_argument("--target", type=float, nargs=3, default=[6.0, -38.0, 0.0])
    ap.add_argument("--lens", type=float, default=30.0)
    ap.add_argument("--sun-el", type=float, default=26.0)
    ap.add_argument("--sun-az", type=float, default=215.0)
    ap.add_argument("--exposure", type=float, default=0.0)
    ap.add_argument("--threads", type=int, default=0, help="CPU threads for Cycles (0: all)")
    ap.add_argument("--smoke", type=float, default=2.0)
    ap.add_argument("--wind", type=float, default=160.0, help="direction the smoke drifts to, degrees from east")
    ap.add_argument("--caption")
    ap.add_argument("--title", help="caption title (default depends on --recinto)")
    ap.add_argument("--check", action="store_true", help="print where people and animals fall in the frame")
    ap.add_argument("--recinto", action="store_true",
                    help="the hill some 10-20 years on: bank and trench being raised, nine houses")
    ap.add_argument("--grid-wood", dest="groves", action="store_false",
                    help="keep the old jittered-grid oak wood instead of ragged groves")
    args = ap.parse_args(argv)
    if args.title is None:
        args.title = ("Castrolandín hacia el año 10–20 de la partida (hacia el 290–280 a. C.): nueve casas y el recinto a medio levantar"
                      if args.recinto else
                      "Castrolandín, año 1 de la partida (hacia el 300 a. C.): el grupo de Alto do Castro acaba de llegar")
    global WIND, MOOR_TINT
    WIND = args.wind
    MOOR_TINT = bool(getattr(args, "groves", False))
    if args.recinto:
        global RECINTO, SHELTERS
        RECINTO = True
        SHELTERS = []   # the shelters are long gone: every household has its hut
    else:
        global STONE_HEAPS
        STONE_HEAPS = []   # no bank, so no stone dug out of a trench
    if args.caption:
        caption(args)
    else:
        scene(args)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
