"""Visual kit of the in-game interface for Unreal (U2-U3, decisions 0051, 0072, 0081, 0082; menus.md §4, §5, §20-§23;
demo-unreal.md §5.4): frames and panels with their 9-slice margins, the top bar, buttons in their states, cards, notices,
the person's wheel (7 sectors, P194/P351), the larder traffic light (a different shape per colour), resource and speed
icons and the cursor. SVG sources and PNG at 2x in game/Fuentes/Interfaz/, with manifiesto.json for Antia.

Own drawing, nothing traced or taken from other games. Palette and type are those of the mock-up (plantilla.html, v5-v12).
Castro motifs only from the repertoire Iria accepted (menus.md §23.1): sogueado (rope moulding), six-petal compass
rosette and granulado (rows of grains). The granite top bar is the approved header of the mock-up (motivos.py,
granito-cabecera), rendered as is. Never: insular knots, swastikas, tetraskeles, uncials.

  python3 tools/render/interfaz_kit.py                   # SVG + manifest + PNG (needs node and playwright)
  python3 tools/render/interfaz_kit.py --laminas --galsim build/release/sim/galsim_texto
                                                         # also the two screen plates and the kit sheet, with the
                                                         # phrases taken from galsim_texto (docs/capturas/interfaz/)
  python3 tools/render/interfaz_kit.py --comprobar       # only check the manifest against the PNG on disk

Pillow and numpy for the crops of the top bar and the plates; Playwright (node) to rasterise.
"""
import argparse
import json
import math
import os
import random
import re
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
SVG_DIR = os.path.join(OUT, "svg")
HERE = os.path.join(ROOT, "tools", "render", "interfaz_kit")
MOTIVOS = os.path.join(ROOT, "tools", "render", "maqueta_menus")
ICONS_SVG = os.path.join(MOTIVOS, "iconos.svg")
FONTS = os.path.join(MOTIVOS, "fuentes")
SCALE = 2

# ------------------------------------------------------------------ palette (plantilla.html, v4-v12)
P = {
    "texto": "#f1e7d3", "texto_suave": "#cbbb9e", "texto_apagado": "#a8987f", "ocre": "#e6b46e", "ambar": "#ffc98a",
    "brasa": "#e0742c", "tinta_oscura": "#24170c", "tinta_oscura2": "#432c17",
    "papel": "#e8dbbb", "papel_claro": "#efe4c6", "tinta": "#2f2114", "tinta_titulo": "#2a1b0e", "tinta2": "#4b3823",
    "almagre": "#7a2c0e", "cinta": "#3a2513", "crema": "#fbf4e6",
    "sem_verde": "#9fd27f", "sem_ambar": "#ffc274", "sem_rojo": "#ff8f75", "sem_nocuenta": "#b8ad9b",
    # the five states of the larder v2 (despensa-v2.md §2, P1372): a jar that fills, from empty to brimming over
    "est_escasez": "#ff7b63", "est_justo": "#ffa34f", "est_suficiente": "#f0d06a", "est_ano_malo": "#9fd27f",
    "est_sobra": "#8fd6e4",
}
LINE = "#ffeed4"          # the cream hairline of the glass panels (rgba(255,238,212,.26) in the mock-up)


def svg(w, h, body, defs=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            + (f"<defs>{defs}</defs>" if defs else "") + body + "</svg>")


def blur(fid, sd):
    return (f'<filter id="{fid}" x="-50%" y="-50%" width="200%" height="200%" color-interpolation-filters="sRGB">'
            f'<feGaussianBlur stdDeviation="{sd}"/></filter>')


def rosette(cx, cy, r, color, width=1.0, opacity=1.0, ring=True):
    """Six-petal compass rosette (petals are arcs of the circle's own radius), with a double ring."""
    rr = r * 0.86
    d = ""
    for k in range(6):
        a = math.radians(-90 + 60 * k)
        x, y = cx + rr * math.cos(a), cy + rr * math.sin(a)
        d += f"M{cx:.2f} {cy:.2f}A{rr:.2f} {rr:.2f} 0 0 1 {x:.2f} {y:.2f}A{rr:.2f} {rr:.2f} 0 0 1 {cx:.2f} {cy:.2f}"
    out = f'<g opacity="{opacity}" fill="none" stroke="{color}" stroke-linejoin="round">'
    if ring:
        out += (f'<circle cx="{cx}" cy="{cy}" r="{r:.2f}" stroke-width="{width * 1.2:.2f}"/>'
                f'<circle cx="{cx}" cy="{cy}" r="{r * 0.92:.2f}" stroke-width="{width * 0.6:.2f}"/>')
    out += f'<path d="{d}" stroke-width="{width:.2f}"/><circle cx="{cx}" cy="{cy}" r="{r * 0.08:.2f}" fill="{color}"/></g>'
    return out


def granulado_row(x0, x1, y, step, r, color, opacity=1.0):
    n = int((x1 - x0) / step)
    return "".join(f'<circle cx="{x0 + step * (i + 0.5):.2f}" cy="{y}" r="{r}" fill="{color}" opacity="{opacity}"/>'
                   for i in range(n))


def sog_stroke(color, w=1.3):
    """One ridge of the rope moulding in a 12 x 14 cell (the mock-up's --sog-tinta)."""
    return (f'<path d="M-3 12.2C0 9 2 4 5 1.8M3 12.2C6 9 8 4 11 1.8M9 12.2C12 9 14 4 17 1.8" fill="none" '
            f'stroke="{color}" stroke-width="{w}" stroke-linecap="round"/>')


# ------------------------------------------------------------------ pieces
PIECES = []          # manifest entries, in order
SOURCES = {}         # name -> svg text


def piece(name, w, h, body_svg, draw, use, margin=None, padding=None, shadow=0, states=None, tint=False,
          motif=None, extra=None, file_name=None):
    entry = {"nombre": name, "archivo": file_name or f"{name}.png", "svg": f"svg/{name}.svg", "tamano": [w, h],
             "png": [w * SCALE, h * SCALE], "dibujo": draw, "uso": use}
    if margin is not None:
        l, t, r, b = margin
        entry["margen"] = {"izq": l, "arr": t, "der": r, "aba": b}
        entry["margen_uv"] = [round(l / w, 4), round(t / h, 4), round(r / w, 4), round(b / h, 4)]
    if padding is not None:
        entry["relleno"] = padding
    if shadow:
        entry["sombra"] = shadow
    if states:
        entry["estado"] = states
    if tint:
        entry["tinte"] = "blanca: se tiñe con el color del pincel (Tint) en UMG"
    if motif:
        entry["motivo"] = motif
    if extra:
        entry.update(extra)
    PIECES.append(entry)
    SOURCES[name] = body_svg


MOTIF_SOG = "sogueado"
MOTIF_ROS = "roseta"
MOTIF_GRAN = "granulado"


# --- panels ---------------------------------------------------------------------------------------------------------
def panels():
    # Glass of the manager («cine limpio», 0051): dark translucent, a cream hairline, a fainter inner rule, a small
    # rosette at each corner. In Unreal, a BackgroundBlur under it (the mock-up's backdrop-filter).
    W = 96
    defs = blur("sh", 3.6) + ('<linearGradient id="g" x1="0" y1="0" x2="0" y2="1">'
                              '<stop offset="0" stop-color="#1e160f" stop-opacity=".80"/>'
                              '<stop offset="1" stop-color="#110b07" stop-opacity=".84"/></linearGradient>')
    body = (f'<rect x="8" y="10" width="80" height="80" rx="7" fill="#000" opacity=".45" filter="url(#sh)"/>'
            f'<rect x="8" y="8" width="80" height="80" rx="7" fill="url(#g)"/>'
            f'<rect x="8.5" y="8.5" width="79" height="79" rx="6.5" fill="none" stroke="{LINE}" stroke-opacity=".30"/>'
            f'<rect x="12.5" y="12.5" width="71" height="71" rx="3.5" fill="none" stroke="{LINE}" stroke-opacity=".10"/>')
    for cx in (12.5, 83.5):
        for cy in (12.5, 83.5):
            body += f'<circle cx="{cx}" cy="{cy}" r="5.6" fill="#140e09" opacity=".9"/>' + rosette(cx, cy, 5, LINE, .7, .55)
    piece("panel_cristal", W, W, svg(W, W, body, defs), "caja",
          "Paneles y fichas del gestor (despensa, castro, ficha de casa u obra): cristal oscuro sobre el paisaje. "
          "Debajo, un BackgroundBlur de 8–12.", margin=(24, 24, 24, 24), padding=18, shadow=8, motif=[MOTIF_ROS])

    # The same glass without rosettes nor shadow, for small things (tooltips, the subtitle of a talk).
    W, H = 64, 48
    body = (f'<rect x="1" y="1" width="62" height="46" rx="8" fill="#120c08" fill-opacity=".74"/>'
            f'<rect x="1.5" y="1.5" width="61" height="45" rx="7.5" fill="none" stroke="{LINE}" stroke-opacity=".16"/>')
    piece("cristal_simple", W, H, svg(W, H, body), "caja",
          "Subtítulos de las charlas de Una vida, la línea de la franja, globos de ayuda.", margin=(12, 12, 12, 12),
          padding=10)

    # Soft shadow under any panel (paper or glass) that lacks one.
    W = 96
    body = '<rect x="24" y="27" width="48" height="48" rx="6" fill="#000" opacity=".55" filter="url(#b)"/>'
    piece("sombra_panel", W, W, svg(W, W, body, blur("b", 9)), "caja",
          "Sombra suave detrás de un panel de papel: 24 px más grande por cada lado que el panel.",
          margin=(30, 30, 30, 30), extra={"desborde": 24})

    # Paper of the map (0072): the frame only (Draw As: Border) and the grain as a tile under it.
    W = 128
    body = (f'<rect x="1" y="1" width="126" height="126" fill="none" stroke="{P["tinta"]}" stroke-width="2"/>'
            f'<rect x="14.8" y="14.8" width="98.4" height="98.4" fill="none" stroke="{P["tinta"]}" stroke-width="1.6"/>'
            f'<rect x="18.6" y="18.6" width="90.8" height="90.8" fill="none" stroke="{P["tinta"]}" stroke-width="1"/>')
    for cx in (15, 113):
        for cy in (15, 113):
            body += (f'<circle cx="{cx}" cy="{cy}" r="12.5" fill="{P["papel"]}" stroke="{P["tinta"]}" stroke-width="1.8"/>'
                     + rosette(cx, cy, 9.5, P["tinta"], .95, 1, ring=False)
                     + f'<circle cx="{cx}" cy="{cy}" r="10.4" fill="none" stroke="{P["tinta"]}" stroke-width=".7"/>')
    piece("marco_papel", W, W, svg(W, W, body), "borde",
          "Marco de las hojas de papel (pausa, menús, fichas largas, ¿quién eres?; 0072): doble filete y una roseta en "
          "cada esquina. Draw As: Border, encima de «papel_grano». El sogueado de arriba y abajo va aparte "
          "(«sogueado_tinta»).", margin=(34, 34, 34, 34), padding=40, motif=[MOTIF_ROS])

    T = 256
    defs = ('<filter id="m" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">'
            '<feTurbulence type="fractalNoise" baseFrequency=".0117" numOctaves="3" seed="8" stitchTiles="stitch"/>'
            '<feColorMatrix values="0 0 0 0 .55  0 0 0 0 .40  0 0 0 0 .22  0 0 0 .55 -.27"/></filter>'
            '<filter id="n" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">'
            '<feTurbulence type="fractalNoise" baseFrequency=".9" numOctaves="2" seed="3" stitchTiles="stitch"/>'
            '<feColorMatrix values="0 0 0 0 .30  0 0 0 0 .22  0 0 0 0 .13  0 0 0 1.2 -.52"/></filter>')
    body = (f'<rect width="{T}" height="{T}" fill="{P["papel"]}"/><rect width="{T}" height="{T}" filter="url(#m)"/>'
            f'<rect width="{T}" height="{T}" filter="url(#n)"/>')
    piece("papel_grano", T, T, svg(T, T, body, defs), "mosaico",
          "El papel del mapa, sin costuras: Draw As: Image, Tiling: Both, debajo de «marco_papel».")


# --- bands that tile ---------------------------------------------------------------------------------------------------
def bands():
    for name, color, use in (("sogueado_tinta", P["tinta"], "sobre papel: arriba y abajo de las hojas, bajo los títulos"),
                             ("sogueado_crema", LINE, "sobre cristal: bajo la cabecera de una ficha o un panel")):
        W, H = 12, 14
        op = ".8" if color == P["tinta"] else ".42"
        body = (f'<g opacity="{op}"><path d="M0 1.2H12M0 12.8H12" stroke="{color}" stroke-width=".9" stroke-opacity=".8"/>'
                + sog_stroke(color) + "</g>")
        piece(name, W, H, svg(W, H, body), "mosaico",
              f"Cordón torcido (sogueado) que se repite en horizontal ({use}). Tiling: Horizontal; alto 10–14.",
              motif=[MOTIF_SOG])
    for name, color, op in (("granulado_tinta", P["cinta"], .8), ("granulado_crema", LINE, .45)):
        W, H = 9, 4
        body = f'<circle cx="4.5" cy="2" r="1.1" fill="{color}" opacity="{op}"/>'
        piece(name, W, H, svg(W, H, body), "mosaico",
              "Fila de granos (granulado): separadores de filas, subrayado de lo elegido. Tiling: Horizontal.",
              motif=[MOTIF_GRAN])


# --- buttons -----------------------------------------------------------------------------------------------------------
def buttons():
    W, H = 128, 48
    # Main pill (cream), as «Llevar a Boutius» in the card of the mock-up.
    pill = {
        "normal": ("#f6ecd8", "#e6d8bb", .6, "drop", ""),
        "encima": ("#fffaf0", "#f1e6cf", .7, "drop", "glow"),
        "pulsado": ("#dccba8", "#e6d7b8", .7, "", "inset"),
        "apagado": ("#a89f8e", "#988f7f", .35, "", ""),
    }
    for st, (c0, c1, edge, drop, extra) in pill.items():
        defs = blur("b", 2) + (f'<linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{c0}"/>'
                               f'<stop offset="1" stop-color="{c1}"/></linearGradient>')
        body = ""
        if drop:
            body += '<rect x="5" y="6.5" width="118" height="38" rx="19" fill="#000" opacity=".45" filter="url(#b)"/>'
        if extra == "glow":
            body += f'<rect x="2.5" y="2.5" width="123" height="43" rx="21.5" fill="none" stroke="{P["ambar"]}" stroke-width="2" opacity=".9"/>'
        op = ' opacity=".55"' if st == "apagado" else ""
        body += f'<rect x="4" y="4" width="120" height="40" rx="20" fill="url(#g)"{op}/>'
        body += f'<rect x="4.5" y="4.5" width="119" height="39" rx="19.5" fill="none" stroke="#3a2a17" stroke-opacity="{edge}"/>'
        if extra == "inset":
            body += '<rect x="5" y="5" width="118" height="10" rx="5" fill="#000" opacity=".22" filter="url(#b)"/>'
        elif st != "apagado":
            body += '<path d="M24 41.5H104" stroke="#000" stroke-opacity=".14" stroke-width="2" stroke-linecap="round"/>'
        piece(f"boton_principal_{st}", W, H, svg(W, H, body, defs), "caja",
              "Botón principal del gestor (píldora crema; «Llevar a…»).", margin=(26, 22, 26, 22), padding=18,
              shadow=4, states=st,
              extra={"color_texto": P["tinta_oscura"] if st != "apagado" else "#5a5043",
                     "desplazar_texto": [0, 1] if st == "pulsado" else [0, 0]})
    sec = {"normal": (.35, .45, ""), "encima": (.5, .85, "glow"), "pulsado": (.6, .5, "inset"), "apagado": (.2, .18, "")}
    for st, (fill, edge, extra) in sec.items():
        defs = blur("b", 2)
        body = ""
        if extra == "glow":
            body += f'<rect x="2.5" y="2.5" width="123" height="43" rx="21.5" fill="none" stroke="{P["ambar"]}" stroke-width="1.6" opacity=".55"/>'
        body += f'<rect x="4" y="4" width="120" height="40" rx="20" fill="#120c08" fill-opacity="{fill}"/>'
        body += f'<rect x="4.5" y="4.5" width="119" height="39" rx="19.5" fill="none" stroke="{P["texto"]}" stroke-opacity="{edge}" stroke-width="1.1"/>'
        if extra == "inset":
            body += '<rect x="5" y="5" width="118" height="9" rx="4.5" fill="#000" opacity=".35" filter="url(#b)"/>'
        piece(f"boton_secundario_{st}", W, H, svg(W, H, body, defs), "caja",
              "Botón secundario sobre cristal (contorno; «Castro», respuestas de una charla).", margin=(26, 22, 26, 22),
              padding=18, shadow=4, states=st,
              extra={"color_texto": P["texto"] if st != "apagado" else "#8f826e",
                     "desplazar_texto": [0, 1] if st == "pulsado" else [0, 0]})
    # Ribbon of the map, as a button on paper (S4, pause; 0072): plaque with the inner rule; the main one inked.
    for kind, base in (("cinta", (P["papel_claro"], "#f6ecd2", "#e2d4b0", "#ebe2cd")),
                       ("cinta_principal", (P["cinta"], "#2a1a0c", "#1f1308", "#7a6a56"))):
        for st, fill in zip(("normal", "encima", "pulsado", "apagado"), base):
            dark = kind == "cinta_principal"
            rule = P["almagre"] if (st == "encima" and not dark) else (P["ambar"] if (st == "encima" and dark) else
                                                                     ("#f3e6cc" if dark else P["cinta"]))
            rule_op = .9 if st == "encima" else (.55 if dark else .5)
            body = ""
            if st not in ("pulsado", "apagado"):
                body += f'<rect x="6" y="7" width="120" height="40" fill="{P["tinta"]}" opacity=".25"/>'
            body += f'<rect x="4" y="4" width="120" height="40" rx="1" fill="{fill}"/>'
            edge_op = .45 if st == "apagado" else 1
            body += f'<rect x="4.65" y="4.65" width="118.7" height="38.7" rx="1" fill="none" stroke="{P["cinta"]}" stroke-width="1.3" stroke-opacity="{edge_op}"/>'
            dash = ' stroke-dasharray="2 2"' if st == "apagado" else ""
            body += f'<rect x="7.6" y="7.6" width="112.8" height="32.8" fill="none" stroke="{rule}" stroke-width=".8" stroke-opacity="{rule_op}"{dash}/>'
            if st == "pulsado":
                body += f'<rect x="5.3" y="5.3" width="117.4" height="4" fill="#000" opacity=".18"/>'
            text = ("#f3e6cc" if dark else P["tinta_titulo"]) if st != "apagado" else ("#cfc3ad" if dark else "#8a7b66")
            piece(f"boton_{kind}_{st}", W, H, svg(W, H, body), "caja",
                  "Botón de las hojas de papel (menús, pausa, nueva partida, guardar; 0072): la cinta del mapa."
                  + (" El principal, entintado." if dark else ""), margin=(12, 12, 12, 12), padding=14, shadow=4,
                  states=st, extra={"color_texto": text, "desplazar_texto": [1, 1] if st == "pulsado" else [0, 0]})
    # Bottom row of the manager: icon and word with no box; a soft dark pool under them so they read on bright land.
    # «encima» (v2, 22-12): on bright land the old one (pool .38, hairline 1.6) did not read; now a deeper pool, a warm
    # wash inside it, a full-strength amber line with a glow under it and amber text, so it differs from «normal»
    # by more than a hint without looking like «pulsado» (ember line, no wash).
    W, H = 160, 60
    for st, (pool, line, lw) in {"normal": (.30, None, 0), "encima": (.58, P["ambar"], 2.4),
                                 "pulsado": (.48, P["brasa"], 2.6), "apagado": (.18, None, 0)}.items():
        defs = blur("b", 9) + blur("g", 6) + ('<linearGradient id="l" x1="0" y1="0" x2="1" y2="0">'
                                              '<stop offset="0" stop-color="#fff" stop-opacity="0"/>'
                                              '<stop offset=".25" stop-color="#fff"/><stop offset=".75" stop-color="#fff"/>'
                                              '<stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient>'
                                              '<mask id="lm"><rect width="160" height="60" fill="url(#l)"/></mask>')
        body = f'<rect x="22" y="16" width="116" height="30" rx="14" fill="#000" opacity="{pool}" filter="url(#b)"/>'
        if st == "encima":
            body += (f'<rect x="26" y="18" width="108" height="26" rx="13" fill="{P["ambar"]}" opacity=".10" filter="url(#g)"/>'
                     f'<ellipse cx="80" cy="49" rx="56" ry="7" fill="{P["ambar"]}" opacity=".42" filter="url(#g)"/>')
        if line:
            body += f'<path d="M26 50.5H134" stroke="{line}" stroke-width="{lw}" mask="url(#lm)"/>'
        piece(f"boton_abajo_{st}", W, H, svg(W, H, body, defs), "caja",
              "Botones de abajo del gestor (Castro, Asamblea, Zonas, Crónica, Mapa, Llevar, Códice): icono y palabra "
              "sin caja; «pulsado» también es el del panel abierto.", margin=(40, 22, 40, 22), padding=12,
              states=st, extra={"color_texto": P["texto"] if st not in ("apagado", "encima") else
                                ("#a8987f" if st == "apagado" else P["ambar"]),
                                "estilo_texto": "cursiva" if st == "apagado" else "normal"})
    # Speed buttons on the top bar.
    W, H = 36, 32
    for st in ("normal", "encima", "pulsado", "activo", "apagado"):
        body = ""
        if st == "encima":
            body += f'<rect x="2" y="2" width="32" height="28" rx="4" fill="{P["texto"]}" fill-opacity=".12" stroke="{P["texto"]}" stroke-opacity=".35"/>'
        elif st == "pulsado":
            body += '<rect x="2" y="2" width="32" height="28" rx="4" fill="#000" fill-opacity=".38"/>'
        elif st == "activo":
            body += (f'<rect x="2" y="2" width="32" height="28" rx="4" fill="{P["texto"]}" fill-opacity=".08"/>'
                     f'<path d="M7 29.2H29" stroke="{P["brasa"]}" stroke-width="2.2" stroke-linecap="round"/>')
        piece(f"boton_velocidad_{st}", W, H, svg(W, H, body), "caja",
              "Pausa y velocidades en la barra de arriba (icono «ic_pausa», «ic_v1»…«ic_v4» encima); «activo» es la "
              "velocidad que corre.", margin=(8, 8, 8, 8), states=st,
              extra={"color_icono": P["texto"] if st != "apagado" else "#7d715f"})


# --- cards, rings, bars ------------------------------------------------------------------------------------------------
def ring(name, size, r_img, use, kind="normal"):
    c = size / 2
    defs = blur("b", 1.6)
    body = f'<circle cx="{c}" cy="{c + 1}" r="{r_img + 2}" fill="none" stroke="#000" stroke-width="3" opacity=".55" filter="url(#b)"/>'
    if kind == "pide":
        body += (f'<circle cx="{c}" cy="{c}" r="{r_img + 0.6}" fill="none" stroke="#000" stroke-opacity=".6" stroke-width="1.2"/>'
                 f'<circle cx="{c}" cy="{c}" r="{r_img + 2.2}" fill="none" stroke="{P["ambar"]}" stroke-width="1.4"/>')
        rg = r_img + 4.6
        n = int(2 * math.pi * rg / 4.6)
        for i in range(n):
            a = 2 * math.pi * i / n
            body += f'<circle cx="{c + rg * math.cos(a):.2f}" cy="{c + rg * math.sin(a):.2f}" r=".95" fill="{P["ambar"]}" opacity=".9"/>'
        body += f'<circle cx="{c}" cy="{c}" r="{r_img + 7}" fill="none" stroke="{P["ambar"]}" stroke-width="1.6"/>'
    else:
        body += (f'<circle cx="{c}" cy="{c}" r="{r_img + 0.6}" fill="none" stroke="#000" stroke-opacity=".6" stroke-width="1.2"/>'
                 f'<circle cx="{c}" cy="{c}" r="{r_img + 2.1}" fill="none" stroke="{P["texto"]}" stroke-opacity=".85" stroke-width="1.6"/>')
    piece(name, size, size, svg(size, size, body, defs), "imagen", use,
          motif=[MOTIF_GRAN] if kind == "pide" else None,
          extra={"radio_imagen": r_img, "centro": [c, c]})


CHECK_STATES = ("vacia", "a_medias", "hecha", "hoy")
CHECK_RULE = ("Se elige con la línea de la tarea en la ficha de la obra (galsim_texto, «[x] …» / «[ ] …»): «hecha» si "
              "empieza por «[x]»; si no, «hoy» si lleva « · hoy:» (alguien trabaja en ella hoy); si no, «a_medias» si "
              "lleva « N %» con N > 0; si no, «vacia». La palabra de calidad («tosca», «corriente», «buena»…) no cambia "
              "la casilla. El texto de una tarea hecha va en «texto_apagado»; el de la de hoy, en «texto».")


def checkboxes():
    """Box of a task of a work (the card of a hut): four states, drawn to be told apart by shape, not only colour
    (as the traffic light): empty outline; half filled from below; full with a tick cut out; amber with a dot."""
    W = 14
    edge = P["texto_suave"]
    for st in CHECK_STATES:
        body = ""
        if st == "vacia":
            body += f'<rect x="2" y="2" width="10" height="10" rx="1.6" fill="#000" fill-opacity=".25" stroke="{edge}" stroke-width="1.2"/>'
        elif st == "a_medias":
            body += (f'<rect x="2" y="2" width="10" height="10" rx="1.6" fill="#000" fill-opacity=".25"/>'
                     f'<path d="M2 7.4H12V10.4A1.6 1.6 0 0 1 10.4 12H3.6A1.6 1.6 0 0 1 2 10.4Z" fill="{edge}" fill-opacity=".85"/>'
                     f'<rect x="2" y="2" width="10" height="10" rx="1.6" fill="none" stroke="{edge}" stroke-width="1.2"/>')
        elif st == "hecha":
            body += (f'<rect x="1.4" y="1.4" width="11.2" height="11.2" rx="1.8" fill="{edge}"/>'
                     f'<path d="M4 7.2L6.1 9.3L10.2 4.6" fill="none" stroke="{P["tinta_oscura"]}" stroke-width="1.7" '
                     f'stroke-linecap="round" stroke-linejoin="round"/>')
        else:  # hoy: someone works on it today
            body += (f'<rect x="0.6" y="0.6" width="12.8" height="12.8" rx="2.4" fill="{P["ambar"]}" fill-opacity=".22"/>'
                     f'<rect x="2" y="2" width="10" height="10" rx="1.6" fill="#000" fill-opacity=".35" stroke="{P["ambar"]}" stroke-width="1.4"/>'
                     f'<circle cx="7" cy="7" r="2.3" fill="{P["ambar"]}"/>')
        piece(f"casilla_{st}", W, W, svg(W, W, body), "imagen",
              "Casilla de una tarea en la ficha de la obra (en lugar de «[x]» / «[ ]» del texto): " +
              {"vacia": "sin empezar.", "a_medias": "empezada (con su %).", "hecha": "hecha.",
               "hoy": "alguien trabaja hoy en ella («hoy: …»)."}[st] + " Va a 14 × 14 junto a una línea de 21.",
              states=st, extra={"regla": CHECK_RULE})


def cards():
    ring("ficha_retrato_aro", 108, 48, "Aro del retrato grande de la ficha (quien encabeza la casa); el retrato, un "
         "círculo de 96 con «mascara_circulo».")
    ring("ficha_cara_aro", 52, 20, "Aro de las caras pequeñas de la ficha (los de la casa).")
    ring("aviso_aro", 64, 26, "Aro del aviso: retrato de quien lo protagoniza o el icono del tipo de aviso.")
    ring("aviso_aro_pide", 96, 36, "Aro del aviso que pide respuesta (suceso, asamblea): doble anillo ámbar con "
         "granulado entre los dos.", kind="pide")
    W = 64
    piece("mascara_circulo", W, W, svg(W, W, f'<circle cx="32" cy="32" r="31.5" fill="#fff"/>'), "imagen",
          "Máscara redonda (alfa) para recortar retratos e imágenes en un material de interfaz.", tint=True)
    W = 64
    body = (f'<rect x="2" y="2" width="60" height="60" rx="5" fill="none" stroke="{P["texto"]}" stroke-opacity=".5" stroke-width="1.2"/>'
            f'<rect x="3" y="3" width="58" height="58" rx="4" fill="none" stroke="#000" stroke-opacity=".45" stroke-width="1"/>')
    piece("ficha_miniatura_marco", W, W, svg(W, W, body), "borde",
          "Marco de la miniatura de la cabaña en la ficha (Draw As: Border sobre la imagen).", margin=(8, 8, 8, 8))
    W, H = 64, 28
    body = ('<rect x="1" y="1" width="62" height="26" rx="3" fill="none" stroke="#fff" stroke-width="1.2"/>'
            '<circle cx="12" cy="14" r="3.6" fill="#fff"/>')
    piece("sello_certeza", W, H, svg(W, H, body), "caja",
          "Sello de certeza (Se sabe · Se discute · Reconstruido · Licencia creativa, P197), teñido con su color; la "
          "palabra siempre escrita al lado del punto.", margin=(22, 8, 8, 8), padding=6, tint=True)
    W, H = 32, 10
    body = f'<rect x="0" y="7" width="32" height="3" rx="1" fill="{P["brasa"]}"/>'
    piece("pestana_activa", W, H, svg(W, H, body), "caja",
          "Raya bajo la pestaña abierta de un panel (Casas · Despensa · Ganado · Gente).", margin=(3, 0, 3, 0))
    W, H = 64, 12
    body = (f'<rect x=".5" y="1.5" width="63" height="9" rx="4.5" fill="#000" fill-opacity=".5" stroke="{P["texto"]}" '
            f'stroke-opacity=".28"/>')
    piece("medidor_fondo", W, H, svg(W, H, body), "caja",
          "Fondo de una barra de avance (obra, comida frente a lo justo).", margin=(6, 6, 6, 6))
    defs = (f'<linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{P["ambar"]}"/>'
            f'<stop offset="1" stop-color="#c98a43"/></linearGradient>')
    body = '<rect x="1.5" y="2.5" width="61" height="7" rx="3.5" fill="url(#g)"/>'
    piece("medidor_relleno", W, H, svg(W, H, body, defs), "caja", "Lo hecho de la barra de avance.",
          margin=(6, 6, 6, 6))
    W, H = 6, 22
    piece("medidor_marca", W, H, svg(W, H, f'<rect x="2" y="0" width="2" height="22" rx="1" fill="{P["texto"]}"/>'),
          "imagen", "Marca de lo justo (o de «para entrar a vivir») sobre la barra.")
    piece("medidor_marca_margen", W, H,
          svg(W, H, "".join(f'<rect x="2" y="{y}" width="2" height="3" rx="1" fill="{P["texto"]}"/>' for y in range(0, 22, 5))),
          "imagen", "Marca del margen sobre la barra (punteada, para distinguirla sin color).")


def notices():
    W, H = 512, 96
    defs = ('<linearGradient id="h" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#000" stop-opacity=".62"/>'
            '<stop offset=".55" stop-color="#000" stop-opacity=".34"/><stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient>'
            '<linearGradient id="v" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff" stop-opacity="0"/>'
            '<stop offset=".25" stop-color="#fff"/><stop offset=".75" stop-color="#fff"/><stop offset="1" stop-color="#fff" stop-opacity="0"/>'
            '</linearGradient><mask id="m"><rect width="512" height="96" fill="url(#v)"/></mask>')
    body = '<rect width="512" height="96" fill="url(#h)" mask="url(#m)"/>'
    piece("aviso_fondo", W, H, svg(W, H, body, defs), "imagen",
          "Velo detrás de cada aviso (de izquierda a derecha, para que el texto se lea sobre el paisaje sin caja); "
          "se estira al ancho del aviso.")
    W, H = 6, 64
    body = f'<rect x="2" y="4" width="2" height="56" rx="1" fill="{P["ambar"]}"/>'
    piece("aviso_filo_pide", W, H, svg(W, H, body), "caja",
          "Filo ámbar a la izquierda del texto del aviso que pide respuesta.", margin=(0, 6, 0, 6))


# --- the person's wheel --------------------------------------------------------------------------------------------------
WHEEL = 520
R_OUT, R_IN, R_HUB = 243, 76, 70
SECTORS = [("Seguir con la tarea", "F", "ic_tarea"), ("Hablar con…", "E", "ic_hablar"),
           ("Hacer otra cosa", "", "ic_otra"), ("Subir al organizador", "Tab", "ic_subir"),
           ("Lo que llevas", "I", "ic_llevas"), ("Dormir o descansar", "", "ic_dormir"),
           ("Ir a… (mapa)", "M", "ic_ir")]


def polar(c, r, deg):
    a = math.radians(deg - 90)
    return c + r * math.cos(a), c + r * math.sin(a)


def wheel():
    c = WHEEL / 2
    step = 360 / 7
    defs = ('<radialGradient id="d" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#3a2c1e" stop-opacity=".55"/>'
            '<stop offset=".3" stop-color="#22180f" stop-opacity=".66"/><stop offset="1" stop-color="#140d08" stop-opacity=".76"/>'
            '</radialGradient>' + blur("b", 5))
    body = f'<circle cx="{c}" cy="{c + 3}" r="256" fill="#000" opacity=".35" filter="url(#b)"/>'
    body += f'<circle cx="{c}" cy="{c}" r="256" fill="url(#d)"/>'
    # Rope moulding round the rim (sogueado): short S ridges between two rules.
    body += (f'<circle cx="{c}" cy="{c}" r="245.5" fill="none" stroke="{LINE}" stroke-opacity=".40" stroke-width=".9"/>'
             f'<circle cx="{c}" cy="{c}" r="255.4" fill="none" stroke="{LINE}" stroke-opacity=".45" stroke-width="1"/>')
    n = 168
    for i in range(n):
        a = 360 * i / n
        x0, y0 = polar(c, 246.6, a - 0.9)
        x1, y1 = polar(c, 254.3, a + 0.9)
        cx0, cy0 = polar(c, 249, a - 1.1)
        cx1, cy1 = polar(c, 252, a + 1.3)
        body += (f'<path d="M{x0:.2f} {y0:.2f}C{cx0:.2f} {cy0:.2f} {cx1:.2f} {cy1:.2f} {x1:.2f} {y1:.2f}" fill="none" '
                 f'stroke="{LINE}" stroke-opacity=".42" stroke-width="1.15" stroke-linecap="round"/>')
    # Dividers between the seven sectors and the hub with its rosette.
    for k in range(7):
        a = step * (k + 0.5)
        x0, y0 = polar(c, R_HUB + 4, a)
        x1, y1 = polar(c, R_OUT, a)
        body += f'<path d="M{x0:.2f} {y0:.2f}L{x1:.2f} {y1:.2f}" stroke="{LINE}" stroke-opacity=".24" stroke-width="1"/>'
    body += (f'<circle cx="{c}" cy="{c}" r="{R_HUB}" fill="#0b0805" fill-opacity=".38" stroke="{LINE}" stroke-opacity=".45" stroke-width="1.4"/>'
             f'<circle cx="{c}" cy="{c}" r="{R_HUB - 6}" fill="none" stroke="{LINE}" stroke-opacity=".22"/>')
    piece("rueda_fondo", WHEEL, WHEEL, svg(WHEEL, WHEEL, body, defs), "imagen",
          "Disco de la rueda de la persona (Q, P194 y P351): cristal oscuro con el sogueado en el canto, siete "
          "divisiones y el cubo del centro, donde va el icono grande y la frase de lo que hará.",
          motif=[MOTIF_SOG], extra={"centro": [c, c], "radio_sector": [R_IN, R_OUT], "radio_cubo": R_HUB})
    # One sector, drawn at the top; UMG rotates it k x 360/7 degrees round the centre (Render Transform, pivot 0.5).
    half = step / 2 - 0.8
    p = [polar(c, R_IN, -half), polar(c, R_OUT, -half), polar(c, R_OUT, half), polar(c, R_IN, half)]
    shape = (f'M{p[0][0]:.2f} {p[0][1]:.2f}L{p[1][0]:.2f} {p[1][1]:.2f}A{R_OUT} {R_OUT} 0 0 1 {p[2][0]:.2f} {p[2][1]:.2f}'
             f'L{p[3][0]:.2f} {p[3][1]:.2f}A{R_IN} {R_IN} 0 0 0 {p[0][0]:.2f} {p[0][1]:.2f}Z')
    arc = f'M{p[1][0]:.2f} {p[1][1]:.2f}A{R_OUT - 2} {R_OUT - 2} 0 0 1 {p[2][0]:.2f} {p[2][1]:.2f}'
    ga, gb = polar(c, R_OUT - 2, -half), polar(c, R_OUT - 2, half)
    arc = f'M{ga[0]:.2f} {ga[1]:.2f}A{R_OUT - 2} {R_OUT - 2} 0 0 1 {gb[0]:.2f} {gb[1]:.2f}'
    for st in ("normal", "encima", "pulsado", "apagado"):
        defs = (f'<radialGradient id="w" cx="{c}" cy="{c}" r="{R_OUT}" gradientUnits="userSpaceOnUse">'
                f'<stop offset=".3" stop-color="{P["ambar"]}" stop-opacity="0"/>'
                f'<stop offset="1" stop-color="{P["ambar"]}" stop-opacity=".30"/></radialGradient>')
        if st == "normal":
            body = f'<path d="{shape}" fill="{LINE}" fill-opacity=".035"/>'
        elif st == "encima":
            body = (f'<path d="{shape}" fill="url(#w)"/><path d="{shape}" fill="none" stroke="{P["ambar"]}" stroke-opacity=".5"/>'
                    f'<path d="{arc}" fill="none" stroke="{P["ambar"]}" stroke-width="3" stroke-linecap="round"/>')
        elif st == "pulsado":
            body = (f'<path d="{shape}" fill="#000" fill-opacity=".30"/><path d="{shape}" fill="url(#w)" opacity=".5"/>'
                    f'<path d="{arc}" fill="none" stroke="{P["brasa"]}" stroke-width="3.4" stroke-linecap="round"/>')
        else:
            body = f'<path d="{shape}" fill="#000" fill-opacity=".34"/>'
        piece(f"rueda_sector_{st}", WHEEL, WHEEL, svg(WHEEL, WHEEL, body, defs), "imagen",
              "Un sector de la rueda, dibujado arriba; UMG lo gira k × 360/7° sobre el centro (pivote 0,5 0,5). "
              "«apagado»: lo que hoy no se puede (con su razón al pasar, como en el texto).", states=st)


# --- traffic light ------------------------------------------------------------------------------------------------------
def light():
    for size in (16, 28):
        c = size / 2
        r = size * 0.39
        rim = f'<circle cx="{c}" cy="{c}" r="{r + 1.6:.2f}" fill="none" stroke="#000" stroke-opacity=".45" stroke-width="1.2"/>'
        shapes = {
            "verde": ("lleno", "por encima del margen",
                      rim + f'<circle cx="{c}" cy="{c}" r="{r + .6:.2f}" fill="{P["sem_verde"]}"/>'),
            "ambar": ("medio", "entre lo justo y el margen",
                      rim + f'<path d="M{c} {c - r:.2f}A{r:.2f} {r:.2f} 0 0 0 {c} {c + r:.2f}Z" fill="{P["sem_ambar"]}"/>'
                      f'<circle cx="{c}" cy="{c}" r="{r:.2f}" fill="none" stroke="{P["sem_ambar"]}" stroke-width="{size / 14 + .3:.2f}"/>'),
            "rojo": ("vacío", "bajo lo justo",
                     rim + f'<circle cx="{c}" cy="{c}" r="{r - .2:.2f}" fill="none" stroke="{P["sem_rojo"]}" stroke-width="{size / 9:.2f}"/>'),
            "nocuenta": ("cuadrado", "no cuenta (ya sembrado, no tiene)",
                         f'<rect x="{c - r * .8:.2f}" y="{c - r * .8:.2f}" width="{r * 1.6:.2f}" height="{r * 1.6:.2f}" rx="1.5" '
                         f'fill="none" stroke="{P["sem_nocuenta"]}" stroke-width="{size / 16 + .5:.2f}"/>'),
        }
        for color, (form, meaning, body) in shapes.items():
            piece(f"semaforo_{color}_{size}", size, size, svg(size, size, body), "imagen",
                  "Semáforo de la despensa (E1, P1203): cada color con su forma, para quien no distingue colores; "
                  "la leyenda del panel dice las cuatro.",
                  extra={"color": color, "forma": form, "significa": meaning})


# --- larder v2: five states (X1) and the chart pieces (X3) ----------------------------------------------------------------
# despensa-v2.md §2 and §5.2: each state with its colour AND its shape (a jar that fills: empty, a quarter, half, full,
# brimming over with a ring of grains, «sobra» read as a chance and not as one more green); the «?» of what a house
# does not tell, as the same shape with a dashed rim.
LARDER_STATES = [
    # code of the núcleo (larder_rules::state), key, word of the text, colour, fill level, what it says
    (1, "escasez", "ESCASEZ", "est_escasez", 0.0, "vacía", "se acaba en unas semanas (o ya racionan)"),
    (2, "justo", "JUSTO POR AHORA", "est_justo", 0.27, "un cuarto", "no llega a la siega, pero sí a las próximas semanas"),
    (3, "suficiente", "SUFICIENTE", "est_suficiente", 0.5, "media", "llega a la siega"),
    (4, "ano_malo", "PARA UN AÑO MALO", "est_ano_malo", 1.0, "llena", "llega a la siega y aguantaría una mala cosecha"),
    (5, "sobra", "SOBRA", "est_sobra", 1.0, "rebosa (llena y con aro de granos)", "le sobra: podría dar o cambiar"),
]
LARDER_STATE_KEYS = {"escasez": 1, "justo_por_ahora": 2, "suficiente": 3, "para_un_ano_malo": 4, "sobra": 5}


def larder_state_body(size, colour, level, brim, dashed):
    c = size / 2
    r = size * (0.30 if brim else 0.36)
    sw = max(1.3, size / 11)
    dash = f' stroke-dasharray="{size / 9:.2f} {size / 12:.2f}"' if dashed else ""
    body = f'<circle cx="{c}" cy="{c}" r="{r + sw / 2 + .9:.2f}" fill="#000" fill-opacity=".40"/>'
    body += f'<circle cx="{c}" cy="{c}" r="{r:.2f}" fill="#000" fill-opacity=".30"/>'
    if level > 0:
        top = c + r - 2 * r * level
        clip = f"clip{size}{int(level * 100)}{'b' if brim else ''}{'d' if dashed else ''}"
        body += (f'<clipPath id="{clip}"><rect x="0" y="{top:.2f}" width="{size}" height="{size}"/></clipPath>'
                 f'<circle cx="{c}" cy="{c}" r="{r:.2f}" fill="{colour}" clip-path="url(#{clip})"/>')
    body += f'<circle cx="{c}" cy="{c}" r="{r:.2f}" fill="none" stroke="{colour}" stroke-width="{sw:.2f}"{dash}/>'
    if brim:
        n = 10 if size < 20 else 14
        rg = size * 0.455
        for k in range(n):
            a = 2 * math.pi * k / n
            body += f'<circle cx="{c + rg * math.cos(a):.2f}" cy="{c + rg * math.sin(a):.2f}" r="{max(.9, size / 18):.2f}" fill="{colour}"/>'
    return body


def larder_states():
    for size in (16, 28):
        for code, key, word, col, level, form, meaning in LARDER_STATES:
            for dashed in (False, True):
                name = f"estado_{key}{'_dudoso' if dashed else ''}_{size}"
                body = larder_state_body(size, P[col], level, key == "sobra", dashed)
                piece(name, size, size, svg(size, size, body), "imagen",
                      "Estado de la despensa v2 (despensa-v2.md §2, P1372): cada estado con su color y su forma, "
                      "una vasija que se llena; " + ("con el borde discontinuo, el «¿…?» de una casa que no lo cuenta "
                      "todo (horquilla, §2.5)." if dashed else "la palabra va siempre al lado (o en la ayuda del ratón)."),
                      extra={"estado": code, "palabra": word, "color": col, "forma": form, "significa": meaning,
                             "dudoso": dashed})
        c = size / 2
        body = (f'<rect x="{c - size * .28:.2f}" y="{c - size * .07:.2f}" width="{size * .56:.2f}" height="{size * .14:.2f}" '
                f'rx="{size * .05:.2f}" fill="{P["sem_nocuenta"]}"/>')
        piece(f"estado_sin_{size}", size, size, svg(size, size, body), "imagen",
              "Sin estado (despensa v2, P1367): lo que nadie pide o no se come, o la simiente ya sembrada; va en gris "
              "con su cantidad.", extra={"estado": 0, "palabra": "", "color": "sem_nocuenta", "forma": "raya"})


# Markers of the charts (despensa-v2.md §4.2): what happened that day, as a small icon over a thin vertical line.
CHART_MARKS = {
    # a sickle and an ear of grain
    "siega": ('<g fill="none" stroke="#fff" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">'
              '<path d="M7 19 C5 11 10 5 17 5 C14 7 11 10 11 15"/><path d="M7 19 L5 21"/>'
              '<path d="M18 21 L18 9"/><path d="M18 10 L15.5 7.5 M18 13 L15.5 10.5 M18 16 L15.5 13.5 M18 10 L20.5 7.5 '
              'M18 13 L20.5 10.5 M18 16 L20.5 13.5" stroke-width="1.6"/></g>'),
    # seed falling into a furrow
    "siembra": ('<g fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round">'
                '<path d="M3 19 C8 16 16 16 21 19"/><path d="M3 22 H21" stroke-width="1.4" opacity=".7"/></g>'
                '<g fill="#fff"><ellipse cx="9" cy="6" rx="1.4" ry="2"/><ellipse cx="13" cy="10" rx="1.4" ry="2"/>'
                '<ellipse cx="16.5" cy="5" rx="1.4" ry="2"/><ellipse cx="11" cy="14" rx="1.3" ry="1.8"/></g>'),
    # a haunch of meat with its bone (the matanza without blood)
    "matanza": ('<g fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'
                '<path d="M4.5 5.5 L9.5 10"/><circle cx="4" cy="3.6" r="1.5"/><circle cx="2.6" cy="5.4" r="1.5"/>'
                '<path d="M9 9 C13 6.5 19 8.5 20.5 13.5 C22 19 16 22.5 11.5 20 C8 18 7 12.5 9 9 Z"/>'
                '<path d="M12.5 13 C14 15.5 16.5 16 18 15" stroke-width="1.4"/></g>'),
    # a person going out of the house (an arrow out of a doorway): a wedding that takes people away
    "se_va": ('<g fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'
              '<path d="M3 21 V8 A5 5 0 0 1 13 8 V21"/><circle cx="8" cy="10" r="1.8" fill="#fff" stroke="none"/>'
              '<path d="M8 13 V18"/><path d="M12 15 H21 M18 12 L21 15 L18 18"/></g>'),
    # someone coming in (the same doorway, the arrow in): a wedding that brings people, a birth
    "llega": ('<g fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'
              '<path d="M11 21 V8 A5 5 0 0 1 21 8 V21"/><circle cx="16" cy="10" r="1.8" fill="#fff" stroke="none"/>'
              '<path d="M16 13 V18"/><path d="M2 15 H11 M8 12 L11 15 L8 18"/></g>'),
    # a death: the hearth put out (three stones, no flame, a thin wisp)
    "muerte": ('<g fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'
               '<path d="M3 20 H21"/><path d="M5 20 C5 17 8 16 9 18 M10 20 C10 16.5 14 16.5 14 20 M15 18 C16 16 19 17 19 20"/>'
               '<path d="M12 14 C10 11 14 9 12 5" stroke-width="1.4" opacity=".75"/></g>'),
    # today: a small upright notch with a dot
    "hoy": '<g fill="#fff"><circle cx="12" cy="12" r="4"/></g><circle cx="12" cy="12" r="7.5" fill="none" stroke="#fff" stroke-width="1.6"/>',
}
CHART_MARK_WHAT = {"siega": "la siega de un cultivo («Siega de la escanda: +1 450 kg»)", "siembra": "la siembra",
                   "matanza": "la matanza (sin sangre: un pernil)",
                   "se_va": "alguien se va de la casa (se casa y se va, se muda)",
                   "llega": "alguien llega a la casa (boda, nacimiento, mudanza)", "muerte": "una muerte en la casa (el fuego apagado)",
                   "hoy": "hoy (el borde entre lo que ha pasado y el mes que viene)"}

# How the charts are drawn in UMG (lines and boxes of Slate, OnPaint), with the colours of the kit (despensa-v2.md §5.2).
CHART_SPEC = {
    "fondo_estados": {"nota": "Las cinco franjas de los estados detrás de la línea (A) o el área (D), tenues para no "
                              "taparla: el color del estado con esta opacidad.", "opacidad": 0.13,
                      "opacidad_area_D": 0.78, "orden": "de abajo arriba: escasez, justo, suficiente, año malo, sobra"},
    "linea": {"color": "texto", "grosor": 2.0, "puntos": "ninguno (último mes, día a día); 3 px en lo semanal"},
    "horquilla": {"nota": "Una casa que no lo cuenta todo: la línea es una franja de lo bajo a lo alto", "color": "texto",
                  "opacidad": 0.28},
    "prevision": {"nota": "El mes que viene: franja que se abre desde hoy, rayada (franja_prevision, teñida) y con "
                          "bordes discontinuos; nunca una línea firme", "color": "texto", "opacidad": 0.22,
                  "borde_discontinuo": [5, 4], "grosor_borde": 1.2},
    "ejes": {"color": "texto_suave", "opacidad": 0.35, "grosor": 1.0, "rejilla": "solo horizontal, 0.08",
             "rotulos": "Alegreya Sans 12, texto_suave"},
    "marcas": {"nota": "Línea vertical fina (texto_suave, 0.45) con su icono marca_* de 20 px arriba, teñido de ocre",
               "color_icono": "ocre"},
    "rayas": {"lo_justo": "trazo continuo 1,5 px, texto", "margen": "trazo de puntos 1,5 px [2, 3], texto",
              "sobra": "trazo de puntos 1 px [1, 4], est_sobra"},
    "barras_B": {"alto": 18, "hueco": 8, "por_cosas": {"escanda": "#d9b779", "cebada": "#c9a35f", "mijo": "#e2cf8f",
                 "panizo": "#bfa070", "habas": "#a98a63", "carne": "#b8735a", "leche": "#efe6d2",
                 "del_monte": "#8fa36b", "bellota": "#9a7a4e"}, "sombra_principio": 0.25},
    "quien_tira": {"baja": "est_escasez", "sube": "est_ano_malo", "alto": 16},
}


def larder_charts():
    for key, body in CHART_MARKS.items():
        piece(f"marca_{key}", 24, 24, svg(24, 24, body), "imagen",
              f"Marca de las gráficas de la despensa (despensa-v2.md §4.2): {CHART_MARK_WHAT[key]}. Se tiñe.", tint=True)
    # filter tabs: a small pill in three states (9-slice)
    for st, (fill, fo, edge, eo) in {"normal": ("#000", .30, LINE, .26), "encima": ("#000", .45, P["ambar"], .70),
                                     "activo": (P["ocre"], .92, P["ambar"], 1.0)}.items():
        body = (f'<rect x="1" y="1" width="30" height="22" rx="11" fill="{fill}" fill-opacity="{fo}" '
                f'stroke="{edge}" stroke-opacity="{eo}" stroke-width="1.2"/>')
        piece(f"filtro_{st}", 32, 24, svg(32, 24, body), "caja",
              "Pestaña pequeña de los filtros de las gráficas (despensa-v2.md §4.5): «Último mes», «Último año», "
              "«El mes que viene»… Texto Alegreya Sans 13.", margin=(12, 11, 12, 11), padding=4, states=st,
              extra={"color_texto": P["tinta_oscura"] if st == "activo" else P["texto"]})
    body = (f'<path d="M4 3 L9 8 L4 13" fill="none" stroke="{P["texto_suave"]}" stroke-width="1.6" stroke-linecap="round" '
            f'stroke-linejoin="round"/>')
    piece("miga_separador", 12, 16, svg(12, 16, body), "imagen",
          "Separador de la miga de pan (despensa-v2.md §3.2): «Castro › Comida › Casa de Burnus › Escanda».")
    body = ''.join(f'<path d="M{-8 + i * 4} 8 L{i * 4} 0" stroke="#fff" stroke-width="1.1"/>' for i in range(5))
    piece("franja_prevision", 8, 8, svg(8, 8, body), "mosaico",
          "Rayado de lo que aún no ha pasado (el mes que viene) y de lo dudoso: Tiling Both, teñido con «prevision».",
          tint=True, extra={"mosaico": "ambos"})
    body = '<rect x="0" y="0" width="12" height="8" rx="2" fill="#fff"/>'
    piece("tramo", 12, 8, svg(12, 8, body), "caja",
          "Tramo de la barrita de cinco de las tarjetas (cuántas casas en cada estado) y de las barras de la gráfica B: "
          "se tiñe con el color del estado o de la cosa.", margin=(2, 2, 2, 2), tint=True)


# --- icons --------------------------------------------------------------------------------------------------------------
NEW_ICONS = {
    # A faggot of firewood: four billets with their cut ends, tied with a cord.
    "ic-lena": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                '<path d="M9 31 L37 22 M11 37 L40 28 M8 25 L35 16 M13 42 L41 34"/>'
                '<ellipse cx="38" cy="21.6" rx="2.3" ry="3.2" transform="rotate(-18 38 21.6)" stroke-width="2"/>'
                '<ellipse cx="41.2" cy="27.6" rx="2.3" ry="3.2" transform="rotate(-18 41.2 27.6)" stroke-width="2"/>'
                '<ellipse cx="36" cy="15.6" rx="2.3" ry="3.2" transform="rotate(-18 36 15.6)" stroke-width="2"/>'
                '<path d="M20 15.5 C17.5 24 18.5 33 22 41.5 M26.5 13.5 C24 22 25 31 28.5 39.5" stroke-width="1.8"/>'
                '<path d="M7 25 L5 22 M8.5 31.5 L6 29.5" stroke-width="1.6"/></g>'),
    # A heap of quarried stones, irregular as in the castro walls.
    "ic-piedra": ('<g fill="none" stroke="currentColor" stroke-width="2.4" stroke-linejoin="round">'
                  '<path d="M5 41 L8 33 L16 31 L20 36 L18 41 Z"/><path d="M18 41 L21 34 L29 32 L33 37 L31 41 Z"/>'
                  '<path d="M31 41 L33 35 L40 33 L44 38 L43 41 Z"/><path d="M11 31 L14 24 L22 22 L26 27 L21 33 L16 31 Z"/>'
                  '<path d="M25 30 L27 23 L35 22 L38 28 L33 33 Z"/><path d="M17 22 L21 15 L28 14 L31 20 L27 23 L22 22 Z"/>'
                  '<path d="M3 41.5 H45" stroke-linecap="round"/></g>'),
    # An acorn of the pedunculate oak (Quercus robur, the oak of Castrolandin): long stalk, scaly cup, nut.
    "ic-bellota": ('<g fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round">'
                   '<path d="M30 4 C29 8 27 11 25 14"/>'
                   '<path d="M14 23 C14 16.5 19 14 25 14 C31 14 36 16.5 36 23 Z"/>'
                   '<path d="M17.5 18.5 L20 21.5 M22 16 L25 21.5 M28 16 L30.5 21.5 M32.5 18 L33.5 21" stroke-width="1.5"/>'
                   '<path d="M16 23 C16 33 20 41 25 43 C30 41 34 33 34 23"/>'
                   '<path d="M25 43 L25 44.5" stroke-width="2"/><path d="M20 27 C20 32 21.5 36 23.5 39" stroke-width="1.4" opacity=".7"/></g>'),
    # The four marks of the placing help (decision 0085, 46a; construccion.md 5.4): level ground, shelter, water, stone.
    # Level ground ("llano", Iria 5.8.2): the ground rising with the angle drawn against the level (dashed), ticks of the cut earth below.
    "ic-ayuda-llano": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                           '<path d="M4 39 L44 17"/><path d="M4 39 H44" stroke-width="1.8" stroke-dasharray="3 3.2"/>'
                           '<path d="M16 39 C16 36.5 15.4 34.6 14.6 33.4" stroke-width="1.8"/>'
                           '<path d="M24 34.6 L22 39 M32 30.2 L28.4 39 M40 25.8 L35 39" stroke-width="1.5" opacity=".75"/></g>'),
    # Shelter: the wind (two long strokes with their curl) stopped by the bank, the hut low behind it.
    "ic-ayuda-abrigo": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                        '<path d="M3 40 C6.5 31 11 24 17 24 C22 24 24.5 31 26 40"/>'
                        '<path d="M2 15 H11 C13.5 15 14.5 12.5 13 11.2 C11.8 10.3 10.2 11 10.6 12.4" stroke-width="2"/>'
                        '<path d="M2 21.5 H8.5 C10.6 21.5 11.2 19.6 10 18.8" stroke-width="2"/>'
                        '<path d="M30 40 V35.5 M42 40 V35.5"/><path d="M28 35.5 L36 27.5 L44 35.5 C40 36.8 32 36.8 28 35.5 Z"/>'
                        '<path d="M2.5 40.5 H45.5"/></g>'),
    # Water: the spring, a drop over the ripples of the stream.
    "ic-ayuda-agua": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                      '<path d="M24 5.5 C20 12 15.5 17.5 15.5 23 C15.5 28 19.3 31.5 24 31.5 C28.7 31.5 32.5 28 32.5 23 '
                      'C32.5 17.5 28 12 24 5.5 Z"/><path d="M20 24.5 C20 26.8 21.4 28.3 23.2 28.7" stroke-width="1.6" opacity=".8"/>'
                      '<path d="M5 39.5 C9 36.5 13 42.5 17 39.5 C21 36.5 25 42.5 29 39.5 C33 36.5 37 42.5 43 39.5"/></g>'),
    # Stone at hand: loose granite boulders of the hill, rounded and uneven, lying apart on the ground (not stacked
    # like the heap of ic-piedra, and no dome: Iria 24-12, at 24 px a dome reads as a hut or an oven).
    "ic-ayuda-piedra": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                        '<path d="M3.5 40 L4.5 35.5 L8.5 31.5 L14.5 30.5 L19 32.5 L20.5 37 L20 40"/>'
                        '<path d="M22.5 40 L23 33 L26.5 27.5 L33 25.5 L39.5 27 L43.5 32 L44.5 40"/>'
                        '<path d="M14 40 L15.5 37.5 L19.5 37 M27.5 31 L31 33 L35 31.5" stroke-width="1.6" opacity=".8"/>'
                        '<path d="M2.5 40.5 H45.5"/></g>'),
}
ICON_SETS = {
    "barra y recursos": ["ic-estacion", "ic-tiempo", "ic-comida", "ic-gente", "ic-prestigio", "ic-confianza",
                         "ic-defensa", "ic-animo", "ob-oveja", "ob-grano", "ic-lena", "ic-piedra", "ic-bellota"],
    "velocidades": ["ic-pausa", "ic-v1", "ic-v2", "ic-v3", "ic-v4"],
    "botones de abajo": ["ic-castro", "ic-asamblea", "ic-zona", "ic-cronica", "ic-mapa", "ic-llevar", "ic-codice",
                         "ic-capas"],
    "rueda": ["ic-tarea", "ic-hablar", "ic-otra", "ic-subir", "ic-llevas", "ic-dormir", "ic-ir"],
    "ayuda al colocar": ["ic-ayuda-llano", "ic-ayuda-abrigo", "ic-ayuda-agua", "ic-ayuda-piedra"],
    # decision 0098: the chips and folds of the card (the others it uses are above: gente, comida, ob-grano...)
    "tarjeta": ["ic-huellas", "ic-sin-huellas", "ic-encabeza", "ic-lluvia", "ic-plazo", "ic-parientes", "ic-a-favor",
                "ic-sitio", "ic-no-se-puede", "ic-plegado", "ic-abierto", "ic-herida", "ic-vigia", "ic-concordia"],
}
ICON_WHAT = {"ic-estacion": "estación", "ic-tiempo": "tiempo del día", "ic-comida": "comida (cuenco con grano)",
             "ic-gente": "gente", "ic-prestigio": "prestigio", "ic-confianza": "confianza (te escuchan)",
             "ic-defensa": "postura (tranquilos, atentos)", "ic-animo": "ánimo", "ob-oveja": "ganado",
             "ob-grano": "simiente", "ic-lena": "leña (haz atado)", "ic-piedra": "piedra (el montón)",
             "ic-bellota": "bellota (carballo, Quercus robur: pedúnculo largo)", "ic-pausa": "pausa",
             "ic-v1": "×1", "ic-v2": "×2", "ic-v3": "×3", "ic-v4": "hasta el próximo aviso",
             "ic-castro": "Castro (cabaña redonda con humo)", "ic-asamblea": "Asamblea (cuerno)",
             "ic-zona": "Zonas", "ic-cronica": "Crónica (hogar)", "ic-mapa": "Mapa (cerro y río)",
             "ic-llevar": "Llevar (huella descalza)", "ic-codice": "Códice (laja grabada con cazoleta y surco; también sello del códice)",
             "ic-capas": "Capas", "ic-tarea": "Seguir con la tarea", "ic-hablar": "Hablar con…",
             "ic-otra": "Hacer otra cosa", "ic-subir": "Subir al organizador", "ic-llevas": "Lo que llevas",
             "ic-dormir": "Dormir o descansar", "ic-ir": "Ir a… (mapa)",
             "ic-ayuda-llano": "ayuda al colocar: llano (suelo llano bajo el sitio; en contra, hay que allanar)",
             "ic-ayuda-abrigo": "ayuda al colocar: abrigo del viento (detrás del parapeto o del cerro)",
             "ic-ayuda-agua": "ayuda al colocar: agua cerca (minutos a la fuente o al arroyo)",
             "ic-ayuda-piedra": "ayuda al colocar: piedra a mano (bolos sueltos de granito cerca)"}


def icon_bodies():
    text = open(ICONS_SVG, encoding="utf-8").read()
    found = {m.group(1): m.group(2) for m in re.finditer(r'<symbol id="([^"]+)" viewBox="0 0 48 48">(.*?)</symbol>',
                                                          text, re.S)}
    found.update(NEW_ICONS)
    found.update(CARD_ICONS)
    return found


def icons():
    bodies = icon_bodies()
    for group, ids in ICON_SETS.items():
        for sid in ids:
            if sid not in bodies:
                raise SystemExit(f"falta el icono {sid} en iconos.svg")
            name = sid.replace("-", "_")
            what = CARD_ICON_WHAT.get(sid) or ICON_WHAT.get(sid, sid)
            card = group == "tarjeta"
            for size in (48, 24):
                inner = f'<svg x="0" y="0" width="{size}" height="{size}" viewBox="0 0 48 48" color="#ffffff">{bodies[sid]}</svg>'
                nm = name if size == 48 else f"{name}_24"
                (card_piece if card else piece)(
                    nm, size, size, svg(size, size, f'<g style="color:#fff">{inner}</g>'), "imagen",
                    f"Icono ({group}): {what}.", tint=True,
                    extra={"grupo": group, "icono": sid,
                           "origen": "nuevo (interfaz_kit.py)" if sid in NEW_ICONS or sid in CARD_ICONS
                           else "iconos.svg de la maqueta"})


# --- cursor -------------------------------------------------------------------------------------------------------------
def cursors():
    arrow = "M3 2 L3 24.5 L8.6 19.4 L12.4 28.2 L16.4 26.4 L12.6 17.8 L20.2 17.4 Z"
    for st in ("flecha", "sobre"):
        body = (f'<path d="{arrow}" fill="#000" opacity=".35" transform="translate(1.2 1.4)"/>'
                f'<path d="{arrow}" fill="#f3e6cc" stroke="{P["tinta_oscura"]}" stroke-width="1.5" stroke-linejoin="round"/>'
                f'<path d="M5 6.5 L5 19.5" stroke="#fff" stroke-opacity=".5" stroke-width="1" stroke-linecap="round"/>')
        if st == "sobre":
            body += (f'<circle cx="23.5" cy="24" r="6.4" fill="{P["tinta_oscura"]}" fill-opacity=".85"/>'
                     + rosette(23.5, 24, 5.2, P["ambar"], .75, 1))
        piece(f"cursor_{st}", 32, 32, svg(32, 32, body), "cursor",
              "Cursor del ratón: «flecha» normal; «sobre», encima de algo que se puede elegir (persona, cabaña, obra, "
              "rebaño).", file_name=f"cursor_{st}@2x.png",
              motif=[MOTIF_ROS] if st == "sobre" else None,
              extra={"archivo_1x": f"cursor_{st}.png", "punto_caliente": [3, 2], "punto_caliente_png": [6, 4]})


# --- the top bar (raster crops of the approved header) -------------------------------------------------------------------
BAR_W, BAR_H = 1600, 66
BAR_CAP_L, BAR_CAP_R = 96, 96
BAR_TILE_X0, BAR_TILE_W, BAR_TILE_BLEND = 360, 512, 48
BAR_JOINT = (300, 318)


def top_bar():
    sys.path.insert(0, MOTIVOS)
    import motivos  # noqa: E402  (the mock-up's own drawing of the granite lintel)
    text = motivos.granito_cabecera()
    piece("barra_arriba", BAR_W, BAR_H, text, "imagen",
          "La barra de arriba del gestor: el dintel de granito aprobado (cabecera de El común, «de piedra», con el "
          "petroglifo a la izquierda y cazoletas a la derecha). Para pantallas 16:9, entera (1600 de ancho de diseño); "
          "para otras, las piezas «_izq», «_tramo», «_der» y las juntas.",
          motif=["petroglifo (roca)"],
          extra={"cara_labrada_y": [motivos.FACE_Y0, motivos.FACE_Y1], "juntas_x": motivos.HEAD_JOINTS,
                 "libre_de_texto_x": motivos.HEAD_FREE,
                 "grupos": "1) estación, fecha y tiempo (90–300); 2) despensa, defensa, gente, leña, asamblea "
                           "(326–925); 3) prestigio, rango y velocidades (958–1528); así cada junta cae entre dos grupos"})
    crops = [("barra_arriba_izq", 0, BAR_CAP_L, "Extremo izquierdo de la barra (el petroglifo)."),
             ("barra_arriba_der", BAR_W - BAR_CAP_R, BAR_W, "Extremo derecho (las cazoletas y los líquenes)."),
             ("barra_arriba_junta", BAR_JOINT[0], BAR_JOINT[1], "Junta entre dos sillares, con musgo: entre dos grupos.")]
    for name, x0, x1, use in crops:
        PIECES.append({"nombre": name, "archivo": f"{name}.png", "svg": "svg/barra_arriba.svg", "recorte_x": [x0, x1],
                       "tamano": [x1 - x0, BAR_H], "png": [(x1 - x0) * SCALE, BAR_H * SCALE], "dibujo": "imagen",
                       "uso": use})
    PIECES.append({"nombre": "barra_arriba_tramo", "archivo": "barra_arriba_tramo.png", "svg": "svg/barra_arriba.svg",
                   "recorte_x": [BAR_TILE_X0, BAR_TILE_X0 + BAR_TILE_W + BAR_TILE_BLEND], "fundido": BAR_TILE_BLEND,
                   "tamano": [BAR_TILE_W, BAR_H], "png": [BAR_TILE_W * SCALE, BAR_H * SCALE], "dibujo": "mosaico",
                   "uso": "Tramo de granito sin costura (fundido en los extremos): Tiling: Horizontal entre los extremos."})


# ------------------------------------------------------------------ build
def build_all():
    PIECES.clear()
    SOURCES.clear()
    top_bar()
    panels()
    bands()
    buttons()
    cards()
    checkboxes()
    notices()
    wheel()
    light()
    larder_states()
    larder_charts()
    decision_cards()
    icons()
    cursors()


def manifest():
    step = 360 / 7
    return {
        "que": "Kit visual de la interfaz del gestor y de Una vida para Unreal (U2–U3): marcos y paneles con sus "
               "márgenes de 9 cortes, la barra de arriba, botones en sus estados, fichas, avisos, la rueda, el "
               "semáforo de la despensa, iconos y el cursor. Generado por tools/render/interfaz_kit.py; no editar a mano.",
        "certeza": "interfaz (no es objeto del mundo). Motivos: sogueado, roseta y granulado del repertorio revisado "
                   "por Iria (menus.md §23.1); su uso aquí es licencia creativa aprobada (0072 §9).",
        "fuentes": "docs/diseno/menus.md §4, §5, §20–§23; docs/diseno/demo-unreal.md §5.4; decisiones 0051 y 0072; "
                   "docs/historia/04-hierro-castreno/decoracion-y-objetos-personales.md §1.2 y §1.5",
        "unidades": "px de diseño = px CSS de la maqueta (lienzo de 1600 × 900). Los PNG van a 2× («png»). En UMG, "
                    "con la curva de DPI que da 1,0 a 900 de alto (1080 → 1,2), cada pieza mide «tamano».",
        "escala_png": SCALE,
        "importar": {"TextureGroup": "UI", "MipGenSettings": "NoMipmaps", "CompressionSettings": "UserInterface2D (RGBA)",
                     "sRGB": True, "NeverStream": True, "Filter": "Default (bilineal)",
                     "LODGroup": "TEXTUREGROUP_UI"},
        "nueve_cortes": "«margen» en px de diseño y «margen_uv» como lo pide FSlateBrush (fracción del tamaño de la "
                        "imagen: izquierda, arriba, derecha, abajo). Draw As: «caja» = Box, «borde» = Border (solo el "
                        "marco), «imagen» = Image, «mosaico» = Image con Tiling, «cursor» = cursor de hardware. "
                        "«sombra»: lo que la textura sobresale del panel por cada lado (el widget va así de más grande); "
                        "«relleno»: el espacio del contenido desde el borde visible del panel.",
        "tipografia": [
            {"papel": "títulos, rótulos en versalitas, cifras grandes de la barra", "fuente": "Marcellus SC",
             "archivo": "tools/render/maqueta_menus/fuentes/MarcellusSC-Regular.ttf", "tamanos": "barra 24–30; títulos de ficha 22–26; rótulos 13–14 con espaciado 0,12 em"},
            {"papel": "texto de la interfaz", "fuente": "Alegreya Sans (Regular, Medium, Italic)",
             "archivo": "tools/render/maqueta_menus/fuentes/AlegreyaSans-*.ttf", "tamanos": "cuerpo 14–16; ayudas 13"},
            {"papel": "frases de la gente (avisos, charlas, subtítulos)", "fuente": "Alegreya",
             "archivo": "tools/render/maqueta_menus/fuentes/Alegreya-Variable.ttf",
             "tamanos": "aviso 17–19; el que pide respuesta 24–26; subtítulo 19"},
        ],
        "paleta": P,
        "contraste": "Texto sobre cristal: «texto» sobre el cristal da más de 10:1; sobre papel, «tinta_titulo» y "
                     "«tinta2» más de 7:1. Nada de adorno detrás del texto (menus.md §20.1).",
        "rueda": {"sectores": [{"orden": k, "angulo": round(step * k, 4), "texto": t, "tecla": key,
                                "icono": ic, "radio_icono": 168, "radio_texto": 205}
                               for k, (t, key, ic) in enumerate(SECTORS)],
                  "nota": "En el sentido de las agujas del reloj desde arriba (menus.md §20.7). El tiempo va a la "
                          "cuarta parte mientras está abierta (P194)."},
        "motivos": [
            {"motivo": "sogueado (cordón torcido)", "piezas": "sogueado_tinta, sogueado_crema, rueda_fondo (canto)",
             "de_donde": "jambas y dinteles decorados de los castros del sur (Peña Santos 1992: 384 [SIN VERIFICAR] hasta cotejarlo)",
             "certeza": "motivo [CONSENSO]; fecha [DEBATIDO] (ss. II a. C.–I d. C.)"},
            {"motivo": "roseta sexifolia (seis pétalos a compás)", "piezas": "panel_cristal, marco_papel, cursor_sobre",
             "de_donde": "rosáceas de la piedra decorada del sur (Peña Santos 1992: 384 [SIN VERIFICAR] hasta cotejarlo)",
             "certeza": "rosácea [CONSENSO]; la forma de seis pétalos es dibujo nuestro [SIN VERIFICAR]"},
            {"motivo": "granulado (fila de granos)", "piezas": "granulado_tinta, granulado_crema, aviso_aro_pide",
             "de_donde": "granulado de la orfebrería castreña (arracadas; oficios-y-artesania.md §3.1–3.2)",
             "certeza": "técnica [CONSENSO]"},
            {"motivo": "círculos concéntricos con cazoleta y surco (petroglifo)", "piezas": "barra_arriba, barra_arriba_izq",
             "de_donde": "combinación circular de los petroglifos de Campo Lameiro (a unos 12 km): grabado en la roca de "
                         "la barra, no adorno castreño",
             "certeza": "motivo [CONSENSO]; fecha [DEBATIDO] (Calcolítico–Bronce): roca vieja ya en el 300 a. C."},
        ],
        "despensa_v2": {"estados": [{"estado": c, "clave": k, "palabra": w, "color": col, "forma": f, "significa": m}
                                    for c, k, w, col, _l, f, m in LARDER_STATES],
                        "claves_del_volcado": LARDER_STATE_KEYS, "graficas": CHART_SPEC,
                        "nota": "despensa-v2.md §2, §4 y §5.2 (X1, X3). Unreal no calcula estados ni frases: los "
                                "dibuja (las palabras, del texto)."},
        "tarjeta": "Las piezas con «tarjeta»: true son las de decidir con tarjetas (decisión 0098): cómo se montan, "
                   "medidas, colores y las filas de LethesUi.cpp, en docs/arte/tarjetas-unreal.md.",
        "nunca": "Nudos entrelazados insulares, esvásticas, tetrasqueles, letras unciales (0072, biblia §1.5).",
        "piezas": PIECES,
    }


def write_sources():
    os.makedirs(SVG_DIR, exist_ok=True)
    for old in os.listdir(SVG_DIR):
        if old.endswith(".svg"):
            os.remove(os.path.join(SVG_DIR, old))
    for name, text in SOURCES.items():
        with open(os.path.join(SVG_DIR, name + ".svg"), "w", encoding="utf-8") as fh:
            fh.write(text + "\n")
    with open(os.path.join(OUT, "manifiesto.json"), "w", encoding="utf-8") as fh:
        json.dump(manifest(), fh, ensure_ascii=False, indent=1)
        fh.write("\n")


def node_env():
    env = dict(os.environ)
    npm_root = subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip()
    env["NODE_PATH"] = npm_root
    return env


def run_paint(jobs, scratch):
    path = os.path.join(scratch, "trabajos.json")
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(jobs, fh)
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), path], check=True, env=node_env())


def rasterise(scratch):
    for old in os.listdir(OUT):
        if old.endswith(".png"):
            os.remove(os.path.join(OUT, old))
    jobs = []
    for p in PIECES:
        if p["nombre"] not in SOURCES:
            continue
        src = os.path.join(OUT, p["svg"])
        w, h = p["tamano"]
        jobs.append({"svg": src, "w": w, "h": h, "scale": SCALE, "out": os.path.join(OUT, p["archivo"])})
        if "archivo_1x" in p:
            jobs.append({"svg": src, "w": w, "h": h, "scale": 1, "out": os.path.join(OUT, p["archivo_1x"])})
    run_paint(jobs, scratch)
    # Crops of the top bar.
    from PIL import Image
    import numpy as np
    bar = Image.open(os.path.join(OUT, "barra_arriba.png")).convert("RGBA")
    for p in PIECES:
        if "recorte_x" not in p:
            continue
        x0, x1 = (v * SCALE for v in p["recorte_x"])
        crop = np.asarray(bar.crop((x0, 0, x1, bar.height)), dtype=np.float32)
        if "fundido" in p:
            b, L = p["fundido"] * SCALE, p["tamano"][0] * SCALE
            seg = crop
            out = seg[:, :L].copy()
            t = (np.arange(b, dtype=np.float32) / b)[None, :, None]
            out[:, :b] = seg[:, L:L + b] * (1 - t) + seg[:, :b] * t
            crop = out
        Image.fromarray(np.clip(crop + 0.5, 0, 255).astype(np.uint8), "RGBA").save(os.path.join(OUT, p["archivo"]),
                                                                                   optimize=True)


def png_size(path):
    with open(path, "rb") as fh:
        head = fh.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    return struct.unpack(">II", head[16:24])


def check():
    """Every piece has its PNG at the size of the manifest and sensible 9-slice margins (the same rules as
    tools/validar_unreal.py, which also runs them)."""
    doc = json.load(open(os.path.join(OUT, "manifiesto.json"), encoding="utf-8"))
    bad = []
    for p in doc["piezas"]:
        size = png_size(os.path.join(OUT, p["archivo"]))
        if size != tuple(p["png"]):
            bad.append(f'{p["archivo"]}: {size} en lugar de {p["png"]}')
        if not os.path.isfile(os.path.join(OUT, p["svg"])):
            bad.append(f'{p["nombre"]}: falta {p["svg"]}')
        if "margen" in p:
            m, (w, h) = p["margen"], p["tamano"]
            if m["izq"] + m["der"] >= w or m["arr"] + m["aba"] > h:
                bad.append(f'{p["nombre"]}: márgenes más grandes que la pieza')
    # Tiles must not have a seam: compare the first and last columns (rows) with the neighbouring ones.
    from PIL import Image
    import numpy as np
    for p in doc["piezas"]:
        if p["dibujo"] != "mosaico":
            continue
        a = np.asarray(Image.open(os.path.join(OUT, p["archivo"])).convert("RGBA"), dtype=np.float32)
        inner = np.abs(np.diff(a, axis=1)).mean()
        seam = np.abs(a[:, 0] - a[:, -1]).mean()
        if seam > 3 * inner + 2:
            bad.append(f'{p["nombre"]}: costura en horizontal ({seam:.1f} frente a {inner:.1f})')
    for line in bad:
        print("ERROR:", line)
    print(f"{len(doc['piezas'])} piezas comprobadas" + ("" if not bad else f", {len(bad)} errores"))
    return not bad


# ------------------------------------------------------------------ phrases from galsim_texto
def run_text(galsim, guion, args, scratch):
    out = subprocess.run([galsim, *args, "--guion", guion], capture_output=True, text=True, cwd=scratch)
    if out.returncode:
        raise SystemExit(f"galsim_texto falló con {guion}:\n{out.stderr}")
    return out.stdout


def need(pattern, text, what, flags=re.M):
    m = re.search(pattern, text, flags)
    if not m:
        raise SystemExit(f"no encuentro en la salida de galsim_texto: {what}")
    return m


def unid(s):
    """The person numbers in brackets are for the text; the interface shows the name only."""
    return re.sub(r" \[\d+\]", "", s)


STATE_WORDS = ["ESCASEZ", "JUSTO POR AHORA", "SUFICIENTE", "PARA UN AÑO MALO", "SOBRA"]


def phrases(galsim, scratch):
    gestor = run_text(galsim, os.path.join(HERE, "guion_gestor.txt"), [], scratch)
    vida = run_text(galsim, os.path.join(HERE, "guion_vida.txt"), ["--modo", "vida"], scratch)
    g = {}
    # The day 15 part: from the last report header on (the earlier reports are days 0 and 1).
    gestor = gestor[[m.start() for m in re.finditer(r"^== ", gestor, re.M)][-1]:]
    h = need(r"^== (\d+ de \w+ de \d+ a\. C\.) · (\w+) · día (\d+) de la partida ==", gestor, "cabecera del parte")
    g["fecha"], g["estacion"], g["dia"] = h.group(1), h.group(2), h.group(3)
    g["gente"] = need(r"^Castrolandín: (\d+) personas", gestor, "gente").group(1)
    g["despensa"] = need(r"^Despensa: (.+)$", gestor, "línea de la despensa").group(1)
    g["lena"] = need(r"^Leña: (.+)$", gestor, "leña").group(1)
    pr = need(r"^Prestigio: (\d+) · (.+?) \(confianza (\d+); (.+)\)$", gestor, "prestigio")
    g["prestigio"], g["rango"], g["confianza"], g["siguiente"] = pr.groups()
    g["tiempo"] = need(r"^Tiempo de hoy: (.+?)\.?$", gestor, "tiempo").group(1)
    g["asamblea"] = need(r"La próxima asamblea es el (\d+ de \w+)", gestor, "asamblea").group(1)
    # Two lines of the news: a trade of Boutius' house (E3b) and the firewood.
    g["aviso_comida"] = need(r"^  - (.+?): (la casa de Boutius da .+)$", gestor, "trueque de Boutius").groups()
    g["aviso_lena"] = need(r"^  - (.+?): (falta leña: .+)$", gestor, "aviso de la leña").groups()
    tab = need(r"^DESPENSA DE CASTROLANDÍN · (.+?)\s{2,}(la siega: .+)$", gestor, "despensa")
    g["despensa_titulo"], g["siega"] = tab.group(1), tab.group(2)
    # Larder v2 (decision 0084): the five state words of the text (larder_text.cpp state_word).
    state = r"(ESCASEZ|JUSTO POR AHORA|SUFICIENTE|PARA UN AÑO MALO|SOBRA)"
    rows = []
    for m in re.finditer(rf"^ (\S+) \((\d+)\)\s+(.+?)\s+{state}\s+(\d·\d·\d·\d)\s+{state}\s+(.+? la norma|casi nada|nada)\s*(.+?)\s*$",
                         gestor[tab.end():], re.M):
        name, n, food, fs, herd, hs, acorn, seed = m.groups()
        acorn = re.sub(r"\s{2,}", " · ", acorn.strip())
        crops = [(c, st) for c, st in re.findall(rf"(\w+) [^;]*? {state}", seed)]
        sown = re.search(r"([^;]+: sembrad\w+)$", seed)
        worst = min((st for _, st in crops), key=STATE_WORDS.index) if crops else None
        seed_text = ", ".join(c for c, _ in crops) + (f" · {sown.group(1).strip()}" if sown else "")
        rows.append([name, n, food, fs, herd, hs, acorn, seed_text, worst])
        if len(rows) == 9:
            break
    if len(rows) != 9:
        raise SystemExit("no encuentro las 9 casas de la despensa")
    g["despensa_filas"] = rows
    com = need(rf"^ Comunes:\s+Leñera: (.+?)\s+{state}\s+Montón: (.+?)\s+{state}$", gestor, "comunes")
    g["comunes"] = com.groups()
    g["castro"] = need(r"^ Castro\s+(.+?)\s{2,}(.+)$", gestor, "fila del castro").groups()
    ob = need(r"^(Cabaña de postes y barro · obra 5 · casa de Boutius)( \[\d+\])? · (.+)$", gestor, "obra 5")
    g["obra_titulo"], g["obra_cuando"] = ob.group(1), ob.group(3)
    g["obra_medida"] = need(r"^  (4 m de diámetro.+)$", gestor, "medida de la obra").group(1)
    g["obra_estado"] = need(r"^  (Estado: en obra\. .+)$", gestor, "estado de la obra").group(1)
    tasks = re.findall(r"^  \[([x ])\] (.+?)\s*$", gestor[ob.end():], re.M)[:13]
    g["obra_tareas"] = [(d == "x", unid(re.sub(r"\s{2,}", " ", t))) for d, t in tasks]
    house = need(r"^  Casa de Boutius(?: \[\d+\])? \((.+?)\) · ganado: (.+)$", gestor, "casa de Boutius")
    g["casa_vota"], g["casa_ganado"] = house.groups()
    g["casa_gente"] = [unid(x) for x in re.findall(r"^    ((?:Boutius|Anderca|Medama)(?: \[\d+\])?, .+)$", gestor[house.end():], re.M)[:3]]
    g["duerme"] = need(r"^ 5\s+Cabaña.+?%\s+(en un abrigo|en Alto do Castro)$", gestor, "dónde duerme").group(1)

    v = {}
    heads = re.findall(r"^— (Tarde) · (.+?) · (Comea) \((\d+) años\), (de la casa de Burnus) —$", vida, re.M)
    if not heads:
        raise SystemExit("no encuentro la tarde de Comea")
    v["franja"] = heads[-1]
    talk = need(r"^(Reburra)(?: \[\d+\])?: «(.+)»$", vida, "la charla de Reburra")
    v["quien"], v["frase"] = talk.groups()
    ans = need(r"^\s+1 (.+?)  2 (.+?)  3 (.+?)\s+\(responder", vida[talk.end():], "respuestas")
    v["respuestas"] = list(ans.groups())
    tarde = vida[:talk.start()].rsplit("— Tarde", 1)[1]
    v["espera"] = need(r"^Se espera de ti: (.+?)\.$", tarde, "lo que se espera").group(1)
    v["haces"] = need(r"Haces: (.+?)\.$", tarde, "lo que haces").group(1)
    v["casa_reburra"] = need(r"Casa de (Veroblius): .*Reburra", vida, "casa de Reburra").group(1)
    v["sin_organizador"] = need(r"(En «Una vida» no hay organizador)", vida, "sin organizador").group(1) + "."
    return {"gestor": g, "vida": v}


# ------------------------------------------------------------------ plates
# --- the decision card (decision 0098; interfaz-decidir.md §4; docs/arte/tarjetas-unreal.md) ------------------------------
CARD_PENDING = None  # the rows are in LethesUi.cpp (ADR 0099, Antía): a piece without its row is an error again


def card_piece(name, w, h, body, draw, use, **kw):
    """A piece of the decision card: same as piece(), marked as not yet in the C++ tables (validar_unreal.py says it
    as an AVISO until Antía adds the rows; then CARD_PENDING goes to None)."""
    extra = dict(kw.pop("extra", None) or {})
    if CARD_PENDING:
        extra["pendiente_cpp"] = CARD_PENDING
    extra["tarjeta"] = True
    piece(name, w, h, body, draw, use, extra=extra, **kw)


def decision_cards():
    # 1) The frame of the card: the manager's glass, a little roomier, with an amber edge on top when it asks for
    #    something («tarjeta_marco») and without it when it only tells («tarjeta_marco_saber», 0078: what is grave).
    W = 112
    for name, ask in (("tarjeta_marco", True), ("tarjeta_marco_saber", False)):
        defs = blur("sh", 4) + ('<linearGradient id="g" x1="0" y1="0" x2="0" y2="1">'
                                '<stop offset="0" stop-color="#21180f" stop-opacity=".86"/>'
                                '<stop offset="1" stop-color="#110b07" stop-opacity=".90"/></linearGradient>'
                                f'<linearGradient id="a" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="{P["ambar"]}" stop-opacity="0"/>'
                                f'<stop offset=".14" stop-color="{P["ambar"]}"/><stop offset=".86" stop-color="{P["ambar"]}"/>'
                                f'<stop offset="1" stop-color="{P["ambar"]}" stop-opacity="0"/></linearGradient>')
        body = (f'<rect x="8" y="11" width="96" height="96" rx="8" fill="#000" opacity=".5" filter="url(#sh)"/>'
                f'<rect x="8" y="8" width="96" height="96" rx="8" fill="url(#g)"/>'
                f'<rect x="8.5" y="8.5" width="95" height="95" rx="7.5" fill="none" stroke="{LINE}" stroke-opacity=".32"/>'
                f'<rect x="13.5" y="13.5" width="85" height="85" rx="4" fill="none" stroke="{LINE}" stroke-opacity=".10"/>')
        if ask:
            body += '<rect x="10" y="8.6" width="92" height="2.4" rx="1.2" fill="url(#a)"/>'
        for cx in (13.5, 98.5):
            for cy in (13.5, 98.5):
                body += f'<circle cx="{cx}" cy="{cy}" r="5.8" fill="#140e09" opacity=".92"/>' + rosette(cx, cy, 5.2, LINE, .7, .6)
        card_piece(name, W, W, svg(W, W, body, defs), "caja",
                   ("Marco de la tarjeta que pide decidir (interfaz-decidir.md §4.1): cristal con filo ámbar arriba. "
                    if ask else "Marco de la tarjeta de «saber» (algo grave que no pide nada; 1 botón): sin filo. ")
                   + "Debajo, un BackgroundBlur de 10. Ancho fijo 560 (docs/arte/tarjetas-unreal.md §2).",
                   margin=(28, 28, 28, 28), padding=20, shadow=8, motif=[MOTIF_ROS])

    # 2) The option button: two lines (verb, consequence) in a rounded slab. Five states: normal, encima, pulsado,
    #    «haran» (what they will do if you do not decide: ocre edge and a rosette in the top-right corner, and still
    #    clickable) and apagado (cannot: faint edge; the why replaces the consequence).
    W, H = 160, 88
    opt = {"normal": (.38, LINE, .42, 1.1, ""), "encima": (.50, P["ambar"], .85, 1.4, "glow"),
           "pulsado": (.62, LINE, .50, 1.1, "inset"), "haran": (.42, P["ocre"], .95, 1.6, "mark"),
           "apagado": (.16, LINE, .16, 1.0, "")}
    for st, (fill, edge, eo, ew, extra) in opt.items():
        defs = blur("b", 2.2)
        body = ""
        if st not in ("pulsado", "apagado"):
            body += '<rect x="5" y="7" width="150" height="80" rx="10" fill="#000" opacity=".35" filter="url(#b)"/>'
        if extra == "glow":
            body += f'<rect x="2.4" y="2.4" width="155.2" height="83.2" rx="12.5" fill="none" stroke="{P["ambar"]}" stroke-width="1.6" opacity=".5"/>'
        body += f'<rect x="4" y="4" width="152" height="80" rx="10" fill="#120c08" fill-opacity="{fill}"/>'
        if st == "haran":
            body += f'<rect x="4" y="4" width="152" height="80" rx="10" fill="{P["ocre"]}" fill-opacity=".07"/>'
        body += (f'<rect x="{4 + ew / 2}" y="{4 + ew / 2}" width="{152 - ew}" height="{80 - ew}" rx="{10 - ew / 2}" fill="none" '
                 f'stroke="{edge}" stroke-opacity="{eo}" stroke-width="{ew}"/>')
        if extra == "inset":
            body += '<rect x="5" y="5" width="150" height="12" rx="6" fill="#000" opacity=".38" filter="url(#b)"/>'
        if extra == "mark":
            body += f'<circle cx="148" cy="12" r="5" fill="#140e09"/>' + rosette(148, 12, 4.4, P["ocre"], .8, 1)
        verb = {"apagado": "#8f826e", "encima": "#fffaf0"}.get(st, "#f6ecd8")
        then = {"apagado": P["texto_apagado"], "haran": "#e4d3b0"}.get(st, P["texto_suave"])
        card_piece(f"boton_opcion_{st}", W, H, svg(W, H, body, defs), "caja",
                   "Botón de opción de la tarjeta: verbo arriba (Alegreya Sans Medium 17) y consecuencia debajo (13,5; "
                   "hasta 2 líneas). «haran» es «lo que harán» si no decides (sigue pudiéndose pulsar; encima se ve "
                   "«encima»); «apagado» lleva el porqué en lugar de la consecuencia, en cursiva, con «ic_no_se_puede».",
                   margin=(18, 18, 18, 18), padding=14, shadow=4, states=st,
                   extra={"color_texto": verb if st != "encima" else "#f6ecd8", "color_consecuencia": then,
                          "estilo_consecuencia": "cursiva" if st == "apagado" else "normal",
                          "desplazar_texto": [0, 1] if st == "pulsado" else [0, 0]})

    # 3) The chips (fichas): icon + one word or number, in a pill. «encima» if the chip names a house, person or place
    #    (click: the camera goes there, D8); «aviso» when what it says is bad (escasez, sin huellas…).
    W, H = 64, 28
    for st, (fc, fo, ec, eo) in {"normal": ("#fff2dc", .08, P["ocre"], .45), "encima": ("#fff2dc", .15, P["ambar"], .90),
                                 "aviso": (P["brasa"], .14, P["brasa"], .85)}.items():
        body = (f'<rect x="1" y="1" width="62" height="26" rx="13" fill="{fc}" fill-opacity="{fo}"/>'
                f'<rect x="1.5" y="1.5" width="61" height="25" rx="12.5" fill="none" stroke="{ec}" stroke-opacity="{eo}"/>')
        card_piece(f"ficha_icono_{st}", W, H, svg(W, H, body), "caja",
                   "Ficha de la tarjeta (D5): icono de 18 a la izquierda y una palabra o un número (Alegreya Sans 14,5). "
                   "«encima» solo si lleva la cámara a algo (D8); «aviso» si lo que dice es malo.",
                   margin=(14, 13, 14, 13), padding=8, states=st,
                   extra={"color_texto": P["texto"], "color_icono": P["brasa"] if st == "aviso" else P["ocre"]})

    # 4) The queue: tabs at the left edge of the card (icon + title), and the small «1 de 2» of the header.
    W, H = 64, 40
    for st in ("normal", "encima", "para"):
        edge, eo = (P["ambar"], .7) if st == "encima" else (LINE, .2)
        body = (f'<path d="M10 1 H64 V39 H10 A9 9 0 0 1 1 30 V10 A9 9 0 0 1 10 1 Z" fill="#120c08" fill-opacity=".78"/>'
                f'<path d="M64 1.5 H10 A8.5 8.5 0 0 0 1.5 10 V30 A8.5 8.5 0 0 0 10 38.5 H64" fill="none" stroke="{edge}" stroke-opacity="{eo}"/>')
        if st == "para":
            body += f'<rect x="1" y="9" width="2.4" height="22" rx="1.2" fill="{P["brasa"]}"/>'
        card_piece(f"cola_pestana_{st}", W, H, svg(W, H, body), "caja",
                   "Pestaña de una tarjeta que espera (interfaz-decidir.md §4.4), pegada al borde izquierdo de la abierta: "
                   "icono de 18 y título (Alegreya Sans 14,5). «para»: la que para el tiempo (filo brasa); como mucho 3, "
                   "luego «y N más» en la misma pieza.", margin=(16, 12, 6, 12), padding=10, states=st,
                   extra={"color_texto": P["texto_suave"] if st == "normal" else P["texto"]})
    W, H = 48, 22
    body = (f'<rect x="1" y="1" width="46" height="20" rx="10" fill="{P["ocre"]}" fill-opacity=".14"/>'
            f'<rect x="1.5" y="1.5" width="45" height="19" rx="9.5" fill="none" stroke="{P["ocre"]}" stroke-opacity=".6"/>')
    card_piece("cola_paso", W, H, svg(W, H, body), "caja",
               "La cuenta de la cola en la cabecera de la tarjeta («1 de 2», «1 de 6 · asamblea de mañana»): Alegreya Sans "
               "Medium 11,5 en versalitas, ocre.", margin=(11, 10, 11, 10), padding=8, extra={"color_texto": P["ocre"]})

    # 5) «Lo que toca» (§7.2): a glass box under the bar with an ocre rule on the left, its «Cómo» button, and the halo
    #    that lights the button to press.
    W, H = 96, 64
    body = (f'<rect x="1" y="1" width="94" height="62" rx="8" fill="#120c08" fill-opacity=".74"/>'
            f'<rect x="1.5" y="1.5" width="93" height="61" rx="7.5" fill="none" stroke="{LINE}" stroke-opacity=".18"/>'
            f'<rect x="1" y="12" width="2.6" height="40" rx="1.3" fill="{P["ocre"]}" opacity=".9"/>')
    card_piece("toca_marco", W, H, svg(W, H, body), "caja",
               "Recuadro «Lo que toca» bajo la barra (hasta 3 filas: icono 20, texto 15 y «Cómo»). Ancho 420.",
               margin=(16, 16, 12, 16), padding=12)
    W, H = 64, 26
    for st, (fo, ec, eo) in {"normal": (.30, LINE, .40), "encima": (.45, P["ambar"], .9), "pulsado": (.6, P["ambar"], .6)}.items():
        body = (f'<rect x="1" y="1" width="62" height="24" rx="12" fill="#000" fill-opacity="{fo}"/>'
                f'<rect x="1.5" y="1.5" width="61" height="23" rx="11.5" fill="none" stroke="{ec}" stroke-opacity="{eo}" stroke-width="1.1"/>')
        if st == "pulsado":
            body += '<rect x="2" y="2" width="60" height="6" rx="3" fill="#000" opacity=".3"/>'
        card_piece(f"boton_como_{st}", W, H, svg(W, H, body), "caja",
                   "Botón «Cómo» de cada fila de «Lo que toca»: enciende «resalta_aro» sobre el botón que hay que pulsar.",
                   margin=(12, 11, 12, 11), padding=8, states=st,
                   extra={"color_texto": P["ambar"] if st == "encima" else P["texto"],
                          "desplazar_texto": [0, 1] if st == "pulsado" else [0, 0]})
    W = 96
    defs = blur("g", 4)
    body = (f'<rect x="16" y="16" width="64" height="64" rx="14" fill="none" stroke="{P["ambar"]}" stroke-width="5" opacity=".55" filter="url(#g)"/>'
            f'<rect x="16" y="16" width="64" height="64" rx="14" fill="none" stroke="{P["ambar"]}" stroke-width="2"/>')
    card_piece("resalta_aro", W, W, svg(W, W, body, defs), "borde",
               "Halo que enciende «Cómo» alrededor del botón que hay que pulsar (16 más grande por cada lado que el "
               "botón). Late: opacidad de 1 a 0,45 y vuelta en 1,2 s, hasta que se pulsa o pasan 8 s.",
               margin=(32, 32, 32, 32), shadow=16)

    # 6) «¿Por qué?» folded and open: the row lights on hover; open, the text of today in a darker well.
    W, H = 64, 30
    body = f'<rect x="1" y="1" width="62" height="28" rx="6" fill="{LINE}" fill-opacity=".07"/>'
    card_piece("porque_encima", W, H, svg(W, H, body), "caja",
               "Fila «¿Por qué? ▸» con el ratón encima (sin pieza en reposo). «ic_plegado» / «ic_abierto» a la izquierda.",
               margin=(8, 8, 8, 8), padding=6)
    W, H = 96, 64
    defs = blur("b", 2.4)
    body = (f'<rect x="1" y="1" width="94" height="62" rx="6" fill="#080504" fill-opacity=".55"/>'
            f'<rect x="2" y="2" width="92" height="8" rx="4" fill="#000" opacity=".35" filter="url(#b)"/>'
            f'<rect x="1.5" y="1.5" width="93" height="61" rx="5.5" fill="none" stroke="{LINE}" stroke-opacity=".10"/>')
    card_piece("porque_fondo", W, H, svg(W, H, body, defs), "caja",
               "El «¿por qué?» abierto: el texto de hoy de esa parada, tal cual (LethesUi::AddLines), en un pozo más "
               "oscuro bajo los botones; alto máximo 260 y se desplaza.", margin=(16, 16, 16, 16), padding=14)


CARD_ICONS = {
    # Cattle tracks (cloven hoofprints) along a trail: «the trail is clear».
    "ic-huellas": "".join(
        f'<g transform="translate({x} {y}) rotate(40)" fill="currentColor"><path d="M-1 -5.6 C-4.6 -5.6 -5.2 1 -4.4 4.2 '
        f'C-3.8 6 -1 6 -1 4 Z"/><path d="M1 -5.6 C4.6 -5.6 5.2 1 4.4 4.2 C3.8 6 1 6 1 4 Z"/></g>'
        for x, y in ((12, 37), (24.5, 24.5), (37, 12))),
    # The same prints, broken and faint, under slanting rain: «no tracks left».
    "ic-sin-huellas": "".join(
        f'<g transform="translate({x} {y}) rotate(40)" fill="none" stroke="currentColor" stroke-width="1.5" '
        f'stroke-dasharray="2 2.2" opacity=".7"><path d="M-1 -5.6 C-4.6 -5.6 -5.2 1 -4.4 4.2 C-3.8 6 -1 6 -1 4 Z"/>'
        f'<path d="M1 -5.6 C4.6 -5.6 5.2 1 4.4 4.2 C3.8 6 1 6 1 4 Z"/></g>'
        for x, y in ((12, 37), (24.5, 24.5), (37, 12)))
        + '<path d="M8 6 L4 15 M20 4 L16 13 M44 22 L40 31 M34 36 L30 45" fill="none" stroke="currentColor" '
          'stroke-width="2.4" stroke-linecap="round"/>',
    # Who leads: a figure in front with a staff, two behind.
    "ic-encabeza": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                    '<circle cx="14" cy="10.5" r="4.2"/><path d="M7.5 42 L9.5 19.5 H18.5 L20.5 42"/><path d="M23.5 5 V43"/>'
                    '<g opacity=".72" stroke-width="2.2"><circle cx="32" cy="16" r="3.2"/><path d="M28 42 L29.4 24 H34.6 L36 42"/>'
                    '<circle cx="41.5" cy="18.5" r="2.8"/><path d="M38.6 42 L39.6 26.5 H43.4 L44.4 42"/></g></g>'),
    # Rain: a cloud and long slanting strokes (ic-tiempo is the weather of the day, with short drops).
    "ic-lluvia": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                  '<path d="M12 24 C6 24 5 16 11 14.5 C11.5 7 21 4.5 25 10 C28 5.5 37 7 37 14 C43 14.5 43 24 37 24 Z"/>'
                  '<path d="M14 29 L9.5 43 M22 29 L17.5 43 M30 29 L25.5 43 M38 29 L33.5 43" stroke-width="2.2"/></g>'),
    # The time left: the sun low on the horizon and the dotted arc of the days it still has to go.
    "ic-plazo": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                 '<path d="M3 36 H45"/><path d="M29 36 A7 7 0 0 1 43 36"/>'
                 '<path d="M36 25.5 V22.5 M28.6 28.6 L26.5 26.5 M43.4 28.6 L45.5 26.5" stroke-width="2"/>'
                 '<path d="M5 36 C7 18 20 9 33 14" stroke-width="2" stroke-dasharray="1 4.6"/>'
                 '<path d="M5 41 H11" stroke-width="2"/></g>'),
    # Kin: two grown-ups and a child, joined by the line under them.
    "ic-parientes": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                     '<circle cx="11" cy="11" r="4"/><path d="M5 37 L6.8 18.5 H15.2 L17 37"/>'
                     '<circle cx="37" cy="11" r="4"/><path d="M31 37 L32.8 18.5 H41.2 L43 37"/>'
                     '<circle cx="24" cy="21" r="3"/><path d="M20.4 37 L21.6 27 H26.4 L27.6 37" stroke-width="2.2"/>'
                     '<path d="M11 41 V44 H37 V41" stroke-width="2"/></g>'),
    # For: a raised open hand (the vote foreseen in the assembly).
    "ic-a-favor": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                   '<path d="M19 25 V9 M24.2 24 V6 M29.4 25 V8 M34 27 V13"/>'
                   '<path d="M15 31 C12 27 9.5 24.5 11.5 22.5 C13 21 15 22.5 15 24.5"/>'
                   '<path d="M15 24.5 V36 C15 41 19 44 24.5 44 C30.5 44 34 40 34 34.5 V27"/></g>'),
    # A site for a hut: the dashed ring of the footprint and the marking stake.
    "ic-sitio": ('<g fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">'
                 '<ellipse cx="24" cy="34" rx="18" ry="7.5" stroke-dasharray="4 3.4"/>'
                 '<path d="M24 35 V9"/><path d="M24 9.5 L33 13 L24 16.5" stroke-width="2.2"/></g>'),
    # It cannot be done (the grey option, before its why).
    "ic-no-se-puede": ('<g fill="none" stroke="currentColor" stroke-width="2.8" stroke-linecap="round">'
                       '<circle cx="24" cy="24" r="16"/><path d="M12.7 35.3 L35.3 12.7"/></g>'),
    # «¿Por qué?» folded / open.
    "ic-plegado": ('<path d="M18 11 L31 24 L18 37" fill="none" stroke="currentColor" stroke-width="3.4" '
                   'stroke-linecap="round" stroke-linejoin="round"/>'),
    "ic-abierto": ('<path d="M11 18 L24 31 L37 18" fill="none" stroke="currentColor" stroke-width="3.4" '
                   'stroke-linecap="round" stroke-linejoin="round"/>'),
}
CARD_ICON_WHAT = {
    "ic-huellas": "tarjeta: rastro claro (huellas hendidas de vaca en fila)",
    "ic-sin-huellas": "tarjeta: sin huellas (las huellas rotas bajo la lluvia)",
    "ic-encabeza": "tarjeta: quien encabeza (delante, con la vara)",
    "ic-lluvia": "tarjeta: lluvia (nube y trazos largos; «ic_tiempo» es el tiempo del día en la barra)",
    "ic-plazo": "tarjeta: lo que queda (sol bajo y el arco de los días), «hasta noviembre», «caduca hoy»",
    "ic-parientes": "tarjeta: parientes (dos mayores y una criatura unidos por la raya)",
    "ic-a-favor": "tarjeta: a favor en la asamblea (mano alzada)",
    "ic-sitio": "tarjeta: sitio de cabaña (la huella punteada y la estaca)",
    "ic-no-se-puede": "tarjeta: no se puede (delante del porqué de un botón en gris)",
    "ic-plegado": "tarjeta: «¿Por qué?» plegado",
    "ic-abierto": "tarjeta: «¿Por qué?» abierto",
    "ic-herida": "tarjeta: heridos", "ic-vigia": "tarjeta: vigía de noche", "ic-concordia": "tarjeta: concordia",
}


def plates(galsim, scratch):
    from PIL import Image
    data = phrases(galsim, scratch)
    with open(os.path.join(scratch, "frases.json"), "w", encoding="utf-8") as fh:
        json.dump(data, fh, ensure_ascii=False, indent=1)
    # Backgrounds: the U1 preview without its caption (2400 x 1350 = 16:9) and the person view of year 1.
    prev = Image.open(os.path.join(ROOT, "docs", "capturas", "render", "previa-u1.jpg")).convert("RGB")
    prev.crop((0, 0, 2400, 1350)).save(os.path.join(scratch, "fondo-gestor.jpg"), quality=93)
    Image.open(os.path.join(ROOT, "docs", "maquetas", "menus", "persona-ano1.jpg")).convert("RGB").resize(
        (2400, 1350), Image.LANCZOS).save(os.path.join(scratch, "fondo-vida.jpg"), quality=93)
    sys.path.insert(0, HERE)
    import laminas  # noqa: E402
    out_dir = os.path.join(ROOT, "docs", "capturas", "interfaz")
    os.makedirs(out_dir, exist_ok=True)
    doc = json.load(open(os.path.join(OUT, "manifiesto.json"), encoding="utf-8"))
    jobs = []
    for name, html in laminas.build(doc, data, OUT, FONTS, scratch, ROOT).items():
        path = os.path.join(scratch, name + ".html")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(html)
        jobs.append({"html": path, "w": 1600, "scale": 1.5, "out": os.path.join(out_dir, name + ".png")})
    run_paint(jobs, scratch)
    for j in jobs:
        im = Image.open(j["out"]).convert("RGB")
        im.save(j["out"][:-4] + ".jpg", quality=90, optimize=True)
        os.remove(j["out"])
        print("lámina:", os.path.relpath(j["out"][:-4] + ".jpg", ROOT), im.size)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--laminas", action="store_true", help="también las láminas de pantalla y la hoja del kit")
    ap.add_argument("--galsim", default=os.path.join(ROOT, "build", "release", "sim", "galsim_texto"))
    ap.add_argument("--solo-laminas", action="store_true", help="no rehacer el kit, solo las láminas")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--tmp", default=None, help="carpeta de trabajo (por defecto, una temporal)")
    a = ap.parse_args()
    a.galsim = os.path.abspath(a.galsim)
    if a.comprobar:
        sys.exit(0 if check() else 1)
    import tempfile
    scratch = a.tmp or tempfile.mkdtemp(prefix="interfaz_kit_")
    os.makedirs(scratch, exist_ok=True)
    if not a.solo_laminas:
        build_all()
        write_sources()
        rasterise(scratch)
        if not check():
            sys.exit(1)
    if a.laminas or a.solo_laminas:
        plates(a.galsim, scratch)


if __name__ == "__main__":
    main()
