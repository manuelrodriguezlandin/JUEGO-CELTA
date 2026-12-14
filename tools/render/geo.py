"""Georeferencing helpers and terrain sampling for the Castrolandín scene.

Local frame: metres, x east, y north, origin at the centre of the croa as seen in
the PNOA orthophoto. Elevations are absolute metres above sea level.
"""
import json
import math

import numpy as np

LAT0 = 42.63682
LON0 = -8.55234
M_PER_DEG_LAT = 111132.0
M_PER_DEG_LON = 111320.0 * math.cos(math.radians(LAT0))


def to_local(lat, lon):
    return (lon - LON0) * M_PER_DEG_LON, (lat - LAT0) * M_PER_DEG_LAT


def to_geo(x, y):
    return LAT0 + y / M_PER_DEG_LAT, LON0 + x / M_PER_DEG_LON


# Orthophoto of the croa (croa.jpg): bbox and size.
ORTHO_BBOX = (42.6362, -8.5534, 42.6376, -8.5515)  # lat_min, lon_min, lat_max, lon_max
ORTHO_PX = 1260


def ortho_px_to_local(px, py):
    lat_min, lon_min, lat_max, lon_max = ORTHO_BBOX
    lon = lon_min + px / ORTHO_PX * (lon_max - lon_min)
    lat = lat_max - py / ORTHO_PX * (lat_max - lat_min)
    return to_local(lat, lon)


def _gauss_blur(a, sigma):
    r = int(3 * sigma) + 1
    k = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma) ** 2)
    k /= k.sum()
    p = np.pad(a, r, mode="edge")
    b = np.apply_along_axis(lambda m: np.convolve(m, k, "valid"), 0, p)
    return np.apply_along_axis(lambda m: np.convolve(m, k, "valid"), 1, b)


class Grid:
    """A regular lat/lon elevation grid with bilinear sampling in local metres."""

    def __init__(self, z, lon_left, lat_top, dlon, dlat, sigma=0.0):
        z = z.astype(np.float64)
        self.z = _gauss_blur(z, sigma) if sigma > 0 else z
        self.lon_left, self.lat_top, self.dlon, self.dlat = lon_left, lat_top, dlon, dlat

    def sample(self, x, y):
        lat, lon = to_geo(np.asarray(x, float), np.asarray(y, float))
        c = (lon - self.lon_left) / self.dlon - 0.5
        r = (self.lat_top - lat) / self.dlat - 0.5
        c = np.clip(c, 0, self.z.shape[1] - 1.001)
        r = np.clip(r, 0, self.z.shape[0] - 1.001)
        c0 = np.floor(c).astype(int)
        r0 = np.floor(r).astype(int)
        fc = c - c0
        fr = r - r0
        z = self.z
        return (z[r0, c0] * (1 - fc) * (1 - fr) + z[r0, c0 + 1] * fc * (1 - fr)
                + z[r0 + 1, c0] * (1 - fc) * fr + z[r0 + 1, c0 + 1] * fc * fr)


def load_grids(lidar_dir):
    near = np.load(f"{lidar_dir}/mdt5.npy")
    h = json.load(open(f"{lidar_dir}/mdt5_hdr.json"))
    cs = h["cellsize"]
    lat_top = h["yllcorner"] + cs * h["nrows"]
    near_grid = Grid(near, h["xllcorner"], lat_top, cs, cs, sigma=1.8)
    far = np.load(f"{lidar_dir}/far.npy")
    far_grid = Grid(far, -8.68, 42.72, 0.00022530329289428136, 0.00022516556291391537, sigma=0.8)
    return near_grid, far_grid
