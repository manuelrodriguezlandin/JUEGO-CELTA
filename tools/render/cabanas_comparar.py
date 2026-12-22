"""Before and after sheet of the hut roofs and walls (second pass, 22-12, decision 0082): one finished dwelling of
4 m close up, and the group of huts of the U1 preview from the management camera (previa_u1.py: about 60 m,
-25 degrees, the same lens, sun and crop of that frame). The "before" is built by cabanas_juego.py as it was in a git
revision and the "after" by the current one; both with the preview stand-in materials of previa_u1.proc_materials
(the library ones go on in Unreal). Writes docs/capturas/render/cabanas-antes-despues.jpg.

  python tools/render/cabanas_comparar.py [--antes a5043d8] [--samples 48] [--threads 4]     # about 4 min
  python tools/render/cabanas_comparar.py --solo cerca --samples 16                           # quick look, close up
"""
from __future__ import annotations

import argparse
import importlib.util
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import previa_u1 as pu  # noqa: E402  (imports bpy and cabanas_juego)
import bpy  # noqa: E402
from bpy_extras.object_utils import world_to_camera_view  # noqa: E402
from mathutils import Vector  # noqa: E402

cj_new = pu.cj
ROOT = cj_new.ROOT
OUT = os.path.join(ROOT, "docs", "capturas", "render", "cabanas-antes-despues.jpg")
TMP = os.environ.get("LAMINA_TMP", "/tmp")
CLOSE = dict(cam=(8.2, -6.6, 3.6), target=(0.0, 0.0, 1.9), lens=38.0)
LAYERS = ("Postes", "Entramado", "Barro", "Cubierta", "Puerta", "Hogar")


def old_module(rev):
    src = subprocess.run(["git", "-C", ROOT, "show", "%s:tools/render/cabanas_juego.py" % rev], check=True,
                         capture_output=True, text=True).stdout
    path = os.path.join(TMP, "cabanas_juego_%s.py" % rev)
    with open(path, "w", encoding="utf-8") as f:
        f.write(src)
    spec = importlib.util.spec_from_file_location("cj_%s" % rev, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def setup(res, samples, threads, exposure):
    sc = cj_new.reset_scene()
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.cycles.max_bounces = 4
    sc.cycles.transparent_max_bounces = 16
    pu.sky_and_sun(sc, exposure)
    return sc


def camera(sc, pos, target, lens):
    cam = bpy.data.cameras.new("cam")
    cam.lens = lens
    cam.clip_end = 5000
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = pos
    co.rotation_euler = (Vector(target) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()
    return co


def close_up(mod, out, args):
    """One finished dwelling of 4 m, LOD0, on a flat bare ground; the door (+X) towards the morning sun."""
    sc = setup((1200, 900), args.samples, args.threads, -1.9)
    built = {p["name"]: ms for p, ms in mod.build_all()}
    mats = mod.materials()
    for layer in LAYERS:
        name = "SM_Vivienda_D4_%s" % layer
        ob = mod.to_blender(name, built[name][0], mats, *([mod.sharp_of(name)] if hasattr(mod, "sharp_of") else []))
        ob.rotation_euler[2] = math.radians(-75)   # the door and a bare post (77 deg) towards the camera
    bpy.ops.mesh.primitive_plane_add(size=200, location=(0, 0, -0.005))
    g = bpy.context.active_object
    gm = bpy.data.materials.new("suelo")
    bs = gm.node_tree.nodes["Principled BSDF"]
    bs.inputs["Base Color"].default_value = (*pu.LAYER_COL["tierra_pisada"], 1)
    bs.inputs["Roughness"].default_value = 1.0
    g.data.materials.append(gm)
    pu.proc_materials()
    camera(sc, CLOSE["cam"], CLOSE["target"], CLOSE["lens"])
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)


def group(mod, out, args):
    """The huts of the U1 preview on the year-1 relief, from its camera, rendered only in the crop round them."""
    sc = setup((2400, 1350), args.samples, args.threads, -1.9)
    pu.cj = mod
    try:
        ground = pu.Ground()
        pu.terrain(ground)
        import json
        meta = json.load(open(os.path.join(pu.BAKE, "terreno.json"), encoding="utf-8"))
        solares = {s["solar"]: (s["punto"][0] / 100, -s["punto"][1] / 100, s["punto"][2] / 100, s["giro_deg"])
                   for s in meta["solares"]}
        pu.huts(ground, solares)
        pu.proc_materials()
    finally:
        pu.cj = cj_new
    tz = ground.z(*pu.TARGET)
    b = math.radians(pu.BEARING)
    hd, vd = pu.DIST * math.cos(math.radians(pu.PITCH)), pu.DIST * math.sin(math.radians(pu.PITCH))
    pos = (pu.TARGET[0] - hd * math.sin(b), pu.TARGET[1] - hd * math.cos(b), tz + vd)
    co = camera(sc, pos, (pu.TARGET[0], pu.TARGET[1], tz), 26.0)
    pts = [solares[s] for s in list(pu.HUTS) + list(pu.SHELTERS)]
    uv = [world_to_camera_view(sc, co, Vector((x + dx, y + dy, z + dz)))
          for x, y, z, _g in pts for dx in (-4, 4) for dy in (-4, 4) for dz in (0, 4.5)]
    x0, x1 = max(0.0, min(p.x for p in uv) - 0.02), min(1.0, max(p.x for p in uv) + 0.02)
    y0, y1 = max(0.0, min(p.y for p in uv) - 0.02), min(1.0, max(p.y for p in uv) + 0.02)
    sc.render.use_border = True
    sc.render.use_crop_to_border = True
    sc.render.border_min_x, sc.render.border_max_x = x0, x1
    sc.render.border_min_y, sc.render.border_max_y = y0, y1
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)


def sheet(paths, out, rev):
    from PIL import Image, ImageDraw, ImageFont

    def font(name, size):
        for p in ("/usr/share/fonts/opentype/inter/%s.otf" % name, "/usr/share/fonts/truetype/crosextra/%s.ttf" % name):
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
        return ImageFont.load_default()
    W = 2400
    half = W // 2 - 6
    rows = []
    for key in ("cerca", "grupo"):
        ims = [Image.open(paths[(key, which)]).convert("RGB") for which in ("antes", "despues")]
        ims = [im.resize((half, int(im.height * half / im.width)), Image.LANCZOS) for im in ims]
        rows.append(ims)
    lines = [
        "Antes (%s): conos lisos con el alero recto y fino, paredes cilíndricas. Después: brezo en 9 hiladas con el labio de cada una, alero de 30-35 cm desflecado," % rev,
        "comba entre los 16 cabrios, remate atado con dos vencejos y penacho; barro desigual, postes que asoman, zócalo oscuro de la lluvia y dintel en la puerta.",
        "Tres variantes por diámetro (otra semilla: alero hundido de un lado, inclinación, hiladas, manchas de brezo nuevo); el juego elige una por cabaña.",
        "VISTA PREVIA EN BLENDER (nube), NO ES UNREAL: materiales de prueba por canal; en el PC se cambian por los de biblioteca.",
        "CONSENSO: casas redondas; hogar dentro de la casa, sin chimenea. RECONSTRUCCIÓN: el humo que sale por la cubierta; la cubierta cónica vegetal (el material,",
        "brezo en el año 1; pendiente de 47°, grosor, hiladas y alero), el remate atado («nido»), el alzado de postes, entramado y barro, el dintel y los solares (los da el núcleo).",
    ]
    label_h, gap = 46, 12
    H = sum(r[0].height for r in rows) + len(rows) * (label_h + gap) + 60 + 40 * len(lines) + 40
    img = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(img)
    y = 0
    titles = {0: "De cerca: la vivienda de 4 m (LOD0)", 1: "El grupo desde la cámara del gestor (unos 60 m, −25°; recorte de la previa)"}
    for k, r in enumerate(rows):
        for c, im in enumerate(r):
            x = c * (half + 12)
            d.text((x + 16, y + 8), ("ANTES · " if c == 0 else "DESPUÉS · ") + titles[k], font=font("Inter-Regular", 26),
                   fill=(236, 228, 214))
            img.paste(im, (x, y + label_h))
        y += r[0].height + label_h + gap
    d.text((40, y + 10), "Castrolandín, año 1 · cubiertas y paredes de las cabañas, antes y después",
           font=font("Caladea-Bold", 40), fill=(236, 228, 214))
    y += 66
    for line in lines:
        d.text((40, y), line, font=font("Inter-Regular", 24), fill=(196, 186, 168))
        y += 40
    img.save(out, quality=90)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--antes", default="a5043d8")
    ap.add_argument("--samples", type=int, default=48)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--solo", choices=("cerca", "grupo"))
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    old = old_module(a.antes)
    paths = {}
    for key, fn in (("cerca", close_up), ("grupo", group)):
        if a.solo and a.solo != key:
            continue
        for which, mod in (("antes", old), ("despues", cj_new)):
            if a.solo and which == "antes":
                continue
            p = os.path.join(TMP, "cab_%s_%s.png" % (key, which))
            fn(mod, p, a)
            paths[(key, which)] = p
            print(key, which, p)
    if not a.solo:
        sheet(paths, a.out, a.antes)
        print("lamina:", a.out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
