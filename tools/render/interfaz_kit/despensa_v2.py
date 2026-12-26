"""Mock-up of the larder v2 (decision 0084; docs/diseno/despensa-v2.md §7.2, X1-X3) with the real numbers of the
dumps of galsim_texto («despensa exportar», D0-D2: tools/render/interfaz_kit/despensa_volcado_*.json, seed 42, no
orders). Built only with the pieces of the kit (game/Fuentes/Interfaz, interfaz_kit.py) and the charts as Unreal will
draw them (lines and boxes with the «despensa_v2.graficas» of the manifest). Every number comes from the dump; where the
mock-up has to compute something the núcleo does not give yet (the month to come, the per-thing sums of the castro),
the caption says so.

  python3 tools/render/interfaz_kit/despensa_v2.py [--tmp DIR]     # docs/capturas/interfaz/despensa-v2-*.jpg

Needs node with playwright (the Chromium of the kit), Pillow.
"""
import argparse
import html
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
KIT = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
OUT = os.path.join(ROOT, "docs", "capturas", "interfaz")
sys.path.insert(0, HERE)
import laminas as L  # noqa: E402

W, H = L.STAGE_W, L.STAGE_H
STATES = ["escasez", "justo_por_ahora", "suficiente", "para_un_ano_malo", "sobra"]
PIECE_KEY = {"escasez": "escasez", "justo_por_ahora": "justo", "suficiente": "suficiente",
             "para_un_ano_malo": "ano_malo", "sobra": "sobra", "sin_estado": "sin"}
# The words: the state as the text writes it (larder_text.cpp state_word, Iria 22-12), in small caps on screen; the
# long one for the mouse (despensa-v2.md §11.1, Iria §12); the castro's food after «comida» (food_state_phrase).
WORD = {"escasez": "Escasez", "justo_por_ahora": "Justo por ahora", "suficiente": "Suficiente",
        "para_un_ano_malo": "Para un año malo", "sobra": "Sobra"}
LONG = {"escasez": "Se acaba en unas semanas", "justo_por_ahora": "No llega a la siega, pero sí a las próximas semanas",
        "suficiente": "Llega a la siega", "para_un_ano_malo": "Llega a la siega y aguantaría una mala cosecha",
        "sobra": "Le sobra: podría dar o cambiar"}
ROMAN = ["I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"]
MONTH_DAYS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
MONTH_WORD = ["enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre",
              "noviembre", "diciembre"]
CLASSES = ["escanda", "cebada", "mijo", "panizo", "habas", "carne", "leche", "monte"]
CLASS_WORD = {"escanda": "escanda", "cebada": "cebada", "mijo": "mijo", "panizo": "panizo", "habas": "habas",
              "carne": "carne", "leche": "leche", "monte": "del monte"}


def esc(s):
    return html.escape(str(s), quote=False)


def thousands(n):
    s = str(abs(int(n)))
    out = ""
    while len(s) > 3:
        out = "\u202f" + s[-3:] + out
        s = s[:-3]
    return ("−" if n < 0 else "") + s + out


class Calendar:
    """World day -> date, anchored on the dump (its «fecha» is its «dia_mundo»)."""

    def __init__(self, dump):
        day, month, year = dump["fecha"].split(" de ")[0], dump["fecha"].split(" de ")[1], dump["fecha"].split(" de ")[2]
        self.year0 = int(year.split()[0])
        m = MONTH_WORD.index(month)
        self.doy0 = sum(MONTH_DAYS[:m]) + int(day) - 1
        self.day0 = dump["dia_mundo"]

    def date(self, day):
        k = self.doy0 + day - self.day0
        year = self.year0 - (k // 365)          # years before Christ count down
        k %= 365
        m = 0
        while k >= MONTH_DAYS[m]:
            k -= MONTH_DAYS[m]
            m += 1
        return k + 1, m, year

    def long(self, day):
        d, m, y = self.date(day)
        return f"{d} de {MONTH_WORD[m]} de {y}"

    def short(self, day):
        d, m, _ = self.date(day)
        return f"{d}-{ROMAN[m]}"


# ------------------------------------------------------------------ data
def load(name):
    d = json.load(open(os.path.join(HERE, f"despensa_volcado_{name}.json"), encoding="utf-8"))
    # v5 (P1440): «holgura_visto» per house; older dumps lack it, so regenerate them with guion_despensa.txt
    if d.get("version", 0) < 5:
        sys.exit(f"despensa_volcado_{name}.json is version {d.get('version')}: regenerate it (guion_despensa.txt)")
    return d


def siega_days(dumps):
    out = set()
    for d in dumps:
        for c in d["casas"]:
            out.update(x["dia_mundo"] for x in c["historia"] if x["siega"])
        for ln in d.get("lineas", []):
            out.update(x["dia_mundo"] for x in ln["semanal"] + ln["diaria"] if x["siega"])
    return sorted(out)


def castro_series(dump, kind):
    """The castro's food in days of food of the whole castro (a full ration), with its four lines (C, J, M, S) in
    the same unit: «historia_castro» over the sum of the needs of the houses that day (lineas)."""
    need = {}
    for ln in dump["lineas"]:
        for w in ln[kind]:
            need[w["dia_mundo"]] = need.get(w["dia_mundo"], 0) + w["necesidad_dia_kcal"]
    out = []
    for w in dump["historia_castro"][kind]:
        n = need[w["dia_mundo"]]
        out.append((w["dia_mundo"], w["comida_kcal"] / n, [r / n for r in w["rayas_kcal"]], w["estado"]))
    return out


def house_by_line(dump):
    names = {c["id"]: c for c in dump["casas"]}
    return {ln["id"]: names.get(ln["casa"]) for ln in dump["lineas"]}


def state_counts(dump, kind, days):
    rows = []
    for day in days:
        cnt = dict.fromkeys(STATES, 0)
        for ln in dump["lineas"]:
            for w in ln[kind]:
                if w["dia_mundo"] == day:
                    cnt[w["estado"]] += 1
        rows.append((day, cnt))
    return rows


def pulls(dump, kind, d0, d1):
    """«Quién tira del total»: what each house gained or lost above what it needs (food minus lo justo) between d0 and
    d1, in kcal; the mock-up shows it in kg with the castro's kg per kcal of the dump (the núcleo gives kcal)."""
    houses = house_by_line(dump)
    out = []
    for ln in dump["lineas"]:
        pts = {w["dia_mundo"]: w for w in ln[kind]}
        if d0 not in pts or d1 not in pts:
            continue
        a, b = pts[d0], pts[d1]
        delta = (b["comida_kcal"] - b["rayas_kcal"][1]) - (a["comida_kcal"] - a["rayas_kcal"][1])
        out.append((houses[ln["id"]]["nombre"], delta))
    return sorted(out, key=lambda x: x[1])


def projection(dump, days=30):
    """The month to come, as a SAMPLE until D3 (larder_projection in the núcleo): below, eating a full ration with
    nothing coming in; above, the núcleo's own forecast of today (the day the food runs out with the milk and meat it
    expects, «se_acaba_dia_mundo»). In days of food of the castro."""
    cc = dump["castro_comida"]
    need = dump["comunes"]["necesidad_dia_kcal"]
    k = cc["comida_kcal"]
    left = max(1, cc["se_acaba_dia_mundo"] - dump["dia_mundo"])
    rate_hi = k / left
    lo = [(dump["dia_mundo"] + t, (k - need * t) / need) for t in range(days + 1)]
    hi = [(dump["dia_mundo"] + t, (k - rate_hi * t) / need) for t in range(days + 1)]
    return lo, hi


def state_of(value, lines):
    c, j, m, s = lines
    return "escasez" if value < c else "justo_por_ahora" if value < j else "suficiente" if value < m else \
        "para_un_ano_malo" if value < s else "sobra"


# ------------------------------------------------------------------ drawing helpers
class Draw:
    def __init__(self, k, pal):
        self.k = k
        self.pal = pal

    def col(self, state):
        return self.pal["est_" + PIECE_KEY[state]]

    def shape(self, state, size=16, dudoso=False, style="vertical-align:-3px;margin-right:6px"):
        name = f"estado_{PIECE_KEY[state]}{'_dudoso' if dudoso else ''}_{size}"
        return f'<img src="{self.k.url(name)}" width="{size}" height="{size}" style="{style}">'

    def shape_at(self, state, x, y, size=16):
        return self.k.img(f"estado_{PIECE_KEY[state]}_{size}", x, y, size, size)

    def tabs(self, labels, active, x, y, small=False):
        """Filter tabs (filtro_*): a row of pills; «active» is a set of labels."""
        o, cx = [], x
        for lab in labels:
            st = "activo" if lab in active else "normal"
            w = int(len(lab) * (6.9 if small else 7.4)) + 26
            col = self.k.p[f"filtro_{st}"]["color_texto"]
            o.append(self.k.nine(f"filtro_{st}", cx, y, w, 24,
                                 f'<div class="t" style="left:0;right:0;top:2px;text-align:center;font-size:13px;'
                                 f'color:{col};{"font-weight:500" if st == "activo" else ""}">{esc(lab)}</div>'))
            cx += w + 6
        return "".join(o), cx

    def crumbs(self, parts, x, y):
        sep = f'<img src="{self.k.url("miga_separador")}" width="12" height="16" style="vertical-align:-3px;margin:0 8px">'
        items = []
        for i, p in enumerate(parts):
            last = i == len(parts) - 1
            items.append(f'<span style="color:{"#f6ecd8" if last else "#cbbb9e"};'
                         f'{"" if last else "text-decoration:underline;text-decoration-color:rgba(203,187,158,.35)"}">{esc(p)}</span>')
        return f'<div class="t" style="left:{x}px;top:{y}px;font-size:15px">{sep.join(items)}</div>'

    def five_bar(self, counts, x, y, w, h=8, hover=None):
        """The small bar of five of a card: how many houses in each state (tramo, tinted)."""
        total = sum(counts.values()) or 1
        o, cx = [], x
        for st in STATES:
            n = counts.get(st, 0)
            if not n:
                continue
            ww = w * n / total
            o.append(f'<div class="ab" style="left:{cx:.1f}px;top:{y}px;width:{max(ww - 2, 2):.1f}px;height:{h}px;'
                     f'border-radius:2px;background:{self.col(st)};{"outline:1.5px solid #fff6e4;outline-offset:1px" if hover == st else ""}"></div>')
            cx += ww
        return "".join(o)


def svg_open(w, h):
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" style="overflow:visible">'


def chart_a(dr, cal, series, x0, x1, w, h, marks=(), proj=None, today=None, unit="días", ymax=None,
            show_lines=True):
    """A · stock in time: the line over the five bands of the states (despensa-v2.md §4.2)."""
    pal = dr.pal
    pad_l, pad_b, pad_t = 44, 26, 28
    gw, gh = w - pad_l - 8, h - pad_b - pad_t
    pts = [p for p in series if x0 <= p[0] <= x1]
    top = ymax or max(max(p[1] for p in pts), max(p[2][1] for p in pts)) * 1.18
    if proj:
        top = max(top, max(v for _, v in proj[1]) * 1.1)
    X = lambda d: pad_l + gw * (d - x0) / (x1 - x0)
    Y = lambda v: pad_t + gh * (1 - min(max(v, 0), top) / top)
    o = [svg_open(w, h)]
    o.append(f'<defs><clipPath id="cl{id(series)}{x0}"><rect x="{pad_l}" y="{pad_t}" width="{gw}" height="{gh}"/></clipPath>'
             f'<pattern id="hatch" width="8" height="8" patternUnits="userSpaceOnUse"><image href="{dr.k.url("franja_prevision")}" '
             f'width="8" height="8"/></pattern></defs>')
    o.append(f'<g clip-path="url(#cl{id(series)}{x0})">')
    # the five bands, from the lines of each point (they move with the year: lo justo falls as the harvest nears)
    bands = [p for p in series if x0 - 8 <= p[0] <= x1 + 8]
    for k, st in enumerate(STATES):
        lower = [(X(d), Y(0 if k == 0 else r[k - 1])) for d, _, r, _ in bands]
        upper = [(X(d), Y(top * 2 if k == 4 else r[k])) for d, _, r, _ in bands]
        poly = " ".join(f"{a:.1f},{b:.1f}" for a, b in upper + lower[::-1])
        o.append(f'<polygon points="{poly}" fill="{dr.col(st)}" fill-opacity=".13"/>')
    if show_lines:
        for k, dash, col in ((1, "", pal["texto"]), (2, "2 3", pal["texto"])):
            path = " ".join(f"{'M' if i == 0 else 'L'}{X(d):.1f} {Y(r[k]):.1f}" for i, (d, _, r, _) in enumerate(bands))
            o.append(f'<path d="{path}" fill="none" stroke="{col}" stroke-opacity=".55" stroke-width="1.2" '
                     f'{f"stroke-dasharray=\"{dash}\"" if dash else ""}/>')
    # horizontal grid and the axis
    o.append("</g>")
    nice = [1, 2, 5, 10, 20, 25, 50, 100, 200, 250, 500, 1000, 2000, 5000]
    stepv = next(s for s in nice if top / s <= 5)
    v = 0
    while v <= top:
        o.append(f'<line x1="{pad_l}" x2="{pad_l + gw}" y1="{Y(v):.1f}" y2="{Y(v):.1f}" stroke="{pal["texto"]}" stroke-opacity=".08"/>')
        o.append(f'<text x="{pad_l - 6}" y="{Y(v) + 4:.1f}" text-anchor="end" font-size="11.5" fill="{pal["texto_suave"]}">{thousands(v)}</text>')
        v += stepv
    o.append(f'<text x="{pad_l - 6}" y="{pad_t - 12}" text-anchor="end" font-size="11.5" fill="{pal["texto_suave"]}" font-style="italic">{esc(unit)}</text>')
    # month ticks
    d = x0
    short = x1 - x0 <= 75
    while d <= x1:
        dd, m, y = cal.date(d)
        if dd == 1 or (short and dd in (8, 15, 22)):
            lab = ROMAN[m] if dd == 1 else f"{dd}"
            if dd == 1 and m == 0 and gw > 600:
                lab += f" · {y} a. C."
            o.append(f'<line x1="{X(d):.1f}" x2="{X(d):.1f}" y1="{pad_t + gh}" y2="{pad_t + gh + 4}" stroke="{pal["texto_suave"]}" stroke-opacity=".5"/>')
            o.append(f'<text x="{X(d) + 3:.1f}" y="{pad_t + gh + 17}" font-size="11.5" fill="{pal["texto_suave"]}"'
                     f'{" font-weight=\"500\"" if dd == 1 else ""}>{lab}</text>')
        d += 1
    # marks: a thin line with its icon on top
    for md, kind, label in marks:
        if not x0 <= md <= x1:
            continue
        o.append(f'<line x1="{X(md):.1f}" x2="{X(md):.1f}" y1="{pad_t}" y2="{pad_t + gh}" stroke="{pal["texto_suave"]}" stroke-opacity=".45" stroke-dasharray="1 2"/>')
    o.append(f'<line x1="{pad_l}" x2="{pad_l + gw}" y1="{pad_t + gh}" y2="{pad_t + gh}" stroke="{pal["texto_suave"]}" stroke-opacity=".35"/>')
    # the projection: a band that opens, hatched, with dashed edges
    if proj:
        lo, hi = proj
        poly = " ".join(f"{X(a):.1f},{Y(b):.1f}" for a, b in hi) + " " + " ".join(f"{X(a):.1f},{Y(b):.1f}" for a, b in lo[::-1])
        o.append(f'<polygon points="{poly}" fill="{pal["texto"]}" fill-opacity=".12"/>')
        o.append(f'<polygon points="{poly}" fill="url(#hatch)" opacity=".35"/>')
        for edge in (lo, hi):
            path = " ".join(f"{'M' if i == 0 else 'L'}{X(a):.1f} {Y(b):.1f}" for i, (a, b) in enumerate(edge))
            o.append(f'<path d="{path}" fill="none" stroke="{pal["texto"]}" stroke-opacity=".8" stroke-width="1.2" stroke-dasharray="5 4"/>')
        # the lines ahead, kept as today's (the mock-up does not move them)
        last = series[-1]
        for k in (1, 2):
            o.append(f'<line x1="{X(lo[0][0]):.1f}" x2="{X(lo[-1][0]):.1f}" y1="{Y(last[2][k]):.1f}" y2="{Y(last[2][k]):.1f}" '
                     f'stroke="{pal["texto"]}" stroke-opacity=".3" stroke-width="1" stroke-dasharray="{"" if k == 1 else "2 3"}"/>')
    # the line of what there is
    path = " ".join(f"{'M' if i == 0 else 'L'}{X(d):.1f} {Y(v):.1f}" for i, (d, v, _, _) in enumerate(pts))
    o.append(f'<path d="{path}" fill="none" stroke="{pal["texto"]}" stroke-width="2" stroke-linejoin="round"/>')
    if len(pts) < 80:
        for d, v, _, st in pts:
            o.append(f'<circle cx="{X(d):.1f}" cy="{Y(v):.1f}" r="2.6" fill="{dr.col(st)}" stroke="#120d09" stroke-width=".8"/>')
    if today:
        o.append(f'<line x1="{X(today):.1f}" x2="{X(today):.1f}" y1="{pad_t - 4}" y2="{pad_t + gh}" stroke="{pal["ambar"]}" stroke-opacity=".8" stroke-width="1.2"/>')
    o.append("</svg>")
    # icons of the marks and of today, as kit pieces over the svg (tinted)
    icons = []
    for md, kind, label in marks:
        if x0 <= md <= x1:
            icons.append(dr.k.icon(f"marca_{kind}", X(md) - 10, pad_t - 25, 20, pal["ocre"]))
    if today:
        icons.append(dr.k.icon("marca_hoy", X(today) - 9, pad_t - 24, 18, pal["ambar"]))
    return "".join(o), icons, (X, Y, pad_l, pad_t, gw, gh)


def chart_d(dr, cal, rows, castro_states, x0, x1, w, h, marks=()):
    """D · the castro as a whole: how many houses in each state, stacked in time; above, the castro's own state."""
    pal = dr.pal
    pad_l, pad_b, pad_t = 30, 26, 30
    gw, gh = w - pad_l - 8, h - pad_b - pad_t
    total = max(sum(c.values()) for _, c in rows)
    X = lambda d: pad_l + gw * (d - x0) / (x1 - x0)
    Y = lambda v: pad_t + gh * (1 - v / total)
    o = [svg_open(w, h)]
    acc = [0] * len(rows)
    for st in STATES:
        lower = [(X(d), Y(acc[i])) for i, (d, _) in enumerate(rows)]
        for i, (_, c) in enumerate(rows):
            acc[i] += c[st]
        upper = [(X(d), Y(acc[i])) for i, (d, _) in enumerate(rows)]
        poly = " ".join(f"{a:.1f},{b:.1f}" for a, b in upper + lower[::-1])
        o.append(f'<polygon points="{poly}" fill="{dr.col(st)}" fill-opacity=".78" stroke="#120d09" stroke-opacity=".35" stroke-width=".6"/>')
    for v in range(0, total + 1, 3):
        o.append(f'<text x="{pad_l - 6}" y="{Y(v) + 4:.1f}" text-anchor="end" font-size="11.5" fill="{pal["texto_suave"]}">{v}</text>')
    o.append(f'<text x="{pad_l - 6}" y="{pad_t - 16}" text-anchor="end" font-size="11.5" fill="{pal["texto_suave"]}" font-style="italic">casas</text>')
    # the castro's state: a thin ribbon above the area
    for i, (d, st) in enumerate(castro_states):
        if i + 1 < len(castro_states):
            o.append(f'<rect x="{X(d):.1f}" y="{pad_t - 9}" width="{X(castro_states[i + 1][0]) - X(d) + .5:.1f}" height="5" '
                     f'fill="{dr.col(st)}"/>')
    d = x0
    while d <= x1:
        dd, m, y = cal.date(d)
        if dd == 1:
            lab = ROMAN[m] + (f" · {y} a. C." if m == 0 else "")
            o.append(f'<text x="{X(d) + 3:.1f}" y="{pad_t + gh + 17}" font-size="11.5" fill="{pal["texto_suave"]}">{lab}</text>')
            o.append(f'<line x1="{X(d):.1f}" x2="{X(d):.1f}" y1="{pad_t + gh}" y2="{pad_t + gh + 4}" stroke="{pal["texto_suave"]}" stroke-opacity=".5"/>')
        d += 1
    for md, kind, _ in marks:
        if x0 <= md <= x1:
            o.append(f'<line x1="{X(md):.1f}" x2="{X(md):.1f}" y1="{pad_t}" y2="{pad_t + gh}" stroke="#fff6e4" stroke-opacity=".55" stroke-dasharray="1 2"/>')
    o.append("</svg>")
    icons = [dr.k.icon(f"marca_{kind}", X(md) - 10, pad_t - 32 + 0, 20, pal["ocre"]) for md, kind, _ in marks if x0 <= md <= x1]
    return "".join(o), icons


def pull_bars(dr, items, w, kg_per_kcal):
    """«Quién tira del total»: diverging bars, the ones that pulled down on the left."""
    pal = dr.pal
    vals = [(n, v * kg_per_kcal) for n, v in items]
    big = max(abs(v) for _, v in vals) or 1
    mid = w * 0.5
    half = w * 0.5 - 58
    o = []
    for i, (n, v) in enumerate(vals):
        y = i * 24
        bw = half * abs(v) / big
        col = dr.col("escasez") if v < 0 else dr.col("para_un_ano_malo")
        x = mid - bw if v < 0 else mid
        o.append(f'<div class="ab" style="left:{x:.1f}px;top:{y + 4}px;width:{max(bw, 1.5):.1f}px;height:14px;border-radius:2px;'
                 f'background:{col};opacity:.85"></div>')
        num = f"{'+' if v > 0 else ''}{thousands(round(v / 10) * 10)} kg"
        if v < 0:
            o.append(f'<div class="t" style="left:{x - 8 - 200:.1f}px;width:200px;text-align:right;top:{y + 1}px;font-size:13px">'
                     f'{esc(n)} <span style="color:{pal["texto_suave"]}">{num}</span></div>')
        else:
            o.append(f'<div class="t" style="left:{x + bw + 8:.1f}px;top:{y + 1}px;font-size:13px">{esc(n)} '
                     f'<span style="color:{pal["texto_suave"]}">{num}</span></div>')
    o.append(f'<div class="ab" style="left:{mid - .5}px;top:-4px;width:1px;height:{len(vals) * 24 + 6}px;background:{pal["texto_suave"]};opacity:.5"></div>')
    return "".join(o), len(vals) * 24


# ------------------------------------------------------------------ plates
def top_bar(dr, dump, extra=""):
    k = dr.k
    o = [k.img("barra_arriba", 0, 0, W, 66)]
    tint = "#f1e7d3"
    d, m, y = Calendar(dump).date(dump["dia_mundo"])
    season = "otoño" if m in (8, 9, 10) and not (m == 8 and d < 22) else "verano" if m in (6, 7, 8) else "invierno" if m in (11, 0, 1) else "primavera"
    o.append(k.icon("ic_estacion", 96, 19, 26, tint))
    o.append(f'<div class="t big" style="left:132px;top:9px;font-size:21px">{esc(season.upper())}</div>')
    o.append(f'<div class="t sub" style="left:133px;top:37px">{esc(dump["fecha"])}</div>')
    barra = dump["texto"]["barra"].removeprefix("Despensa: ").rstrip(".").split(" · ")
    o.append(k.icon("ic_comida", 336, 19, 26, tint))
    st = dump["castro_comida"]["estado"]
    o.append(f'<div class="t big" style="left:370px;top:9px;font-size:20px">{dr.shape(st)}{esc(barra[0][0].upper() + barra[0][1:])}</div>')
    o.append(f'<div class="t sub" style="left:371px;top:38px;font-size:13px;color:#f1e7d3;text-shadow:0 0 3px #000,0 1px 2px #000">'
             f'{esc(" · ".join(barra[1:2]))}</div>')
    o.append(extra)
    return "".join(o)


def panel_head(dr, crumbs, tab="Despensa"):
    k = dr.k
    tabs = ""
    for t in ("Despensa", "Tratos"):
        on = t == tab
        tabs += (f'<span style="position:relative;display:inline-block;margin-right:28px;padding-bottom:7px;font-size:16px;'
                 f'color:{"#f6ecd8" if on else "#cbbb9e"}">{t}'
                 + (f'<img src="{k.url("pestana_activa")}" style="position:absolute;left:0;bottom:-2px;width:100%;height:5px">' if on else "")
                 + "</span>")
    return (k.icon("ic_castro", 0, 0, 22, "#e6b46e")
            + '<div class="t cap" style="left:32px;top:2px;font-size:14px;color:#e6b46e">Castro · Despensa</div>'
            + f'<div class="ab" style="left:220px;top:-2px">{tabs}</div>'
            + dr.crumbs(crumbs, 0, 34))


def cards(dr, dump, text_seed, open_card=None, hover=None):
    """The five cards of the castro (despensa-v2.md §5.2): icon, name, state word and shape, the key figure, the bar
    of five. Returns html of a row 1460 wide."""
    k, pal = dr.k, dr.pal
    cc = dump["castro_comida"]
    heads = {sp: sum(g["cabezas"] for c in dump["casas"] for g in c["ganado"] if g["especie"] == sp)
             for sp in ("vacas", "ovejas", "cabras", "cerdos")}
    herd_counts = dict.fromkeys(STATES, 0)
    for c in dump["casas"]:
        worst = min((g["estado"] for g in c["ganado"] if g["estado"] in STATES), key=STATES.index)
        herd_counts[worst] += 1
    lena = dump["comunes"]["lena"]
    barra = dump["texto"]["barra"].rstrip(".").split(" · ")
    seed_line = next((b for b in barra if "simiente" in b), "")
    seed_state = min((v["estado"] for v in dump["castro_simiente"].values()), key=STATES.index)
    lena_line = next(ln for ln in dump["texto"]["lo_comun"].splitlines() if "Leñera" in ln)
    mont_line = next(ln for ln in dump["texto"]["lo_comun"].splitlines() if "Montón" in ln).strip()
    cards_ = [
        ("ic_comida", "Comida", cc["estado"], [castro_food_words(dump),
                                               dump["casas"][0]["comida"]["veredicto"]], cc["casas_por_estado"]),
        ("ob_grano", "Simiente", seed_state, [seed_line or "todas las casas con su simiente"], text_seed),
        ("ob_oveja", "Ganado", dump["castro_ganado"]["estado"],
         [f"{heads['vacas']} vacas · {heads['ovejas']} ovejas", f"{heads['cabras']} cabras · {heads['cerdos']} cerdos"], herd_counts),
        ("ic_lena", "Leña", lena["estado"], [f"para {lena['dias']} días",
                                             "sobra: nadie tiene que ir a por leña" if "nadie tiene" in lena_line else ""], None),
        ("ic_piedra", "Obra", None, [mont_line.removeprefix("Montón: ")], None),
    ]
    o = []
    cw, gap = 280, 13
    for i, (ic, name, st, lines, counts) in enumerate(cards_):
        x = i * (cw + gap)
        opened = name == open_card
        inner = k.icon(ic, 0, 0, 26, pal["ocre"] if opened else pal["texto"])
        inner += f'<div class="t cap" style="left:36px;top:3px;font-size:15px;color:{pal["ocre"] if opened else pal["texto"]}">{esc(name)}</div>'
        if st:
            inner += f'<div class="t" style="left:0;top:36px;font-family:Marcellus SC;font-size:19px;color:#f6ecd8">{dr.shape(st, 28, style="vertical-align:-7px;margin-right:9px")}{esc(WORD[st])}</div>'
        else:
            inner += (f'<div class="t" style="left:0;top:36px;font-family:Marcellus SC;font-size:19px;color:{pal["texto_suave"]}">'
                      f'<img src="{k.url("estado_sin_28")}" width="28" height="28" style="vertical-align:-7px;margin-right:9px">nadie la pide</div>')
        for j, ln in enumerate(l for l in lines if l):
            inner += f'<div class="t sub" style="left:0;top:{76 + j * 19}px;font-size:13.5px;white-space:normal;width:{cw - 30}px;line-height:1.25">{esc(ln)}</div>'
        if counts:
            inner += dr.five_bar(counts, 0, 128, cw - 30, 8, hover=hover if i == 0 else None)
            n = sum(counts.values())
            parts = [f"{counts[s]} {WORD[s].lower()}" for s in STATES if counts.get(s)]
            inner += f'<div class="t" style="left:0;top:140px;font-size:11.5px;color:{pal["texto_suave"]}">{esc(" · ".join(parts))}</div>'
        name_box = "cristal_simple"
        o.append(k.nine(name_box, x, 0, cw, 168, inner, pad=True,
                        style="filter:brightness(1.25)" if opened else ""))
        if opened:
            o.append(f'<div class="ab" style="left:{x + 14}px;top:163px;width:{cw - 28}px;height:3px;background:{pal["ocre"]};border-radius:2px"></div>')
    return "".join(o)


def castro_food_words(dump):
    """The castro's food as the text table says it (row «Castro»: «unos 6100 kg y 1 kg de bellota …»), not the sum of
    the houses' rounded figures, which can differ (6110 against 6100 on 19-X-299)."""
    row = next(ln for ln in dump["texto"]["tabla"].splitlines() if ln.startswith(" Castro "))
    # QA 4 of the food (P1535-P1544): «Comida» in kg is with the acorns (LarderSystem::food_kg); say it, so the
    # acorns of «Qué hay» are not read as one more pile on top
    return row.removeprefix(" Castro").strip().split(" kg")[0] + " kg con la bellota"


def text_seed_counts(dump):
    """The seed of each house as the text table says it (its worst crop), the one voice the player sees."""
    counts = dict.fromkeys(STATES, 0)
    up = {"ESCASEZ": "escasez", "JUSTO POR AHORA": "justo_por_ahora", "SUFICIENTE": "suficiente",
          "PARA UN AÑO MALO": "para_un_ano_malo", "SOBRA": "sobra"}
    for c in dump["casas"]:
        row = next(ln for ln in dump["texto"]["tabla"].splitlines() if ln.startswith(f" {c['nombre']} ("))
        seed = row.split("bajo la norma")[-1]
        found = [up[w] for w in sorted(up, key=len, reverse=True) for _ in range(seed.count(w))]
        # «PARA UN AÑO MALO» contains no other word; «SUFICIENTE» none either: a plain count works
        worst = min(found, key=STATES.index) if found else "suficiente"
        counts[worst] += 1
    return counts


def plate_castro(dr, dump, cal, marks, scratch):
    k, pal = dr.k, dr.pal
    o = [top_bar(dr, dump)]
    px, py, pw, ph = 40, 84, 1520, 800
    tsc = text_seed_counts(dump)
    inner = panel_head(dr, ["Castro"])
    inner += f'<div class="ab" style="left:0;top:66px;width:1460px;height:170px">{cards(dr, dump, tsc, hover="sobra")}</div>'
    # tooltip over the «sobra» part of the food bar
    deocena = [c["nombre"] for c in dump["casas"] if c["comida"]["estado_visto"] == "sobra"]
    tip = (f'<b style="font-family:Marcellus SC;font-weight:400;font-size:15px">{dr.shape("sobra")}Sobra · {len(deocena)} casa</b><br>'
           f'{esc(LONG["sobra"])}.<br><span style="color:#cbbb9e">{esc(", ".join(deocena))} · pulsa para ver a quién le falta</span>')
    inner += k.nine("cristal_simple", 40, 240, 300, 74,
                    f'<div class="ab" style="left:0;top:0;font-size:13px;line-height:1.35;width:270px;white-space:normal">{tip}</div>', pad=True)
    inner += k.img("cursor_sobre", 252, 196, 28, 28)
    # D: the castro as a whole, last year
    days = [w["dia_mundo"] for w in dump["historia_castro"]["semanal"]]
    x1 = dump["dia_mundo"]
    x0 = x1 - 364
    sel = [d for d in days if d >= x0 - 7]
    rows = state_counts(dump, "semanal", sel)
    cst = [(w["dia_mundo"], w["estado"]) for w in dump["historia_castro"]["semanal"] if w["dia_mundo"] >= x0 - 7]
    y0 = 350
    inner += k.tile("sogueado_crema", 0, y0 - 24, 1460, 10)
    inner += f'<div class="t cap" style="left:0;top:{y0}px;font-size:14px;color:#e6b46e">El castro en conjunto · comida</div>'
    tabs, _ = dr.tabs(["Último mes", "Último año", "El mes que viene"], {"Último año"}, 300, y0 - 4)
    inner += tabs
    tabs2, _ = dr.tabs(["casas", "personas"], {"casas"}, 690, y0 - 4, small=True)
    inner += tabs2
    svg, icons = chart_d(dr, cal, rows, cst, x0 - 7 if sel[0] < x0 else x0, x1, 900, 330, marks)
    inner += f'<div class="ab" style="left:0;top:{y0 + 40}px;width:900px;height:330px">{svg}{"".join(icons)}</div>'
    # legend
    leg = "".join(f'<span style="margin-right:18px">{dr.shape(s)}{esc(WORD[s])}</span>' for s in STATES)
    inner += f'<div class="t" style="left:30px;top:{y0 + 376}px;font-size:13px;color:#e4d8c1">{leg}</div>'
    # who pulls
    d0 = min(sel)
    items = pulls(dump, "semanal", d0, days[-1])
    kgk = dump["castro_comida"]["kg"] / dump["castro_comida"]["comida_kcal"]
    bars, bh = pull_bars(dr, items, 500, kgk)
    inner += f'<div class="t cap" style="left:950px;top:{y0}px;font-size:14px;color:#e6b46e">Quién tira del total</div>'
    inner += (f'<div class="t" style="left:950px;top:{y0 + 26}px;font-size:13px;color:#cbbb9e;white-space:normal;width:500px">'
              f'Lo que ha ganado o perdido por encima de lo justo en este tiempo<br><span style="color:#a8987f">'
              f'(del {esc(cal.long(d0))} al {esc(cal.long(days[-1]))})</span></div>')
    inner += f'<div class="ab" style="left:950px;top:{y0 + 90}px;width:500px;height:{bh}px">{bars}</div>'
    inner += (f'<div class="t" style="left:950px;top:{y0 + 100 + bh}px;font-size:12.5px;color:#cbbb9e;white-space:normal;width:500px;line-height:1.3">'
              f'A la izquierda, las que han tirado hacia abajo; a la derecha, las que lo han sostenido. Pulsa una casa para ver cómo le ha ido.</div>')
    o.append(k.nine("panel_cristal", px, py, pw, ph, inner, pad=True))
    stage = f'<div id="stage" style="background-image:url(file://{scratch}/fondo-despensa.jpg)">{"".join(o)}</div>'
    tot = sum(v for _, v in items)
    hc = {w["dia_mundo"]: w for w in dump["historia_castro"]["semanal"]}
    castro_delta = (hc[days[-1]]["comida_kcal"] - hc[days[-1]]["rayas_kcal"][1]) - (hc[d0]["comida_kcal"] - hc[d0]["rayas_kcal"][1])
    cap = L.caption("Despensa v2 · el castro (maqueta X2 con datos reales; decisión 0084)", [
        f"<b>QUÉ ES</b>: la pestaña Despensa del botón Castro, sin categoría abierta (despensa-v2.md §3.2, nivel 1): las cinco "
        f"tarjetas y, debajo, la gráfica D del castro en conjunto con el filtro «Último año» y «Quién tira del total». El ratón "
        f"está sobre el tramo «sobra» de la tarjeta de la comida (la ayuda con la frase larga de Iria).",
        f"<b>DATOS</b>: {esc(os.path.basename(SRC['un_anio_mas']))} (semilla 42, sin órdenes, {esc(dump['fecha'])}, día "
        f"{dump['dia_partida']} de la partida; galsim_texto «despensa exportar»). La barra de arriba, la cifra de la comida "
        f"(la fila «Castro» de la tabla), la línea de la simiente, la leña y el montón son las frases del texto tal cual. "
        f"La gráfica D cuenta el estado de cada casa en las 52 fotos semanales («lineas»); la cinta fina de arriba es el "
        f"estado del castro («historia_castro»). Se ve el hambre de antes de la siega de 299 (junio–julio, la cinta en "
        f"escasez) y la siega.",
        f"<b>QUIÉN TIRA</b>: lo que tiene cada casa menos su lo justo, al final frente al principio (kcal del núcleo), pasado "
        f"a kg con los kg por kcal de la comida del castro de hoy (la maqueta; el núcleo dará la cifra en D5). Suma de las "
        f"casas: {thousands(round(tot * kgk))} kg; el castro: {thousands(round(castro_delta * kgk))} kg (DV11: cuadra con el "
        f"redondeo a 100 kcal de cada foto).",
        "<b>LO QUE NO ES</b>: no es Unreal (piezas del kit sobre HTML); el fondo es la previa de U1 (Blender). La simiente: "
        "desde el volcado v5, el estado del castro («castro_simiente») y la barrita leída de la tabla del texto dicen lo mismo."])
    return stage + cap


def plate_comida(dr, dump, cal, marks, scratch):
    k, pal = dr.k, dr.pal
    o = [top_bar(dr, dump)]
    px, py, pw, ph = 40, 84, 1520, 730
    inner = panel_head(dr, ["Castro", "Comida"])
    inner += f'<div class="ab" style="left:0;top:66px;width:1460px;height:170px">{cards(dr, dump, text_seed_counts(dump), open_card="Comida")}</div>'
    y0 = 270
    inner += k.tile("sogueado_crema", 0, y0 - 18, 1460, 10)
    # what there is (castro): the sum of the classes of the houses
    tot = {c: 0 for c in CLASSES}
    for c in dump["casas"]:
        for cl, kg in c["comida"]["por_clase_kg"].items():
            tot[cl] += kg
    need_day = dump["comunes"]["necesidad_dia_kcal"]
    leche_dias = sum(c["comida"]["por_clase_kcal"].get("leche", 0) for c in dump["casas"]) / need_day
    monte_dias = sum(c["comida"]["por_clase_kcal"].get("monte", 0) for c in dump["casas"]) / need_day
    # The total first (the text's row «Castro», with the acorns), then what it is made of, indented: the acorns are
    # one of its parts, never a pile beside it (QA 4 of the food, P1535-P1544; Iria). Milk and the wild, apart: they
    # are not in those kg (outside_comida).
    rows = [("comida", castro_food_words(dump).removesuffix(" con la bellota"))]
    for cl in ("escanda", "cebada", "mijo", "panizo", "habas", "carne"):
        if tot[cl]:
            rows.append(("\u00a0\u00a0· " + CLASS_WORD[cl], f"unos {thousands(round(tot[cl], -1))} kg"))
    bell = dump["castro_comida"]["bellota_kg"]
    rows.append(("\u00a0\u00a0· bellota", "casi nada" if bell <= 1 else f"unos {bell} kg"))
    rows.append(("leche · del monte", ("nada" if leche_dias < .5 else f"unos {round(leche_dias)} días") + " · " +
                 ("casi nada" if monte_dias < .5 else f"unos {round(monte_dias)} días")))
    res = dump["comunes"]["reserva_kcal"]
    rows.append(("reserva apartada", "nada apartado" if not res else f"{round(res / need_day)} días"))
    tab = "".join(f'<tr class="r"{" style=\'color:#f6ecd8;font-weight:600\'" if i == 0 else ""}><td style="width:150px">{esc(a)}</td>'
                  f'<td>{esc(b)}</td></tr>' for i, (a, b) in enumerate(rows))
    inner += f'<div class="t cap" style="left:0;top:{y0}px;font-size:14px;color:#e6b46e">Qué hay</div>'
    inner += f'<table class="d ab" style="left:0;top:{y0 + 30}px"><tr><th>Cosa</th><th>Cantidad (castro)</th></tr>{tab}</table>'
    inner += (f'<div class="t" style="left:0;top:{y0 + 44 + 27 * (len(rows) + 1)}px;font-size:12.5px;color:#cbbb9e;white-space:normal;width:270px;line-height:1.3">'
              f'En la comida va ya contada la bellota; la leche y lo del monte van aparte.<br>Pulsa una cosa para ver quién la tiene.</div>')
    # B: what each house has, stacked by things, kg
    bx = 290
    inner += f'<div class="t cap" style="left:{bx}px;top:{y0}px;font-size:14px;color:#e6b46e">Lo que tiene cada casa</div>'
    tabs, _ = dr.tabs(["kg", "por persona", "días de comida"], {"kg"}, bx + 240, y0 - 4, small=True)
    inner += tabs
    houses = sorted(dump["casas"], key=lambda c: (STATES.index(c["comida"]["estado_visto"]), -c["comida"]["kg"]))
    top = max(max(c["comida"]["kg"], c["comida"]["rayas_kg"][2]) for c in houses) * 1.08
    bw = 260
    spec = json.load(open(os.path.join(KIT, "manifiesto.json"), encoding="utf-8"))["despensa_v2"]["graficas"]["barras_B"]["por_cosas"]
    for i, c in enumerate(houses):
        y = y0 + 40 + i * 34
        cm = c["comida"]
        st = cm["estado_visto"]
        inner += (f'<div class="t" style="left:{bx}px;top:{y}px;font-size:13.5px">{dr.shape(st, dudoso=not cm["estado_seguro"])}'
                  f'{esc(c["nombre"])} ({c["personas"]})</div>')
        inner += f'<div class="t" style="left:{bx + 118}px;top:{y + 1}px;font-size:12.5px;color:#cbbb9e;font-family:Marcellus SC">{esc(WORD[st])}</div>'
        x = bx + 240
        for cl in CLASSES:
            kg = cm["por_clase_kg"].get(cl, 0)
            if not kg:
                continue
            ww = bw * kg / top
            inner += f'<div class="ab" style="left:{x:.1f}px;top:{y + 3}px;width:{max(ww - 1, 1):.1f}px;height:16px;background:{spec[cl if cl != "monte" else "del_monte"]};opacity:.92"></div>'
            x += ww
        # the acorns go inside the bar, as in «kg», «lo justo» and «el margen» (LarderSystem::food_kg): without them
        # the bar would stop short of the figure and the lines it is read against
        if cm.get("bellota_kg"):
            ww = bw * cm["bellota_kg"] / top
            inner += f'<div class="ab" style="left:{x:.1f}px;top:{y + 3}px;width:{max(ww - 1, 1):.1f}px;height:16px;background:{spec["bellota"]};opacity:.92"></div>'
            x += ww
        j = bx + 240 + bw * cm["rayas_kg"][1] / top
        m = bx + 240 + bw * cm["rayas_kg"][2] / top
        inner += f'<div class="ab" style="left:{j - 1:.1f}px;top:{y - 1}px;width:2px;height:24px;background:#f6ecd8"></div>'
        inner += f'<div class="ab" style="left:{m - 1:.1f}px;top:{y - 1}px;width:0;height:24px;border-left:2px dotted #f6ecd8"></div>'
        inner += f'<div class="t" style="left:{max(x, m) + 12:.0f}px;top:{y - 3}px;font-size:13px">{esc(cm["celda"])}</div>'
        # despensa-v2.md §2.5, 4 (P1440): the slack as the player sees it, never the exact holgura_kg
        if cm.get("holgura_visto"):
            inner += (f'<div class="t" style="left:{max(x, m) + 12:.0f}px;top:{y + 13}px;font-size:11.5px;color:#cbbb9e">'
                      f'{esc(cm["holgura_visto"])}</div>')
    yl = y0 + 40 + len(houses) * 34 + 2
    leg = "".join(f'<span style="margin-right:12px"><span style="display:inline-block;width:11px;height:11px;background:{spec[cl if cl != "monte" else "del_monte"]};'
                  f'margin-right:5px;vertical-align:-1px"></span>{CLASS_WORD[cl]}</span>' for cl in CLASSES[:6])
    leg += (f'<span style="margin-right:12px"><span style="display:inline-block;width:11px;height:11px;background:{spec["bellota"]};'
            f'margin-right:5px;vertical-align:-1px"></span>bellota</span>')
    inner += (f'<div class="t" style="left:{bx + 240}px;top:{yl}px;font-size:12.5px;color:#e4d8c1">{leg}</div>'
              f'<div class="t" style="left:{bx + 240}px;top:{yl + 22}px;font-size:12.5px;color:#e4d8c1">'
              f'<span>│ lo justo</span><span style="margin-left:14px">┆ el margen</span></div>')
    # A: the castro's food in time, last year and the month to come
    ax = 1000
    series = castro_series(dump, "semanal")
    x1 = dump["dia_mundo"]
    x0 = x1 - 364
    proj = projection(dump)
    svg, icons, _ = chart_a(dr, cal, series, x0, x1 + 30, 470, 330, marks=marks, proj=proj, today=x1, unit="días de comida")
    inner += f'<div class="t cap" style="left:{ax}px;top:{y0}px;font-size:14px;color:#e6b46e">Cómo va · comida del castro</div>'
    tabs, _ = dr.tabs(["Último mes", "Último año", "El mes que viene"], {"Último año", "El mes que viene"}, ax, y0 + 26, small=True)
    inner += tabs
    inner += f'<div class="ab" style="left:{ax - 10}px;top:{y0 + 64}px;width:470px;height:330px">{svg}{"".join(icons)}</div>'
    inner += (f'<div class="t" style="left:{ax}px;top:{y0 + 400}px;font-size:12px;color:#cbbb9e;white-space:normal;width:360px;line-height:1.3">'
              f'Sin contar robos, fuegos, tratos ni lo que decida la asamblea.</div>')
    o.append(k.nine("panel_cristal", px, py, pw, ph, inner, pad=True))
    stage = f'<div id="stage" style="background-image:url(file://{scratch}/fondo-despensa.jpg)">{"".join(o)}</div>'
    cap = L.caption("Despensa v2 · la comida abierta (maqueta X2 con datos reales)", [
        "<b>QUÉ ES</b>: el nivel 2 de despensa-v2.md §3.2: la tarjeta Comida pulsada, «Qué hay» del castro, la gráfica B "
        "(una barra por casa apilada por cosas, en kg, con su lo justo │ y su margen ┆, ordenadas por estado) y la A del "
        "castro (último año y el mes que viene). La ficha de una casa y la cosa en una casa (niveles 3 y 4) no van en esta "
        "lámina.",
        f"<b>DATOS</b>: {esc(os.path.basename(SRC['un_anio_mas']))}. Cada barra son los kg por clase de la casa "
        "(«por_clase_kg») más su bellota («bellota_kg»), la última, porque la comida ya la lleva dentro: la cifra, lo justo y el "
        "margen van en esos mismos kg (QA 4 de la comida, P1535–P1544). A la derecha, lo que cuenta la casa («celda», la cifra de la tabla del texto) y, debajo, su "
        "holgura como la ve el jugador («holgura_visto», volcado v5: «unos N kg por encima de lo justo» o «faltan unos N "
        "kg», nunca la cifra exacta). El estado es el que se ve («estado_visto»), el mismo que dice la tabla. «Qué hay» da "
        "arriba la comida del castro con la bellota (la fila «Castro» del texto) y, sangrado, de qué está hecha; la leche y "
        "lo del monte van aparte, en días, porque no entran en esos kg. Suma "
        "las clases de las casas y las redondea a decenas (maqueta: el redondeo del castro por cosa lo dará D4).",
        "<b>LA GRÁFICA A</b> va en días de comida del castro a ración entera, porque el volcado semanal trae kcal y no kg: "
        "así las franjas se leen solas (lo justo son los días que faltan para la siega). Línea continua, lo justo; de "
        "puntos, el margen. <b>El mes que viene es DE MUESTRA</b> hasta D3: abajo, comer a ración entera sin que entre nada; "
        "arriba, el «se acaba» que hoy calcula la despensa (con la leche y la carne previstas). La de verdad irá entre "
        "«si viene mal» y «si el tiempo acompaña».",
        "<b>LO QUE NO ES</b>: no es Unreal; fondo, la previa de U1 (Blender)."])
    return stage + cap


def plate_filtros(dr, dump, cal, marks, scratch):
    k, pal = dr.k, dr.pal
    o = [top_bar(dr, dump)]
    px, py, pw, ph = 40, 84, 1520, 800
    inner = panel_head(dr, ["Castro", "Comida"])
    x1 = dump["dia_mundo"]
    daily = castro_series(dump, "diaria")
    weekly = castro_series(dump, "semanal")
    proj = projection(dump)
    if dump["siega_dia_mundo"] > x1:
        marks = list(marks) + [(dump["siega_dia_mundo"], "siega", "siega")]
    views = [("Último mes", daily, x1 - 30, x1, None, "día a día"),
             ("Último año", weekly, x1 - 364, x1, None, "semana a semana"),
             ("El mes que viene", daily, x1 - 30, x1 + 30, proj, "el último mes y el que viene")]
    for i, (lab, ser, a, b, pr, how) in enumerate(views):
        y = 66 + i * 228
        active = {lab} if lab != "El mes que viene" else {"Último mes", "El mes que viene"}
        tabs, _ = dr.tabs(["Último mes", "Último año", "El mes que viene"], active, 0, y)
        inner += tabs
        inner += f'<div class="t sub" style="left:420px;top:{y + 3}px;color:#cbbb9e">{esc(how)} · en días de comida del castro</div>'
        top = max(max(p[1] for p in ser if a <= p[0] <= b), max(p[2][1] for p in ser if a <= p[0] <= b)) * 1.2
        svg, icons, (X, Y, *_r) = chart_a(dr, cal, ser, a, b, 800, 190, marks=marks, proj=pr, today=x1 if pr else None,
                                         unit="días", ymax=top)
        inner += f'<div class="ab" style="left:0;top:{y + 30}px;width:800px;height:190px">{svg}{"".join(icons)}</div>'
        if pr:
            lo, hi = pr
            last = ser[-1][2]
            s_lo, s_hi = state_of(lo[-1][1], last), state_of(hi[-1][1], last)
            words = WORD[s_lo].lower() if s_lo == s_hi else f"entre {WORD[s_lo].lower()} y {WORD[s_hi].lower()}"
            # left of the harvest mark when it falls inside the month (its icon sits at the top right)
            right = X(b) - (36 if any(x1 < md <= b for md, _, _ in marks) else 6)
            inner += (f'<div class="t" style="left:{right - 244:.0f}px;top:{y + 30 + 4}px;width:244px;text-align:right;font-size:12.5px;color:#f6ecd8">'
                      f'en un mes: {esc(words)}</div>')
    inner += (f'<div class="t" style="left:0;top:{66 + 3 * 228 - 6}px;font-size:12px;color:#cbbb9e">'
              f'Sin contar robos, fuegos, tratos ni lo que decida la asamblea.</div>')
    # right: two other categories opened, with their quantities
    rx = 860
    inner += f'<div class="ab" style="left:{rx - 24}px;top:60px;width:1px;height:700px;background:rgba(255,238,212,.18)"></div>'
    inner += dr.crumbs(["Castro", "Ganado"], rx, 66)
    rows = ""
    for sp, info in dump["castro_ganado"].items():
        if sp == "estado":
            continue
        heads = sum(g["cabezas"] for c in dump["casas"] for g in c["ganado"] if g["especie"] == sp)
        cnt = info["casas_por_estado"]
        parts = " · ".join(f"{cnt[s]} {WORD[s].lower()}" for s in STATES if cnt[s])
        rows += (f'<tr class="r"><td style="width:90px">{dr.shape(info["estado"])}{esc(sp)}</td><td style="width:70px">{heads}</td>'
                 f'<td style="width:140px;font-family:Marcellus SC;font-size:13px">{esc(WORD[info["estado"]])}</td>'
                 f'<td style="font-size:12.5px;color:#cbbb9e">{esc(parts)}</td></tr>')
    inner += f'<table class="d ab" style="left:{rx}px;top:100px"><tr><th>Qué hay</th><th>Cabezas</th><th>El castro</th><th>Casas</th></tr>{rows}</table>'
    # Iria 22-12: «nivel del castro» is jargon; the level is heads per consumption unit on the founding day (CastroFood::level).
    inner += (f'<div class="t" style="left:{rx}px;top:240px;font-size:12.5px;color:#cbbb9e;white-space:normal;width:640px;line-height:1.3">'
              f'Cabezas por boca, frente a las que tenía el castro al fundarse: escasez, menos de la cuarta parte; justo por ahora, menos de la mitad.</div>')
    inner += dr.crumbs(["Castro", "Simiente"], rx, 300)
    rows = ""
    sown = [c for c, i in dump["castro_simiente"].items() if i["estado"] == "sin_estado"]
    if sown:
        # the text's own words (larder table, «sembrados»): before the harvest, all the seed is in the fields
        names = sown[:-1] and ", ".join(sown[:-1]) + " y " + sown[-1] or sown[0]
        rows += (f'<tr class="r"><td colspan="4" style="width:600px">{dr.shape("sin_estado")}{esc(names)}: sembrados</td></tr>')
    for crop, info in dump["castro_simiente"].items():
        if info["estado"] == "sin_estado":
            continue
        kg = info["g"] / 1000
        cnt = info["casas_por_estado"]
        parts = " · ".join(f"{cnt[s]} {WORD[s].lower()}" for s in STATES if cnt[s])
        rows += (f'<tr class="r"><td style="width:90px">{dr.shape(info["estado"])}{esc(crop)}</td><td style="width:70px">{"unos " + str(round(kg, -1 if kg >= 50 else 0)).removesuffix(".0") + " kg" if kg >= 1 else "casi nada"}</td>'
                 f'<td style="width:140px;font-family:Marcellus SC;font-size:13px">{esc(WORD[info["estado"]])}</td>'
                 f'<td style="font-size:12.5px;color:#cbbb9e">{esc(parts)}</td></tr>')
    inner += f'<table class="d ab" style="left:{rx}px;top:334px"><tr><th>Qué hay</th><th>Cantidad</th><th>El castro</th><th>Casas</th></tr>{rows}</table>'
    seed_rows = rows.count('<tr class="r">')
    inner += (f'<div class="t" style="left:{rx}px;top:{334 + 26 * (seed_rows + 1) + 14}px;font-size:12.5px;color:#cbbb9e;white-space:normal;width:640px;line-height:1.3">'
              f'Cuatro estados, sin «sobra»: lo que pasa del margen vuelve a ser comida. Solo de su siega a su siembra; el resto del año, sembrada.</div>')
    inner += dr.crumbs(["Castro", "Leña"], rx, 560)
    lena = dump["comunes"]["lena"]
    inner += (f'<div class="t" style="left:{rx}px;top:594px;font-size:14px">{dr.shape(lena["estado"])}Leñera: para {lena["dias"]} días '
              f'<span style="font-family:Marcellus SC;margin-left:10px">{esc(WORD[lena["estado"]])}</span>'
              + (f'<span style="color:#cbbb9e;margin-left:10px">sobra: nadie tiene que ir a por leña</span>' if lena["estado"] == "sobra" else "")
              + '</div>')
    inner += (f'<div class="t" style="left:{rx}px;top:622px;font-size:12.5px;color:#cbbb9e">lo justo: {lena["rayas_dias"][1]} días · '
              f'el margen: {lena["rayas_dias"][2]} · sobra desde {lena["rayas_dias"][3]}</div>')
    o.append(k.nine("panel_cristal", px, py, pw, ph, inner, pad=True))
    stage = f'<div id="stage" style="background-image:url(file://{scratch}/fondo-despensa.jpg)">{"".join(o)}</div>'
    cap = L.caption("Despensa v2 · los filtros de tiempo y las otras categorías (maqueta X2 con datos reales)", [
        "<b>QUÉ ES</b>: la gráfica A de la comida del castro con los tres filtros de tiempo (despensa-v2.md §4.5): «Último "
        f"mes» día a día (las {len(daily)} fotos diarias del volcado), «Último año» semana a semana "
        f"({sum(1 for p in weekly if x1 - 364 <= p[0] <= x1)} de las {len(weekly)} semanales) y «El mes "
        "que viene» (el último mes y la franja de los 30 días siguientes, con el estado de sus dos bordes). A la derecha, "
        "Ganado, Simiente y Leña abiertos con sus cantidades.",
        f"<b>DATOS</b>: {esc(os.path.basename(SRC['julio']))} ({esc(dump['fecha'])}, semilla 42, sin órdenes; el último "
        "mes es junio); ganado y simiente, «castro_ganado» y «castro_simiente» (estado del castro y cuántas casas en cada "
        "estado); los puntos de las gráficas llevan el color del estado del castro ese día. El 30 de junio la siega aún cae "
        f"a 31 días; el {esc(dump['fecha'].split(' de 299')[0])}, a {dump['dias_a_la_siega']}: por eso este día. "
        "La franja del mes que viene es DE MUESTRA (ver la lámina de la comida): no suma la cosecha, así que se abre "
        "hacia abajo (a ración entera se acaba antes que con la leche que espera la despensa) y la marca de la siega "
        "dice dónde subirá la de verdad (D3). «En un mes: …» lo calcula la maqueta con las rayas de hoy. La simiente, "
        "toda en el campo: «sembrados», como la tabla del texto.",
        "<b>FILTROS</b>: «Último mes», «Último año» y «El mes que viene», en las láminas y en el manifiesto del kit."])
    return stage + cap


def contrast(c1, c2):
    def lum(h):
        v = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]
        v = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in v]
        return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2]
    a, b = sorted((lum(c1), lum(c2)), reverse=True)
    return (a + 0.05) / (b + 0.05)


def plate_piezas(dr, dump, scratch):
    k, pal = dr.k, dr.pal
    man = json.load(open(os.path.join(KIT, "manifiesto.json"), encoding="utf-8"))
    states = man["despensa_v2"]["estados"]
    panel_bg = "#1d150f"     # the glass panel over the scene, measured on the plates
    o = ['<div style="position:relative;width:1600px;height:660px;background:#120d09">']
    o.append('<div class="t big" style="left:40px;top:28px">Despensa v2 · piezas del kit (X1 y X3)</div>')
    o.append('<div class="t sub" style="left:40px;top:64px;color:#cbbb9e">Cinco estados, cada uno con su color y su forma: '
             'una vasija que se llena. Al lado, la versión «¿…?» (borde discontinuo) y el contraste medido sobre el cristal.</div>')
    for i, s in enumerate(states):
        y = 110 + i * 62
        key = s["clave"]
        o.append(k.img(f"estado_{key}_28", 40, y, 28, 28))
        o.append(k.img(f"estado_{key}_16", 82, y + 6, 16, 16))
        o.append(k.img(f"estado_{key}_dudoso_28", 112, y, 28, 28))
        o.append(k.img(f"estado_{key}_dudoso_16", 154, y + 6, 16, 16))
        c = contrast(pal[s["color"]], panel_bg)
        o.append(f'<div class="t" style="left:196px;top:{y - 2}px;font-family:Marcellus SC;font-size:19px">{esc(s["palabra"].capitalize())}</div>')
        o.append(f'<div class="t sub" style="left:196px;top:{y + 24}px;color:#cbbb9e">{esc(s["significa"].capitalize())} · {esc(s["forma"])} · '
                 f'{pal[s["color"]]} · contraste {c:.1f}:1</div>')
    y = 110 + 5 * 62
    o.append(k.img("estado_sin_28", 40, y, 28, 28) + k.img("estado_sin_16", 82, y + 6, 16, 16))
    o.append(f'<div class="t" style="left:196px;top:{y - 2}px;font-family:Marcellus SC;font-size:19px;color:#cbbb9e">Sin estado</div>')
    o.append(f'<div class="t sub" style="left:196px;top:{y + 24}px;color:#cbbb9e">nadie la pide, no se come, o ya sembrada: en gris con su cantidad</div>')
    # in a row, as on the cards
    y = 520
    o.append('<div class="t lab" style="left:40px;top:500px">En una línea, como en las tablas</div>')
    line = "".join(f'<span style="margin-right:22px">{dr.shape(s)}{esc(WORD[s])}</span>' for s in STATES)
    o.append(f'<div class="t" style="left:40px;top:{y + 4}px;font-size:14px">{line}</div>')
    line = "".join(f'<span style="margin-right:22px">{dr.shape(s, dudoso=True)}¿{esc(WORD[s])}?</span>' for s in STATES)
    o.append(f'<div class="t" style="left:40px;top:{y + 32}px;font-size:14px;color:#e4d8c1">{line} '
             f'<span style="color:#cbbb9e">(no te lo cuentan todo)</span></div>')
    o.append('<div class="t lab" style="left:40px;top:590px">La barrita de cinco de una tarjeta (tramo, teñido)</div>')
    o.append(dr.five_bar({"escasez": 1, "justo_por_ahora": 2, "suficiente": 3, "para_un_ano_malo": 2, "sobra": 1}, 40, 616, 260))
    # X3 pieces
    x = 860
    o.append(f'<div class="t lab" style="left:{x}px;top:110px">Marcas de las gráficas (se tiñen)</div>')
    for i, (kind, word) in enumerate((("siega", "siega"), ("siembra", "siembra"), ("matanza", "matanza"),
                                      ("se_va", "se va de la casa"), ("llega", "llega a la casa"), ("muerte", "muerte"),
                                      ("hoy", "hoy"))):
        yy = 136 + i * 38
        o.append(k.icon(f"marca_{kind}", x, yy, 24, pal["ocre"]))
        o.append(f'<div class="t sub" style="left:{x + 36}px;top:{yy + 3}px">marca_{kind} · {esc(word)}</div>')
    x2 = 1180
    o.append(f'<div class="t lab" style="left:{x2}px;top:110px">Filtros (9 cortes): normal · encima · activo</div>')
    for i, st in enumerate(("normal", "encima", "activo")):
        col = k.p[f"filtro_{st}"]["color_texto"]
        o.append(k.nine(f"filtro_{st}", x2 + i * 118, 136, 108, 24,
                        f'<div class="t" style="left:0;right:0;top:2px;text-align:center;font-size:13px;color:{col}">Último año</div>'))
    o.append(f'<div class="t lab" style="left:{x2}px;top:186px">Miga de pan</div>')
    o.append(dr.crumbs(["Castro", "Comida", "Casa de Burnus", "Escanda"], x2, 210))
    o.append(f'<div class="t lab" style="left:{x2}px;top:256px">Rayado del mes que viene (mosaico)</div>')
    o.append(f'<div class="ab" style="left:{x2}px;top:282px;width:300px;height:40px;background:rgba(241,231,211,.12)"></div>')
    o.append(k.tile("franja_prevision", x2, 282, 300, 40, "opacity:.35"))
    o.append(f'<div class="t lab" style="left:{x2}px;top:346px">Rayas de una gráfica</div>')
    svg = (svg_open(240, 70) + f'<line x1="0" x2="240" y1="12" y2="12" stroke="{pal["texto"]}" stroke-opacity=".55" stroke-width="1.2"/>'
           f'<line x1="0" x2="240" y1="36" y2="36" stroke="{pal["texto"]}" stroke-opacity=".55" stroke-width="1.2" stroke-dasharray="2 3"/>'
           f'<path d="M0 62 L240 50" stroke="{pal["texto"]}" stroke-opacity=".8" stroke-width="1.2" stroke-dasharray="5 4" fill="none"/></svg>')
    o.append(f'<div class="ab" style="left:{x2}px;top:372px;width:240px;height:70px">{svg}</div>')
    o.append(f'<div class="t sub" style="left:{x2 + 250}px;top:374px;color:#cbbb9e;line-height:24px">lo justo<br>el margen<br>borde del mes que viene</div>')
    o.append(f'<div class="t lab" style="left:{x}px;top:470px">Franjas de los estados detrás de una línea (opacidad 0,13)</div>')
    bands = "".join(f'<div class="ab" style="left:{x}px;top:{496 + (4 - i) * 22}px;width:620px;height:22px;background:{dr.col(s)};opacity:.13"></div>'
                    for i, s in enumerate(STATES))
    o.append(bands)
    o.append(f'<div class="ab" style="left:{x}px;top:496px;width:620px;height:110px"><svg width="620" height="110"><path d="M0 95 C120 80 200 30 320 40 S520 70 620 20" fill="none" stroke="#f1e7d3" stroke-width="2"/></svg></div>')
    o.append('</div>')
    cap = L.caption("Despensa v2 · piezas del kit para Unreal (X1, X3)", [
        "<b>X1, LOS ESTADOS</b>: una vasija que se llena (vacía, un cuarto, media, llena, y llena con un aro de granos para "
        "«sobra», que se lee como ocasión y no como un verde más). La forma basta sin color; los cinco colores pasan de "
        "4,5:1 sobre el cristal. «¿…?»: la misma forma con el borde discontinuo. Piezas estado_*_16/28, _dudoso y "
        "estado_sin; colores est_* en la paleta del manifiesto.",
        "<b>X3, LAS GRÁFICAS</b>: Unreal dibuja ejes, líneas, franjas y barras con OnPaint; el kit da las piezas que no son "
        "líneas (marcas, filtros, miga, rayado, tramo) y, en «despensa_v2.graficas» del manifiesto, colores, opacidades, "
        "grosores y trazos. Las marcas no llevan nada de otra época: la matanza es un pernil, sin sangre; la muerte, el "
        "fuego apagado (sin cruces).",
        "<b>LICENCIA</b>: todo dibujo propio (SVG escrito por código), como el resto del kit."])
    return "".join(o) + cap


SRC = {}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tmp", default=None)
    a = ap.parse_args()
    scratch = a.tmp or tempfile.mkdtemp(prefix="despensa_v2_")
    os.makedirs(scratch, exist_ok=True)
    from PIL import Image, ImageEnhance
    dumps = {n: load(n) for n in ("agosto", "diciembre", "un_anio_mas", "julio")}
    for n in dumps:
        SRC[n] = os.path.join(HERE, f"despensa_volcado_{n}.json")
    dump = dumps["un_anio_mas"]
    cal = Calendar(dump)
    marks = [(d, "siega", "siega") for d in siega_days(dumps.values())]
    doc = json.load(open(os.path.join(KIT, "manifiesto.json"), encoding="utf-8"))
    k = L.Kit(doc, KIT)
    dr = Draw(k, doc["paleta"])
    prev = Image.open(os.path.join(ROOT, "docs", "capturas", "render", "previa-u1.jpg")).convert("RGB").crop((0, 0, 2400, 1350))
    ImageEnhance.Brightness(prev).enhance(0.8).save(os.path.join(scratch, "fondo-despensa.jpg"), quality=92)
    extra_css = "table.d td{height:26px}"
    head = f'<!doctype html><html lang="es"><head><meta charset="utf-8"><style>{L.css(FONTS)}{extra_css}</style></head><body>'
    pages = {"despensa-v2-castro": plate_castro(dr, dump, cal, marks, scratch),
             "despensa-v2-comida": plate_comida(dr, dump, cal, marks, scratch),
             "despensa-v2-filtros": plate_filtros(dr, dumps["julio"], cal, marks, scratch),
             "despensa-v2-piezas": plate_piezas(dr, dump, scratch)}
    jobs = []
    for name, body in pages.items():
        path = os.path.join(scratch, name + ".html")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(head + body + "</body></html>")
        jobs.append({"html": path, "w": 1600, "scale": 1.5, "out": os.path.join(OUT, name + ".png")})
    jp = os.path.join(scratch, "trabajos_despensa.json")
    json.dump(jobs, open(jp, "w"))
    env = dict(os.environ)
    env["NODE_PATH"] = subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip()
    subprocess.run(["node", os.path.join(HERE, "pintar.js"), jp], check=True, env=env)
    for j in jobs:
        im = Image.open(j["out"]).convert("RGB")
        im.save(j["out"][:-4] + ".jpg", quality=90, optimize=True)
        os.remove(j["out"])
        print("lámina:", os.path.relpath(j["out"][:-4] + ".jpg", ROOT), im.size)


if __name__ == "__main__":
    main()
