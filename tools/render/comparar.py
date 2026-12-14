#!/usr/bin/env python3
"""Side-by-side sheet to check the render against the evidence.

Panels: the PNOA orthophoto of the croa (croa.jpg from bajar_datos.py), the `top` render
of build.py at the same scale and, optionally, a crop of a published plan given with
--figura (it is not stored in the repository: copyright of its publisher).

Usage:
    python3 tools/render/comparar.py --orto datos/croa.jpg --render castrolandin-top.png --salida comparacion.png
    python3 tools/render/comparar.py ... --figura fig25.png --pie-figura "Parcero-Oubiña et al. 2009, fig. 25"
"""

from __future__ import annotations

import argparse

from PIL import Image, ImageDraw, ImageFont

SANS = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
SANS_SB = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"
# Same window of the orthophoto and of the top render (pixels of croa.jpg, 0.123 m/px).
WINDOW = (410, 300, 1010, 1100)


def fit(img: Image.Image, w: int, h: int) -> Image.Image:
    scale = min(w / img.width, h / img.height)
    return img.resize((int(img.width * scale), int(img.height * scale)), Image.LANCZOS)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--orto", required=True)
    ap.add_argument("--render", required=True)
    ap.add_argument("--figura")
    ap.add_argument("--pie-figura", default="Plano publicado")
    ap.add_argument("--salida", required=True)
    args = ap.parse_args()

    panels = [(Image.open(args.orto).convert("RGB").crop(WINDOW),
               "Ortofoto PNOA (IGN, CC BY 4.0): estructuras consolidadas hoy")]
    if args.figura:
        panels.append((Image.open(args.figura).convert("RGB"), args.pie_figura))
    render = Image.open(args.render).convert("RGB")
    if render.size != (1260, 1260):
        render = render.resize((1260, 1260), Image.LANCZOS)
    panels.append((render.crop(WINDOW), "Render cenital a la misma escala (reconstrucción)"))

    pw, ph, pad, cap = 600, 800, 24, 70
    sheet = Image.new("RGB", (pad + len(panels) * (pw + pad), ph + cap + 2 * pad), (246, 244, 239))
    d = ImageDraw.Draw(sheet)
    f = ImageFont.truetype(SANS, 19)
    fb = ImageFont.truetype(SANS_SB, 15)
    for i, (img, caption) in enumerate(panels):
        im = fit(img, pw, ph)
        x = pad + i * (pw + pad) + (pw - im.width) // 2
        y = pad + (ph - im.height) // 2
        sheet.paste(im, (x, y))
        d.rectangle([x - 1, y - 1, x + im.width, y + im.height], outline=(200, 196, 188))
        words, lines, line = caption.split(), [], ""
        for w in words:
            if f.getlength(line + " " + w) > pw:
                lines.append(line)
                line = w
            else:
                line = (line + " " + w).strip()
        lines.append(line)
        for k, text in enumerate(lines):
            d.text((pad + i * (pw + pad), pad + ph + 12 + k * 26), text, font=f, fill=(40, 38, 34))
    # 20 m scale bar on the orthophoto panel (0.123 m/px, scaled by the fit).
    s0 = fit(panels[0][0], pw, ph).width / panels[0][0].width
    bar = 20 / 0.1234 * s0
    x0, y0 = pad + 16, pad + ph - 30
    d.rectangle([x0, y0, x0 + bar, y0 + 6], fill=(255, 255, 255))
    d.text((x0, y0 - 20), "20 m", font=fb, fill=(255, 255, 255))
    sheet.save(args.salida)
    print("written", args.salida, sheet.size)


if __name__ == "__main__":
    main()
