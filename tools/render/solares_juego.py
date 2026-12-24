"""Placing huts and fields in the demo (decision 0085, 46a; demo-unreal.md 15.1; construccion.md 5.7): the site
marked on the ground, the "ghost" hut, and the layer that shows a painted field or pasture.

What it writes, with the same contract as the huts (cabanas_juego.py: FBX per LOD, 1 unit = 1 cm, Z up, pivot on
the ground at the centre, Blender +X = Unreal +X, the door at +X, UV0 in metres, colour attribute "Canales"):

* SM_Solar_D4_Estacas / SM_Solar_D5_Estacas: the stakes of the setting-out for the two dwellings of
  construccion.json (4 and 5 m inside): a taller centre stake, a ring of hazel stakes just outside the wall line and
  the two door stakes at +X (the cord is not tied across the door);
* SM_Solar_D4_Cordel / SM_Solar_D5_Cordel: the plant-fibre cord tied from stake to stake (sagging a little) and the
  measuring cord coiled at the foot of the centre stake (slot "cordel": its material takes the state of the site);
* SM_Solar_D4_Surco / SM_Solar_D5_Surco: the wall line scratched in the ground with a stick (slot "tierra");
* SM_Solar_Remate_Bueno / _Sirve / _Malo: what is tied on top of the centre stake, so that the state of the site
  has a shape and not only a colour (construccion.md 5.7): a sprig of broom («retama»), a hank of cord with its
  loop, two stakes crossed obliquely (an aspa, never + nor a Latin cross). An interface convention drawn with the things of the work, not a historical practice;
* the ghost hut: SM_Fantasma_D4/D5, one clean shell the size of the dwelling (the LOD2 bulged like an onion under
  a veil), with M_Lethes_Fantasma, whose
  two states ("se puede" and "no se puede") are in the manifest; "no se puede" adds diagonal hatching, so it does
  not depend on the colour either;
* the painting layer: T_Pintar_Campo, T_Pintar_Pasto (tileable, one tile = one 2 x 2 m crop tile of
  campos_juego.py), T_Pintar_Losa (the hairline of the tile grid) and T_Pintar_Borde (the edge of the painted zone),
  white with alpha, tinted by the material. Campo is hatched (turned earth), pasto stippled (tufts).

Writes game/Fuentes/Solares/ (FBX, PNG, manifiesto.json) and, with --lamina, the sample plate
docs/capturas/render/solares-juego.jpg (Blender Cycles on a flat ground: not Unreal).

Everything is reconstruction: there is no evidence of how a hut was set out (construccion.md 9, row 1: stakes and
cord by building logic). Own drawing, nothing taken from other games.

  python tools/render/solares_juego.py                # FBX + textures + manifest (about 15 s)
  python tools/render/solares_juego.py --lamina       # and the plate (about 3-4 min with 4 threads)
  python tools/render/solares_juego.py --comprobar    # re-read the FBX files and the PNG
"""
from __future__ import annotations

import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cabanas_juego as cj  # noqa: E402
import campos_juego as cg  # noqa: E402

ROOT = cj.ROOT
OUT_DIR = os.path.join(ROOT, "game", "Fuentes", "Solares")
PLATE = os.path.join(ROOT, "docs", "capturas", "render", "solares-juego.jpg")
KIT = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
LODS = cj.LODS

# the cord is a new surface: hemp-free plant fibre (bark, rush or twisted wool; oficios-y-artesania.md 8;
# no nettle: not attested in Galicia, Iria 24-12)
cj.SLOTS.setdefault("cordel", ("cordel de fibra vegetal torcida (corteza, junco o lana torcida; nunca lino ni cáñamo "
                               "seguros): su material toma el estado del solar", (0.32, 0.25, 0.15), 0.9))
cj.SLOTS.setdefault("ramo", ("rama verde de retama (xesta, Cytisus) recién cortada, atada en la estaca central",
                             (0.045, 0.085, 0.03), 0.8))

# Kit palette (game/Fuentes/Interfaz/manifiesto.json, «paleta»). The three states of the site, from the cord and
# what is tied on the centre stake; they differ in lightness too (cream, ochre, red earth) for colour-blind eyes.
PAL = json.load(open(os.path.join(KIT, "manifiesto.json"), encoding="utf-8"))["paleta"]
STATES = {
    "bueno": dict(color=PAL["papel"], remate="SM_Solar_Remate_Bueno", que="buen sitio: cordel claro y ramo de retama"),
    "sirve": dict(color=PAL["ocre"], remate="SM_Solar_Remate_Sirve", que="sirve: cordel ocre y madeja con su lazo"),
    "malo": dict(color=PAL["almagre"], remate="SM_Solar_Remate_Malo",
                 que="malo: cordel almagre y dos estacas atravesadas en aspa (X), nunca en +"),
}
GHOST = {
    "se_puede": dict(color_base=PAL["papel_claro"], color_borde=PAL["ambar"], opacidad=0.30, opacidad_borde=0.75,
                     rayado=0, que="se puede: veladura crema con el contorno ámbar"),
    "no_se_puede": dict(color_base=PAL["tinta_oscura2"], color_borde="#c0643a", opacidad=0.42, opacidad_borde=0.8,
                        rayado=1, que="no se puede: veladura de tinta con rayado diagonal y contorno de almagre claro"),
}
PAINT = {
    "campo": dict(color=PAL["ocre"], textura="T_Pintar_Campo", que="campo: rayado corto, como tierra cavada"),
    "pasto": dict(color="#b3c483", textura="T_Pintar_Pasto", que="pasto: punteado de matas"),
}
TEX = 512                    # px per 2 m tile: 3.9 mm per pixel
STAKE_H = 0.45               # m above the ground (a forearm and a half)
CENTRE_H = 0.75
TIE_Z = 0.30                 # where the cord is tied on the stakes
OUTSIDE = 0.12               # stakes this far outside the wall line, so the trench can be dug along the cord


def hex_rgb(h, linear=True):
    c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    if linear:
        c = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]
    return tuple(c)


# ------------------------------------------------------------------------------------------ meshes
def solar_dims(D):
    _ri, rc, ro, _top = cj.hut_dims(D)
    n = max(8, int(round(2 * math.pi * rc / 1.6)))        # a stake every 1.5-1.7 m
    return rc, ro + OUTSIDE, n


def ring_angles(D, R):
    """Door stakes at +-half the door seen from the stake ring, then the others evenly round the back."""
    rc, Rs, n = solar_dims(D)
    h = cj.door_half(R)
    return [h + (2 * math.pi - 2 * h) * k / (n - 1) for k in range(n)]


def stake(m, x, y, h, r, rng, lod, lean=0.04):
    sides = (7, 5, 4)[lod]
    a = rng.uniform(0, 2 * math.pi)
    dx, dy = math.cos(a) * lean * h, math.sin(a) * lean * h
    top = (x + dx, y + dy, h)
    pts = [(x, y, -0.04), (x + dx * 0.5, y + dy * 0.5, h * 0.5), top]
    rr = [r * 0.95, r, r * 0.92]
    col = (0.25, 0.0, rng.uniform(0.3, 0.7))
    cj.tube(m, pts, rr, sides, "corteza", col=col, caps=False)
    # the battered top: the mallet splits the end and shows the pale wood
    ring = [m.vert((top[0] + rr[-1] * 1.06 * math.cos(2 * math.pi * s / sides),
                    top[1] + rr[-1] * 1.06 * math.sin(2 * math.pi * s / sides), h + 0.004 * (s % 2)), col)
            for s in range(sides)]
    m.face(ring, "madera", [(rr[-1] * math.cos(2 * math.pi * s / sides), rr[-1] * math.sin(2 * math.pi * s / sides))
                            for s in range(sides)])
    return top


def stake_ring(D, lod, rng):
    m = cj.Mesh()
    rc, Rs, n = solar_dims(D)
    for k, a in enumerate(ring_angles(D, Rs)):
        x, y = Rs * math.cos(a), Rs * math.sin(a)
        stake(m, x, y, STAKE_H * rng.uniform(0.9, 1.08), 0.022 * rng.uniform(0.9, 1.15), rng, lod)
    stake(m, 0.0, 0.0, CENTRE_H, 0.032, rng, lod, lean=0.015)
    return m


def sag(a, b, n, drop):
    a, b = np.asarray(a, float), np.asarray(b, float)
    return [a + (b - a) * t - np.array([0, 0, drop * 4 * t * (1 - t)]) for t in np.linspace(0, 1, n)]


def cords(D, lod, rng):
    m = cj.Mesh()
    rc, Rs, n = solar_dims(D)
    angs = ring_angles(D, Rs)
    sides = (5, 3, 3)[lod]
    rad = (0.0045, 0.0045, 0.008)[lod]          # LOD2 thicker so it does not flicker away at distance
    seg = (8, 4, 2)[lod]
    for k in range(n - 1):                       # not across the door (between the last and the first)
        a0, a1 = angs[k], angs[k + 1]
        p0 = (Rs * math.cos(a0), Rs * math.sin(a0), TIE_Z)
        p1 = (Rs * math.cos(a1), Rs * math.sin(a1), TIE_Z)
        span = math.dist(p0, p1)
        cj.tube(m, sag(p0, p1, seg + 1, 0.012 * span), rad, sides, "cordel", col=(0.1, 0.0, 0.5), caps=False,
                uv1=(k / (n - 1), 0.0))
        if lod == 0:                             # the turns of the knot round each stake
            for t in range(2):
                z = TIE_Z - 0.006 + 0.008 * t
                loop = [(p0[0] + 0.027 * math.cos(2 * math.pi * s / 8), p0[1] + 0.027 * math.sin(2 * math.pi * s / 8), z)
                        for s in range(9)]
                cj.tube(m, loop, rad, 3, "cordel", col=(0.2, 0.0, 0.5), caps=False)
    if lod < 2:                                  # the measuring cord coiled at the foot of the centre stake
        for t in range(4 if lod == 0 else 2):
            r = 0.09 + 0.018 * t
            loop = [(0.12 + r * math.cos(2 * math.pi * s / 14), 0.05 + r * 0.8 * math.sin(2 * math.pi * s / 14),
                     0.006 + 0.004 * t) for s in range(15)]
            cj.tube(m, loop, rad * 1.2, sides, "cordel", col=(0.3, 0.0, 0.5), caps=False)
        cj.tube(m, [(0.03, 0.0, 0.05), (0.06, 0.02, 0.02), (0.1, 0.04, 0.008)], rad * 1.2, sides, "cordel",
                col=(0.3, 0.0, 0.5), caps=False)
    return m


def furrow(D, lod, rng):
    """The wall line scratched with a stick: a narrow groove with its two lips of lighter earth (R = shade)."""
    m = cj.Mesh()
    rc, _Rs, _n = solar_dims(D)
    nu = (180, 90, 48)[lod]
    w = 0.05
    wob = rng.normal(0, 1, 6)

    def r_of(t):
        return rc + 0.012 * sum(wob[k] * math.sin((k + 2) * t + wob[5 - k]) for k in range(3))
    prof = [(-w, 0.004, 0.0), (-w / 3, 0.012, 0.2), (0.0, 0.002, 0.85), (w / 3, 0.012, 0.2), (w, 0.004, 0.0)]
    L = 2 * math.pi * rc
    m.grid(lambda i, j: ((r_of(2 * math.pi * i / nu) + prof[j][0]) * math.cos(2 * math.pi * i / nu),
                         (r_of(2 * math.pi * i / nu) + prof[j][0]) * math.sin(2 * math.pi * i / nu), prof[j][1]),
           nu, len(prof) - 1, "tierra", lambda i, j: (L * i / nu, prof[j][0]),
           uv1=lambda i, j: (i / nu, j / (len(prof) - 1)),
           col=lambda i, j: (prof[j][2], 0.0, 0.5), wrap=True, flip=True)
    return m


def top_good(lod, rng):
    """A sprig of broom (Cytisus, «retama» to the player) tied on: a few thin green rods that fork and splay out
    and droop at the tips, an open bush and not a bunch of blades."""
    m = cj.Mesh()
    n = (9, 6, 4)[lod]
    base = np.array([0.0, 0.0, CENTRE_H - 0.05])
    for k in range(n):
        a = 2 * math.pi * k / n + rng.uniform(-0.3, 0.3)
        tilt = rng.uniform(0.35, 0.9)
        L = rng.uniform(0.26, 0.4)
        d = np.array([math.sin(tilt) * math.cos(a), math.sin(tilt) * math.sin(a), math.cos(tilt)])
        pts = [base + d * L * t + np.array([0, 0, -0.35 * L * t * t * math.sin(tilt)]) for t in np.linspace(0, 1, 5)]
        cj.tube(m, pts, [0.005, 0.004, 0.003, 0.0022, 0.0012], (4, 3, 3)[lod], "ramo",
                col=(0.1, 0.0, rng.uniform(0.3, 0.8)), caps=False)
        for f in range((3, 2, 0)[lod]):          # side rods forking from the upper half
            t0 = rng.uniform(0.35, 0.8)
            p0 = base + d * L * t0 + np.array([0, 0, -0.35 * L * t0 * t0 * math.sin(tilt)])
            a2 = a + rng.choice([-1, 1]) * rng.uniform(0.4, 0.9)
            t2 = tilt + rng.uniform(-0.2, 0.3)
            d2 = np.array([math.sin(t2) * math.cos(a2), math.sin(t2) * math.sin(a2), math.cos(t2)])
            l2 = L * rng.uniform(0.3, 0.5)
            cj.tube(m, [p0, p0 + d2 * l2 * 0.5, p0 + d2 * l2 + np.array([0, 0, -0.25 * l2])], [0.0025, 0.0018, 0.001],
                    3, "ramo", col=(0.1, 0.0, rng.uniform(0.3, 0.8)), caps=False)
    for t in range(2):
        loop = [(0.036 * math.cos(2 * math.pi * s / 8), 0.036 * math.sin(2 * math.pi * s / 8), CENTRE_H - 0.06 + 0.01 * t)
                for s in range(9)]
        cj.tube(m, loop, 0.005, 3, "cordel", caps=False)
    return m


def top_fair(lod, rng):
    """A hank of cord wound on the stake with a loop hanging down."""
    m = cj.Mesh()
    for t in range(5 if lod == 0 else 3):
        loop = [(0.038 * math.cos(2 * math.pi * s / 10), 0.038 * math.sin(2 * math.pi * s / 10), CENTRE_H - 0.09 + 0.011 * t)
                for s in range(11)]
        cj.tube(m, loop, 0.006, 4 if lod == 0 else 3, "cordel", caps=False)
    hang = [(0.04, 0.0, CENTRE_H - 0.07)] + [(0.05 + 0.07 * math.sin(math.pi * t), 0.0,
                                               CENTRE_H - 0.07 - 0.2 * math.sin(math.pi * t / 2)) for t in np.linspace(0.1, 1, 8)]
    hang += [(0.04, 0.012, CENTRE_H - 0.08)]
    cj.tube(m, hang, 0.006, 4 if lod == 0 else 3, "cordel", caps=False)
    return m


def top_bad(lod, rng):
    """Two stakes tied across each other over the head of the centre stake, both oblique (an aspa, X), at 55 degrees
    from the horizontal: never one level and one upright (+) or a Latin cross, which would read as a Christian cross
    (Iria, 24-12)."""
    m = cj.Mesh()
    c = np.array([0.0, 0.03, CENTRE_H - 0.02])
    for k, sgn in enumerate((1, -1)):
        d = np.array([sgn * math.cos(math.radians(55)), 0.0, math.sin(math.radians(55))])
        off = np.array([0, 0.022 * (1 if k else -1), 0])
        pts = [c + off - d * 0.22, c + off, c + off + d * 0.22]
        cj.tube(m, pts, [0.018, 0.02, 0.017], (6, 5, 4)[lod], "corteza", col=(0.25, 0.0, 0.4))
    for t in range(3):                           # the lashing round the crossing, against the head of the stake
        z = c[2] - 0.012 + 0.012 * t
        loop = [(0.045 * math.cos(2 * math.pi * s / 8), 0.03 + 0.03 * math.sin(2 * math.pi * s / 8), z) for s in range(9)]
        cj.tube(m, loop, 0.005, 3, "cordel", caps=False)
    return m


def catalogue():
    out = []
    for D in (4.0, 5.0):
        tag = "D%d" % int(D)
        rc, Rs, n = solar_dims(D)
        base = "Solar de la vivienda de %.0f m de diámetro interior (construccion.json, cabana_perecedera)" % D
        out += [
            dict(name="SM_Solar_%s_Estacas" % tag, build=lambda lod, rng, D=D: stake_ring(D, lod, rng),
                 ficha=base + ": estaca central de %.2f m y %d estacas de avellano de unos %.2f m, a %.2f m del centro "
                       "(%.0f cm por fuera de la línea de la pared), dos de ellas a los lados de la puerta (+X)."
                       % (CENTRE_H, n, STAKE_H, Rs, OUTSIDE * 100), capa="estacas", diametro_m=D,
                 radio_estacas_m=round(Rs, 3), estacas=n + 1),
            dict(name="SM_Solar_%s_Cordel" % tag, build=lambda lod, rng, D=D: cords(D, lod, rng),
                 ficha=base + ": cordel atado de estaca en estaca a %.0f cm del suelo, sin cruzar la puerta, y el "
                       "cordel de medir enrollado al pie de la estaca central. UV_Avance.u = tramo (0 = jamba "
                       "derecha): sirve para tenderlo poco a poco." % (TIE_Z * 100), capa="cordel", diametro_m=D),
            dict(name="SM_Fantasma_%s" % tag, build=lambda lod, rng, D=D: ghost_hull(D, lod), capa="fantasma",
                 diametro_m=D,
                 ficha="Cabaña fantasma de %.0f m: una sola cáscara (pared y cono recto, hueco de la puerta a +X) con "
                       "el tamaño de SM_Vivienda_%s; va con M_Lethes_Fantasma. Sustituye al LOD2 de la cabaña, que "
                       "con veladura se abombaba como una cebolla y enseñaba sus caras de dentro. Igual en los tres "
                       "LOD." % (D, tag)),
            dict(name="SM_Solar_%s_Surco" % tag, build=lambda lod, rng, D=D: furrow(D, lod, rng),
                 ficha=base + ": la línea de la pared (radio %.2f m) rayada con un palo, con los labios de tierra "
                       "más clara; Canales.R = fondo del surco. Pegado al suelo (1 cm); en ladera, mejor como "
                       "calco (decal) con la misma forma." % rc, capa="surco", diametro_m=D),
        ]
    for key, fn, text in (("Bueno", top_good, "ramo de retama atado a la cabeza de la estaca central (silueta de mata abierta)"),
                          ("Sirve", top_fair, "madeja de cordel enrollada con un lazo colgando (silueta de gancho)"),
                          ("Malo", top_bad, "dos estacas atravesadas en aspa sobre la cabeza de la estaca central, a 55° de la horizontal (silueta de X; nunca en + ni latina)")):
        out.append(dict(name="SM_Solar_Remate_%s" % key, build=fn, capa="remate", estado=key.lower(),
                        ficha="Lo que va atado en la estaca central para decir el estado del solar con una forma, "
                              "no solo con el color: " + text + ". Convención de la interfaz hecha con cosas de la obra; "
                              "no es una práctica documentada. Pivote: el pie de la estaca central."))
    return out


def build_all():
    return [(p, [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in LODS]) for p in catalogue()]


def ghost_hull(D, lod=0):
    """The ghost hut as one clean shell (wall and straight cone, door gap at +X), the size of the dwelling of
    cabanas_juego.py: under a translucent material the LOD2 shows its eave flare and its inner faces (it bulges like
    an onion); a single shell shows only the outline of the hut. About 300 triangles."""
    m = cj.Mesh()
    _ri, rc, ro, apex = cj.hut_dims(D)
    tanp = math.tan(math.radians(cj.PITCH_DEG))
    run = rc + cj.OVERHANG + 0.08
    z_eave = cj.H_WALL + 0.16 - cj.OVERHANG * tanp
    z_wall = cj.H_WALL + 0.1
    z_top = apex + 0.12
    h = cj.door_half(ro)
    nu = 40
    angs = [h + (2 * math.pi - 2 * h) * i / nu for i in range(nu + 1)]
    L = 2 * math.pi * ro
    m.grid(lambda i, j: (ro * math.cos(angs[i]), ro * math.sin(angs[i]), z_wall * j), nu, 1, "barro",
           lambda i, j: (L * i / nu, z_wall * j), uv1=lambda i, j: (i / nu, j))
    na = 48
    prof = [(run, z_eave), (run * 0.5, z_eave + (z_top - z_eave) * 0.5), (0.0, z_top)]
    soffit = [(ro, z_wall), (run, z_eave)]
    for rows, slot in ((soffit, "cubierta"), (prof, "cubierta")):
        m.grid(lambda i, j, rows=rows: (rows[j][0] * math.cos(2 * math.pi * i / na),
                                        rows[j][0] * math.sin(2 * math.pi * i / na), rows[j][1]),
               na, len(rows) - 1, slot, lambda i, j, rows=rows: (2 * math.pi * rows[j][0] * i / na, rows[j][1]),
               uv1=lambda i, j, rows=rows: (i / na, j / (len(rows) - 1)), wrap=True)
    return m


def ghost_meshes(D, lod=2):
    """The ghost of the plate: the shell of ghost_hull (SM_Fantasma_D4/D5)."""
    return [("SM_Fantasma_D%d" % int(D), ghost_hull(D))]


# ---------------------------------------------------------------------------------------- textures
def periodic_noise(rng, size, freqs, amp_decay=0.6):
    y, x = np.mgrid[0:size, 0:size] / size
    out = np.zeros((size, size))
    a = 1.0
    for f in freqs:
        for _ in range(3):
            kx, ky = rng.integers(-f, f + 1, 2)
            if kx == 0 and ky == 0:
                kx = f
            out += a * np.sin(2 * math.pi * (kx * x + ky * y) + rng.uniform(0, 2 * math.pi))
        a *= amp_decay
    out -= out.min()
    return out / out.max()


def wrap_draw(draw_fn, size):
    """Draw a primitive at the 9 offsets so it wraps round the tile."""
    for ox in (-size, 0, size):
        for oy in (-size, 0, size):
            draw_fn(ox, oy)


def tex_field(rng, size=TEX):
    from PIL import Image, ImageDraw
    wash = 0.16 + 0.18 * periodic_noise(rng, size, (1, 2, 4, 8))
    ink = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(ink)
    ang = math.radians(rng.uniform(-14, -8))
    for _ in range(110):                     # short strokes all one way, like the hoe turned the clods
        x, y = rng.uniform(0, size), rng.uniform(0, size)
        L = rng.uniform(34, 70)
        a = ang + rng.normal(0, 0.08)
        w = int(rng.integers(6, 10))
        v = int(rng.integers(150, 235))
        x1, y1 = x + L * math.cos(a), y + L * math.sin(a)
        wrap_draw(lambda ox, oy: d.line([(x + ox, y + oy), (x1 + ox, y1 + oy)], fill=v, width=w), size)
    a = np.maximum(wash, np.asarray(ink, float) / 255 * 0.9)
    return a


def tex_pasture(rng, size=TEX):
    from PIL import Image, ImageDraw
    wash = 0.14 + 0.16 * periodic_noise(rng, size, (1, 2, 4, 8))
    ink = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(ink)
    for _ in range(70):                      # little tufts: three short ticks fanning up from a point
        x, y = rng.uniform(0, size), rng.uniform(0, size)
        v = int(rng.integers(150, 230))
        s = rng.uniform(13, 20)
        for da in (-0.5, 0.0, 0.5):
            a = -math.pi / 2 + da + rng.normal(0, 0.1)
            x1, y1 = x + s * math.cos(a) * (1.3 if da == 0 else 1.0), y + s * math.sin(a) * (1.3 if da == 0 else 1.0)
            wrap_draw(lambda ox, oy: d.line([(x + ox, y + oy), (x1 + ox, y1 + oy)], fill=v, width=5), size)
    a = np.maximum(wash, np.asarray(ink, float) / 255 * 0.9)
    return a


def tex_tile_edge(size=TEX):
    """The hairline of the 2 m tile grid, soft, on all four edges (half on each side of the seam)."""
    i = np.arange(size)
    e = np.minimum(i, size - 1 - i).astype(float)
    line = np.clip(1.0 - e / 2.5, 0, 1)
    dash = (((i // 12) % 2) == 0).astype(float) * 0.6 + 0.4
    a = np.maximum(line[None, :] * dash[:, None], line[:, None] * dash[None, :])
    return a * 0.45


def tex_edge(rng, w=512, h=64):
    """The edge of the painted zone, along U: a dry-brush stroke, a little wavy, darker core."""
    x = np.arange(w) / w
    y = (np.arange(h) + 0.5) / h
    ph = rng.uniform(0, 2 * math.pi, 2)
    c = 0.5 + 0.06 * (np.sin(4 * math.pi * x + ph[0]) + np.sin(8 * math.pi * x + ph[1]))
    width = 0.17 + 0.04 * np.sin(2 * math.pi * 3 * x + 1.0)
    dist = np.abs(y[:, None] - c[None, :]) / width[None, :]
    grain = periodic_noise(rng, w, (8, 16, 32))[:h, :]
    a = np.clip(1.15 - dist, 0, 1) ** 0.7 * (0.75 + 0.25 * grain)
    a[dist > 1] = 0
    return a


def tex_furrow(D, size=1024):
    """The scratched wall line as a decal for slopes (the FBX furrow is flat): RGB earth (dark groove, lighter
    lips of xabre), A mask. The texture spans 2 x (wall radius + 0.15 m) and is projected from above."""
    rc, _Rs, _n = solar_dims(D)
    half = rc + 0.15
    rng = np.random.default_rng(int(D * 10) + 4602)
    y, x = (np.mgrid[0:size, 0:size] + 0.5) / size * 2 * half - half
    r = np.hypot(x, y)
    ang = np.arctan2(y, x)
    wob = sum(0.012 * rng.normal() * np.sin((k + 2) * ang + rng.uniform(0, 6.3)) for k in range(3))
    d = np.abs(r - (rc + wob))                       # m from the groove line
    groove = np.clip(1 - d / 0.018, 0, 1)
    lips = np.clip(1 - np.abs(d - 0.03) / 0.02, 0, 1)
    grain = periodic_noise(rng, size, (16, 32, 64))
    a = np.clip(np.maximum(groove, lips * 0.75) * (0.7 + 0.3 * grain), 0, 1)
    dark = np.array([0.16, 0.11, 0.07])
    light = np.array([0.55, 0.45, 0.33])             # xabre turned up
    k = np.clip(groove / (groove + lips + 1e-6), 0, 1)[..., None]
    rgb = light * (1 - k) + dark * k
    return rgb, a


def save_colour(rgb, a, path):
    from PIL import Image
    img = np.dstack([np.clip(rgb * 255 + 0.5, 0, 255), np.clip(a * 255 + 0.5, 0, 255)]).astype(np.uint8)
    Image.fromarray(img, "RGBA").save(path, optimize=True)


def save_mask(a, path):
    from PIL import Image
    a8 = np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8)
    rgba = np.dstack([np.full_like(a8, 255)] * 3 + [a8])
    Image.fromarray(rgba, "RGBA").save(path, optimize=True)


def write_textures():
    rng = np.random.default_rng(4601)
    out = {}
    for name, fn in (("T_Pintar_Campo", lambda: tex_field(rng)), ("T_Pintar_Pasto", lambda: tex_pasture(rng)),
                     ("T_Pintar_Losa", tex_tile_edge), ("T_Pintar_Borde", lambda: tex_edge(rng))):
        a = fn()
        path = os.path.join(OUT_DIR, name + ".png")
        save_mask(a, path)
        out[name] = {"archivo": name + ".png", "px": [int(a.shape[1]), int(a.shape[0])]}
    for D in (4.0, 5.0):
        name = "T_Solar_D%d_Surco" % int(D)
        rgb, a = tex_furrow(D)
        save_colour(rgb, a, os.path.join(OUT_DIR, name + ".png"))
        rc, _Rs, _n = solar_dims(D)
        out[name] = {"archivo": name + ".png", "px": [int(a.shape[1]), int(a.shape[0])],
                     "calco_cm": round(2 * (rc + 0.15) * 100, 1),
                     "que": "el surco de la pared del solar de %.0f m como calco para ladera (color sRGB con alfa); "
                            "calco cuadrado de calco_cm de lado, centrado en el solar, proyectado desde arriba "
                            "unos 30 cm" % D}
    return out


# ---------------------------------------------------------------------------------------- manifest
def write_all(built):
    import bpy
    os.makedirs(OUT_DIR, exist_ok=True)
    cj.reset_scene()
    mats = cj.materials()
    tex = write_textures()
    man = {
        "que": "Colocar cabañas y campos en la demo (decisión 0085, 46a; demo-unreal.md §15.1; construccion.md §5.7): "
               "el solar marcado con estacas y cordel, la cabaña fantasma y la capa de pintar campos y pastos. "
               "Generado por tools/render/solares_juego.py; no editar a mano.",
        "certeza": "reconstruccion: no hay pruebas de cómo se replanteaba una cabaña (construccion.md §9, fila 1: "
                   "estacas y cuerda por lógica constructiva). Los remates de la estaca central, la cabaña fantasma "
                   "y la capa de pintar son convención de la interfaz, no objetos de la época.",
        "fuentes": "docs/diseno/construccion.md §5.7 y §9; data/construccion.json (diámetros); "
                   "docs/historia/04-hierro-castreno/oficios-y-artesania.md §8 (cordelería) y "
                   "trabajo-tiempos-y-rendimientos.md (estacas de avellano); tools/render/cabanas_juego.py y "
                   "campos_juego.py (LOD2 y losas de 2 m)",
        "unidades": "Como las cabañas: 1 unidad = 1 cm, Z arriba, pivote en el suelo en el centro del solar, la "
                    "puerta a +X (Blender +X = Unreal +X; Unreal invierte la Y).",
        "slots": {s: cj.SLOTS[s][0] for s in ("corteza", "madera", "cordel", "tierra", "ramo")},
        "lod_pantalla": list(cj.LOD_SCREEN),
        "estados_solar": {k: {"color_cordel": v["color"], "remate": v["remate"], "que": v["que"]}
                          for k, v in STATES.items()},
        "estado_solar_regla": "El cordel lleva M_Lethes_Cordel con el parámetro Estado (0 bueno, 1 sirve, 2 malo) "
                              "y su color de la tabla, multiplicado por la fibra (base lineal "
                              "%s); en la estaca central va el remate del estado. Los tres colores se distinguen "
                              "también por claridad (crema, ocre, almagre) y la forma del remate lo dice sin color."
                              % [round(c, 3) for c in cj.SLOTS["cordel"][1]],
        "fantasma": {
            "material": "M_Lethes_Fantasma",
            "mallas": "SM_Fantasma_D4 o SM_Fantasma_D5 (una cáscara del tamaño de la cabaña), con este material en "
                      "sus dos slots; sin sombra (Cast Shadow apagado) ni colisión. Antes era el LOD2 de la "
                      "cabaña, que con veladura se abombaba como una cebolla (segunda pasada, 24-12).",
            "dominio": "Surface, Translucent, Unlit, two sided apagado, sin escribir profundidad; la veladura es "
                       "opacidad + contorno por Fresnel (exponente 2,5).",
            "parametros": "ColorBase, ColorBorde (sRGB de la tabla), Opacidad, OpacidadBorde, Rayado (0/1: rayas a "
                          "45° en WorldPosition, 25 cm de paso, la mitad llena) y, en el juego, Pulso (0-1: el "
                          "contorno sube un 20 % una vez al cambiar de estado; nunca parpadea).",
            "estados": {k: {kk: vv for kk, vv in v.items()} for k, v in GHOST.items()},
            "nota": "Nada de verde y rojo chillones (encargo 46a, construccion.md §5.7): crema y ámbar del kit "
                    "frente a tinta y almagre, con rayado en «no se puede» para quien no distingue colores.",
        },
        "pintar": {
            "material": "M_Lethes_Pintar (calco del terreno, o capa del material del terreno como en referencias-"
                        "distancias.md §4, mejora 6)",
            "losa_m": cg.TILE,
            "regla": "La capa sigue la rejilla de %.0f m de las losas de campos_juego.py: el pincel pinta celdas "
                     "enteras (las que tienen el centro dentro del círculo del pincel), cada celda lleva una losa "
                     "de la textura de su tipo girada un múltiplo de 90° como las losas de cultivo, la rejilla de "
                     "T_Pintar_Losa encima y T_Pintar_Borde por el contorno de la zona. Tinte multiplicado por la "
                     "luz del terreno (veladura, no color plano), opacidad 0,3-0,35; la rejilla, 0,4 de cerca y fundida "
                     "a 0 entre 30 y 60 m de la cámara (si no, hace muaré a media distancia)." % cg.TILE,
            "tipos": {k: {"color": v["color"], "textura": v["textura"], "que": v["que"]} for k, v in PAINT.items()},
            "texturas": tex,
            "importar": "Blanco con alfa; sRGB apagado en el alfa no importa: Compression «Masks (no sRGB)» si se "
                        "pasa el alfa a R, o «Default» tal cual; Tiling en las dos direcciones; con mips.",
        },
        "piezas": [],
    }
    for p, meshes in built:
        entry = {"nombre": p["name"], "capa": p["capa"], "ficha": p["ficha"], "lods": []}
        for k in ("diametro_m", "radio_estacas_m", "estacas", "estado"):
            if k in p:
                entry[k] = p[k]
        for lod, m in zip(LODS, meshes):
            ob = cj.to_blender("%s_LOD%d" % (p["name"], lod), m, mats)
            fname = "%s_LOD%d.fbx" % (p["name"], lod)
            me = ob.data
            me.calc_loop_triangles()
            co = np.array([v.co[:] for v in me.vertices])
            lo, hi = co.min(axis=0) * 100, co.max(axis=0) * 100
            cj.export_fbx(ob, os.path.join(OUT_DIR, fname))
            entry["lods"].append({"archivo": fname, "triangulos": len(me.loop_triangles), "vertices": len(me.vertices),
                                  "slots": [mt.name for mt in me.materials],
                                  "caja_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]]})
            bpy.data.objects.remove(ob)
        man["piezas"].append(entry)
    with open(os.path.join(OUT_DIR, "manifiesto.json"), "w", encoding="utf-8") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
        f.write("\n")
    return man


def comprobar():
    man = json.load(open(os.path.join(OUT_DIR, "manifiesto.json"), encoding="utf-8"))
    bad = []
    for p in man["piezas"]:
        tris = [l["triangulos"] for l in p["lods"]]
        if any(b > a for a, b in zip(tris, tris[1:])):
            bad.append("%s: los LOD no bajan (%s)" % (p["nombre"], tris))
        for l in p["lods"]:
            path = os.path.join(OUT_DIR, l["archivo"])
            if not os.path.isfile(path):
                bad.append("falta " + l["archivo"])
                continue
            unit, lo, hi, _tris = cj.check_fbx(path)
            if abs(float(unit) - 1.0) > 1e-6:
                bad.append("%s: UnitScaleFactor %s" % (l["archivo"], unit))
            want = np.array(l["caja_cm"])
            if np.abs(np.array([lo, hi]) - want).max() > 1.0:
                bad.append("%s: la caja no casa con el manifiesto" % l["archivo"])
    for t in man["pintar"]["texturas"].values():
        from PIL import Image
        if Image.open(os.path.join(OUT_DIR, t["archivo"])).size != tuple(t["px"]):
            bad.append("textura %s con otro tamaño" % t["archivo"])
    for b in bad:
        print("ERROR:", b)
    print("%d piezas y %d texturas comprobadas%s" % (len(man["piezas"]), len(man["pintar"]["texturas"]),
                                                    "" if not bad else ", %d errores" % len(bad)))
    return not bad


# ------------------------------------------------------------------------------------------- plate
def ghost_material(name, st):
    import bpy
    mat = bpy.data.materials.new(name)
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    tr = nt.nodes.new("ShaderNodeBsdfTransparent")
    em = nt.nodes.new("ShaderNodeEmission")
    lw = nt.nodes.new("ShaderNodeLayerWeight")
    lw.inputs["Blend"].default_value = 0.35
    rim = nt.nodes.new("ShaderNodeMath")
    rim.operation = "POWER"
    rim.inputs[1].default_value = 1.6
    nt.links.new(lw.outputs["Facing"], rim.inputs[0])
    colmix = nt.nodes.new("ShaderNodeMix")
    colmix.data_type = "RGBA"
    colmix.inputs[6].default_value = (*hex_rgb(st["color_base"]), 1)
    colmix.inputs[7].default_value = (*hex_rgb(st["color_borde"]), 1)
    nt.links.new(rim.outputs[0], colmix.inputs["Factor"])
    nt.links.new(colmix.outputs[2], em.inputs["Color"])
    em.inputs["Strength"].default_value = 0.55
    # opacity = mix(base, border, rim), times the stripes when hatched
    op = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(rim.outputs[0], op.inputs["Value"])
    op.inputs["To Min"].default_value = st["opacidad"]
    op.inputs["To Max"].default_value = st["opacidad_borde"]
    fac = op.outputs["Result"]
    if st["rayado"]:
        tc = nt.nodes.new("ShaderNodeNewGeometry")
        sep = nt.nodes.new("ShaderNodeSeparateXYZ")
        nt.links.new(tc.outputs["Position"], sep.inputs[0])
        add = nt.nodes.new("ShaderNodeMath")
        add.operation = "ADD"
        nt.links.new(sep.outputs[0], add.inputs[0])
        nt.links.new(sep.outputs[2], add.inputs[1])
        add2 = nt.nodes.new("ShaderNodeMath")
        add2.operation = "ADD"
        nt.links.new(add.outputs[0], add2.inputs[0])
        nt.links.new(sep.outputs[1], add2.inputs[1])
        div = nt.nodes.new("ShaderNodeMath")
        div.operation = "DIVIDE"
        div.inputs[1].default_value = 0.25
        nt.links.new(add2.outputs[0], div.inputs[0])
        fr = nt.nodes.new("ShaderNodeMath")
        fr.operation = "FRACT"
        nt.links.new(div.outputs[0], fr.inputs[0])
        stp = nt.nodes.new("ShaderNodeMath")
        stp.operation = "GREATER_THAN"
        stp.inputs[1].default_value = 0.5
        nt.links.new(fr.outputs[0], stp.inputs[0])
        k = nt.nodes.new("ShaderNodeMapRange")
        nt.links.new(stp.outputs[0], k.inputs["Value"])
        k.inputs["To Min"].default_value = 0.45
        k.inputs["To Max"].default_value = 1.0
        mul = nt.nodes.new("ShaderNodeMath")
        mul.operation = "MULTIPLY"
        nt.links.new(fac, mul.inputs[0])
        nt.links.new(k.outputs["Result"], mul.inputs[1])
        fac = mul.outputs[0]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    front = nt.nodes.new("ShaderNodeMath")
    front.operation = "SUBTRACT"
    front.inputs[0].default_value = 1.0
    nt.links.new(geo.outputs["Backfacing"], front.inputs[1])
    only = nt.nodes.new("ShaderNodeMath")
    only.operation = "MULTIPLY"
    nt.links.new(fac, only.inputs[0])
    nt.links.new(front.outputs[0], only.inputs[1])
    fac = only.outputs[0]
    mix = nt.nodes.new("ShaderNodeMixShader")
    nt.links.new(fac, mix.inputs[0])
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(em.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs["Surface"])
    return mat


def tint_material(name, rgb, rough=0.9):
    import bpy
    mat = bpy.data.materials.new(name)
    b = mat.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Roughness"].default_value = rough
    return mat


def overlay_material(name, img_path, colour, opacity):
    """Painted veil: the white mask tinted, multiplied over what is below (here: a diffuse tint with alpha)."""
    import bpy
    mat = bpy.data.materials.new(name)
    nt = mat.node_tree
    b = nt.nodes["Principled BSDF"]
    im = nt.nodes.new("ShaderNodeTexImage")
    im.image = bpy.data.images.load(img_path)
    im.image.colorspace_settings.name = "Non-Color"
    b.inputs["Base Color"].default_value = (*hex_rgb(colour), 1)
    b.inputs["Roughness"].default_value = 1.0
    m = nt.nodes.new("ShaderNodeMath")
    m.operation = "MULTIPLY"
    m.inputs[1].default_value = opacity
    nt.links.new(im.outputs["Alpha"], m.inputs[0])
    nt.links.new(m.outputs[0], b.inputs["Alpha"])
    try:
        mat.blend_method = "BLEND"
    except Exception:  # noqa: BLE001
        pass
    return mat


def ground(sc):
    import bpy
    bpy.ops.mesh.primitive_plane_add(size=80, location=(0, 0, 0))
    g = bpy.context.active_object
    mat = bpy.data.materials.new("suelo")
    nt = mat.node_tree
    b = nt.nodes["Principled BSDF"]
    n1 = nt.nodes.new("ShaderNodeTexNoise")
    n1.inputs["Scale"].default_value = 0.9
    n1.inputs["Detail"].default_value = 8
    n2 = nt.nodes.new("ShaderNodeTexNoise")
    n2.inputs["Scale"].default_value = 14
    n2.inputs["Detail"].default_value = 4
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.35
    ramp.color_ramp.elements[0].color = (0.055, 0.06, 0.03, 1)      # short grass of the croa
    ramp.color_ramp.elements[1].position = 0.7
    ramp.color_ramp.elements[1].color = (0.11, 0.085, 0.05, 1)      # trodden earth
    mix = nt.nodes.new("ShaderNodeMath")
    mix.operation = "MULTIPLY_ADD"
    mix.inputs[2].default_value = 0.0
    nt.links.new(n1.outputs["Fac"], mix.inputs[0])
    mix.inputs[1].default_value = 0.85
    add = nt.nodes.new("ShaderNodeMath")
    add.operation = "MULTIPLY_ADD"
    add.inputs[1].default_value = 0.3
    nt.links.new(n2.outputs["Fac"], add.inputs[0])
    nt.links.new(mix.outputs[0], add.inputs[2])
    nt.links.new(add.outputs[0], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = 1.0
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    nt.links.new(n2.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], b.inputs["Normal"])
    g.data.materials.append(mat)
    return g


def paint_cells(origin, brush, r):
    """2 m cells whose centre is within r of the brush path (the snapping rule of the manifest)."""
    cells = set()
    for (x0, y0), (x1, y1) in zip(brush[:-1], brush[1:]):
        for t in np.linspace(0, 1, 12):
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            for i in range(int((x - r - origin[0]) // cg.TILE) - 1, int((x + r - origin[0]) // cg.TILE) + 2):
                for j in range(int((y - r - origin[1]) // cg.TILE) - 1, int((y + r - origin[1]) // cg.TILE) + 2):
                    cx, cy = origin[0] + (i + 0.5) * cg.TILE, origin[1] + (j + 0.5) * cg.TILE
                    if math.hypot(cx - x, cy - y) <= r:
                        cells.add((i, j))
    return cells


def add_cells(cells, origin, mat_fill, mat_grid, mat_edge, z, rng):
    import bpy
    T = cg.TILE
    verts, faces, uvs = [], [], []
    for (i, j) in sorted(cells):
        x0, y0 = origin[0] + i * T, origin[1] + j * T
        k = len(verts)
        verts += [(x0, y0, z), (x0 + T, y0, z), (x0 + T, y0 + T, z), (x0, y0 + T, z)]
        faces.append((k, k + 1, k + 2, k + 3))
        rot = int(rng.integers(0, 4))
        base = [(0, 0), (1, 0), (1, 1), (0, 1)]
        uvs.append(base[rot:] + base[:rot])
    for mat, dz in ((mat_fill, 0.0), (mat_grid, 0.002)):
        me = bpy.data.meshes.new("celdas")
        me.from_pydata([(a, b, c + dz) for a, b, c in verts], [], faces)
        uv = me.uv_layers.new(name="UV")
        uv.data.foreach_set("uv", [c for f in uvs for p in f for c in p])
        me.materials.append(mat)
        ob = bpy.data.objects.new("celdas", me)
        bpy.context.scene.collection.objects.link(ob)
    # outline of the union: cell edges with no painted neighbour across, as strips with T_Pintar_Borde along U
    w = 0.09
    ev, ef, eu = [], [], []
    for (i, j) in cells:
        x0, y0 = origin[0] + i * T, origin[1] + j * T
        for (di, dj), (a, b), n in (((0, -1), ((0, 0), (T, 0)), (0, 1)), ((1, 0), ((T, 0), (T, T)), (-1, 0)),
                                    ((0, 1), ((T, T), (0, T)), (0, -1)), ((-1, 0), ((0, T), (0, 0)), (1, 0))):
            if (i + di, j + dj) in cells:
                continue
            p0 = np.array([x0 + a[0], y0 + a[1]])
            p1 = np.array([x0 + b[0], y0 + b[1]])
            nn = np.array(n, float) * w
            k = len(ev)
            ev += [(*(p0 - nn * 0.3), z + 0.004), (*(p1 - nn * 0.3), z + 0.004), (*(p1 + nn * 0.7), z + 0.004),
                   (*(p0 + nn * 0.7), z + 0.004)]
            ef.append((k, k + 1, k + 2, k + 3))
            eu.append([(0, 0), (0.5, 0), (0.5, 1), (0, 1)])
    me = bpy.data.meshes.new("borde")
    me.from_pydata(ev, [], ef)
    uv = me.uv_layers.new(name="UV")
    uv.data.foreach_set("uv", [c for f in eu for p in f for c in p])
    me.materials.append(mat_edge)
    ob = bpy.data.objects.new("borde", me)
    bpy.context.scene.collection.objects.link(ob)


def brush_ring(x, y, r, colour):
    import bpy
    m = cj.Mesh()
    pts = [(x + r * math.cos(2 * math.pi * s / 96), y + r * math.sin(2 * math.pi * s / 96), 0.03) for s in range(97)]
    for k in range(0, 96, 4):                                   # dashed, like a cord laid on the ground
        cj.tube(m, pts[k:k + 3], 0.018, 4, "cordel", caps=False)
    mats = {s: tint_material("anillo", hex_rgb(colour), 1.0) for s in cj.SLOTS}
    ob = cj.to_blender("pincel", m, mats)
    ob.visible_shadow = False
    return ob


def look(sc, name, target, offset, lens):
    import bpy
    cam = bpy.data.cameras.new(name)
    cam.lens = lens
    co = bpy.data.objects.new(name, cam)
    sc.collection.objects.link(co)
    target = np.array(target, float)
    pos = target + np.array(offset, float)
    d = target - pos
    co.location = pos
    co.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0, math.atan2(d[1], d[0]) - math.pi / 2)
    return co


def render(sc, co, res, samples, path):
    import bpy
    sc.camera = co
    sc.cycles.samples = samples
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)


def cord_mats(mats, st):
    cm = dict(mats)
    cm["cordel"] = tint_material("cordel_" + st, tuple(0.8 * c for c in hex_rgb(STATES[st]["color"])), 0.95)
    return cm


INSET = (30.0, 0.0)        # the close-up of the three tops, out of the main view


def plate(built, res, samples, threads):
    import bpy
    import mathutils
    from bpy_extras.object_utils import world_to_camera_view
    sc = cj.reset_scene()
    mats = cj.materials()
    by = {p["name"]: ms for p, ms in built}
    ground(sc)
    rng = np.random.default_rng(46)
    marks = []

    def place(name, lod, x, y, rot, mats_):
        ob = cj.to_blender(name, by[name][lod], mats_)
        ob.location = (x, y, 0)
        ob.rotation_euler = (0, 0, math.radians(rot))
        return ob

    # 1. the solar of the 5 m dwelling, state «bueno», the door towards the camera
    sx, sy, srot = -8.0, 1.5, -90
    good = cord_mats(mats, "bueno")
    for part in ("Estacas", "Cordel", "Surco"):
        place("SM_Solar_D5_%s" % part, 0, sx, sy, srot, good)
    place("SM_Solar_Remate_Bueno", 0, sx, sy, srot, good)
    marks.append(("1 · sitio marcado: remate e icono", (sx, sy + 3.4, 0.0)))
    tags = [("ic_ayuda_abrigo", "abrigo", (sx, sy, CENTRE_H + 0.55))]   # one icon: the main reason (P1481)
    # 2. a free site the help does not mark: stakes only, no top, no icon (construccion.md 5.8, point 2)
    ux, uy = 0.5, 1.5
    plain = cord_mats(mats, "bueno")
    place("SM_Solar_D4_Estacas", 0, ux, uy, srot, plain)
    marks.append(("2 · sin marcar: solo estacas", (ux, uy + 3.0, 0.0)))
    # the ghost hut, «no se puede» (the «se puede» veil is in the manifest)
    for st, gx, gy in (("no_se_puede", 8.0, 1.5),):
        gm = ghost_material("fantasma_" + st, GHOST[st])
        for name, m in ghost_meshes(4.0):
            ob = cj.to_blender(name + "_fantasma", m, {s: gm for s in cj.SLOTS})
            ob.location = (gx, gy, 0)
            ob.rotation_euler = (0, 0, math.radians(-90))
            ob.visible_shadow = False
        marks.append(("cabaña fantasma: no se puede", (gx, gy + 3.4, 5.2)))
    rock = cj.Mesh()                     # granite boulders on the «no» site: why it cannot go there
    rr = np.random.default_rng(5)
    for c, s in (((8.9, 2.3, 0.12), (0.9, 0.7, 0.5)), ((7.3, 0.6, 0.08), (0.55, 0.45, 0.32))):
        cj.blob(rock, c, s, "piedra", rr, sub=2)
    cj.to_blender("bolo", rock, mats)
    # 3. a painted field and pasture on the 2 m grid of campos_juego.py
    tex = {k: os.path.join(OUT_DIR, v + ".png") for k, v in
           (("campo", "T_Pintar_Campo"), ("pasto", "T_Pintar_Pasto"), ("losa", "T_Pintar_Losa"),
            ("borde", "T_Pintar_Borde"))}
    origin = (-14.0, -16.0)
    for kind, brush, r in (("campo", [(-9.0, -6.6), (-5.5, -7.4), (-2.5, -6.8)], 3.0),
                           ("pasto", [(5.5, -7.0), (9.0, -8.2), (11.5, -7.4)], 2.8)):
        cells = paint_cells(origin, brush, r)
        col = PAINT[kind]["color"]
        add_cells(cells, origin, overlay_material(kind, tex[kind], col, 0.34),
                  overlay_material(kind + "_losa", tex["losa"], col, 0.4),
                  overlay_material(kind + "_borde", tex["borde"], col, 1.0), 0.01, rng)
        mx = np.mean([origin[0] + (i + 0.5) * cg.TILE for i, j in cells])
        my = max(origin[1] + (j + 1) * cg.TILE for i, j in cells)
        marks.append((kind + " pintado, losas de 2 m", (mx, my + 0.3, 0.0)))
    brush_ring(-2.5, -6.8, 3.0, PAL["texto"])
    # the inset: the three tops on their centre stakes, with a span of cord in their colour
    for k, st in enumerate(("bueno", "sirve", "malo")):
        x, y = INSET[0] + (k - 1) * 0.42, INSET[1]
        cm = cord_mats(mats, st)
        m = cj.Mesh()
        stake(m, 0, 0, CENTRE_H, 0.032, np.random.default_rng(7 + k), 0, lean=0.0)
        cj.to_blender("estaca_" + st, m, cm).location = (x, y, 0)
        place(STATES[st]["remate"], 0, x, y, 0, cm)
        cord = cj.Mesh()
        cj.tube(cord, sag((0.0, 0.0, TIE_Z), (0.0, 0.9, TIE_Z - 0.05), 9, 0.02), 0.0055, 6, "cordel", caps=False)
        cj.to_blender("tramo_" + st, cord, cm).location = (x, y, 0)
    world = bpy.data.worlds.new("cielo")
    sc.world = world
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.5, 0.54, 0.6, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.9
    sun = bpy.data.lights.new("sol", "SUN")
    sun.energy = 2.6
    sun.angle = math.radians(2.5)
    so = bpy.data.objects.new("sol", sun)
    so.rotation_euler = (math.radians(52), 0, math.radians(-30))
    sc.collection.objects.link(so)
    sc.render.engine = "CYCLES"
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.3
    main_cam = look(sc, "cam", (0.0, -2.2, 0.0), (0.0, -19.0, 19.0), 30)
    inset_cam = look(sc, "inset", (INSET[0], INSET[1] + 0.25, 0.48), (0.3, -2.3, 0.55), 50)
    sc.camera = main_cam
    w, h = res
    sc.render.resolution_x, sc.render.resolution_y = w, h
    bpy.context.view_layer.update()
    pm = []
    for text, p in marks:
        q = world_to_camera_view(sc, main_cam, mathutils.Vector(p))
        pm.append((text, int(q.x * w), int((1 - q.y) * h)))
    tg = []
    for ic, word, p in tags:
        q = world_to_camera_view(sc, main_cam, mathutils.Vector(p))
        tg.append((ic, word, int(q.x * w), int((1 - q.y) * h)))
    tmp = os.path.join(OUT_DIR, "_lamina.png")
    tmp2 = os.path.join(OUT_DIR, "_lamina_remates.png")
    iw = int(w * 0.24)
    render(sc, main_cam, (w, h), samples, tmp)
    render(sc, inset_cam, (iw, int(iw * 1.1)), samples, tmp2)
    compose(tmp, tmp2, pm, (w, h), tg)
    os.remove(tmp)
    os.remove(tmp2)
    return PLATE


def compose(src, inset, marks, size, tags=()):
    from PIL import Image, ImageDraw, ImageFont
    w, h = size
    k = w / 1600
    shot = Image.open(src).convert("RGB")
    ins = Image.open(inset).convert("RGB")
    head, side, foot = int(76 * k), ins.width + int(48 * k), int(118 * k)
    W, H = w + side, h + head + foot

    def rgb(key):
        return tuple(int(c * 255 + 0.5) for c in hex_rgb(PAL[key], False))
    im = Image.new("RGB", (W, H), rgb("tinta_oscura"))
    im.paste(shot, (0, head))
    dr = ImageDraw.Draw(im)

    def font(name, size_):
        try:
            return ImageFont.truetype(os.path.join(FONTS, name), max(9, int(size_ * k)))
        except OSError:
            return ImageFont.truetype("DejaVuSans.ttf", max(9, int(size_ * k)))
    title = font("MarcellusSC-Regular.ttf", 34)
    body = font("AlegreyaSans-Medium.ttf", 22)
    small = font("AlegreyaSans-Regular.ttf", 19)
    dr.text((int(26 * k), int(20 * k)), "Colocar cabañas · el sitio marcado con su razón, el sitio sin marcar y los tres "
            "estados (46a, construccion.md 5.8)", fill=rgb("texto"), font=title)
    for text, x, y in marks:
        tw = dr.textlength(text, font=small)
        y += head - int(30 * k)
        dr.rounded_rectangle([x - tw / 2 - 8 * k, y - 4 * k, x + tw / 2 + 8 * k, y + 25 * k], int(5 * k),
                             fill=rgb("tinta_oscura"))
        dr.text((x - tw / 2, y), text, fill=rgb("texto"), font=small)
    for ic, word, x, y in tags:          # the icon and its word over the centre stake, as in the game
        y += head
        tw = dr.textlength(word, font=body)
        bw = int(40 * k) + 6 * k + tw
        dr.rounded_rectangle([x - bw / 2 - 8 * k, y - int(44 * k), x + bw / 2 + 8 * k, y - int(4 * k)], int(8 * k),
                             fill=rgb("tinta_oscura"))
        icon = Image.open(os.path.join(KIT, ic + ".png")).convert("RGBA")
        t = Image.new("RGBA", icon.size, rgb("texto") + (255,))
        t.putalpha(icon.getchannel("A"))
        t = t.resize((int(34 * k), int(34 * k)), Image.LANCZOS)
        im.paste(t, (int(x - bw / 2), y - int(41 * k)), t)
        dr.text((x - bw / 2 + int(40 * k), y - int(39 * k)), word, fill=rgb("texto"), font=body)
        dr.line([x, y - int(4 * k), x, y + int(8 * k)], fill=rgb("texto"), width=max(1, int(2 * k)))
    x0 = w + int(24 * k)
    y = head + int(12 * k)
    dr.text((x0, y), "3 · razón del sitio: una sola, con su palabra", fill=rgb("ocre"), font=body)
    y += int(40 * k)
    for ic, word in (("ic_ayuda_llano", "llano"), ("ic_ayuda_abrigo", "abrigo"), ("ic_ayuda_agua", "agua"),
                     ("ic_ayuda_piedra", "piedra")):
        for name, px, dx, colour in ((ic, int(56 * k), 0, "ocre"), (ic + "_24", 24, int(72 * k), "texto")):
            icon = Image.open(os.path.join(KIT, name + ".png")).convert("RGBA")
            t = Image.new("RGBA", icon.size, rgb(colour) + (255,))
            t.putalpha(icon.getchannel("A"))
            t = t.resize((px, px), Image.LANCZOS)
            im.paste(t, (x0 + dx, y + (int(56 * k) - px) // 2), t)
        dr.text((x0 + int(112 * k), y + int(14 * k)), word, fill=rgb("texto"), font=body)
        y += int(66 * k)
    dr.text((x0 + int(112 * k), y + int(4 * k)), "lo que queda", fill=rgb("texto"), font=body)
    dr.text((x0, y + int(4 * k)), "sin icono", fill=rgb("texto_suave"), font=small)
    y += int(56 * k)
    dr.text((x0, y), "4 · estado del sitio: el remate", fill=rgb("ocre"), font=body)
    y += int(36 * k)
    im.paste(ins, (x0, y))
    for j, st in enumerate(("bueno: ramo", "sirve: madeja", "malo: aspa")):
        tw = dr.textlength(st, font=small)
        cx = x0 + ins.width * (0.5 + (j - 1) * 0.3)
        dr.text((cx - tw / 2, y + ins.height + int(6 * k)), st, fill=rgb("texto"), font=small)
    cap = ("Lámina de muestra hecha en Blender (Cycles) sobre un suelo plano de prueba: no es Unreal, ni el terreno "
           "real de Castrolandín, ni la luz del juego. Estacas, cordel y surco: reconstrucción (no se sabe cómo se "
           "replanteaba una cabaña; construccion.md, sección 9). El icono con su palabra encima de la estaca central "
           "(la razón principal del sitio; «lo que queda» va sin icono), los remates (ramo de retama: bueno; madeja: sirve; "
           "estacas en aspa: malo), la cabaña fantasma («no se puede», rayado, aquí por los bolos) y la capa de pintar "
           "son interfaz, no objetos ni costumbres de la época. Iconos del kit de la interfaz. Todo, dibujo propio.")
    words, lines, cur = cap.split(), [], ""
    for wd in words:
        if dr.textlength(cur + " " + wd, font=small) > W - 52 * k:
            lines.append(cur)
            cur = wd
        else:
            cur = (cur + " " + wd).strip()
    lines.append(cur)
    for j, line in enumerate(lines[:5]):
        dr.text((int(26 * k), h + head + int(12 * k) + j * int(24 * k)), line, fill=rgb("texto_suave"), font=small)
    os.makedirs(os.path.dirname(PLATE), exist_ok=True)
    im.save(PLATE, quality=88)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--lamina", action="store_true")
    ap.add_argument("--solo-lamina", action="store_true")
    ap.add_argument("--comprobar", action="store_true")
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=4)
    a = ap.parse_args(argv)
    if a.comprobar:
        return 0 if comprobar() else 1
    built = build_all()
    if not a.solo_lamina:
        man = write_all(built)
        print("escritas %d piezas en %s" % (len(man["piezas"]), OUT_DIR))
        if not comprobar():
            return 1
    if a.lamina or a.solo_lamina:
        w, h = (int(x) for x in a.res.split("x"))
        print("lámina:", plate(built, (w, h), a.samples, a.threads))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
