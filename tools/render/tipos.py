"""Line-up of the eleven kinds of people of Castrolandín c. 300 BC, at work and at a feast.

Clothing, colours and props follow docs/arte/biblia-visual.md §2, which turns the types of
docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md §3 into art sheets. Everything shown
is a reconstruction (see the caption on the sheet).

Usage (Blender as a Python module, see tools/render/README.md):
  python tipos.py --mode trabajo --out trabajo.png [--res 2400x900] [--samples 32]
  python tipos.py --mode fiesta  --out fiesta.png
  python tipos.py --compose trabajo.png fiesta.png --out docs/arte/tipos-300ac.jpg   (needs Pillow only)

Outfit keys (creatures.person): tunic, band, belt, hem, skin, hair, long_hair, beard, shoes, wraps,
mud, soot, patches, cloak (False or {colour, bottom, edge, fur}), brooch (scale; 0 = none),
brooch_col, hood (colour), carry_side, no_basket, props (list of names or (name, colour)).
"""
import argparse
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from paleta import col  # noqa: E402

BRONZE = col("bronce")
BONE = col("hueso")


def _types():
    skin_m, skin_l, skin_d = col("piel media curtida"), col("piel clara curtida"), col("piel morena")
    h_dark, h_black, h_mid, h_light = col("castaño oscuro"), col("negro"), col("castaño"), col("castaño claro")
    t = []
    t.append(dict(
        label="Niña|8 años", sex="F", age=8, seed=101,
        trabajo=dict(pose="carry", tunic=col("pardo"), belt=col("crudo"), shoes=False, long_hair=True, mud=0.3,
                     skin=skin_l, hair=h_mid, carry_side=-1, no_basket=True, props=[("spindle", col("crudo"))]),
        fiesta=dict(pose="stand", tunic=col("pardo"), belt=col("teja"), shoes=False, long_hair=True, skin=skin_l,
                    hair=h_mid, props=[("headband", col("teja"))])))
    t.append(dict(
        label="Niño|10 años", sex="M", age=10, seed=102,
        trabajo=dict(pose="stand", tunic=col("gris"), shoes=False, long_hair=True, mud=0.5, skin=skin_m,
                     hair=h_dark, props=["staff"]),
        fiesta=dict(pose="stand", tunic=col("gris"), shoes=False, long_hair=True, skin=skin_m, hair=h_dark)))
    t.append(dict(
        label="Mujer, hila|30 años", sex="F", age=30, seed=103,
        trabajo=dict(pose="carry", tunic=col("teja gastado"), band=col("pardo oscuro"), shoes=False, long_hair=True,
                     cloak=False, skin=skin_m, hair=h_dark, carry_side=-1, no_basket=True,
                     props=[("spindle", col("crudo"))]),
        fiesta=dict(pose="stand", tunic=col("teja"), band=col("ocre"), shoes=True, long_hair=True, skin=skin_m,
                    hair=h_dark, cloak={"colour": col("pardo rojizo"), "bottom": 0.10, "edge": col("rosado apagado")},
                    brooch=1, brooch_col=BRONZE, props=["beads"])))
    t.append(dict(
        label="Hombre, labra|35 años", sex="M", age=35, seed=104,
        trabajo=dict(pose="stand", tunic=col("pardo oscuro"), cloak=False, shoes=False, wraps=False, mud=0.7,
                     beard=True, long_hair=True, skin=skin_d, hair=h_black, props=["hoe"]),
        fiesta=dict(pose="stand", tunic=col("pardo oscuro"), shoes=True, wraps=False, beard=True, long_hair=True,
                    skin=skin_d, hair=h_black, cloak={"colour": col("negro pardo"), "bottom": 0.30}, brooch=1,
                    brooch_col=BRONZE)))
    t.append(dict(
        label="Pastora|25 · invierno", sex="F", age=25, seed=105,
        trabajo=dict(pose="stand", tunic=col("pardo rojizo gastado"), band=col("pardo oscuro"), hem=0.20, shoes=True,
                     wraps=True, wrap_col=col("gris"), long_hair=True, mud=0.5, skin=skin_m, hair=h_mid,
                     cloak={"colour": col("piel de oveja"), "fur": True, "bottom": 0.40}, brooch=0,
                     props=[("fur_cap", col("pardo")), "bag", "staff"]),
        fiesta=dict(pose="stand", tunic=col("teja"), band=col("pardo oscuro"), shoes=True, long_hair=True,
                    skin=skin_m, hair=h_mid, cloak={"colour": col("pardo"), "bottom": 0.12, "edge": col("teja")},
                    brooch=1, brooch_col=BRONZE)))
    t.append(dict(
        label="Anciana|63 años", sex="F", age=63, seed=106,
        trabajo=dict(pose="stand", tunic=col("pardo rojizo gastado"), band=col("pardo"), shoes=True, skin=skin_m,
                     hair=h_dark, patches=[(1, math.pi / 2 + 0.4, col("pardo")), (2, math.pi / 2 - 0.5, col("gris"))],
                     cloak={"colour": col("pardo oscuro"), "bottom": 0.25}, hood=col("pardo oscuro"), brooch=0,
                     props=["cane"]),
        fiesta=dict(pose="stand", tunic=col("pardo rojizo"), band=col("teja"), shoes=True, skin=skin_m, hair=h_dark,
                    cloak={"colour": col("pardo"), "bottom": 0.12, "edge": col("teja")}, hood=col("pardo"), brooch=1,
                    brooch_col=BRONZE, props=["cane", "beads"])))
    t.append(dict(
        label="Quien forja|de Alto do Castro;|no hay forja en el año 1", sex="M", age=40, seed=107,
        trabajo=dict(pose="carry", tunic=col("negro pardo"), cloak=False, shoes=True, soot=0.8, beard=True,
                     long_hair=True, skin=skin_m, hair=h_dark, carry_side=-1, no_basket=True,
                     props=["apron", "hammer"]),
        fiesta=dict(pose="stand", tunic=col("pardo oscuro"), shoes=True, soot=0.35, beard=True, long_hair=True,
                    skin=skin_m, hair=h_dark, cloak={"colour": col("negro de roble"), "bottom": 0.32}, brooch=1,
                    brooch_col=BRONZE)))
    t.append(dict(
        label="Curandera|55 años", sex="F", age=55, seed=108,
        trabajo=dict(pose="carry", tunic=col("rosado apagado gastado"), band=col("pardo"), shoes=True, long_hair=True,
                     skin=skin_m, hair=h_mid, carry_side=1, no_basket=True,
                     cloak={"colour": col("pardo oscuro"), "bottom": 0.20}, brooch=1, brooch_col=BONE,
                     props=["bag", "herbs"]),
        fiesta=dict(pose="stand", tunic=col("rosado apagado"), band=col("teja"), shoes=True, long_hair=True,
                    skin=skin_m, hair=h_mid, cloak={"colour": col("pardo rojizo"), "bottom": 0.12}, brooch=1,
                    brooch_col=BRONZE, props=["beads"])))
    t.append(dict(
        label="Cabeza de casa|45 años", sex="M", age=45, seed=109,
        trabajo=dict(pose="stand", tunic=col("gris"), cloak=False, shoes=True, beard=True, long_hair=True, mud=0.3,
                     skin=skin_m, hair=h_mid, props=["goad"]),
        fiesta=dict(pose="stand", tunic=col("pardo oscuro"), shoes=True, beard=True, long_hair=True, skin=skin_m,
                    hair=h_mid, cloak={"colour": col("negro pardo"), "bottom": 0.20, "edge": col("teja")},
                    brooch=1.6, brooch_col=BRONZE, props=["armring", "glass_bead"])))
    t.append(dict(
        label="Joven armado|18 años", sex="M", age=18, seed=110,
        trabajo=dict(pose="stand", tunic=col("pardo"), cloak=False, shoes=False, beard=False, long_hair=True,
                     mud=0.4, skin=skin_m, hair=h_dark, props=["goad"]),
        fiesta=dict(pose="stand", tunic=col("gris"), hem=0.33, cloak=False, shoes=True, beard=False, long_hair=True,
                    skin=skin_m, hair=h_dark, props=[("headband", col("pardo rojizo")), "caetra", "dagger",
                                                     "javelins"])))
    t.append(dict(
        label="Forastero|con sal", sex="M", age=32, seed=111,
        trabajo=dict(pose="stand", tunic=col("pardo"), shoes=True, wraps=True, wrap_col=col("pardo"), beard=True, long_hair=True, mud=0.4,
                     skin=skin_d, hair=h_black, cloak={"colour": col("gris"), "bottom": 0.28,
                                                       "edge": col("pardo oscuro")},
                     brooch=1, brooch_col=col("bronce con pátina"), props=["back_basket", "staff"]),
        fiesta=dict(pose="stand", tunic=col("pardo"), shoes=True, wraps=True, wrap_col=col("pardo"), beard=True, long_hair=True,
                    skin=skin_d, hair=h_black, cloak={"colour": col("gris"), "bottom": 0.28,
                                                      "edge": col("pardo oscuro")},
                    brooch=1, brooch_col=col("bronce con pátina"), props=["glass_beads"])))
    return t


SPACING = 0.86


def render(args):
    import bpy
    import numpy as np

    import build
    import creatures

    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    rx, ry = map(int, args.res.split("x"))
    sc.render.resolution_x, sc.render.resolution_y = rx, ry
    sc.view_settings.view_transform = "AgX"
    try:
        sc.view_settings.look = "AgX - Base Contrast"
    except TypeError:
        pass
    sc.render.filepath = args.out
    sc.view_settings.exposure = args.exposure

    metal = build.mat_vertex_color("metal", 0.4)
    metal.node_tree.nodes["Principled BSDF"].inputs["Metallic"].default_value = 0.7
    mats = [build.mat_vertex_color("skin", 0.55, sss=0.15), build.mat_vertex_color("cloth", 0.95),
            build.mat_vertex_color("hair", 0.55), metal]
    ground = build.mat_simple("ground", (0.085, 0.072, 0.050), 1.0)
    gv = np.array([[-40, -40, 0], [40, -40, 0], [40, 40, 0], [-40, 40, 0]], float)
    build.new_mesh_object("ground", gv, [[0, 1, 2, 3]], mats=[ground])

    types = _types()
    n = len(types)
    for k, ty in enumerate(types):
        o = dict(ty[args.mode])
        pose = o.pop("pose")
        o.setdefault("band", tuple(np.asarray(o["tunic"]) * 0.85))  # no contrasting hem unless asked
        v, f, mi, colours = creatures.person(ty["seed"], ty["sex"], ty["age"], pose, outfit=o)
        ob = build.new_mesh_object(f"p{k}", v, f, mats=mats, mat_idx=mi, colors=colours)
        ob.location = (0.0, (k - (n - 1) / 2) * SPACING, 0.0)
        ob.rotation_euler = (0, 0, math.radians(18))  # three-quarter view, turned to the camera's left

    build.setup_world(args.sun_el, args.sun_az, 0.0)
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = SPACING * n + 0.3
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    tilt = math.radians(9)  # looking slightly down, so the ground shows behind the figures
    co.location = (20.0 * math.cos(tilt), 0.0, 1.12 + 20.0 * math.sin(tilt))
    build.look_at(co, (0.0, 0.0, 1.12))
    bpy.ops.render.render(write_still=True)


def compose(args):
    from PIL import Image, ImageDraw, ImageFont

    types = _types()
    n = len(types)
    a, b = (Image.open(p).convert("RGB") for p in args.compose)
    W, h = a.size
    serif_b = "/usr/share/fonts/truetype/crosextra/Caladea-Bold.ttf"
    serif_i = "/usr/share/fonts/truetype/crosextra/Caladea-Italic.ttf"
    sans = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
    sans_sb = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"

    def f(path, size):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            return ImageFont.load_default()

    s = W / 2400
    top, band, lab, foot = int(150 * s), int(54 * s), int(90 * s), int(210 * s)
    H = top + 2 * (band + h + lab) + foot
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((int(40 * s), int(28 * s)), "Gente de Castrolandín hacia el 300 a. C. · tipos de persona",
           font=f(serif_b, int(56 * s)), fill=(236, 228, 214))
    d.text((int(40 * s), int(96 * s)),
           "Año 1 de la partida: lana basta, bronce y hueso; ni oro, ni torques, ni lino. Biblia visual, sección 2.",
           font=f(serif_i, int(32 * s)), fill=(196, 186, 168))
    y = top
    scale = W / (SPACING * n + 0.3)
    for title, img in (("En el trabajo", a), ("En la fiesta", b)):
        d.rectangle([0, y, W, y + band], fill=(44, 38, 32))
        d.text((int(40 * s), y + int(10 * s)), title, font=f(sans_sb, int(30 * s)), fill=(236, 228, 214))
        y += band
        out.paste(img, (0, y))
        y += h
        for k, ty in enumerate(types):
            cx = W / 2 + (k - (n - 1) / 2) * SPACING * scale
            name, *subs = ty["label"].split("|")
            lines = [(f"{k + 1}. {name}", f(sans_sb, int(22 * s)), (226, 216, 198))]
            lines += [(sub, f(sans, int(19 * s)), (170, 160, 144)) for sub in subs]
            for j, (text, fn, fill) in enumerate(lines):
                tw = d.textlength(text, font=fn)
                d.text((cx - tw / 2, y + int((8 + 27 * j) * s)), text, font=fn, fill=fill)
        y += lab
    notes = [
        "RECONSTRUCCIÓN. No se conserva ningún tejido castreño. Sayo oscuro de los hombres y vestido de color de las mujeres: Estrabón",
        "III 3, 7 (escribe hacia el cambio de era, sobre los pueblos del norte en general); el manto largo de las mujeres es reconstrucción.",
        "Cortes, tintes, calzado, barbas, peinados y útiles: reconstrucción por analogía (Hallstatt, Huldremose, Tollund, Dürrnberg) en",
        "indumentaria-y-aspecto.md.",
        "Figuras de estudio para silueta y color, no modelos finales: los del juego serán MetaHuman con ropa simulada en Unreal.",
    ]
    yy = y + int(22 * s)
    for line in notes:
        d.text((int(40 * s), yy), line, font=f(sans, int(24 * s)), fill=(190, 180, 162))
        yy += int(34 * s)
    out.save(args.out, quality=90)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--mode", choices=["trabajo", "fiesta"], default="trabajo")
    ap.add_argument("--res", default="2400x720")
    ap.add_argument("--sun-el", type=float, default=30.0)
    ap.add_argument("--sun-az", type=float, default=120.0)
    ap.add_argument("--exposure", type=float, default=-0.7)
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--compose", nargs=2)
    args = ap.parse_args(argv)
    if args.compose:
        compose(args)
    else:
        render(args)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
