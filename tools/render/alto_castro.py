"""Alto do Castro hacia el 300 a. C. (fase 2): the plan of its earthworks, terraces and houses, in one place.

Pure numpy, no Blender: read by tools/unreal/relieve_ano1.py (the ditches and terraces are cut into the year-1
relief: a mesh cannot dig) and by tools/render/alto_juego.py (the parapet bank, the houses, the smoke points and
the check sheet). Sources: docs/historia/castros/alto-do-castro.md and docs/diseno/demo-unreal.md 12.3.

[CONSENSO] (Cobas y Parcero 2006: 11-12; Parcero en Ayan coord. 2002: 65-66): a spur at 272 m, 120 x 140 m with
its defences and terraces, a croa of 50 x 40 m (N-S x E-W); an earth parapet from the west to the south by the
north and the east (three quarters of the ring), much stronger on the north, where at the start of the 4th c. BC
it doubled in height and width with a new, bigger ditch further out; a ditch round almost all the enclosure and
another at the foot of the southern scarp; the remaining (south-west) arc closed by terraces that open to the
west, one of 35 m and one of 20 m across, at least three; round houses.
[RECONSTRUCCION]: every height, width and offset below, the third terrace, where the houses stand and how many
(7-10 smokes for 35-40 people after the group leaves, demo-unreal.md 12.3), their doors and the bank on the ground.
Fitted to the relief (IGN MDT05, year-1 version): the croa centre is the site of data/yacimientos.json as placed on
the heightmap (castrolandin_1009.json, local (178, -818)); the eastern ditch follows the hollow the MDT05 shows in
the neck (minimum of each profile at 32-50 m from the centre, bearings 45-105), and the southern ditch the break
of slope at the foot of the scarp (r = 46-52 m, bearings 150-200), both measured with terreno_ano1.Grid.

Frame: local metres of tools/render/geo.py (x east, y north, origin at the croa of Castrolandin); Unreal
X = x * 100, Y = -y * 100 cm. Bearings in degrees from north, clockwise.
"""
from __future__ import annotations

import math

import numpy as np

ORIGIN = (178.0, -818.0)        # croa centre: the site of castrolandin_1009.json ("alto_do_castro", local_m)
CROA_NS, CROA_EW = 25.0, 20.0   # half axes of the croa (50 x 40 m) [CONSENSO]

# Parapet, on the edge of the croa ellipse, from AZ_START clockwise to AZ_END (unwrapped: 284 .. 548 = 188).
# u (unwrapped bearing) -> crest height above the ground at the inner toe (m), inner toe s, crest from-to s,
# outer toe s (s = metres outside the edge of the croa along the bearing). North: doubled (Parcero 2002: 65-66).
PARAPET = (
    # u     H     s_in   c0    c1    s_out
    (284.0, 0.25, -3.0, -0.6, 0.4, 3.5),
    (296.0, 1.2, -3.0, -0.6, 0.4, 4.0),
    (318.0, 1.6, -3.2, -0.7, 0.4, 4.5),
    (336.0, 2.4, -4.5, -1.1, 0.5, 6.5),
    (360.0, 2.6, -4.8, -1.2, 0.6, 7.0),
    (405.0, 2.4, -4.5, -1.1, 0.5, 6.5),
    (425.0, 1.9, -3.6, -0.8, 0.4, 5.0),
    (450.0, 1.8, -3.5, -0.8, 0.4, 5.0),
    (495.0, 1.5, -3.2, -0.7, 0.4, 4.5),
    (520.0, 1.3, -3.0, -0.6, 0.4, 4.0),
    (536.0, 1.0, -3.0, -0.6, 0.4, 3.8),
    (548.0, 0.25, -3.0, -0.6, 0.4, 3.5),
)
AZ_START, AZ_END = PARAPET[0][0], PARAPET[-1][0]

# Main ditch, outside the parapet: u -> (centre s, half top width, depth below the chord of its lips), m.
# Further out and deeper on the north (the new ditch of phase 2); on the east, on the neck hollow of the MDT05.
DITCH_MAIN = (
    (284.0, 8.0, 2.0, 0.0),
    (296.0, 8.0, 2.6, 1.3),
    (318.0, 9.5, 3.0, 1.6),
    (336.0, 12.5, 3.8, 2.2),
    (360.0, 13.0, 4.0, 2.3),
    (405.0, 12.0, 3.8, 2.2),
    (425.0, 13.0, 3.2, 1.8),
    (435.0, 17.0, 3.0, 1.7),
    (450.0, 24.0, 3.0, 1.7),
    (465.0, 27.0, 3.0, 1.7),
    (480.0, 24.0, 3.0, 1.6),
    (495.0, 16.0, 2.8, 1.5),
    (510.0, 10.0, 2.6, 1.4),
    (525.0, 8.0, 2.5, 1.3),
    (540.0, 8.0, 2.5, 0.8),
    (548.0, 8.0, 2.0, 0.0),
)
# Ditch at the foot of the southern scarp: bearing -> (radius from the croa centre, half top width, depth).
DITCH_SOUTH = (
    (138.0, 50.0, 2.4, 0.0),
    (146.0, 50.0, 3.0, 1.6),
    (180.0, 50.0, 3.2, 1.8),
    (198.0, 49.0, 3.0, 1.6),
    (206.0, 48.0, 2.4, 0.0),
)

# Terraces of the south-west arc: (name, bearing and distance of the centre from the croa centre, radius m,
# share of the natural slope kept on the platform, what it rests on). Diameters 35 and 20 m [CONSENSO]; the third
# and every position [RECONSTRUCCION].
TERRACES = (
    ("A", 258.0, 41.0, 17.5, 0.35, "terraza de 35 m (Cobas y Parcero 2006: 11-12), la primera bajo la croa al oeste"),
    ("B", 222.0, 35.0, 10.0, 0.35, "terraza de 20 m (ídem), al suroeste, donde acaba el foso del sur"),
    ("C", 262.0, 70.0, 8.0, 0.4, "tercer recinto aterrazado («al menos tres», ídem), más abajo al oeste: sitio reconstruido"),
)
TERRACE_BLEND_M = 4.0           # the riser: from the platform to the natural ground
# The level's relief has a vertex every 4 m: a ditch 5-8 m across, cut as it is, comes out as a row of saw
# teeth (two vertices across, the triangles in the diagonal). The cut is softened by a Gaussian of this sigma
# and scaled back so the floor keeps about the depth of the table: the ditch reads a little wider and gentler.
MESH_SOFTEN_M = 2.0
MESH_SOFTEN_GAIN = 1.3

# Houses: (instance, piece, dx, dy from the croa centre in m, bearing of the door, smoke share 0-1, where).
# 9 houses for 35-40 people (demo-unreal.md 12.3: 7-10 smokes); 5 on the croa, 4 on the terraces, so the cones
# step down the west slope. The croa centre (the site of the level's check ray) is left free.
HOUSES = (
    ("A1", "SM_Alto_Casa_D6", -8.0, 9.0, 135.0, 1.0, "croa"),
    ("A2", "SM_Alto_Casa_D5a", 6.0, 11.0, 170.0, 0.8, "croa"),
    ("A3", "SM_Alto_Casa_D5b", 9.0, -2.0, 200.0, 0.9, "croa"),
    ("A4", "SM_Alto_Casa_D6", -9.0, -6.0, 120.0, 0.7, "croa"),
    ("A5", "SM_Alto_Casa_D5a", 3.0, -12.0, 60.0, 1.0, "croa"),
    ("A6", "SM_Alto_Casa_D6", -36.0, -1.0, 240.0, 0.9, "terraza A"),
    ("A7", "SM_Alto_Casa_D5b", -45.0, -15.0, 200.0, 0.6, "terraza A"),
    ("A8", "SM_Alto_Casa_D5a", -23.0, -26.0, 180.0, 0.8, "terraza B"),
    ("A9", "SM_Alto_Casa_D5b", -69.0, -10.0, 230.0, 0.5, "terraza C"),
)


def croa_r(az_deg):
    """Distance from the croa centre to the edge of the croa ellipse along a bearing (m)."""
    a = np.radians(az_deg)
    return 1.0 / np.sqrt((np.sin(a) / CROA_EW) ** 2 + (np.cos(a) / CROA_NS) ** 2)


def point(az_deg, r):
    """Local (x, y) at a bearing and distance from the croa centre."""
    a = np.radians(az_deg)
    return ORIGIN[0] + r * np.sin(a), ORIGIN[1] + r * np.cos(a)


def unwrap(az_deg):
    """Bearing -> u of the parapet tables (284 .. 644)."""
    return np.where(az_deg < AZ_START, az_deg + 360.0, az_deg)


def table(rows, u, col):
    xs = [r[0] for r in rows]
    return np.interp(u, xs, [r[col] for r in rows])


def parapet_at(u):
    """(H, s_in, c0, c1, s_out) of the parapet at unwrapped bearing u (scalars or arrays)."""
    return tuple(table(PARAPET, u, k) for k in range(1, 6))


def terrace_centre(t):
    return point(t[1], t[2])


def house_xy(h):
    return ORIGIN[0] + h[2], ORIGIN[1] + h[3]


# ------------------------------------------------------------------------------------- the relief
def _bilinear(h, x0, y0, step, x, y):
    """h[row, col] with row 0 at y0 (north) going south, col 0 at x0: bilinear at local (x, y)."""
    fc = (x - x0) / step
    fr = (y0 - y) / step
    c = np.clip(np.floor(fc).astype(int), 0, h.shape[1] - 2)
    r = np.clip(np.floor(fr).astype(int), 0, h.shape[0] - 2)
    tc, tr = fc - c, fr - r
    return (h[r, c] * (1 - tc) + h[r, c + 1] * tc) * (1 - tr) + (h[r + 1, c] * (1 - tc) + h[r + 1, c + 1] * tc) * tr


def _smooth(t):
    t = np.clip(t, 0.0, 1.0)
    return t * t * (3 - 2 * t)


def carve(h, x, y, step):
    """Cut the terraces and the ditches into the heights h (m; rows north -> south, local x and y of every
    cell, `step` m apart). Returns (new heights, dict of masks and volumes). Terraces first (cut and fill to a
    platform that keeps a share of the slope), then the ditches, which only ever lower the ground: their floor
    is `depth` below the straight line between their two lips, so where the MDT05 already has a hollow (the
    eastern neck) nothing is dug twice."""
    out = h.astype(float).copy()
    x0, y0 = float(x[0, 0]), float(y[0, 0])
    dx, dy = x - ORIGIN[0], y - ORIGIN[1]
    r = np.hypot(dx, dy)
    az = (np.degrees(np.arctan2(dx, dy)) + 360.0) % 360.0
    near = r < 110.0
    info = {"terraces": [], "ditch_px": 0}
    # terraces
    terrace_mask = np.zeros(h.shape, bool)
    for t in TERRACES:
        cx, cy = terrace_centre(t)
        inside = np.hypot(x - cx, y - cy) < t[3]
        X, Y, Z = x[inside] - cx, y[inside] - cy, out[inside]
        A = np.column_stack([X, Y, np.ones_like(X)])
        gx, gy, z0 = np.linalg.lstsq(A, Z, rcond=None)[0]
        plat = z0 + t[4] * (gx * (x - cx) + gy * (y - cy))
        # a platform on a slope is longer along the contour than down it, and its edge is not a compass circle
        g = math.hypot(gx, gy) or 1.0
        down = ((x - cx) * gx + (y - cy) * gy) / g
        along = ((x - cx) * -gy + (y - cy) * gx) / g
        theta = np.arctan2(down, along)
        wobble = 1.0 + 0.07 * np.sin(2 * theta + 0.9 * ord(t[0])) + 0.045 * np.sin(3 * theta + 1.7)
        d = np.hypot(along / 1.15, down / 0.87) / wobble
        zone = d < t[3] + TERRACE_BLEND_M
        w = _smooth((d[zone] - t[3]) / TERRACE_BLEND_M)
        before = out[zone].copy()
        out[zone] = plat[zone] + (out[zone] - plat[zone]) * w
        cell = step * step
        ch = out[zone] - before
        info["terraces"].append(dict(name=t[0], centre_local_m=[round(float(cx), 1), round(float(cy), 1)],
                                     radius_m=t[3], platform_z_m=round(float(z0), 2),
                                     cut_m3=int(-ch[ch < 0].sum() * cell), fill_m3=int(ch[ch > 0].sum() * cell)))
        terrace_mask |= zone
    # ditches: for every cell near one, the chord of its lips along the same bearing (on a scratch copy: the
    # cut is softened for the level's mesh before it is taken out of the ground)
    dig = np.zeros(h.shape)
    scratch = out.copy()
    u = unwrap(az)
    on_main = near & (u >= DITCH_MAIN[0][0]) & (u <= DITCH_MAIN[-1][0])
    sc, hw, dep = (table(DITCH_MAIN, u[on_main], k) for k in (1, 2, 3))
    _ditch(scratch, dig, on_main, az[on_main], croa_r(az[on_main]) + sc, hw, dep, r[on_main], x0, y0, step)
    on_south = near & (az >= DITCH_SOUTH[0][0]) & (az <= DITCH_SOUTH[-1][0])
    rc_, hw2, dep2 = (table(DITCH_SOUTH, az[on_south], k) for k in (1, 2, 3))
    _ditch(scratch, dig, on_south, az[on_south], rc_, hw2, dep2, r[on_south], x0, y0, step)
    info["ditch_design_m3"] = int(dig.sum() * step * step)
    info["ditch_design_max_m"] = round(float(dig.max()), 2)
    soft = _blur(dig, MESH_SOFTEN_M / step) * MESH_SOFTEN_GAIN
    out -= soft
    info["ditch_px"] = int((soft > 0.05).sum())
    info["ditch_m3"] = int(soft.sum() * step * step)
    info["ditch_max_m"] = round(float(soft.max()), 2)
    info["terrace_px"] = int(terrace_mask.sum())
    return out, info


def _blur(a, sigma_px):
    """Separable Gaussian blur (numpy only); keeps the sum."""
    rad = int(math.ceil(3 * sigma_px))
    k = np.exp(-0.5 * (np.arange(-rad, rad + 1) / sigma_px) ** 2)
    k /= k.sum()
    b = np.apply_along_axis(lambda m: np.convolve(np.pad(m, rad, mode="edge"), k, "valid"), 0, a)
    return np.apply_along_axis(lambda m: np.convolve(np.pad(m, rad, mode="edge"), k, "valid"), 1, b)


def _ditch(out, dig, mask, az, rc_, hw, dep, r, x0, y0, step):
    """Lower the cells of `mask` to the ditch whose centre is at radius rc_ along each cell's bearing."""
    d = np.abs(r - rc_)
    inside = d < hw
    if not inside.any():
        return
    a = np.radians(az)
    r_in, r_out = rc_ - hw, rc_ + hw
    z_in = _bilinear(out, x0, y0, step, ORIGIN[0] + r_in * np.sin(a), ORIGIN[1] + r_in * np.cos(a))
    z_out = _bilinear(out, x0, y0, step, ORIGIN[0] + r_out * np.sin(a), ORIGIN[1] + r_out * np.cos(a))
    t = (r - r_in) / np.maximum(r_out - r_in, 1e-6)
    chord = z_in + (z_out - z_in) * t
    shape = 0.5 * (1.0 + np.cos(np.pi * np.clip(d / np.maximum(hw, 1e-6), 0, 1)))   # rounded, silted floor
    want = chord - dep * shape
    idx = np.flatnonzero(mask.ravel())[inside]
    cur = out.ravel()[idx]
    new = np.minimum(cur, want[inside])
    flat_out = out.ravel()
    flat_dig = dig.ravel()
    flat_dig[idx] = np.maximum(flat_dig[idx], cur - new)
    flat_out[idx] = new


def ditch_lines(step_deg=4.0):
    """Centre lines of the ditches as local (x, y) polylines, with half width and depth: for the manifest."""
    lines = []
    us = np.arange(DITCH_MAIN[0][0], DITCH_MAIN[-1][0] + 1e-6, step_deg)
    pts = []
    for u in us:
        az = u % 360.0
        sc, hw, dep = (float(table(DITCH_MAIN, u, k)) for k in (1, 2, 3))
        x, y = point(az, float(croa_r(az)) + sc)
        pts.append((round(float(x), 1), round(float(y), 1), round(hw, 2), round(dep, 2)))
    lines.append(("foso", "foso que rodea casi todo el recinto, por fuera del parapeto; al norte, el nuevo de la "
                          "fase 2, mayor y más alejado", pts))
    pts = []
    for az in np.arange(DITCH_SOUTH[0][0], DITCH_SOUTH[-1][0] + 1e-6, step_deg):
        rr, hw, dep = (float(table(DITCH_SOUTH, az, k)) for k in (1, 2, 3))
        x, y = point(az, rr)
        pts.append((round(float(x), 1), round(float(y), 1), round(hw, 2), round(dep, 2)))
    lines.append(("foso_sur", "foso al pie del escarpe sur", pts))
    return lines


if __name__ == "__main__":
    for h in HOUSES:
        print(h[0], house_xy(h))
    for t in TERRACES:
        print(t[0], terrace_centre(t))
