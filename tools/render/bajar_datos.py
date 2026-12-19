"""Download the public IGN data used by the Castrolandín renders.

- MDT05 (5 m) around the castro and MDT25 (25 m) for the horizon, from the IGN
  elevation WCS (servicios.idee.es). Elevations come as whole metres.
- PNOA orthophotos of the croa (www.ign.es WMS), used to digitise the plan.
- For the far relief of Unreal (--lejano): MDT25 (+-21 km) and MDT200 (+-65 km) around the croa
  (tools/unreal/heightmap_lejano.py).
- For the map of the whole Northwest (mapa_noroeste.py, --noroeste): MDT200 of the same WCS for
  41.2-43.9 N, 10.2-3.7 W (Spain only: the IGN grid is 0 over the sea and over Portugal), and the
  Copernicus DEM GLO-90 tiles of northern Portugal (copernicus-dem-90m.s3.amazonaws.com, float32
  COGs: tifffile needs imagecodecs). Copernicus DEM licence: free of charge for any use, with the
  sentence "© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under
  COPERNICUS by the European Union and ESA; all rights reserved" (docs/licencias.md).

Licence: IGN/CNIG data, CC BY 4.0 ("© Instituto Geográfico Nacional"); see docs/licencias.md.
Runs with the Blender venv (needs numpy and tifffile), see README.md.

Usage: python bajar_datos.py --out DIR
       python bajar_datos.py --out DIR --noroeste      # only the Northwest grids
"""
import argparse
import io
import json
import os
import urllib.request

import numpy as np

WCS = "https://servicios.idee.es/wcs-inspire/mdt?SERVICE=WCS&VERSION=2.0.1&REQUEST=GetCoverage"
WMS = ("https://www.ign.es/wms-inspire/pnoa-ma?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap"
       "&LAYERS=OI.OrthoimageCoverage&STYLES=&CRS=EPSG:4258&FORMAT=image/jpeg")


def fetch(url):
    with urllib.request.urlopen(url, timeout=180) as r:
        return r.read()


def strip_multipart(raw, marker):
    """The WCS answers multipart/mixed; return the payload that starts at marker."""
    k = raw.find(marker)
    if k < 0:
        raise RuntimeError("unexpected WCS answer: " + raw[:200].decode("latin1", "replace"))
    return raw[k:]


def mdt5(out):
    url = WCS + "&COVERAGEID=Elevacion4258_5&SUBSET=Lat(42.619,42.655)&SUBSET=Long(-8.577,-8.527)&FORMAT=application/asc"
    body = strip_multipart(fetch(url), b"ncols").decode("latin1")
    end = body.find("\n--")
    if end > 0:
        body = body[:end]
    lines = body.split("\n")
    hdr = {}
    k = 0
    while lines[k].split() and lines[k].split()[0].lower() in ("ncols", "nrows", "xllcorner", "yllcorner", "cellsize", "nodata_value"):
        key, val = lines[k].split()[:2]
        hdr[key.lower()] = float(val)
        k += 1
    n = int(hdr["ncols"] * hdr["nrows"])
    z = np.array(" ".join(lines[k:]).split(), dtype=float)[:n].reshape(int(hdr["nrows"]), int(hdr["ncols"]))
    np.save(os.path.join(out, "mdt5.npy"), z)
    json.dump(hdr, open(os.path.join(out, "mdt5_hdr.json"), "w"))
    print("MDT05", z.shape, z.min(), z.max())


def mdt25(out):
    import tifffile
    url = WCS + "&COVERAGEID=Elevacion4258_25&SUBSET=Lat(42.55,42.72)&SUBSET=Long(-8.68,-8.42)&FORMAT=image/tiff"
    tif = strip_multipart(fetch(url), b"II*\x00")
    a = tifffile.imread(io.BytesIO(tif))
    np.save(os.path.join(out, "far.npy"), a)
    print("MDT25", a.shape, a.min(), a.max())


LEJANO_25 = "Lat(42.44,42.83)&SUBSET=Long(-8.82,-8.28)"      # +-21 km around the croa
LEJANO_200 = "Lat(42.05,43.23)&SUBSET=Long(-9.36,-7.74)"    # +-65 km around the croa


def lejano(out):
    """MDT25 (+-21 km) and MDT200 (+-65 km) for the far relief of Unreal (tools/unreal/heightmap_lejano.py)."""
    import tifffile
    for name, cov, box in (("lejano25", "Elevacion4258_25", LEJANO_25), ("lejano200", "Elevacion4258_200", LEJANO_200)):
        url = WCS + f"&COVERAGEID={cov}&SUBSET={box}&FORMAT=image/tiff"
        with tifffile.TiffFile(io.BytesIO(strip_multipart(fetch(url), b"II*\x00"))) as tf:
            page = tf.pages[0]
            a = page.asarray()
            sx, sy = page.tags["ModelPixelScaleTag"].value[:2]
            lon_left, lat_top = page.tags["ModelTiepointTag"].value[3:5]
        np.save(os.path.join(out, name + ".npy"), a)
        json.dump(dict(lat_top=lat_top, lon_left=lon_left, dlat=sy, dlon=sx, coverage=cov),
                  open(os.path.join(out, name + "_hdr.json"), "w"))
        print(cov, a.shape, a.min(), a.max())


def ortho(out):
    for name, bbox, w, h in (("croa.jpg", "42.6362,-8.5534,42.6376,-8.5515", 1260, 1260),
                             ("orto.jpg", "42.6342,-8.5557,42.6396,-8.5484", 1200, 1100)):
        open(os.path.join(out, name), "wb").write(fetch(f"{WMS}&BBOX={bbox}&WIDTH={w}&HEIGHT={h}"))
        print("PNOA", name)


NW_BOX = (41.2, 43.9, -10.2, -3.7)                  # lat_min, lat_max, lon_min, lon_max
COP = "https://copernicus-dem-90m.s3.amazonaws.com/{n}/{n}.tif"
COP_TILES = [(la, lo) for la in (41, 42) for lo in (9, 8, 7)]   # N41-N42, W009-W007: northern Portugal


def noroeste(out):
    import tifffile
    la0, la1, lo0, lo1 = NW_BOX
    url = WCS + f"&COVERAGEID=Elevacion4258_200&SUBSET=Lat({la0},{la1})&SUBSET=Long({lo0},{lo1})&FORMAT=image/tiff"
    with tifffile.TiffFile(io.BytesIO(strip_multipart(fetch(url), b"II*\x00"))) as tf:
        page = tf.pages[0]
        a = page.asarray()
        sx, sy = page.tags["ModelPixelScaleTag"].value[:2]
        lon_left, lat_top = page.tags["ModelTiepointTag"].value[3:5]
    np.save(os.path.join(out, "mdt200.npy"), a)
    json.dump(dict(lat_top=lat_top, lon_left=lon_left, dlat=sy, dlon=sx), open(os.path.join(out, "mdt200_hdr.json"), "w"))
    print("MDT200", a.shape, a.min(), a.max())
    for la, lo in COP_TILES:
        n = f"Copernicus_DSM_COG_30_N{la:02d}_00_W{lo:03d}_00_DEM"
        with tifffile.TiffFile(io.BytesIO(fetch(COP.format(n=n)))) as tf:
            t = tf.pages[0].asarray()
        np.save(os.path.join(out, f"cop_N{la}_W{lo}.npy"), t.astype(np.float32))
        print("GLO-90", n, t.shape)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--noroeste", action="store_true", help="only the grids of the whole Northwest")
    ap.add_argument("--lejano", action="store_true", help="only the MDT25 and MDT200 of the far relief (Unreal)")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    if args.lejano:
        lejano(args.out)
        return
    if args.noroeste:
        noroeste(args.out)
        return
    mdt5(args.out)
    mdt25(args.out)
    ortho(args.out)


if __name__ == "__main__":
    main()
