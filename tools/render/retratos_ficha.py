"""Provisional portraits for the rings of the interface cards (ficha, avisos), until the MetaHumans arrive (U2-U3).

A fixed set of busts by sex and age band, built with the same people pipeline as the menu portraits (retratos.py:
humano.py on the MakeHuman base mesh, CC0, and figura.py, own) and the same light, so every face looks made by the
same hand. Looks after docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md (0014 §4, faces of the Northwest):
long hair for everyone (Strabo III 3, 7), mostly dark hair and eyes, no tattoos nor paint, no torques, no brooch
(the bronze brooch is only Burnus'), undyed wool for children, dull uneven colours for adults. All of it is a
reconstruction: the caption says so.

Each portrait is a square PNG of 192 x 192 (the 96 design px of the big ring at 2x), opaque, the face centred, over
the blurred hut interior. game/Fuentes/Retratos/manifiesto.json lists them and the rule to pick one per person.

  /tmp/blendenv/bin/python tools/render/retratos_ficha.py --solo f_adulta_1 --samples 12 --tmp /tmp/rf   # one check
  /tmp/blendenv/bin/python tools/render/retratos_ficha.py --samples 32 --threads 4 --tmp /tmp/rf         # all renders
  python3 tools/render/retratos_ficha.py --componer --tmp /tmp/rf      # PNG, manifest and the contact sheet
  python3 tools/render/retratos_ficha.py --componer --conservar --tmp /tmp/rf   # after a --solo: keep the others
"""
import argparse
import json
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "game", "Fuentes", "Retratos")
SHEET = os.path.join(ROOT, "docs", "capturas", "interfaz", "retratos-ficha.jpg")
SIZE = 192
RENDER = 384

# Age bands of the game (years at the day shown) and how many portraits each sex has in each band.
BANDS = [("criatura", 0, 6, 2), ("nino", 7, 13, 3), ("joven", 14, 24, 3), ("adulto", 25, 44, 4), ("mayor", 45, 200, 3)]
BAND_WORD = {"criatura": "criatura (0–6)", "nino": "niñez (7–13)", "joven": "juventud (14–24)",
             "adulto": "adulta (25–44)", "mayor": "mayor (45 y más)"}

CAPTION = ("Retratos provisionales de las fichas y los avisos, hasta los MetaHuman. Todo es [RECONSTRUCCIÓN]: caras del "
           "Noroeste sin estudio de ADN que prediga el aspecto (mayoría de pelo castaño u oscuro y ojos oscuros, sin el "
           "tópico del «celta» rubio o pelirrojo), pelo largo en hombres y mujeres (Estrabón III 3, 7), barbas variadas y "
           "cortas, lana de colores apagados y desiguales y sin teñir en la niñez, alfiler de hueso, sin tatuajes, pinturas, "
           "torques ni fíbulas (indumentaria-y-aspecto.md). Malla base MakeHuman (CC0); lo demás, propio. Revisión de Iria "
           "pendiente.")


def specs():
    """The portraits as person specs for retratos.person (deterministic: seed per portrait)."""
    import retratos as R
    P = R.P
    adult_wool = ["pardo oscuro", "pardo", "gris", "teja apagado", "ocre pardo", "pardo rosado", "teja gastado",
                  "pardo rojizo", "rosado apagado", "negro pardo"]
    men_wool = ["pardo oscuro", "gris", "negro pardo", "pardo", "negro de roble", "ocre pardo"]
    child_wool = ["crudo", "hueso", "gris", "pardo"]
    hair_pool = ["castaño oscuro"] * 4 + ["negro"] * 3 + ["castaño"] * 3 + ["castaño claro"]
    out = []
    serial = 0
    for sex in ("F", "M"):
        for band, lo, hi, n in BANDS:
            for i in range(n):
                serial += 1
                rng = np.random.default_rng(9100 + serial)
                age = {"criatura": [5, 6][i % 2], "nino": [8, 10, 12][i % 3], "joven": [15, 19, 23][i % 3],
                       "adulto": [27, 32, 37, 42][i % 4], "mayor": [52, 60, 68][i % 3]}[band]
                adult = age >= 15
                skin = ["clara", "media", "media", "morena"][int(rng.integers(4))]
                hair = hair_pool[int(rng.integers(len(hair_pool)))]
                if sex == "F" and band == "adulto" and i == 3:
                    hair = "rojizo"          # one in thirty: present, not the norm
                keys = ["nose_w", "nose_len", "brow", "cheek", "jaw_w", "lips", "chin", "face_len"]
                face = {k: round(float(rng.uniform(-0.9, 0.9)), 2) for k in keys}
                if sex == "M" and adult:
                    face["jaw_w"] = round(abs(face["jaw_w"]) * 0.8 + 0.1, 2)
                h = {"criatura": 1.10, "nino": 1.22 + 0.06 * (age - 8) / 2}.get(band) or \
                    ((1.50 + rng.uniform(0, 0.08)) if sex == "F" else (1.59 + rng.uniform(0, 0.09)))
                if band == "mayor":
                    h -= 0.02
                p = dict(sex=sex, age=age, h=round(float(h), 3), skin=skin, hair=hair, seed=int(9100 + serial),
                         face=face, lean=round(float(rng.uniform(0.05, 0.8)), 2),
                         iris=[(0.06, 0.04, 0.02), (0.09, 0.05, 0.022), (0.07, 0.045, 0.02), (0.11, 0.07, 0.03),
                               (0.12, 0.08, 0.035)][int(rng.integers(5))])
                if band == "mayor":
                    p["grey"] = round(float(rng.uniform(0.25, 0.5)), 2)
                elif band == "adulto" and age >= 37:
                    p["grey"] = round(float(rng.uniform(0.05, 0.2)), 2)
                if not adult:
                    p["dress"] = P[child_wool[int(rng.integers(len(child_wool)))]]
                    if sex == "F":
                        # loose girls' hair clumped into two ropes in front, read as the two-plaits cliché
                        # (Iria 16-12): tied back or one plait down the back
                        p["style"], p["length"] = ("tied", round(float(rng.uniform(0.16, 0.24)), 2)) if i % 2 == 0 else \
                            ("plait", 0.26)
                    else:
                        p["style"], p["length"], p["messy"] = "loose", round(float(rng.uniform(0.10, 0.15)), 2), True
                elif sex == "F":
                    # Seen from the front a bun or a tie reads as short hair: most wear it loose or in one plait
                    # over the shoulder, so the long hair shows (never two plaits in front, Iria 16-12).
                    style = ["loose", "plait_front", "bun", "loose"][(i + serial) % 4]
                    p["style"] = "plait" if style == "plait_front" else style
                    p["front"] = style == "plait_front"
                    p["length"] = round(float(rng.uniform(0.34, 0.46)), 2)
                    p["dress"] = P[adult_wool[int(rng.integers(len(adult_wool)))]]
                    p["border"] = P["pardo oscuro"]
                    p["fade"] = round(float(rng.uniform(0.0, 0.3)), 2)
                    p["pin"] = "neck"
                    if rng.uniform() < 0.5:
                        p["band"] = P[["teja", "crudo", "pardo rojizo", "teja gastado"][int(rng.integers(4))]]
                    # No cloak on the women's busts: seen from 20 degrees its free edge over the left shoulder
                    # reads as a flat black board at 96 px (f_mayor_2, 22-12).
                else:
                    p["style"] = "loose"
                    p["length"] = round(float(rng.uniform(0.18, 0.30)), 2)
                    p["dress"] = P[men_wool[int(rng.integers(len(men_wool)))]]
                    p["beard"] = {"joven": [0.0, 0.004, 0.006], "adulto": [0.004, 0.008, 0.014, 0.018],
                                  "mayor": [0.012, 0.018, 0.022]}[band][i % (3 if band != "adulto" else 4)]
                    if band != "joven" and i % 2 == 0:
                        p["cloak"] = P[["negro pardo", "negro de roble"][i % 4 // 2]]
                        p["pin"] = "shoulder"
                if p.get("beard") == 0.0:
                    p.pop("beard")
                sx = "f" if sex == "F" else "m"
                bname = {"adulto": "adulta" if sex == "F" else "adulto", "mayor": "mayor", "joven": "joven",
                         "nino": "nina" if sex == "F" else "nino", "criatura": "criatura"}[band]
                out.append((f"{sx}_{bname}_{i + 1}", band, p))
    return out


def render_one(name, p, args):
    import bpy
    import retratos as R
    R.ARGS = argparse.Namespace(no_hair=False)
    rng = np.random.default_rng(p["seed"])
    sc = R.setup(f"{RENDER}x{RENDER}", args.samples, args.threads)
    import figura
    adult = p["age"] >= 15
    fig0 = figura.Figure(p["sex"], p["age"] + (6 if p["age"] >= 25 else 0), p["h"], face=p.get("face"),
                         lean=p.get("lean", 0.35))
    eye = fig0.lm["eye"]
    del fig0
    yaw = math.radians(20.0)
    dist = 0.95 if adult else 0.80
    cam_pos = eye + np.array([math.sin(yaw) * dist, -math.cos(yaw) * dist, 0.02])
    tgt = eye + np.array([0, 0, -0.035 if adult else -0.03])
    # Lighter brows than the menu busts: at 96 px the full ones read as a dark bar.
    brows = figura.brows
    figura.brows = lambda fig_, colour, rng_, density=1.0, grey=0.0: brows(fig_, colour, rng_, density * 0.6, grey)
    try:
        fig = R.person(p, rng, bust=True, look_at=cam_pos)
    finally:
        figura.brows = brows
    R.dress_person(fig, p, rng, full=False)
    R.fasten(fig, p)
    R.camera(cam_pos, tgt, 85)
    head = fig.lm["eye"]
    R.area_light("key", head + np.array([1.1, -0.9, 0.5]), head, 0.9, (1.0, 0.84, 0.68), 42)
    R.area_light("fill", head + np.array([-0.9, -1.2, 0.1]), head, 1.4, (0.75, 0.82, 1.0), 8)
    # rim weaker and less orange than in the menu busts: at 96 px it read as red streaks in dark hair
    R.area_light("rim", head + np.array([-0.7, 0.9, 0.35]), head, 0.6, (1.0, 0.78, 0.56), 22)
    sc.render.filepath = os.path.join(args.tmp, f"{name}.png")
    t0 = time.time()
    bpy.ops.render.render(write_still=True)
    print(name, "render s", round(time.time() - t0, 1), flush=True)


def compose(args):
    """Opaque 192 x 192 PNG over the blurred hut, the manifest and the contact sheet for Iria."""
    from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageFont
    os.makedirs(OUT, exist_ok=True)
    back = Image.open(os.path.join(ROOT, "docs", "maquetas", "menus", "corte-1-entera.jpg")).convert("RGB")
    W, H = back.size
    crop = back.crop((int(W * 0.30), 0, int(W * 0.30) + H, H)).resize((RENDER, RENDER), Image.LANCZOS)
    crop = ImageEnhance.Brightness(crop.filter(ImageFilter.GaussianBlur(RENDER / 26))).enhance(0.5)
    vg = Image.new("L", (RENDER, RENDER), 0)
    ImageDraw.Draw(vg).ellipse((-RENDER * 0.2, -RENDER * 0.2, RENDER * 1.2, RENDER * 1.25), fill=255)
    vg = vg.filter(ImageFilter.GaussianBlur(RENDER / 7))
    entries = []
    made = {}
    for name, band, p in specs():
        src = os.path.join(args.tmp, f"{name}.png")
        fn = f"retrato_{name}.png"
        if os.path.isfile(src):
            fg = Image.open(src).convert("RGBA")
            out = crop.copy()
            out.paste(fg, (0, 0), fg)
            out = Image.composite(out, ImageEnhance.Brightness(out).enhance(0.6), vg)
            out = out.resize((SIZE, SIZE), Image.LANCZOS)
            out.save(os.path.join(OUT, fn), optimize=True)
        elif args.conservar and os.path.isfile(os.path.join(OUT, fn)):
            out = Image.open(os.path.join(OUT, fn)).convert("RGB")     # not re-rendered: keep the one in the repo
        else:
            raise SystemExit(f"falta el render {src}")
        made[name] = out
        entries.append({"nombre": f"retrato_{name}", "archivo": fn, "sexo": p["sex"], "banda": band,
                        "edad_figura": p["age"], "pelo": f'{p["hair"]}, {p.get("style")}',
                        "certeza": "[RECONSTRUCCIÓN]"})
    doc = {
        "que": "Retratos provisionales para el aro de las fichas y de los avisos (U2–U3), hasta los MetaHuman. "
               "Generados por tools/render/retratos_ficha.py; no editar a mano.",
        "pie": CAPTION,
        "certeza": "[RECONSTRUCCIÓN] todo: caras, pelo, ropa y colores (revisión de Iria).",
        "fuentes": "docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md (§2.3, pelo y aspecto, lo que no va); "
                   "decisión 0014 §4; malla base MakeHuman hm08 (CC0, docs/licencias.md)",
        "tamano": [SIZE // 2, SIZE // 2], "png": [SIZE, SIZE], "escala_png": 2,
        "importar": {"TextureGroup": "UI", "MipGenSettings": "NoMipmaps", "CompressionSettings": "UserInterface2D (RGBA)",
                     "sRGB": True, "NeverStream": True},
        "uso": "Cuadrado opaco con la cara en el centro: se recorta en redondo con «mascara_circulo» dentro de "
               "«ficha_retrato_aro» (96), «ficha_cara_aro» (40), «aviso_aro» (52) o «aviso_aro_pide» (72).",
        "bandas": [{"banda": b, "edad_min": lo, "edad_max": hi, "cuantos": n} for b, lo, hi, n in BANDS],
        "eleccion": "Estable por persona: banda por su edad del día y sexo; dentro de la banda, el índice "
                    "(id × 2654435761 mod 2^32) mod «cuantos», en el orden de «retratos». Al cambiar de banda cambia "
                    "de retrato (crece). Una persona sin sexo conocido o sin edad lleva el icono de lo que es.",
        "retratos": entries,
    }
    with open(os.path.join(OUT, "manifiesto.json"), "w", encoding="utf-8") as fh:
        json.dump(doc, fh, ensure_ascii=False, indent=1)
        fh.write("\n")
    # Contact sheet: one row per band, women left, men right, each face in its ring size.
    fonts = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
    ftit = ImageFont.truetype(os.path.join(fonts, "MarcellusSC-Regular.ttf"), 34)
    flab = ImageFont.truetype(os.path.join(fonts, "AlegreyaSans-Medium.ttf"), 22)
    fcap = ImageFont.truetype(os.path.join(fonts, "AlegreyaSans-Regular.ttf"), 21)
    cell, gap, left = 200, 18, 250
    cols = 4
    sw = left + 2 * cols * (cell + gap) + 60 + 40
    sh = 120 + len(BANDS) * (cell + 50) + 190
    sheet = Image.new("RGB", (sw, sh), (26, 19, 13))
    d = ImageDraw.Draw(sheet)
    d.text((40, 36), "Retratos provisionales de las fichas · 30 por edad y sexo", font=ftit, fill=(241, 231, 211))
    d.text((left, 92), "Mujeres", font=flab, fill=(230, 180, 110))
    d.text((left + cols * (cell + gap) + 60, 92), "Hombres", font=flab, fill=(230, 180, 110))
    mask = Image.new("L", (SIZE * 4, SIZE * 4), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, SIZE * 4 - 1, SIZE * 4 - 1), fill=255)
    mask = mask.resize((SIZE, SIZE), Image.LANCZOS)
    for r, (band, lo, hi, n) in enumerate(BANDS):
        y = 130 + r * (cell + 50)
        d.text((40, y + cell // 2 - 14), BAND_WORD[band], font=flab, fill=(203, 187, 158))
        for s, sx in enumerate(("f", "m")):
            k = 0
            for name, b, p in specs():
                if b != band or not name.startswith(sx + "_"):
                    continue
                x = left + s * (cols * (cell + gap) + 60) + k * (cell + gap)
                im = made[name]
                sheet.paste(im, (x + (cell - SIZE) // 2, y), mask)
                d.ellipse((x + (cell - SIZE) // 2 - 2, y - 2, x + (cell + SIZE) // 2 + 1, y + SIZE + 1),
                          outline=(241, 231, 211), width=2)
                d.text((x + 8, y + SIZE + 6), f'{name} · {p["age"]}', font=fcap, fill=(168, 152, 127))
                k += 1
    # caption, wrapped
    words, line, yy = CAPTION.split(), "", sh - 170
    for w in words:
        if d.textlength(line + " " + w, font=fcap) > sw - 80:
            d.text((40, yy), line, font=fcap, fill=(203, 187, 158))
            yy += 28
            line = w
        else:
            line = (line + " " + w).strip()
    d.text((40, yy), line, font=fcap, fill=(203, 187, 158))
    sheet.save(SHEET, quality=88, optimize=True)
    print("lámina:", os.path.relpath(SHEET, ROOT), sheet.size)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--tmp", default="/tmp/retratos_ficha")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=0)
    ap.add_argument("--solo", default="")
    ap.add_argument("--componer", action="store_true")
    ap.add_argument("--lista", action="store_true")
    ap.add_argument("--conservar", action="store_true",
                    help="al componer, usar el PNG del repositorio de los retratos que no se han vuelto a renderizar")
    args = ap.parse_args(argv)
    os.makedirs(args.tmp, exist_ok=True)
    if args.lista:
        for name, band, p in specs():
            print(name, band, p["age"], p["hair"], p.get("style"), p.get("beard", ""), p.get("grey", ""))
        return
    if args.componer:
        compose(args)
        return
    want = set(args.solo.split(",")) if args.solo else None
    for name, band, p in specs():
        if want and name not in want:
            continue
        if not want and os.path.isfile(os.path.join(args.tmp, f"{name}.png")):
            continue
        render_one(name, p, args)


if __name__ == "__main__":
    main(sys.argv[1:])
