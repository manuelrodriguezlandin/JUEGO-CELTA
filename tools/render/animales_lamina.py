"""Check sheet of the game livestock (tools/render/animales_juego.py): the five meshes at the same scale next to
a person of 1.60 m, and frames of every animation of the four skeletons, posed by the same skeleton and skin
that go into the FBX (Blender's armature deformation). Writes docs/capturas/render/animales-juego.jpg.

  python tools/render/animales_juego.py --lamina [--samples 24] [--threads 4]
"""
from __future__ import annotations

import math
import os

import numpy as np

import animales_juego as aj

FRAMES = [("estar", "Estar", 0.0), ("andar 1/4", "Andar", 0.0), ("andar 3/4", "Andar", 0.5),
          ("pastar", "PASTAR", 0.3), ("tumbarse, mitad", "Tumbarse", 0.45), ("tumbado", "Tumbado", 0.0),
          ("levantarse, mitad", "Levantarse", 0.5)]
LINEUP = [("SK_Vaca", 3, "Vaca", "1,08 m a la cruz|alzada: dato de hueso"),
          ("SK_Oveja", 0, "Oveja", "0,50 m, mocha|dato de hueso"),
          ("SK_Oveja", 4, "Oveja", "otra capa|(colores mezclados)"),
          ("SK_Carnero", 1, "Carnero", "cuernos enroscados|reconstrucción"),
          ("SK_Cabra", 1, "Cabra", "0,64 m|un hueso, castro romanizado"),
          ("SK_Cerdo", 0, "Cerdo", "0,58 m, como un jabalí|reconstrucción")]


def setup(args, res):
    import bpy
    sc = aj.scene_cm()
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = args.threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = -0.6
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.32, 0.34, 0.37, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.55
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy = 3.2
    sun.angle = math.radians(3)
    so = bpy.data.objects.new("sun", sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(50), 0, math.radians(-35))
    me = bpy.data.meshes.new("ground")
    me.from_pydata([(-5000, -5000, 0), (5000, -5000, 0), (5000, 5000, 0), (-5000, 5000, 0)], [], [(0, 1, 2, 3)])
    g = bpy.data.objects.new("ground", me)
    mat = bpy.data.materials.new("ground")
    mat.use_nodes = True
    mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.11, 0.10, 0.08, 1)
    me.materials.append(mat)
    sc.collection.objects.link(g)
    return sc


def animal(name, skel, kw, coat, rig, rest_holder, at, P=None, yaw=0.0):
    """A posed copy: its own armature object (pose) and mesh object (skin)."""
    import bpy
    arm_ob, rest = aj.make_armature(rig, "arm_%s_%d" % (name, len(bpy.data.objects)))
    rest_holder["rest"] = rest
    mats = aj.make_materials(aj.COATS[skel][coat], "_%s%d" % (skel, coat))
    m = aj.build_mesh(skel, 0, kw)[0]
    ob = aj.make_mesh("m_%s" % name, m, rig, mats, arm_ob)
    if P is not None:
        aj.set_pose(arm_ob, aj.basis_of(rig, rest, rig.solve(P)))
    arm_ob.location = (at[0] * 100, at[1] * 100, 0)
    arm_ob.rotation_euler = (0, 0, yaw)
    return arm_ob, ob


def camera(sc, loc, target, ortho):
    import bpy
    from mathutils import Vector
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = ortho * 100
    cam.clip_end = 100000
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    co.location = Vector(loc) * 100
    d = Vector(target) * 100 - co.location
    co.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    sc.camera = co


def person(sc, x):
    import bpy
    import creatures
    v, f, mi, col = creatures.person(5, "F", 30, pose="stand")
    v = np.asarray(v, float)
    v *= 1.60 / v[:, 2].max()
    v = v @ np.array([[0, -1, 0], [1, 0, 0], [0, 0, 1]], float)   # turned to face the camera (-Y)
    me = bpy.data.meshes.new("person")
    me.from_pydata([tuple(p * 100 + (x * 100, 0, 0)) for p in v], [], [tuple(q) for q in f])
    ca = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
    ca.data.foreach_set("color", [c for rgb in np.asarray(col) for c in (*rgb[:3], 1.0)])
    mat = bpy.data.materials.new("person")
    mat.use_nodes = True
    nt = mat.node_tree
    at = nt.nodes.new("ShaderNodeAttribute")
    at.attribute_name = "Col"
    nt.links.new(at.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    me.materials.append(mat)
    me.shade_smooth()
    ob = bpy.data.objects.new("person", me)
    sc.collection.objects.link(ob)


def post(sc, x):
    import bpy
    for k, c in enumerate(((0.30, 0.26, 0.20), (0.02, 0.018, 0.016))):
        me = bpy.data.meshes.new("post%d" % k)
        z0 = k * 50
        v = [(x * 100 - 2, -2, z0), (x * 100 + 2, -2, z0), (x * 100 + 2, 2, z0), (x * 100 - 2, 2, z0)]
        v += [(a, b, z0 + 50) for a, b, _ in v]
        me.from_pydata(v, [], [(0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)])
        mat = bpy.data.materials.new("post%d" % k)
        mat.use_nodes = True
        mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*c, 1)
        me.materials.append(mat)
        ob = bpy.data.objects.new("post%d" % k, me)
        sc.collection.objects.link(ob)


def render_lineup(args, path):
    import bpy
    sc = setup(args, (2400, 640))
    holder = {}
    x = -0.2
    centres = []
    post(sc, x - 0.35)
    person(sc, x + 0.05)
    centres.append(("Persona", "1,60 m|(escala)", x + 0.05))
    x += 0.75
    for mesh, coat, label, sub in LINEUP:
        skel, kw = [(s, k) for n, s, k, _sc, _w in aj.MESHES if n == mesh][0]
        rig = aj.rig_of(skel)
        lo = min(p[0] for p in rig.legs["hl"]) - (0.35 if skel == "Vaca" else 0.12)
        hi = rig.points(rig.solve({}))["muzzle"][0] + 0.06
        at = x - lo
        animal(mesh + str(coat), skel, kw, coat, rig, holder, (at, 0.0), P={})
        centres.append((label, sub, at + 0.5 * (lo + hi)))
        x = at + hi + 0.35
    width = x + 0.75
    mid = 0.5 * (width - 1.3)
    tilt = math.radians(5)
    camera(sc, (mid, -30 * math.cos(tilt), 0.78 + 30 * math.sin(tilt)), (mid, 0, 0.78), width + 0.3)
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    ortho = width + 0.3
    return [(lab, sub, (cx - mid) / ortho + 0.5) for lab, sub, cx in centres]


def render_row(args, skel, path, res=(2400, 400)):
    import bpy
    sc = setup(args, res)
    rig = aj.rig_of(skel)
    kw = {}
    length = rig.points(rig.solve({}))["muzzle"][0] - min(p[0] for p in rig.legs["hl"]) + 0.3
    step = length * 1.12
    holder = {}
    names = aj.anim_names(skel)
    coat = {"Vaca": 1, "Oveja": 3, "Cabra": 2, "Cerdo": 1}[skel]
    for k, (_lab, an, t) in enumerate(FRAMES):
        an = names[aj.ANIMS.index(an)]
        frames, _loop, _sp = aj.anim_frames(skel, rig, an)
        P = frames[min(len(frames) - 1, int(round(t * (len(frames) - 1))))]
        animal("%s%d" % (skel, k), skel, kw, coat, rig, holder, (k * step, 0.0), P=P)
    width = step * len(FRAMES)
    cx = 0.5 * (len(FRAMES) - 1) * step + 0.12 * length
    h = rig.W * 0.62
    az = math.radians(-62)
    camera(sc, (cx + 40 * math.cos(az) * 0.35, 40 * math.sin(az), h + 40 * 0.30), (cx, 0, h * 0.75), width * 1.0)
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return step / width


def compose(top, centres, rows, out):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()

    serif_b, serif_i = font("Caladea-Bold", 52), font("Caladea-Italic", 28)
    sans, sans_sb, small = font("Inter-Regular", 22), font("Inter-SemiBold", 22), font("Inter-Regular", 18)
    W = 2400
    imgs = [Image.open(top).convert("RGB")] + [Image.open(p).convert("RGB") for _s, p in rows]
    H = 140 + imgs[0].height + 80 + sum(i.height + 46 for i in imgs[1:]) + 300
    out_img = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out_img)
    d.text((40, 24), "Ganado del castro para el juego · mallas, esqueleto y animaciones propias", font=serif_b,
           fill=(236, 228, 214))
    d.text((40, 88), "Arriba, las cinco mallas a la misma escala junto a una persona de 1,60 m (poste: 1 m). Abajo, "
                     "fotogramas de las seis animaciones de cada especie, cada fila a su escala.", font=serif_i,
           fill=(196, 186, 168))
    y = 140
    out_img.paste(imgs[0], (0, y))
    y += imgs[0].height
    for lab, sub, fx in centres:
        cx = fx * W
        lines = [(lab, sans_sb, (226, 216, 198))] + [(t, small, (170, 160, 144)) for t in sub.split("|")]
        for j, (t, fn, fill) in enumerate(lines):
            tw = d.textlength(t, font=fn)
            d.text((cx - tw / 2, y + 6 + 24 * j), t, font=fn, fill=fill)
    y += 80
    for (skel, _p), img in zip(rows, imgs[1:]):
        names = aj.anim_names(skel)
        d.text((40, y + 10), skel, font=sans_sb, fill=(226, 216, 198))
        for k, (lab, an, _t) in enumerate(FRAMES):
            if an == "PASTAR":
                lab = names[aj.ANIMS.index(an)].lower()
            cx = (k + 0.5) / len(FRAMES) * W
            tw = d.textlength(lab, font=small)
            d.text((cx - tw / 2, y + 14), lab, font=small, fill=(170, 160, 144))
        y += 46
        out_img.paste(img, (0, y))
        y += img.height
    notes = [
        "CONSENSO (dato de hueso, ganado-rebanos-y-manejo.md): alzada de la vaca 101-116 cm (media 108,5) y de la oveja "
        "45-60 cm en castros prerromanos del Noroeste; cabra, 64 cm de un solo animal",
        "de un castro romanizado; ovejas mochas en La Campa Torres (Asturias). Sin cencerros, marcas, crotales ni herraduras "
        "(biblia visual, sección 3.4).",
        "RECONSTRUCCIÓN: la alzada del cerdo (0,58 m; solo hay un peso propuesto, unos 40 kg), las formas, los cuernos y "
        "las capas de todos (pardas y castañas en la vaca; parda, negra, blanca",
        "y gris en la oveja); la persona de 1,60 m (las estaturas de A Lanzada son romanas: 157 y 165 cm). Los andares y "
        "el tumbarse y levantarse siguen al ganado de hoy: la vaca, la oveja",
        "y la cabra doblan primero las manos al tumbarse y se levantan por detrás; el cerdo se levanta por delante, "
        "sentado como un perro. Animaciones en el sitio, sin desplazamiento: el juego mueve el actor.",
    ]
    y += 24
    for line in notes:
        d.text((40, y), line, font=sans, fill=(190, 180, 162))
        y += 34
    out_img = out_img.crop((0, 0, W, y + 20))
    out_img.save(out, quality=88)


def main(args):
    tmp = os.path.join(os.environ.get("LAMINA_TMP", "/tmp"), "animales_lamina")
    os.makedirs(tmp, exist_ok=True)
    top = os.path.join(tmp, "fila.png")
    centres = render_lineup(args, top)
    rows = []
    for skel in aj.SPECIES:
        p = os.path.join(tmp, "fila_%s.png" % skel)
        render_row(args, skel, p)
        rows.append((skel, p))
    os.makedirs(os.path.dirname(aj.SHEET), exist_ok=True)
    compose(top, centres, rows, aj.SHEET)
    print("lámina:", aj.SHEET)
