"""Before/after mock-ups of «decidir con tarjetas» (docs/diseno/interfaz-decidir.md, questions 64-67).

BEFORE is the real text: galsim_texto run with </dev/null and a timeout (the day 0, the theft stop of robo.txt and
the eve of the summer assembly with Aetura's arrival of llegada.txt), painted as today's Unreal panel paints it.
AFTER is the card of Roi's design, built only with the pieces of game/Fuentes/Interfaz (same Kit as laminas.py).
The short card words are new (marked [-> IRIA] in the caption); the script checks Roi's caps (<= 60 visible words
per card, title <= 5 words, 2-4 buttons, verb <= 3 words, consequence <= 8) and fails if one is broken.

  python3 tools/render/interfaz_kit/decidir.py --galsim build/xoan/sim/galsim_texto
Writes docs/capturas/maqueta/decidir-{dia0,robo,llegada}.png and decidir-lamina.jpg.
"""
import argparse
import html
import json
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
from laminas import Kit, css, sem  # noqa: E402

KIT_DIR = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
OUT = os.path.join(ROOT, "docs", "capturas", "maqueta")
GUIONES = os.path.join(ROOT, "sim", "tests", "guiones")
# The Unreal frame (portátil, 20-III-300 a. C.) under the bar: top-right quadrant of valle-portatil.jpg, huts going up.
WORLD = os.path.join(ROOT, "docs", "capturas", "unreal", "valle-portatil.jpg")
W, H = 1600, 900


def esc(s):
    return html.escape(s, quote=False)


def words(s):
    return len(re.findall(r"[\wÀ-ÿ\d][\wÀ-ÿ\d'’\-–]*", s))


# ------------------------------------------------------------------ the real text
def run_text(galsim, args, script, scratch):
    cmd = [galsim] + args
    if script is not None:
        path = os.path.join(scratch, "guion.txt")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(script)
        cmd += ["--guion", path]
    out = subprocess.run(["timeout", "120"] + cmd, stdin=subprocess.DEVNULL, capture_output=True, text=True,
                         cwd=scratch, check=True).stdout
    return out


def screen_after(out, marker):
    """The screen the player sees after the last order: from the «== date ==» line of the last report to the prompt."""
    i = out.rfind(marker)
    part = out[i:] if i >= 0 else out
    j = part.find("== ")
    part = part[j:]
    end = part.find("\n> ")
    if end < 0:
        end = part.find("\nFin de la partida")
    return part[:end].rstrip("\n")


def theft_block(screen):
    return screen[screen.find("ROBO DE ESTA NOCHE"):].split("\n# ")[0]


# ------------------------------------------------------------------ the stage pieces
def world(night=False):
    s = W / 893
    style = (f"background:url(file://{WORLD}) {-1540 * s:.0f}px {-48 * s:.0f}px/{2560 * s:.0f}px {1440 * s:.0f}px no-repeat;")
    o = f'<div class="ab" style="left:0;top:0;width:{W}px;height:{H}px;{style}'
    if night:
        o += 'filter:brightness(.34) saturate(.55) contrast(1.05)"></div>'
        o += f'<div class="ab" style="left:0;top:0;width:{W}px;height:{H}px;background:#1b2a4a;mix-blend-mode:multiply;opacity:.55"></div>'
    else:
        o += '"></div>'
    return o


def bar(k, b, paused=False):
    """The top bar of the Unreal captures (docs/capturas/unreal/), the kit's granite lintel, with the values of the text."""
    o = [k.img("barra_arriba", 0, 0, W, 66)]
    t = "#f1e7d3"
    o.append(k.icon("ic_estacion", 96, 19, 26, t))
    o.append(f'<div class="t big" style="left:132px;top:9px;font-size:21px">{esc(b["estacion"])}</div>')
    o.append(f'<div class="t sub" style="left:133px;top:37px">{esc(b["fecha"])} · {esc(b["tiempo"])}</div>')
    o.append(k.icon("ic_comida", 336, 19, 26, t))
    o.append(f'<div class="t lab" style="left:368px;top:12px">Despensa</div>')
    o.append(f'<div class="t big" style="left:368px;top:30px;font-size:15.5px">{sem(k, "PARA UN AÑO MALO")}{esc(b["despensa"])}</div>')
    o.append(k.icon("ic_gente", 600, 19, 26, t))
    o.append(f'<div class="t big" style="left:633px;top:17px">{b["gente"]}</div>')
    o.append(k.img("ficha_cara_aro", 700, 9, 48, 48))
    o.append(f'<div class="t" style="left:700px;top:22px;width:48px;text-align:center;font-family:Marcellus SC;font-size:17px;color:#ffc98a">{b["confianza"]}</div>')
    o.append(f'<div class="t big" style="left:758px;top:10px;font-size:19px">Te escuchan</div>')
    o.append(f'<div class="t sub" style="left:759px;top:37px">«Te siguen» en 65</div>')
    o.append(k.icon("ic_asamblea", 968, 19, 26, t))
    o.append(f'<div class="t lab" style="left:1002px;top:13px">Asamblea</div>')
    o.append(f'<div class="t big" style="left:1002px;top:31px;font-size:14.5px">{esc(b["asamblea"])}</div>')
    o.append(k.icon("ic_prestigio", 1134, 19, 26, t))
    o.append(f'<div class="t big" style="left:1168px;top:9px">{b["prestigio"]}</div>')
    o.append(f'<div class="t sub" style="left:1168px;top:38px;font-style:italic">prestigio</div>')
    speeds = [("ic_pausa", "activo" if paused else "normal"), ("ic_v1", "normal" if paused else "activo"),
              ("ic_v2", "normal"), ("ic_v3", "normal"), ("ic_v4", "normal")]
    for i, (ic, st) in enumerate(speeds):
        x = 1330 + i * 38
        o.append(k.nine(f"boton_velocidad_{st}", x, 17, 36, 32))
        o.append(k.icon(ic, x + 7, 22, 22, "#f6ecd8"))
    return "".join(o)


def bottom_row(k, lit=None):
    o = []
    row = [("ic_castro", "Castro"), ("ic_asamblea", "Asamblea"), ("ic_zona", "Zonas"), ("ic_cronica", "Crónica"),
           ("ic_mapa", "Mapa"), ("ic_llevar", "Llevar"), ("ic_codice", "Códice")]
    for i, (ic, word) in enumerate(row):
        x = 22 + i * 150
        st = "encima" if word == lit else "normal"
        col = k.p[f"boton_abajo_{st}"]["color_texto"] if st == "encima" else "#f6ecd8"
        o.append(k.nine(f"boton_abajo_{st}", x, 836, 146, 56))
        o.append(k.icon(ic, x + 18, 848, 30, col))
        o.append(f'<div class="t" style="left:{x + 56}px;top:852px;font-size:17px;color:{col};text-shadow:0 1px 2px #000">{word}</div>')
    return "".join(o)


def notice(k, y, when, text, icon):
    return (k.img("aviso_fondo", 20, y - 10, 760, 80) + k.img("aviso_aro", 34, y, 60, 60)
            + k.icon(icon, 46, y + 12, 36, "#f1e7d3")
            + f'<div class="t lab" style="left:110px;top:{y + 4}px">{esc(when)}</div>'
            + f'<div class="t say" style="left:110px;top:{y + 22}px;font-size:18.5px;color:#f6ecd8;text-shadow:0 1px 3px rgba(0,0,0,.7)">{esc(text)}</div>')


# ------------------------------------------------------------------ BEFORE: the panel of today
def before_panel(k, text, counts, buttons=None, x=30, y=84, w=1010, h=730, title="Parte del día"):
    """Today's Unreal: the text as it is, in a cristal panel that scrolls, and the box to type an order."""
    body = esc(text)
    inner = (k.icon("ic_cronica", 0, 0, 22, "#e6b46e")
             + f'<div class="t cap" style="left:32px;top:2px;font-size:14px;color:#e6b46e">{esc(title)}</div>'
             + k.tile("sogueado_crema", 0, 30, w - 36, 10)
             + f'<div class="ab" style="left:0;top:48px;width:{w - 60}px;height:{h - 36 - 48 - 56 - (buttons[1] if buttons else 0)}px;overflow:hidden;'
               f'white-space:pre-wrap;font-size:12.4px;line-height:15.6px;color:#efe3cc">{body}</div>'
             + ('' if buttons else f'<div class="ab" style="left:0;top:{h - 36 - 56 - 70}px;width:{w - 60}px;height:70px;'
               f'background:linear-gradient(rgba(22,15,10,0),rgba(22,15,10,.92))"></div>')
             # the scrollbar: how much is out of sight
             + f'<div class="ab" style="left:{w - 46}px;top:48px;width:6px;height:{h - 36 - 110}px;background:rgba(255,238,212,.10);border-radius:3px"></div>'
             + f'<div class="ab" style="left:{w - 46}px;top:48px;width:6px;height:{counts["thumb"]}px;background:#cbbb9e;border-radius:3px"></div>')
    if buttons:
        inner += buttons[0]
    inner += (f'<div class="ab" style="left:0;top:{h - 36 - 44}px;width:{w - 160}px;height:34px;border:1px solid rgba(255,238,212,.35);'
              f'border-radius:17px;background:rgba(0,0,0,.25)"></div>'
              f'<div class="t" style="left:16px;top:{h - 36 - 37}px;font-size:14px;color:#a8987f;font-style:italic">Una orden del texto: '
              f'{esc(counts["typing"])}</div>'
              + k.nine("boton_secundario_normal", w - 36 - 130, h - 36 - 46, 130, 38,
                       '<div class="t" style="left:0;right:0;top:7px;text-align:center;font-size:15px">Enviar</div>'))
    o = k.nine("panel_cristal", x, y, w, h, inner, pad=True)
    # the measure, in a red tag outside the panel
    tag = " · ".join(counts["tags"])
    o += (f'<div class="ab" style="left:{x + w + 24}px;top:{y + 4}px;width:{W - x - w - 54}px;padding:14px 16px;background:rgba(122,44,14,.92);'
          f'border:1px solid #e0742c;border-radius:6px;font-size:16px;line-height:1.38;color:#fbf4e6">'
          f'<div class="cap" style="font-size:13px;color:#ffc98a;margin-bottom:6px">Lo medido en esta pantalla</div>{tag}</div>')
    return o


def today_buttons(k, rows, top):
    """The buttons that today's Unreal already puts under a theft stop (robo-botones-portatil.jpg)."""
    o = ""
    y = top
    for label, items in rows:
        o += f'<div class="t cap" style="left:0;top:{y}px;font-size:11.5px;color:#e6b46e">{esc(label)}</div>'
        x = 0
        for it in items:
            wd = max(52, 22 + 7.2 * len(it))
            o += k.nine("boton_secundario_normal", x, y + 18, wd, 28,
                        f'<div class="t" style="left:0;right:0;top:4px;text-align:center;font-size:13px">{esc(it)}</div>')
            x += wd + 8
        y += 56
    return o


# ------------------------------------------------------------------ AFTER: the card
def check_card(c):
    vis = [c["title"], c["situation"]] + [f for _, f in c["chips"]]
    for b in c["buttons"]:
        vis += [b["verb"], b["then"]]
    vis += ["Si no decides:", c["default"], "¿Por qué?"]
    n = sum(words(v) for v in vis)
    errs = []
    if n > 60:
        errs.append(f"{n} palabras visibles > 60")
    if words(c["title"]) > 5:
        errs.append(f"título de {words(c['title'])} palabras")
    if not 2 <= len(c["buttons"]) <= 4:
        errs.append("botones fuera de 2–4")
    for b in c["buttons"]:
        if words(b["verb"]) > 3 or words(b["then"]) > 8:
            errs.append(f"botón «{b['verb']}» largo")
    if sum(1 for b in c["buttons"] if b.get("default")) != 1:
        errs.append("un solo botón con «lo que harán»")
    if words(c["default"]) > 12:
        errs.append("«si no decides» > 12 palabras")
    if errs:
        raise SystemExit(f"tarjeta «{c['title']}»: " + "; ".join(errs))
    return n


def card(k, c, x, y, w):
    """The card of interfaz-decidir.md §4.1, with the kit's pieces."""
    n = check_card(c)
    pad = 18
    iw = w - 2 * pad
    o = [k.icon(c["icon"], 0, 0, 26, "#e6b46e"),
         f'<div class="t big" style="left:36px;top:-1px;font-size:22px">{esc(c["title"].upper())}</div>']
    o.append(f'<div class="t sub" style="right:0;top:4px;color:#ffc98a">{esc(c["time"])}</div>')
    if c.get("step"):
        o.append(f'<div class="t lab" style="left:36px;top:30px;color:#e6b46e">{esc(c["step"])}</div>')
    ty = 54 if c.get("step") else 38
    o.append(f'<div class="ab say" style="left:0;top:{ty}px;width:{iw}px;font-size:18px;line-height:1.3;color:#f6ecd8">{esc(c["situation"])}</div>')
    ty += 30 + 24 * ((len(c["situation"]) * 8.4) // iw)
    cx = 0
    for ic, txt in c["chips"]:
        wd = 44 + 7.3 * len(txt)
        o.append(f'<div class="ab" style="left:{cx}px;top:{ty}px;width:{wd}px;height:28px;border-radius:14px;'
                 f'background:rgba(255,238,212,.08);border:1px solid rgba(230,180,110,.45)"></div>')
        o.append(k.icon(ic, cx + 9, ty + 5, 18, "#e6b46e"))
        o.append(f'<div class="t" style="left:{cx + 32}px;top:{ty + 4}px;font-size:14.5px;color:#f1e7d3">{esc(txt)}</div>')
        cx += wd + 8
    ty += 46
    nb = len(c["buttons"])
    gap = 10
    bw = (iw - gap * (nb - 1)) / nb
    for i, b in enumerate(c["buttons"]):
        bx = i * (bw + gap)
        st = "encima" if b.get("default") else ("apagado" if b.get("off") else "normal")
        col = "#8f826e" if b.get("off") else "#f6ecd8"
        inner = (f'<div class="ab" style="left:0;right:0;top:9px;text-align:center;font-size:17px;font-weight:500;color:{col}">{esc(b["verb"])}</div>'
                 f'<div class="ab" style="left:10px;right:10px;top:34px;text-align:center;font-size:13.6px;line-height:1.2;'
                 f'color:{"#8f826e" if b.get("off") else "#cbbb9e"};white-space:normal">{esc(b["then"])}</div>')
        o.append(k.nine(f"boton_secundario_{st}", bx, ty, bw, 84, inner))
        if b.get("default"):
            o.append(f'<div class="t lab" style="left:{bx}px;width:{bw}px;text-align:center;top:{ty + 90}px;color:#e6b46e">· lo que harán</div>')
    ty += 116
    o.append(f'<div class="t" style="left:0;top:{ty}px;font-size:15px;color:#e4d8c1"><span style="color:#cbbb9e">Si no decides:</span> {esc(c["default"])}</div>')
    ty += 30
    o.append(k.tile("sogueado_crema", 0, ty, iw, 10))
    ty += 18
    o.append(f'<div class="t" style="left:0;top:{ty}px;font-size:15px;color:#ffc98a">¿Por qué? ▸</div>')
    o.append(f'<div class="t" style="right:0;top:{ty + 1}px;font-size:13px;color:#a8987f;font-style:italic">{n} palabras a la vista</div>')
    h = ty + 26 + 2 * pad
    return k.nine("panel_cristal", x, y, w, h, "".join(o), pad=True), h, n


def queue_tabs(k, tabs, x, y):
    """The waiting cards, as small tabs at the edge (§4.4): icon + title, at most 3, then «y N más»."""
    o = ""
    for i, (ic, txt) in enumerate(tabs):
        wd = 46 + 7.6 * len(txt)
        o += k.nine("cristal_simple", x - wd, y + i * 46, wd, 38,
                    k.icon(ic, 0, 1, 18, "#e6b46e") + f'<div class="t" style="left:26px;top:0;font-size:14.5px;color:#e4d8c1">{esc(txt)}</div>')
    return o


def todo_box(k, items, x, y, w):
    """«Lo que toca» (§7.2): at most 3 things the castro has pending, each with a figure and «Cómo»."""
    o = f'<div class="t cap" style="left:0;top:0;font-size:13px;color:#e6b46e">Lo que toca</div>'
    for i, (ic, txt) in enumerate(items):
        yy = 26 + i * 34
        o += k.icon(ic, 0, yy + 3, 20, "#f1e7d3")
        o += f'<div class="t" style="left:30px;top:{yy + 2}px;font-size:15px;color:#f1e7d3">{esc(txt)}</div>'
        o += k.nine("filtro_normal", w - 20 - 62, yy, 62, 26,
                    '<div class="t" style="left:0;right:0;top:-1px;text-align:center;font-size:13px">Cómo</div>')
    return k.nine("cristal_simple", x, y, w, 26 + 34 * len(items) + 8, o, pad=True), sum(words(t) for _, t in items) + 3 + len(items)


def guide_inset(k, x, y):
    """The first question of the game (§7.2), shown small: it comes once, before everything else."""
    c = {"icon": "ic_codice", "title": "¿Te guiamos el primer año?", "time": "‖ parado",
         "situation": "Puedes cambiarlo cuando quieras en Opciones → Ayudas.",
         "chips": [],
         "buttons": [{"verb": "Sí, guíame", "then": "ocho pasos, uno cada vez", "default": True},
                     {"verb": "Solo consejos", "then": "una línea cuando salga algo nuevo"},
                     {"verb": "No", "then": "nada; juegas a tu aire"}],
         "default": "te guían (puedes quitarlo)."}
    html_card, h, n = card(k, c, 0, 0, 560)
    scale = 0.62
    return (f'<div class="ab" style="left:{x}px;top:{y}px;transform:scale({scale});transform-origin:0 0">{html_card}</div>'
            f'<div class="t lab" style="left:{x}px;top:{y - 22}px;color:#ffc98a;text-shadow:0 0 4px #000,0 1px 2px #000">Antes de esto, una sola vez: la guía</div>'), c, n


# ------------------------------------------------------------------ the three cases
def case_dia0(k, galsim, scratch):
    out = run_text(galsim, [], None, scratch)
    screen = screen_after(out, "Escribe «ayuda»")
    nw = words(screen)
    typed = len(re.findall(r"«(?:meta|sondear|proponer|seguir|sitios?|ayuda)\b|Escribe «|«proponer para_fuera", screen))
    b = {"estacion": "PRIMAVERA", "fecha": "20 de marzo de 300 a. C.", "tiempo": "Seco", "despensa": "Comida para un año malo",
         "gente": 27, "confianza": 53, "asamblea": "Primavera (mañana)", "prestigio": 30}
    counts = {"thumb": 120, "typing": "sitio Vecius 6, meta 1, proponer techo b",
              "tags": [f"<b>{nw:,}</b> palabras".replace(",", " "), "<b>3</b> decisiones a la vez (la meta, 5 propuestas, 9 cabañas)",
                       f"<b>{typed}</b> veces «escribe…» u órdenes entre comillas", "nada que pulsar: todo se escribe"]}
    before = (world() + bar(k, b) + before_panel(k, screen, counts, title="Parte del día · 20 de marzo")
              + bottom_row(k))
    c = {"icon": "ic_castro", "title": "Dónde va cada cabaña", "time": "‖ parado", "step": "1 de 3 · hoy",
         "situation": "Cada casa quiere un sitio. Ocho quieren el llano y solo cabe una.",
         "chips": [("ic_gente", "9 casas"), ("ic_castro", "13 sitios libres"), ("ic_tarea", "9 empezadas")],
         "buttons": [{"verb": "Dejarles elegir", "then": "cada casa, el mejor que le quede", "default": True},
                     {"verb": "Elegir yo", "then": "casa por casa, en el terreno"}],
         "default": "mañana cada casa va al mejor libre."}
    cx, cy, cw = 1010, 350, 560
    chtml, ch, cn = card(k, c, cx, cy, cw)
    todo, tn = todo_box(k, [("ic_castro", "Techo: 0 de 9 casas · hasta noviembre"), ("ic_lena", "Leña: para 10 días"),
                            ("ic_asamblea", "Asamblea: mañana, 3 cosas")], 30, 84, 420)
    tabs = [("ic_asamblea", "Asamblea de mañana"), ("ic_prestigio", "Meta del año")]
    gi, gc, gn = guide_inset(k, 1010, 128)
    bar_words = 20
    tabs_words = sum(words(t) for _, t in tabs)
    total = bar_words + tn + cn + tabs_words + 5
    after = (world() + bar(k, b, paused=True) + todo + gi + chtml + queue_tabs(k, tabs, cx - 14, cy + 20)
             + notice(k, 664, "20 de marzo de 300 a. C.", "se funda Castrolandín", "ic_castro")
             + bottom_row(k))
    notes = {"antes_palabras": nw, "despues_palabras": total, "tarjeta": cn, "lo_que_toca": tn, "guia": gn}
    return before, after, [c, gc], notes, screen


def case_robo(k, galsim, scratch):
    script = open(os.path.join(GUIONES, "robo.txt"), encoding="utf-8").read().split("# Mitad del año")[0]
    out = run_text(galsim, [], script, scratch)
    screen = screen_after(out, "> seguir hasta aviso")
    stop = theft_block(screen)
    nw, ns = words(screen), words(stop)
    b = {"estacion": "PRIMAVERA", "fecha": "13 de abril de 300 a. C.", "tiempo": "Llueve de noche", "despensa": "Comida para un año malo",
         "gente": 27, "confianza": 53, "asamblea": "Verano (21 de junio)", "prestigio": 30}
    rows = [("¿Salís tras ellos?", ["Salir ya", "Juntar a 2", "3", "4", "5", "6", "7", "8", "No salir"]),
            ("Si los alcanzáis", ["Pelear", "Hablar", "Asustarlos", "Dejarlos"]),
            ("Si sueltan el ganado al veros", ["Dejarlos ir", "Ir tras ellos"])]
    counts = {"thumb": 414, "typing": "perseguir juntar 5, encuentro asustar",
              "tags": [f"<b>{nw:,}</b> palabras en el parte".replace(",", " "), f"<b>{ns}</b> en la parada del robo",
                       "<b>3</b> preguntas en un bloque (salir, si los alcanzáis, si sueltan la vaca)",
                       "<b>15</b> botones sin decir qué trae cada uno"]}
    before = (world(night=True) + bar(k, b, paused=True)
              + before_panel(k, stop, counts, buttons=(today_buttons(k, rows, 262), 0), h=560, title="Robo de esta noche")
              + bottom_row(k))
    c = {"icon": "ic_defensa", "title": "Se llevan una vaca", "time": "‖ parado", "step": "1 de 2 · esta noche",
         "situation": "Nadie lo oyó: se llevaron la vaca de los de Vecius. Con esta lluvia no quedarán huellas.",
         "chips": [("ic_tiempo", "sin huellas"), ("ic_gente", "pueden ir 2–8"), ("ic_defensa", "encabeza Alluquius")],
         "buttons": [{"verb": "Ir ya", "then": "seguramente tarde; si no, igualados", "default": True},
                     {"verb": "Juntar a cinco", "then": "casi seguro tarde; más fuertes"},
                     {"verb": "Dejarlo", "then": "nadie sale; Vecius lo reclamará"}],
         "default": "Alluquius y Vecius salen al alba."}
    cx, cy, cw = 1000, 330, 570
    chtml, ch, cn = card(k, c, cx, cy, cw)
    tabs = [("ic_defensa", "Si los alcanzáis")]
    after = (world(night=True) + bar(k, b, paused=True) + chtml + queue_tabs(k, tabs, cx - 14, cy + 20)
             + notice(k, 744, "13 de abril de 300 a. C.", "esta noche se han llevado ganado", "ic_defensa")
             + bottom_row(k))
    notes = {"antes_palabras": nw, "parada": ns, "tarjeta": cn}
    return before, after, [c], notes, stop


def case_llegada(k, galsim, scratch):
    out = run_text(galsim, ["--seed", "19"], "seguir\n", scratch)
    screen = screen_after(out, "> seguir")
    nw = words(screen)
    b = {"estacion": "PRIMAVERA", "fecha": "20 de junio de 300 a. C.", "tiempo": "Calor por la tarde", "despensa": "Comida para un año malo",
         "gente": 31, "confianza": 55, "asamblea": "Verano (mañana)", "prestigio": 30}
    counts = {"thumb": 150, "typing": "acoger 1 si",
              "tags": [f"<b>{nw:,}</b> palabras".replace(",", " "),
                       "la llegada de Aetura, <b>2</b> veces: en Novedades y al final de la asamblea",
                       "<b>6</b> cosas que votar mañana, todas en un bloque", "para hablar por ella: escribir «acoger 1 si»"]}
    before = (world() + bar(k, b) + before_panel(k, screen, counts, title="Parte del día · 20 de junio") + bottom_row(k))
    c = {"icon": "ic_gente", "title": "Aetura pide quedarse", "time": "▶ corre", "step": "Asamblea de mañana · 1 de 6",
         "situation": "Viuda, de Xinzo, con dos hijos. Clutamus los acoge y pide sitio para ellos.",
         "chips": [("ic_gente", "3 bocas"), ("ic_asamblea", "a favor 7 de 7"), ("ic_confianza", "te escuchan: bastante")],
         "buttons": [{"verb": "Hablar a favor", "then": "más brazos y más bocas"},
                     {"verb": "Hablar en contra", "then": "si sale que no, se van"},
                     {"verb": "Callar", "then": "lo deciden las casas", "default": True}],
         "default": "lo deciden las casas mañana."}
    cx, cy, cw = 1000, 300, 570
    chtml, ch, cn = card(k, c, cx, cy, cw)
    tabs = [("ic_asamblea", "Ración hasta la siega"), ("ic_asamblea", "Esfuerzo en la siega"), ("ic_asamblea", "y 3 más")]
    after = (world() + bar(k, b) + chtml + queue_tabs(k, tabs, cx - 14, cy + 20)
             + notice(k, 744, "1 de junio de 300 a. C.", "ha llegado Aetura, de Xinzo, con sus dos hijos", "ic_gente")
             + bottom_row(k))
    notes = {"antes_palabras": nw, "tarjeta": cn}
    return before, after, [c], notes, screen


# ------------------------------------------------------------------ pages
HEAD = ("<div style='display:flex;height:58px;background:#1d140d;border-bottom:1px solid #3a2a1a'>"
        "<div class='cap' style='width:1600px;padding:16px 30px;box-sizing:border-box;font-size:22px;color:#ff8f75'>Antes · {a}</div>"
        "<div class='cap' style='width:1600px;padding:16px 30px;box-sizing:border-box;font-size:22px;color:#9fd27f;border-left:2px solid #3a2a1a'>Después · {d}</div></div>")


def page(k, title, before, after, cap_lines, head):
    style = css(FONTS).replace(f"width:{W}px;font-family", f"width:{2 * W}px;font-family")
    stage = lambda inner: f'<div id="stage" style="display:inline-block;vertical-align:top">{inner}</div>'
    body = "".join(f"<p>{ln}</p>" for ln in cap_lines)
    return (f"<!doctype html><html><head><meta charset='utf-8'><style>{style}</style></head><body>"
            f"{HEAD.format(a=head[0], d=head[1])}<div style='display:flex'>{stage(before)}"
            f"<div style='width:2px;background:#3a2a1a'></div>{stage(after)}</div>"
            f"<div class='pie' style='font-size:15px'><h3>{esc(title)}</h3>{body}</div></body></html>")


def card_words_list(cards):
    out = []
    for c in cards:
        parts = [f"«{c['title']}»", f"«{c['situation']}»"] + [f"«{f}»" for _, f in c["chips"]]
        parts += [f"«{b['verb']}: {b['then']}»" for b in c["buttons"]] + [f"«Si no decides: {c['default']}»"]
        out.append(" ".join(parts))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--galsim", default=os.path.join(ROOT, "build", "release", "sim", "galsim_texto"))
    ap.add_argument("--tmp", default=None)
    a = ap.parse_args()
    scratch = a.tmp or tempfile.mkdtemp(prefix="decidir-")
    os.makedirs(scratch, exist_ok=True)
    k = Kit(json.load(open(os.path.join(KIT_DIR, "manifiesto.json"), encoding="utf-8")), KIT_DIR)
    galsim = os.path.abspath(a.galsim)
    jobs, summary = [], {}
    iria = "<b>FRASES NUEVAS [→ IRIA]</b> (las de la tarjeta; el «¿por qué?» plegado es el texto de hoy, sin tocar): "
    common = ("<b>FONDO</b>: el fotograma de Unreal del portátil (valle-portatil.jpg, 20-III, cabañas a medio levantar) bajo la barra del "
              "kit, la misma de las capturas; la noche del robo es ese fotograma oscurecido en la maqueta, no un render de noche. "
              "Tarjeta, pestañas y «Lo que toca»: piezas de game/Fuentes/Interfaz (panel_cristal, boton_secundario_*, cristal_simple, "
              "filtro_normal, iconos ic_*). Los topes de Roi (≤ 60 palabras, título ≤ 5, 2–4 botones con verbo ≤ 3 y consecuencia ≤ 8, "
              "«si no decides» ≤ 12) los comprueba el script: si una tarjeta se pasa, no la pinta.")
    for name, fn, title, head in (
            ("dia0", case_dia0, "Decidir · el día 0", ("lo que sale hoy al empezar", "una tarjeta, «Lo que toca» y la guía")),
            ("robo", case_robo, "Decidir · el robo de noche", ("la parada de hoy", "la tarjeta del robo")),
            ("llegada", case_llegada, "Decidir · alguien pide sitio (víspera de la asamblea)", ("la víspera de hoy", "la tarjeta de la llegada"))):
        before, after, cards, notes, real = fn(k, galsim, scratch)
        with open(os.path.join(scratch, f"{name}-texto.txt"), "w", encoding="utf-8") as fh:
            fh.write(real + "\n")
        summary[name] = notes
        lines = []
        if name == "dia0":
            lines.append(f"<b>ANTES</b>: galsim_texto sin opciones (semilla 42), con &lt;/dev/null: el parte del día 0 tal cual, "
                         f"{notes['antes_palabras']} palabras contadas sin signos sueltos (Roi midió 1 050 con wc y las líneas del arranque); a la vista cabe un tercio, "
                         "lo demás se desplaza. Es lo que hoy pinta Unreal: texto y una caja para escribir órdenes.")
            lines.append(f"<b>DESPUÉS</b>: la primera tarjeta de la cola (las cabañas; la asamblea y la meta esperan como pestañas), "
                         f"«Lo que toca» con tres cifras del núcleo (techo 0 de 9, leña 10 días, asamblea mañana) y, en pequeño, la pregunta "
                         f"de la guía, que sale antes, una sola vez. En pantalla, unas {notes['despues_palabras']} palabras (tope TJ7: 150); "
                         f"la tarjeta, {notes['tarjeta']} (tope 60). «Elegir yo» enciende en el terreno los 3 mejores sitios de cada casa (P1805).")
        elif name == "robo":
            lines.append(f"<b>ANTES</b>: robo.txt (semilla 42) hasta «seguir hasta aviso»: la parada del 13 de abril tal cual ({notes['parada']} "
                         f"palabras; el parte entero, {notes['antes_palabras']}) y los botones que ya pone Unreal hoy "
                         "(robo-botones-portatil.jpg): quince, sin decir qué trae cada uno, y tres preguntas a la vez.")
            lines.append(f"<b>DESPUÉS</b>: una pregunta ({notes['tarjeta']} palabras); «qué hacer si los alcanzáis» es la tarjeta 2 de 2, "
                         "en la pestaña. Cada consecuencia es lo que dice hoy el texto («lo más probable es que lleguen tarde…»), "
                         "resumido: lo que sabe tu gente, nunca la verdad del núcleo (D3). «Juntar a cinco» lleva el número que el texto ya calcula.")
        else:
            lines.append(f"<b>ANTES</b>: llegada.txt (semilla 19), el primer «seguir»: la víspera de la asamblea de verano con la llegada de Aetura, "
                         f"{notes['antes_palabras']} palabras; para hablar por ella hay que escribir «acoger 1 si».")
            lines.append(f"<b>DESPUÉS</b>: la primera de las seis tarjetas de la asamblea de mañana ({notes["tarjeta"]} palabras; las otras cinco, en pestañas "
                         "y «y 3 más»). Las fichas salen del sondeo de hoy (7 casas de 7 a favor), que ya no hay que pedir (P1804). "
                         "No para el tiempo: la víspera corre hasta la asamblea (0078).")
        lines.append(iria + " · ".join(esc(s) for s in card_words_list(cards)))
        lines.append(common)
        path = os.path.join(scratch, f"decidir-{name}.html")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(page(k, title, before, after, lines, head))
        jobs.append({"html": path, "out": os.path.join(OUT, f"decidir-{name}.png"), "w": 2 * W + 2, "scale": 1})
    # the sheet for the director: the three pairs, one under the other
    imgs = "".join(f"<img src='file://{j['out']}' style='display:block;width:2400px;margin-bottom:24px'>" for j in jobs)
    lam = os.path.join(scratch, "lamina.html")
    with open(lam, "w", encoding="utf-8") as fh:
        fh.write(f"<!doctype html><html><head><meta charset='utf-8'><style>{css(FONTS)} body{{width:2400px}}</style></head>"
                 f"<body><div class='pie' style='font-size:20px'><h3 style='font-size:32px'>Decidir con tarjetas · antes y después "
                 f"(interfaz-decidir.md, preguntas 64–67)</h3><p>Izquierda, lo que sale hoy (el texto real); derecha, la tarjeta propuesta: "
                 f"una pregunta, de 2 a 4 botones con lo que trae cada uno, qué pasa si no decides y el texto de hoy detrás de «¿Por qué?».</p></div>"
                 f"{imgs}</body></html>")
    t1 = os.path.join(scratch, "t1.json")
    json.dump(jobs, open(t1, "w"))
    env = dict(os.environ, NODE_PATH=subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip())
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), t1], check=True, env=env)
    t2 = os.path.join(scratch, "t2.json")
    json.dump([{"html": lam, "out": os.path.join(OUT, "decidir-lamina.jpg"), "w": 2400, "scale": 1}], open(t2, "w"))
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), t2], check=True, env=env)
    print(json.dumps(summary, ensure_ascii=False))


if __name__ == "__main__":
    main()
