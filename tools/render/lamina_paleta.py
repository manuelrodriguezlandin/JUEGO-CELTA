"""Palette sheet of wool, dyes, leather, ornaments, skin and hair for Castrolandín c. 300 BC.

Draws procedural cloth swatches (coarse 2/2 twill with uneven, hairy yarn) from paleta.py.
Needs numpy and Pillow only (no Blender):
  python lamina_paleta.py --out docs/arte/paleta-300ac.jpg
"""
import argparse
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paleta  # noqa: E402

SERIF_B = "/usr/share/fonts/truetype/crosextra/Caladea-Bold.ttf"
SERIF_I = "/usr/share/fonts/truetype/crosextra/Caladea-Italic.ttf"
SANS = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
SANS_SB = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"


def font(path, size):
    try:
        return ImageFont.truetype(path, size)
    except OSError:
        return ImageFont.load_default()


def cloth(rgb, w, h, seed, worn=False, kind="wool", rgb2=None, pattern=None):
    """A swatch as a float array (h, w, 3) in sRGB 0..1."""
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:h, 0:w].astype(float)
    base = np.array(rgb, float)
    img = np.tile(base, (h, w, 1))
    if pattern == "check" and rgb2 is not None:
        # Small check of two close natural wools: threads of the second colour every few mm.
        bx = (xx // 9).astype(int) % 2 == 1
        by = (yy // 9).astype(int) % 2 == 1
        img[bx & by] = np.array(rgb2, float)
        img[bx ^ by] = 0.5 * (np.array(rgb, float) + np.array(rgb2, float))
    elif pattern == "hem" and rgb2 is not None:
        img[yy > h * 0.78] = np.array(rgb2, float)
        img[(yy > h * 0.70) & (yy < h * 0.74)] = np.array(rgb2, float)
    if kind in ("wool", "check", "hem"):
        # Uneven hand-spun yarn: each thread (row and column) a little thicker, thinner, lighter or darker.
        row = 1 + 0.10 * rng.standard_normal(h)
        colv = 1 + 0.06 * rng.standard_normal(w)
        img *= (row[:, None] * colv[None, :])[..., None]
        # 2/2 twill: diagonal ribs every 4 px.
        twill = 1 + 0.07 * np.sign(np.sin((xx + yy) * np.pi / 2.0))
        img *= twill[..., None]
        # Dye taken up unevenly: broad soft blotches.
        blot = np.zeros((h // 16 + 2, w // 16 + 2))
        blot += rng.standard_normal(blot.shape)
        blot = np.kron(blot, np.ones((16, 16)))[:h, :w]
        k = np.ones(9) / 9
        blot = np.apply_along_axis(lambda r: np.convolve(r, k, "same"), 1, blot)
        blot = np.apply_along_axis(lambda r: np.convolve(r, k, "same"), 0, blot)
        img *= (1 + 0.06 * blot)[..., None]
        # Hairy fibres: short light and dark strokes (kemp from primitive sheep).
        pil = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
        d = ImageDraw.Draw(pil)
        for _ in range(int(w * h / 260)):
            x0, y0 = rng.uniform(0, w), rng.uniform(0, h)
            ang = rng.uniform(0, np.pi)
            ln = rng.uniform(4, 14)
            f = rng.choice([1.35, 0.7])
            c = tuple(int(min(255, v * 255 * f)) for v in img[int(y0), int(x0)])
            d.line([(x0, y0), (x0 + ln * np.cos(ang), y0 + ln * np.sin(ang))], fill=c, width=1)
        img = np.asarray(pil, float) / 255.0
    elif kind == "leather":
        n = rng.standard_normal((h // 3 + 2, w // 3 + 2))
        n = np.kron(n, np.ones((3, 3)))[:h, :w]
        img *= (1 + 0.05 * n)[..., None]
    elif kind == "fleece":
        pil = Image.fromarray((np.clip(img * 0.8, 0, 1) * 255).astype(np.uint8))
        d = ImageDraw.Draw(pil)
        for _ in range(int(w * h / 30)):
            x0, y0 = rng.uniform(0, w), rng.uniform(0, h)
            f = rng.uniform(0.75, 1.3)
            c = tuple(int(min(255, v * 255 * f)) for v in base)
            d.arc([x0, y0, x0 + 9, y0 + 7], rng.uniform(0, 360), rng.uniform(0, 360) + 200, fill=c, width=2)
        img = np.asarray(pil, float) / 255.0
    elif kind == "metal":
        g = 1 + 0.25 * (yy / h - 0.5) + 0.04 * rng.standard_normal((h, w))
        img *= g[..., None]
    elif kind == "glass":
        img *= (1 + 0.15 * np.cos(xx / w * np.pi))[..., None]
        # Four pairs of "eyes" (paired-eye bead, Punta dos Prados): white ring, sky-blue centre.
        for cx in (0.14, 0.38, 0.62, 0.86):
            for dy in (-0.10, 0.10):
                r = np.hypot(xx - cx * w, yy - (0.5 + dy) * h)
                img[r < 11] = (0.92, 0.94, 0.95)
                img[r < 6] = (0.55, 0.78, 0.92)
    if worn:
        # Faded and pilled: lighter and greyer, with small balls of fibre.
        grey = img.mean(axis=2, keepdims=True)
        img = 0.80 * img + 0.20 * grey
        m = rng.uniform(size=(h, w)) < 0.004
        img[m] *= 1.25
    return np.clip(img, 0, 1)


def paste(out, arr, x, y):
    out.paste(Image.fromarray((arr * 255).astype(np.uint8)), (x, y))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    args = ap.parse_args(argv)
    W = 2400
    out = Image.new("RGB", (W, 2140), (22, 20, 18))
    d = ImageDraw.Draw(out)
    f_title, f_sub = font(SERIF_B, 56), font(SERIF_I, 30)
    f_sec, f_name, f_small = font(SANS_SB, 30), font(SANS_SB, 23), font(SANS, 19)
    d.text((40, 28), "Paleta de tejidos y tintes · Castrolandín hacia el 300 a. C.", font=f_title, fill=(236, 228, 214))
    d.text((40, 96), "Colores como deben leerse en pantalla con luz de día suave. Biblia visual, sección 2.2.",
           font=f_sub, fill=(196, 186, 168))

    sw, sh = 340, 190
    y = 160

    def wrap(text, maxw):
        lines, cur = [], ""
        for word in text.split(" "):
            cand = f"{cur} {word}".strip()
            if cur and d.textlength(cand, font=f_small) > maxw:
                lines.append(cur)
                cur = word
            else:
                cur = cand
        return lines + [cur]

    def label(x, y0, name, hexv, what, tag, maxw=372):
        d.text((x, y0 + 6), name, font=f_name, fill=(228, 218, 200))
        yy = y0 + 36
        for line in wrap(f"{hexv} · {what}", maxw)[:2]:
            d.text((x, yy), line, font=f_small, fill=(176, 166, 150))
            yy += 24
        tagcol = {"CONSENSO": (150, 190, 140), "RECONSTRUCCIÓN": (214, 180, 110), "SIN VERIFICAR": (214, 130, 110)}
        # A tag like "CONSENSO sobre el texto el negro; RECONSTRUCCIÓN la lana natural" is shown in two parts.
        for part in tag.split("; "):
            tc = next((v for k, v in tagcol.items() if part.startswith(k)), (190, 190, 190))
            key = next((k for k in tagcol if part.startswith(k)), "")
            text = f"[{key}]{part[len(key):]}" if key else f"[{part}]"
            for line in wrap(text, maxw)[:2]:
                d.text((x, yy), line, font=f_small, fill=tc)
                yy += 24

    def section(title, y0):
        d.rectangle([0, y0, W, y0 + 46], fill=(44, 38, 32))
        d.text((40, y0 + 8), title, font=f_sec, fill=(236, 228, 214))
        return y0 + 62

    y = section("Lana natural sin teñir · sobre todo los hombres («todos visten de negro», Estrabón III 3, 7)", y)
    for k, (name, hexv, what, tag) in enumerate(paleta.NATURAL):
        x = 40 + k * (sw + 52)
        paste(out, cloth(paleta.hexrgb(hexv), sw, sh, 10 + k), x, y)
        label(x, y + sh, name, hexv, what, tag)
    y += sh + 150

    y = section("Tintes vegetales · sobre todo las mujeres (mitad izquierda, nuevo; derecha, gastado tras años de uso)", y)
    for k, (name, hexv, what, tag) in enumerate(paleta.DYED):
        x = 40 + k * (sw + 52)
        new = cloth(paleta.hexrgb(hexv), sw, sh, 30 + k)
        old = cloth(paleta.hexrgb(paleta.WORN[name]), sw, sh, 30 + k, worn=True)
        new[:, sw // 2:] = old[:, sw // 2:]
        paste(out, new, x, y)
        d.line([(x + sw // 2, y), (x + sw // 2, y + sh)], fill=(22, 20, 18), width=2)
        label(x, y + sh, name, hexv, what, tag)
    y += sh + 130

    y = section("Pieles, cuero y adornos (en el año 1: bronce y hueso, ni oro ni plata)", y)
    items = [(e, "leather" if e[0] != "piel de oveja" else "fleece") for e in paleta.LEATHER]
    items += [(e, "glass" if e[0] == "vidrio de ojos" else ("metal" if e[0] != "hueso" else "leather"))
              for e in paleta.ORNAMENT]
    sw2 = 250
    for k, ((name, hexv, what, tag), kind) in enumerate(items):
        x = 40 + k * (sw2 + 85)
        paste(out, cloth(paleta.hexrgb(hexv), sw2, 150, 50 + k, kind=kind), x, y)
        label(x, y + 150, name, hexv, what, tag, maxw=320)
    y += 150 + 150

    y = section("Dibujos posibles (analogía: Huldremose, Hallstatt) · piel y pelo", y)
    sw3 = 300
    paste(out, cloth(paleta.hexrgb(paleta.find("pardo oscuro")), sw3, 170, 70, kind="check",
                     rgb2=paleta.hexrgb(paleta.find("pardo")), pattern="check"), 40, y)
    label(40, y + 170, "cuadros de dos lanas", "pardo oscuro y pardo", "sin teñir", "RECONSTRUCCIÓN", maxw=300)
    paste(out, cloth(paleta.hexrgb(paleta.find("teja")), sw3, 170, 71, kind="hem",
                     rgb2=paleta.hexrgb(paleta.find("pardo oscuro")), pattern="hem"), 40 + sw3 + 60, y)
    label(40 + sw3 + 60, y + 170, "vestido con cenefa", "teja y pardo oscuro", "en el bajo", "RECONSTRUCCIÓN", maxw=300)
    x0 = 40 + 2 * (sw3 + 60) + 40
    d.text((x0, y - 4), "Piel (curtida por sol y viento)", font=f_name, fill=(228, 218, 200))
    for k, (name, hexv) in enumerate(paleta.SKIN):
        d.rounded_rectangle([x0 + k * 190, y + 34, x0 + k * 190 + 170, y + 124], 12, fill=hexv)
        d.text((x0 + k * 190, y + 132), name, font=f_small, fill=(176, 166, 150))
    d.text((x0, y + 176), "Pelo (largo en todos; mayoría castaño u oscuro)", font=f_name, fill=(228, 218, 200))
    for k, (name, hexv) in enumerate(paleta.HAIR):
        d.rounded_rectangle([x0 + k * 190, y + 210, x0 + k * 190 + 170, y + 270], 12, fill=hexv)
        d.text((x0 + k * 190, y + 278), name, font=f_small, fill=(176, 166, 150))
    d.text((x0, y + 312), "[SIN VERIFICAR: no hay estudio de ADN antiguo leído que prediga el aspecto]", font=f_small,
           fill=(214, 130, 110))
    y += 360

    notes = [
        "RECONSTRUCCIÓN. En el Noroeste no se ha identificado ningún tinte ni se conserva ningún tejido castreño. Oscuro en los hombres y color",
        "en las mujeres: Estrabón III 3, 7. Los tintes, por analogía con Hallstatt (glasto, gualda, rubiáceas) y con plantas con rastro en el",
        "Noroeste: roble y aliso en los carbones de Castrolandín, Galium en Crastoeiro; la rubia silvestre (Rubia peregrina), probable en Galicia",
        "[SIN VERIFICAR]. El ocre, el menos seguro: raro y apagado. El azul y el verde dependen del glasto, sin verificar en Galicia: raros y de prestigio.",
        "Textura de estudio (sarga 2/2 de hilo desigual y con pelo, de ovejas primitivas sin esquilar), no material final. Fuente:",
        "docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md §2.1 y §2.5.",
    ]
    for line in notes:
        d.text((40, y), line, font=font(SANS, 24), fill=(190, 180, 162))
        y += 34
    out = out.crop((0, 0, W, y + 30))
    out.save(args.out, quality=90)


if __name__ == "__main__":
    main(sys.argv[1:])
