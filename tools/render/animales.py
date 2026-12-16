"""Sheet of the livestock of Castrolandín c. 300 BC, side by side at the same scale, after
docs/arte/biblia-visual.md §3.4: small cow, sheep, goat, pig like a wild boar, and a dog.
Only the withers heights of the cow, the sheep and the goat come from bones; the rest is a
reconstruction (see the caption on the sheet).

Usage (Blender as a Python module, see tools/render/README.md):
  python animales.py --out /tmp/animales.png [--res 2400x800] [--samples 32]
  python animales.py --compose /tmp/animales.png --out docs/arte/animales-300ac.jpg   (Pillow only)
"""
import argparse
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# (label, sublabel, builder name, seed, pose, x position in metres)
LINEUP = [
    ("Vaca", "1,08 m a la cruz (1,01-1,16)|dato de hueso", "cow", 31, "up", 0.0),
    ("Vaca paciendo", "otra capa|capa y cuernos: reconstrucción", "cow", 32, "graze", 1.9),
    ("Oveja", "0,50 m (0,45-0,60)|dato de hueso", "sheep", 61, "up", 3.45),
    ("Carnero", "cuernos enroscados|ovejas mochas: dato de|La Campa Torres (Asturias)", "sheep", 60, "up", 4.4),
    ("Cabra", "0,64 m (un hueso,|castro romanizado)", "goat", 70, "up", 5.4),
    ("Cabra", "otra capa; cuernos y|barba: reconstrucción", "goat", 73, "graze", 6.45),
    ("Cerdo", "como un jabalí, unos 40 kg|alzada 0,58 m: reconstrucción", "pig", 81, "up", 7.75),
    ("Perro", "«de talla media»|0,50 m: reconstrucción", "dog", 91, "stand", 9.0),
]
WIDTH_M = 11.2
CENTRE_X = 4.45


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
    sc.view_settings.exposure = args.exposure
    sc.render.filepath = args.out
    hide = build.mat_vertex_color("hide", 0.85)
    ground = build.mat_simple("ground", (0.085, 0.072, 0.050), 1.0)
    gv = np.array([[-40, -40, 0], [40, -40, 0], [40, 40, 0], [-40, 40, 0]], float)
    build.new_mesh_object("ground", gv, [[0, 1, 2, 3]], mats=[ground])
    for k, (_l, _s, kind, seed, pose, x) in enumerate(LINEUP):
        fn = getattr(creatures, kind)
        v, f, mi, colours = fn(seed, pose, coat="aurochs") if kind == "cow" else fn(seed, pose)
        ob = build.new_mesh_object(f"a{k}", v, f, mats=[hide], mat_idx=np.zeros(len(f), int), colors=colours)
        # Side view, head to the right of the picture (the camera looks along +y from -y... see below).
        ob.location = (x - CENTRE_X, 0.0, 0.0)
    # Scale post: 1 m in two halves, light below and dark above.
    for k, c in enumerate(((0.30, 0.26, 0.20), (0.02, 0.018, 0.016))):
        m = build.mat_simple(f"bar{k}", c, 0.9)
        build.new_mesh_object(f"bar{k}", *_box((-CENTRE_X - 0.95, 0.0, k * 0.5), (0.03, 0.03, 0.25)), mats=[m])
    build.setup_world(args.sun_el, args.sun_az, 0.0)
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = WIDTH_M
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    tilt = math.radians(7)
    co.location = (0.0, -20.0 * math.cos(tilt), 0.62 + 20.0 * math.sin(tilt))
    build.look_at(co, (0.0, 0.0, 0.62))
    bpy.ops.render.render(write_still=True)


def _box(c, h):
    import numpy as np
    x, y, z = c
    a, b, d = h
    v = np.array([[x - a, y - b, z], [x + a, y - b, z], [x + a, y + b, z], [x - a, y + b, z],
                  [x - a, y - b, z + 2 * d], [x + a, y - b, z + 2 * d], [x + a, y + b, z + 2 * d],
                  [x - a, y + b, z + 2 * d]], float)
    f = [[0, 1, 2, 3], [4, 7, 6, 5], [0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0]]
    return v, f


def compose(args):
    from PIL import Image, ImageDraw, ImageFont

    img = Image.open(args.compose).convert("RGB")
    W, h = img.size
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
    top, lab, foot = int(150 * s), int(100 * s), int(250 * s)
    out = Image.new("RGB", (W, top + h + lab + foot), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((int(40 * s), int(28 * s)), "Ganado de Castrolandín hacia el 300 a. C. · a la misma escala",
           font=f(serif_b, int(56 * s)), fill=(236, 228, 214))
    d.text((int(40 * s), int(96 * s)),
           "Pequeño, flaco y de capas oscuras: nada de razas modernas. Biblia visual, sección 3.4. Poste de la izquierda: 1 m.",
           font=f(serif_i, int(32 * s)), fill=(196, 186, 168))
    out.paste(img, (0, top))
    y = top + h
    px_per_m = W / WIDTH_M
    for k, (label, sub, *_r, x) in enumerate(LINEUP):
        cx = W / 2 + (x - CENTRE_X) * px_per_m
        lines = [(label, f(sans_sb, int(22 * s)), (226, 216, 198))]
        lines += [(t, f(sans, int(18 * s)), (170, 160, 144)) for t in sub.split("|")]
        for j, (text, fn, fill) in enumerate(lines):
            tw = d.textlength(text, font=fn)
            d.text((cx - tw / 2, y + int((8 + 25 * j) * s)), text, font=fn, fill=fill)
    notes = [
        "Alzadas: vaca y oveja de castros prerromanos del Noroeste; cabra, un solo animal de un castro romanizado (ganado-rebanos-y-manejo.md).",
        "RECONSTRUCCIÓN: capas, cuernos y forma de todos; la alzada del cerdo (solo hay un peso propuesto, unos 40 kg) y la del perro",
        "(«de talla media» en La Campa Torres). Sin herraduras, marcas, crotales ni cencerros. Ni gallinas, gatos, asnos ni ocas.",
        "Figuras de estudio de silueta, tamaño y color, no modelos finales: los del juego se harán en Unreal.",
    ]
    yy = y + lab + int(20 * s)
    for line in notes:
        d.text((int(40 * s), yy), line, font=f(sans, int(24 * s)), fill=(190, 180, 162))
        yy += int(34 * s)
    out.save(args.out, quality=90)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--res", default="2400x480")
    ap.add_argument("--sun-el", type=float, default=36.0)
    ap.add_argument("--sun-az", type=float, default=200.0)
    ap.add_argument("--exposure", type=float, default=-1.2)
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--compose")
    args = ap.parse_args(argv)
    if args.compose:
        compose(args)
    else:
        render(args)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
