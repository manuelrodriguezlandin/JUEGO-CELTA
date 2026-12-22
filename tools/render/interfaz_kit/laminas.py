"""Plates of the interface kit (tools/render/interfaz_kit.py --laminas): the manager screen and Una vida built ONLY
with the PNG of game/Fuentes/Interfaz and their 9-slice margins from the manifest (CSS border-image does what a Box
brush does in UMG), so the plate also tests the manifest. Phrases come from galsim_texto (frases.json); button and
tab labels are those of menus.md §4.2, §20.7 and demo-unreal.md §5.4. Plus a sheet with every piece and its states.
"""
import base64
import html
import json
import os
import re

STAGE_W, STAGE_H = 1600, 900


class Kit:
    def __init__(self, doc, out_dir):
        self.p = {x["nombre"]: x for x in doc["piezas"]}
        self.dir = out_dir
        self.doc = doc

    def url(self, name):
        return "file://" + os.path.join(self.dir, self.p[name]["archivo"])

    def data(self, name):
        """CSS masks load in CORS mode, so a file:// URL would not paint: inline the PNG."""
        with open(os.path.join(self.dir, self.p[name]["archivo"]), "rb") as fh:
            return "data:image/png;base64," + base64.b64encode(fh.read()).decode()

    def nine(self, name, x, y, w, h, inner="", style="", cls="", pad=False):
        """A Box (or Border) brush: the widget is (w, h) of visible panel; the texture grows by its «sombra»."""
        p = self.p[name]
        s = p.get("sombra", 0)
        m = p["margen"]
        r = p.get("relleno", 0) if pad else 0
        fill = " fill" if p["dibujo"] == "caja" else ""
        k = p["png"][0] / p["tamano"][0]
        return (f'<div class="nine {cls}" style="left:{x - s}px;top:{y - s}px;width:{w + 2 * s}px;height:{h + 2 * s}px;'
                f'border-width:{m["arr"]}px {m["der"]}px {m["aba"]}px {m["izq"]}px;'
                f'border-image:url({self.url(name)}) {m["arr"] * k:g} {m["der"] * k:g} {m["aba"] * k:g} {m["izq"] * k:g}{fill} / '
                f'{m["arr"]}px {m["der"]}px {m["aba"]}px {m["izq"]}px stretch;{style}">'
                f'<div class="in" style="margin:{s + r - m["arr"]}px {s + r - m["der"]}px {s + r - m["aba"]}px {s + r - m["izq"]}px">{inner}</div></div>')

    def img(self, name, x, y, w=None, h=None, style="", cls=""):
        p = self.p[name]
        w = w or p["tamano"][0]
        h = h or p["tamano"][1]
        return f'<img class="ab {cls}" src="{self.url(name)}" style="left:{x}px;top:{y}px;width:{w}px;height:{h}px;{style}">'

    def tile(self, name, x, y, w, h, style=""):
        p = self.p[name]
        return (f'<div class="ab" style="left:{x}px;top:{y}px;width:{w}px;height:{h}px;background:url({self.url(name)}) '
                f'0 0/{p["tamano"][0]}px {p["tamano"][1]}px repeat;{style}"></div>')

    def icon(self, name, x, y, size, color, style=""):
        """Tinted icon: the white PNG as a mask over the colour (UMG: the brush Tint)."""
        u = self.data(name)
        return (f'<div class="ab" style="left:{x}px;top:{y}px;width:{size}px;height:{size}px;background:{color};'
                f'-webkit-mask:url({u}) 0 0/100% 100%;mask:url({u}) 0 0/100% 100%;{style}"></div>')


def css(fonts):
    f = lambda n: "file://" + os.path.join(fonts, n)
    return f"""
@font-face{{font-family:'Marcellus SC';src:url({f('MarcellusSC-Regular.ttf')})}}
@font-face{{font-family:'Alegreya Sans';src:url({f('AlegreyaSans-Regular.ttf')});font-weight:400}}
@font-face{{font-family:'Alegreya Sans';src:url({f('AlegreyaSans-Medium.ttf')});font-weight:500}}
@font-face{{font-family:'Alegreya Sans';src:url({f('AlegreyaSans-Italic.ttf')});font-style:italic}}
@font-face{{font-family:'Alegreya';src:url({f('Alegreya-Variable.ttf')})}}
html,body{{margin:0;background:#120d09}}
body{{width:{STAGE_W}px;font-family:'Alegreya Sans',sans-serif;color:#f1e7d3}}
#stage{{position:relative;width:{STAGE_W}px;height:{STAGE_H}px;overflow:hidden;background:#000 center/cover}}
.ab,.nine{{position:absolute;box-sizing:border-box}}
.nine{{border-style:solid}}
.nine>.in{{position:relative;height:calc(100% - 0px)}}
.t{{position:absolute;white-space:nowrap}}
.cap{{font-family:'Marcellus SC',serif;letter-spacing:.12em}}
.big{{font-family:'Marcellus SC',serif;font-size:25px;letter-spacing:.03em;color:#f6ecd8}}
.lab{{font-family:'Alegreya Sans',sans-serif;font-weight:500;font-size:11.5px;letter-spacing:.16em;text-transform:uppercase;color:#cbbb9e}}
.sub{{font-size:13px;color:#e4d8c1}}
.say{{font-family:'Alegreya',serif}}
.pie{{position:relative;padding:22px 34px 26px;background:#16100b;color:#e9ddc6;font-size:13.4px;line-height:1.48;border-top:1px solid #3a2a1a}}
.pie h3{{margin:0 0 8px;font-family:'Marcellus SC',serif;font-weight:400;font-size:21px;letter-spacing:.05em;color:#f6ecd8}}
.pie b{{color:#ffc98a;font-weight:500;letter-spacing:.06em}}
.pie p{{margin:0 0 4px}}
table.d{{border-collapse:collapse;font-size:13.6px}}
table.d td,table.d th{{padding:0 10px 0 0;height:25px;white-space:nowrap;text-align:left;vertical-align:middle}}
table.d th{{font-weight:400;font-size:12.5px;color:#cbbb9e;height:24px}}
table.d tr.r td{{border-top:1px solid rgba(255,238,212,.08)}}
table.d tr.tot td{{border-top:1px solid rgba(255,238,212,.28);color:#f6ecd8}}
.sm{{display:inline-block;vertical-align:-3px;margin-right:6px}}
"""


def esc(s):
    return html.escape(s, quote=False)


SEM = {"verde": "semaforo_verde_16", "ámbar": "semaforo_ambar_16", "ROJO": "semaforo_rojo_16"}
# Larder v2 (decision 0084): the state word of the text -> its piece (estado_*_16, a jar that fills).
STATE_PIECE = {"ESCASEZ": "escasez", "JUSTO POR AHORA": "justo", "SUFICIENTE": "suficiente",
               "PARA UN AÑO MALO": "ano_malo", "SOBRA": "sobra"}


def sem(k, color, size=16):
    if color in STATE_PIECE:
        name = f"estado_{STATE_PIECE[color]}_{size}"
    elif color is None:
        name = f"estado_sin_{size}"
    else:
        name = SEM[color] if size == 16 else SEM[color].replace("_16", "_28")
    return f'<img class="sm" src="{k.url(name)}" width="{size}" height="{size}">'


def caption(title, lines):
    body = "".join(f"<p>{ln}</p>" for ln in lines)
    return f'<div class="pie"><h3>{esc(title)}</h3>{body}</div>'


MOTIF_LINES = (
    "<b>MOTIVOS</b> (marco de la interfaz, no objetos del mundo; licencia creativa aprobada en 0072 §9; revisión de Iria pendiente): "
    "<b>sogueado</b>, el cordón torcido de las jambas y dinteles decorados de los castros del sur (Peña Santos 1992: 384 [SIN VERIFICAR] hasta cotejarlo; motivo "
    "[CONSENSO], fecha [DEBATIDO], ss. II a. C.–I d. C.); <b>roseta sexifolia</b>, las rosáceas de esa misma piedra (ídem; la "
    "forma de seis pétalos a compás es dibujo nuestro, [SIN VERIFICAR] en la fuente); <b>granulado</b>, la técnica de la "
    "orfebrería castreña (arracadas; [CONSENSO]); <b>círculos con cazoleta y surco</b> del extremo de la barra: un petroglifo "
    "como los de Campo Lameiro, a unos 12 km (Calcolítico–Bronce, fecha [DEBATIDO]): grabado en la roca de la barra, no adorno "
    "castreño. Ningún nudo insular, esvástica, tetrasquel ni letra uncial.")


# ------------------------------------------------------------------ the manager
def gestor(k, g, scratch):
    o = []
    # Top bar: the approved granite lintel, groups between its joints (x 309 and 941).
    o.append(k.img("barra_arriba", 0, 0, STAGE_W, 66))
    tint = "#f1e7d3"
    o.append(k.icon("ic_estacion", 96, 19, 26, tint))
    o.append(f'<div class="t big" style="left:132px;top:9px;font-size:21px">{esc(g["estacion"].upper())}</div>')
    o.append(f'<div class="t sub" style="left:133px;top:37px">{esc(g["fecha"])} · {esc(g["tiempo"])}</div>')
    o.append(k.icon("ic_comida", 336, 19, 26, tint))
    desp = g["despensa"].rstrip(".").split(" · ")
    word = next(w for w in STATE_PIECE if w.lower() in desp[0])
    o.append(f'<div class="t big" style="left:368px;top:11px;font-size:15.5px">{sem(k, word)}{esc(desp[0][0].upper() + desp[0][1:])}</div>')
    o.append(f'<div class="t sub" style="left:371px;top:38px;text-shadow:0 0 3px #000,0 1px 2px #000">{esc(" · ".join(desp[1:]))}</div>')
    o.append(k.icon("ic_gente", 600, 19, 26, tint))
    o.append(f'<div class="t big" style="left:633px;top:17px">{esc(g["gente"])}</div>')
    o.append(k.img("ficha_cara_aro", 700, 9, 48, 48))
    o.append(f'<div class="t" style="left:700px;top:22px;width:48px;text-align:center;font-family:Marcellus SC;font-size:17px;color:#ffc98a">{esc(g["confianza"])}</div>')
    o.append(f'<div class="t big" style="left:758px;top:10px;font-size:19px">{esc(g["rango"])}</div>')
    o.append(f'<div class="t sub" style="left:759px;top:37px">{esc(g["siguiente"])}</div>')
    o.append(k.icon("ic_asamblea", 968, 19, 26, tint))
    o.append(f'<div class="t lab" style="left:1002px;top:13px">Asamblea</div>')
    o.append(f'<div class="t big" style="left:1002px;top:28px;font-size:20px">{esc(g["asamblea"])}</div>')
    o.append(k.icon("ic_prestigio", 1134, 19, 26, tint))
    o.append(f'<div class="t big" style="left:1168px;top:9px">{esc(g["prestigio"])}</div>')
    o.append(f'<div class="t sub" style="left:1168px;top:38px;font-style:italic">prestigio</div>')
    speeds = [("ic_pausa", "normal"), ("ic_v1", "activo"), ("ic_v2", "encima"), ("ic_v3", "normal"), ("ic_v4", "normal")]
    for i, (ic, st) in enumerate(speeds):
        x = 1330 + i * 38
        o.append(k.nine(f"boton_velocidad_{st}", x, 17, 36, 32))
        o.append(k.icon(ic, x + 7, 22, 22, "#f6ecd8"))

    # The larder panel (Castro · Despensa), left.
    px, py, pw, ph = 30, 88, 740, 476
    rows = ""
    for name, n, food, fc, herd, hc, acorn, seed, sc in g["despensa_filas"]:
        rows += (f'<tr class="r"><td style="width:110px">{esc(name)} · {n}</td><td style="width:126px">{sem(k, fc)}{esc(food)}</td>'
                 f'<td style="width:96px">{sem(k, hc)}{esc(herd)}</td><td style="width:170px">{esc(acorn)}</td>'
                 f'<td style="font-size:12.5px">{sem(k, sc)}{esc(seed)}</td></tr>')
    castro_food, castro_end = g["castro"]
    rows += (f'<tr class="tot"><td>Castro</td><td colspan="4">{esc(castro_food)} {esc(" ".join(castro_end.split()))}</td></tr>')
    lena, lc, mont, mc = g["comunes"]
    tabs = ""
    for i, (t, on) in enumerate((("Casas", False), ("Despensa", True), ("Ganado", False), ("Gente", False))):
        tabs += (f'<span style="position:relative;display:inline-block;margin-right:28px;padding-bottom:7px;font-size:16px;'
                 f'color:{"#f6ecd8" if on else "#cbbb9e"}">{t}'
                 + (f'<img src="{k.url("pestana_activa")}" style="position:absolute;left:0;bottom:-2px;width:100%;height:5px">' if on else "")
                 + "</span>")
    inner = (k.icon("ic_comida", 0, 0, 22, "#e6b46e")
             + f'<div class="t cap" style="left:32px;top:2px;font-size:14px;color:#e6b46e">Castro · Despensa</div>'
             + f'<div class="t sub" style="right:0;top:3px">{esc(g["siega"])}</div>'
             + f'<div class="ab" style="left:0;top:34px">{tabs}</div>'
             + k.tile("sogueado_crema", 0, 66, pw - 36, 10)
             + f'<div class="t" style="left:0;top:86px;font-size:14px"><span class="lab" style="margin-right:16px">Lo común</span>'
               f'{sem(k, lc)}Leñera: {esc(lena)}<span style="display:inline-block;width:28px"></span>{sem(k, mc)}Montón: {esc(mont)}</div>'
             + f'<table class="d ab" style="left:0;top:116px"><tr><th>Casa</th><th>Comida</th><th>Ganado (v·o·c·p)</th><th>Bellota</th>'
               f'<th>Simiente</th></tr>{rows}</table>'
             + f'<div class="t sub" style="left:0;top:{ph - 36 - 20}px;color:#cbbb9e">'
             + "".join(f'<span style="margin-right:16px">{sem(k, w)}{esc(w.capitalize())}</span>' for w in STATE_PIECE)
             + 'cada estado con su forma</div>')
    o.append(k.nine("panel_cristal", px, py, pw, ph, inner, pad=True))

    # The card of a hut (obra 5, Boutius), right.
    fx, fy, fw, fh = 1150, 88, 422, 560
    ret = lambda n, x, y, d, ring: (f'<img class="ab" src="file://{scratch}/../ret/{n}" style="left:{x}px;top:{y}px;width:{d}px;height:{d}px;'
                                   f'border-radius:50%;object-fit:cover;object-position:50% 22%">')
    roots = os.path.join(k.dir, "..", "..", "..", "docs", "maquetas", "menus", "v4")
    retu = lambda n: "file://" + os.path.abspath(os.path.join(roots, n))

    # The provisional portraits (game/Fuentes/Retratos), picked by the rule of their manifest: band by age and sex,
    # then (id x 2654435761 mod 2^32) mod «cuantos». Boutius [59], Anderca [65], Medama [120] (galsim_texto --pruebas).
    rdir = os.path.join(k.dir, "..", "Retratos")
    rdoc = json.load(open(os.path.join(rdir, "manifiesto.json"), encoding="utf-8"))

    def portrait(pid, sex, age):
        band = next(b for b in rdoc["bandas"] if b["edad_min"] <= age <= b["edad_max"])
        faces = [r for r in rdoc["retratos"] if r["banda"] == band["banda"] and r["sexo"] == sex]
        return "file://" + os.path.abspath(os.path.join(rdir, faces[(pid * 2654435761) % 2 ** 32 % band["cuantos"]]["archivo"]))

    def face(src, x, y, d, ringname):
        pr = k.p[ringname]
        r = pr["radio_imagen"] * d / pr["tamano"][0] * 2
        off = (d - r) / 2
        return (f'<img class="ab" src="{src}" style="left:{x + off}px;top:{y + off}px;width:{r}px;height:{r}px;'
                f'border-radius:50%;object-fit:cover">' + k.img(ringname, x, y, d, d))

    gente = g["casa_gente"]
    tasks = ""
    for done, t in g["obra_tareas"][4:12]:
        # the rule of «casilla_*» in the manifest
        pct = re.search(r" (\d+) %", t)
        st = "hecha" if done else "hoy" if " · hoy:" in t else "a_medias" if pct and int(pct.group(1)) > 0 else "vacia"
        box = (f'<img src="{k.url("casilla_" + st)}" style="width:14px;height:14px;vertical-align:-2px;margin-right:8px">')
        tasks += f'<div style="height:21px;color:{"#a8987f" if done else "#f1e7d3"}">{box}{esc(t)}</div>'
    est = g["obra_estado"]
    inner = (face(portrait(59, "M", 30), 0, 0, 92, "ficha_retrato_aro")
             + f'<img class="ab" src="{retu("mini-medio.jpg")}" style="left:{fw - 36 - 92}px;top:2px;width:92px;height:70px;object-fit:cover">'
             + k.nine("ficha_miniatura_marco", fw - 36 - 92, 2, 92, 70)
             + f'<div class="t cap" style="left:104px;top:6px;font-size:12px;color:#e6b46e">{esc(g["obra_titulo"].split(" · ")[1])}</div>'
             + f'<div class="t sub" style="left:104px;top:74px">{esc(g["obra_titulo"].split(" · ")[2])}</div>'
             + f'<div class="t big" style="left:104px;top:24px;font-size:19px;white-space:normal;width:170px;line-height:1.08">Cabaña de postes y barro</div>'
             + f'<div class="t sub" style="left:0;top:100px">{esc(g["obra_medida"])}</div>'
             + face(portrait(65, "F", 27), 0, 124, 40, "ficha_cara_aro") + face(portrait(120, "F", 8), 44, 124, 40, "ficha_cara_aro")
             + f'<div class="t sub" style="left:94px;top:118px;line-height:17px">{esc(gente[0])}<br>'
               f'<span style="color:#cbbb9e">{esc(gente[1])}<br>{esc(gente[2])}</span></div>'
             + f'<div class="t sub" style="left:0;top:178px">{esc(g["casa_vota"])} · duerme {esc(g["duerme"])}</div>'
             + k.tile("sogueado_crema", 0, 206, fw - 36, 10)
             + f'<div class="t sub" style="left:0;top:226px;white-space:normal;width:{fw - 36}px">{esc(est)}</div>'
             + k.nine("medidor_fondo", 0, 268, fw - 36, 12) + k.nine("medidor_relleno", 0, 268, round((fw - 36) * 0.52), 12)
             + k.img("medidor_marca", round((fw - 36) * 0.59) - 3, 263, 6, 22)
             + f'<div class="ab" style="left:0;top:296px;font-size:13.2px;line-height:21px">{tasks}</div>'
             + k.nine("boton_principal_encima", 0, fh - 36 - 44, 176, 40,
                      '<div class="t" style="left:0;right:0;top:8px;text-align:center;color:#24170c;font-weight:500;font-size:15px">Llevar a Boutius</div>')
             + k.nine("boton_secundario_normal", 188, fh - 36 - 44, 150, 40,
                      '<div class="t" style="left:0;right:0;top:8px;text-align:center;font-size:15px">¿Qué se sabe?</div>'))
    o.append(k.nine("panel_cristal", fx, fy, fw, fh, inner, pad=True))

    # Notices, bottom left: a veil, the ring, the date and the sentence as the text writes it.
    for i, (when, text, who) in enumerate(((*g["aviso_comida"], "boutius"), (*g["aviso_lena"], "lena"))):
        y = 664 + i * 78
        o.append(k.img("aviso_fondo", 20, y - 10, 880, 80))
        o.append(k.img("aviso_aro", 34, y, 60, 60))
        if who == "boutius":
            o.append(f'<img class="ab" src="{portrait(59, "M", 30)}" style="left:{34 + 6}px;top:{y + 6}px;width:48px;height:48px;'
                     f'border-radius:50%;object-fit:cover">')
        else:
            o.append(k.icon("ic_lena", 46, y + 12, 36, "#f1e7d3"))
        o.append(f'<div class="t lab" style="left:110px;top:{y + 4}px">{esc(when)}</div>')
        o.append(f'<div class="t say" style="left:110px;top:{y + 22}px;font-size:18.5px;color:#f6ecd8;white-space:normal;width:780px;'
                 f'line-height:1.25;text-shadow:0 1px 3px rgba(0,0,0,.7)">{esc(text[0].upper() + text[1:])}</div>')

    # Bottom row.
    row = [("ic_castro", "Castro", "pulsado"), ("ic_asamblea", "Asamblea", "encima"), ("ic_zona", "Zonas", "normal"),
           ("ic_cronica", "Crónica", "normal"), ("ic_mapa", "Mapa", "normal"), ("ic_llevar", "Llevar", "normal"),
           ("ic_codice", "Códice", "normal")]
    for i, (ic, word, st) in enumerate(row):
        x = 22 + i * 150
        col = k.p[f"boton_abajo_{st}"]["color_texto"] if st == "encima" else "#f6ecd8"
        o.append(k.nine(f"boton_abajo_{st}", x, 836, 146, 56))
        o.append(k.icon(ic, x + 18, 848, 30, col))
        o.append(f'<div class="t" style="left:{x + 56}px;top:852px;font-size:17px;color:{col};text-shadow:0 1px 2px #000">{word}</div>')
    for i, (ic, word) in enumerate((("ic_capas", "Capas"), ("ic_pausa", "Menú"))):
        x = 1290 + i * 150
        o.append(k.nine("boton_abajo_normal", x, 836, 140, 56))
        o.append(k.icon(ic, x + 18, 848, 30, "#f6ecd8"))
        o.append(f'<div class="t" style="left:{x + 56}px;top:852px;font-size:17px;color:#f6ecd8;text-shadow:0 1px 2px #000">{word}</div>')
    o.append(k.img("cursor_sobre", 846, 520, 32, 32))

    stage = f'<div id="stage" style="background-image:url(file://{scratch}/fondo-gestor.jpg)">{"".join(o)}</div>'
    cap = caption("Kit de la interfaz · el gestor (U2–U3), montado solo con las piezas de game/Fuentes/Interfaz", [
        "<b>QUÉ ES</b>: la barra de arriba, dos líneas del parte (un trueque y la leña), la ficha de la obra de una cabaña, el panel de la despensa y los "
        "botones de abajo, cada uno con su textura y sus márgenes de 9 cortes del manifiesto (lo que hará UMG). Abierto "
        "«Castro» (pulsado), el ratón encima de «Asamblea» y de una cabaña, ×1 corriendo y el ratón sobre ×2.",
        f"<b>FRASES</b>: las de galsim_texto tal cual (semilla 42; guion tools/render/interfaz_kit/guion_gestor.txt, el comienzo "
        f"de despensa.txt; {esc(g['fecha'])}, día {g['dia']}), sin los números de persona; los cinco estados de la despensa v2 "
        "(decisión 0084) con sus piezas estado_* (la vasija que se llena; la despensa entera, en despensa-v2-*.jpg). Rótulos de botones y pestañas: menus.md §4.2 y demo-unreal.md §5.4. No van en la barra la "
        "leña (está en «lo común») ni las normas en vigor.",
        "<b>FONDO</b>: la previa de U1 en Blender (las piezas del juego con materiales de prueba): NO es Unreal. Miniatura de "
        "la cabaña, de la maqueta v4. <b>RETRATOS</b>: los provisionales de game/Fuentes/Retratos, elegidos por la regla "
        "del manifiesto (edad, sexo e id de la persona: no son «su» cara, sino una estable hasta los MetaHuman); todo "
        "[RECONSTRUCCIÓN], revisión de Iria pendiente. <b>CASILLAS</b> de las tareas: hecha, hoy (alguien trabaja en ella) "
        "y, en la hoja del kit, a medias y vacía; el ratón encima de «Asamblea» con el «encima» reforzado.",
        MOTIF_LINES])
    return stage + cap


# ------------------------------------------------------------------ Una vida
def vida(k, v, scratch):
    o = []
    franja, fecha, quien, edad, casa = v["franja"]
    o.append(k.nine("cristal_simple", 470, 22, 660, 54,
                    f'<div class="t" style="left:0;right:0;top:6px;text-align:center;font-size:16px;color:#f6ecd8">'
                    f'<span class="cap" style="color:#ffc98a;font-size:14px">{esc(franja)}</span> · {esc(fecha)} · '
                    f'{esc(quien)} ({edad} años), {esc(casa)}</div>'
                    f'<div class="t sub" style="left:0;right:0;top:28px;text-align:center">Se espera de ti: {esc(v["espera"])}.</div>'))
    # The wheel, 520 of design at the centre.
    doc = k.doc["rueda"]
    W = 520
    cx, cy = 800 - W // 2, 432 - W // 2
    o.append(k.img("rueda_fondo", cx, cy, W, W))
    states = {0: "encima", 3: "apagado"}
    import math
    for s in doc["sectores"]:
        n = s["orden"]
        st = states.get(n, "normal")
        o.append(k.img(f"rueda_sector_{st}", cx, cy, W, W, f"transform:rotate({s['angulo']}deg);transform-origin:50% 50%"))
        a = math.radians(s["angulo"] - 90)
        r = 160
        ix, iy = 800 + r * math.cos(a), 432 + r * math.sin(a)
        col = "#f6ecd8" if st != "apagado" else "#7d715f"
        if st == "encima":
            col = "#ffd9a6"
        o.append(k.icon(s["icono"], ix - 20, iy - 30, 40, col))
        label = s["texto"] + (f" ({s['tecla']})" if s["tecla"] in ("F", "I") else "")
        o.append(f'<div class="t" style="left:{ix - 110}px;width:220px;top:{iy + 12}px;text-align:center;font-size:15.5px;'
                 f'color:{col};text-shadow:0 1px 2px rgba(0,0,0,.8)">{esc(label)}</div>')
    o.append(f'<div class="t" style="left:{800 - 66}px;width:132px;top:{432 - 24}px;text-align:center;font-size:13px;'
             f'color:#ffc98a;line-height:1.25;white-space:normal">Seguir con la tarea<br><span style="color:#f1e7d3">'
             f'{esc(v["haces"])}</span></div>')
    o.append(f'<div class="t" style="left:0;right:0;top:{cy + W + 6}px;text-align:center;font-size:13.5px;color:#f1e7d3;'
             f'text-shadow:0 1px 3px #000">El tiempo va a la cuarta parte mientras la rueda está abierta</div>')
    # Tooltip of the disabled sector: the text's own sentence.
    s3 = doc["sectores"][3]
    a = math.radians(s3["angulo"] - 90)
    tx, ty = 800 + 250 * math.cos(a) + 18, 432 + 250 * math.sin(a) - 6
    o.append(k.nine("cristal_simple", tx, ty, 290, 36,
                    f'<div class="t sub" style="left:14px;top:9px;white-space:normal;width:270px">{esc(v["sin_organizador"])}</div>'))
    # Name over the person who comes to talk.
    o.append(f'<div class="t say" style="left:1176px;top:506px;font-size:22px;color:#fbf4e6;text-shadow:0 1px 3px #000">'
             f'{esc(v["quien"])}</div>')
    o.append(f'<div class="t sub" style="left:1177px;top:536px;text-shadow:0 1px 3px #000">de la casa de {esc(v["casa_reburra"])}</div>')
    # The subtitle of the talk and its answers.
    o.append(k.nine("cristal_simple", 230, 748, 1140, 132,
                    f'<div class="t cap" style="left:18px;top:12px;font-size:14px;color:#ffc98a">{esc(v["quien"])}</div>'
                    f'<div class="t say" style="left:18px;top:32px;font-size:21px;color:#fbf4e6">«{esc(v["frase"])}»</div>'))
    xs = 248
    for i, a_ in enumerate(v["respuestas"]):
        wv = 22 + 8.2 * len(a_) + 36
        st = "encima" if i == 0 else "normal"
        o.append(k.nine(f"boton_secundario_{st}", xs, 826, wv, 40,
                        f'<div class="t" style="left:0;right:0;top:8px;text-align:center;font-size:15px">'
                        f'<span style="color:#ffc98a">{i + 1}</span>  {esc(a_)}</div>'))
        if i == 0:
            o.append(k.img("cursor_flecha", xs + wv - 40, 846, 32, 32))
        xs += wv + 12
    stage = f'<div id="stage" style="background-image:url(file://{scratch}/fondo-vida.jpg)">{"".join(o)}</div>'
    cap = caption("Kit de la interfaz · Una vida: la rueda abierta (Q) y una charla", [
        "<b>QUÉ ES</b>: la rueda de 7 sectores (P194 con el cambio de P351: «Lo que llevas» en lugar de «Pedir u ofrecer» y "
        "«Lo que sabes»), con «Seguir con la tarea» bajo el ratón y «Subir al organizador» apagado, porque en Una vida no hay "
        "organizador; la línea de la franja arriba y el subtítulo de la charla con sus tres respuestas abajo. Un solo "
        "sector en textura, girado 360/7° cada vez.",
        "<b>FRASES</b>: las de galsim_texto --modo vida tal cual (semilla 42; guion tools/render/interfaz_kit/guion_vida.txt, "
        "los pasos de una_vida.txt: Comea, la tarde del 22 de marzo, cuando Reburra viene a hablarle), sin los números de "
        "persona. Los nombres de los sectores, de menus.md §20.7; la frase del tiempo, de P194.",
        "<b>FONDO</b>: la vista de la persona del año 1 (render de Blender de la maqueta, 1600 px ampliado a 2400: por eso "
        "se ve blando): NO es Unreal. Casas, ropa y gente: [RECONSTRUCCIÓN].",
        MOTIF_LINES])
    return stage + cap


# ------------------------------------------------------------------ the kit sheet
def hoja(k, scratch):
    o = []
    H = 1370
    o.append(f'<div class="ab" style="left:0;top:0;width:{STAGE_W}px;height:{H}px;background:#1b140e"></div>')
    o.append(f'<div class="ab" style="left:0;top:0;width:{STAGE_W}px;height:760px;background:url(file://{scratch}/fondo-gestor.jpg) 0 -260px/1600px 900px;opacity:.55"></div>')

    def label(x, y, text, w=None, color="#e9ddc6"):
        ww = f"width:{w}px;white-space:normal;" if w else ""
        return f'<div class="t" style="left:{x}px;top:{y}px;font-size:12.5px;color:{color};{ww}text-shadow:0 1px 2px #000">{esc(text)}</div>'

    def guides(name, x, y, w, h):
        p = k.p[name]
        m, s = p["margen"], p.get("sombra", 0)
        style = "position:absolute;border:0 dashed rgba(120,220,255,.85)"
        return (f'<div style="{style};left:{x - s + m["izq"]}px;top:{y - s}px;height:{h + 2 * s}px;border-left-width:1px"></div>'
                f'<div style="{style};left:{x + w + s - m["der"]}px;top:{y - s}px;height:{h + 2 * s}px;border-left-width:1px"></div>'
                f'<div style="{style};left:{x - s}px;top:{y - s + m["arr"]}px;width:{w + 2 * s}px;border-top-width:1px"></div>'
                f'<div style="{style};left:{x - s}px;top:{y + h + s - m["aba"]}px;width:{w + 2 * s}px;border-top-width:1px"></div>')

    o.append(f'<div class="t big" style="left:30px;top:18px;font-size:24px">Kit de la interfaz · todas las piezas</div>')
    o.append(label(30, 52, "Líneas azules: los 9 cortes del manifiesto (game/Fuentes/Interfaz/manifiesto.json). Todo dibujo propio; tamaños en px de diseño (lienzo 1600 × 900), PNG a 2×."))
    o.append(k.img("barra_arriba", 0, 84, STAGE_W, 66))
    o.append(label(30, 156, "barra_arriba (entera, 16:9) · _izq · _tramo (sin costura) · _der · _junta"))
    o.append(k.img("barra_arriba_izq", 30, 178, 96, 66) + k.img("barra_arriba_tramo", 132, 178, 512, 66)
             + k.img("barra_arriba_der", 650, 178, 96, 66) + k.img("barra_arriba_junta", 752, 178, 18, 66))
    # panels
    o.append(k.nine("panel_cristal", 30, 280, 300, 180) + guides("panel_cristal", 30, 280, 300, 180))
    o.append(label(30, 470, "panel_cristal (caja; sombra 8)"))
    o.append(k.nine("cristal_simple", 360, 280, 220, 70) + guides("cristal_simple", 360, 280, 220, 70))
    o.append(label(360, 358, "cristal_simple"))
    o.append(k.nine("sombra_panel", 600, 280, 300, 180) + k.tile("papel_grano", 600, 280, 300, 180)
             + k.nine("marco_papel", 600, 280, 300, 180) + guides("marco_papel", 600, 280, 300, 180)
             + k.tile("sogueado_tinta", 650, 296, 200, 12) + k.tile("granulado_tinta", 650, 440, 200, 4))
    o.append(f'<div class="t" style="left:600px;top:340px;width:300px;text-align:center;font-family:Marcellus SC;font-size:22px;color:#2a1b0e">Hoja de papel</div>')
    o.append(label(600, 470, "sombra_panel + papel_grano (mosaico) + marco_papel (borde) + sogueado_tinta y granulado_tinta", 330))
    # buttons
    y0 = 532
    o.append(label(30, y0 - 22, "Botones, de izquierda a derecha: normal · encima · pulsado · apagado (velocidad: y «activo»)"))
    fam = [("boton_principal", "Llevar a Boutius", "#24170c"), ("boton_secundario", "¿Qué se sabe?", "#f1e7d3"),
           ("boton_cinta", "Guardar", "#2a1b0e"), ("boton_cinta_principal", "Seguir", "#f3e6cc")]
    for r, (fname, word, _) in enumerate(fam):
        y = y0 + r * 58
        for c, st in enumerate(("normal", "encima", "pulsado", "apagado")):
            p = k.p[f"{fname}_{st}"]
            x = 30 + c * 170
            dx, dy = p.get("desplazar_texto", [0, 0])
            o.append(k.nine(f"{fname}_{st}", x, y, 156, 40,
                            f'<div class="t" style="left:{dx}px;right:0;top:{8 + dy}px;text-align:center;font-size:15px;'
                            f'color:{p["color_texto"]};{"font-family:Marcellus SC;" if "cinta" in fname else ""}">{word}</div>'))
        o.append(label(712, y + 12, fname))
    y = y0 + 4 * 58
    for c, st in enumerate(("normal", "encima", "pulsado", "apagado")):
        x = 30 + c * 170
        p = k.p[f"boton_abajo_{st}"]
        o.append(k.nine(f"boton_abajo_{st}", x, y, 156, 56))
        o.append(k.icon("ic_castro", x + 18, y + 12, 30, p["color_texto"]))
        o.append(f'<div class="t" style="left:{x + 58}px;top:{y + 16}px;font-size:17px;color:{p["color_texto"]};'
                 f'font-style:{"italic" if p["estilo_texto"] == "cursiva" else "normal"}">Castro</div>')
    o.append(label(712, y + 20, "boton_abajo (pulsado = panel abierto)"))
    y += 70
    for c, st in enumerate(("normal", "encima", "pulsado", "activo", "apagado")):
        x = 30 + c * 50
        o.append(k.nine(f"boton_velocidad_{st}", x, y, 36, 32) + k.icon("ic_v1", x + 7, y + 5, 22, k.p[f"boton_velocidad_{st}"]["color_icono"]))
    o.append(label(290, y + 8, "boton_velocidad"))
    words = {"vacia": "Suelo y hogar 0 %", "a_medias": "Atar la cubierta 40 %", "hecha": "Levantar el armazón",
             "hoy": "Sacar el barro 99 % · hoy: Boutius"}
    for c, st in enumerate(("vacia", "a_medias", "hecha", "hoy")):
        yy = y - 6 + c * 22
        o.append(k.img(f"casilla_{st}", 440, yy + 3, 14, 14))
        o.append(f'<div class="t" style="left:462px;top:{yy}px;font-size:13.2px;color:{"#a8987f" if st == "hecha" else "#f1e7d3"}">'
                 f'{esc(words[st])}</div>')
        o.append(label(700, yy + 1, f"casilla_{st}"))
    # cards and notices
    y = 280
    x0 = 960
    o.append(k.img("ficha_retrato_aro", x0, y, 108, 108) + k.img("ficha_cara_aro", x0 + 120, y + 28, 52, 52)
             + k.img("aviso_aro", x0 + 184, y + 22, 64, 64) + k.img("aviso_aro_pide", x0 + 262, y + 6, 96, 96)
             + k.img("mascara_circulo", x0 + 372, y + 22, 64, 64))
    o.append(label(x0, y + 116, "ficha_retrato_aro · ficha_cara_aro · aviso_aro · aviso_aro_pide (granulado) · mascara_circulo", 600))
    y += 150
    o.append(k.nine("medidor_fondo", x0, y, 300, 12) + k.nine("medidor_relleno", x0, y, 156, 12)
             + k.img("medidor_marca", x0 + 177 - 3, y - 5, 6, 22) + k.img("medidor_marca_margen", x0 + 240, y - 5, 6, 22))
    o.append(label(x0 + 320, y - 4, "medidor: fondo, relleno, marca y marca del margen"))
    y += 34
    o.append(f'<div class="ab" style="left:{x0}px;top:{y}px;width:130px;height:28px;background:#9fd27f;'
             f'-webkit-mask-box-image:url({k.data("sello_certeza")}) 16 16 16 44 / 8px 8px 8px 22px"></div>')
    o.append(f'<div class="t" style="left:{x0 + 30}px;top:{y + 5}px;font-size:13px;color:#9fd27f">Se sabe</div>')
    o.append(f'<div class="ab" style="left:{x0 + 150}px;top:{y}px;width:150px;height:28px;background:#8fc3e6;'
             f'-webkit-mask-box-image:url({k.data("sello_certeza")}) 16 16 16 44 / 8px 8px 8px 22px"></div>')
    o.append(f'<div class="t" style="left:{x0 + 180}px;top:{y + 5}px;font-size:13px;color:#8fc3e6">Reconstruido</div>')
    o.append(label(x0 + 320, y + 6, "sello_certeza (blanco, teñido; colores de P197 de ejemplo)"))
    y += 48
    o.append(k.img("aviso_fondo", x0 - 10, y, 600, 64) + k.img("aviso_filo_pide", x0 + 4, y + 4, 6, 56)
             + f'<div class="t say" style="left:{x0 + 22}px;top:{y + 18}px;font-size:18px;color:#f6ecd8">aviso_fondo y aviso_filo_pide</div>')
    y += 76
    o.append(k.nine("pestana_activa", x0, y, 90, 10) + label(x0 + 110, y - 4, "pestana_activa"))
    # light, icons, cursor
    y = 950
    for i, c in enumerate(("rojo", "ambar", "verde", "nocuenta")):
        p = k.p[f"semaforo_{c}_28"]
        o.append(k.img(f"semaforo_{c}_28", 30 + i * 200, y, 28, 28))
        o.append(label(66 + i * 200, y + 2, f'{c} · {p["forma"]}', 150) + label(66 + i * 200, y + 18, p["significa"], 150, "#cbbb9e"))
    y = 1010
    icons = [p for p in k.doc["piezas"] if p.get("grupo") and not p["nombre"].endswith("_24")]
    for i, p in enumerate(icons):
        x, yy = 30 + (i % 11) * 140, y + (i // 11) * 92
        o.append(k.icon(p["nombre"], x + 40, yy, 48, "#f1e7d3") + k.icon(p["nombre"] + "_24", x + 96, yy + 12, 24, "#f1e7d3"))
        o.append(f'<div class="t" style="left:{x}px;width:132px;top:{yy + 54}px;text-align:center;font-size:11.5px;color:#cbbb9e">{esc(p["nombre"])}</div>')
    y = 1010 + 3 * 92 + 10
    o.append(k.img("cursor_flecha", 30, y, 32, 32) + k.img("cursor_sobre", 80, y, 32, 32)
             + label(124, y + 8, "cursor_flecha · cursor_sobre (punto caliente 3, 2)"))
    # the wheel
    W = 340
    wx, wy = 1230, 610
    o.append(k.img("rueda_fondo", wx, wy, W, W))
    for s in k.doc["rueda"]["sectores"]:
        st = {0: "encima", 1: "pulsado", 3: "apagado"}.get(s["orden"], "normal")
        o.append(k.img(f"rueda_sector_{st}", wx, wy, W, W, f"transform:rotate({s['angulo']}deg);transform-origin:50% 50%"))
    o.append(label(wx - 30, wy + W + 4, "rueda_fondo + rueda_sector: encima (0), pulsado (1), apagado (3), normal", 400))
    stage = f'<div id="stage" style="height:{H}px">{"".join(o)}</div>'
    cap = caption("Kit de la interfaz · la hoja de piezas (para Antía y para la revisión de Iria)", [
        "<b>CÓMO SE USA</b>: tareas-pc.md §3.26 (importar sin mips y con compresión de interfaz) y el manifiesto (márgenes "
        "de 9 cortes en px y en fracción, como los pide FSlateBrush; sombra, relleno, color del texto por estado y la rueda "
        "con el ángulo de cada sector). Iconos en blanco: se tiñen con el Tint del pincel. Iconos nuevos: leña, piedra y "
        "bellota (de carballo, Quercus robur, con su pedúnculo largo); el del códice, rehecho como laja grabada con cazoleta y surco (veto de Iria a la pluma); los demás, de iconos.svg de la maqueta.",
        MOTIF_LINES])
    return stage + cap


def build(doc, data, out_dir, fonts, scratch, root):
    k = Kit(doc, out_dir)
    data["vida"].setdefault("sin_organizador", "En «Una vida» no hay organizador.")
    head = f'<!doctype html><html lang="es"><head><meta charset="utf-8"><style>{css(fonts)}</style></head><body>'
    return {"kit-gestor": head + gestor(k, data["gestor"], scratch) + "</body></html>",
            "kit-una-vida": head + vida(k, data["vida"], scratch) + "</body></html>",
            "kit-piezas": head + hoja(k, scratch) + "</body></html>"}
