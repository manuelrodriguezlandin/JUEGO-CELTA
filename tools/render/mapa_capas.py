"""Patches for the map's layer filter (decision 0072, second round: «una opción como de filtro en el que le
puedas quitar los nombres, quitar cosas que no te interesen»).

Names, signs, rumours, tracks and zones are SVG in the mock-up and switch off by themselves; the paths and the
rivers are drawn into the illustrated sheet (mapa_ilustrado.py). To switch those off, this script draws each view
again without them (`render(..., skip=...)`: everything else identical, the trees still leave the rides and
banks open) and keeps only the pixels that change, as transparent patches laid over the sheet:
  ilus-<vista>-sin-caminos.webp   what is under the paths (shown when «Caminos» is off)
  ilus-<vista>-sin-rios.webp      what is under the water (shown when «Ríos» is off)
  ilus-<vista>-sin-ambos.webp     where both cross (shown when both are off)
  ilus-vecinos-sin-senales.webp   the heath where the signs of the ancients are drawn (vecinos only)
for the comarca, the neighbours and the close view, into docs/maquetas/menus/v5/ (about 25 s per drawing).

  python3 tools/render/mapa_capas.py --mdt /tmp/castro-datos [--solo comarca,vecinos,cerca]

The Northwest sheet (mapa_noroeste.py) keeps its rivers: there the filter only takes off their names.
"""
import argparse
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mapa_ilustrado as mi  # noqa: E402


def patch(base, other, mask, path):
    """`other` where `mask`, transparent elsewhere; WebP with alpha (small: thin strips)."""
    a = np.asarray(other.convert("RGB"))
    alpha = (mask * 255).astype(np.uint8)
    im = Image.fromarray(np.dstack([a, alpha]), "RGBA")
    im.save(path, "WEBP", quality=88, method=6)
    print(path, f"{mask.mean():.1%} of the sheet, {os.path.getsize(path) / 1e3:.0f} kB")


def changed(a, b, grow=5):
    d = np.abs(np.asarray(a).astype(int) - np.asarray(b).astype(int)).max(axis=2) > 5
    m = Image.fromarray((d * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(grow))
    return np.asarray(m) > 0


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mdt", required=True, help="folder with far.npy (as mapa_ilustrado.py)")
    ap.add_argument("--solo", default="comarca,vecinos,cerca")
    a = ap.parse_args(argv)
    world = mi.World(a.mdt)
    for name in a.solo.split(","):
        full = mi.render(world, name, as_image=True)
        no_c = mi.render(world, name, skip=("caminos",), as_image=True)
        no_r = mi.render(world, name, skip=("rios",), as_image=True)
        none = mi.render(world, name, skip=("caminos", "rios"), as_image=True)
        mc, mr = changed(full, no_c), changed(full, no_r)
        base = os.path.join(mi.DEST, f"ilus-{name}")
        if name == "vecinos":                              # the signs of the ancients, drawn only in this view
            no_s = mi.render(world, name, skip=("senales",), as_image=True)
            patch(full, no_s, changed(full, no_s), base + "-sin-senales.webp")
        patch(full, no_c, mc, base + "-sin-caminos.webp")
        patch(full, no_r, mr, base + "-sin-rios.webp")
        patch(full, none, mc & mr, base + "-sin-ambos.webp")
        # the sheet in the mock-up must be this same drawing: say how far the saved JPEG is from it
        old = Image.open(base + ".jpg").convert("RGB")
        diff = np.abs(np.asarray(old).astype(int) - np.asarray(full).astype(int)).mean()
        print(name, f"mean difference with the saved sheet: {diff:.2f} (JPEG noise is about 1-2)")


if __name__ == "__main__":
    main(sys.argv[1:])
