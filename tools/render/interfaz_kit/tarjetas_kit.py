"""Sheet of the decision-card pieces (decision 0098; docs/arte/tarjetas-unreal.md): every piece of the kit marked
«tarjeta» in its states, the card icons, and the card assembled at 1:1 with the measures of SPEC, folded and with
«¿Por qué?» open, the queue tabs and «Lo que toca». SPEC is the layout the document gives for ULethesHudWidget: if a
number changes here, it changes there.

  python3 tools/render/interfaz_kit/tarjetas_kit.py      # writes docs/capturas/maqueta/tarjetas-kit.png

Needs the PNG of game/Fuentes/Interfaz (tools/render/interfaz_kit.py) and node with playwright (pintar.js).
"""
import html
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
from laminas import Kit, css  # noqa: E402

KIT_DIR = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
OUT = os.path.join(ROOT, "docs", "capturas", "maqueta", "tarjetas-kit.png")
# A clean landscape (the U1 preview without its caption: the top 2400 x 1350) behind the glass, as it will be in the game.
WORLD = os.path.join(ROOT, "docs", "capturas", "render", "previa-u1.jpg")
LABELS = os.path.join(ROOT, "game", "Datos", "interfaz.json")

# The layout of docs/arte/tarjetas-unreal.md §2-§5, in design px (canvas 1600 x 900).
SPEC = {
    "card_w": 560, "card_right": 30, "card_top": 120, "pad": 20,
    "head_h": 30, "icon": 26, "title_px": 22, "time_icon": 16, "time_px": 13,
    "step_h": 22, "step_gap": 8,
    "sit_px": 18, "sit_line": 24, "sit_gap": 12,
    "chip_h": 28, "chip_gap": 8, "chip_icon": 18, "chip_px": 14.5, "chips_gap": 16,
    "btn_h": 84, "btn_gap": 10, "verb_px": 17, "verb_px_4": 16, "then_px": 13.5, "then_line": 16,
    "haran_h": 18, "def_gap": 8, "def_px": 15, "def_h": 22, "rope_gap": 10, "rope_h": 10,
    "why_gap": 6, "why_h": 30, "why_px": 15, "why_icon": 16, "why_open_gap": 8, "why_max": 260, "why_px_text": 13.5,
    "why_line": 18,
    "tab_h": 40, "tab_step": 46, "tab_top": 20, "tab_overlap": 6, "tab_icon": 18, "tab_px": 14.5, "tabs_max": 3,
    "todo_x": 30, "todo_y": 84, "todo_w": 420, "todo_row": 34, "todo_icon": 20, "todo_px": 15, "como_w": 62, "como_h": 26,
}
COL = {"title": "texto", "time": "ambar", "sit": "texto", "chip": "texto", "verb": "texto", "then": "texto_suave",
       "haran": "ocre", "def_lab": "texto_suave", "def": "texto", "why": "ambar", "why_text": "texto_suave",
       "step": "ocre", "todo_head": "ocre", "todo": "texto"}


def esc(s):
    return html.escape(s, quote=False)


def card_height(c, open_lines=0):
    s = SPEC
    h = s["head_h"] + (s["step_h"] + s["step_gap"] if c.get("step") else 0)
    h += c.get("sit_lines", 2) * s["sit_line"] + s["sit_gap"]
    if c["chips"]:
        h += s["chip_h"] + s["chips_gap"]
    h += s["btn_h"] + s["haran_h"] + s["def_gap"] + s["def_h"] + s["rope_gap"] + s["rope_h"] + s["why_gap"] + s["why_h"]
    if open_lines:
        h += s["why_open_gap"] + min(s["why_max"], open_lines * s["why_line"] + 28)
    return h + 2 * s["pad"]


def card(k, c, x, y, labels, open_text=None, hover=None):
    """The card exactly as the document says: a vertical box of fixed rows inside «tarjeta_marco»."""
    s, p = SPEC, k.doc["paleta"]
    iw = s["card_w"] - 2 * s["pad"]
    o = []
    yy = 0
    o.append(k.icon(c["icon"], 0, (s["head_h"] - s["icon"]) // 2, s["icon"], p["ocre"]))
    o.append(f'<div class="t" style="left:{s["icon"] + 10}px;top:{yy}px;font-family:Marcellus SC;font-size:{s["title_px"]}px;'
             f'letter-spacing:.03em;line-height:{s["head_h"]}px;color:{p[COL["title"]]}">{esc(c["title"].upper())}</div>')
    stopped = c["time"] == "parado"
    tw = len(labels["tarjeta_parado" if stopped else "tarjeta_corre"]) * 7 + s["time_icon"] + 6
    o.append(k.icon("ic_pausa" if stopped else "ic_v1", iw - tw, (s["head_h"] - s["time_icon"]) // 2, s["time_icon"], p["ambar"]))
    o.append(f'<div class="t" style="right:0;top:0;line-height:{s["head_h"]}px;font-size:{s["time_px"]}px;color:{p[COL["time"]]}">'
             f'{esc(labels["tarjeta_parado" if stopped else "tarjeta_corre"])}</div>')
    yy += s["head_h"]
    if c.get("step"):
        sw = 16 + 7.4 * len(c["step"])
        o.append(k.nine("cola_paso", s["icon"] + 10, yy, sw, s["step_h"],
                        f'<div class="t" style="left:0;right:0;top:2px;text-align:center;font-weight:500;font-size:11.5px;'
                        f'letter-spacing:.12em;text-transform:uppercase;color:{p[COL["step"]]}">{esc(c["step"])}</div>'))
        yy += s["step_h"] + s["step_gap"]
    o.append(f'<div class="ab say" style="left:0;top:{yy}px;width:{iw}px;font-size:{s["sit_px"]}px;line-height:{s["sit_line"]}px;'
             f'color:{p[COL["sit"]]}">{esc(c["situation"])}</div>')
    yy += c.get("sit_lines", 2) * s["sit_line"] + s["sit_gap"]
    cx = 0
    for i, (ic, txt, st) in enumerate(c["chips"]):
        wd = 9 + s["chip_icon"] + 6 + 7.4 * len(txt) + 12
        col = p["brasa"] if st == "aviso" else p["ocre"]
        o.append(k.nine(f"ficha_icono_{st}", cx, yy, wd, s["chip_h"]))
        o.append(k.icon(ic, cx + 9, yy + (s["chip_h"] - s["chip_icon"]) // 2, s["chip_icon"], col))
        o.append(f'<div class="t" style="left:{cx + 9 + s["chip_icon"] + 6}px;top:{yy + 4}px;font-size:{s["chip_px"]}px;'
                 f'color:{p[COL["chip"]]}">{esc(txt)}</div>')
        cx += wd + s["chip_gap"]
    if c["chips"]:
        yy += s["chip_h"] + s["chips_gap"]
    nb = len(c["buttons"])
    bw = (iw - s["btn_gap"] * (nb - 1)) / nb
    vpx = s["verb_px_4"] if nb == 4 else s["verb_px"]
    for i, b in enumerate(c["buttons"]):
        bx = i * (bw + s["btn_gap"])
        st = "apagado" if b.get("off") else ("encima" if hover == i else ("haran" if b.get("default") else "normal"))
        piece = k.p[f"boton_opcion_{st}"]
        then = b["then"]
        then_style = "font-style:italic;" if st == "apagado" else ""
        mark = ""
        if st == "apagado":
            mark = k.icon("ic_no_se_puede_24", 0, 2, 13, piece["color_consecuencia"], style="position:relative;display:inline-block;margin-right:4px;vertical-align:-1px")
        inner = (f'<div class="ab" style="left:0;right:0;top:1px;text-align:center;font-weight:500;font-size:{vpx}px;'
                 f'color:{piece["color_texto"]}">{esc(b["verb"])}</div>'
                 f'<div class="ab" style="left:0;right:0;top:{vpx + 9}px;text-align:center;font-size:{s["then_px"]}px;'
                 f'line-height:{s["then_line"]}px;{then_style}color:{piece["color_consecuencia"]};white-space:normal">{mark}{esc(then)}</div>')
        o.append(k.nine(f"boton_opcion_{st}", bx, yy, bw, s["btn_h"], inner, pad=True))
        if b.get("default"):
            o.append(f'<div class="t" style="left:{bx}px;width:{bw}px;text-align:center;top:{yy + s["btn_h"] + 2}px;font-weight:500;'
                     f'font-size:11.5px;letter-spacing:.14em;text-transform:uppercase;color:{p[COL["haran"]]}">{esc(labels["lo_que_haran"])}</div>')
    if hover is not None:
        hb = hover * (bw + s["btn_gap"])
        o.append(k.nine("resalta_aro", hb - 16, yy - 16, bw + 32, s["btn_h"] + 32))
    yy += s["btn_h"] + s["haran_h"] + s["def_gap"]
    o.append(f'<div class="t" style="left:0;top:{yy}px;line-height:{s["def_h"]}px;font-size:{s["def_px"]}px;color:{p[COL["def"]]}">'
             f'<span style="color:{p[COL["def_lab"]]}">{esc(labels["si_no_decides"])}</span> {esc(c["default"])}</div>')
    yy += s["def_h"] + s["rope_gap"]
    o.append(k.tile("sogueado_crema", 0, yy, iw, s["rope_h"]))
    yy += s["rope_h"] + s["why_gap"]
    if open_text:
        o.append(k.nine("porque_encima", -6, yy, 130, s["why_h"]))
    o.append(k.icon("ic_abierto_24" if open_text else "ic_plegado_24", 0, yy + (s["why_h"] - s["why_icon"]) // 2, s["why_icon"], p["ambar"]))
    o.append(f'<div class="t" style="left:{s["why_icon"] + 6}px;top:{yy}px;line-height:{s["why_h"]}px;font-size:{s["why_px"]}px;'
             f'color:{p[COL["why"]]}">{esc(labels["por_que"])}</div>')
    yy += s["why_h"]
    if open_text:
        yy += s["why_open_gap"]
        lines = open_text.split("\n")
        hh = min(s["why_max"], len(lines) * s["why_line"] + 28)
        body = (f'<div class="ab" style="left:0;top:0;width:{iw - 28 - 12}px;height:{hh - 28}px;overflow:hidden;white-space:pre-wrap;'
                f'font-size:{s["why_px_text"]}px;line-height:{s["why_line"]}px;color:{p[COL["why_text"]]}">{esc(open_text)}</div>')
        if len(lines) * s["why_line"] + 28 > s["why_max"]:
            body += (f'<div class="ab" style="left:{iw - 28 - 6}px;top:0;width:5px;height:{hh - 28}px;background:rgba(255,238,212,.10);border-radius:3px"></div>'
                     f'<div class="ab" style="left:{iw - 28 - 6}px;top:0;width:5px;height:{(hh - 28) * 0.45:.0f}px;background:{p["texto_suave"]};border-radius:3px"></div>')
        o.append(k.nine("porque_fondo", 0, yy, iw, hh, body, pad=True))
        yy += hh
    h = yy + 2 * s["pad"]
    frame = "tarjeta_marco_saber" if c.get("saber") else "tarjeta_marco"
    return k.nine(frame, x, y, s["card_w"], h, "".join(o), pad=True), h


def tabs(k, items, right, top):
    s, p = SPEC, k.doc["paleta"]
    o = ""
    for i, (ic, txt, st) in enumerate(items[:s["tabs_max"]] + ([("ic_plegado", f'y {len(items) - s["tabs_max"]} más', "normal")]
                                                             if len(items) > s["tabs_max"] else [])):
        wd = 16 + s["tab_icon"] + 8 + 7.6 * len(txt) + 10 + s["tab_overlap"]
        col = k.p[f"cola_pestana_{st}"]["color_texto"]
        o += k.nine(f"cola_pestana_{st}", right - wd + s["tab_overlap"], top + i * s["tab_step"], wd, s["tab_h"],
                    k.icon(ic, 0, (s["tab_h"] - 20 - s["tab_icon"]) // 2, s["tab_icon"], p["ocre"])
                    + f'<div class="t" style="left:{s["tab_icon"] + 8}px;top:0;font-size:{s["tab_px"]}px;color:{col}">{esc(txt)}</div>',
                    pad=True)
    return o


def todo(k, rows, labels, lit=None):
    s, p = SPEC, k.doc["paleta"]
    iw = s["todo_w"] - 2 * k.p["toca_marco"]["relleno"]
    o = (f'<div class="t cap" style="left:0;top:0;font-size:13px;color:{p[COL["todo_head"]]}">{esc(labels["lo_que_toca"])}</div>')
    for i, (ic, txt) in enumerate(rows):
        yy = 24 + i * s["todo_row"]
        st = "encima" if lit == i else "normal"
        o += k.icon(ic, 0, yy + (s["como_h"] - s["todo_icon"]) // 2, s["todo_icon"], p["texto"])
        o += f'<div class="t" style="left:{s["todo_icon"] + 10}px;top:{yy + 2}px;font-size:{s["todo_px"]}px;color:{p[COL["todo"]]}">{esc(txt)}</div>'
        o += k.nine(f"boton_como_{st}", iw - s["como_w"], yy, s["como_w"], s["como_h"],
                    f'<div class="t" style="left:0;right:0;top:3px;text-align:center;font-size:13px;color:{k.p[f"boton_como_{st}"]["color_texto"]}">{esc(labels["como"])}</div>')
    h = 24 + s["todo_row"] * len(rows) - 8 + 2 * k.p["toca_marco"]["relleno"]
    return k.nine("toca_marco", s["todo_x"], s["todo_y"], s["todo_w"], h, o, pad=True)


def label(x, y, txt, w=None, color="#cbbb9e", size=12.5):
    width = f"width:{w}px;" if w else ""
    return f'<div class="t" style="left:{x}px;top:{y}px;{width}font-size:{size}px;color:{color};white-space:normal">{esc(txt)}</div>'


def head(x, y, txt):
    return f'<div class="t cap" style="left:{x}px;top:{y}px;font-size:15px;color:#e6b46e">{esc(txt)}</div>'


def main():
    doc = json.load(open(os.path.join(KIT_DIR, "manifiesto.json"), encoding="utf-8"))
    k = Kit(doc, KIT_DIR)
    labels = json.load(open(LABELS, encoding="utf-8"))["rotulos"]
    p = doc["paleta"]
    W, H = 2200, 1560
    o = [f'<div class="ab" style="left:0;top:0;width:{W}px;height:{H}px;background:#17110c"></div>']
    # Left: the pieces. ------------------------------------------------------------------------------------------
    o.append(head(40, 30, "1 · Marco de la tarjeta"))
    for i, nm in enumerate(("tarjeta_marco", "tarjeta_marco_saber")):
        o.append(k.nine(nm, 40 + i * 250, 66, 220, 120))
        o.append(label(40 + i * 250, 194, nm + ("  (pide decidir)" if i == 0 else "  (saber)"), 240))
    o.append(head(40, 236, "2 · Botón de opción, en sus estados"))
    demo = [("normal", "Juntar a cinco", "casi seguro tarde; más fuertes"),
            ("encima", "Juntar a cinco", "casi seguro tarde; más fuertes"),
            ("pulsado", "Juntar a cinco", "casi seguro tarde; más fuertes"),
            ("haran", "Ir ya", "seguramente tarde; si no, igualados"),
            ("apagado", "Prestarles", "nadie tiene de sobra")]
    for i, (st, verb, then) in enumerate(demo):
        x = 40 + i * 196
        pc = k.p[f"boton_opcion_{st}"]
        mark = (k.icon("ic_no_se_puede_24", 0, 0, 13, pc["color_consecuencia"],
                       style="position:relative;display:inline-block;margin-right:4px;vertical-align:-1px") if st == "apagado" else "")
        inner = (f'<div class="ab" style="left:0;right:0;top:1px;text-align:center;font-weight:500;font-size:17px;color:{pc["color_texto"]}">{esc(verb)}</div>'
                 f'<div class="ab" style="left:0;right:0;top:26px;text-align:center;font-size:13.5px;line-height:16px;white-space:normal;'
                 f'{"font-style:italic;" if st == "apagado" else ""}color:{pc["color_consecuencia"]}">{mark}{esc(then)}</div>')
        o.append(k.nine(f"boton_opcion_{st}", x, 272, 180, 84, inner, pad=True))
        o.append(label(x, 364, {"haran": "haran: «lo que harán»", "apagado": "apagado: el porqué"}.get(st, st), 180))
    o.append(head(40, 410, "3 · Fichas con icono"))
    for i, (st, ic, txt) in enumerate((("normal", "ic_huellas", "rastro claro"), ("encima", "ic_encabeza", "Alluquius"),
                                       ("aviso", "ic_sin_huellas", "sin huellas"))):
        x = 40 + i * 200
        wd = 9 + 18 + 6 + 7.4 * len(txt) + 12
        o.append(k.nine(f"ficha_icono_{st}", x, 446, wd, 28))
        o.append(k.icon(ic, x + 9, 451, 18, p["brasa"] if st == "aviso" else p["ocre"]))
        o.append(f'<div class="t" style="left:{x + 33}px;top:450px;font-size:14.5px">{esc(txt)}</div>')
        o.append(label(x, 482, f"ficha_icono_{st}", 190))
    o.append(head(40, 526, "4 · La cola"))
    for i, (st, ic, txt) in enumerate((("normal", "ic_asamblea", "Asamblea de mañana"), ("encima", "ic_prestigio", "Meta del año"),
                                       ("para", "ic_defensa", "Si los alcanzáis"))):
        x = 40 + i * 230
        wd = 16 + 18 + 8 + 7.6 * len(txt) + 10
        o.append(k.nine(f"cola_pestana_{st}", x, 562, wd, 40,
                        k.icon(ic, 0, 1, 18, p["ocre"]) + f'<div class="t" style="left:26px;top:0;font-size:14.5px;color:{k.p[f"cola_pestana_{st}"]["color_texto"]}">{esc(txt)}</div>', pad=True))
        o.append(label(x, 610, f"cola_pestana_{st}", 220))
    o.append(k.nine("cola_paso", 740, 571, 70, 22, '<div class="t" style="left:0;right:0;top:2px;text-align:center;font-weight:500;font-size:11.5px;letter-spacing:.12em;color:#e6b46e">1 DE 2</div>'))
    o.append(label(740, 610, "cola_paso", 120))
    o.append(head(40, 654, "5 · «Lo que toca» y «Cómo»"))
    o.append(k.nine("toca_marco", 40, 690, 260, 70))
    o.append(label(40, 768, "toca_marco", 200))
    for i, st in enumerate(("normal", "encima", "pulsado")):
        x = 330 + i * 100
        o.append(k.nine(f"boton_como_{st}", x, 700, 62, 26, f'<div class="t" style="left:0;right:0;top:3px;text-align:center;font-size:13px;color:{k.p[f"boton_como_{st}"]["color_texto"]}">Cómo</div>'))
        o.append(label(x, 734, st, 90))
    o.append(k.nine("boton_secundario_normal", 676, 704, 120, 40, '<div class="t" style="left:0;right:0;top:9px;text-align:center;font-size:15px">Zonas</div>'))
    o.append(k.nine("resalta_aro", 676 - 16, 704 - 16, 152, 72))
    o.append(label(640, 768, "resalta_aro (late sobre el botón)", 220))
    o.append(head(40, 810, "6 · «¿Por qué?» plegado y abierto"))
    o.append(k.icon("ic_plegado_24", 40, 852, 16, p["ambar"]) + f'<div class="t" style="left:62px;top:846px;font-size:15px;color:{p["ambar"]}">¿Por qué?</div>')
    o.append(label(40, 880, "plegado (ic_plegado)", 160))
    o.append(k.nine("porque_encima", 220, 844, 130, 30) + k.icon("ic_abierto_24", 226, 851, 16, p["ambar"])
             + f'<div class="t" style="left:248px;top:846px;font-size:15px;color:{p["ambar"]}">¿Por qué?</div>')
    o.append(label(220, 880, "encima / abierto (porque_encima, ic_abierto)", 220))
    o.append(k.nine("porque_fondo", 480, 840, 480, 70, f'<div class="ab" style="left:0;top:0;font-size:13.5px;line-height:18px;color:{p["texto_suave"]};white-space:pre">Nadie lo oyó. Ha llovido de noche: no quedan huellas.\nLo más probable es que lleguen tarde…</div>', pad=True))
    o.append(label(480, 918, "porque_fondo: el texto de hoy, tal cual", 400))
    # Icons ----------------------------------------------------------------------------------------------------
    o.append(head(40, 966, "7 · Iconos nuevos de la tarjeta (48 y 24 px, blancos: se tiñen)"))
    new = [x for x in doc["piezas"] if x.get("grupo") == "tarjeta" and not x["nombre"].endswith("_24")]
    for i, x in enumerate(new):
        col, row = i % 7, i // 7
        bx, by = 40 + col * 136, 1004 + row * 118
        o.append(k.icon(x["nombre"], bx + 10, by, 48, p["texto"]))
        o.append(k.icon(x["nombre"] + "_24", bx + 70, by + 12, 24, p["ocre"]))
        o.append(label(bx, by + 56, x["nombre"], 130, size=12))
    o.append(head(40, 1250, "Iconos del kit que la tarjeta ya usa"))
    reuse = [("ic_gente", "gente"), ("ic_comida", "comida"), ("ob_grano", "simiente"), ("ob_oveja", "ganado"),
             ("ic_lena", "leña"), ("ic_confianza", "confianza"), ("ic_prestigio", "prestigio"), ("ic_tiempo", "tiempo del día"),
             ("ic_pausa", "para el tiempo"), ("ic_v1", "el tiempo corre"), ("ic_defensa", "robo, defensa"),
             ("ic_asamblea", "asamblea"), ("ic_castro", "casas, castro"), ("ic_tarea", "obra")]
    for i, (nm, what) in enumerate(reuse):
        col, row = i % 7, i // 7
        bx, by = 40 + col * 136, 1288 + row * 96
        o.append(k.icon(nm, bx + 10, by, 40, p["texto_suave"]))
        o.append(label(bx, by + 46, f"{nm} · {what}", 130, size=12))
    o.append(label(40, 1500, "Piezas propias, dibujadas en tools/render/interfaz_kit.py (decision_cards, CARD_ICONS); "
                   "nada calcado de otros juegos. Las palabras de las tarjetas de ejemplo son provisionales [→ IRIA] "
                   "(interfaz-decidir.md §4.3, P1806).", 960, size=13))
    # Right: the card assembled at 1:1. -----------------------------------------------------------------------
    rx = 1060
    s = SPEC
    o.append(f'<div class="ab" style="left:{rx}px;top:0;width:{W - rx}px;height:{H}px;overflow:hidden;'
             f'background:url(file://{WORLD}) -900px 0/2773px 2015px no-repeat"></div>')
    o.append(f'<div class="ab" style="left:{rx}px;top:0;width:{W - rx}px;height:{H}px;background:rgba(10,7,4,.38)"></div>')
    o.append(head(rx + 30, 24, "8 · La tarjeta montada (1:1, medidas de tarjetas-unreal.md)"))
    robo = {"icon": "ic_defensa", "title": "Se llevan una vaca", "time": "parado", "step": "1 de 2 · esta noche",
            "situation": "Nadie lo oyó: se llevaron la vaca de los de Vecius. Con esta lluvia no quedarán huellas.",
            "sit_lines": 2,
            "chips": [("ic_sin_huellas", "sin huellas", "aviso"), ("ic_gente", "pueden ir 2–8", "normal"),
                      ("ic_encabeza", "encabeza Alluquius", "encima")],
            "buttons": [{"verb": "Ir ya", "then": "seguramente tarde; si no, igualados", "default": True},
                        {"verb": "Juntar a cinco", "then": "casi seguro tarde; más fuertes"},
                        {"verb": "Dejarlo", "then": "nadie sale; Vecius lo reclamará"}],
            "default": "Alluquius y Vecius salen al alba."}
    cx = W - s["card_right"] - s["card_w"]
    html_card, h1 = card(k, robo, cx, 70, labels, hover=1)
    o.append(html_card)
    o.append(tabs(k, [("ic_defensa", "Si los alcanzáis", "para"), ("ic_asamblea", "Asamblea de verano", "normal"),
                      ("ic_castro", "La obra de Burnus", "normal"), ("ic_comida", "Boutius no llega", "normal")],
                  cx, 70 + s["tab_top"]))
    # measures, outside the card
    o.append(label(cx, 70 + h1 + 6, f"ancho {s['card_w']} · relleno {s['pad']} · botones {s['btn_h']} de alto, hueco {s['btn_gap']} · "
                   f"alto {h1} (sale de las filas; «encima» y el halo sobre «Juntar a cinco»)", s["card_w"], "#ffc98a"))
    reserva = {"icon": "ic_comida", "title": "Los de Boutius no llegan", "time": "corre",
               "situation": "Les queda grano para unas tres semanas y la siega es en julio.", "sit_lines": 1,
               "chips": [("ic_comida", "escasez", "aviso"), ("ic_gente", "3 en casa", "normal"), ("ic_parientes", "Camalus", "encima")],
               "buttons": [{"verb": "Prestarles", "then": "nadie tiene de sobra", "off": True},
                           {"verb": "Abrir la reserva", "then": "cuesta prestigio"},
                           {"verb": "Esperar", "then": "piden a sus parientes", "default": True}],
               "default": "piden a sus parientes esta semana."}
    why = ("Boutius (3 en casa): ESCASEZ. No llega a la siega.\n"
           "  Comida: unos 60 kg; lo justo hasta la siega, unos 250 kg.\n"
           "  Parientes: Camalus (JUSTO POR AHORA), Vecius (SUFICIENTE).\n"
           "Prestar: ninguna casa tiene de sobra sin quedarse corta.\n"
           "Abrir la reserva: cuesta 10 de prestigio (tienes 30).\n"
           "Si esperas, piden a sus parientes el próximo repaso.\n"
           "[el texto largo de hoy, tal cual: lo escribe el núcleo]")
    y2 = 70 + h1 + 60
    html2, h2 = card(k, reserva, cx, y2, labels, open_text=why)
    o.append(html2)
    o.append(label(cx, y2 + h2 + 6, f"«¿Por qué?» abierto (porque_fondo, alto máx. {s['why_max']}); «Prestarles» en gris con su porqué; "
                   "«Esperar» es lo que harán", s["card_w"], "#ffc98a"))
    # «Lo que toca» in the free top-left corner of the right column, at its own size.
    t = todo(k, [("ic_castro", "Techo: 0 de 9 casas · hasta noviembre"), ("ic_lena", "Leña: para 10 días"),
                 ("ic_asamblea", "Asamblea: mañana, 3 cosas")], labels, lit=1)
    o.append(f'<div class="ab" style="left:{rx + 30 - s["todo_x"]}px;top:{y2 + h2 + 70 - s["todo_y"]}px">{t}</div>')
    o.append(label(rx + 30, y2 + h2 + 70 + 150, f"«Lo que toca»: ancho {s['todo_w']}, filas de {s['todo_row']}, «Cómo» {s['como_w']} × {s['como_h']} "
                   "(con el ratón encima, el de la leña)", 520, "#ffc98a"))
    page = (f"<!doctype html><html><head><meta charset='utf-8'><style>{css(FONTS)} body{{width:{W}px}}</style></head>"
            f"<body><div id='stage' style='width:{W}px;height:{H}px'>{''.join(o)}</div></body></html>")
    scratch = tempfile.mkdtemp(prefix="tarjetas_kit_")
    path = os.path.join(scratch, "tarjetas.html")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(page)
    jobs = os.path.join(scratch, "t.json")
    json.dump([{"html": path, "out": OUT, "w": W, "scale": 1}], open(jobs, "w"))
    env = dict(os.environ, NODE_PATH=subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip())
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), jobs], check=True, env=env)
    print(OUT)


if __name__ == "__main__":
    main()
