"""Portraits (busts) of the people of the menu mock-up and the full figure of «Tú» (maqueta v4,
menus.md §21.3 point 1 and §21.4; P361, P365).

One lighting set-up for every portrait: warm side light (the doorway and the hearth), a weak cool
fill and a warm rim from behind, the background left transparent and then the interior of the
hut (corte-1-entera.jpg) blurred behind them, so every face looks made by the same hand.
People are built by humano.py (MakeHuman base mesh, CC0) and figura.py (everything else, own).
Clothes and looks after docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md; all of it is
a reconstruction, to be reviewed by Iria (0044, consequences).

  /tmp/blendenv/bin/python tools/render/retratos.py --solo comea --res 480x600 --samples 16 --out /tmp/r
  /tmp/blendenv/bin/python tools/render/retratos.py --res 720x900 --samples 64 --out /tmp/r     # all busts
  /tmp/blendenv/bin/python tools/render/retratos.py --figura frente --res 900x1600 --out /tmp/f
  /tmp/blendenv/bin/python tools/render/retratos.py --componer /tmp/r --dest docs/maquetas/menus/retratos
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import numpy as np  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ARGS = None


def lin(h):
    h = h.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


# Palette (tools/render/paleta.py names): wool and skin.
P = {"negro pardo": lin("#2b2420"), "negro de roble": lin("#211f1d"), "pardo oscuro": lin("#4a3628"),
     "pardo": lin("#6b4f37"), "gris": lin("#736e66"), "crudo": lin("#b3a68c"), "teja": lin("#7e4230"),
     "rosado apagado": lin("#977064"), "pardo rojizo": lin("#6c3d28"), "hueso": lin("#cdbf9f"),
     "teja gastado": lin("#93695a"), "teja apagado": lin("#5c3729"), "ocre pardo": lin("#736250"), "pardo rosado": lin("#7b6259")}
SKIN = {"clara": (0.42, 0.27, 0.19), "media": (0.32, 0.19, 0.125), "morena": (0.22, 0.13, 0.085)}  # linear, weathered
# Hair as (melanin, redness) of the Principled hair shader: from black to light brown.
HAIR_RGB = {"negro": (0.012, 0.010, 0.009), "castaño oscuro": (0.022, 0.014, 0.010), "castaño": (0.045, 0.026, 0.016),
            "castaño claro": (0.09, 0.055, 0.03), "rojizo": (0.10, 0.04, 0.02)}
HAIR = {"negro": (0.96, 0.3), "castaño oscuro": (0.9, 0.35), "castaño": (0.82, 0.35),
        "castaño claro": (0.65, 0.4), "rojizo": (0.6, 0.8)}

# The people of the mock-up (semilla 42, día 85; their ages in the year of the foundation).
PEOPLE = {
    "comea": dict(sex="F", age=33, h=1.55, skin="media", hair="castaño oscuro", style="plait", length=0.42, front=True,
                  band=P["teja"], dress=P["teja apagado"], fade=0.12, border=P["pardo oscuro"], pin="neck",
                  face=dict(nose_w=0.4, nose_len=0.7, brow=0.4, cheek=-0.3, jaw_w=0.3, lips=-0.3, chin=0.6, face_len=0.7),
                  lean=0.55, iris=(0.09, 0.05, 0.022),
                  seed=1),
    # Burnus and Boutius must not look alike (Breogán, 17-12): Burnus, 48, the eldest head of house,
    # broad and heavy-boned, greying, with a full beard; Boutius, 30, long and narrow in the face,
    # wiry, black hair worn longer and only a few days' beard.
    "burnus": dict(sex="M", age=48, h=1.64, skin="media", hair="castaño oscuro", grey=0.35, style="loose", length=0.22,
                   beard=0.03, dress=P["pardo oscuro"], cloak=P["negro pardo"], pin="shoulder", fibula=True,
                   face=dict(nose_w=0.9, nose_len=0.3, brow=1.0, jaw_w=1.0, face_len=-0.35, cheek=-0.6, lips=-0.5, chin=-0.3),
                   lean=0.05, iris=(0.06, 0.04, 0.02), seed=2),
    "boutius": dict(sex="M", age=31, h=1.62, skin="clara", hair="negro", style="loose", length=0.30,
                    beard=0.004, dress=P["gris"], cloak=P["negro de roble"], pin="shoulder",
                    face=dict(nose_w=-0.7, nose_len=1.0, jaw_w=-0.6, cheek=0.8, face_len=1.0, chin=0.9, brow=-0.4, lips=0.4),
                    lean=0.85, iris=(0.11, 0.07, 0.03), seed=3),
    "anderca": dict(sex="F", age=27, h=1.53, skin="clara", hair="castaño claro", style="bun", length=0.40,
                    band=P["crudo"], dress=P["ocre pardo"], border=P["pardo oscuro"], pin="neck",
                    face=dict(nose_w=-0.4, nose_len=-0.6, cheek=0.9, jaw_w=-0.3, lips=0.7, chin=-0.5, face_len=-0.8),
                    lean=0.1, iris=(0.12, 0.08, 0.035),
                    seed=4),
    "medama": dict(sex="F", age=8, h=1.24, skin="clara", hair="castaño", style="loose", length=0.16,
                   dress=P["crudo"], face=dict(cheek=0.9, nose_w=-0.5, nose_len=-0.4, lips=0.5, face_len=-0.5, chin=-0.3),
                   iris=(0.12, 0.08, 0.035), seed=5),
    "andergus": dict(sex="M", age=12, h=1.42, skin="media", hair="castaño oscuro", style="loose", length=0.12,
                     dress=P["pardo"], messy=True,
                     face=dict(nose_len=0.8, nose_w=0.2, jaw_w=0.5, cheek=-0.4, brow=0.4, face_len=0.7, chin=0.3),
                     lean=0.6, iris=(0.09, 0.05, 0.022), seed=6),
    "alluquius": dict(sex="M", age=8, h=1.24, skin="media", hair="castaño oscuro", style="loose", length=0.11,
                      dress=P["crudo"], messy=True,
                      face=dict(nose_w=0.7, nose_len=-0.3, cheek=0.4, jaw_w=0.6, lips=-0.5, chin=-0.6, face_len=-0.3),
                      iris=(0.07, 0.045, 0.02), seed=7),
    "deocena": dict(sex="F", age=27, h=1.57, skin="morena", hair="negro", style="plait", length=0.45,
                    band=P["pardo rojizo"], dress=P["pardo rosado"], fade=0.3, border=P["pardo rojizo"],
                    pin="neck", face=dict(nose_w=0.4, nose_len=0.4, cheek=0.7, jaw_w=0.2, lips=0.4),
                    iris=(0.06, 0.04, 0.02), seed=8),
}


def setup(res, samples, threads):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 8
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 3
    sc.cycles.transmission_bounces = 4
    sc.cycles.transparent_max_bounces = 16
    if threads:
        sc.render.threads_mode = "FIXED"
        sc.render.threads = threads
    rx, ry = map(int, res.split("x"))
    sc.render.resolution_x, sc.render.resolution_y = rx, ry
    sc.render.film_transparent = True
    sc.view_settings.view_transform = "AgX"
    try:
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    w = bpy.data.worlds.new("w")
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs["Color"].default_value = (0.020, 0.016, 0.012, 1)
    w.node_tree.nodes["Background"].inputs["Strength"].default_value = 1.0
    sc.world = w
    return sc


def area_light(name, pos, target, size, colour, power):
    import bpy
    import mathutils
    ld = bpy.data.lights.new(name, "AREA")
    ld.shape = "DISK"
    ld.size = size
    ld.color = colour
    ld.energy = power
    ob = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = pos
    d = mathutils.Vector(target) - mathutils.Vector(pos)
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return ob


def camera(pos, target, lens, dof=None):
    import bpy
    import mathutils
    cd = bpy.data.cameras.new("cam")
    cd.lens = lens
    cd.sensor_width = 36
    if dof:
        cd.dof.use_dof = True
        cd.dof.focus_distance = float(np.linalg.norm(np.subtract(target, pos)))
        cd.dof.aperture_fstop = dof
    ob = bpy.data.objects.new("cam", cd)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = pos
    d = mathutils.Vector(target) - mathutils.Vector(pos)
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.camera = ob
    return ob


def person(p, rng, spec=None, pre=None, bust=False, look_at=None, extra=None):
    """Build one person in the scene. Returns the Figure."""
    import figura
    face = p.get("face")
    # Weathered: work and sun make an adult face look older than in a modern population.
    look_age = p["age"] + (6 if p["age"] >= 25 else 0)
    fig = figura.Figure(p["sex"], look_age, p["h"], face=face, spec=spec, lean=p.get("lean", 0.35), pre=pre)
    fig.age = p["age"]
    adult = p["age"] >= 15
    hc = HAIR[p["hair"]]
    tone = np.asarray(SKIN[p["skin"]])
    figura.body_object(fig, tone, flush=1.0 if p["sex"] == "F" or not adult else 0.8,
                       sun=0.6 if adult else 0.3, dirt=p.get("dirt", 0.3), hair_rgb=HAIR_RGB[p["hair"]])
    if look_at is None:
        look_at = fig.lm["eye"] + np.array([0, -1.0, 0])
    figura.eyes(fig, look_at, p.get("iris", (0.1, 0.055, 0.025)))
    hc = HAIR[p["hair"]]
    grey = p.get("grey", 0.0)
    figura.lashes(fig, (0.03, 0.022, 0.016))
    if not getattr(ARGS, "no_hair", False):
        figura.hair(fig, p["style"], rng, n=(24000 if bust else 16000) * (1 if p["style"] == "loose" else 3) // 2, colour=hc, grey=grey, length=p["length"],
                    band=p.get("band"), front=p.get("front", False), messy=p.get("messy", False))
    if p.get("forehead_band"):
        figura.band_round_head(fig, p["band"])
    figura.brows(fig, hc, rng, density=1.0 if adult else 0.7, grey=grey * 0.5)
    if p.get("beard"):
        figura.beard(fig, hc, rng, length=p["beard"], n=6000 if p["beard"] > 0.01 else 4500, grey=grey)
    return fig


def dress_person(fig, p, rng, full=False):
    import figura
    adult = p["age"] >= 15
    male = p["sex"] == "M"
    belt_z = fig.joint("spine04____head")[2] if "spine04____head" in __import__("humano").base()["joints"] else None
    figura.garment(fig, "dress", p["dress"], rng, sleeve=0.55 if male else 0.40, neck_drop=0.25 if male else 0.32,
                   skirt=full, border=p.get("border") if full else None, belt_z=belt_z, thickness=0.003,
                   fade=p.get("fade", 0.0), blouse_depth=0.006 if p.get("cloak") is not None else 0.016)
    if p.get("cloak") is not None:
        neck = fig.joint("neck01____head")
        figura.drape(fig, "cloak", p["cloak"], rng, neck[2] - 0.005, neck[2] - (0.85 if full else 0.45),
                     gap_deg=110, gap_centre_deg=-30, offset=0.022)   # clear of the tunic (it showed through)
    return fig


def _pin_line(fig, where, length):
    """Two ends of a pin or brooch on the outermost layer: at the neck opening of a dress or on
    the right shoulder, over the cloak. Returns (points, normals) laid on the cloth."""
    import figura
    neck = fig.joint("neck01____head")
    if where == "neck":
        # closing the slit of the neck opening, just under the neckline (Iria, 16-12): short and
        # almost level, through both edges, not lying across the chest
        c = neck + np.array([0.004, -0.072, -0.045])
        d = np.array([0.95, -0.05, -0.18])
        length = min(length, 0.08)
    else:
        sh = fig.joint("upperarm01.R____head")
        # where the two edges of the cloak meet over the right shoulder
        c = 0.3 * neck + 0.7 * sh + np.array([0.0, -0.07, 0.0])
        d = np.array([0.55, -0.05, -0.8])
    d /= np.linalg.norm(d)
    a, b = c - d * length * 0.45, c + d * length * 0.55
    return figura.lay_on(fig, [a, b], off=0.0025, n=12, smooth=1, level=(where == "neck"))


def bone_pin(fig, where, length=0.10):
    """A bone pin (alfiler de hueso), 8-12 cm (Iria, 16-12, point 4): at the neck opening of a
    dress or on the right shoulder holding the cloak (no metal in year 1). The shaft goes in and
    out of the cloth: the head and the point show, the middle is under it."""
    import bpy
    import creatures
    import figura
    Q, N = _pin_line(fig, where, length)
    sink = np.array([0.0, 0.0, 0.0018, 0.0022, -0.0035, -0.0045, -0.0045, -0.0035, 0.0022, 0.0022, 0.0018, 0.0])
    Q = Q + N * sink[:, None]
    buf = creatures.Buf()
    bone = np.array(P["hueso"]) * 0.8
    r = np.linspace(0.0026, 0.0009, len(Q))
    creatures.loft(buf, Q, r, r, 0, bone, sides=8)
    creatures.blob(buf, Q[0] - (Q[1] - Q[0]) * 0.4 + N[0] * 0.001, (0.0055, 0.0055, 0.006), 0, bone * 0.95, lat=5, lon=8)
    m = bpy.data.materials.new("bone")
    m.use_nodes = True
    bs = m.node_tree.nodes["Principled BSDF"]
    bs.inputs["Base Color"].default_value = (*bone, 1)
    bs.inputs["Roughness"].default_value = 0.45
    bs.inputs["Subsurface Weight"].default_value = 0.2
    v, f, _m, col = buf.arrays()
    return figura.mesh_object("pin", v, f, m, None, subsurf=1)


def bronze_fibula(fig, where="shoulder", length=0.058):
    """A plain bow-and-spring bronze brooch (fíbula de arco y resorte, no particular type;
    indumentaria-y-aspecto.md, fíbulas, for the 300 BC), worn only by Burnus, the eldest head of
    a house: the spring coil at one end, a thin bow standing off the cloth, the catch plate at the
    other end, the pin under the cloth between them. Dull bronze with a brown patina."""
    import bpy
    import creatures
    import figura
    Q, N = _pin_line(fig, where, length)
    a, b = Q[0], Q[-1]
    n = N[len(N) // 2]
    x = (b - a) / np.linalg.norm(b - a)
    n = n - x * np.dot(n, x)
    n /= np.linalg.norm(n)
    y = np.cross(n, x)
    buf = creatures.Buf()
    col = (1, 1, 1)
    # spring: a coil of 6 turns round an axis across the brooch, at the head end
    coil = []
    turns, rc, w = 6, 0.0042, 0.012
    for k in range(turns * 12 + 1):
        t = k / 12.0 * 2 * math.pi
        coil.append(a + n * (0.0045 + rc * math.sin(t)) + x * rc * math.cos(t) + y * (-w / 2 + w * k / (turns * 12)))
    creatures.loft(buf, coil, np.full(len(coil), 0.0011), np.full(len(coil), 0.0011), 0, col, sides=6)
    # bow: from the top of the spring in an arch to the foot, thickest at the top
    bow = []
    for t in np.linspace(0, 1, 16):
        h = 0.0045 + rc + 0.013 * math.sin(math.pi * min(1.0, t * 1.15)) ** 0.8
        bow.append(a + x * (length * t) + n * max(h, 0.003))
    rb = 0.0022 + 0.0018 * np.sin(np.linspace(0.2, math.pi - 0.4, 16))
    creatures.loft(buf, bow, rb, rb * 0.8, 0, col, sides=8)
    # foot with the catch plate (a small folded plate)
    foot = b + n * 0.003
    creatures.loft(buf, [foot - x * 0.007, foot, foot + x * 0.003], np.full(3, 0.0032), np.full(3, 0.0009), 0, col,
                   sides=8, ref=tuple(n))
    creatures.blob(buf, b + x * 0.004 + n * 0.0045, (0.0022, 0.0022, 0.0022), 0, col, lat=5, lon=8)
    # the pin, seen only where it leaves the spring and where it enters the catch
    creatures.loft(buf, [a + n * 0.0008, a + x * 0.012 - n * 0.002], np.full(2, 0.0008), np.full(2, 0.0008), 0, col,
                   sides=6)
    creatures.loft(buf, [b - x * 0.010 - n * 0.002, b + n * 0.002], np.full(2, 0.0008), np.full(2, 0.0008), 0, col,
                   sides=6)
    m = bpy.data.materials.new("bronze")
    m.use_nodes = True
    bs = m.node_tree.nodes["Principled BSDF"]
    bs.inputs["Base Color"].default_value = (0.32, 0.20, 0.09, 1)
    bs.inputs["Metallic"].default_value = 0.85
    bs.inputs["Roughness"].default_value = 0.42
    v, f, _m, _c = buf.arrays()
    return figura.mesh_object("fibula", v, f, m, None, subsurf=1)


def fasten(fig, p):
    """The pin or brooch of person p (after the clothes, so it lies on the outermost layer)."""
    if p.get("fibula"):
        bronze_fibula(fig, p["pin"])
    elif p.get("pin"):
        bone_pin(fig, p["pin"])


def bust_scene(name, args):
    p = PEOPLE[name]
    rng = np.random.default_rng(p["seed"])
    sc = setup(args.res, args.samples, args.threads)
    import figura
    fig0 = figura.Figure(p["sex"], p["age"] + (6 if p["age"] >= 25 else 0), p["h"], face=p.get("face"),
                         lean=p.get("lean", 0.35))
    eye = fig0.lm["eye"]
    yaw = math.radians(args.yaw)
    dist = (1.05 if p["age"] >= 15 else 0.85) * args.zoom
    cam_pos = eye + np.array([math.sin(yaw) * dist, -math.cos(yaw) * dist, 0.03])
    tgt = eye + np.array([0, 0, (-0.075 if p["age"] >= 15 else -0.06) * min(1.0, args.zoom * 1.6)])
    del fig0
    fig = person(p, rng, bust=True, look_at=cam_pos)
    dress_person(fig, p, rng, full=False)
    fasten(fig, p)
    camera(cam_pos, tgt, 85, dof=None)
    head = fig.lm["eye"]
    # Key: warm, from the figure's left and a little above (doorway and hearth); fill: cool and
    # weak from the camera side; rim: warm from behind on the other side.
    area_light("key", head + np.array([1.1, -0.9, 0.5]), head, 0.9, (1.0, 0.84, 0.68), 42)
    area_light("fill", head + np.array([-0.9, -1.2, 0.1]), head, 1.4, (0.75, 0.82, 1.0), 8)
    area_light("rim", head + np.array([-0.7, 0.9, 0.35]), head, 0.6, (1.0, 0.62, 0.32), 45)
    sc.render.filepath = os.path.join(args.out, f"{name}.png")
    t0 = time.time()
    import bpy
    bpy.ops.render.render(write_still=True)
    print(name, "render s", round(time.time() - t0, 1))


def compose(src, dest, bg, size=(720, 900)):
    """Put each transparent bust over the blurred hut interior and grade it warm."""
    from PIL import Image, ImageFilter, ImageEnhance
    os.makedirs(dest, exist_ok=True)
    back = Image.open(bg).convert("RGB")
    W, H = back.size
    for fn in sorted(os.listdir(src)):
        if not fn.endswith(".png") or fn.startswith("_") or fn.startswith("tu-"):
            continue
        fg = Image.open(os.path.join(src, fn)).convert("RGBA")
        w, h = fg.size
        # crop of the interior: the hearth side, scaled to the portrait, very blurred and darker
        cw = int(H * w / h)
        x0 = int(W * 0.30)
        crop = back.crop((x0, 0, x0 + cw, H)).resize((w, h), Image.LANCZOS)
        crop = crop.filter(ImageFilter.GaussianBlur(radius=w / 28))
        crop = ImageEnhance.Brightness(crop).enhance(0.55)
        out = crop.copy()
        out.paste(fg, (0, 0), fg)
        # vignette
        vg = Image.new("L", (w, h), 0)
        import PIL.ImageDraw as D
        d = D.Draw(vg)
        d.ellipse((-w * 0.25, -h * 0.15, w * 1.25, h * 1.2), fill=255)
        vg = vg.filter(ImageFilter.GaussianBlur(w / 6))
        dark = ImageEnhance.Brightness(out).enhance(0.55)
        out = Image.composite(out, dark, vg)
        out = out.resize((w // 2, h // 2), Image.LANCZOS)
        out.save(os.path.join(dest, fn.replace(".png", ".jpg")), quality=88)
        print(os.path.join(dest, fn.replace(".png", ".jpg")))


def compose_figure(src, dest, bg):
    """The «Tú» figure over her surroundings, blurred (P365: «fondo de su casa desenfocado»)."""
    from PIL import Image, ImageFilter, ImageEnhance
    back = Image.open(bg).convert("RGB")
    W, H = back.size
    for view in ("frente", "espalda", "ligera"):
        path = os.path.join(src, f"tu-{view}.png")
        if not os.path.exists(path):
            continue
        fg = Image.open(path).convert("RGBA")
        w, h = fg.size
        cw = int(H * w / h)
        x0 = int(W * 0.18)
        crop = back.crop((x0, 0, x0 + cw, H)).resize((w, h), Image.LANCZOS).filter(ImageFilter.GaussianBlur(w / 40))
        crop = ImageEnhance.Brightness(crop).enhance(0.75)
        crop.paste(fg, (0, 0), fg)
        # Frame the figure (same box for every view, from the loaded front view), panel aspect 0.61.
        if view == "frente" or not hasattr(compose_figure, "box"):
            bb = fg.getchannel("A").point(lambda a: 255 if a > 60 else 0).getbbox()
            cx, top, bot = (bb[0] + bb[2]) / 2, bb[1], bb[3]
            hh = (bot - top) * 1.10
            ww = hh * 0.614
            compose_figure.box = (int(cx - ww / 2), int(top - (bot - top) * 0.06), int(cx + ww / 2), int(top - (bot - top) * 0.06 + hh))
        if view in ("frente", "espalda"):
            # the figure alone, with transparency, for the visual directions (direcciones.html) and the
            # watercolour of «Tú» (acuarela.py)
            cut = fg.crop(compose_figure.box)
            # drop the shadow catcher (half-transparent ground) below the waist; hair edges stay soft
            a_ = np.asarray(cut.getchannel("A")).astype(float)
            low = np.arange(a_.shape[0])[:, None] > a_.shape[0] * 0.5
            a_ = np.where(low & (a_ < 235), 0.0, a_)
            cut.putalpha(Image.fromarray(a_.astype(np.uint8)))
            cut = cut.resize((540, int(540 / 0.614)), Image.LANCZOS)
            cut.save(os.path.join(dest, "tu-recorte.png" if view == "frente" else "tu-recorte-espalda.png"), optimize=True)
        crop = crop.crop(compose_figure.box)
        crop = crop.resize((510, int(510 / 0.614)), Image.LANCZOS)
        crop.save(os.path.join(dest, f"tu-{view}.jpg"), quality=88)
        print(os.path.join(dest, f"tu-{view}.jpg"))


def vignettes(dest):
    """Miniatures of the hut in three states and the vignettes of two kinds of notice, cut from
    the renders of the mock-up (P363, P366): one image per kind, not per event."""
    from PIL import Image, ImageEnhance, ImageOps
    M = os.path.join(ROOT, "docs", "maquetas", "menus")
    castro = Image.open(os.path.join(M, "castro-ano1.jpg")).convert("RGB")
    persona = Image.open(os.path.join(M, "persona-ano1.jpg")).convert("RGB")
    # mini-medio: the second hut of the year 1 seen close, its wattle wall only half daubed
    cuts = {"mini-acabada": (castro, (455, 355, 695, 535)), "mini-medio": (persona, (800, 300, 1320, 690)),
            "mini-sintecho": (Image.open(os.path.join(M, "corte-2-techo.jpg")).convert("RGB"), (420, 150, 1180, 720)),
            "vin-asamblea": (castro, (680, 320, 900, 540)),
            # where a house without a hut of its own sleeps in the year 1 (the «sin techo» of P91)
            "mini-abrigo": (Image.open(os.path.join(ROOT, "docs", "capturas", "render", "castrolandin-ano1-abrigo.jpg"))
                            .convert("RGB"), (500, 150, 1500, 900)),
            "vin-muerte": (Image.open(os.path.join(ROOT, "docs", "capturas", "render", "castrolandin-ano1-abrigo.jpg")).convert("RGB"),
                           (560, 180, 1460, 860))}
    for name, (img, box) in cuts.items():
        c = img.crop(box)
        if name == "vin-muerte":
            # a shelter at rest, grey and dim: mourning, shown without anything graphic
            c = ImageOps.grayscale(c).convert("RGB")
            c = ImageEnhance.Brightness(c).enhance(0.7)
        size = (192, 144) if name.startswith("mini") else (144, 144)
        c = ImageOps.fit(c, size, Image.LANCZOS)
        c.save(os.path.join(dest, name + ".jpg"), quality=86)
        print(os.path.join(dest, name + ".jpg"))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="/tmp/retratos")
    ap.add_argument("--res", default="720x900")
    ap.add_argument("--samples", type=int, default=64)
    ap.add_argument("--threads", type=int, default=0)
    ap.add_argument("--solo", default="", help="comma-separated names")
    ap.add_argument("--yaw", type=float, default=22.0, help="camera angle from the front, degrees")
    ap.add_argument("--zoom", type=float, default=1.0, help="camera distance factor (checks)")
    ap.add_argument("--no-hair", action="store_true")
    ap.add_argument("--figura", default="", help="frente|espalda|cargada: the «Tú» figure (Comea)")
    ap.add_argument("--componer", default="", help="folder of transparent renders to compose")
    ap.add_argument("--dest", default="")
    ap.add_argument("--fondo", default=os.path.join(ROOT, "docs", "maquetas", "menus", "corte-1-entera.jpg"))
    args = ap.parse_args(argv)
    global ARGS
    ARGS = args
    if args.componer:
        os.makedirs(args.dest, exist_ok=True)
        compose(args.componer, args.dest, args.fondo)
        compose_figure(args.componer, args.dest,
                       os.path.join(ROOT, "docs", "maquetas", "menus", "persona-ano1.jpg"))
        vignettes(args.dest)
        return
    os.makedirs(args.out, exist_ok=True)
    if args.figura:
        import tu_figura
        for v in args.figura.split(","):
            tu_figura.render(v, args)
        return
    names = args.solo.split(",") if args.solo else list(PEOPLE)
    for n in names:
        bust_scene(n, args)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
