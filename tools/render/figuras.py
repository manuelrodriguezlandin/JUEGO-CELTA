"""Close-up sheet of the people, cattle and sheep used in the Castrolandín renders, for review.

Usage: python figuras.py --out figuras.png [--res 1920x1080] [--samples 64] [--old]
--old renders the previous builders (assets.person_old / assets.cow_old) for a before/after.
"""
import argparse
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402

import assets  # noqa: E402
import build  # noqa: E402
import creatures  # noqa: E402

PEOPLE = [("M", 35, "stand"), ("F", 32, "carry"), ("M", 14, "walk"), ("F", 9, "stand"), ("M", 60, "stand"),
          ("F", 58, "walk"), ("M", 24, "carry"), ("F", 22, "stand"), ("M", 6, "walk"), ("F", 40, "stand"),
          ("M", 45, "walk"), ("F", 70, "stand"), ("M", 3, "stand")]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--res", default="1920x1080")
    ap.add_argument("--samples", type=int, default=64)
    ap.add_argument("--old", action="store_true")
    ap.add_argument("--shot", default="people", choices=["people", "cattle", "sheep"])
    args = ap.parse_args(argv)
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
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    sc.render.filepath = args.out

    mats = {"skin": build.mat_vertex_color("skin", 0.55, sss=0.15),
            "cloth": build.mat_vertex_color("cloth", 0.92),
            "hair": build.mat_vertex_color("hair", 0.55),
            "hide": build.mat_vertex_color("hide", 0.8),
            "ground": build.mat_simple("ground", (0.10, 0.12, 0.05), 1.0)}
    if args.old:
        mats["skin"] = build.mat_simple("skin_old", (0.50, 0.34, 0.25), 0.6)
        mats["hair"] = build.mat_simple("hair_old", (0.08, 0.06, 0.04), 0.7)
    gv = np.array([[-30, -30, 0], [30, -30, 0], [30, 30, 0], [-30, 30, 0]], float)
    build.new_mesh_object("ground", gv, [[0, 1, 2, 3]], mats=[mats["ground"]])

    person = assets.person_old if args.old else creatures.person
    cow = assets.cow_old if args.old else creatures.cow
    n = len(PEOPLE)
    for k, (sex, age, pose) in enumerate(PEOPLE):
        v, f, mi, col = (person(40 + k, sex, age) if args.old else person(40 + k, sex, age, pose))
        ob = build.new_mesh_object(f"p{k}", v, f, mats=[mats["skin"], mats["cloth"], mats["hair"]], mat_idx=mi,
                                   colors=col)
        ob.location = (0.0, (k - (n - 1) / 2) * 0.75, 0.0)
        ob.rotation_euler = (0, 0, math.radians(-25 + (k % 3) * 25))
    for k, seed in enumerate(range(30, 34)):
        v, f, mi, col = cow(seed)
        ob = build.new_mesh_object(f"c{k}", v, f, mats=[mats["hide"]], mat_idx=mi, colors=col)
        ob.location = (-3.2, (k - 1.5) * 2.4, 0.0)
        ob.rotation_euler = (0, 0, math.radians(-90 + 20 * (k % 2)))
    if not args.old:
        for k, seed in enumerate(range(60, 66)):
            v, f, mi, col = creatures.sheep(seed)
            ob = build.new_mesh_object(f"s{k}", v, f, mats=[mats["hide"]], mat_idx=mi, colors=col)
            ob.location = (-1.4 - 0.6 * (k % 2), (k - 2.5) * 1.1 + 0.4, 0.0)
            ob.rotation_euler = (0, 0, math.radians(-70 + 35 * (k % 3)))
    build.setup_world(28.0, 210.0, 0.0)
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    if args.shot == "people":
        cam.lens = 40
        co.location = (9.5, -2.2, 1.7)
        build.look_at(co, (-1.0, 0.0, 0.75))
    elif args.shot == "cattle":
        cam.lens = 50
        co.location = (1.8, -5.5, 1.5)
        build.look_at(co, (-3.2, 0.0, 0.55))
    else:
        cam.lens = 45
        co.location = (-1.0, -5.2, 0.9)
        build.look_at(co, (-1.7, -0.5, 0.3))
        for ob in bpy.data.objects:
            if ob.name.startswith("p"):
                ob.hide_render = True
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
