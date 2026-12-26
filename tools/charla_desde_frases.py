#!/usr/bin/env python3
"""Builds data/charla.json from Iria's phrase bank (docs/diseno/conversacion-frases.md).

The bank is the source of the texts; this script turns each "(*solo ...*)" note
into one condition of the closed list (CONDITIONS, twin of talk_cond in
sim/include/galsim/talk.hpp and of TALK_CONDITIONS in tools/validar_datos.py).
Parameters, topics and answers are written here (conversacion.md §8.1, §12, §13).
Run: python3 tools/charla_desde_frases.py  (rewrites data/charla.json)

M2 templates first, in the order of the bank; then M2b (§13.5, P1149-P1163: 1k, 1l,
2g, 7h-7l, 8g and topic 10) appended in M2B_ORDER. Template codes are their order
here: only append.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BANK = ROOT / "docs" / "diseno" / "conversacion-frases.md"
OUT = ROOT / "data" / "charla.json"

# M2b (§13.5): appended after the M2 templates in this order (codes only append).
M2B_ORDER = ["1k", "1l", "2g", "7h", "7i", "7j", "7k", "7l", "8g", "10a", "10b", "10c", "10d", "10e", "10f", "10h", "10i",
             "10g"]  # 10g: P1464 (ADR 0063 §21.13), after 10i (codes only append)
# 10g (P1464): one template per step of the theft case, like 1j (the core picks it by id).
THEFT_STEPS = (("Paso 1", "alba"), ("Paso 2", "sabido"), ("Paso 3", "pista"), ("Paso 4", "devuelto"), ("Paso 5", "perdido"),
               ("Paso 6", "devuelto_parte"))  # P1477 (ADR 0063 §21.19.5): given back while the house has another theft open
M2B = set(M2B_ORDER)

# Note of a text -> condition (first matching fragment wins).
NOTE_TO_COND = [
    # Iria (QA 4 of the food, 2c-3): «si: `comida_no_llega` de esa casa» is the fact's house, by the
    # core's count (casa_no_llega): comida_no_llega reads the larder's light, only for the replies.
    ("`comida_no_llega` de esa casa", "casa_no_llega"),
    # M2b (§13.4, conversacion-frases.md §12; Iria 19-12-2026: con_fuera, castro_viejo, herido_pariente)
    ("herido_pariente", "herido_pariente"),
    ("pariente_ofendida", "pariente_ofendida"),
    ("con_queja", "con_queja"),
    ("sin_queja", "sin_queja"),
    ("pastor_nino", "pastor_nino"),
    ("con_pago", "con_pago"),
    ("deslinde", "deslinde"),
    ("arreglo_herencia", "arreglo_herencia"),
    ("se_apaga", "se_apaga"),
    ("juramento", "juramento"),
    ("ruptura", "ruptura"),
    ("herencia_pariente", "herencia_pariente"),
    ("herencia_castro", "herencia_castro"),
    ("apartada_con_ninos", "apartada_con_ninos"),
    ("con_fuera", "con_fuera"),
    ("castro viejo", "castro_viejo"),
    ("echó una mano", "echo_una_mano"),  # P957
    ("ajena, de oídas", "ajena_de_oidas"),  # Iria, §12.11: third person, told as heard
    ("ajena:", "ajena"),                    # Iria, §12.11: who speaks is not of the house
    ("quien habla es de tu casa", "de_tu_casa"),  # QA 2 of M2 (Q2-3): topic 1 with her own house
    ("quien habla es de la casa", "de_la_casa"),  # Iria, §12.11: «hemos» only from the house
    ("helada tardía", "helada_tardia"),
    ("solo escanda", "cultivo_escanda"),
    ("mijo sembrado", "mijo_sembrado"),
    ("panizo sembrado", "panizo_sembrado"),
    ("tras la siembra", "tras_siembra"),
    ("en la siembra", "en_siembra"),
    ("otoño e invierno", "otono_invierno"),
    ("solo en otoño", "en_otono"),
    ("kChestIllness", "mal_de_pecho"),
    ("pone a alguien a cuidar", "alguien_cuida"),
    ("tiene bellota", "casa_con_bellota"),
    ("con bellota", "casa_con_bellota"),
    ("solo en primavera", "en_primavera"),
    ("se saltan comidas", "se_saltan_comidas"),
    ("menores en la casa", "hay_menores_en_casa"),
    ("kSeedEaten", "tras_simiente_comida"),
    ("con otro castro", "union_con_otro_castro"),
    ("pariente vivo en el castro", "tiene_pariente_en_castro"),
    ("60 años o más", "mayor_60"),
    ("menores de un año", "menor_de_un_ano"),
    ("kHousing` 4", "casa_habitable"),
    ("kHousing` 5", "casa_acabada"),
    ("solo leña", "zona_lena"),
    ("tras un «no»", "tras_un_no"),
    ("no tiene escasez", "casa_sin_escasez"),
    ("nivel menor", "pariente_con_menos_nivel"),
    ("no con Palabra", "no_palabra"),
    ("callada", "callada"),
    ("habladora", "habladora"),
    ("audaz", "audaz"),
    ("tímida", "timida"),
]
# Conditions written after the list in the bank (a "- " line), by template and text number.
EXTRA = {("3a", 1): "criatura_vive", ("8b", 5): "contagiado_adulto", ("8b", 6): "contagiado_adulto",
         ("9e", 1): "actividad_con_haz"}
ZONE_KIND = {"leña": "zona_lena", "pasto": "zona_pasto", "caza": "zona_caza", "pesca": "zona_pesca",
             "recolección": "zona_recoleccion", "piedra y barro": "zona_piedra_barro"}

TOPIC_OF = lambda key: int(re.match(r"\d+", key).group(0))

# P1355 (calidad-0082.md §16.4): the holes that name someone (a person, a house, a castro or a
# place). A text without any of them is «sin_sujeto» and never goes after «velada_entrada».
SUBJECT_HOLES = ("{persona}", "{los_de}", "{los_de2}", "{casa}", "{fuera}", "{fuera2}", "{muerto}", "{los_de_ofendida}",
                 "{madre}", "{nino}", "{pareja}", "{otra_persona}", "{pariente_suyo}", "{pariente}", "{pastor}", "{lugar}",
                 "{sitio}", "{a_zona}")


def parse_hearing(text):
    """§15.1 of the bank (Q2-12): by template key, the bank numbers marked «testigo» and «oidas»; the
    three columns together must name every numbered text of the template."""
    m = re.search(r"^### 15\.1 .*?(?=^### |^## |\Z)", text, re.M | re.S)
    if not m:
        raise SystemExit("falta §15.1 del banco (Q2-12)")
    out = {}

    def numbers(cell):
        cell = re.sub(r"\(.*?\)", "", cell).strip()
        if cell in ("—", "-", "ninguna", ""):
            return set()
        if cell.startswith("todas"):
            return "all"
        return {int(x) for x in re.findall(r"\d+", cell)}

    for line in m.group(0).splitlines():
        row = re.match(r"^\| (\d+[a-z]) `[a-z_]+` \|(.*)\|(.*)\|(.*)\|\s*$", line)
        if row:
            out[row.group(1)] = tuple(numbers(c) for c in row.groups()[1:])
    return out

# Fuente of each template (conversacion.md §8.1: fixed names the core reads).
SOURCE = {
    "1a": "tiempo_dia", "1b": "tiempo_dia", "1c": "tiempo_dia", "1d": "cosecha", "1e": "cosecha",
    "1f": "tiempo_anio", "1g": "tiempo_anio", "1h": "tiempo_anio", "1i": "faena", "1j": "anio_bellota",
    "2a": "catarro", "2b": "en_cama", "2c": "escasez", "2d": "escasez", "2e": "hambre_dias", "2f": "agotamiento",
    "3a": "nacimiento", "3b": "union", "3c": "muerte", "3d": "muerte",
    "4a": "obra_tarea_hecha", "4b": "obra_dano", "4c": "obra_estado", "4d": "obra_estado", "4e": "obra_estado",
    "4f": "casa_bajo_techo", "4g": "obra_sin_material",
    "5a": "asamblea", "5b": "asamblea", "5c": "asamblea",
    "6a": "encargo_visto", "6b": "zona_cambia",
    "7a": "lo_que_ha_pasado", "7b": "no_comida", "7c": "no_ayuda", "7d": "fiesta", "7e": "tarea_dejada",
    "7f": "compromiso_roto", "7g": "no_a_peticion",
    "8a": "habilidad", "8b": "contagio", "8c": "simiente", "8d": "agotamiento_repetido", "8e": "no_obra",
    "8f": "no_encargo",
    "9a": "pedir_cuidar", "9b": "pedir_obra", "9c": "obra_sin_material", "9d": "lena", "9e": "ayuda",
    "0": "sin_tema",
    # M2b (§13.5): the new sources, appended to kTalkSourceNames.
    "1k": "matanza", "1l": "matanza", "2g": "herido",
    "7h": "lo_que_ha_pasado", "7i": "lo_que_ha_pasado", "7j": "lo_que_ha_pasado", "7k": "lo_que_ha_pasado",
    "7l": "lo_que_ha_pasado", "8g": "herencia_ganado", "10a": "pleito", "10b": "pleito_cerrado",
    "10c": "pleito_cerrado", "10d": "pleito_cerrado", "10e": "apartada", "10f": "se_va", "10h": "robo_vecinos",
    "10i": "hablan_de_irse", "10g": "robo_casa",
}


# Iria (§12.11): a «Hoy» with a perfect («hemos dejado», «ha muerto»); twin of validar_datos.py.
def today_perfect(body):
    return bool(re.search(r"\bHoy\b", body)) and bool(
        re.search(r"\b(he|has|ha|hemos|habéis|han)\s+[a-záéíóúñ]+(ado|ido|to|cho|sto)\b", body))


def note_cond(note):
    for frag, cond in NOTE_TO_COND:
        if frag in note:
            return cond
    raise SystemExit(f"nota sin condición: {note!r}")


def parse_bank(text, dowry=None):
    templates = []  # (key, id, texts)
    cur = None
    sub_cond = None  # 1j: año bueno / año malo
    for line in text.splitlines():
        m = re.match(r"^#{3,5} (\d+[a-z]) `([a-z_]+)`", line)
        if m:
            sub_cond = None
            cur = {"key": m.group(1), "id": m.group(2), "texts": []}
            templates.append(cur)
            continue
        if line.startswith("## 10. Sin tema"):
            cur = {"key": "0", "id": "sin_tema", "texts": []}
            templates.append(cur)
            continue
        if line.startswith("#") or line.startswith("Respuesta única"):
            if line.startswith("#"):
                cur = None
            continue
        if cur is None:
            continue
        if cur["key"] == "10g":
            for head, step in THEFT_STEPS:
                if line.startswith(head + ","):
                    sub_cond = step
        if cur["key"] == "1j":
            if line.startswith("Año bueno"):
                sub_cond = "bellota_buena"
            elif line.startswith("Año malo"):
                sub_cond = "bellota_mala"
        # 3b: the coletilla con_dote (P1155), fixed order: three for kOut, the fourth for kIn.
        m = re.match(r"^\s+- «(.*?)»", line)
        if m and cur["key"] == "3b" and dowry is not None:
            dowry.append(m.group(1))
            continue
        m = re.match(r"^(\d+)\. «(.*?)»(.*)$", line)
        if m:
            n, body, rest = int(m.group(1)), m.group(2), m.group(3)
            # «(*a*)», «(*a*; *b*)», «(*word*…» and «(*a*; a note)» (2c-3, Iria)
            note = (re.search(r"\(\*(.*?)\*\)", rest) or re.search(r"\(\*([a-z_]+)\*", rest)
                    or re.search(r"\(\*(.*?)\*;", rest))
            first = False
            later = None
            marks = set()
            cond = EXTRA.get((cur["key"], n))
            if note:
                body_note = note.group(1)
                lm = re.search(r"contada más tarde: «(.*?)»", body_note)  # Iria, §12.11: the pair told later
                if lm:
                    later = lm.group(1)
                    body_note = body_note.replace(lm.group(0), "").strip("*; ")
                if "si: primera_vez" in body_note:  # P925: a mark next to the condition, if any
                    first = True
                    body_note = body_note.replace("si: primera_vez", "").strip("*; ")
                # M2b: several marks «*a*; *b*»; «no_a_tu_casa» is a mark like primera_vez (P1153,
                # P1179); «se suma a las demás…» is a note, not a condition.
                parts = [x.strip("*; ") for x in body_note.split("*; *")]
                if "no_a_tu_casa" in parts:
                    marks.add("no_a_tu_casa")
                parts = [x for x in parts if x and x != "no_a_tu_casa" and not x.startswith("se suma")]
                if len(parts) > 1:
                    raise SystemExit(f"{cur['key']}-{n}: más de una condición: {parts}")
                if parts:
                    cond = note_cond(parts[0])
            if first:
                cond = (cond, "primera_vez")
            if later:
                cond = {"cond": cond, "despues": later}
            if cur["key"] == "2c" and n == 1:  # the second sentence only if they skip meals
                cur["texts"].append(("En {casa} ya casi no les queda grano.", None, sub_cond, marks, n))
                cur["texts"].append((body, "se_saltan_comidas", sub_cond, set(marks), n))
                continue
            cur["texts"].append((body, cond, sub_cond, marks, n))
            continue
        m = re.match(r"^- (leña|pasto|caza|pesca|recolección|piedra y barro): «(.*)»", line)
        if m and cur["key"] == "6b":
            cur["texts"].append((m.group(2), ZONE_KIND[m.group(1)], None, set(), None))
    return templates


def text_entry(body, cond, marks=frozenset()):
    later = None
    if isinstance(cond, dict):
        cond, later = cond["cond"], cond["despues"]
    first = isinstance(cond, tuple)
    if first:
        cond = cond[0]
    # Iria (§12.11): «Hoy … hemos …» without its pair is never told a day later.
    only_today = later is None and today_perfect(body)
    face = "no_a_tu_casa" in marks
    # P1355 (Q2-12, §15.1 of the bank): «testigo» and «oidas» from the table; «sin_sujeto» by itself.
    hearing = [m for m in ("testigo", "oidas") if m in marks]
    no_subject = not any(h in body for h in SUBJECT_HOLES)
    if not cond and not first and not later and not only_today and not face and not hearing and not no_subject:
        return body
    entry = {"texto": body}
    if cond:
        entry["si"] = cond
    if first:
        entry["primera_vez"] = True
    if later:
        entry["despues"] = later
    if only_today:
        entry["solo_hoy"] = True
    if face:
        entry["no_a_tu_casa"] = True
    for m in hearing:
        entry[m] = True
    if no_subject:
        entry["sin_sujeto"] = True
    return entry


def mark_hearing(parsed, hearing):
    """P1355: «testigo» and «oidas» on the texts of §15.1, checked against the template's numbers."""
    by_key = {t["key"]: t for t in parsed}
    for key, (witness, heard, admit) in hearing.items():
        if key not in by_key:
            raise SystemExit(f"§15.1: plantilla desconocida {key}")
        texts = by_key[key]["texts"]
        nums = {n for *_, n in texts if n is not None}
        cols = [nums if c == "all" else c for c in (witness, heard, admit)]
        if cols[0] & cols[1] or cols[0] | cols[1] | cols[2] != nums:
            raise SystemExit(f"§15.1: {key} no reparte sus textos {sorted(nums)}: {cols}")
        for _, _, _, marks, n in texts:
            if n in cols[0]:
                marks.add("testigo")
            elif n in cols[1]:
                marks.add("oidas")


def build_templates(parsed):
    out = []
    by_key = {t["key"]: t for t in parsed}
    m2 = [t for t in parsed if t["key"] not in M2B]
    for t in m2 + [by_key[k] for k in M2B_ORDER]:
        if t["key"] == "1j":
            for sub in ("bellota_buena", "bellota_mala"):
                out.append({"id": f"anio_{sub}", "clave": "1j", "tema": 1, "fuente": SOURCE["1j"], "si": sub,
                            "textos": [text_entry(b, c, mk) for b, c, s, mk, _ in t["texts"] if s == sub],
                            "revisado_iria": False})
            continue
        if t["key"] == "10g":
            for _, step in THEFT_STEPS:
                texts = [text_entry(b, c, mk) for b, c, s, mk, _ in t["texts"] if s == step]
                if not texts:
                    raise SystemExit(f"10g: el paso {step} no tiene textos")
                out.append({"id": f"robo_casa_{step}", "clave": "10g", "tema": 10, "fuente": SOURCE["10g"], "textos": texts,
                            "revisado_iria": False})
            continue
        entry = {"id": t["id"], "clave": t["key"], "tema": TOPIC_OF(t["key"]), "fuente": SOURCE[t["key"]]}
        entry["textos"] = [text_entry(b, c, mk) for b, c, _, mk, _ in t["texts"]]
        entry["revisado_iria"] = False
        out.append(entry)
    return out


def P(pid, valor, unidad, nota):
    return {"id": pid, "valor": valor, "unidad": unidad, "certeza": "equilibrio", "nota": nota}


PARAMS = [
    P("p_charla_sin_tema", 0.1, "probabilidad", "Si no hay ningún tema candidato, alguien comenta algo sin contenido (§3)."),
    P("p_compania", 0.8, "probabilidad", "Sin tema ni charla sin contenido: la línea de compañía de M1 al pasar, que no corta (P926; 0,8 por R2)."),
    P("max_peticiones_dia", 1, "peticiones", "Peticiones nuevas al día, como mucho (§3)."),
    P("mult_casa", 1.3, "factor", "Quien habla es de tu casa (§3; 1,3 desde P927)."),
    P("mult_pariente", 1.5, "factor", "Pariente cercano: kinship con generaciones sumadas <= 3 (§3)."),
    P("mult_ya_sabido", 0.2, "factor", "Tu persona ya lo sabe (§3)."),
    P("mult_mayor", 1.5, "factor", "Tema 1: quien habla tiene 50 años o más (§5.1)."),
    P("mult_afectado", 2.0, "factor", "Quien habla es de la casa del suceso (§5)."),
    P("mult_confianza", 1.5, "factor", "Tema 7 con confianza baja, tema 8 con confianza alta (§5.7, §5.8)."),
    P("mult_faena", 0.3, "factor", "Peso del tema 1 en la plantilla 1i (§13.2)."),
    P("mult_obra_sin_suceso", 0.3, "factor", "Obra abierta sin suceso (§5.4)."),
    P("dias_sin_repetir", 7, "dias", "Mismo tema y asunto en estos días: peso 0 (§3)."),
    P("voces_por_hecho", 2, "voces", "Veces que un hecho puede llegar a tu persona en dias_sin_repetir: la segunda, solo de quien lo vio (P925)."),
    P("tope_confianza_charla", 2, "puntos", "Subida máxima por charlas, por casa, cada dias_sin_repetir (§7.1)."),
    P("max_sabido", 32, "cosas", "Lo que sabe tu persona, como mucho (§7.2)."),
    P("dias_memoria", 60, "dias", "Se olvida a los (§7.2)."),
    P("dias_memoria_agravio", 180, "dias", "Los agravios contigo (§7.2)."),
    P("max_compromisos", 3, "compromisos", "Abiertos a la vez (§7.3)."),
    P("confianza_cumplir", 2, "puntos", "Compromiso cumplido (§7.3)."),
    P("confianza_incumplir", -2, "puntos", "Compromiso incumplido (§7.3)."),
    P("dias_perdon", 30, "dias", "El mismo agravio en estos días: pedir perdón no devuelve nada (§7.4)."),
    P("dias_misma_frase", 10, "dias", "La misma frase de la misma persona no vuelve antes (CT9, R14)."),
    P("umbral_habladora", 0.4, "caracter", "callada <= -umbral, habladora >= +umbral (§13.1)."),
    P("umbral_audacia", 0.4, "caracter", "timida <= -umbral, audaz >= +umbral (§13.1)."),
    P("peso_texto_caracter", 3.0, "factor", "Un texto con condición de carácter que se cumple pesa esto (§13.1)."),
    P("dias_tras_siembra", 30, "dias", "tras_siembra: hasta estos días después de una siembra (§13.1)."),
    P("cosecha_buena", 1.05, "proporcion", "kg / esperados (§13.1)."),
    P("cosecha_mala", 0.80, "proporcion", "kg / esperados (§13.1)."),
    P("bellota_buena", 1.25, "factor", "kAcornYear (§13.1)."),
    P("bellota_mala", 0.60, "factor", "kAcornYear (§13.1)."),
    P("comida_margen", 0.25, "proporcion", "Semáforo de la comida: M = máx(1,25 × S, S + margen) (§13.1)."),
    P("bellota_casa_semanas", 1, "semanas", "casa_con_bellota (§13.1)."),
    P("simiente_dias", 60, "dias", "tras_simiente_comida (§13.1)."),
    P("obra_a_medias", 250, "milesimas", "Avance de la obra desde el que va a medias (§13.1)."),
    P("obra_casi", 750, "milesimas", "Avance desde el que está casi acabada (§13.1)."),
    P("no_comida_dias", 30, "dias", "tras_un_no (§13.1)."),
    P("lluvia_franjas", 2, "franjas", "1a/1b: lluvia en estas franjas de día, o temporal en una (§13.2)."),
    P("faena_dias", 14, "dias", "1i: días antes de la faena (§13.2)."),
    P("hambre_baja_dias", 7, "dias", "2e: hambre de estos días (§13.2)."),
    P("hambre_media_dias", 21, "dias", "2e grave: corta (§13.2, §6)."),
    P("escasez_sin_ayuda_dias", 14, "dias", "7b sin un «no» (§13.2)."),
    P("fiesta_parte_min", 0.6, "proporcion", "7d (§13.2)."),
    P("pocos_brazos", 1, "personas", "9b: en la obra de su casa ayer (§13.2)."),
    P("dias_chisme_persona", 30, "dias", "El chisme de la misma persona y el mismo oficio, como mucho una vez en estos días (P953)."),
    P("herencia_dias_respeto", 7, "dias", "8g no sale hasta el día siguiente a estos desde la muerte (P852: el 8.º día)."),
    P("mult_fuera_castro", 1.5, "factor", "10h: quien habla salió del castro hoy (pasto, encargo, partida) (P1159)."),
    P("dias_misma_frase_hecho", 14, "dias", "La misma frase del mismo hecho no la dice otra persona antes (CT9b, P1244)."),
    P("rumor_dias_min", 1, "dias", "Un pleito ajeno (10, 7h-7l) empieza a contarse tras estos días más, como poco (P1255)."),
    P("rumor_dias_max", 3, "dias", "... y como mucho (P1255: 1-5; acortado a 1-3 porque CB4 bajó de 60 % en --m2b-largo, 59 %)."),
]


RHYTHM_KEYS = ("velada_entrada", "aviso_dejaras", "reproche_motivo", "cumplido", "gracias", "velada_obra", "aviso_alba",
               # P972-P976 and the visits (§12.13-§12.14), passed from §15 and §17 of the bank.
               "velada_casa_obra", "cumplido_visita", "aviso_alba_p976", "aviso_alba_cambio", "pista_alba", "comida_respuesta",
               "comida_replica_1", "comida_replica_2", "comida_replica_3", "visita_plan", "visita_llegada",
               "visita_donde", "visita_balde", "gracias_visita", "gracias_luto", "obra_sin_tarea", "motivo_obra",
               # QA 3 of M2 (§12.16, P1164-P1175, Q3-12), passed from §19 of the bank.
               "alba_en_balde", "noche_en_balde", "motivo_balde", "corte_visita", "pista_corte_visita", "pista_alba_visita",
               "visita_rota", "respuesta_puerperio", "coletilla_lactante", "cumplido_obra", "viene_llegada", "viene_enfermo",
               "viene_nacimiento", "viene_luto", "muerte_criatura_parte",
               # Iria, 20-12-2026 (tablón): the death of a child told to its mother, father or sibling.
               "muerte_criatura_propia",
               # Iria, 20-12-2026 (P1207): the visit that comes to see the led person in bed (drawn, not fixed).
               "viene_ti_llegada", "viene_ti_enfermo",
               # Iria, 20-12-2026 (QA 4, §12.19, P1220-P1225): the evening already promised or of the assembly,
               # the family that tells its own child's death and birth, and the answer to the house of the fact.
               "pista_velada_ocupada", "pista_velada_asamblea", "alba_en_balde_asamblea", "muerte_criatura_cuenta_propia",
               "nacimiento_propio", "respuesta_misma_casa",
               # M2b (§12.20, P1239): 10h's own answers (Roi) and the replies to the first (Iria).
               "respuesta_robo_vecinos", "robo_vecino_replica",
               # P1242 (§12.21): the answers of topic 10 by case (A closed, B with the neighbours, C a party
               # speaks, D her house is a party) and their replies (Iria, 20-12-2026).
               "respuesta_cerrado", "replica_cerrado_como", "respuesta_no_cerrado", "replica_no_cerrado",
               "respuesta_con_fuera", "replica_con_fuera", "respuesta_parte", "replica_parte", "respuesta_tu_casa",
               "replica_tu_lado",
               # E2d (economia.md §16.6, P1279): the help between kin in Una vida, passed from §20 of the bank.
               # P1464 (ADR 0063 §21.13): 10g's answers by step and their replies, passed from §23 of the bank.
               "respuesta_robo_casa", "replica_robo_sabe", "replica_robo_ahora",
               # P1477 (ADR 0063 §21.19.5): «¿Y en qué ha quedado?» and its reply by the state of the case.
               "respuesta_robo_quedado", "replica_robo_quedado",
               "pide_grano", "pide_simiente", "respuesta_pide", "replica_pide_si", "replica_pide_mitad", "replica_pide_no", "pide_no_encabezas", "te_dan", "devuelven", "devuelven_parte", "gracias_devuelto", "devolver_ya", "replica_devolver_ya", "perdonar", "replica_perdonar", "te_perdonan", "deuda_10a", "deuda_10b", "deuda_10c", "deuda_10d", "replica_cerrado_como_deuda")
# Lists the core and the text read by position (twin of talk.cpp and validar_datos.py).
RHYTHM_FIXED = {"cumplido_visita": 2, "aviso_alba_p976": 2, "aviso_alba_cambio": 2, "pista_alba": 2, "comida_respuesta": 2,
                "visita_plan": 3, "visita_llegada": 3, "visita_donde": 10, "visita_balde": 4, "gracias_visita": 5,
                "obra_sin_tarea": 2, "motivo_obra": 4, "alba_en_balde": 6, "noche_en_balde": 2, "motivo_balde": 3,
                "corte_visita": 2, "pista_corte_visita": 1, "pista_alba_visita": 1, "visita_rota": 2, "respuesta_puerperio": 1,
                "coletilla_lactante": 1, "cumplido_obra": 1, "viene_llegada": 3, "muerte_criatura_parte": 2,
                "muerte_criatura_propia": 4, "pista_velada_ocupada": 2, "pista_velada_asamblea": 1,
                "alba_en_balde_asamblea": 2, "muerte_criatura_cuenta_propia": 2, "nacimiento_propio": 2,
                "respuesta_robo_vecinos": 2, "respuesta_robo_casa": 6, "replica_robo_sabe": 7, "replica_robo_ahora": 6, "respuesta_robo_quedado": 1, "replica_robo_quedado": 16, "respuesta_cerrado": 2, "replica_cerrado_como": 3, "respuesta_no_cerrado": 2,
                "respuesta_con_fuera": 2, "respuesta_parte": 3, "respuesta_tu_casa": 2, "replica_tu_lado": 3,
                "respuesta_pide": 3, "pide_no_encabezas": 3, "te_dan": 4, "devolver_ya": 1, "perdonar": 1, "deuda_10b": 3, "replica_cerrado_como_deuda": 3}


def parse_rhythm(text):
    """§14 of the bank (P949-P952, P957, P966): the words of the rhythm, by key; notes are not text."""
    out, cur, inside = {}, None, False
    for line in text.splitlines():
        if line.startswith("## "):
            inside = line.startswith("## 14.")
            cur = None
            continue
        if not inside:
            continue
        m = re.match(r"^### `([a-z_0-9]+)`", line)
        if line.startswith("### ") and not m:
            cur = None
            continue
        if m:
            cur = m.group(1)
            if cur not in RHYTHM_KEYS:
                raise SystemExit(f"§14: clave desconocida {cur!r}")
            out[cur] = []
            continue
        m = re.match(r"^\d+\. «(.*?)»", line)
        if m and cur:
            out[cur].append(m.group(1))
    missing = [k for k in RHYTHM_KEYS if not out.get(k)]
    if missing:
        raise SystemExit(f"§14: faltan {missing}")
    if len(out["aviso_dejaras"]) != 1:
        raise SystemExit("§14: aviso_dejaras lleva una sola frase")
    out["aviso_dejaras"] = out["aviso_dejaras"][0]
    for key, n in RHYTHM_FIXED.items():
        if len(out[key]) != n:
            raise SystemExit(f"§14: {key} lleva {n} frases (orden fijo), no {len(out[key])}")
    return out

# Topics: code, weight, validity days, answers (3; one default), replies.
def R(rid, textos, defecto=False, replicas=None):
    r = {"id": rid, "textos": textos}
    if defecto:
        r["por_defecto"] = True
    if replicas:
        r["replicas"] = replicas
    return r


def rep(si, textos):
    return {"si": si, "textos": textos}


# Topic 10 (§13.3, P851, P1156): the side of the speaker's house; the front-end takes the last
# reply that holds (lado_propio, else sin_lado, else with a side).
TOPIC_10 = {"id": "pleito", "codigo": 10, "peso": 1.3, "vigencia_dias": 14, "respuestas": [
    R("de_parte", ["¿Y vosotros de parte de quién estáis?"], replicas=[
        rep("", ["Con {lado}.", "Si hay que estar con alguien, con {lado}.", "En casa estamos con {lado}."]),
        rep("sin_lado", ["Con ninguno. Que lo arreglen ellos.", "Nosotros no nos metemos."]),
        rep("lado_propio", ["¿Tú qué crees? Con los nuestros.", "Con los nuestros, claro."])]),
    R("entre_parientes", ["Que lo arreglen entre parientes."], replicas=[rep("", ["Eso digo yo.", "A ver si es verdad."])]),
    R("no_me_meto", ["No me meto."], True)]}

TOPICS = [
    {"id": "sin_tema", "codigo": 0, "peso": 0.0, "vigencia_dias": 1, "respuestas": [
        R("ya_ves", ["Ya ves."], True), R("ya_ves_2", ["Ya ves."]), R("ya_ves_3", ["Ya ves."])]},
    {"id": "cosecha_tiempo", "codigo": 1, "peso": 0.6, "vigencia_dias": 3, "respuestas": [
        # Q2-3 (Iria, 19-12-2026): with someone of her own house, «¿Y nosotros?…» and its own
        # replies, listed after the others: the front-end takes the last reply that holds then.
        R("y_la_vuestra", ["¿Y la vuestra cómo viene?",
                           {"texto": "¿Y nosotros? ¿Llegaremos a la siega?", "si": "de_tu_casa"}], replicas=[
            rep("comida_va_bien", ["Bien. Este año llegamos.", "No nos podemos quejar.", "Va bien, si no se tuerce."]),
            rep("comida_va_justa", ["Justa. Habrá que mirar cada puñado.", "Llegaremos, pero apretados.", "Ni bien ni mal."]),
            rep("comida_no_llega", ["No llegamos a la siega.", "Mal. Ya miramos los cestos con miedo.",
                                    "Antes de la siega nos vamos a ver apurados."]),
            rep("comida_va_bien", ["Llegamos, y con algo de sobra.", "Si no se tuerce, sí.", "No nos podemos quejar."]),
            rep("comida_va_justa", ["Llegaremos, pero apretados.", "Por poco.", "Justos. Habrá que mirar cada puñado."]),
            rep("comida_no_llega", ["Me temo que no.", "No. Antes de la siega nos vamos a ver apurados.",
                                    "No llegamos. Ya miro los cestos con miedo."])]),
        R("os_ayudo", [{"texto": "Mañana os ayudo a meterla.", "si": "en_siega"}, "Habrá que darse prisa."]),
        R("ya_veremos", ["Ya veremos."], True)]},
    # P971 (Iria, 19-12-2026): the texts under «ajena» are said when who speaks is not of the
    # house of the fact; under «de_tu_casa», of her own house told by who did it (P973). The
    # front-end takes the group of the role and, inside it, the text by its place (as before).
    {"id": "hambre_enfermo", "codigo": 2, "peso": 1.6, "vigencia_dias": 7, "respuestas": [
        R("ire_a_ver", ["Iré a ver{lo|la}.", "Pasaré por su casa.",
                        {"texto": "Mañana iré a ver{lo|la}.", "si": "ajena"}, {"texto": "Mañana pasaré por su casa.", "si": "ajena"}]),
        # «ajena», by place: who speaks heads your house, you head yours, anyone else.
        R("algo_podemos_dar", [{"texto": "Veré qué podemos hacer.", "si": "tu_casa_encabezas"}, "Lo hablaré en casa.",
                               {"texto": "¿Y nosotros qué podemos hacer?", "si": "ajena"},
                               {"texto": "Veré qué podemos hacer.", "si": "ajena"},
                               {"texto": "Habrá que decirlo en casa.", "si": "ajena"}]),
        R("que_se_cuide", ["Que se cuide.", "Que haya suerte."], True)]},
    {"id": "union_nacimiento_muerte", "codigo": 3, "peso": 1.4, "vigencia_dias": 7, "respuestas": [
        R("felicitar", ["Que crezca fuerte.", "Que les vaya bien.", {"texto": "Que os vaya bien juntos.", "si": "hablas_con_la_pareja"},
                        "Lo siento mucho.", {"texto": "Lo siento por los suyos.", "si": "ajena"}]),
        # P971: «Mañana iré a veros» if who speaks is of that house (Iria, §16.5).
        R("ire_a_verlos", ["Iré a verlos.", {"texto": "Mañana iré a verlos.", "si": "ajena"},
                           {"texto": "Mañana iré a veros.", "si": "de_la_casa"}]),
        R("preguntar", ["¿Y {madre}, cómo está?", "¿Y dónde vivirán?", "¿Qué ha pasado?"], True, replicas=[
            rep("nace_vivo", ["Cansada, pero bien.", "Bien. Ya le ha dado el pecho.", "Bien, gracias a la que la ayudó."]),
            rep("causa_fondo_mayor", ["Era mayor. Se le acabó la vida.", "Se fue apagando poco a poco.", "Ya no tenía fuerzas."]),
            rep("causa_fondo_menor", ["No se sabe. Le dio un mal y no salió de él.", "Enfermó y en pocos días se fue.", "Nadie lo esperaba."]),
            rep("causa_parto_criatura_vive", ["Murió al parir. La criatura vive."]),
            rep("causa_parto_criatura_muere", ["Murió al parir, y la criatura con ella."]),
            rep("causa_hambre", ["El hambre. No había con qué.", "No aguantó el hambre."]),
            rep("causa_mal_de_pecho", ["El mal del pecho se {lo|la} llevó.", "El pecho. No pudo con él."]),
            rep("causa_violencia", ["Una herida que no se cerró.", "La herida se puso mala."])])]},
    {"id": "obra", "codigo": 4, "peso": 1.2, "vigencia_dias": 5, "respuestas": [
        R("mano_manana", ["Mañana os echo una mano.", {"texto": "Mañana iré a echarles una mano.", "si": "ajena"},
                          {"texto": "A ver si mañana puedo ir yo.", "si": "de_tu_casa"}]),
        R("cuanto_falta", ["¿Cuánto os falta?", {"texto": "¿Cuánto les falta?", "si": "ajena"},
                           {"texto": "¿Cuánto nos falta?", "si": "de_tu_casa"}], replicas=[
            rep("obra_casi_acabada", ["Poco: {falta}.", "Lo último."]),
            rep("obra_a_medias", ["A medias.", "Estamos con {falta}, y aún hay más."]),
            rep("obra_empezada", ["Casi todo. Acabamos de empezar.", "Mucho todavía."]),
            # Iria (banco §18.1-4): the same, said of another house (who speaks is not of the house of
            # the work, the role of the question); the front-end takes the last that holds then.
            rep("obra_casi_acabada", ["Poco: {falta}.", "Lo último."]),
            rep("obra_a_medias", ["A medias.", "Están con {falta}, y aún hay más."]),
            rep("obra_empezada", ["Casi todo. Acaban de empezar.", "Mucho todavía."])]),
        R("bien_va", ["Bien va.", "Mala suerte.", {"texto": "Bien les va.", "si": "ajena"}, {"texto": "Mala suerte.", "si": "ajena"}], True)]},
    {"id": "asamblea", "codigo": 5, "peso": 1.0, "vigencia_dias": 5, "respuestas": [
        R("tambien", ["Yo también lo veo así.", "Yo diría que sí."]),
        R("de_otra_manera", ["Yo lo veo de otra manera.", "Yo diría que no."]),
        R("ya_veremos", ["Ya veremos."], True)]},
    {"id": "encargo", "codigo": 6, "peso": 1.3, "vigencia_dias": 7, "respuestas": [
        R("donde", ["¿Dónde exactamente?"], replicas=[
            rep("", ["En {lugar}. Te puedo llevar.", "En {lugar}, no tiene pérdida.", "En {lugar}, por la parte de abajo."])]),
        R("a_los_mayores", ["Hay que decírselo a los mayores."]),
        R("bien_visto", ["Bien visto.", "Habrá que mirarlo."], True)]},
    {"id": "queja", "codigo": 7, "peso": 0.9, "vigencia_dias": 14, "respuestas": [
        R("razon", ["Tienes razón."]),
        R("no_es_para_tanto", ["No es para tanto."]),
        R("en_la_asamblea", ["Eso dilo cuando se junten las casas."], True)],
     "contigo": {"peso": 1.5, "vigencia_dias": 21, "respuestas": [
        R("perdon", ["Tienes razón. No volverá a pasar."]),
        R("otra_cosa", ["Tenía otra cosa."], True),
        R("no_es_asunto", ["No es asunto tuyo."])]}},
    {"id": "chisme", "codigo": 8, "peso": 0.7, "vigencia_dias": 10, "respuestas": [
        R("quien_lo_dice", ["¿Quién te lo ha dicho?"], replicas=[
            rep("lo_vio", ["Lo vi yo.", "Estaba allí."]), rep("se_dice", ["Se dice por ahí.", "Me lo contaron."])]),
        R("no_me_gusta", ["No me gusta hablar de los demás."]),
        R("algo_habia_oido", ["Algo había oído."], True)]},
    {"id": "peticion", "codigo": 9, "peso": 1.1, "vigencia_dias": 1, "respuestas": [
        R("cuenta_conmigo", ["Sí, cuenta conmigo."], replicas=[rep("", ["Te lo agradezco.", "Bien. Así da gusto.", "Ya sabía yo."])]),
        R("no_puedo", ["{cuando} no puedo: me toca {tarea}."]),
        R("no", ["No.", "Esta vez no."], True)]},
    TOPIC_10,
]


# P1289 (§21 of the bank): the groups of answers of topic 1 and their templates. The texts are
# written here, like the topics' answers, and checked against §21 (check_groups).
GROUP_OF = {"1a": "tiempo", "1c": "tiempo", "1g": "tiempo", "1h": "tiempo", "1i": "faena", "1j": "bellota",
            "1k": "matanza", "1l": "matanza",
            # P1354 (§22 of the bank): the rain in the harvest, her own harvest done, the praise.
            "1b": "siega", "1e": "cosecha_hecha", "8a": "elogio"}


def own(text):
    return {"texto": text, "si": "de_tu_casa"}


def topic1_groups():
    replies = TOPICS[1]["respuestas"][0]["replicas"]  # the replies by the reserves of §1, unchanged
    reserves = "¿Y nosotros? ¿Llegaremos a la siega?"
    return [
        {"id": "tiempo", "respuestas": [
            R("lena_a_mano", ["Habrá que tener leña a mano."]),
            dict(R("peor_en_siega", ["Peor sería en la siega."]), cerrada_si="en_siega"),
            R("ya_pasara", ["Ya pasará."], True)]},
        {"id": "faena", "respuestas": [
            # Iria (§21): to her own house, «Allí estaré.» (no new promise: the chore is her house's).
            R("necesitais_manos", ["¿Necesitáis manos?", own("Allí estaré.")]),
            R("estaremos", ["Estaremos."]),
            R("ya_veremos", ["Ya veremos."], True)]},
        {"id": "bellota", "respuestas": [
            R("como_andais_grano", ["¿Y vosotros, cómo andáis de grano?", own(reserves)], replicas=replies),
            R("lo_que_de_el_monte", ["Lo que dé el monte, eso habrá."]),
            R("ya_veremos", ["Ya veremos."], True)]},
        {"id": "matanza", "respuestas": [
            R("como_andais_invierno", ["¿Y vosotros, cómo andáis para el invierno?", own(reserves)], replicas=replies),
            R("mejor_asi", ["Mejor así."]),
            R("ya_veremos", ["Ya veremos."], True)]},
        # P1354 (§22): «os_ayudo» keeps its id: the promise of the help in the harvest (LifeSystem::promise_for).
        # To her own house, «Mañana la metemos.» (no new promise: the harvest is her house's).
        {"id": "siega", "respuestas": [
            R("os_ayudo", ["Mañana os ayudo a meterla.", own("Mañana la metemos.")]),
            R("a_ver_si_escampa", ["A ver si escampa."]),
            R("ya_veremos", ["Ya veremos."], True)]},
        # The reply by the harvest of the speaker's house (the condition of 1d's coletilla); neither good
        # nor bad, the last (the front-end takes the first that holds).
        {"id": "cosecha_hecha", "respuestas": [
            R("ha_dado_bien", ["¿Ha dado bien?", own("¿Y cuánto ha dado?")], replicas=HARVEST_REPLIES),
            R("ya_esta_dentro", ["Ya está dentro, que es lo que importa."]),
            R("una_cosa_menos", ["Una cosa menos, sí."], True)]},
    ]


# P1354 (§22): the replies to «¿Ha dado bien?» (checked against the bank by check_groups).
HARVEST_REPLIES = [
    rep("cosecha_buena", ["Mejor de lo que pensábamos.", "No nos quejamos."]),
    rep("cosecha_mala", ["Poco. Pero algo es.", "Menos que otros años."]),
    rep("", ["No nos quejamos."])]


def topic8_groups():
    """P1354 (§22): 8a, the praise, with its own answers; the gossip (8b-8g) keeps the topic's."""
    return [{"id": "elogio", "respuestas": [
        R("se_lo_ha_ganado", ["Se lo ha ganado."]),
        R("que_nos_ensene", ["A ver si nos enseña a los demás."]),
        R("ya_se_le_ve", ["Ya se le ve."], True)]}]


def parse_groups(text):
    """§21 and §22 of the bank: the three answers of each group (by key), the texts without answer
    (P1290), the words to her own house («Con alguien de tu casa, la 1 es «…»») and the replies by
    condition («- buena: «…» · «…»»)."""
    groups, own_words, replies, none = {}, {}, {}, None
    for sec in ("21", "22"):
        m = re.search(r"^## " + sec + r"\..*?(?=^## |\Z)", text, re.M | re.S)
        if not m:
            raise SystemExit(f"falta §{sec} del banco (respuestas por grupo)")
        cur = None
        for line in m.group(0).splitlines():
            h = re.match(r"^### `respuesta_([a-z_]+)`", line)
            if h:
                cur = h.group(1)
                groups[cur] = []
                continue
            if line.startswith("**Sin respuesta"):
                cur = None
                none = re.findall(r"«(.*?)»", line)
                continue
            if line.startswith("Con alguien de tu casa, la 1 es «") and cur:
                own_words[cur] = re.match(r"^Con alguien de tu casa, la 1 es «(.*?)»", line).group(1)
            r = re.match(r"^\s+- ([a-z ]+): (.*)$", line)
            if r and cur:
                replies.setdefault(cur, {})[r.group(1)] = re.findall(r"«(.*?)»", r.group(2))
            a = re.match(r"^\d+\. «(.*?)»", line)
            if a and cur:
                groups[cur].append(a.group(1))
    if none is None:
        raise SystemExit("§21: faltan las frases «Sin respuesta» (P1290)")
    return groups, set(none), own_words, replies


def check_groups(groups, bank_groups, own_words=None, replies=None):
    for g in groups:
        said = [a["textos"][0] for a in g["respuestas"]]
        if bank_groups.get(g["id"]) != said:
            raise SystemExit(f"§21-22: el grupo {g['id']} no coincide con el banco: {said} frente a {bank_groups.get(g['id'])}")
        # §22: the 1 to her own house and the replies, as the bank says them.
        if own_words and g["id"] in own_words:
            mine = [t["texto"] for t in g["respuestas"][0]["textos"] if isinstance(t, dict) and t.get("si") == "de_tu_casa"]
            if mine != [own_words[g["id"]]]:
                raise SystemExit(f"§22: el grupo {g['id']} dice a su casa {mine}, el banco «{own_words[g['id']]}»")
        if replies and g["id"] in replies:
            by_cond = {"buena": "cosecha_buena", "mala": "cosecha_mala", "ni buena ni mala": ""}
            bank = {by_cond[k]: v for k, v in replies[g["id"]].items()}
            ours = {r["si"]: r["textos"] for r in g["respuestas"][0].get("replicas", [])}
            if bank != ours:
                raise SystemExit(f"§22: las réplicas del grupo {g['id']} no coinciden con el banco: {ours} frente a {bank}")


def main():
    bank = BANK.read_text(encoding="utf-8")
    dowry = []
    parsed = parse_bank(bank, dowry)
    if len(dowry) != 4:
        raise SystemExit(f"3b: la coletilla con_dote lleva 4 frases (orden fijo), no {len(dowry)}")
    rhythm = parse_rhythm(bank)
    rhythm["coletilla_dote"] = dowry
    bank_groups, no_answer, own_words, replies = parse_groups(bank)
    groups = topic1_groups()
    check_groups(groups, bank_groups, own_words, replies)
    TOPICS[1]["grupos"] = groups
    gossip = topic8_groups()
    check_groups(gossip, bank_groups, own_words, replies)
    TOPICS[8]["grupos"] = gossip
    mark_hearing(parsed, parse_hearing(bank))
    templates = build_templates(parsed)
    marked = set()
    for t in templates:
        if t["clave"] in GROUP_OF:
            t["grupo_respuesta"] = GROUP_OF[t["clave"]]
        for k, x in enumerate(t["textos"]):
            body = x if isinstance(x, str) else x["texto"]
            if t["tema"] == 1 and body in no_answer:
                t["textos"][k] = dict({"texto": body} if isinstance(x, str) else x, sin_respuesta=True)
                marked.add(body)
    if marked != no_answer:
        raise SystemExit(f"§21: frases sin respuesta que no están en el tema 1: {sorted(no_answer - marked)}")
    doc = {
        "esquema": "charla",
        "version": 1,
        "descripcion": "Temas de charla de Una vida (M2; docs/diseno/conversacion.md §8.1, §12, §13; P530-P538, "
                       "P695-P701, P785-P795). Textos del banco de Iria (conversacion-frases.md), generados con "
                       "tools/charla_desde_frases.py. Todo el equilibrio es provisional y sin medir salvo lo que "
                       "diga galsim_life_criteria --charla.",
        "fuentes_textos": "docs/diseno/conversacion-frases.md",
        "registros": PARAMS,
        "con_haz": ["acarrear", "recolectar", "construir"],
        "ritmo": rhythm,
        "temas": TOPICS,
        "plantillas": templates,
    }
    OUT.write_text(json.dumps(doc, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(f"{OUT.relative_to(ROOT)}: {len(doc['plantillas'])} plantillas")


if __name__ == "__main__":
    sys.exit(main())
