"""The «Tú» figure (menus.md §21.4, P365): Comea, of Burnus's house, as she comes back from the
hill on day 85 of the founding year: long dress of brown-red wool, a woven sash with the sickle
and the pouch hanging from it, a bone pin, the satchel and the water skin on her shoulders, her
hair tied back with a band, barefoot, and a bundle of heather tied on her back with the cord
(P360; about 27 kg in all, «muy cargada»: she stoops).

Views (retratos.py --figura ...):
  frente   loaded, stooping, three-quarter front (the main view of the panel)
  espalda  loaded, three-quarter back (to see the bundle and the cord)
  ligera   the same without the bundle, upright (what the figure looks like when she puts it down)
All of it is a reconstruction (indumentaria-y-aspecto.md; Iria reviews it, 0044).
"""
import math
import os

import numpy as np

import retratos as R


def spec_for(fig0, loaded):
    import humano
    extra = {}
    if loaded:
        # Stoop under the load: the trunk forward from the lower back, the head back up to see
        # the path; arms a little forward.
        extra = {"spine04": ("rot", (1, 0, 0), 10), "spine03": ("rot", (1, 0, 0), 12),
                 "spine02": ("rot", (1, 0, 0), 9), "neck01": ("rot", (1, 0, 0), -14),
                 "head": ("rot", (1, 0, 0), -12)}
    return humano.arms_down(fig0, out_deg=9, fwd_deg=6, elbow_deg=12, extra=extra)


def heather_bundle(fig, rng, figura):
    """About 1.2 m of cut heather, tips up, lying along the back, tied with the cord."""
    import bpy
    prof = figura.body_profile(fig)
    sp_lo = fig.joint("spine05____head")
    sp_hi = fig.joint("neck01____head")
    # Centre line: behind the back, from the buttocks to above the head, along the spine.
    r_b = 0.20
    zb, zt = sp_lo[2] - 0.12, sp_hi[2] + 0.42
    pts = []
    for t in np.linspace(0, 1, 9):
        z = zb + (zt - zb) * t
        zz = min(z, sp_hi[2] - 0.02)
        by = float(figura.back_y(prof, 0.0, zz))
        if not np.isfinite(by):
            by = sp_hi[1] + 0.08
        lean = max(0.0, z - sp_hi[2]) * 0.25      # the top leans back off the head
        pts.append(np.array([0.0, by + r_b * 0.92 + lean, z]))
    axis = np.array(pts)

    def centre(t):
        return np.array([np.interp(t, np.linspace(0, 1, 9), axis[:, k]) for k in range(3)])
    stems, tips = [], []
    for _ in range(2600):
        a = rng.uniform(0, 2 * math.pi)
        rr = math.sqrt(rng.uniform())
        t0 = rng.uniform(0.0, 0.08)
        t1 = rng.uniform(0.75, 1.0)
        line = []
        jit = rng.normal(0, 0.004, 3)
        for t in np.linspace(t0, t1, 10):
            # waisted at the two ties, wider between and fanning out at the tips
            w = r_b * (0.72 + 0.28 * math.sin(math.pi * min(t / 0.75, 1.0)) ** 0.5 + 0.45 * max(0.0, t - 0.75) / 0.25)
            for tie in (0.22, 0.62):
                w *= 1 - 0.18 * math.exp(-((t - tie) / 0.05) ** 2)
            c = centre(t)
            p = c + np.array([math.cos(a) * rr * w, math.sin(a) * rr * w * 0.85, 0.0]) + jit
            jit = jit + rng.normal(0, 0.003, 3)
            line.append(p)
        stems.append(np.array(line))
        if t1 > 0.8:
            # leafy, twiggy tips: a few short side shoots
            for _k in range(6):
                q = line[-1 - rng.integers(0, 5)]
                d = rng.normal(0, 1, 3) + np.array([0, 0, 1.2])
                d /= np.linalg.norm(d)
                tips.append(np.array([q, q + d * 0.03, q + d * 0.06 + rng.normal(0, 0.01, 3)]))

    def curve_mat(name, col, rough=0.85):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*col, 1)
        b.inputs["Roughness"].default_value = rough
        return m
    figura.curves_object("brezo_tallos", stems, (0.0016, 0.0008), curve_mat("stem", (0.035, 0.029, 0.023)))
    figura.curves_object("brezo_puntas", tips, (0.0035, 0.0012), curve_mat("tip", (0.028, 0.032, 0.016)))
    # A few with the dry, rust-brown flower (cut heather; assets.heather_tuft).
    fl = [s for s in tips[::5]]
    figura.curves_object("brezo_flor", fl, (0.0028, 0.001), curve_mat("flor", (0.15, 0.09, 0.06)))
    return centre, r_b, (zb, zt)


def cord(fig, centre, r_b, figura, creatures):
    """The cord: two turns round the bundle and two strands over the shoulders to a knot on the
    breastbone (P360)."""
    buf = creatures.Buf()
    col = np.array([0.16, 0.12, 0.07])
    for tie in (0.22, 0.62):
        c = centre(tie)
        ring = [c + np.array([math.cos(a) * r_b * 0.86, math.sin(a) * r_b * 0.74, 0.004 * math.sin(3 * a)])
                for a in np.linspace(0, 2 * math.pi, 33)]
        creatures.loft(buf, ring, np.full(33, 0.004), np.full(33, 0.004), 0, col, sides=6, cap0=False, cap1=False)
    neck = fig.joint("neck01____head")
    chest = fig.joint("spine01____head")
    prof = figura.body_profile(fig)
    knot = np.array([0.0, 0.0, chest[2] - 0.02])
    zs, xs, B, Fr = prof
    iz = int(np.clip(np.searchsorted(zs, knot[2]), 0, len(zs) - 1))
    ix = int(np.clip(np.searchsorted(xs, 0.0), 0, len(xs) - 1))
    knot[1] = Fr[iz, ix] - 0.012
    for s in (-1, 1):
        sh = fig.joint("upperarm01.L____head" if s > 0 else "upperarm01.R____head")
        top = np.array([sh[0] * 0.55, neck[1] + 0.01, sh[2] + 0.075])
        back = centre(0.62) + np.array([s * r_b * 0.6, -r_b * 0.5, 0.0])
        izf = int(np.clip(np.searchsorted(zs, sh[2] - 0.08), 0, len(zs) - 1))
        ixf = int(np.clip(np.searchsorted(xs, sh[0] * 0.45), 0, len(xs) - 1))
        front = np.array([sh[0] * 0.45, Fr[izf, ixf] - 0.014, sh[2] - 0.08])
        # over the shoulder and down the chest, lying on the dress (Iria, 16-12, point 5: the
        # strands must be seen reaching the shoulders, not lost under the cloth)
        laid, _n = figura.lay_on(fig, [top + np.array([0, 0.03, 0]), top, front, knot + np.array([s * 0.012, 0, 0.0])],
                                 names=("dress", "body"), off=0.0045, n=30)
        path = np.vstack([[back, 0.5 * (back + laid[0]) + np.array([0, 0, 0.02])], laid])
        creatures.loft(buf, path, np.full(len(path), 0.0042), np.full(len(path), 0.0042), 0, col, sides=6)
    creatures.blob(buf, knot, (0.012, 0.010, 0.012), 0, col * 0.9, lat=5, lon=8)
    v, f, _m, c = buf.arrays()
    return figura.mesh_object("cordel", v, f, figura.mat_wool("cordel", tuple(col), weave=3.0), None, subsurf=1)


def belt_and_gear(fig, rng, figura, creatures, loaded):
    """Woven sash with the sickle and the pouch; satchel and water skin on the shoulders."""
    import build
    waist = fig.joint("spine04____head")
    zb = waist[2] + 0.005
    ring, c = figura.ring_at(fig, zb, off=0.018)
    ring = np.vstack([ring, ring[:1]])
    buf = creatures.Buf()
    # a woven sash in two undyed wools, dark brown with pale stripes (it reads on the dress)
    teja = np.array(R.P["pardo oscuro"])
    cols = [np.array(R.P["crudo"]) / teja * 0.75 if (k // 2) % 3 == 0 else np.ones(3) for k in range(len(ring))]
    creatures.loft(buf, ring, np.full(len(ring), 0.022), np.full(len(ring), 0.006), 0, np.array(cols), sides=8,
                   ref=(0, 0, 1), cap0=False, cap1=False)
    # knot and hanging ends at the front, on her left
    k = ring[int(len(ring) * 0.08)] + np.array([0, -0.006, 0])
    creatures.blob(buf, k, (0.02, 0.012, 0.018), 0, teja * 0.85, lat=5, lon=8)
    for dx in (-0.008, 0.01):
        creatures.loft(buf, [k, k + np.array([dx, -0.008, -0.12]), k + np.array([dx * 1.5, -0.01, -0.24])],
                       np.array([0.012, 0.011, 0.01]), np.array([0.003, 0.003, 0.003]), 0, teja * 0.9, sides=6,
                       ref=(0, -1, 0))
    sash = props(buf, "faja", figura.mat_wool("faja", tuple(teja)), figura, vcol=True)

    leather = figura.mat_leather("cuero", (0.075, 0.048, 0.03))
    leather_pale = figura.mat_leather("cuero_crudo", (0.19, 0.14, 0.09))
    iron = build.mat_simple("hierro", (0.03, 0.028, 0.027), 0.45)
    wood = figura.mat_leather("mango", (0.12, 0.08, 0.045), 0.6)
    # Sickle on her right hip: the handle through the sash, the curved blade hanging back.
    hip = ring[int(len(ring) * 0.62)]
    b2 = creatures.Buf()
    h0 = hip + np.array([-0.01, -0.01, 0.05])
    h1 = hip + np.array([-0.02, 0.0, -0.08])
    creatures.loft(b2, [h0, (h0 + h1) / 2, h1], np.full(3, 0.013), np.full(3, 0.013), 0, (1, 1, 1), sides=8)
    handle = props(b2, "mango_hoz", wood, figura)
    b3 = creatures.Buf()
    arc = [h1 + np.array([-0.035 * math.sin(a), 0.07 * (1 - math.cos(a)) + 0.0, -0.13 * math.sin(a) * 0.9])
           for a in np.linspace(0.0, 2.3, 12)]
    w = np.linspace(0.016, 0.003, 12)
    creatures.loft(b3, arc, np.full(12, 0.002), w, 0, (1, 1, 1), sides=6, ref=(1, 0, 0))
    props(b3, "hoz", iron, figura)
    # Pouch on her left hip, hanging from a thong.
    lp = ring[int(len(ring) * 0.30)]
    b4 = creatures.Buf()
    creatures.loft(b4, [lp + [0, -0.01, -0.02], lp + [0.005, -0.018, -0.07], lp + [0.005, -0.02, -0.13],
                        lp + [0.0, -0.015, -0.155]], np.array([0.02, 0.045, 0.05, 0.02]),
                   np.array([0.015, 0.025, 0.028, 0.012]), 0, (1, 1, 1), sides=12)
    props(b4, "bolsa", leather, figura)
    # Satchel (zurrón) and water skin (odre): straps across the chest.
    sh_l, sh_r = fig.joint("upperarm01.L____head"), fig.joint("upperarm01.R____head")
    zs, xs, B, Fr = figura.body_profile(fig)

    def front_at(x, z, off=0.02):
        iz = int(np.clip(np.searchsorted(zs, z), 0, len(zs) - 1))
        ix = int(np.clip(np.searchsorted(xs, x), 0, len(xs) - 1))
        return Fr[iz, ix] - off

    def back_at(x, z, off=0.02):
        iz = int(np.clip(np.searchsorted(zs, z), 0, len(zs) - 1))
        ix = int(np.clip(np.searchsorted(xs, x), 0, len(xs) - 1))
        return B[iz, ix] + off
    for side, name, mat in ((1, "zurron", leather), (-1, "odre", leather_pale)):
        sh = sh_r if side > 0 else sh_l        # strap over the opposite shoulder
        tgt = ring[int(len(ring) * (0.30 if side > 0 else 0.68))] + np.array([0, 0, -0.10])
        top = np.array([sh[0] * 0.75, sh[1], sh[2] + 0.07])
        mid_f = np.array([sh[0] * 0.2, 0.0, (sh[2] + tgt[2]) / 2 + 0.05])
        mid_f[1] = front_at(mid_f[0], mid_f[2], 0.026)
        mid_b = np.array([sh[0] * 0.2, 0.0, (sh[2] + tgt[2]) / 2 + 0.05])
        mid_b[1] = back_at(mid_b[0], mid_b[2], 0.03)
        tgt2 = tgt + np.array([side * 0.07, 0, 0])
        # the strap across the chest, lying on the dress over the opposite shoulder (Iria, 16-12)
        laid, nrm = figura.lay_on(fig, [mid_b, top, mid_f, tgt2], names=("dress", "body", "faja"),
                                  off=0.0035 if side > 0 else 0.006, n=56)
        figura.ribbon(name + "_correa", laid, nrm, 0.024 if side > 0 else 0.015, 0.003, leather)
        b6 = creatures.Buf()
        bc = tgt2 + np.array([side * 0.05, 0.02, -0.05])
        if side > 0:
            creatures.loft(b6, [bc + [0, 0, 0.09], bc + [0, 0, 0.03], bc + [0, 0, -0.06], bc + [0, 0, -0.10]],
                           np.array([0.07, 0.10, 0.10, 0.05]), np.array([0.03, 0.05, 0.05, 0.03]), 0, (1, 1, 1),
                           sides=14)
            creatures.loft(b6, [bc + [0, -0.035, 0.09], bc + [0, -0.052, 0.04], bc + [0, -0.052, -0.02]],
                           np.array([0.075, 0.08, 0.075]), np.full(3, 0.004), 0, (1, 1, 1), sides=8, ref=(0, 1, 0))
        else:
            # a goat skin half full of water: a sagging bag with a tied neck
            creatures.loft(b6, [bc + [0, 0, 0.10], bc + [0, 0, 0.07], bc + [0, 0.005, -0.02], bc + [0, 0.01, -0.12],
                                bc + [0, 0.008, -0.17]], np.array([0.018, 0.03, 0.09, 0.11, 0.06]),
                           np.array([0.018, 0.03, 0.06, 0.075, 0.05]), 0, (1, 1, 1), sides=14)
            creatures.loft(b6, [bc + [0, 0, 0.10], bc + [0.0, 0, 0.125]], np.full(2, 0.022), np.full(2, 0.022), 0,
                           (1, 1, 1), sides=8)
        props(b6, name, mat, figura)
    return sash


def props(buf, name, mat, figura, vcol=False):
    v, f, _m, c = buf.arrays()
    if vcol:
        figura.use_vertex_colour(mat)
    return figura.mesh_object(name, v, f, mat, c if vcol else None, subsurf=1)


def render(view, args):
    import bpy
    import creatures
    import figura
    import humano
    p = dict(R.PEOPLE["comea"])
    p["dirt"] = 0.6
    loaded = view in ("frente", "espalda")
    rng = np.random.default_rng(11)
    sc = R.setup(args.res, args.samples, args.threads)
    f0 = humano.shape("F", p["age"] + 6, face=p.get("face"))

    def pre(f):
        figura.stretch_skirt(f, hem_y_frac=1.06, flare=1.12)
    fig = R.person(p, rng, spec=spec_for(f0, loaded), pre=pre, look_at=None)
    belt_z = fig.joint("spine04____head")[2]
    figura.garment(fig, "dress", p["dress"], rng, sleeve=0.4, neck_drop=0.32, skirt=True, border=p["border"],
                   border_w=0.06, belt_z=belt_z, thickness=0.003, fold=1.2)
    R.bone_pin(fig, "neck")
    belt_and_gear(fig, rng, figura, creatures, loaded)
    if loaded:
        centre, r_b, _z = heather_bundle(fig, rng, figura)
        cord(fig, centre, r_b, figura, creatures)
    H = p["h"]
    mid = np.array([0.0, 0.0, H * 0.52 + (0.10 if loaded else 0.0)])
    yaw = math.radians({"frente": 28, "ligera": 28, "espalda": 150}[view])
    dist = 4.4
    cam = mid + np.array([math.sin(yaw) * dist, -math.cos(yaw) * dist, 0.25])
    R.camera(cam, mid, 50)
    head = fig.lm["eye"]
    k = np.array([math.sin(yaw), -math.cos(yaw), 0])
    side = np.array([math.cos(yaw), math.sin(yaw), 0])
    R.area_light("key", head + side * 1.6 + k * 1.2 + np.array([0, 0, 0.9]), mid, 1.6, (1.0, 0.86, 0.70), 320)
    R.area_light("fill", head - side * 1.8 + k * 1.6, mid, 2.0, (0.75, 0.82, 1.0), 50)
    R.area_light("rim", head - side * 1.0 - k * 1.4 + np.array([0, 0, 0.5]), mid, 1.0, (1.0, 0.65, 0.35), 260)
    # a ground to catch her shadow (kept in the alpha as a shadow catcher)
    bpy.ops.mesh.primitive_plane_add(size=6, location=(0, 0, 0))
    gp = bpy.context.active_object
    gp.is_shadow_catcher = True
    sc.render.filepath = os.path.join(args.out, f"tu-{view}.png")
    bpy.ops.render.render(write_still=True)
    print(view, "done")
