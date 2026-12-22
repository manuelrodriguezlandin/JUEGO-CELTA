"""Before and after sheet of the game livestock (second pass, 21-12): the cow close up and a mixed herd seen from
the management camera at 30 m, the "before" built by animales_juego.py as it was in a git revision and the "after"
by the current one, both posed by their own skeleton and skin and with the LOD their manifest would pick at that
distance. Writes docs/capturas/render/animales-antes-despues.jpg.

  python tools/render/animales_comparar.py [--antes 4825e47] [--samples 32] [--threads 4]
"""
from __future__ import annotations

import argparse
import importlib.util
import math
import os
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import animales_juego as aj  # noqa: E402

ROOT = aj.ROOT
OUT = os.path.join(ROOT, "docs", "capturas", "render", "animales-antes-despues.jpg")
TMP = os.environ.get("LAMINA_TMP", "/tmp")
HERD_DIST = 30.0
HERD_LENS = 35.0      # the game camera: picks the LOD
VIEW_LENS = 90.0      # the sheet shows a crop of that view, so the herd can be seen
# (mesh, coat, animation, time 0-1, x, y, yaw degrees)
HERD = [("SK_Vaca", 1, "Estar", 0.2, -3.0, 0.8, 20), ("SK_Vaca", 3, "PASTAR", 0.4, -0.6, 2.4, 140),
        ("SK_Vaca", 4, "Tumbado", 0.0, -4.2, -2.2, 70),
        ("SK_Oveja", 0, "PASTAR", 0.1, 1.6, 0.4, 200), ("SK_Oveja", 4, "PASTAR", 0.6, 2.3, -0.4, 170),
        ("SK_Oveja", 5, "Estar", 0.3, 1.2, -1.2, 230), ("SK_Oveja", 1, "Andar", 0.3, 2.9, 0.9, 190),
        ("SK_Carnero", 3, "Estar", 0.5, 3.4, -1.5, 160), ("SK_Oveja", 2, "Tumbado", 0.0, 0.6, -2.4, 100),
        ("SK_Cabra", 1, "Estar", 0.1, -1.2, -1.6, 300), ("SK_Cabra", 2, "PASTAR", 0.5, -2.0, -0.6, 250),
        ("SK_Cabra", 0, "Andar", 0.6, -0.4, -2.8, 330),
        ("SK_Cerdo", 0, "PASTAR", 0.2, 4.6, 2.2, 30), ("SK_Cerdo", 1, "Estar", 0.4, 5.3, 1.0, 80),
        ("SK_Cerdo", 3, "Andar", 0.5, 4.2, 3.3, 10)]


def old_module(rev):
    src = subprocess.run(["git", "-C", ROOT, "show", "%s:tools/render/animales_juego.py" % rev], check=True,
                         capture_output=True, text=True).stdout
    path = os.path.join(TMP, "animales_juego_%s.py" % rev)
    with open(path, "w", encoding="utf-8") as f:
        f.write(src)
    spec = importlib.util.spec_from_file_location("aj_%s" % rev, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def lod_at(mod, height_m, dist_m, lens_mm):
    """The LOD a game camera would pick: screen size ~ bounds diameter / view width at that distance."""
    view = 2 * dist_m * math.tan(math.atan(18.0 / lens_mm))
    size = 2 * height_m / view
    for k, s in reversed(list(enumerate(mod.LOD_SCREEN))):
        if size <= s:
            return k
    return 0


def place(mod, tag, mesh, coat, anim, t, at, yaw, lod):
    skel, kw = [(s, k) for n, s, k, _sc, _w in mod.MESHES if n == mesh][0]
    rig = mod.rig_of(skel)
    names = mod.anim_names(skel)
    name = names[mod.ANIMS.index(anim)] if anim in mod.ANIMS else anim
    frames = mod.anim_frames(skel, rig, name)[0]
    P = frames[min(len(frames) - 1, int(round(t * (len(frames) - 1))))]
    arm, rest = mod.make_armature(rig, "arm_%s_%s_%d" % (tag, mesh, int(at[0] * 100 + at[1] * 7)))
    mats = mod.make_materials(mod.COATS[skel][coat], "_%s%s%d" % (tag, skel, coat))
    m = mod.build_mesh(skel, lod, kw)[0]
    ob = mod.make_mesh("m_%s_%s" % (tag, mesh), m, rig, mats, arm)
    mod.set_pose(arm, mod.basis_of(rig, rest, rig.solve(P)))
    arm.location = (at[0] * 100, at[1] * 100, 0)
    arm.rotation_euler = (0, 0, math.radians(yaw))
    return arm, ob


def scene(args, res):
    import bpy
    sc = aj.scene_cm()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = args.threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.5
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.36, 0.40, 0.46, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.7
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.4
    sun.angle = math.radians(3)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(52), 0, math.radians(-40))
    me = bpy.data.meshes.new("ground")
    me.from_pydata([(-6000, -6000, 0), (6000, -6000, 0), (6000, 6000, 0), (-6000, 6000, 0)], [], [(0, 1, 2, 3)])
    mat = bpy.data.materials.new("ground")
    mat.use_nodes = True
    mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.065, 0.075, 0.035, 1)
    mat.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1.0
    me.materials.append(mat)
    sc.collection.objects.link(bpy.data.objects.new("ground", me))
    return sc


def camera(sc, loc, target, lens):
    import bpy
    from mathutils import Vector
    cam = bpy.data.cameras.new("cam")
    cam.lens = lens
    cam.clip_end = 100000
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    co.location = Vector(loc) * 100
    co.rotation_euler = (Vector(target) * 100 - co.location).to_track_quat("-Z", "Y").to_euler()
    sc.camera = co


def render_close(args, mod, tag, path):
    import bpy
    sc = scene(args, (1200, 860))
    place(mod, tag, "SK_Vaca", 1, "Estar", 0.0, (0, 0), 0, 0)
    az = math.radians(-58)
    d = 3.6
    camera(sc, (0.15 + d * math.cos(az), d * math.sin(az), 1.25), (0.05, 0, 0.72), 50)
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)


def render_herd(args, mod, tag, path):
    import bpy
    sc = scene(args, (1200, 680))
    lods = {}
    for mesh, coat, anim, t, x, y, yaw in HERD:
        h = 1.4 if "Vaca" in mesh else 0.8
        lod = lods.setdefault(mesh, lod_at(mod, h, HERD_DIST, HERD_LENS))
        place(mod, tag, mesh, coat, anim, t, (x, y), yaw, lod)
    pitch = math.radians(35)
    camera(sc, (0.6, -HERD_DIST * math.cos(pitch), HERD_DIST * math.sin(pitch)), (0.6, 0.2, 0.3), VIEW_LENS)
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return lods


def tris(mod, lod):
    out = []
    for mesh, skel, kw, _s, _w in mod.MESHES:
        m = mod.build_mesh(skel, lod, kw)[0]
        out.append(sum(len(f) - 2 for f in m.arrays()[1]))
    return out


def compose(cells, lods_old, lods_new, tri_old, tri_new, rev):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()

    imgs = [[Image.open(p).convert("RGB") for p in row] for row in cells]
    W = imgs[0][0].width * 2
    H = 140 + sum(r[0].height + 52 for r in imgs) + 260
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((40, 24), "Ganado para el juego · antes y después de la segunda pasada", font=font("Caladea-Bold", 52),
           fill=(236, 228, 214))
    d.text((40, 88), "Mismas alzadas, cuernos, capas y manera de tumbarse (visto bueno de Iria). Arriba, la vaca de cerca; "
                     "abajo, el rebaño a 30 m con la cámara de gestión (recorte del centro de la vista; el LOD, el de la lente del juego).", font=font("Caladea-Italic", 27), fill=(196, 186, 168))
    lab = font("Inter-SemiBold", 24)
    small = font("Inter-Regular", 21)
    y = 140
    heads = [("Antes (%s), LOD0" % rev, "Después, LOD0"),
             ("Antes, a 30 m (recorte): LOD%d de la vaca, LOD%d del resto" % (lods_old["SK_Vaca"], lods_old["SK_Oveja"]),
              "Después, a 30 m (recorte): LOD%d de la vaca, LOD%d del resto" % (lods_new["SK_Vaca"], lods_new["SK_Oveja"]))]
    for row, (a, b) in zip(imgs, heads):
        d.text((40, y + 12), a, font=lab, fill=(226, 216, 198))
        d.text((row[0].width + 40, y + 12), b, font=lab, fill=(226, 216, 198))
        y += 52
        out.paste(row[0], (0, y))
        out.paste(row[1], (row[0].width, y))
        d.line([(row[0].width, y), (row[0].width, y + row[0].height)], fill=(22, 20, 18), width=6)
        y += row[0].height
    names = [n[3:] for n, *_r in aj.MESHES]
    notes = [
        "Cambios: vientre, costillar y grupa con volumen; cabeza corta y ancha con morro; dos cuernos en lira corta; orejas; "
        "papada; ubre; cola con borla; patas con rodilla, corvejón,",
        "cuartilla y pezuña partida (también el cerdo, delante y detrás); vellón con bulto; cresta del cerdo de jabalí; "
        "sombreado suave; patas recogidas al tumbarse.",
        "Triángulos LOD0 antes → después: " + ", ".join("%s %d → %d" % (n, a, b) for n, a, b in zip(names, tri_old, tri_new))
        + ". Presupuesto nuevo en el manifiesto.",
        "CONSENSO: alzadas de vaca (101-116 cm), oveja (45-60 cm) y cabra (64 cm, un hueso), ovejas mochas. "
        "RECONSTRUCCIÓN: todo lo demás (formas, capas, cuernos, el cerdo, los movimientos).",
    ]
    y += 22
    for line in notes:
        d.text((40, y), line, font=small, fill=(190, 180, 162))
        y += 36
    out.crop((0, 0, W, y + 16)).save(OUT, quality=88)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--antes", default="4825e47")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--threads", type=int, default=4)
    args = ap.parse_args(argv)
    old = old_module(args.antes)
    cells = [[os.path.join(TMP, "cmp_%s.png" % k) for k in ("cerca_antes", "cerca_despues")],
             [os.path.join(TMP, "cmp_%s.png" % k) for k in ("reb_antes", "reb_despues")]]
    render_close(args, old, "o", cells[0][0])
    render_close(args, aj, "n", cells[0][1])
    lo = render_herd(args, old, "o", cells[1][0])
    ln = render_herd(args, aj, "n", cells[1][1])
    compose(cells, lo, ln, tris(old, 0), tris(aj, 0), args.antes)
    print("lámina:", OUT)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
