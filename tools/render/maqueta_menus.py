"""Build the clickable mock-up of the menus (docs/maquetas/menus/index.html, encargo 0036; v3 with
the warm style of decision 0042).

The page is a single self-contained file: the template tools/render/maqueta_menus/plantilla.html
with everything inlined as data URIs, so it can be published or opened without anything else:
- images: docs/maquetas/menus/*.jpg, made with the Blender pipeline (inicio.py, ano1.py and
  cabana_corte.py);
- fonts: tools/render/maqueta_menus/fuentes/*.ttf (SIL Open Font License, docs/licencias.md);
- motifs and material textures: tools/render/maqueta_menus/motivos/*.svg (motivos.py, own drawing);
- icons: tools/render/maqueta_menus/iconos.svg (own drawing), inlined as an SVG sprite.
Standard library only.

  python3 tools/render/maqueta_menus/motivos.py    # only if the motifs change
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
          "persona": "persona-ano1.jpg", "corte1": "corte-1-entera.jpg", "corte2": "corte-2-techo.jpg",
          "corte3": "corte-3-paredes.jpg"}
# v4 (0044, menus.md §21): portraits, the «Tú» figure, hut miniatures and notice vignettes, made by
# tools/render/retratos.py (--componer) into docs/maquetas/menus/v4/.
for _n in ("comea", "burnus", "boutius", "anderca", "medama", "andergus", "alluquius", "deocena"):
    IMAGES[f"ret-{_n}"] = f"v4/{_n}.jpg"
for _n in ("tu-frente", "tu-espalda", "tu-ligera", "mini-acabada", "mini-medio", "mini-sintecho", "mini-abrigo", "vin-muerte",
           "vin-asamblea"):
    IMAGES[_n] = f"v4/{_n}.jpg"
# v5 (ADR 0051, menus.md §22): watercolour plates for the painted notebook, made by tools/render/acuarela.py.
for _n in ("tu-acuarela", "tu-acuarela-espalda", "castro-acuarela", "mapa-niebla", "mapa-caza"):
    IMAGES[_n] = f"v5/{_n}.png"
IMAGES["mapa-base"] = "v5/mapa-base.jpg"      # opaque: JPEG, so the page decodes it quickly
# v5d (0054 §6): the illustrated map at two scales (tools/render/mapa_ilustrado.py)
IMAGES["ilus-comarca"] = "v5/ilus-comarca.jpg"
IMAGES["ilus-cerca"] = "v5/ilus-cerca.jpg"
IMAGES["ilus-persona"] = "v5/ilus-persona.jpg"   # v5e: the person's own map (same land, her fog)
IMAGES["ilus-noroeste"] = "v5/ilus-noroeste.jpg"   # v5g: the whole Northwest (tools/render/mapa_noroeste.py)
# Seasons of the person view (tools/render/estaciones.py, 18-12): autumn for the slaughter talk
# (#S9&ch=matanza). The winter and burnt-heath ones wait for their screens (M1, stage 4).
IMAGES["persona-otono"] = "estaciones/persona-otono.jpg"
IMAGES["ilus-vecinos"] = "v5/ilus-vecinos.jpg"   # v6 (0060): the comarca with its neighbours (mapa_ilustrado.py --solo vecinos)
IMAGES["ilus-laguna"] = "v5/ilus-laguna-conocida.jpg"   # v10 (P941): the laguna once seen, a patch (mapa_ilustrado.py --laguna)
# v11 (0072): the cloud banks round the plates (menus_mapa.py) are out since the second round (the director did not
# like them): the plates have frames drawn in the page (&marco=a|b|c). docs/maquetas/menus/v11/ stays as it was.
# v13 (0072, 3rd round): no frames; three ways for the start plate (&portada=1|2|3, default 1: full bleed), done in the page.
# v12 (0072, 2nd round): the map's layer filter; what is drawn into the sheet comes off with patches (mapa_capas.py)
for _v in ("comarca", "vecinos", "cerca"):
    for _c in ("caminos", "rios", "ambos"):
        IMAGES[f"ilus-{_v}-sin-{_c}"] = f"v5/ilus-{_v}-sin-{_c}.webp"
IMAGES["ilus-vecinos-sin-senales"] = "v5/ilus-vecinos-sin-senales.webp"
KIT = os.path.join(ROOT, "tools", "render", "maqueta_menus")
FONTS = {"marcellus": "MarcellusSC-Regular.ttf", "sans": "AlegreyaSans-Regular.ttf", "sans-m": "AlegreyaSans-Medium.ttf",
         "sans-i": "AlegreyaSans-Italic.ttf", "serif": "Alegreya-Variable.ttf"}


def b64(path):
    return base64.b64encode(open(path, "rb").read()).decode("ascii")


def main():
    html = open(TEMPLATE, encoding="utf-8").read()
    for key, name in IMAGES.items():
        data = base64.b64encode(open(os.path.join(OUTDIR, name), "rb").read()).decode("ascii")
        mime = {"png": "image/png", "webp": "image/webp"}.get(name.rsplit(".", 1)[-1], "image/jpeg")
        html = html.replace(f"@@IMG:{key}@@", f"data:{mime};base64,{data}")
    for key, name in FONTS.items():
        html = html.replace(f"@@FONT:{key}@@", "data:font/ttf;base64," + b64(os.path.join(KIT, "fuentes", name)))
    for name in sorted(set(re.findall(r"@@SVG:([a-z0-9-]+)@@", html))):
        path = os.path.join(KIT, "motivos", name + ".svg")
        if not os.path.exists(path):
            sys.exit(f"unknown motif {name}: run tools/render/maqueta_menus/motivos.py")
        html = html.replace(f"@@SVG:{name}@@", f'"data:image/svg+xml;base64,{b64(path)}"')
    html = html.replace("@@SPRITE@@", open(os.path.join(KIT, "iconos.svg"), encoding="utf-8").read())
    left = re.findall(r"@@[A-Z]+:?[a-z0-9-]*@@", html)
    if left:
        sys.exit(f"unknown placeholders in the template: {sorted(set(left))}")
    # Every icon used in the template must exist in the sprite.
    sprite = open(os.path.join(KIT, "iconos.svg"), encoding="utf-8").read()
    have = set(re.findall(r'<symbol id="([^"]+)"', sprite))
    used = set(re.findall(r'href="#([a-z0-9-]+)"', html)) | set(re.findall(r"'(i[cb]-[a-z0-9-]+|ob-[a-z0-9-]+)'", html))
    used -= set(re.findall(r'<g id="([^"]+)"', html))     # local drawings of the template (map miniatures)
    used -= set(re.findall(r'<symbol id="([^"]+)"', html))  # v11: the castro motifs in ink, defined in the template
    if used - have:
        sys.exit(f"icons missing from iconos.svg: {sorted(used - have)}")
    # Names the director asked for, checked on every build (menus.md §15).
    text = open(TEMPLATE, encoding="utf-8").read()
    for must in ("Realista", "Se sabe", "Se discute", "Reconstruido", "Licencia creativa", "Asamblea", "el castro viejo",
                 "Alto do Castro", "LICENCIA · SOLO MUESTRA"):
        if must not in text:
            sys.exit(f"missing required name: {must}")
    for banned in (r"Como fue", r"\b[Jj]untas?\b(?! gente)", r"\bCONSENSO\b", r"RECONSTRUCCIÓN", r"\bDEBATIDO\b", r"SIN VERIFICAR"):
        if re.search(banned, text):
            sys.exit(f"banned word in the template: {banned}")
    # Option b of question 15 (insular interlace) only on the comparison sheet, never in a game screen.
    q0, q1 = text.find('id="Q15"'), text.find('id="ICO"')
    for m in re.finditer(r'class="[^"]*\bd-b\b', text):
        if not q0 < m.start() < q1:
            sys.exit("option b of question 15 used outside the comparison sheet Q15")
    out = os.path.join(OUTDIR, "index.html")
    open(out, "w", encoding="utf-8").write(html)
    print(out, f"{len(html) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
