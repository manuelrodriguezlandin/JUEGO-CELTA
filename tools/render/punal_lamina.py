"""Sheet of the antenna dagger after the San Cibrao de Las piece (Iria, 26-12: the measures read from the director's
PC): the dagger from the front and edge-on, its LOD1 and LOD2, sheathed and the sheath alone, at scale with a ruler.
Render of Blender in the cloud, not Unreal: the caption says so.

Needs Blender as a Python module and Pillow. Usage:
  python tools/render/punal_lamina.py              # docs/capturas/punal-san-cibrao.jpg (about 1 min)
  python tools/render/punal_lamina.py --prueba     # small and at 8 samples
"""
from __future__ import annotations

import argparse
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cabanas_juego as cj  # noqa: E402
import herramientas_juego as hj  # noqa: E402
import piezas_lamina as pl  # noqa: E402

SHEET = os.path.join(cj.ROOT, "docs", "capturas", "punal-san-cibrao.jpg")


def compose(img_path, marks, width_m, out_path, W):
    from PIL import Image, ImageDraw
    s = W / 2000
    pad = int(36 * s)
    ink, soft = (236, 228, 214), (196, 186, 168)
    img = Image.open(img_path).convert("RGB")
    notes = [
        "Medidas del modelo: empuñadura de bronce 7,7 × 3,6 × 2,4 cm; hoja de hierro 17,5 × 2,9 cm, 0,6 en el nervio; 25 cm en total. "
        "Vaina 20 cm con la contera.",
        "Antes (hasta el 26-12): 30 cm, hoja de 18 × 5,6 cm en la base y empuñadura de 11,5 × 6,2 cm, que se parecía solo a la pieza "
        "de Viladonga, toda de bronce y quizá votiva.",
        "CONSENSO: puño de bronce fundido y hoja de hierro (San Cibrao de Las, Museo de Ourense, Pieza del mes 6/2017: hoja 17,5 × 2,9, "
        "empuñadura 7,7 × 3,6 × 2,5; Taramundi, 243 × 30 × 6 mm).",
        "DEBATIDO: la fecha (Ourense, nada antes de mediados del s. II a. C.; Chao Samartín, desde el Bronce Final). "
        "RECONSTRUCCIÓN: la forma concreta del puño, la vaina de madera",
        "y cuero (Taramundi: contera de bronce y fibra vegetal o madera; el cuero, analogía ibérica) y que en el 300 a. C. haya una sola "
        "pieza en el castro, heredada y de prestigio.",
        "Mallas: game/Fuentes/Herramientas (SM_Herr_Punal, SM_Herr_Punal_Vaina; FBX en cm, LOD0-2); tools/render/herramientas_juego.py "
        "y punal_lamina.py. Todo hecho aquí; nada sale de otros juegos.",
    ]
    H = int(150 * s) + img.size[1] + int(170 * s) + len(notes) * int(36 * s) + pad
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((pad, int(22 * s)), "Puñal de antenas · con las medidas de San Cibrao de Las",
           font=hj.font("Caladea-Bold", int(44 * s)), fill=ink)
    d.text((pad, int(82 * s)), "Render de Blender en la nube con materiales provisionales por canal: NO es Unreal. "
           "Ortográfica, a escala, con su regla de 30 cm.", font=hj.font("Caladea-Italic", int(24 * s)), fill=soft)
    y = int(150 * s)
    lab = hj.font("Inter-SemiBold", int(21 * s))
    small = hj.font("Inter-Regular", int(18 * s))
    out.paste(img, (0, y))
    iw, ih = img.size
    for k, (label, uv, size) in enumerate(marks):
        text = "%s · %d cm" % (label, round(size * 100))
        px, py = uv[0] * iw, y + (1 - uv[1]) * ih + (int(32 * s) if k % 2 else 0)
        tw = d.textlength(text, font=lab)
        bx = min(max(px - tw / 2, 10), W - tw - 10)
        d.rectangle((bx - 6, py + 2, bx + tw + 6, py + 2 + int(28 * s)), fill=(22, 20, 18))
        d.text((bx, py + 4), text, font=lab, fill=(232, 222, 204))
    hj.ruler(d, pad, y + ih + int(96 * s), iw / width_m, 0.30, 0.01, 0.05, small)
    y += ih + int(150 * s)
    for line in notes:
        d.text((pad, y), line, font=hj.font("Inter-Regular", int(19 * s)), fill=(190, 180, 162))
        y += int(36 * s)
    out.save(out_path, quality=88)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--prueba", action="store_true")
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--tmp", default=os.environ.get("LAMINA_TMP", "/tmp/punal"))
    args = ap.parse_args(argv)
    os.makedirs(args.tmp, exist_ok=True)
    W = 1000 if args.prueba else 2000
    samples = 8 if args.prueba else 28
    t = {p["name"]: [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in cj.LODS]
         for p in hj.catalogue() if p["name"] in ("SM_Herr_Punal", "SM_Herr_Punal_Vaina")}
    lod = lambda n, k: t[n][k][0]  # noqa: E731
    items = [("de frente", lod("SM_Herr_Punal", 0), -0.30, 0.06, (0, 0, 0)),
             ("de canto", lod("SM_Herr_Punal", 0), -0.18, 0.06, (0, 0, 90)),
             ("LOD1", lod("SM_Herr_Punal", 1), -0.07, 0.06, (0, 0, 0)),
             ("LOD2", lod("SM_Herr_Punal", 2), 0.04, 0.06, (0, 0, 0)),
             ("envainado", pl.sheathed(t, "SM_Herr_Punal_Vaina", "SM_Herr_Punal"), 0.16, 0.06, (0, 0, 0)),
             ("vaina", lod("SM_Herr_Punal_Vaina", 0), 0.28, 0.06, (0, 0, 0))]
    png = os.path.join(args.tmp, "punal.png")
    width = 0.80
    marks = pl.panel(items, width, 0.42, 0.24, W, samples, args.threads, png)
    compose(png, marks, width, SHEET, W)
    print("lámina:", SHEET)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
