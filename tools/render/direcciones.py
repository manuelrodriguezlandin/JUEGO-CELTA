"""Three visual directions for the two key screens (manager and «Tú»), decision 0048 §4.

Builds docs/maquetas/menus/direcciones.html (one file, images and fonts inside) from
tools/render/direcciones/plantilla.html, with the renders of the v4 mock-up:

  python3 tools/render/direcciones.py && node tools/render/direcciones/capturas.js

Same kit as the menus mock-up (fonts OFL, castro motifs and icons of maqueta_menus/); the
insular interlace of question 15 (option b) is never used here.
"""
import base64
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KIT = os.path.join(ROOT, "tools", "render", "maqueta_menus")
TEMPLATE = os.path.join(ROOT, "tools", "render", "direcciones", "plantilla.html")
MENUS = os.path.join(ROOT, "docs", "maquetas", "menus")
IMAGES = {"castro": "castro-ano1.jpg", "persona": "persona-ano1.jpg", "tu": "v4/tu-recorte.png",
          "ret-boutius": "v4/boutius.jpg", "ret-anderca": "v4/anderca.jpg", "ret-medama": "v4/medama.jpg",
          "ret-burnus": "v4/burnus.jpg", "ret-comea": "v4/comea.jpg", "vin-muerte": "v4/vin-muerte.jpg",
          "vin-asamblea": "v4/vin-asamblea.jpg", "mini-abrigo": "v4/mini-abrigo.jpg"}
FONTS = {"marcellus": "MarcellusSC-Regular.ttf", "sans": "AlegreyaSans-Regular.ttf", "sans-m": "AlegreyaSans-Medium.ttf",
         "sans-i": "AlegreyaSans-Italic.ttf", "serif": "Alegreya-Variable.ttf"}


def b64(path):
    return base64.b64encode(open(path, "rb").read()).decode("ascii")


def main():
    html = open(TEMPLATE, encoding="utf-8").read()
    for key, name in IMAGES.items():
        mime = "image/png" if name.endswith(".png") else "image/jpeg"
        html = html.replace(f"@@IMG:{key}@@", f"data:{mime};base64,{b64(os.path.join(MENUS, name))}")
    for key, name in FONTS.items():
        html = html.replace(f"@@FONT:{key}@@", "data:font/ttf;base64," + b64(os.path.join(KIT, "fuentes", name)))
    for name in sorted(set(re.findall(r"@@SVG:([a-z0-9-]+)@@", html))):
        if "licencia" in name:
            sys.exit(f"motif {name} is the option b of question 15: not in a game screen")
        html = html.replace(f"@@SVG:{name}@@", f'"data:image/svg+xml;base64,{b64(os.path.join(KIT, "motivos", name + ".svg"))}"')
    sprite = open(os.path.join(KIT, "iconos.svg"), encoding="utf-8").read()
    html = html.replace("@@SPRITE@@", sprite)
    left = re.findall(r"@@[A-Z]+:?[a-z0-9-]*@@", html)
    if left:
        sys.exit(f"unknown placeholders: {sorted(set(left))}")
    have = set(re.findall(r'<symbol id="([^"]+)"', sprite))
    used = set(re.findall(r'href="#([a-z0-9-]+)"', html))
    if used - have:
        sys.exit(f"icons missing from iconos.svg: {sorted(used - have)}")
    text = open(TEMPLATE, encoding="utf-8").read()
    for banned in (r"\b[Jj]untas?\b", r"\bCONSENSO\b", r"RECONSTRUCCIÓN", r"\bDEBATIDO\b"):
        if re.search(banned, text):
            sys.exit(f"banned word in the template: {banned}")
    out = os.path.join(MENUS, "direcciones.html")
    open(out, "w", encoding="utf-8").write(html)
    print(out, f"{len(html) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
