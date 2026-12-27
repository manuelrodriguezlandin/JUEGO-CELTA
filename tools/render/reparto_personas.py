"""The 36 MetaHuman people of Castrolandin (demo-arte.md section 2.1-2.4, Iria 2.11 and 3.1): reparto.json and its sheet.

Writes game/Fuentes/Personas/reparto.json, one card per person (sex, age, family, height, build, skin, eyes, hair,
hairstyle, beard, brows, teeth, clothes and what they carry), with the certainty of each kind of thing in the header,
and docs/capturas/render/reparto-36.jpg, a sheet of the 36 drawn as flat figures to scale with their colours: it is
not a render of faces (those are made on the brother's PC, tools/unreal/metahuman_gente.py), only what the cards say,
for Iria and the director.

The cast is written by hand below (who is in which house, who wears a band, a knife, a pattern...) so that the quotas
of Iria hold person by person; what follows from the age (height, teeth, wrinkles, grey hair) is computed. Always the
same file. Pillow for the sheet; the JSON with the standard library:

  python3 tools/render/reparto_personas.py               # both
  python3 tools/render/reparto_personas.py --solo-json   # only reparto.json
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT_JSON = os.path.join(ROOT, "game", "Fuentes", "Personas", "reparto.json")
OUT_SHEET = os.path.join(ROOT, "docs", "capturas", "render", "reparto-36.jpg")
FONTS = os.path.join(HERE, "maqueta_menus", "fuentes")

# Wool and dyes of biblia-visual.md 2.2 with Iria's changes (27-12, demo-arte 2.12 and 3.2): the ochre is 957040,
# the grey cloak 756c60; no blue, no green, no linen, no gold.
WOOL = {"negro_pardo": "#2b2420", "pardo_oscuro": "#4a3628", "pardo": "#6b4f37", "gris": "#756c60", "crudo": "#b3a68c"}
DYE = {"teja": "#7e4230", "rosado": "#977064", "pardo_rojizo": "#6c3d28", "ocre": "#957040"}
LEATHER = "#4b3221"
SKIN = ["#b98a68", "#a87856", "#c49a78"]       # LethesPersonClothes.cpp Skin, the same three tones
HAIR = {"negro_pardo": "#231a14", "castano_oscuro": "#3a281b", "castano_medio": "#5e4430", "rojizo": "#6e3b22"}
EYES = {"pardos": "#4a3020", "avellana": "#6b5530", "grises": "#7d8580", "azules": "#5f7487"}
TRAMOS = [("criaturas", 2, 5), ("ninos", 6, 13), ("jovenes", 14, 24), ("adultos", 25, 39), ("mayores", 40, 54),
          ("viejos", 55, 99)]
# WHO medians (cm) by completed year: the 2006 standard for 2-4 years and the 2007 reference for 5-19. Written from
# memory and checked against nothing here (who.int does not open from the cloud): Iria put them in tareas-pc.md 4 to
# be checked against the WHO tables. They are used only as the SHAPE of growth, as a share of the adult median.
WHO = {"M": {2: 87.1, 3: 96.1, 4: 103.3, 5: 110.0, 6: 116.0, 7: 121.7, 8: 127.3, 9: 132.6, 10: 137.8, 11: 143.1,
             12: 149.1, 13: 156.0, 14: 163.2, 15: 169.0, 16: 172.9, 17: 175.2, 18: 176.1, 19: 176.5},
       "F": {2: 85.7, 3: 95.1, 4: 102.7, 5: 109.4, 6: 115.1, 7: 120.8, 8: 126.6, 9: 132.5, 10: 138.6, 11: 145.0,
             12: 151.2, 13: 156.4, 14: 159.8, 15: 161.7, 16: 162.5, 17: 162.9, 18: 163.1, 19: 163.2}}
ADULT = {"F": 155.0, "M": 163.0}
# Iria (27-12, demo-arte 2.13): a child is the adult of the bible times the share of the adult height that a child of
# that "growth age" has today, and the growth age runs behind the real one: from 0 at 6 years to a year at 10-11, more
# in the spurt, and back to 0 when growth ends (later than today: 18 in her, 20 in him). [RECONSTRUCCION] by general
# auxology of poorly fed populations (later puberty, growth that goes on longer); the points are a proposal of art.
DELAY = {"M": [(6, 0.0), (11, 1.0), (14, 1.5), (16, 1.5), (20, 0.0)],
         "F": [(6, 0.0), (10, 1.0), (13, 1.5), (15, 1.5), (18, 0.0)]}
GROWN = {"F": 18, "M": 20}


def piecewise(points, x):
    if x <= points[0][0]:
        return points[0][1]
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        if x <= x1:
            return y0 + (y1 - y0) * (x - x0) / float(x1 - x0)
    return points[-1][1]


def who_at(sex, age):
    table = WHO[sex]
    a = max(2.0, min(19.0, age))
    lo = int(a)
    hi = min(19, lo + 1)
    return table[lo] + (table[hi] - table[lo]) * (a - lo)


# id, house, sex, age, parents (ids in the cast), hair, eyes, skin, hairstyle, beard, band (wool colour or ""),
# knife, pattern ("" or bandas/cuadros/cenefa), work or note
CAST = [
    ("MH_01", "A", "M", 49, [], "castano_oscuro", "pardos", 1, "atado_atras", "corta_desigual", "", True, "", "encabeza la casa A; entradas"),
    ("MH_02", "A", "F", 43, [], "negro_pardo", "pardos", 0, "recogido_bajo_manto", "", "", True, "bandas", "mayor"),
    ("MH_03", "A", "M", 23, ["MH_01", "MH_02"], "castano_oscuro", "avellana", 1, "coleta", "rala", "teja", False, "", "joven casado; cinta (Estrabón III 3, 7)"),
    ("MH_04", "A", "F", 22, [], "castano_oscuro", "pardos", 2, "mono_bajo", "", "", False, "", "nuera, de otra casa"),
    ("MH_05", "A", "F", 19, ["MH_01", "MH_02"], "rojizo", "grises", 2, "trenza", "", "crudo", False, "bandas", "la única pelirroja del reparto (Iria: uno o dos como mucho)"),
    ("MH_06", "A", "M", 13, ["MH_01", "MH_02"], "castano_medio", "pardos", 1, "suelto_revuelto", "", "", False, "", ""),
    ("MH_07", "A", "F", 8, ["MH_01", "MH_02"], "negro_pardo", "pardos", 0, "trenza", "", "", False, "", "niña con trenza (§3.1)"),
    ("MH_08", "B", "M", 64, [], "castano_oscuro", "pardos", 1, "atado_atras", "corta_desigual", "", True, "", "viejo; encabeza la casa B; calvo de coronilla"),
    ("MH_09", "B", "M", 45, ["MH_08"], "negro_pardo", "pardos", 1, "coleta", "rasurado_malo", "", False, "", "rasurado mal, con cortes y sombra desigual (con qué filo, [SIN VERIFICAR]: indumentaria §2.12)"),
    ("MH_10", "B", "F", 39, [], "castano_oscuro", "pardos", 0, "mono_bajo", "", "", False, "", "lleva el único collar de cuentas de vidrio del grupo"),
    ("MH_11", "B", "M", 20, ["MH_09", "MH_10"], "castano_oscuro", "grises", 0, "coleta", "rala", "pardo", False, "", "cinta"),
    ("MH_12", "B", "F", 15, ["MH_09", "MH_10"], "negro_pardo", "pardos", 0, "trenza", "", "", False, "", ""),
    ("MH_13", "B", "M", 9, ["MH_09", "MH_10"], "castano_oscuro", "azules", 0, "suelto_revuelto", "", "", False, "", ""),
    ("MH_14", "B", "F", 2, ["MH_09", "MH_10"], "castano_oscuro", "pardos", 0, "suelto_sin_cortar", "", "", False, "", "criatura de 2 años"),
    ("MH_15", "C", "F", 58, [], "castano_oscuro", "grises", 1, "recogido_bajo_manto", "", "", True, "", "vieja viuda; la que cura (cuchillo pequeño, indumentaria §3)"),
    ("MH_16", "C", "M", 37, ["MH_15"], "negro_pardo", "pardos", 1, "atado_atras", "corta_desigual", "", True, "", "encabeza la casa C"),
    ("MH_17", "C", "F", 36, [], "castano_oscuro", "avellana", 2, "trenza", "", "", False, "cuadros", ""),
    ("MH_18", "C", "M", 17, ["MH_16", "MH_17"], "castano_oscuro", "pardos", 1, "suelto", "rala", "rosado", False, "", "pastor: capa de piel de oveja y gorro de piel en invierno"),
    ("MH_19", "C", "F", 12, ["MH_16", "MH_17"], "castano_medio", "pardos", 2, "trenza", "", "", False, "", ""),
    ("MH_20", "C", "M", 8, ["MH_16", "MH_17"], "castano_oscuro", "pardos", 1, "suelto_revuelto", "", "", False, "", ""),
    ("MH_21", "C", "M", 3, ["MH_16", "MH_17"], "castano_oscuro", "avellana", 2, "suelto_sin_cortar", "", "", False, "", "criatura de 3 años"),
    ("MH_22", "D", "M", 34, [], "castano_oscuro", "pardos", 0, "coleta", "corta_desigual", "", True, "", "encabeza la casa D"),
    ("MH_23", "D", "F", 32, [], "negro_pardo", "pardos", 0, "mono_bajo", "", "", False, "cenefa", ""),
    ("MH_24", "D", "F", 10, ["MH_22", "MH_23"], "negro_pardo", "grises", 0, "suelto_revuelto", "", "", False, "", ""),
    ("MH_25", "D", "M", 7, ["MH_22", "MH_23"], "castano_medio", "pardos", 0, "flequillo", "", "", False, "", "el único flequillo del reparto (Iria, §2.11, 4)"),
    ("MH_26", "D", "F", 4, ["MH_22", "MH_23"], "negro_pardo", "pardos", 0, "suelto_sin_cortar", "", "", False, "", "criatura de 4 años"),
    ("MH_27", "E", "M", 31, [], "castano_oscuro", "pardos", 2, "suelto", "corta_desigual", "pardo_rojizo", True, "", "encabeza la casa E; cinta"),
    ("MH_28", "E", "F", 30, [], "castano_oscuro", "pardos", 1, "trenza", "", "", False, "", ""),
    ("MH_29", "E", "M", 11, ["MH_27", "MH_28"], "negro_pardo", "avellana", 1, "suelto_revuelto", "", "", False, "", ""),
    ("MH_30", "E", "F", 6, ["MH_27", "MH_28"], "castano_oscuro", "pardos", 2, "suelto_revuelto", "", "", False, "", ""),
    ("MH_31", "F", "F", 51, [], "negro_pardo", "avellana", 1, "recogido_bajo_manto", "", "", True, "", "viuda; encabeza la casa F"),
    ("MH_32", "F", "F", 25, ["MH_31"], "castano_medio", "pardos", 1, "trenza", "", "ocre", False, "", "cinta"),
    ("MH_33", "F", "M", 26, [], "castano_oscuro", "azules", 2, "coleta", "sombra_desigual", "", False, "", "yerno, de otra casa; sin barba, con la sombra desigual"),
    ("MH_34", "F", "M", 15, ["MH_31"], "negro_pardo", "pardos", 1, "suelto", "lampino", "crudo", False, "", "cinta"),
    ("MH_35", "G", "M", 28, [], "castano_medio", "pardos", 0, "coleta", "corta_desigual", "teja", True, "", "encabeza la casa G, pareja joven sin hijos; cinta"),
    ("MH_36", "G", "F", 27, [], "castano_oscuro", "grises", 2, "trenza", "", "", False, "bandas", ""),
]


def unit(text):
    """A number in [0, 1) from a text (FNV-1a 32, as terreno_horneado.stable_unit): the same every run."""
    h = 2166136261
    for b in text.encode("utf-8"):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h / 2.0 ** 32


def tramo(age):
    return next(name for name, lo, hi in TRAMOS if lo <= age <= hi)


def height(pid, sex, age):
    """cm: adults the bible's 155 / 163 +- 6; children and the young, the adult times the WHO share at their growth
    age (DELAY), +- 3 %. Each person a little off the median, always the same."""
    spread = unit(pid + "/altura") * 2 - 1
    if age >= GROWN[sex]:
        return round(ADULT[sex] + 6 * spread)
    look = age - piecewise(DELAY[sex], age)
    share = who_at(sex, look) / WHO[sex][19]
    return round(ADULT[sex] * share * (1 + 0.03 * spread))


def teeth(pid, age):
    """MetaHuman's teeth controls (Worn Down, Receding Gums, Variation) and the rest for the material, by age
    (indumentaria-y-aspecto.md 2.12; Iria 2.11, 3: never white, some crowding below, mixed teeth from 6 to 12)."""
    u = unit(pid + "/dientes")
    if age <= 5:
        d = dict(denticion="de leche", desgaste=0.0, encias=0.0, perdidas=0, sarro="poco")
    elif age <= 12:
        d = dict(denticion="mixta: huecos y piezas de distinto tamaño", desgaste=0.05, encias=0.0, perdidas=0, sarro="poco")
    elif age <= 24:
        d = dict(denticion="completa", desgaste=round(0.15 + 0.15 * u, 2), encias=0.05, perdidas=0, sarro="en el cuello de los de abajo")
    elif age <= 39:
        d = dict(denticion="completa", desgaste=round(0.35 + 0.2 * u, 2), encias=0.15,
                 perdidas=0 if u < 0.55 else (1 if u < 0.9 else 2), sarro="visible")
    elif age <= 54:
        d = dict(denticion="gastada hasta la dentina", desgaste=round(0.6 + 0.2 * u, 2), encias=round(0.3 + 0.2 * u, 2),
                 perdidas=1 + int(4 * u), sarro="visible")
    else:
        d = dict(denticion="muchas piezas perdidas; la boca algo hundida", desgaste=round(0.85 + 0.1 * u, 2), encias=0.6,
                 perdidas=7 + int(6 * u), sarro="visible")
    d["color"] = "amarillento, nunca blanco"
    d["apinamiento_abajo"] = round(0.2 + 0.35 * unit(pid + "/apinamiento"), 2)
    d["variacion"] = round(unit(pid + "/variacion"), 2)
    return d


def face_age(pid, sex, age):
    u = unit(pid + "/edad")
    grey = 0.0 if age < 33 else min(1.0, (age - 33) / 30.0 + 0.15 * (u - 0.5))
    return {"arrugas": round(max(0.0, min(1.0, (age - 26) / 40.0 + 0.1 * (u - 0.5))) if age >= 26 else 0.0, 2),
            "canas": round(max(0.0, grey), 2),
            "manchas": round(max(0.0, min(1.0, (age - 30) / 35.0)) if age >= 30 else 0.0, 2),
            "ojos_enrojecidos": age >= 40}


def clothes(pid, sex, age, pattern, house, work):
    """The garments by the bible (2.2-2.6, 3) with the provisional pieces' names; colours from the palette."""
    u, v = unit(pid + "/ropa"), unit(pid + "/ropa2")
    if age <= 5:
        return [{"prenda": "tunica_corta_o_pano", "color": WOOL["crudo"] if u < 0.6 else WOOL["gris"]}], "descalzo"
    if age <= 13:
        piece = "Tunica_Nino" if sex == "M" else "Tunica_Nina"
        return [{"prenda": piece, "color": WOOL["crudo"] if u < 0.55 else WOOL["gris"], "largo": "rodilla" if sex == "M" else "media pierna"},
                {"prenda": "cordon", "color": WOOL["pardo"]}], "descalzo casi todo el año"
    shoes = "zapato bajo de cuero en invierno, de noche y por el monte; descalzo en verano cerca de casa"
    if sex == "M":
        dark = ["negro_pardo", "pardo_oscuro", "pardo"][int(u * 3)] if u < 0.8 else "gris"
        out = [{"prenda": "Tunica_H", "color": WOOL["crudo"] if v < 0.5 else WOOL["gris"], "largo": "por encima de la rodilla"},
               {"prenda": "cinturon", "color": LEATHER},
               {"prenda": "Sayo_H", "color": WOOL[dark], "como": "prendido al hombro derecho, abierto en diagonal; doblado al trabajar"}]
        if "pastor" in work:
            out.append({"prenda": "capa_piel_oveja", "color": "#8a785c", "como": "pelo hacia fuera, en invierno"})
            out.append({"prenda": "gorro_piel", "color": "#86684a"})
        return out, shoes
    worn = v < 0.6                       # 60 % dyed and worn, 40 % natural wool (biblia-visual 2.2)
    base = list(DYE.values())[int(u * 4)] if worn else WOOL["pardo" if u < 0.5 else "gris"]
    dress = {"prenda": "Vestido_M", "color": base, "largo": "pantorrilla o tobillo", "gastado": worn}
    if pattern:
        second = WOOL["pardo_oscuro"] if base in DYE.values() else DYE["teja"]
        dress["dibujo"] = {"bandas": "dos o tres bandas solo en la mitad de abajo, quizá una en las mangas",
                           "cuadros": "cuadros de 5-6 cm, poco contraste, hilo algo desigual",
                           "cenefa": "cenefa en el bajo"}[pattern]
        dress["color_dibujo"] = second
    cloak_grey = WOOL["gris"] if unit(pid + "/manto") < 0.5 else WOOL["pardo"]
    out = [dress, {"prenda": "faja", "color": DYE["teja"] if u < 0.5 else WOOL["pardo_oscuro"]},
           {"prenda": "Manto_M", "color": cloak_grey,
            "como": "prendido delante; sobre todo con frío, lluvia, de viaje y en la fiesta (Iria §3.2, 2)"
                    + ("; sobre la cabeza" if age >= 40 else "")}]
    return out, shoes


def card(row):
    pid, house, sex, age, parents, hair, eyes, skin, style, beard, band, knife, pattern, work = row
    adult = age >= 14
    clothes_list, shoes = clothes(pid, sex, age, pattern, house, work)
    c = {
        "id": pid, "casa": house, "sexo": sex, "edad": age, "tramo": tramo(age), "padres": parents,
        "estatura_cm": height(pid, sex, age),
        "cuerpo": ("metahuman" if adult else "prueba_ninos"),
        "complexion": ("baja y fibrosa, poca grasa; hombros, antebrazos y manos de trabajo" if adult else
                       "delgado, nunca rollizo; cabeza grande para el cuerpo hasta los 8-9 años" if age <= 9 else "delgado"),
        "postura": "espalda cargada (en la pose, no en la malla)" if age >= 45 else "",
        "piel": {"tono": skin, "color": SKIN[skin], "curtido": "a parches: cara, cuello, antebrazos y pantorrillas" if age >= 6 else
                 "mejillas rojas de frío", **face_age(pid, sex, age),
                 "marcas": "arañazos y costras en piernas y brazos" if 6 <= age <= 13 else ""},
        "ojos": {"color": eyes, "muestra": EYES[eyes]},
        "cejas": ["pobladas", "finas", "casi unidas"][int(unit(pid + "/cejas") * 3)] if unit(pid + "/cejas") < 0.97 else "pobladas",
        "pelo": {"color": hair, "muestra": HAIR[hair], "largo": "largo, sin cortar" if age <= 13 else "largo",
                 "peinado": style, "aspecto": "graso y apagado, enredado en las puntas",
                 "entradas": sex == "M" and age >= 45 and unit(pid + "/calva") < 0.7},
        "barba": beard if sex == "M" else "",
        "dientes": teeth(pid, age),
        "maquillaje": "ninguno",
        "prendas": clothes_list, "calzado": shoes,
        "cinta": {"color": WOOL.get(band) or DYE.get(band), "materia": "lana"} if band else None,
        "fibula": adult, "cuchillo": knife,
        "collar_cuentas": "collar de cuentas" in work,
        "nota": work,
    }
    return c


HEADER = {
    "descripcion": "Las 36 personas MetaHuman de Castrolandín (demo-arte.md §2.1–§2.4, con los cambios de Iria de §2.11 y §3.1). "
                   "Lo escribe tools/render/reparto_personas.py (no editar a mano); lo lee tools/unreal/metahuman_gente.py, que crea cada "
                   "persona en el PC. Cada persona del núcleo toma la ficha más cercana por sexo y edad, con su casa de desempate (regla para "
                   "Antía). Las criaturas de pecho no son MetaHuman (paño en brazos). Nada de la biblioteca de MetaHuman (ropa, peinados, "
                   "cejas perfiladas, maquillaje) sin pasar por Iria: veto (§2.11, 7).",
    "certeza": {
        "estatura": "[RECONSTRUCCIÓN] adultos 155 y 163 cm ± 6 (biblia, tabla de parámetros: A Lanzada menos 2 cm, López-Costas 2021: 789). Niños y jóvenes: el adulto de la biblia por la fracción de la talla adulta que tiene hoy un niño de su «edad de crecimiento», que va retrasada (0 a los 6 años, 1 a los 10–11, 1,5 en el estirón) y termina más tarde (18 ellas, 20 ellos), ± 3 % (Iria, demo-arte §2.13). La forma de la curva sale de las medianas de la OMS (2006 y 2007), [SIN VERIFICAR] las cifras hasta cotejarlas con sus tablas (tareas-pc §4); el retraso, [RECONSTRUCCIÓN] por auxología general, sin una serie infantil castreña ni del Noroeste",
        "complexion": "[RECONSTRUCCIÓN] (indumentaria §2.1 y §2.12)",
        "piel": "pigmentación [SIN VERIFICAR] (biblia §2.7); el curtido a parches, [RECONSTRUCCIÓN]",
        "ojos": "[SIN VERIFICAR]: mayoría pardos, algunos avellana, grises o azules (Iria §3.1)",
        "pelo": "largo en los dos sexos [CONSENSO sobre el texto] (Estrabón III 3, 7); color [SIN VERIFICAR]; peinados [RECONSTRUCCIÓN] (Iria §2.11, 4)",
        "barba": "[SIN VERIFICAR] en el Noroeste; variedad sin norma, corta y desigual, jóvenes ralos, nunca bigote sobre mejillas rasuradas (indumentaria §2.12)",
        "cejas": "[RECONSTRUCCIÓN] sin tocar",
        "dientes": "[RECONSTRUCCIÓN] por edad (indumentaria §2.12, con el suelo y el techo leídos); muda de 6 a 12 [CONSENSO] biológico",
        "prendas": "túnica, sayo, vestido y faja [RECONSTRUCCIÓN] sobre Estrabón; el manto de ellas, [RECONSTRUCCIÓN] (no está en el griego); colores de biblia-visual §2.2 con el ocre 957040 y el gris 756c60 (Iria)",
        "cinta": "de lana [RECONSTRUCCIÓN] (Huldremose; Estrabón III 3, 7: atada a la frente para combatir)",
        "fibula": "una por adulto, de arco y resorte sin tipo con nombre [RECONSTRUCCIÓN] (Iria §3.2)",
        "cuchillo": "en su vaina de cuero, la mitad de los hombres y una de cada cuatro mujeres, antes quien encabeza y las mayores [RECONSTRUCCIÓN] (Iria §3.3, 2)",
        "casas": "las siete casas y el aire de familia son una propuesta de arte [RECONSTRUCCIÓN] (Iria §2.11, 2)",
    },
    "cuotas": {
        "barba": "de los hombres de 25 o más, 6 de 8 con barba corta y desigual; 1 rasurado mal; 1 sin barba con sombra desigual. De 17 a 24, rala a parches. Nunca bigote solo",
        "cintas": "8 de los 24 de 14 años o más (uno de cada tres), más entre los hombres jóvenes",
        "cuchillos": "6 de 12 hombres y 3 de 12 mujeres de 14 o más",
        "dibujo": "5 de las 12 mujeres de 14 o más (más de un tercio)",
        "pelo": "30 oscuros, 5 castaño medio, 1 rojizo",
        "ojos": "24 pardos, 5 avellana, 7 grises o azules",
        "collares": "1 en todo el grupo (0-2, tabla de la biblia)",
        "nada_de": "azul, verde, lino, blanco, oro, botones, pantalones, capuchas cosidas, tatuajes, pendientes, maquillaje",
    },
    "preajustes": {"descripcion": "Preajustes de MetaHuman Creator de los que parte cada cara (/MetaHumanCharacter/Optional/Presets/); "
                                  "metahuman_gente.py dice en el registro los que hay. Solo Jelena y Jorge están probados (metahuman_prueba.py).",
                   "F": ["Jelena"], "M": ["Jorge"]},
}


def build():
    people = [card(r) for r in CAST]
    return dict(HEADER, personas=people)


def write_json(doc):
    os.makedirs(os.path.dirname(OUT_JSON), exist_ok=True)
    text = json.dumps(doc, ensure_ascii=False, indent=1)
    with open(OUT_JSON, "w", encoding="utf-8") as f:
        f.write(text + "\n")
    print("escrito %s (%d personas)" % (os.path.relpath(OUT_JSON, ROOT), len(doc["personas"])))


# ----------------------------------------------------------------------------------------- the sheet
def rgb(text):
    return tuple(int(text[i:i + 2], 16) for i in (1, 3, 5))


def figure(draw, x, base, p, px_cm):
    """A flat figure to scale: head, hair, body in its clothes, the cloak or sayo as a second shape, beard and band."""
    h = p["estatura_cm"] * px_cm
    head = h * (0.2 if p["edad"] <= 5 else 0.16 if p["edad"] <= 9 else 0.135)
    w = h * (0.23 if p["sexo"] == "M" else 0.21) * (1.1 if p["edad"] <= 9 else 1.0)
    top = base - h
    skin = rgb(p["piel"]["color"])
    hair = rgb(p["pelo"]["muestra"])
    grey = p["piel"]["canas"]
    hair = tuple(int(c + (150 - c) * grey * 0.8) for c in hair)
    body = rgb(p["prendas"][0]["color"])
    neck = top + head
    over = next((c for c in p["prendas"] if c["prenda"] in ("Sayo_H", "Manto_M", "capa_piel_oveja")), None)
    if over and over["prenda"] != "Sayo_H":   # the cloak hangs behind, open in front: the dress and its pattern show
        draw.polygon([(x - w * 0.5, neck + head * 0.1), (x + w * 0.5, neck + head * 0.1), (x + w * 0.72, base - h * 0.1),
                      (x - w * 0.72, base - h * 0.1)], fill=rgb(over["color"]))
    # body (dress, tunic or cloth)
    hem = base - h * (0.04 if p["sexo"] == "F" and p["edad"] >= 6 else 0.28 if p["edad"] >= 6 else 0.2)
    draw.polygon([(x - w * 0.42, neck + head * 0.2), (x + w * 0.42, neck + head * 0.2), (x + w * 0.5, hem), (x - w * 0.5, hem)], fill=body)
    if p["prendas"][0].get("dibujo"):
        second = rgb(p["prendas"][0]["color_dibujo"])
        kind = p["prendas"][0]["dibujo"]
        if kind.startswith("dos o tres bandas"):
            for k in range(3):
                y = hem - (k + 1) * h * 0.035
                draw.line([(x - w * 0.49, y), (x + w * 0.49, y)], fill=second, width=max(2, int(h * 0.012)))
        elif kind.startswith("cuadros"):
            for k in range(1, 6):
                y = neck + head * 0.2 + (hem - neck) * k / 6
                draw.line([(x - w * 0.46, y), (x + w * 0.46, y)], fill=second, width=1)
                xx = x - w * 0.45 + w * 0.9 * k / 6
                draw.line([(xx, neck + head * 0.3), (xx, hem)], fill=second, width=1)
        else:
            draw.line([(x - w * 0.5, hem - 3), (x + w * 0.5, hem - 3)], fill=second, width=max(3, int(h * 0.02)))
    # legs (bare below the hem) and arms
    draw.rectangle([x - w * 0.22, hem, x - w * 0.06, base], fill=skin)
    draw.rectangle([x + w * 0.06, hem, x + w * 0.22, base], fill=skin)
    if over and over["prenda"] == "Sayo_H":   # pinned at the right shoulder, open on that side (Iria)
        draw.polygon([(x - w * 0.5, neck + head * 0.15), (x + w * 0.25, neck + head * 0.1), (x - w * 0.05, base - h * 0.33),
                      (x - w * 0.55, base - h * 0.36)], fill=rgb(over["color"]))
    elif over:   # the cloak's edges over the shoulders
        oc = rgb(over["color"])
        draw.polygon([(x - w * 0.5, neck + head * 0.1), (x - w * 0.18, neck + head * 0.1), (x - w * 0.36, neck + head * 1.6)], fill=oc)
        draw.polygon([(x + w * 0.5, neck + head * 0.1), (x + w * 0.18, neck + head * 0.1), (x + w * 0.36, neck + head * 1.6)], fill=oc)
    draw.rectangle([x - w * 0.62, neck + head * 0.4, x - w * 0.47, neck + h * 0.33], fill=skin)
    draw.rectangle([x + w * 0.47, neck + head * 0.4, x + w * 0.62, neck + h * 0.33], fill=skin)
    # head, hair, beard, band
    r = head * 0.5
    draw.ellipse([x - r * 0.85, top, x + r * 0.85, top + head], fill=skin)
    style = p["pelo"]["peinado"]
    draw.chord([x - r * 0.95, top - r * 0.1, x + r * 0.95, top + head * 0.9], 180, 360, fill=hair)
    if style in ("trenza",):
        draw.rectangle([x + r * 0.55, top + r * 0.6, x + r * 0.85, top + head * 1.9], fill=hair)
    elif style in ("coleta", "atado_atras"):
        draw.rectangle([x + r * 0.7, top + r * 0.6, x + r * 0.95, top + head * 1.3], fill=hair)
    elif style in ("suelto", "suelto_revuelto", "suelto_sin_cortar", "flequillo"):
        draw.rectangle([x - r * 0.95, top + r * 0.3, x - r * 0.75, top + head * 1.25], fill=hair)
        draw.rectangle([x + r * 0.75, top + r * 0.3, x + r * 0.95, top + head * 1.25], fill=hair)
        if style == "flequillo":
            draw.rectangle([x - r * 0.7, top + r * 0.2, x + r * 0.7, top + r * 0.55], fill=hair)
    elif style == "mono_bajo":
        draw.ellipse([x + r * 0.5, top + head * 0.55, x + r * 1.05, top + head * 0.95], fill=hair)
    elif style == "recogido_bajo_manto" and over:
        draw.chord([x - r * 1.05, top - r * 0.2, x + r * 1.05, top + head * 1.0], 180, 360, fill=rgb(over["color"]))
    if p["barba"] in ("corta_desigual",):
        draw.chord([x - r * 0.75, top + head * 0.45, x + r * 0.75, top + head * 1.08], 0, 180, fill=hair)
    elif p["barba"] in ("rala", "sombra_desigual", "rasurado_malo"):
        for k in range(9):
            dx = (unit(p["id"] + str(k)) - 0.5) * r * 1.2
            dy = head * (0.7 + 0.25 * unit(p["id"] + "y" + str(k)))
            draw.ellipse([x + dx - 1.5, top + dy - 1.5, x + dx + 1.5, top + dy + 1.5], fill=hair)
    if p["cinta"]:
        draw.rectangle([x - r * 0.9, top + r * 0.45, x + r * 0.9, top + r * 0.62], fill=rgb(p["cinta"]["color"]))
    if p["fibula"]:
        fx = x + w * 0.22 if p["sexo"] == "M" else x
        draw.ellipse([fx - 3, neck + head * 0.25 - 3, fx + 3, neck + head * 0.25 + 3], fill=(155, 112, 56))
    if p["cuchillo"]:
        draw.rectangle([x - w * 0.36, neck + h * 0.3, x - w * 0.3, neck + h * 0.42], fill=rgb(LEATHER))


def sheet(doc, path):
    from PIL import Image, ImageDraw, ImageFont
    W, H = 2400, 1500
    img = Image.new("RGB", (W, H), (226, 218, 200))
    d = ImageDraw.Draw(img)
    title = ImageFont.truetype(os.path.join(FONTS, "MarcellusSC-Regular.ttf"), 40)
    small = ImageFont.truetype(os.path.join(FONTS, "AlegreyaSans-Regular.ttf"), 17)
    tiny = ImageFont.truetype(os.path.join(FONTS, "AlegreyaSans-Regular.ttf"), 15)
    mid = ImageFont.truetype(os.path.join(FONTS, "AlegreyaSans-Medium.ttf"), 20)
    d.text((40, 24), "Castrolandín · las 36 personas MetaHuman (reparto.json)", font=title, fill=(52, 38, 26))
    d.text((40, 76), "Figuras planas a escala con los colores y lo que dice cada ficha: no son caras. Las caras salen en el PC del hermano "
           "con tools/unreal/metahuman_gente.py. Todo es [RECONSTRUCCIÓN] salvo el pelo largo (Estrabón III 3, 7).",
           font=small, fill=(70, 55, 40))
    rows = [doc["personas"][:18], doc["personas"][18:]]
    px_cm = 2.7
    for k, row in enumerate(rows):
        base = 620 + k * 640
        for t in range(0, 181, 20):
            y = base - t * px_cm
            d.line([(40, y), (W - 40, y)], fill=(205, 196, 176) if t % 50 else (190, 180, 160), width=1)
            d.text((44, y - 18), "%d cm" % t, font=tiny, fill=(140, 125, 105))
        step = (W - 160) / len(row)
        for i, p in enumerate(row):
            x = 130 + step * (i + 0.5)
            figure(d, x, base, p, px_cm)
            lines = ["%s · %s %d" % (p["id"][3:], {"F": "mujer", "M": "hombre"}[p["sexo"]], p["edad"]),
                     "%d cm · casa %s" % (p["estatura_cm"], p["casa"]),
                     p["pelo"]["peinado"].replace("_", " "),
                     (p["barba"].replace("_", " ") if p["barba"] else p["ojos"]["color"]),
                     ("dientes %s%s" % (("%.2f" % p["dientes"]["desgaste"]).replace(".", ","),
                                        ", faltan %d" % p["dientes"]["perdidas"] if p["dientes"]["perdidas"] else ""))]
            for j, text in enumerate(lines):
                font = mid if j == 0 else tiny
                tw = d.textlength(text, font=font)
                d.text((x - tw / 2, base + 8 + j * 19), text, font=font, fill=(52, 38, 26) if j == 0 else (90, 72, 55))
    foot = ("Cinta de lana (franja en la frente) en 8 de 24 adultos; fíbula (punto de bronce) una por adulto, al hombro derecho "
            "en el sayo; cuchillo en su vaina (pardo oscuro al cinto) en 6 hombres y 3 mujeres; dibujo en 5 de 12 mujeres (bandas "
            "solo abajo, cuadros de poco contraste, cenefa). Sin azul, lino ni oro. Criaturas de pecho: no son MetaHuman.")
    d.text((40, H - 40), foot, font=tiny, fill=(70, 55, 40))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, quality=88)
    print("escrito %s" % os.path.relpath(path, ROOT))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--solo-json", action="store_true")
    args = ap.parse_args()
    doc = build()
    sys.path.insert(0, os.path.join(ROOT, "tools", "unreal"))
    import metahuman_gente  # the same rules as the editor script's --comprobar
    problems = metahuman_gente.check(doc)
    for text in problems:
        print("REPARTO: ERROR " + text)
    if problems:
        return 1
    write_json(doc)
    if not args.solo_json:
        sheet(doc, OUT_SHEET)
    return 0


if __name__ == "__main__":
    sys.exit(main())
