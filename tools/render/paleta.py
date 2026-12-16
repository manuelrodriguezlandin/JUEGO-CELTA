"""Wool, dye, leather and ornament palette for the people of Castrolandín c. 300 BC.

One source of truth for docs/arte/biblia-visual.md (section 2), the palette sheet
(lamina_paleta.py) and the figure line-ups (tipos.py). Colours are sRGB hex as they should
read on screen in soft daylight; `linear()` converts them for Blender.

Everything here is a reconstruction (docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md
§2.5): no dye has been identified in the north-west. Men's dark wool follows Strabo III 3, 7;
women's colours are plant dyes by analogy with Hallstatt and the Danish bog finds, using plants
with some trace near Castrolandín. `certeza` uses the tags of docs/historia/README.md.
"""

# name, sRGB hex, what it is, certainty tag
NATURAL = [
    ("negro pardo", "#2b2420", "lana natural de oveja negra", "CONSENSO sobre el texto el negro; RECONSTRUCCIÓN la lana natural"),
    ("negro de roble", "#211f1d", "lana oscura con corteza de roble y hierro", "SIN VERIFICAR"),
    ("pardo oscuro", "#4a3628", "lana natural parda", "RECONSTRUCCIÓN"),
    ("pardo", "#6b4f37", "lana natural parda clara", "RECONSTRUCCIÓN"),
    ("gris", "#736e66", "mezcla de vellones blanco y negro", "RECONSTRUCCIÓN"),
    ("crudo", "#b3a68c", "lana clara sin teñir (sucia, nunca blanca)", "RECONSTRUCCIÓN"),
]
DYED = [
    ("teja", "#7e4230", "raíces de Galium o rubia silvestre (Rubia peregrina)", "RECONSTRUCCIÓN"),
    ("rosado apagado", "#977064", "Galium, baño flojo", "RECONSTRUCCIÓN"),
    ("pardo rojizo", "#6c3d28", "corteza de aliso", "RECONSTRUCCIÓN"),
    ("ocre", "#86784f", "gualda o brezo; raro: una pieza como mucho", "SIN VERIFICAR"),
    ("verde apagado", "#5e6246", "ocre sobre glasto", "SIN VERIFICAR"),
    ("azul", "#3b4f69", "glasto; raro, de prestigio", "SIN VERIFICAR"),
]
# How each dyed colour looks after a few years of sun, smoke and washing (lighter, greyer).
WORN = {
    "teja": "#93695a", "rosado apagado": "#a88478", "pardo rojizo": "#7f5a47", "ocre": "#958d76",
    "verde apagado": "#737558", "azul": "#5f6c7a",
}
LEATHER = [
    ("cuero curtido", "#4b3221", "curtido con corteza de roble", "RECONSTRUCCIÓN"),
    ("cuero crudo", "#86684a", "piel sin curtir, seca", "RECONSTRUCCIÓN"),
    ("piel de oveja", "#8a785c", "con el pelo hacia fuera (Huldremose)", "RECONSTRUCCIÓN"),
]
ORNAMENT = [
    ("bronce", "#9b7038", "fíbula de resorte sencilla", "RECONSTRUCCIÓN"),
    ("bronce con pátina", "#5f5a3c", "pieza vieja", "RECONSTRUCCIÓN"),
    ("hueso", "#cdbf9f", "alfileres, cuentas, peines", "RECONSTRUCCIÓN"),
    ("vidrio de ojos", "#2f6aa3", "cuenta rara llegada de la costa", "RECONSTRUCCIÓN (un hallazgo: Punta dos Prados)"),
]
SKIN = [("piel clara curtida", "#c39a7c"), ("piel media curtida", "#a87a5b"), ("piel morena", "#8a5f45")]
HAIR = [("negro", "#1c1511"), ("castaño oscuro", "#2f2118"), ("castaño", "#4b3223"),
        ("castaño claro", "#6b4b30"), ("rojizo (minoría)", "#7a4024"), ("canoso", "#8f8a83")]


def hexrgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def linear(h, scale=1.0):
    """sRGB hex -> linear RGB tuple for Blender vertex colours."""
    out = []
    for c in hexrgb(h):
        lin = c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
        out.append(min(1.0, lin * scale))
    return tuple(out)


def find(name):
    """Hex of a palette entry by name (worn colours as 'teja gastado')."""
    if name.endswith(" gastado"):
        return WORN[name[:-8]]
    for group in (NATURAL, DYED, LEATHER, ORNAMENT, SKIN, HAIR):
        for entry in group:
            if entry[0] == name:
                return entry[1]
    raise KeyError(name)


def col(name, scale=1.0):
    return linear(find(name), scale)
