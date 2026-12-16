"""Distance from the croa of Castrolandín to the nearest watercourse, derived from the IGN
relief already used by the renders (MDT05 near, MDT25 far; CC BY 4.0).

No hydrography layer is downloaded: streams are traced from the relief itself (pits filled by
priority flood, D8 flow directions, contributing area) and a cell counts as a channel when its
catchment passes a threshold. The answer therefore depends on the threshold, so several are
printed. Small heads of streams may be seasonal: the relief cannot tell.

  python3 tools/render/cauce.py --lidar /tmp/castro-datos
(numpy only; a few seconds per grid)
"""
import argparse
import heapq
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

import geo  # noqa: E402

D8 = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]


def fill_and_route(z):
    """Priority-flood pit filling (Barnes et al. 2014) with D8 directions to the lower
    (or, on filled flats, the earlier processed) neighbour. Returns the receiver index or -1."""
    nr, nc = z.shape
    filled = z.copy()
    done = np.zeros(z.shape, bool)
    recv = np.full(nr * nc, -1, np.int64)
    heap = []
    for r in range(nr):
        for c in (0, nc - 1):
            heap.append((z[r, c], r * nc + c))
            done[r, c] = True
    for c in range(1, nc - 1):
        for r in (0, nr - 1):
            heap.append((z[r, c], r * nc + c))
            done[r, c] = True
    heapq.heapify(heap)
    order = []
    while heap:
        h, i = heapq.heappop(heap)
        order.append(i)
        r, c = divmod(i, nc)
        for dr, dc in D8:
            rr, cc = r + dr, c + dc
            if 0 <= rr < nr and 0 <= cc < nc and not done[rr, cc]:
                done[rr, cc] = True
                filled[rr, cc] = max(z[rr, cc], h)
                recv[rr * nc + cc] = i
                heapq.heappush(heap, (filled[rr, cc], rr * nc + cc))
    return np.array(order), recv


def accumulate(order, recv, cell_area):
    acc = np.full(len(recv), cell_area)
    for i in order[::-1]:
        j = recv[i]
        if j >= 0:
            acc[j] += acc[i]
    return acc


def analyse(name, z, lat_top, lon_left, dlat, dlon, thresholds_km2):
    nr, nc = z.shape
    lat = lat_top - (np.arange(nr) + 0.5) * dlat
    lon = lon_left + (np.arange(nc) + 0.5) * dlon
    LON, LAT = np.meshgrid(lon, lat)
    X, Y = geo.to_local(LAT, LON)
    cell = abs(dlat * geo.M_PER_DEG_LAT * dlon * geo.M_PER_DEG_LON)
    order, recv = fill_and_route(z)
    acc = accumulate(order, recv, cell).reshape(z.shape) / 1e6
    d = np.hypot(X, Y)
    span = (X.min(), X.max(), Y.min(), Y.max())
    print(f"\n{name}: {nr}x{nc} cells of {math.sqrt(cell):.1f} m, x {span[0]:.0f}..{span[1]:.0f} m, "
          f"y {span[2]:.0f}..{span[3]:.0f} m (edge effects: catchments cut at the border)")
    out = []
    for t in thresholds_km2:
        m = acc >= t
        if not m.any():
            continue
        k = np.argmin(np.where(m, d, np.inf))
        r, c = divmod(int(k), nc)
        bearing = (math.degrees(math.atan2(X[r, c], Y[r, c])) + 360) % 360
        print(f"  catchment >= {t:6.2f} km2: {d[r, c]:6.0f} m at bearing {bearing:3.0f} deg, "
              f"channel at {z[r, c]:.0f} m a.s.l., catchment there {acc[r, c]:.2f} km2")
        out.append((t, float(d[r, c]), bearing, float(z[r, c]), float(acc[r, c])))
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--lidar", required=True)
    a = ap.parse_args(argv)
    h = json.load(open(f"{a.lidar}/mdt5_hdr.json"))
    cs = h["cellsize"]
    near = np.load(f"{a.lidar}/mdt5.npy").astype(float)
    croa = geo.Grid(near, h["xllcorner"], h["yllcorner"] + cs * h["nrows"], cs, cs).sample(0.0, 0.0)
    print(f"Croa centre: {float(croa):.0f} m a.s.l. (MDT05)")
    analyse("MDT05", near, h["yllcorner"] + cs * h["nrows"], h["xllcorner"], cs, cs, [0.05, 0.1, 0.25, 0.5, 1.0])
    far = np.load(f"{a.lidar}/far.npy").astype(float)
    analyse("MDT25", far, 42.72, -8.68, 0.00022516556291391537, 0.00022530329289428136, [0.1, 0.5, 1.0, 5.0, 20.0])


if __name__ == "__main__":
    main(sys.argv[1:])
