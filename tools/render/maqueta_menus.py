"""Build the clickable mock-up of the menus (docs/maquetas/menus/index.html, encargo 0036).

The page is a single self-contained file: the template tools/render/maqueta_menus/plantilla.html
with its images (docs/maquetas/menus/*.jpg, made with the Blender pipeline: inicio.py and
ano1.py) inlined as data URIs, so it can be published or opened without anything else.
Standard library only.

  python3 tools/render/maqueta_menus.py            # writes docs/maquetas/menus/index.html
  node tools/render/maqueta_menus/capturas.js      # screenshots to docs/capturas/maqueta-menus/
"""
import base64
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TEMPLATE = os.path.join(ROOT, "tools", "render", "maqueta_menus", "plantilla.html")
OUTDIR = os.path.join(ROOT, "docs", "maquetas", "menus")
IMAGES = {"inicio": "inicio.jpg", "castro": "castro-ano1.jpg", "castro10": "castro-ano10-20.jpg",
          "persona": "persona-ano1.jpg"}


def main():
    html = open(TEMPLATE, encoding="utf-8").read()
    for key, name in IMAGES.items():
        data = base64.b64encode(open(os.path.join(OUTDIR, name), "rb").read()).decode("ascii")
        html = html.replace(f"@@IMG:{key}@@", f"data:image/jpeg;base64,{data}")
    left = re.findall(r"@@IMG:[a-z]+@@", html)
    if left:
        sys.exit(f"unknown images in the template: {sorted(set(left))}")
    # Names the director asked for, checked on every build (menus.md §15).
    text = open(TEMPLATE, encoding="utf-8").read()
    for must in ("Realista", "Se sabe", "Se discute", "Reconstruido", "Licencia creativa", "Asamblea", "el castro viejo",
                 "Alto do Castro"):
        if must not in text:
            sys.exit(f"missing required name: {must}")
    for banned in (r"Como fue", r"\b[Jj]untas?\b", r"\bCONSENSO\b", r"RECONSTRUCCIÓN", r"\bDEBATIDO\b", r"SIN VERIFICAR"):
        if re.search(banned, text):
            sys.exit(f"banned word in the template: {banned}")
    out = os.path.join(OUTDIR, "index.html")
    open(out, "w", encoding="utf-8").write(html)
    print(out, f"{len(html) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
