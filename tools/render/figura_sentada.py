"""Portrait people (retratos.py: same face, hair and clothes as the menu portraits) posed sitting,
crouching or standing at the loom (weave), for scenes such as the hut (cabana_noche.py).

    import figura_sentada as FS
    root = FS.place("burnus", "sit", (x, y, 0), yaw)   # an empty holding all the objects

Poses are humano.pose specs in base-mesh axes (Y up, the person faces +Z, her left is +X). The
figure is scaled from its standing height (a seated mesh is shorter, and to_blender would
otherwise stretch it to the standing height); the lowest point (the feet) stays at Z = 0.
"""
import math

import numpy as np


def _arms(spec, up, low, sides=(1, -1)):
    for s in sides:
        L = "L" if s > 0 else "R"
        spec[f"upperarm01.{L}"] = ("aim", f"lowerarm01.{L}____head", np.array([s * up[0], up[1], up[2]]))
        spec[f"lowerarm01.{L}"] = ("aim", f"wrist.{L}____head", np.array([s * low[0], low[1], low[2]]))


def spec_for(posture):
    spec = {}
    if posture == "sit":
        # On a log or a stone about knee high: thighs level and a little apart, shins down, the
        # back bent forward, forearms on the thighs and the hands open to the fire.
        for s in (1, -1):
            L = "L" if s > 0 else "R"
            spec[f"upperleg01.{L}"] = ("aim", f"lowerleg01.{L}____head", np.array([s * 0.16, -0.06, 1.0]))
            spec[f"lowerleg01.{L}"] = ("aim", f"foot.{L}____head", np.array([s * 0.06, -1.0, 0.12]))
        spec["spine03"] = ("rot", [1, 0, 0], 12)
        spec["spine02"] = ("rot", [1, 0, 0], 8)
        spec["neck01"] = ("rot", [1, 0, 0], -10)
        _arms(spec, (0.18, -0.70, 0.62), (-0.10, -0.25, 1.0))
    elif posture == "crouch":
        # On the heels by the hearth, knees up, leaning in to bank the embers with both hands.
        for s in (1, -1):
            L = "L" if s > 0 else "R"
            spec[f"upperleg01.{L}"] = ("aim", f"lowerleg01.{L}____head", np.array([s * 0.30, 0.40, 1.0]))
            spec[f"lowerleg01.{L}"] = ("aim", f"foot.{L}____head", np.array([s * 0.04, -1.0, -0.55]))
            spec[f"foot.{L}"] = ("rot", [1, 0, 0], -25)
        spec["spine03"] = ("rot", [1, 0, 0], 16)
        spec["spine02"] = ("rot", [1, 0, 0], 12)
        spec["neck01"] = ("rot", [1, 0, 0], -6)
        _arms(spec, (0.20, -0.55, 0.85), (-0.05, -0.55, 1.0))
    elif posture == "weave":
        # Standing at the warp-weighted loom: legs straight, a little lean in, both hands up at the
        # height of the shed (chest to chin), beating the weft up with the sword-beater.
        # (17-12, Iria: she read as standing beside it) The hands meet in front at the fell, a
        # little below the chest, elbows out, on the beater; the head bent to the work.
        spec["spine03"] = ("rot", [1, 0, 0], 8)
        spec["neck01"] = ("rot", [1, 0, 0], 14)
        _arms(spec, (0.30, -0.62, 0.72), (-0.42, 0.08, 0.90))
    else:
        raise ValueError(posture)
    return spec


def build(key, posture, seed=None, full=True, over=None):
    """Build the person at the origin (facing -Y in Blender). Returns the list of new objects."""
    import bpy

    import humano
    import retratos as R
    if R.ARGS is None:
        class _A:
            no_hair = False
        R.ARGS = _A()
    p = dict(R.PEOPLE[key])
    p.update(over or {})                 # per-scene changes (e.g. the clothes), the face stays
    rng = np.random.default_rng(p["seed"] if seed is None else seed)
    spec = spec_for(posture)
    # standing height -> the height of the posed mesh
    f = humano.shape(p["sex"], p["age"] + (6 if p["age"] >= 25 else 0), lean=p.get("lean", 0.35), face=p.get("face"))
    body = humano.group_verts("body")
    rest = np.ptp(f["V"][body, 1])
    posed = np.ptp(humano.pose(f, spec)["V"][body, 1])
    p["h"] = p["h"] * posed / rest
    before = set(bpy.data.objects)
    fig = R.person(p, rng, spec=spec, look_at=None)
    import figura
    male = p["sex"] == "M"
    knee = fig.joint("lowerleg01.L____head")
    belt_z = fig.joint("spine04____head")[2]
    # The man's tunic ends at the knee (it lies on the thighs and stops there); the woman's dress
    # falls over the knees to the ankles. The cloak is short: over the shoulders and the back.
    figura.garment(fig, "dress", p["dress"], rng, sleeve=0.55 if male else 0.40, neck_drop=0.25 if male else 0.32,
                   skirt=True, hem=(knee[2] - 0.06) if male else None, border=p.get("border"), belt_z=belt_z,
                   thickness=0.003, fade=p.get("fade", 0.0), blouse_depth=0.006 if p.get("cloak") is not None else 0.016)
    if p.get("cloak") is not None:
        # The cloak's outline is taken without the arms (reaching forward, they made a slab of
        # it): it lies on the shoulders and the back and the arms come out from under it.
        neck = fig.joint("neck01____head")
        Vr = fig.mh["V_rest"]
        sh = abs(humano._joint(Vr, "upperarm01.L____head")[0])
        ids = fig.body_ids
        keep = ids[np.abs(Vr[ids, 0]) < sh * 1.05]
        saved, fig.body_ids = fig.body_ids, keep
        figura.drape(fig, "cloak", p["cloak"], rng, neck[2] - 0.005, neck[2] - 0.42,
                     gap_deg=150, gap_centre_deg=0, offset=0.03)
        fig.body_ids = saved
    # no pin: the cloak lies on the back here, the portrait pin would float
    return [o for o in bpy.data.objects if o not in before], fig


def place(key, posture, loc, yaw, seed=None, full=True, over=None):
    """Build and put the person at `loc` (Blender), turned so that she faces the direction `yaw`
    (radians, 0 = +X). Returns the parent empty."""
    import bpy
    obs, fig = build(key, posture, seed, full, over)
    root = bpy.data.objects.new(f"{key}_root", None)
    bpy.context.scene.collection.objects.link(root)
    for o in obs:
        if o.parent is None:
            o.parent = root
    # the height of the seat under the hips (the underside of the thighs by the hip joint)
    root["seat"] = float(fig.joint("upperleg01.L____head")[2] - 0.085)
    root.location = tuple(float(c) for c in loc)
    root.rotation_euler = (0.0, 0.0, yaw + math.pi / 2)   # the figure faces -Y
    return root
