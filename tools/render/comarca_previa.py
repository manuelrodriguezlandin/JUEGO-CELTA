"""Cloud preview of the Unreal level Primera with the far relief (Blender as a Python module).

Builds the same two meshes Unreal imports (tools/unreal/relieve_castrolandin.py and
relieve_lejano.py), the material of primera_nivel.py (grass on the flat, bare ground on the
slopes; the sea of the far relief, dark water), the sun of the level (pitch -35, yaw -45) and the
camera of the PlayerStart, renders with Cycles and then adds Unreal's ExponentialHeightFog with
the formula of its shader (HeightFogCommon.ush: density and falloff / 1000 per uu, exp2), so the
proposed fog values can be judged before going to the PC. Unreal axes -> Blender: (x, -y, z) / 100.

  /tmp/blendenv/bin/python tools/render/comarca_previa.py --out docs/capturas/render/comarca --res 800x450 --samples 16
  options: --sin-anillo (only the fine relief, the "before"), --vistas inicio,sureste,oeste,cerro
           --relieve ano1 (the year-1 relief of tools/unreal/relieve_ano1.py; file names end in -ano1)
"""
import argparse
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "unreal"))
import relieve_castrolandin as rc  # noqa: E402
import relieve_lejano as rl  # noqa: E402

VIEW_OFFSET_CM = (-15000.0, -15000.0, 4000.0)   # primera_nivel.py (GalSimTestActor::ViewerOffsetCm)
SUN_PITCH, SUN_YAW = -35.0, -45.0                # primera_nivel.py place_lights
# Proposed ExponentialHeightFog (Unreal units): see docs/tareas-pc.md 3.7.
FOG = dict(density=0.004, falloff=0.1, height_cm=15000.0, colour=(0.26, 0.28, 0.27), max_opacity=1.0,
           start_cm=0.0, sun_colour=(0.95, 0.85, 0.70), sun_exponent=8.0, sun_start_cm=200000.0)
# name: (yaw, pitch) in Unreal degrees; None = the PlayerStart of the level.
VIEWS = {"inicio": None, "sureste": (45.0, -6.0), "oeste": (150.0, -2.0), "norte": (-90.0, -2.0)}
# Views from their own place: name -> (camera in Unreal cm from the croa centre, point looked at).
# "cerro": the croa from the north-east, 120 m away and 40 m above the croa, where the defences
# of today (eastern ditch) and the year-1 trench are.
PLACED = {"cerro": ((9000.0, -8000.0, 28500.0), (1500.0, 1000.0, 23600.0))}
# Unreal yaw = compass bearing - 90 (yaw 0 = east, 90 = south).


def set_sun(compass_deg, elevation_deg):
    """Sun at a compass bearing and elevation (preview only; the level keeps its own sun)."""
    global SUN_PITCH, SUN_YAW
    SUN_PITCH, SUN_YAW = -elevation_deg, compass_deg + 90.0   # light travels away from the sun


def croa_edge(relief, lift_cm=40.0):
    """Thin pale line on the edge of the croa (tools/render/planta.py), so the castro can be found."""
    import planta  # noqa: E402 - tools/render
    import geo  # noqa: E402
    pts = [geo.ortho_px_to_local(px, py) for px, py in planta.RING]
    cu = bpy.data.curves.new("borde_croa", "CURVE")
    cu.dimensions = "3D"
    cu.bevel_depth = 0.35
    sp = cu.splines.new("NURBS")
    sp.points.add(len(pts) - 1)
    for k, (x, y) in enumerate(pts):
        z = relief.height_at_cm(x * 100.0, -y * 100.0) + lift_cm
        sp.points[k].co = (x, y, z / 100.0, 1.0)
    sp.use_cyclic_u = True
    sp.order_u = 3
    m = bpy.data.materials.new("borde")
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (0.85, 0.80, 0.55, 1.0)
    cu.materials.append(m)
    ob = bpy.data.objects.new("borde_croa", cu)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def ue_to_bl(p):
    return (p[0] / 100.0, -p[1] / 100.0, p[2] / 100.0)


def mesh_object(name, verts_ue, tris, mat_index=None, materials=()):
    me = bpy.data.meshes.new(name)
    # Unreal x-y counter-clockwise becomes clockwise in Blender (y is mirrored): reverse the order.
    me.from_pydata([ue_to_bl(v) for v in verts_ue], [], [(t[0], t[2], t[1]) for t in tris])
    for m in materials:
        me.materials.append(m)
    if mat_index is not None:
        me.polygons.foreach_set("material_index", mat_index)
    me.shade_smooth()
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def ground_material():
    """M_Relieve of primera_nivel.py: lerp(ground, grass, normal.z ** 6), roughness 0.9."""
    m = bpy.data.materials.new("M_Relieve")
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    pw = nt.nodes.new("ShaderNodeMath")
    pw.operation = "POWER"
    pw.inputs[1].default_value = 6.0
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs["A"].default_value = (0.16, 0.13, 0.09, 1.0)
    mix.inputs["B"].default_value = (0.075, 0.09, 0.035, 1.0)
    nt.links.new(geo.outputs["Normal"], sep.inputs[0])
    nt.links.new(sep.outputs[2], pw.inputs[0])
    nt.links.new(pw.outputs[0], mix.inputs["Factor"])
    nt.links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.9
    return m


def sea_material():
    m = bpy.data.materials.new("M_Mar")
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (0.02, 0.035, 0.045, 1.0)
    bsdf.inputs["Roughness"].default_value = 0.25
    return m


def sun_direction_ue():
    p, y = math.radians(SUN_PITCH), math.radians(SUN_YAW)
    return (math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p))


def setup_world_and_sun():
    sc = bpy.context.scene
    d = Vector(ue_to_bl(tuple(100.0 * c for c in sun_direction_ue()))).normalized()   # light travel, Blender
    to_sun = -d
    w = bpy.data.worlds.new("cielo")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    sky = nt.nodes.new("ShaderNodeTexSky")
    sky.sky_type = "MULTIPLE_SCATTERING"
    sky.sun_elevation = math.asin(to_sun.z)
    sky.sun_rotation = math.atan2(to_sun.x, to_sun.y)      # 0 = towards +Y, 90 deg = towards +X (measured)
    if hasattr(sky, "altitude"):
        sky.altitude = 300.0
    bg = nt.nodes["Background"]
    bg.inputs["Strength"].default_value = 0.06
    nt.links.new(sky.outputs[0], bg.inputs["Color"])
    ld = bpy.data.lights.new("sol", "SUN")
    ld.energy = 2.6
    ld.angle = math.radians(0.53)
    ld.color = (1.0, 0.95, 0.88)
    ob = bpy.data.objects.new("sol", ld)
    sc.collection.objects.link(ob)
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return to_sun


def camera_ue(relief, yaw_pitch, name=None):
    if name in PLACED:
        pos, at = PLACED[name]
        d = [at[k] - pos[k] for k in range(3)]
        yaw = math.degrees(math.atan2(d[1], d[0]))
        pitch = math.degrees(math.atan2(d[2], math.hypot(d[0], d[1])))
        return pos, yaw, pitch
    actor_z = relief.max_height_cm(100.0) + 10.0
    pos = (VIEW_OFFSET_CM[0], VIEW_OFFSET_CM[1], actor_z + VIEW_OFFSET_CM[2])
    if yaw_pitch is None:
        horizontal = math.hypot(VIEW_OFFSET_CM[0], VIEW_OFFSET_CM[1])
        pitch = -math.degrees(math.atan2(VIEW_OFFSET_CM[2], horizontal))
        yaw = math.degrees(math.atan2(-VIEW_OFFSET_CM[1], -VIEW_OFFSET_CM[0]))
    else:
        yaw, pitch = yaw_pitch
    return pos, yaw, pitch


def place_camera(pos_ue, yaw, pitch, aspect):
    sc = bpy.context.scene
    cd = bpy.data.cameras.new("cam")
    cd.sensor_fit = "HORIZONTAL"
    cd.angle = math.radians(90.0)          # Unreal's default horizontal field of view
    cd.clip_start = 0.5
    cd.clip_end = 200000.0
    ob = bpy.data.objects.new("cam", cd)
    sc.collection.objects.link(ob)
    ob.location = ue_to_bl(pos_ue)
    y, p = math.radians(yaw), math.radians(pitch)
    fwd = Vector(ue_to_bl((100 * math.cos(p) * math.cos(y), 100 * math.cos(p) * math.sin(y), 100 * math.sin(p))))
    ob.rotation_euler = fwd.to_track_quat("-Z", "Y").to_euler()
    sc.camera = ob
    return ob, fwd.normalized()


def fog(image, cam, res, to_sun):
    """Unreal ExponentialHeightFog on the rendered image (linear RGB, rows bottom -> top)."""
    sc = bpy.context.scene
    dg = bpy.context.evaluated_depsgraph_get()
    w, h = res
    cd = cam.data
    half = math.tan(cd.angle / 2)
    mw = cam.matrix_world
    origin = mw.translation.copy()
    rot = mw.to_3x3()
    dens = FOG["density"] / 1000.0
    fall = FOG["falloff"] / 1000.0
    cz = origin.z * 100.0
    rterm = dens * 2.0 ** (-fall * (cz - FOG["height_cm"]))
    trans = np.ones(w * h)
    dirs = np.zeros((w * h, 3))
    lengths = np.zeros(w * h)
    for row in range(h):
        for col in range(w):
            x = ((col + 0.5) / w * 2 - 1) * half
            y = ((row + 0.5) / h * 2 - 1) * half * h / w
            d = (rot @ Vector((x, y, -1.0))).normalized()
            hit, loc, *_ = sc.ray_cast(dg, origin, d, distance=150000.0)
            length_cm = ((loc - origin).length if hit else 150000.0) * 100.0
            k = row * w + col
            dirs[k] = tuple(d)
            lengths[k] = length_cm if hit else -1.0
            if length_cm < FOG["start_cm"]:
                continue
            fz = max(-127.0, fall * d.z * length_cm)
            li = (1.0 - 2.0 ** (-fz)) / fz if abs(fz) > 1e-6 else math.log(2) - 0.5 * math.log(2) ** 2 * fz
            trans[k] = max(min(2.0 ** (-rterm * li * length_cm), 1.0), 1.0 - FOG["max_opacity"])
    rgb = image.reshape(-1, 4)[:, :3]
    # Inscattering colour: the sky just above the horizon, as Unreal takes it from the SkyAtmosphere
    # when the fog is set to (the preview has no other way to match the sky's brightness).
    band = (lengths < 0) & (dirs[:, 2] > 0.005) & (dirs[:, 2] < 0.05)
    colour = rgb[band].mean(axis=0) if band.sum() > 20 else np.array(FOG["colour"])
    print("fog colour from the horizon sky (linear): %s" % np.round(colour, 3))
    cosang = np.clip(dirs @ np.array(tuple(to_sun)), 0.0, 1.0)
    glow = np.where(np.abs(lengths) > FOG["sun_start_cm"], cosang ** FOG["sun_exponent"], 0.0)
    fogc = colour[None, :] * (1.0 + glow[:, None] * (np.array(FOG["sun_colour"]) - 0.5))
    out = image.reshape(-1, 4).copy()
    out[:, :3] = rgb * trans[:, None] + fogc * (1.0 - trans[:, None])
    for dist_km in (2, 5, 10, 25, 50):
        near = (lengths > 0) & (np.abs(lengths - dist_km * 1e5) < 0.15 * dist_km * 1e5)
        if near.any():
            print("  fog at ~%d km: %.0f %%" % (dist_km, 100 * (1 - trans[near].mean())))
    return out.ravel()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True, help="path prefix of the JPEGs (one per view)")
    ap.add_argument("--res", default="800x450")
    ap.add_argument("--samples", type=int, default=16)
    ap.add_argument("--vistas", default="inicio,sureste,oeste")
    ap.add_argument("--sin-anillo", action="store_true", help="only the fine relief (as the level is today)")
    ap.add_argument("--sin-niebla", action="store_true")
    ap.add_argument("--relieve", default="actual", choices=("actual",) + rc.VARIANTS)
    ap.add_argument("--sol", help="compass bearing,elevation of the sun in degrees (preview only; default: the level's)")
    ap.add_argument("--exposicion", type=float, default=-1.8)
    ap.add_argument("--borde-croa", action="store_true", help="draw the edge of the croa as a thin pale line")
    args = ap.parse_args()
    w, h = (int(v) for v in args.res.split("x"))

    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    relief = rc.Relief(variant=args.relieve)
    n = relief.n
    verts = [relief.vertex_cm(i, j) for j in range(n) for i in range(n)]
    tris = []
    for j in range(n - 1):
        for i in range(n - 1):
            q = j * n + i
            tris += [(q, q + 1, q + n), (q + 1, q + n + 1, q + n)]
    ground = ground_material()
    mesh_object("SM_Castrolandin", verts, tris, materials=(ground,))
    if not args.sin_anillo:
        ring = rl.Ring(relief=relief)
        idx = [0 if g == rl.GROUP_LAND else 1 for g in ring.groups]
        mesh_object("SM_Comarca", ring.verts, ring.tris, idx, (ground, sea_material()))
        print("ring: %d vertices, %d triangles" % (len(ring.verts), len(ring.tris)))
    if args.sol:
        set_sun(*(float(v) for v in args.sol.split(",")))
    if args.borde_croa:
        croa_edge(relief)
    to_sun = setup_world_and_sun()

    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = args.samples
    sc.cycles.use_denoising = True
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = args.exposicion
    sc.render.image_settings.file_format = "PNG"
    tmp = args.out + "_tmp.png"
    for name in args.vistas.split(","):
        pos, yaw, pitch = camera_ue(relief, VIEWS.get(name), name)
        cam, _ = place_camera(pos, yaw, pitch, w / h)
        sc.render.filepath = tmp
        bpy.ops.render.render(write_still=True)
        img = bpy.data.images.load(tmp)
        img.colorspace_settings.name = "Non-Color"
        px = np.array(img.pixels[:])
        # Back to linear for the fog, then the same display curve again (approximation of AgX: sRGB).
        lin = np.where(px <= 0.04045, px / 12.92, ((px + 0.055) / 1.055) ** 2.4)
        if not args.sin_niebla:
            lin = fog(lin, cam, (w, h), to_sun)
        srgb = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.clip(lin, 0, None) ** (1 / 2.4) - 0.055)
        srgb[3::4] = 1.0
        img.pixels[:] = np.clip(srgb, 0, 1).tolist()
        out = "%s-%s%s%s.jpg" % (args.out, name, "-sin-anillo" if args.sin_anillo else "",
                                 "" if args.relieve == "actual" else "-" + args.relieve)
        img.filepath_raw = out
        img.file_format = "JPEG"
        sc.render.image_settings.file_format = "JPEG"
        img.save(filepath=out)
        bpy.data.images.remove(img)
        bpy.data.objects.remove(cam)
        sc.render.image_settings.file_format = "PNG"
        print("saved", out, "camera", [round(c) for c in pos], "yaw %.1f pitch %.1f" % (yaw, pitch))
    if os.path.exists(tmp):
        os.remove(tmp)


if __name__ == "__main__":
    main()
