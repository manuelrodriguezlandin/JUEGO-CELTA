"""Mock-up of the new Crónica and of «what you see in the scene when it happens» (questions 65 a, 69 a, 72; 0100).

BEFORE is the real Crónica of today's Unreal: a frame of docs/capturas/video/partida-portatil.mp4 (portátil, semilla
42, 15-IV-300 a. C.), untouched. AFTER is the same events rebuilt with the pieces of game/Fuentes/Interfaz (same Kit
as laminas.py and decidir.py): days, icons, the theft as one entry that unfolds, the grave on top, filters and «Ir
allí». The four scene plates are crops of frames of that same video with figures and labels drawn ON TOP in SVG:
they are a mock-up, not a render. New phrases are listed [-> IRIA] in the caption.

  python3 tools/render/interfaz_kit/cronica.py
Writes docs/capturas/maqueta/cronica-eco.png (the sheet for the director). Needs ffmpeg, Pillow and Playwright.
"""
import argparse
import html
import json
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
from laminas import Kit, css  # noqa: E402

KIT_DIR = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
OUT = os.path.join(ROOT, "docs", "capturas", "maqueta")
VIDEO = os.path.join(ROOT, "docs", "capturas", "video", "partida-portatil.mp4")
W, H = 1600, 900
SHEET_W = 2400

# Frames of the video (seconds) and the crops (1280×720 frame coordinates) used as the scene.
FRAMES = {"cronica": 203, "aldea": 192, "manana": 185, "lena": 112}
CROPS = {  # name: (frame, box)
    "lena": ("lena", (540, 250, 1180, 610)),
    "asamblea": ("manana", (560, 50, 1200, 410)),
    "prestar": ("aldea", (400, 45, 1040, 405)),
    "robo": ("cronica", (600, 80, 1240, 440)),
}

IRIA = []  # every new phrase the player would read, for the caption


def esc(s):
    return html.escape(s, quote=False)


def new(s):
    IRIA.append(s)
    return s


# ------------------------------------------------------------------ frames
def frames(scratch):
    out = {}
    for name, t in FRAMES.items():
        path = os.path.join(scratch, f"f-{name}.png")
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-ss", str(t), "-i", VIDEO, "-frames:v", "1", path], check=True)
        out[name] = path
    # AFTER background: the same frame without the recording's subtitle («Lo que pasó, en la crónica.»), patched with
    # the strip of field just above it.
    im = Image.open(out["cronica"]).convert("RGB")
    src = im.crop((1060, 556, 1280, 626))
    mask = Image.new("L", src.size, 0)
    mask.paste(255, (10, 8, src.size[0], src.size[1] - 8))
    mask = mask.filter(ImageFilter.GaussianBlur(5))
    for yy in (616, 650):
        im.paste(src, (1060, yy), mask)
    p = os.path.join(scratch, "f-cronica-limpio.png")
    im.save(p)
    out["cronica_limpio"] = p
    for name, (src, box) in CROPS.items():
        c = Image.open(out[src]).convert("RGB").crop(box).resize((1280, 720), Image.LANCZOS)
        p = os.path.join(scratch, f"c-{name}.jpg")
        c.save(p, quality=94)
        out["c_" + name] = p
    return out


# ------------------------------------------------------------------ AFTER: the Crónica
IMPORTANT_STEPS = [
    ("13 · noche", "ic_sin_huellas", "Se la llevan sin que nadie lo oiga. Con la lluvia, no hay huellas."),
    ("14 · alba", "ic_encabeza", "Reburrus y Vecius salen tras ellos."),
    ("14 · tarde", "ic_lluvia", "Llegan tarde y vuelven sin la vaca."),
    ("desde el 14", "ic_vigia", "Alguien vela cada noche."),
]
# (days, icon, text, filters, yours): filters c = el castro, m = mi casa (Alluquius), v = vecinos; yours = ✦
DAYS = [
    ("26–29 mar", "ic_gente", "Catarro en cuatro: Vereus y Comea, con calentura; Burnus y Alluquius.", "cm", False),
    ("24–26 mar", "ic_castro", "Cuatro casas duermen ya en abrigo: Burnus, Boutius, Alluquius y Veroblius.", "cm", False),
    ("23 mar", "ic_tarea", "Vereus vuelve de cazar con poco. Cuenta: «Un roble grande caído junto al camino».", "cm", True),
    ("23 mar", "ic_tarea", "Reburrus vuelve de recoger: «Tierra hozada por los jabalíes bajo los robles».", "c", True),
    ("22 mar", "ic_comida", "Trueque: Boutius da una oveja a Veroblius por unos 20 kg de grano.", "c", False),
    ("21 mar", "ic_zona", "Zona de leña en el robledal de la vaguada.", "c", True),
    ("21 mar", "ic_prestigio", "Meta del año: techo para todas las casas.", "c", True),
    ("21 mar", "ic_castro", "Las nueve cabañas ya tienen sitio.", "c", True),
]


def go_button(k, x, y, hover=False, label=True):
    st = "filtro_encima" if hover else "filtro_normal"
    w = 82 if label else 32
    inner = k.icon("ic_ir", 0 if label else 2, 1, 18, "#ffc98a" if hover else "#e6b46e")
    if label:
        inner += '<div class="t" style="left:23px;top:0;font-size:13.5px;color:#f1e7d3">Ir allí</div>'
    return k.nine(st, x, y, w, 26, inner, pad=True)


def chip(k, x, y, text, n, active=False):
    st = "filtro_activo" if active else "filtro_normal"
    col = "#24170c" if active else "#f1e7d3"
    w = 30 + 7.6 * len(text) + 18
    inner = (f'<div class="t" style="left:4px;top:0;font-size:14.5px;font-weight:500;color:{col}">{esc(text)}</div>'
             f'<div class="t" style="right:2px;top:1px;font-size:12.5px;color:{"#432c17" if active else "#a8987f"}">{n}</div>')
    return k.nine(st, x, y, w, 28, inner, pad=True), w


def cronica_panel(k, x, y, w, h):
    iw = w - 36
    o = [k.icon("ic_cronica", 0, 1, 24, "#e6b46e"),
         '<div class="t big" style="left:34px;top:-2px;font-size:23px">Crónica</div>',
         '<div class="t sub" style="right:0;top:5px;color:#cbbb9e">primavera de 300 a. C.</div>']
    counts = {"Todo": 2 + len(DAYS), "Mi casa": 1 + sum("m" in d[3] for d in DAYS),
              "El castro": 1 + sum("c" in d[3] for d in DAYS), "Vecinos": 1}
    cx = 0
    for i, (t, n) in enumerate(counts.items()):
        html_c, cw = chip(k, cx, 38, t, n, active=(i == 0))
        o.append(html_c)
        cx += cw + 8
    o.append('<div class="t" style="right:0;top:44px;font-size:12.5px;color:#a8987f;font-style:italic">mi casa: la de Alluquius</div>')
    o.append(k.tile("sogueado_crema", 0, 78, iw, 10))
    # ---- lo importante
    yy = 98
    o.append('<div class="t lab" style="left:0;top:%dpx;color:#ffc98a">Lo importante · sigue arriba hasta que lo mires</div>' % yy)
    yy += 24
    box_h = 196
    inner = (k.img("aviso_aro_pide", 0, 0, 52, 52) + k.icon("ic_defensa", 13, 13, 26, "#ffc98a")
             + f'<div class="t say" style="left:64px;top:1px;font-size:20px;color:#f6ecd8">{esc(new("Se llevan la vaca de Vecius"))}</div>'
             + f'<div class="t" style="left:64px;top:29px;font-size:13.5px;color:#cbbb9e">13–14 de abril · {esc(new("acabado: sin la vaca"))}</div>'
             + k.icon("ic_abierto", iw - 44, 4, 18, "#e6b46e")
             + go_button(k, iw - 150, 2, hover=True))
    sy = 62
    inner += f'<div class="ab" style="left:25px;top:{sy - 4}px;width:2px;height:{len(IMPORTANT_STEPS) * 30 - 6}px;background:rgba(230,180,110,.45)"></div>'
    for when, ic, txt in IMPORTANT_STEPS:
        inner += (f'<div class="ab" style="left:21px;top:{sy + 4}px;width:10px;height:10px;border-radius:5px;background:#e6b46e"></div>'
                  f'<div class="t" style="left:40px;top:{sy}px;width:84px;font-size:12.5px;color:#e6b46e;font-family:Marcellus SC;letter-spacing:.04em">{esc(when)}</div>'
                  + k.icon(ic, 128, sy, 18, "#f1e7d3")
                  + f'<div class="t" style="left:154px;top:{sy - 1}px;font-size:15.5px;color:#f1e7d3">{esc(new(txt))}</div>')
        sy += 30
    o.append(k.nine("cristal_simple", 0, yy, iw, box_h - 16, inner, pad=True))
    yy += box_h - 2
    inner = (k.img("aviso_aro", 4, 0, 44, 44) + k.icon("ic_comida", 15, 11, 22, "#f1e7d3")
             + f'<div class="t say" style="left:64px;top:0;font-size:18px;color:#f6ecd8">{esc(new("Los de Boutius racionan"))}</div>'
             + f'<div class="t" style="left:64px;top:25px;font-size:13.5px;color:#cbbb9e">14 de abril · {esc(new("y tiran de la bellota, por si no llegan a la siega"))}</div>'
             + k.icon("ic_plegado", iw - 44, 4, 18, "#e6b46e")
             + go_button(k, iw - 150, 2))
    o.append(k.nine("cristal_simple", 0, yy, iw, 48, inner, pad=True))
    yy += 72
    # ---- día a día
    o.append(k.tile("sogueado_crema", 0, yy, iw, 10))
    yy += 18
    o.append(f'<div class="t lab" style="left:0;top:{yy}px">Día a día</div>')
    o.append(k.icon("ic_tarea", iw - 124, yy - 1, 15, "#ffc98a")
             + f'<div class="t" style="right:0;top:{yy - 2}px;font-size:13px;color:#ffc98a">{esc(new("lo que pediste tú"))}</div>')
    yy += 26
    line_x = 96
    top_line = yy
    last_day = None
    for days, ic, txt, filt, yours in DAYS:
        two = len(txt) > 84
        if days != last_day:
            if last_day is not None:
                yy += 6
            o.append(f'<div class="t" style="left:0;top:{yy + 1}px;width:84px;font-family:Marcellus SC;font-size:14px;'
                     f'letter-spacing:.04em;color:#e6b46e">{esc(days)}</div>')
            o.append(f'<div class="ab" style="left:{line_x - 4}px;top:{yy + 6}px;width:10px;height:10px;border-radius:5px;background:#e6b46e"></div>')
            last_day = days
        col = "#ffd9a6" if yours else "#efe3cc"
        o.append(k.icon(ic, line_x + 18, yy + 1, 18, "#ffc98a" if yours else "#cbbb9e"))
        o.append(f'<div class="ab" style="left:{line_x + 46}px;top:{yy}px;width:{iw - line_x - 46 - 46}px;font-size:15.5px;'
                 f'line-height:20px;color:{col}">{esc(new(txt))}{" <span style=\"color:#ffc98a\">✦</span>" if yours else ""}</div>')
        o.append(go_button(k, iw - 34, yy - 2, label=False))
        yy += 46 if two else 28
    o.append(f'<div class="ab" style="left:{line_x}px;top:{top_line + 8}px;width:2px;height:{yy - top_line - 8}px;background:rgba(230,180,110,.35)"></div>')
    o.append(f'<div class="ab" style="left:0;top:{yy - 30}px;width:{iw}px;height:40px;background:linear-gradient(rgba(22,15,10,0),rgba(22,15,10,.95))"></div>')
    o.append(f'<div class="t" style="left:{line_x + 46}px;top:{yy + 4}px;font-size:13.5px;color:#a8987f;font-style:italic">'
             f'más abajo: el 20 de marzo, la salida de Alto do Castro</div>')
    return k.nine("panel_cristal", x, y, w, h, "".join(o), pad=True)


def after_stage(k, fr):
    bg = f'<img class="ab" src="file://{fr["cronica_limpio"]}" style="left:0;top:0;width:{W}px;height:{H}px">'
    panel = (f'<div class="ab" style="left:30px;top:84px;width:730px;height:748px;background:rgba(20,14,9,.86)"></div>'
             + cronica_panel(k, 24, 78, 742, 760))
    # «Ir allí» hovered on the theft: the place lights up in the scene (an example hut: the real one comes from the core)
    ring = (k.nine("resalta_aro", 842, 166, 150, 150)
            + k.nine("cristal_simple", 1004, 206, 238, 56,
                     '<div class="t lab" style="left:0;top:0;color:#ffc98a">Ir allí · la cámara va</div>'
                     f'<div class="t say" style="left:0;top:18px;font-size:17px;color:#f6ecd8">{esc(new("El cercado de Vecius"))}</div>', pad=True))
    return bg + panel + ring


def before_stage(k, fr):
    bg = f'<img class="ab" src="file://{fr["cronica"]}" style="left:0;top:0;width:{W}px;height:{H}px">'
    tags = ["unas <b>20</b> líneas en una sola lista, sin separar los días",
            "la fecha entera repetida en cada línea",
            "números de prueba a la vista: Reburrus <b>[7]</b>, Alluquius <b>[119]</b>, «zona 1»",
            "el robo, junto pero al revés: lo último arriba",
            "lo grave (el robo, la comida de Boutius) igual que «duermen en un abrigo»",
            "nada que pulsar salvo «Cerrar»: ni ir allí, ni filtrar, ni plegar"]
    box = (f'<div class="ab" style="left:1010px;top:330px;width:560px;padding:14px 16px;background:rgba(122,44,14,.92);'
           f'border:1px solid #e0742c;border-radius:6px;font-size:16px;line-height:1.38;color:#fbf4e6">'
           f'<div class="cap" style="font-size:13px;color:#ffc98a;margin-bottom:6px">Lo que se ve en esta pantalla</div>'
           + "<br>".join("· " + t for t in tags) + "</div>")
    return bg + box


# ------------------------------------------------------------------ the scene plates: figures drawn on top
WOOL = ["#6b5a45", "#7a6a50", "#5b4c3c", "#8a7556", "#4f4a40", "#75604a", "#665d4c", "#836b4b"]
HAIR = ["#2b1d12", "#3a2616", "#1f160e", "#4a3220"]


def person(x, y, h, i=0, load=None, face=1, walk=True, sit=False):
    """A small figure seen from above-oblique, feet at (x, y). load: haz, cesto, palo, hacha, None."""
    tunic = WOOL[i % len(WOOL)]
    hair = HAIR[i % len(HAIR)]
    s = h / 40.0
    o = [f'<g transform="translate({x:.1f},{y:.1f}) scale({face * s:.3f},{s:.3f})">',
         '<ellipse cx="4" cy="0" rx="12" ry="3.6" fill="#000" opacity=".32"/>']
    if sit:
        o.append(f'<path d="M-7,-2 Q-8,-14 -5,-20 L5,-20 Q8,-14 8,-2 Z" fill="{tunic}"/>')
        o.append(f'<circle cx="0" cy="-24" r="3.6" fill="#b48c6c"/><path d="M-3.8,-25 Q0,-30 3.8,-25 L3.6,-23 Q0,-27 -3.6,-23Z" fill="{hair}"/>')
        o.append("</g>")
        return "".join(o)
    if walk:
        o.append('<path d="M-1,-16 L-5,0 M1,-16 L5,-0.5" stroke="#3b2d20" stroke-width="2.6" stroke-linecap="round"/>')
    else:
        o.append('<path d="M-1.4,-16 L-2,0 M1.4,-16 L2,0" stroke="#3b2d20" stroke-width="2.6" stroke-linecap="round"/>')
    if load == "haz":
        o.append('<g transform="rotate(-62 -3 -27)"><rect x="-21" y="-32" width="38" height="10" rx="2.5" fill="#6e4f31" stroke="#3c2a17" stroke-width="1"/>'
                 '<path d="M-21,-29 h38 M-21,-25.5 h38" stroke="#4a331d" stroke-width=".9"/>'
                 '<circle cx="17" cy="-27" r="5" fill="#c9a57a" stroke="#6e4f31" stroke-width="1"/></g>')
    # tunic and cloak (light from the left: the right side darker)
    o.append(f'<path d="M-5.5,-31 Q-7,-22 -6.5,-14 L6.5,-14 Q7,-22 5.5,-31 Q0,-33 -5.5,-31 Z" fill="{tunic}"/>')
    o.append('<path d="M1,-32 Q6,-30 6.5,-14 L2,-14 Z" fill="#000" opacity=".22"/>')
    o.append('<path d="M-6.5,-14 L6.5,-14" stroke="#2f2418" stroke-width="1.4"/>')
    if load == "cesto":  # on the back, over the tunic
        o.append('<path d="M-14,-41 L-3,-39.5 L-4.5,-17 L-12.5,-18.5 Z" fill="#b08d58" stroke="#5e4526" stroke-width="1"/>'
                 '<path d="M-13.6,-35 L-3.4,-33.6 M-13.2,-29 L-3.8,-27.8 M-12.8,-23 L-4.2,-22" stroke="#7a5c33" stroke-width="1"/>'
                 '<ellipse cx="-8.5" cy="-40.4" rx="5.8" ry="2" fill="#e2cf98"/>')
    if load in ("palo", "hacha"):
        o.append('<path d="M6,-27 L9,-17" stroke="#5a4634" stroke-width="2.2" stroke-linecap="round"/>')
        if load == "palo":
            o.append('<path d="M10.5,-46 L9,4" stroke="#7a5a38" stroke-width="1.6" stroke-linecap="round"/>')
        else:
            o.append('<path d="M9,-16 L14,-30" stroke="#7a5a38" stroke-width="1.6"/><path d="M12,-31 l5,1 l-1,4 z" fill="#8a8f92"/>')
    else:
        o.append('<path d="M-5,-29 L-7,-18 M5,-29 L7,-18" stroke="#5a4634" stroke-width="2.2" stroke-linecap="round"/>')
    o.append(f'<circle cx="0" cy="-35.5" r="3.8" fill="#b48c6c"/>'
             f'<path d="M-4,-36 Q-3.5,-41 0.5,-40.5 Q4.5,-40 4,-35.5 L4.4,-31 L2.5,-33 L2.6,-36.5 Q0,-38.4 -2.8,-36 Z" fill="{hair}"/>')
    o.append("</g>")
    return "".join(o)


def path_line(points, dash=True, col="#fbe7c3"):
    d = "M" + " L".join(f"{a:.0f},{b:.0f}" for a, b in points)
    da = 'stroke-dasharray="2 9"' if dash else ""
    return (f'<path d="{d}" fill="none" stroke="#000" stroke-opacity=".35" stroke-width="5.5" stroke-linecap="round" {da}/>'
            f'<path d="{d}" fill="none" stroke="{col}" stroke-width="3" stroke-linecap="round" {da}/>')


def arrow(x, y, ang, col="#fbe7c3"):
    return (f'<g transform="translate({x},{y}) rotate({ang})"><path d="M0,0 L-16,-8 L-12,0 L-16,8 Z" fill="{col}" '
            f'stroke="#000" stroke-opacity=".35" stroke-width="1.5"/></g>')


def woodpile(x, y, n):
    """Split oak, seen from the end: n rows of log ends (what the far leñera lacks today)."""
    o = [f'<g transform="translate({x},{y})"><ellipse cx="22" cy="2" rx="34" ry="6" fill="#000" opacity=".3"/>']
    for r in range(n):
        for c in range(6 - (r % 2)):
            cx = c * 8 + (4 if r % 2 else 0)
            o.append(f'<circle cx="{cx}" cy="{-r * 7}" r="4.2" fill="#c9a57a" stroke="#6e4f31" stroke-width="1.4"/>')
    o.append("</g>")
    return "".join(o)


def label(x, y, text, tx, ty, width=280, small=None, warn=False):
    """A callout: leader line from (x, y) in the scene to a tag at (tx, ty). Coordinates in the 1280×720 crop."""
    col = "#ff9d7a" if warn else "#ffc98a"
    line = (f'<line x1="{x}" y1="{y}" x2="{tx}" y2="{ty + 14}" stroke="#000" stroke-opacity=".5" stroke-width="3"/>'
            f'<line x1="{x}" y1="{y}" x2="{tx}" y2="{ty + 14}" stroke="{col}" stroke-width="1.4"/>'
            f'<circle cx="{x}" cy="{y}" r="3.5" fill="{col}"/>')
    tag = (f'<div class="ab" style="left:{tx}px;top:{ty}px;width:{width}px;padding:6px 10px;background:rgba(22,15,10,.86);'
           f'border-left:3px solid {col};font-size:15.5px;line-height:1.25;color:#f6ecd8">{esc(text)}'
           + (f'<div style="font-size:12.5px;color:#cbbb9e;margin-top:2px">{esc(small)}</div>' if small else "") + "</div>")
    return line, tag


def scene_cell(k, title, img, svg, tags, why, column, grade=None, inset="", why_real=False):
    """One plate: 1280×720 frame crop + drawing, and a 320 px column with what's needed in art and its cost."""
    filt = f"filter:{grade};" if grade else ""
    o = [f'<div class="ab" style="left:0;top:0;width:1280px;height:720px;overflow:hidden">'
         f'<img class="ab" src="file://{img}" style="left:0;top:0;width:1280px;height:720px;{filt}">']
    if grade:
        o.append('<div class="ab" style="left:0;top:0;width:1280px;height:720px;background:linear-gradient(100deg,'
                 'rgba(255,150,70,.55),rgba(255,170,110,.18) 45%,rgba(40,55,110,.45));mix-blend-mode:overlay"></div>')
    o.append(f'<svg class="ab" style="left:0;top:0" width="1280" height="720" viewBox="0 0 1280 720">{svg}</svg>')
    o.append("".join(tags))
    o.append(inset)
    o.append('<div class="ab" style="left:14px;top:12px;padding:3px 9px;background:rgba(0,0,0,.55);font-size:12.5px;'
             'letter-spacing:.08em;color:#fbe7c3">MAQUETA · figuras dibujadas encima de un fotograma de Unreal</div>')
    if why:
        o.append(f'<div class="ab" style="left:300px;top:664px;width:680px;padding:5px 12px;background:rgba(22,15,10,.72);'
                 f'border-radius:4px;font-size:14px;color:#cbbb9e;text-align:center">'
                 f'<span style="color:#a8987f;font-style:italic">en segundo plano, la línea del porqué: </span>{esc(why if why_real else new(why))}</div>')
    o.append("</div>")
    col = [f'<div class="ab" style="left:1280px;top:0;width:320px;height:720px;background:#1a120c;border-left:2px solid #3a2a1a;'
           f'padding:16px 18px;box-sizing:border-box;font-size:14px;line-height:1.36;color:#e9ddc6">'
           f'<div class="cap" style="font-size:18px;color:#f6ecd8;margin-bottom:10px">{esc(title)}</div>']
    for head, body in column:
        col.append(f'<div class="cap" style="font-size:12px;color:#ffc98a;margin:9px 0 3px">{esc(head)}</div><div>{body}</div>')
    col.append("</div>")
    return f'<div style="position:relative;width:1600px;height:720px">{"".join(o)}{"".join(col)}</div>'


def plate_lena(k, fr):
    svg = [path_line([(1270, 70), (1120, 150), (930, 250), (760, 360), (600, 470), (480, 560)]), arrow(486, 556, 142)]
    svg.append(person(1150, 150, 34, 0, load="hacha", face=1))
    svg.append(person(1188, 128, 34, 3, load=None, face=1))
    svg.append(person(840, 318, 36, 1, load="haz", face=-1))
    svg.append(person(790, 345, 36, 5, load="haz", face=-1))
    svg.append(person(520, 548, 38, 2, load="haz", face=-1, walk=False))
    svg.append(woodpile(150, 470, 5))
    l1, t1 = label(1166, 118, "Van al robledal con el hacha", 900, 40, 250)
    l2, t2 = label(815, 300, "Vuelven a la velada con el haz a la espalda", 840, 400, 300)
    l3, t3 = label(400, 590, "Los montones ya crecen por escalones (SM_Lena E1–E5)", 560, 548, 360,
                   small="de lejos se leen cajas: faltan las testas de la leña")
    l4, t4 = label(172, 440, "Así: testas claras, que se cuenten de lejos", 40, 350, 240, warn=True)
    svg += [l1, l2, l3, l4]
    column = [
        ("Qué se ve", "La gente sale al robledal de la zona que marcaste, corta y vuelve con el haz; la leñera de la casa sube un escalón."),
        ("Ya hay", "Gestos <i>cortar_lena</i> (hacha) y <i>acarrear</i>; la leñera <i>SM_Lena</i> en 5 escalones que sigue al núcleo; la gente ya va a la zona en su franja."),
        ("Falta en arte", "El haz de leña a la espalda (<i>SM_Haz_Lena</i>, 3 LOD, propio) para la vuelta; testas claras en el material de la leñera para que se lea a 60 m."),
        ("Coste", "<b>Arte: 0,5 día</b> en la nube + media sesión de portátil.<br>Antía: la vuelta cargada en la velada (su punto 4.1, ya pedido), unas horas."),
        ("[→ Iria]", "¿Haz atado con vencejo de mimbre o con cuerda? ¿Roble o lo que dé el monte (abedul, aliso)?")]
    return scene_cell(k, "Zona de leña", fr["c_lena"], "".join(svg), [t1, t2, t3, t4],
                      "La leña del robledal de la vaguada ya llega a las casas.", column)


def plate_asamblea(k, fr):
    import math
    svg = []
    cx, cy, rx, ry = 452, 480, 80, 28
    ring = []
    for i in range(9):  # the heads of the nine houses
        a = math.pi * 2 * i / 9 + 0.3
        ring.append((cx + rx * math.cos(a), cy + ry * math.sin(a), i))
    for i in range(10):  # the others, standing behind
        a = math.pi * 2 * i / 10 + 0.05
        ring.append((cx + (rx + 30) * math.cos(a), cy + (ry + 14) * math.sin(a), i + 9))
    for x, y, i in sorted(ring, key=lambda p: p[1]):
        face = 1 if x < cx else -1
        svg.append(person(x, y, 31 if i < 9 else 30, i, walk=False, face=face))
    svg.append(person(cx + 6, cy - 2, 32, 4, walk=False))  # the one who speaks, a step inside
    l1, t1 = label(cx + 6, cy - 34, "Habla quien lleva la propuesta, un paso dentro", 560, 250, 290)
    l2, t2 = label(cx - 50, cy + 8, "Las cabezas de las nueve casas, en corro", 90, 600, 280)
    l3, t3 = label(cx + 86, cy + 30, "Los demás, de pie alrededor", 640, 610, 230)
    svg += [l1, l2, l3]
    column = [
        ("Qué se ve", "El día de la asamblea, la mañana en la croa: las casas en corro, quien propone en medio; al acabar, cada uno vuelve a lo suyo."),
        ("Ya hay", "La actividad <i>reunirse</i> con el gesto <i>estar</i> («de pie en la croa», gestos.json)."),
        ("Falta en arte", "La disposición en corro (sitio por casa, la cabeza delante) y dos gestos propios: hablar con las manos y escuchar con el peso en una pierna."),
        ("Coste", "<b>Arte: 1 día</b> en la nube + 1 sesión de portátil.<br>Antía: llevar a todos a la croa en esa franja y el turno de quien habla, 1 día."),
        ("[→ Iria]", "¿Sentados en piedras o de pie? ¿Mujeres en el corro (casas que encabeza una viuda, 0030)? Aquí, en el llano por enseñarlo; en el juego, la croa de lugares_terreno.json.")]
    return scene_cell(k, "La asamblea reunida", fr["c_asamblea"], "".join(svg), [t1, t2, t3],
                      "Mañana de asamblea: las casas votan la meta del año.", column)


def plate_prestar(k, fr):
    pts = [(640, 398), (530, 462), (440, 474), (330, 446), (262, 392)]
    svg = [path_line(pts), arrow(266, 397, 230)]
    svg.append(person(505, 478, 38, 0, load="cesto", face=-1))
    svg.append(person(455, 488, 36, 6, load="cesto", face=-1))
    l1, t1 = label(650, 300, "La casa de Burnus", 800, 150, 230, small="ejemplo: en el juego, la de verdad")
    l2, t2 = label(232, 345, "La casa de Camalus", 40, 190, 200)
    l3, t3 = label(480, 440, "Dos de la casa de Burnus llevan el grano en cestos", 700, 520, 300,
                   small="unos 60 kg: dos o tres viajes, a la velada")
    svg += [l1, l2, l3]
    column = [
        ("Qué se ve", "A la velada del día del préstamo, una o dos personas de la casa que presta llevan el grano en cestos a la otra casa (y la deuda, en su ficha)."),
        ("Ya hay", "El gesto <i>acarrear</i> con <i>SM_Cesto_Espalda</i>; el suceso del préstamo (90) dice quién, a quién y cuánto."),
        ("Falta en arte", "Una variante del cesto lleno (grano asomando, tapado con un paño)."),
        ("Coste", "<b>Arte: 0,25 día</b> + media sesión de portátil.<br>Antía: del suceso 90 al viaje de casa a casa en la velada siguiente, solo presentación (el núcleo no cambia): 1–2 días."),
        ("[→ Iria]", "¿El grano en cesto, en saco de piel o en vasija? Quién lo lleva (la casa que presta o la que recibe) es reconstrucción.")]
    return scene_cell(k, "Lo prestado, de casa a casa", fr["c_prestar"], "".join(svg), [t1, t2, t3],
                      "5 de abril: la casa de Burnus presta unos 60 kg de grano a la de Camalus, porque se lo pediste.", column, why_real=True)


def plate_robo(k, fr):
    pts = [(470, 330), (600, 390), (760, 380), (930, 300), (1100, 200), (1250, 130)]
    svg = [path_line(pts), arrow(1244, 133, -32)]
    svg.append(person(735, 384, 36, 4, load="palo", face=1))
    svg.append(person(690, 392, 35, 1, load="palo", face=1))
    l1, t1 = label(712, 352, "Al alba salen Reburrus y Vecius, con palos", 560, 230, 300)
    l2, t2 = label(1180, 160, "hacia donde fue el ganado (si hay rastro)", 930, 400, 290)
    # the return, in the afternoon: a small second frame
    inset_svg = (path_line([(1250, 130), (1100, 200), (930, 300), (760, 380), (600, 390), (470, 330)], col="#ffd9a6")
                 + person(560, 384, 36, 4, load="palo", face=-1) + person(600, 392, 35, 1, load="palo", face=-1))
    inset = (f'<div class="ab" style="left:30px;top:424px;width:400px;height:225px;overflow:hidden;border:2px solid #e6b46e;'
             f'box-shadow:0 4px 14px rgba(0,0,0,.6)"><img class="ab" src="file://{fr["c_robo"]}" style="left:0;top:0;width:400px;height:225px;'
             f'filter:brightness(.92) saturate(.9) sepia(.18)">'
             f'<svg class="ab" style="left:0;top:0" width="400" height="225" viewBox="0 0 1280 720">{inset_svg}</svg>'
             f'<div class="ab" style="left:0;right:0;bottom:0;padding:4px 10px;background:rgba(22,15,10,.85);font-size:14.5px;color:#f6ecd8">'
             f'{esc("Por la tarde vuelven por el mismo camino, sin la vaca.")}</div></div>')
    svg += [l1, l2]
    column = [
        ("Qué se ve", "Tras «Robo de esta noche», al alba la partida sale de la casa robada hacia el rumbo del rastro y vuelve por la tarde, con o sin el ganado. El encuentro no se enseña."),
        ("Ya hay", "La actividad <i>perseguir</i> en <i>fuera</i> (gesto <i>estar</i>); <i>SM_Herr_Palo</i> y <i>SM_Herr_Lanza</i>; la luz del alba la da ALethesSky por la hora."),
        ("Falta en arte", "Un gesto de andar deprisa en fila con el palo. La pelea, no: sin escena de choque hecha, mejor no enseñarla (mal hecha miente)."),
        ("Coste", "<b>Arte: 0,5 día</b> en la nube + media sesión de portátil.<br>Antía: la ruta por el rumbo del caso y la hora de la vuelta, 1 día."),
        ("[→ Iria]", "¿Palo, lanza o jabalina para ir tras unos ladrones de ganado? El robo de ganado es reconstrucción por analogía (Iria, 70).")]
    return scene_cell(k, "La partida del robo", fr["c_robo"], "".join(svg), [t1, t2],
                      "14 de abril: Reburrus salió tras ellos con Vecius. Llegaron tarde.", column, why_real=True,
                      grade="brightness(.78) saturate(.85) sepia(.22) contrast(1.1)", inset=inset)


# ------------------------------------------------------------------ the sheet
def sheet(k, fr):
    style = css(FONTS).replace(f"width:{W}px;font-family", f"width:{2 * W}px;font-family")
    head = ("<div style='display:flex;height:58px;background:#1d140d;border-bottom:1px solid #3a2a1a'>"
            "<div class='cap' style='width:1600px;padding:16px 30px;box-sizing:border-box;font-size:22px;color:#ff8f75'>Antes · la Crónica de hoy en Unreal (fotograma del vídeo)</div>"
            "<div class='cap' style='width:1600px;padding:16px 30px;box-sizing:border-box;font-size:22px;color:#9fd27f;border-left:2px solid #3a2a1a'>Después · la Crónica nueva, con los mismos sucesos</div></div>")
    row1 = (f"<div style='display:flex'><div id='stage' style='display:inline-block'>{before_stage(k, fr)}</div>"
            f"<div style='width:2px;background:#3a2a1a'></div><div id='stage' style='display:inline-block'>{after_stage(k, fr)}</div></div>")
    plates = [plate_lena(k, fr), plate_asamblea(k, fr), plate_prestar(k, fr), plate_robo(k, fr)]
    sec = ("<div class='pie' style='font-size:20px;padding:18px 34px'><h3 style='font-size:30px'>Lo que se ve en la escena cuando pasa (69 a)</h3>"
           "<p>Cuatro cosas que decides o que pasan, dibujadas sobre fotogramas del mismo vídeo. A la derecha de cada una: lo que ya hay, "
           "lo que falta en arte y cuánto cuesta. La línea del porqué (69 b) va abajo, pequeña y en segundo plano.</p></div>")
    grid = (f"<div style='display:flex;flex-wrap:wrap;width:3200px;background:#3a2a1a;gap:0'>"
            + "".join(f"<div style='width:1600px;height:720px;border:1px solid #3a2a1a;box-sizing:border-box;overflow:hidden'>{p}</div>" for p in plates)
            + "</div>")
    iria = " · ".join(f"«{esc(s)}»" for s in dict.fromkeys(IRIA))
    cap = [
        "<b>ANTES</b>: el fotograma 3:23 de partida-portatil.mp4 (portátil, semilla 42, 15 de abril de 300 a. C.), sin tocar: la Crónica que vio el director. "
        "Cada línea es la de Novedades del texto (news_text.cpp), una tras otra.",
        "<b>DESPUÉS</b>: los mismos sucesos con el kit de la interfaz (panel_cristal, cristal_simple, filtro_*, aviso_aro*, resalta_aro, iconos ic_*). "
        "Arriba <b>lo importante</b> (decisión 72: lo grave, cada unos 20 minutos de reloj, se queda arriba hasta que lo miras): el robo como una sola entrada "
        "que se despliega (la historia de join_stories, en orden: noche, alba, tarde) y la comida de Boutius plegada. Debajo, <b>día a día</b> con la raya del "
        "tiempo; lo repetido se junta («catarro en cuatro», «cuatro casas duermen ya en abrigo»), sin números de prueba. ✦ marca lo que salió de lo que "
        "pediste tú. Cada entrada lleva <b>Ir allí</b>: la cámara va a la casa, la persona o el sitio (el texto ya da el sujeto de cada línea: "
        "galsim_line.who y GALSIM_LINE_HOUSE); en la escena, el aro del kit sobre el sitio (aquí una cabaña cualquiera: la de verdad sale del núcleo). "
        "Filtros: todo, mi casa (en El común, la de quien llevas o sigues), el castro y los vecinos. Las 5 novedades cortas de la pantalla (65 a) no cambian: "
        "esto es lo que se abre con un clic.",
        "<b>COSTE</b>: Crónica, arte 0,5 día (la raya del tiempo, la entrada plegable; lo demás son piezas que ya están) y Antía 2–3 días (juntar por días y "
        "por tipo desde los bloques de news_info, la historia plegable e Ir allí). Escena: leña 0,5 día, asamblea 1, préstamo 0,25 y robo 0,5 → "
        "<b>arte unos 2,25 días de nube y 2–3 sesiones de portátil</b>; Antía, unos 4 días para que la gente haga esos viajes en su franja. "
        "Sin compras: todo propio o ya en el repositorio.",
        "<b>QUÉ NO ES</b>: las figuras de las escenas están dibujadas en SVG encima del fotograma (no es render ni Unreal); la luz del alba del robo, "
        "pintada; las casas señaladas son de ejemplo. Las cifras son las del texto real (60 kg, 20 kg); ninguna inventada.",
        "<b>FRASES NUEVAS [→ IRIA]</b> (lo que leería el jugador; las líneas del porqué del préstamo y del robo son el texto de hoy, recortado; los rótulos de las escenas son notas de la maqueta, y lo que se ve en ellas lleva su pregunta en la columna «[→ Iria]»): " + iria,
    ]
    body = "".join(f"<p>{c}</p>" for c in cap)
    title = ("<div class='pie' style='font-size:20px'><h3 style='font-size:34px'>La Crónica nueva y lo que se ve cuando pasa · maqueta (preguntas 65 a, 69 a y 72; 0100)</h3>"
             "<p>Lo que pidió el director: «la crónica se ve muy fea; las decisiones que tomas, ¿realmente pasan? ¿Las podríamos ver?». Arriba, la Crónica de hoy y la nueva; "
             "abajo, cuatro cosas que ya pasan en el núcleo y cómo se verían en la escena.</p></div>")
    return (f"<!doctype html><html><head><meta charset='utf-8'><style>{style}</style></head><body>{title}{head}{row1}{sec}{grid}"
            f"<div class='pie' style='font-size:17px'>{body}</div></body></html>")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tmp", default=None)
    a = ap.parse_args()
    scratch = a.tmp or tempfile.mkdtemp(prefix="cronica-")
    os.makedirs(scratch, exist_ok=True)
    k = Kit(json.load(open(os.path.join(KIT_DIR, "manifiesto.json"), encoding="utf-8")), KIT_DIR)
    fr = frames(scratch)
    page = os.path.join(scratch, "cronica.html")
    with open(page, "w", encoding="utf-8") as fh:
        fh.write(sheet(k, fr))
    big = os.path.join(scratch, "cronica-grande.png")
    jobs = os.path.join(scratch, "t.json")
    json.dump([{"html": page, "out": big, "w": 2 * W + 2, "scale": 1}], open(jobs, "w"))
    env = dict(os.environ, NODE_PATH=subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip())
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), jobs], check=True, env=env)
    im = Image.open(big).convert("RGB")
    im = im.resize((SHEET_W, round(im.height * SHEET_W / im.width)), Image.LANCZOS)
    out = os.path.join(OUT, "cronica-eco.png")
    im.save(out, optimize=True)
    print(out, im.size, f"{os.path.getsize(out) / 1e6:.1f} MB", f"{len(dict.fromkeys(IRIA))} frases [-> IRIA]")


if __name__ == "__main__":
    main()
