"""Short sheet of the second batch of pieces (26-12): javelin, antenna dagger and its sheath, the knife in its sheath
at the belt, the small water jar, the spindle lying on the bench and the beds with the house asleep.

The meshes come from tools/render/herramientas_juego.py and tools/render/interiores_juego.py (run those first to
write the FBX); this only renders: two orthographic panels at scale and two views inside the 5 m hut with the
lights of interiores_juego.render_view. Render of Blender in the cloud, not Unreal: the caption says so.

Needs Blender as a Python module and Pillow. Usage:
  python tools/render/piezas_lamina.py              # docs/capturas/piezas-segunda-tanda.jpg (about 7 min)
  python tools/render/piezas_lamina.py --prueba     # small and at 8 samples (about 1 min)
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
import herramientas_juego as hj  # noqa: E402
import interiores_juego as ij  # noqa: E402

SHEET = os.path.join(cj.ROOT, "docs", "capturas", "piezas-segunda-tanda.jpg")


def built_tools():
    return {p["name"]: [p["build"](lod, np.random.default_rng(cj.seed_of(p["name"]))) for lod in cj.LODS]
            for p in hj.catalogue()}


def sheathed(tools, sheath, weapon):
    """The sheath with the weapon in it, put at its socket (the weapon's pivot on the socket, axes those of it)."""
    m, socks = tools[sheath][0]
    out = cj.Mesh()
    ij.merge(out, m)
    name = "Punal" if "Punal" in sheath else "Cuchillo"
    _n, pos, x, z, _w = next(s for s in socks if s[0] == name)
    x, z = hj.unit(x), hj.unit(z)
    R = np.stack([x, np.cross(z, x), z], axis=1)
    ij.merge(out, tools[weapon][0][0], R, pos)
    return out


def panel(items, width_m, height_m, centre_z, px_w, samples, threads, out, centre_x=0.0):
    """Orthographic panel looking along +Y: items = (label, mesh, centre x, bottom z, rotation XYZ degrees)."""
    import bpy
    from mathutils import Vector
    from bpy_extras.object_utils import world_to_camera_view
    res = (px_w, int(px_w * height_m / width_m))
    sc = hj.scene_base(res, samples, threads)
    mats = cj.materials()
    hj.set_iron_look(mats)
    hj.add_sun(sc, (55, 0, -35), energy=3.2)
    back = hj.flat_mat("fondo", (0.115, 0.10, 0.085))
    hj.plane(sc, "fondo", [(-5, 0.30, -3), (5, 0.30, -3), (5, 0.30, 4), (-5, 0.30, 4)], back)
    marks = []
    for k, (label, m, x, z, rot) in enumerate(items):
        ob = cj.to_blender("pieza%d" % k, m, mats, sharp_deg=50.0)
        hj.place(ob, (0.0, 0.0, 0.0), rot)
        bpy.context.view_layer.update()
        bb = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
        lo = [min(c[i] for c in bb) for i in range(3)]
        hi = [max(c[i] for c in bb) for i in range(3)]
        ob.location = (x - (lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, z - lo[2])
        marks.append((label, Vector((x, 0, z - 0.006)), max(hi[0] - lo[0], hi[2] - lo[2])))
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = width_m
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = Vector((centre_x, -3.0, centre_z))
    co.rotation_euler = (math.radians(90), 0, 0)
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    return [(label, tuple(world_to_camera_view(sc, co, a))[:2], size) for label, a, size in marks]


def inside(view, swap, res, samples, threads, out, fill=None):
    """A view of the 5 m hut by interiores_juego.render_view, with some pieces of the layout swapped; `fill` =
    (position, watts) of a soft area light near the camera, to see the piece (the caption says so)."""
    built = ij.build_all()
    objs = ij.objects_built()
    plain = ij.placements
    smoke = ij.smoke_volume

    def smoke_and_fill(sc, D, state):
        import bpy
        from mathutils import Vector
        smoke(sc, D, state)
        if fill:
            light = bpy.data.lights.new("relleno", "AREA")
            light.energy = fill[1]
            light.size = 0.8
            light.color = (1.0, 0.93, 0.85)
            lo = bpy.data.objects.new("relleno", light)
            lo.location = fill[0]
            lo.rotation_euler = (Vector(view["look"]) - Vector(fill[0])).to_track_quat("-Z", "Y").to_euler()
            sc.collection.objects.link(lo)

    def placements(D):
        rows = []
        for q in plain(D):
            if q["pieza"] in swap:
                if swap[q["pieza"]] is None:
                    continue
                q = dict(q, pieza=swap[q["pieza"]])
            rows.append(q)
        return rows
    ij.placements = placements
    ij.smoke_volume = smoke_and_fill
    try:
        ij.render_view(built, objs, view, view["state"], res, samples, threads, out)
    finally:
        ij.placements = plain
        ij.smoke_volume = smoke


VIEW_NIGHT = dict(name="lechos", state="velada", eye=(0.55, -0.45, 1.45), look=(-1.90, -0.20, 0.12), lens=38,
                  exposure={"velada": 3.0})
VIEW_BENCH = dict(name="huso", state="dia", eye=(-0.55, 1.15, 0.95), look=(-1.20, 2.00, 0.40), lens=34,
                  exposure={"dia": 1.2})
BENCH_FILL = ((-0.35, 0.75, 1.40), 9.0)
NIGHT_FILL = ((-0.80, -0.75, 1.30), 3.0)   # Iria, 26-12: the same beds with fill light, to judge the bodies


def compose(panels, views, out_path, W):
    from PIL import Image, ImageDraw
    s = W / 2000
    pad = int(36 * s)
    ink, soft = (236, 228, 214), (196, 186, 168)
    imgs = [(Image.open(p).convert("RGB"), marks, wm, title, ruler) for p, marks, wm, title, ruler in panels]
    vimgs = [(Image.open(p).convert("RGB"), cap) for p, cap in views]
    vw = (W - 3 * pad) // 2
    vh = vw * 9 // 16
    vrows = (len(vimgs) + 1) // 2
    notes = [
        "CONSENSO: puñal de antenas, lanza o jabalina y caetra son las armas del Hierro II del Noroeste en la iconografía (cronología "
        "DEBATIDA); «varias jabalinas» y el puñal, Estrabón III 3, 6 (de los lusitanos);",
        "dormir en el sayo sobre lechos en el suelo, Estrabón III 3, 7 (de los montañeses del norte, desde Roma); fusayolas en todos los "
        "castros; cerámica a mano, oscura, con incisión.",
        "SIN VERIFICAR (con indicios): el puñal con empuñadura de bronce fundido y hoja de hierro, y la vaina con contera y embocadura "
        "de bronce (Iria, 26-12; Taramundi 24,3 cm por extracto).",
        "RECONSTRUCCIÓN: la forma y las medidas de todas las piezas (el puñal, desde el 26-12 con las medidas de San Cibrao: punal_lamina.py), la madera y el "
        "cuero de las vainas,",
        "el pie de la jabalina sin hierro, el cántaro pequeño para niñas y niños, dónde se deja el huso, quién duerme en cada lecho y la "
        "postura (la cara hacia el sayo, solo asoma el pelo).",
        "Mallas: game/Fuentes/Herramientas y game/Fuentes/Interiores (FBX en cm, LOD0-2, sockets en el manifiesto); "
        "tools/render/herramientas_juego.py, interiores_juego.py y piezas_lamina.py.",
        "Todo hecho aquí; nada sale de otros juegos.",
    ]
    H = int(150 * s) + sum(i.size[1] + int(130 * s) for i, *_r in imgs) + vrows * (vh + int(56 * s)) + int(24 * s) + len(notes) * int(36 * s) + pad
    out = Image.new("RGB", (W, H), (22, 20, 18))
    d = ImageDraw.Draw(out)
    d.text((pad, int(22 * s)), "Segunda tanda de piezas · jabalina, puñal y vainas, cántaro pequeño, huso en el banco, casa dormida",
           font=hj.font("Caladea-Bold", int(44 * s)), fill=ink)
    d.text((pad, int(82 * s)), "Render de Blender en la nube con materiales provisionales por canal: NO es Unreal. Arriba, a escala "
           "con su regla (ortográfica); abajo, dentro de la cabaña de 5 m con las luces de la lámina de interiores.",
           font=hj.font("Caladea-Italic", int(24 * s)), fill=soft)
    y = int(150 * s)
    lab = hj.font("Inter-SemiBold", int(21 * s))
    small = hj.font("Inter-Regular", int(18 * s))
    for img, marks, wm, title, (length, step, every) in imgs:
        d.text((pad, y), title, font=hj.font("Inter-SemiBold", int(23 * s)), fill=(214, 204, 186))
        y += int(44 * s)
        out.paste(img, (0, y))
        iw, ih = img.size
        for k, (label, uv, size) in enumerate(marks):
            text = "%s · %d cm" % (label, round(size * 100))
            px, py = uv[0] * iw, y + (1 - uv[1]) * ih + (int(32 * s) if k % 2 and len(marks) > 3 else 0)
            tw = d.textlength(text, font=lab)
            bx = min(max(px - tw / 2, 10), W - tw - 10)
            d.rectangle((bx - 6, py + 2, bx + tw + 6, py + 2 + int(28 * s)), fill=(22, 20, 18))
            d.text((bx, py + 4), text, font=lab, fill=(232, 222, 204))
        hj.ruler(d, pad, y + ih + int(50 * s), iw / wm, length, step, every, small)
        y += ih + int(86 * s)
    for k, (img, cap) in enumerate(vimgs):
        x = pad + (k % 2) * (vw + pad)
        out.paste(img.resize((vw, vh)), (x, y))
        d.text((x, y + vh + int(6 * s)), cap, font=small, fill=soft)
        if k % 2 or k == len(vimgs) - 1:
            y += vh + int(56 * s)
    for line in notes:
        d.text((pad, y), line, font=hj.font("Inter-Regular", int(19 * s)), fill=(190, 180, 162))
        y += int(36 * s)
    out.save(out_path, quality=88)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--prueba", action="store_true")
    ap.add_argument("--componer", action="store_true", help="only compose again from the renders in --tmp")
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--tmp", default=os.environ.get("LAMINA_TMP", "/tmp/piezas"))
    args = ap.parse_args(argv)
    os.makedirs(args.tmp, exist_ok=True)
    W = 1000 if args.prueba else 2000
    samples = 8 if args.prueba else 28
    p1, p2 = os.path.join(args.tmp, "largas.png"), os.path.join(args.tmp, "cortas.png")
    v1, v2 = os.path.join(args.tmp, "lechos.png"), os.path.join(args.tmp, "huso.png")
    v3 = os.path.join(args.tmp, "lechos_luz.png")
    marks_json = os.path.join(args.tmp, "marcas.json")
    if args.componer:
        with open(marks_json, encoding="utf-8") as f:
            k1, k2 = json.load(f)
    else:
        t = built_tools()
        m0 = lambda n: t[n][0][0]  # noqa: E731
        long_items = [("lanza (la de la guardia, para comparar)", m0("SM_Herr_Lanza"), 0.0, 0.20, (0, 90, 0)),
                      ("jabalina", m0("SM_Herr_Jabalina"), -0.29, 0.05, (0, 90, 0))]
        p1 = os.path.join(args.tmp, "largas.png")
        k1 = panel(long_items, 2.40, 0.38, 0.17, W, samples, args.threads, p1)
        short_items = [("puñal de antenas", m0("SM_Herr_Punal"), -0.62, 0.08, (0, 0, 0)),
                       ("envainado", sheathed(t, "SM_Herr_Punal_Vaina", "SM_Herr_Punal"), -0.48, 0.08, (0, 0, 0)),
                       ("vaina, de canto", m0("SM_Herr_Punal_Vaina"), -0.36, 0.08, (0, 0, 90)),
                       ("cuchillo en su vaina", sheathed(t, "SM_Herr_Cuchillo_Vaina", "SM_Herr_Cuchillo"), -0.25, 0.08,
                        (0, 0, 0)),
                       ("cántaro (9-10 L)", m0("SM_Herr_Cantaro"), -0.03, 0.08, (0, 0, 0)),
                       ("cántaro pequeño (5-6 L)", m0("SM_Herr_Cantaro_Pequeno"), 0.26, 0.08, (0, 0, 0)),
                       ("huso tumbado", m0("SM_Herr_Huso_Tumbado"), 0.57, 0.08, (0, 0, 0))]
        p2 = os.path.join(args.tmp, "cortas.png")
        k2 = panel(short_items, 1.50, 0.50, 0.25, W, samples, args.threads, p2, centre_x=-0.02)
        vres = (640, 360) if args.prueba else (960, 540)
        v1 = os.path.join(args.tmp, "lechos.png")
        inside(VIEW_NIGHT, {"SM_Int_D5_Yacijas": "SM_Int_D5_Yacijas_Durmiendo", "SM_Piel_Lecho": None}, vres,
               max(samples, 16) if args.prueba else 32, args.threads, v1)
        inside(VIEW_NIGHT, {"SM_Int_D5_Yacijas": "SM_Int_D5_Yacijas_Durmiendo", "SM_Piel_Lecho": None}, vres,
               max(samples, 16) if args.prueba else 32, args.threads, v3, fill=NIGHT_FILL)
        v2 = os.path.join(args.tmp, "huso.png")
        inside(VIEW_BENCH, {}, vres, max(samples, 12) if args.prueba else 28, args.threads, v2, fill=BENCH_FILL)
        with open(marks_json, "w", encoding="utf-8") as f:
            json.dump([k1, k2], f)
    compose([(p1, k1, 2.40, "A escala: la jabalina junto a la lanza (regla de 1 m)", (1.0, 0.1, 0.5)),
             (p2, k2, 1.50, "A escala: el puñal y las vainas (al cinto cuelgan con la punta abajo), los dos cántaros y el "
              "huso tumbado (regla de 50 cm)", (0.5, 0.05, 0.1))],
            [(v1, "La casa dormida (SM_Int_D5_Yacijas_Durmiendo), con la luz de la velada, como se verá"),
             (v3, "La misma toma con luz de relleno, que no está en la escena, para juzgar los cuerpos"),
             (v2, "El huso tumbado en el banco, de día, con luz de relleno para ver la pieza")], SHEET, W)
    print("lámina:", SHEET)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
