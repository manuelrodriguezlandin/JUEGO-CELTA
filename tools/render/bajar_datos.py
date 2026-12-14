"""Download the public IGN data used by the Castrolandín renders.

- MDT05 (5 m) around the castro and MDT25 (25 m) for the horizon, from the IGN
  elevation WCS (servicios.idee.es). Elevations come as whole metres.
- PNOA orthophotos of the croa (www.ign.es WMS), used to digitise the plan.

Licence: IGN/CNIG data, CC BY 4.0 ("© Instituto Geográfico Nacional"); see docs/licencias.md.
Runs with the Blender venv (needs numpy and tifffile), see README.md.

Usage: python bajar_datos.py --out DIR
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


def ortho(out):
    for name, bbox, w, h in (("croa.jpg", "42.6362,-8.5534,42.6376,-8.5515", 1260, 1260),
                             ("orto.jpg", "42.6342,-8.5557,42.6396,-8.5484", 1200, 1100)):
        open(os.path.join(out, name), "wb").write(fetch(f"{WMS}&BBOX={bbox}&WIDTH={w}&HEIGHT={h}"))
        print("PNOA", name)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    mdt5(args.out)
    mdt25(args.out)
    ortho(args.out)


if __name__ == "__main__":
    main()
