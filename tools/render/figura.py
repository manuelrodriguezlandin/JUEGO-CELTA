"""Blender side of the close-up people (humano.py): skin, eyes, hair, beard, wool clothes and the
things they carry, for the portraits (retratos.py) and the «Tú» figure (menus.md §21.3–21.4).

Everything here is a reconstruction for illustration, after
docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md: long hair for men and women
(Strabo III 3, 7), worn tied back or with a band for work (§2.7, reconstruction), beards
varied and untidy (§2.7, unverified), wool in natural browns and plant-dyed tones (§2.5),
bone pins rather than bronze in year 1 (no metal on show; ano1.py), no gold, no tattoos.
"""
import math

import bpy
import numpy as np

import build
import creatures
import humano

MH2B = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)   # base-mesh axes -> Blender axes


# ----------------------------------------------------------------------------- figure
class Figure:
    """A posed person in Blender coordinates, with its landmarks and head frame."""

    def __init__(self, sex, age, height, face=None, spec=None, lean=0.35, pre=None):
        f = humano.shape(sex, age, lean=lean, face=face)
        if pre is not None:
            pre(f)   # edits of the rest mesh before posing (garment helpers)
        p = humano.pose(f, spec or humano.arms_down(f))
        self.V, self.conv = humano.to_blender(p, height)
        self.mh = p
        self.sex, self.age, self.height = sex, age, height
        L = humano.landmarks(p["V"])
        self.lm = {k: (self.conv(v) if isinstance(v, np.ndarray) and v.shape == (3,) else v) for k, v in L.items()}
        self.k = height / (np.ptp(p["V"][humano.group_verts("body"), 1]))
        self.lm["eye_radius"] = L["eye_radius"] * self.k
        Th = p["T"]["head"]
        self.R_head = MH2B @ Th[:3, :3] @ MH2B.T     # head rotation in Blender axes
        self.body_ids = humano.group_verts("body")
        self.body_faces = humano.group_faces("body")
        self.N = vertex_normals(self.V, self.body_faces)

    def joint(self, name):
        return self.conv(humano._joint(self.mh["V"], name))

    def head_axes(self):
        """(forward, up, left) unit vectors of the head in Blender coordinates."""
        R = self.R_head
        return R @ np.array([0, -1.0, 0]), R @ np.array([0, 0, 1.0]), R @ np.array([1.0, 0, 0])


def tri_faces(faces):
    out = []
    for f in faces:
        if len(f) == 4:
            out += [[f[0], f[1], f[2]], [f[0], f[2], f[3]]]
        else:
            out.append(f[:3])
    return np.array(out)


def vertex_normals(V, faces):
    T = tri_faces(faces)
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    N = np.zeros_like(V)
    for k in range(3):
        np.add.at(N, T[:, k], n)
    return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)


def compact(V, faces, cols=None):
    ids = np.unique(np.concatenate([np.array(f) for f in faces]))
    remap = -np.ones(len(V), int)
    remap[ids] = np.arange(len(ids))
    F = [[int(remap[i]) for i in f] for f in faces]
    return V[ids], F, (None if cols is None else cols[ids]), ids


def mesh_object(name, V, F, mat, cols=None, subsurf=1, solidify=0.0):
    ob = build.new_mesh_object(name, V, F, mats=[mat], colors=cols)
    if solidify:
        m = ob.modifiers.new("solid", "SOLIDIFY")
        m.thickness = solidify
        m.offset = 1.0
    if subsurf:
        m = ob.modifiers.new("sub", "SUBSURF")
        m.levels = subsurf
        m.render_levels = subsurf
    return ob


# ----------------------------------------------------------------------------- skin
def mat_skin(name="skin"):
    m, nt, bsdf = build.mat_nodes(name)
    L = nt.links
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = "col"
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 90.0, 6, 0.6, tc.outputs["Object"])
    mott = build.ramp(nt, n1.outputs["Fac"], [(0.35, (0.90, 0.88, 0.88)), (0.65, (1.07, 1.03, 1.0))])
    mm = nt.nodes.new("ShaderNodeMix")
    mm.data_type = "RGBA"
    mm.blend_type = "MULTIPLY"
    mm.inputs["Factor"].default_value = 1.0
    L.new(a.outputs["Color"], mm.inputs[6])
    L.new(mott.outputs["Color"], mm.inputs[7])
    L.new(mm.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Subsurface Weight"].default_value = 0.35
    bsdf.inputs["Subsurface Radius"].default_value = (1.0, 0.42, 0.25)
    bsdf.inputs["Subsurface Scale"].default_value = 0.004
    bsdf.inputs["Specular IOR Level"].default_value = 0.42
    n2 = build.noise(nt, 40.0, 3, 0.5, tc.outputs["Object"])
    rr = build.ramp(nt, n2.outputs["Fac"], [(0.3, (0.42, 0.42, 0.42)), (0.7, (0.62, 0.62, 0.62))])
    L.new(rr.outputs["Color"], bsdf.inputs["Roughness"])
    pores = build.noise(nt, 2600.0, 2, 0.5, tc.outputs["Object"])
    wr = build.noise(nt, 300.0, 4, 0.6, tc.outputs["Object"])
    add = nt.nodes.new("ShaderNodeMath")
    add.operation = "ADD"
    L.new(pores.outputs["Fac"], add.inputs[0])
    L.new(wr.outputs["Fac"], add.inputs[1])
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.12
    bump.inputs["Distance"].default_value = 0.0004
    L.new(add.outputs[0], bump.inputs["Height"])
    L.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def paint_skin(fig, tone, flush=1.0, sun=0.5, dirt=0.0, hair_rgb=None):
    """Per-vertex skin colour: weathered tone, lips, flushed cheeks, nose and ears, darker lids,
    sun-darkened forehead and nose, and work-darkened hands and feet."""
    V = fig.V
    lm = fig.lm
    fwd, up, left = fig.head_axes()
    tone = np.asarray(tone, float)
    C = np.tile(tone, (len(V), 1))

    def g(c, s):
        d = V - c
        x, y, z = d @ left, d @ up, d @ fwd
        return np.exp(-0.5 * ((x / s[0]) ** 2 + (y / s[1]) ** 2 + (z / s[2]) ** 2))
    m, n, e = lm["mouth"], lm["nose"], lm["eye"]
    lips = g(m + fwd * 0.008, (0.024, 0.0075, 0.012))
    C = C * (1 - 0.55 * lips[:, None]) + (tone * np.array([1.0, 0.62, 0.60])) * 0.55 * lips[:, None]
    for s in (-1, 1):
        ch = g(e + left * s * 0.038 - up * 0.03 + fwd * 0.01, (0.022, 0.02, 0.03))
        C *= 1 - (0.12 * flush * ch)[:, None] * np.array([-0.15, 0.6, 0.6])
        lid = g(lm["eye_l" if s > 0 else "eye_r"] + fwd * 0.012 + up * 0.003, (0.018, 0.012, 0.012))
        C *= 1 - (0.18 * lid)[:, None] * np.array([1.0, 1.1, 1.0])
        under = g(lm["eye_l" if s > 0 else "eye_r"] + fwd * 0.01 - up * 0.014, (0.016, 0.007, 0.012))
        C *= 1 - (0.10 * under)[:, None] * np.array([0.8, 1.0, 0.9])
        ear = g(e + left * s * 0.075 - fwd * 0.08, (0.02, 0.035, 0.03))
        C *= 1 - (0.12 * flush * ear)[:, None] * np.array([-0.1, 0.5, 0.5])
    if hair_rgb is not None:
        # Under the hair the skin takes the hair colour, so gaps between strands read as hair.
        kw_ = {"line_front": 0.36} if fig.age < 14 else {}
        hm = scalp_mask(fig, **kw_).astype(float)
        # a soft edge: the paint fades in over the first centimetre above the hairline (a hard
        # painted line read as a cut fringe)
        hm *= np.clip(hair_margin(fig, fig.V, **kw_) / 0.12, 0.0, 1.0) ** 0.8
        hrgb = np.asarray(hair_rgb, float)
        C = C * (1 - 0.85 * hm[:, None]) + hrgb * 0.85 * hm[:, None]
        for key, s in (("eye_l", 1), ("eye_r", -1)):
            ts, arc = brow_arc(fig, key, s, n=9)
            for t, pb in zip(ts, arc):
                bw = g(pb, (0.005, 0.0032, 0.02)) * (1.0 - 0.45 * max(t, 0))
                C = C * (1 - 0.6 * bw[:, None]) + hrgb * 0.6 * bw[:, None]
    nose = g(n, (0.012, 0.012, 0.012))
    C *= 1 - (0.10 * flush * nose)[:, None] * np.array([-0.1, 0.5, 0.5])
    # Sun and wind: forehead, nose ridge and cheekbones a little darker and warmer.
    sunz = g(e + up * 0.04 + fwd * 0.03, (0.06, 0.035, 0.05)) + 0.6 * g(n + up * 0.015, (0.01, 0.03, 0.02))
    C *= 1 - (0.10 * sun * np.clip(sunz, 0, 1))[:, None] * np.array([0.6, 0.8, 1.0])
    # Hands and feet: darker, with earth in the creases (dirt 0..1).
    for jn in ("wrist.L____head", "wrist.R____head", "foot.L____head", "foot.R____head"):
        if jn in humano.base()["joints"]:
            j = fig.joint(jn)
            d = np.linalg.norm(V - j, axis=1)
            k = np.clip(1 - (d - 0.03) / 0.10, 0, 1)
            C *= 1 - (k * (0.08 + 0.2 * dirt))[:, None] * np.array([0.7, 0.85, 1.0])
    return np.clip(C, 0, 1)


def body_object(fig, tone, **kw):
    cols = paint_skin(fig, tone, **kw)
    V, F, cols, ids = compact(fig.V, fig.body_faces, cols)
    fig.body_map = ids
    return mesh_object("body", V, F, mat_skin(), cols, subsurf=2)


# ----------------------------------------------------------------------------- eyes
def mat_eye(iris=(0.10, 0.055, 0.025)):
    m, nt, bsdf = build.mat_nodes("eye")
    L = nt.links
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nrm = nt.nodes.new("ShaderNodeVectorMath")
    nrm.operation = "NORMALIZE"
    L.new(tc.outputs["Object"], nrm.inputs[0])
    L.new(nrm.outputs[0], sep.inputs[0])
    # sep Z = cos(angle from the gaze axis).
    n1 = build.noise(nt, 60.0, 4, 0.7, tc.outputs["Object"])
    iris_r = build.ramp(nt, n1.outputs["Fac"], [(0.3, tuple(c * 0.55 for c in iris)), (0.7, tuple(c * 1.5 for c in iris))])
    r = build.ramp(nt, sep.outputs[2], [(0.0, (0.40, 0.33, 0.30)), (0.80, (0.52, 0.46, 0.42)),
                                       (0.905, (0.50, 0.44, 0.40)), (0.912, (0.02, 0.015, 0.012)),
                                       (0.925, (1, 1, 1)), (0.984, (1, 1, 1)), (0.987, (0.004, 0.004, 0.004))])
    # Where the ramp is white, use the iris texture.
    is_iris = build.ramp(nt, sep.outputs[2], [(0.918, (0, 0, 0)), (0.925, (1, 1, 1)), (0.984, (1, 1, 1)),
                                             (0.986, (0, 0, 0))])
    mx = nt.nodes.new("ShaderNodeMix")
    mx.data_type = "RGBA"
    L.new(is_iris.outputs["Color"], mx.inputs["Factor"])
    L.new(r.outputs["Color"], mx.inputs[6])
    L.new(iris_r.outputs["Color"], mx.inputs[7])
    L.new(mx.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.25
    bsdf.inputs["Coat Weight"].default_value = 1.0
    bsdf.inputs["Coat Roughness"].default_value = 0.02
    bsdf.inputs["Subsurface Weight"].default_value = 0.1
    return m


def eyes(fig, look_at, iris=(0.10, 0.055, 0.025)):
    mat = mat_eye(iris)
    r = fig.lm["eye_radius"] * 0.92
    obs = []
    for key in ("eye_l", "eye_r"):
        c = fig.lm[key]
        fwd, up, left = fig.head_axes()
        c = c - fwd * r * 0.05
        z = np.asarray(look_at, float) - c
        z /= np.linalg.norm(z)
        z = 0.6 * z + 0.4 * fwd
        z /= np.linalg.norm(z)
        x = np.cross(up, z)
        x /= np.linalg.norm(x)
        y = np.cross(z, x)
        bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, radius=r, location=c)
        ob = bpy.context.active_object
        ob.name = key
        M = np.eye(3)
        M[:, 0], M[:, 1], M[:, 2] = x, y, z
        import mathutils
        ob.rotation_euler = mathutils.Matrix(M.tolist()).to_euler()
        ob.data.materials.append(mat)
        for p in ob.data.polygons:
            p.use_smooth = True
        obs.append(ob)
    return obs


def lashes(fig, colour):
    """The eyelash helpers of the base mesh as thin dark strips."""
    m = build.mat_simple("lash", tuple(np.asarray(colour)), 0.6)
    for g in ("helper-l-eyelashes-2", "helper-r-eyelashes-2"):
        F = humano.group_faces(g)
        V, F2, _c, _ = compact(fig.V, F)
        mesh_object(g, V, F2, m, subsurf=0)


# ----------------------------------------------------------------------------- hair
def mat_hair(melanin=0.85, redness=0.45, grey=0.0, name="hair"):
    """Principled hair; `grey` mixes in white strands by the per-strand attribute 'grey'."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.remove(nt.nodes["Principled BSDF"])
    out = nt.nodes["Material Output"]

    def hb(mel, red):
        h = nt.nodes.new("ShaderNodeBsdfHairPrincipled")
        h.parametrization = "MELANIN"
        h.inputs["Melanin"].default_value = mel
        h.inputs["Melanin Redness"].default_value = red
        h.inputs["Roughness"].default_value = 0.38
        h.inputs["Radial Roughness"].default_value = 0.45
        h.inputs["Coat"].default_value = 0.05
        h.inputs["Random Color"].default_value = 0.15
        h.inputs["Random Roughness"].default_value = 0.2
        return h
    a = hb(melanin, redness)
    if grey > 0:
        b = hb(0.015, 0.05)   # grey: white strands among the dark (0.12 read as blond)
        at = nt.nodes.new("ShaderNodeAttribute")
        at.attribute_name = "grey"
        mx = nt.nodes.new("ShaderNodeMixShader")
        nt.links.new(at.outputs["Fac"], mx.inputs[0])
        nt.links.new(a.outputs[0], mx.inputs[1])
        nt.links.new(b.outputs[0], mx.inputs[2])
        nt.links.new(mx.outputs[0], out.inputs["Surface"])
    else:
        nt.links.new(a.outputs[0], out.inputs["Surface"])
    return m


def curves_object(name, strands, radius, mat, grey=None):
    """strands: list of (n_i, 3) arrays. radius: (root, tip)."""
    c = bpy.data.hair_curves.new(name)
    sizes = [len(s) for s in strands]
    c.add_curves(sizes)
    P = np.concatenate(strands).astype(np.float32)
    c.attributes["position"].data.foreach_set("vector", P.ravel())
    rad = np.concatenate([np.linspace(radius[0], radius[1], n) for n in sizes]).astype(np.float32)
    ra = c.attributes.new("radius", "FLOAT", "POINT")
    ra.data.foreach_set("value", rad)
    if grey is not None:
        ga = c.attributes.new("grey", "FLOAT", "CURVE")
        ga.data.foreach_set("value", np.asarray(grey, np.float32))
    c.materials.append(mat)
    ob = bpy.data.objects.new(name, c)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def sample_surface(V, faces, mask_v, n, rng):
    """n random points (and normals) on the triangles whose three vertices are in mask_v."""
    T = tri_faces(faces)
    T = T[mask_v[T].all(1)]
    a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]
    cr = np.cross(b - a, c - a)
    area = np.linalg.norm(cr, axis=1)
    k = rng.choice(len(T), n, p=area / area.sum())
    u, v = rng.uniform(size=n), rng.uniform(size=n)
    flip = u + v > 1
    u[flip], v[flip] = 1 - u[flip], 1 - v[flip]
    P = a[k] + (b[k] - a[k]) * u[:, None] + (c[k] - a[k]) * v[:, None]
    N = cr[k] / area[k, None]
    return P, N


def head_frame(fig):
    """Skull centre and radii (head-local: x left, y up, z forward) from the posed scalp."""
    fwd, up, left = fig.head_axes()
    V = fig.V[fig.body_ids]
    e = fig.lm["eye"]
    # centre: behind the eyes, a little above them
    C = e - fwd * 0.085 + up * 0.02
    d = V - C
    loc = np.stack([d @ left, d @ up, d @ fwd], 1)
    near = np.linalg.norm(loc, axis=1) < 0.16
    sel = near & (loc[:, 1] > 0.025)          # the vault, above the ears and the brows
    rx = np.abs(loc[sel, 0]).max()
    ry = loc[sel, 1].max()
    rzb = -loc[near & (loc[:, 1] > -0.02), 2].min()
    rzf = loc[sel & (np.abs(loc[:, 0]) < 0.03), 2].max()
    return C, (fwd, up, left), (rx, ry, rzb, rzf)


def _hairline(f, line_front, nape, temple):
    """Height of the hairline (up component) by the forward component f of the direction: low at
    the nape, down in front of the ear (the hair covers the temples), up to the forehead."""
    return np.interp(f, [-1.0, -0.4, 0.0, 0.25, 0.5, 0.75, 1.0],
                     [nape, nape * 0.9, temple, temple * 1.4, line_front * 0.45, line_front, line_front])


def hair_margin(fig, P, line_front=0.42, nape=-0.62, temple=-0.20):
    """How far above the hairline each point is (in units of the direction's 'up' component)."""
    C, (fwd, up, left), _r = head_frame(fig)
    d = P - C
    r = np.linalg.norm(d, axis=1)
    u = d / np.maximum(r[:, None], 1e-9)
    f, y, x = u @ fwd, u @ up, u @ left
    line = _hairline(f, line_front, nape, temple)
    line = line + 0.10 * np.abs(x) * np.clip(f / 0.5, 0, 1)   # an arch: the corners of the forehead recede
    return y - line


def scalp_mask(fig, line_front=0.42, nape=-0.62, temple=-0.20):
    """Vertices of the scalp: above a hairline that runs from the forehead (line_front, as the
    'up' component of the unit direction from the skull centre) down past the temples to the
    nape. Ears are left out."""
    C, (fwd, up, left), _r = head_frame(fig)
    d = fig.V - C
    r = np.linalg.norm(d, axis=1)
    u = d / np.maximum(r[:, None], 1e-9)
    f, y, x = u @ fwd, u @ up, u @ left
    line = _hairline(f, line_front, nape, temple)
    line = line + 0.10 * np.abs(x) * np.clip(f / 0.5, 0, 1)
    # the ears only (a wider box left the sides of the head bare: a «shaved» look)
    ears = (np.abs(x) > 0.78) & (y < 0.04) & (y > -0.55) & (f > -0.35) & (f < 0.22)
    m = (y > line) & (r < 0.15) & ~ears
    mask = np.zeros(len(fig.V), bool)
    mask[fig.body_ids] = m[fig.body_ids]
    return mask


def body_profile(fig, nz=120, nx=60, extra=None):
    """Back and front surfaces of the body (and clothes in `extra`): for (x, z) bins, the
    largest and the smallest Y (Blender +Y is the back)."""
    V = fig.V[fig.body_ids]
    if extra is not None:
        V = np.concatenate([V, extra])
    zs = np.linspace(V[:, 2].min(), V[:, 2].max(), nz)
    xs = np.linspace(V[:, 0].min() - 0.05, V[:, 0].max() + 0.05, nx)
    B = np.full((nz, nx), -np.inf)
    Fr = np.full((nz, nx), np.inf)
    iz = np.clip(np.searchsorted(zs, V[:, 2]), 0, nz - 1)
    ix = np.clip(np.searchsorted(xs, V[:, 0]), 0, nx - 1)
    np.maximum.at(B, (iz, ix), V[:, 1])
    np.minimum.at(Fr, (iz, ix), V[:, 1])
    # dilate a little so strands clear the shoulders
    for _ in range(2):
        B2, F2 = B.copy(), Fr.copy()
        for sl_a, sl_b in (((slice(1, None),), (slice(None, -1),)), ((slice(None, -1),), (slice(1, None),))):
            B2[sl_a] = np.maximum(B2[sl_a], B[sl_b])
            F2[sl_a] = np.minimum(F2[sl_a], Fr[sl_b])
        B2[:, 1:] = np.maximum(B2[:, 1:], B[:, :-1])
        B2[:, :-1] = np.maximum(B2[:, :-1], B[:, 1:])
        F2[:, 1:] = np.minimum(F2[:, 1:], Fr[:, :-1])
        F2[:, :-1] = np.minimum(F2[:, :-1], Fr[:, 1:])
        B, Fr = B2, F2
    return zs, xs, B, Fr


def out_of_body(prof, p, off):
    """Push a point that is inside the body outline (between front and back) to the nearer side."""
    zs, xs, B, Fr = prof
    iz = int(np.clip(np.searchsorted(zs, p[2]), 0, len(zs) - 1))
    ix = int(np.clip(np.searchsorted(xs, p[0]), 0, len(xs) - 1))
    b, f = B[iz, ix], Fr[iz, ix]
    if np.isfinite(b) and f - off < p[1] < b + off:
        p = p.copy()
        p[1] = b + off if (b - p[1]) < (p[1] - f) else f - off
    return p


def back_y(prof, x, z):
    zs, xs, B = prof[:3]
    iz = np.clip(np.searchsorted(zs, z), 0, len(zs) - 1)
    ix = np.clip(np.searchsorted(xs, x), 0, len(xs) - 1)
    return B[iz, ix]


def _arc(u0, u1, step):
    """Unit directions along the great circle from u0 to u1."""
    ang = math.acos(float(np.clip(u0 @ u1, -1, 1)))
    n = max(2, int(ang / step))
    out = []
    for s in range(1, n + 1):
        t = s / n
        u = (math.sin((1 - t) * ang) * u0 + math.sin(t * ang) * u1) / max(math.sin(ang), 1e-6)
        out.append(u / np.linalg.norm(u))
    return out


def _over_top(u0, u1, up, fwd, left, step):
    """From u0 to u1 always over the crown (never down across the face)."""
    if u0 @ fwd > -0.1:
        mid = up * 1.0 + left * (u0 @ left) * 0.9 - fwd * 0.15
        mid /= np.linalg.norm(mid)
        return _arc(u0, mid, step) + _arc(mid, u1, step)
    return _arc(u0, u1, step)


def hair(fig, style, rng, n=9000, colour=(0.85, 0.45), grey=0.0, length=0.30, band=None, front=False,
         messy=False, tail=None, hairline=None):
    """Strands for a style:
    'loose'  long hair parted in the middle, falling behind the shoulders (men, Strabo);
    'tied'   pulled back to the nape and tied there, with a short tail (work);
    'plait'  pulled back to the nape and plaited down the back (over the left shoulder with front=True);
    'bun'    pulled back and wound into a knot at the nape.
    Pulled-back hair keeps its volume: it lies loose over the crown and the sides and only comes
    close to the head where it is gathered (Strabo III 3, 7: long hair; no shaved look).
    `tail`: length of the tail of 'tied' (default 7 cm; the game's coleta is longer, pelo_juego.py);
    `hairline`: keyword arguments of scalp_mask (a receding hairline, «entradas»)."""
    C, ax, radii = head_frame(fig)
    fwd, up, left = ax
    line_kw = dict(hairline) if hairline else ({"line_front": 0.36} if fig.age < 14 else {})
    mask = scalp_mask(fig, **line_kw)
    roots, normals = sample_surface(fig.V, fig.body_faces, mask, n, rng)
    # A soft hairline: fewer roots in the last few millimetres (no hard, cut edge).
    mg = hair_margin(fig, roots, **line_kw)
    keep = rng.uniform(size=len(roots)) < np.clip(mg / (0.04 if style == "loose" else 0.10), 0.2, 1.0)
    roots, normals = roots[keep], normals[keep]
    n = len(roots)
    prof = body_profile(fig)
    strands = []
    greys = []
    nape = C - fwd * (radii[2] * 0.95) - up * (radii[1] * 0.55)
    tail_dir = -up * 0.92 - fwd * 0.38
    tail_dir /= np.linalg.norm(tail_dir)
    # Radius of the head surface by direction from C, on a grid (for the pulled-back styles).
    Hv = fig.V[fig.body_ids] - C
    hr = np.linalg.norm(Hv, axis=1)
    hl = np.stack([Hv @ left, Hv @ up, Hv @ fwd], 1) / np.maximum(hr[:, None], 1e-9)
    selh = (hr < 0.16) & (hl[:, 1] > -0.75)
    selh &= ~((np.abs(hl[:, 0]) > 0.78) & (hl[:, 1] < 0.04) & (hl[:, 1] > -0.55) & (hl[:, 2] > -0.35) & (hl[:, 2] < 0.22))
    NA, NE = 96, 48
    az = ((np.arctan2(hl[selh, 0], hl[selh, 2]) + math.pi) / (2 * math.pi) * NA).astype(int) % NA
    el = np.clip(((np.arcsin(np.clip(hl[selh, 1], -1, 1)) + math.pi / 2) / math.pi * NE).astype(int), 0, NE - 1)
    grid = np.zeros((NE, NA))
    np.maximum.at(grid, (el, az), hr[selh])
    for _ in range(6):                     # fill the empty bins from their neighbours
        g2 = np.maximum.reduce([grid, np.roll(grid, 1, 1), np.roll(grid, -1, 1),
                                np.vstack([grid[:1], grid[:-1]]), np.vstack([grid[1:], grid[-1:]])])
        grid = np.where(grid > 0, grid, g2)
    grid = np.maximum.reduce([grid, np.roll(grid, 1, 1), np.roll(grid, -1, 1)])   # a little margin

    def skin_r(u):
        lx, ly, lz = u @ left, u @ up, u @ fwd
        a_ = int((math.atan2(lx, lz) + math.pi) / (2 * math.pi) * NA) % NA
        e_ = min(NE - 1, max(0, int((math.asin(max(-1.0, min(1.0, ly))) + math.pi / 2) / math.pi * NE)))
        r_ = grid[e_, a_]
        if r_ <= 0:
            return float(np.linalg.norm(_skull_push_one(C + u * 0.2, C, ax, radii, 0.0, project=True) - C))
        return float(r_)
    if style == "plait" and front:
        # The plait brought forward over the left shoulder (it shows in a portrait).
        neck = fig.joint("neck01____head")
        sh = fig.joint("upperarm01.L____head")
        p1 = neck + left * 0.055 - fwd * 0.05 + up * 0.03
        p2 = 0.5 * neck + 0.5 * sh + up * 0.07 - fwd * 0.005
        p3 = p2 + fwd * 0.075 - up * 0.07
        p4 = p3 - up * 0.30 + fwd * 0.02
        tpath = [nape, p1, p2, p3, p4]
    else:
        tpath = [nape, nape + tail_dir * 0.6]
    tpath = [out_of_body(prof, np.asarray(q, float), 0.02) if q[2] < C[2] - 0.08 else np.asarray(q, float) for q in tpath]
    seglen = [np.linalg.norm(tpath[i + 1] - tpath[i]) for i in range(len(tpath) - 1)]
    cum = np.concatenate([[0], np.cumsum(seglen)])
    tail_len = float(cum[-1])

    def tail_at(d):
        d = min(max(d, 0.0), tail_len - 1e-6)
        i = int(np.searchsorted(cum, d, side="right") - 1)
        i = min(i, len(seglen) - 1)
        u = (d - cum[i]) / seglen[i]
        tg = (tpath[i + 1] - tpath[i]) / seglen[i]
        if i + 1 < len(seglen) and u > 0.6:   # round the corners a little
            tg2 = (tpath[i + 2] - tpath[i + 1]) / seglen[i + 1]
            tg = tg + (u - 0.6) / 0.4 * 0.5 * (tg2 - tg)
            tg /= np.linalg.norm(tg)
        return tpath[i] + (tpath[i + 1] - tpath[i]) * u, tg
    for i in range(n):
        r0 = roots[i]
        d0 = r0 - C
        u0 = d0 / np.linalg.norm(d0)
        if style == "loose":
            off = rng.uniform(0.006, 0.024) if messy else rng.uniform(0.003, 0.014)
        else:
            # volume: thicker over the crown and the sides, every strand at its own height
            # a little fuller than loose hair over the crown (it is gathered, not flattened)
            crown = float(np.clip(u0 @ up, 0, 1))
            off = rng.uniform(0.002, 0.014) + 0.009 * crown ** 1.5
            if rng.uniform() < 0.04 and crown > 0.4:
                off += rng.uniform(0.006, 0.016)          # a few loose hairs: not a helmet
        pts = [r0, r0 + normals[i] * 0.0015]
        if style == "loose":
            side = 1.0 if (d0 @ left) >= 0 else -1.0
            # Over the skull: from the root towards a point at the side-back, below the ear line.
            fb = float(np.clip((u0 @ fwd + 0.6) / 1.4, 0, 1))      # 0 at the back, 1 at the front
            # spread per strand, so the side hair hangs as a sheet and not as a few ropes
            ue = left * side * (0.55 + 0.35 * fb) - up * rng.uniform(0.2, 0.55) \
                + fwd * (-0.70 + 0.85 * fb + rng.normal(0, 0.45 if messy else 0.22))
            if messy:                       # tousled: locks every which way, but never over the face
                ue = ue + left * rng.normal(0, 0.3) + up * rng.normal(0, 0.25)
                ue = ue - fwd * max(0.0, float(ue @ fwd) + 0.15)
            ue = ue / np.linalg.norm(ue)
            w = u0 + ue + up * 1.3                                     # over the crown and the temple
            w /= np.linalg.norm(w)
            for u in _arc(u0, w, 0.12) + _arc(w, ue, 0.12):
                p = C + u * 0.2
                p = _skull_push_one(p, C, ax, radii, off, project=True)
                pts.append(p)
            # Then fall: down and a little out, resting on the back and shoulders.
            p = pts[-1].copy()
            L = length * (rng.uniform(0.35, 1.1) * (1 - 0.75 * fb) if messy else rng.uniform(0.8, 1.05))
            seg = 0.012
            nseg = int(L / seg)
            ph = rng.uniform(0, 6.28)
            if messy:
                # locks that stick out and flick: along the head, away from it, then down
                hz_ = ue - up * float(ue @ up)
                hz_ = hz_ / max(1e-6, float(np.linalg.norm(hz_)))
                kick = rng.uniform(0.3, 0.9)
            for s in range(nseg):
                if messy:
                    t_ = s / max(1, nseg)
                    dirf = np.array([0, 0, -1.0]) * (0.35 + 0.65 * t_) + hz_ * kick * (1 - t_)
                    p = p + dirf / np.linalg.norm(dirf) * seg
                else:
                    p = p + np.array([0, 0, -seg]) + left * side * 0.0015 + (-fwd) * 0.001
                p = p + (left * math.sin(ph + s * 0.35) * 0.0012)
                if messy:
                    p = p + rng.normal(0, 0.0018, 3) + fwd * math.sin(ph + s * 0.6) * 0.0015
                p = _skull_push_one(p, C, ax, radii, off)
                if p[2] < C[2] - 0.06:
                    p = out_of_body(prof, p, off * 0.8)
                pts.append(p.copy())
            if messy:
                # no stray lock across the face: drop a strand that comes down in front of it
                Q = np.array(pts) - C
                if ((Q @ fwd > radii[3] * 0.55) & (Q @ up < 0.01)).any():
                    continue
            greys.append(1.0 if rng.uniform() < grey else 0.0)
            strands.append(np.array(pts))
            continue
        # Pulled back with a middle parting: over the crown and the temple, down over the top of
        # the ear, and round the back of the head to the nape where it is gathered. Long hair
        # dressed close to the head, not a cap (Iria, 16-12; Strabo III 3, 7).
        g = nape + left * rng.normal(0, 0.006) + up * rng.normal(0, 0.004)
        ug = (g - C) / np.linalg.norm(g - C)
        side = 1.0 if (d0 @ left) >= 0 else -1.0
        fb = float(np.clip((u0 @ fwd + 0.6) / 1.4, 0, 1))
        ue = left * side * (0.75 + 0.2 * fb) - up * rng.uniform(0.05, 0.3) \
            + fwd * (-0.75 + 0.55 * fb + rng.normal(0, 0.12))
        ue = ue / np.linalg.norm(ue)
        w = u0 + ue + up * (0.3 + 1.0 * max(0.0, float(u0 @ up)))
        w /= np.linalg.norm(w)
        path = _arc(u0, w, 0.12) + _arc(w, ue, 0.12) + _arc(ue, ug, 0.12)
        n1 = len(_arc(u0, w, 0.12)) + len(_arc(w, ue, 0.12))
        wob = rng.normal(0, 0.0012, 3)
        for s_, u in enumerate(path):
            t = (s_ + 1) / len(path)
            # full over the head, drawn in only towards the gathering point
            k_ = 1.0 if s_ < n1 else 1.0 - 0.7 * ((s_ - n1 + 1) / max(1, len(path) - n1)) ** 2
            rise = min(1.0, (s_ + 1) / 8.0)          # thin over the forehead, full at the crown: no brim
            rise = rise * rise * (3 - 2 * rise)
            # on the real head surface (the fitted ellipsoid sinks under the forehead and the
            # strands dived into the skin and came out again as stubble)
            p = C + u * (max(skin_r(u), float(np.linalg.norm(_skull_push_one(C + u * 0.2, C, ax, radii, 0.0,
                                                                              project=True) - C)) - 0.004)
                         + 0.0012 + off * k_ * rise)
            pts.append(p + wob * math.sin(math.pi * t) * rise)
        if style == "bun":
            # wound round a knot at the nape: a spiral that grows and turns back on itself
            bc = nape - fwd * 0.016 - up * 0.004
            a_, b_ = left, up
            ph = rng.uniform(0, 2 * math.pi)
            r0b = rng.uniform(0.006, 0.012)
            turns = rng.uniform(1.3, 2.2)
            nb = 26
            for s in range(1, nb + 1):
                t = s / nb
                ang = ph + 2 * math.pi * turns * t
                rad = r0b + 0.026 * math.sin(math.pi * min(1.0, t * 1.1)) + rng.normal(0, 0.0008)
                dep = 0.011 * math.sin(math.pi * t) + rng.normal(0, 0.001)
                p = bc + (a_ * math.cos(ang) + b_ * math.sin(ang)) * rad - fwd * dep
                if s <= 3:
                    p = pts[-1] + (p - pts[-1]) * (s / 3)
                pts.append(p)
            greys.append(1.0 if rng.uniform() < grey else 0.0)
            strands.append(np.array(pts))
            continue
        # tail
        tl = ((tail if tail is not None else 0.07) if style == "tied" else length) * rng.uniform(0.85, 1.05)
        tl = min(tl, tail_len - 0.005)
        nseg = max(3, int(tl / 0.01))
        ph = rng.uniform(0, 2 * math.pi)
        rr = math.sqrt(rng.uniform())
        strand3 = rng.integers(0, 3)
        base = pts[-1].copy()
        for s in range(1, nseg + 1):
            t = s / nseg
            centre, tang = tail_at(s * tl / nseg)
            side_v = left - tang * (left @ tang)
            side_v /= np.linalg.norm(side_v)
            out_v = np.cross(tang, side_v)
            if style == "plait":
                w = 0.016 * (1 - 0.45 * t)
                k = 2 * math.pi * (s * 0.01 / 0.045) + strand3 * 2 * math.pi / 3
                off2 = side_v * (w * 0.9 * math.sin(k)) + out_v * (w * 0.45 * math.sin(2 * k)) \
                    + (side_v * math.cos(ph) + out_v * math.sin(ph)) * rr * w * 0.45
            else:
                w = 0.012 + 0.012 * t
                off2 = (side_v * math.cos(ph) + out_v * math.sin(ph)) * rr * w
            p = centre + off2
            if s == 1:
                p = 0.5 * (p + base)
            if p[2] < C[2] - 0.08:
                p = out_of_body(prof, p, 0.004)
            pts.append(p)
        greys.append(1.0 if rng.uniform() < grey else 0.0)
        strands.append(np.array(pts))
    mat = mat_hair(colour[0], colour[1], grey)
    ob = curves_object("hair", strands, (0.00016, 0.00006) if style == "loose" else (0.00022, 0.00008), mat,
                       greys if grey > 0 else None)
    extras = []
    if style in ("tied", "plait", "bun"):
        # The tie at the nape: a few turns of woollen band (cinta) or cord.
        col = np.asarray(band if band is not None else (0.30, 0.12, 0.06), float)
        buf = creatures.Buf()
        for dd, rad in ((0.014, 0.015),) + (((min(length, tail_len) * 0.93, 0.010),) if style == "plait" else ()):
            c0, tg = tail_at(dd)
            sv = left - tg * (left @ tg)
            sv /= np.linalg.norm(sv)
            ov = np.cross(tg, sv)
            ring = [c0 + (sv * math.cos(t) + ov * math.sin(t)) * rad for t in np.linspace(0, 2 * math.pi, 17)]
            creatures.loft(buf, ring, np.full(17, 0.006), np.full(17, 0.004), 0, col, sides=6, ref=tuple(tg),
                           cap0=False, cap1=False)
        v, f, _m, c = buf.arrays()
        extras.append(mesh_object("hair_tie", v, f, mat_wool("tie", col), c, subsurf=1))
    return ob, extras


def _skull_push_one(p, C, ax, radii, off, project=False):
    """Put p on the skull ellipsoid grown by `off` (project=True) or only push it out if inside."""
    fwd, up, left = ax
    rx, ry, rzb, rzf = radii
    d = p - C
    lx, ly, lz = d @ left, d @ up, d @ fwd
    rz = rzf if lz > 0 else rzb
    ly_ = ly * 0.7 if ly < 0 else ly
    k = math.sqrt((lx / (rx + off)) ** 2 + (ly_ / (ry + off)) ** 2 + (lz / (rz + off)) ** 2)
    if project or k < 1:
        s = 1 / max(k, 1e-6)
        return C + left * lx * s + up * ly * s + fwd * lz * s
    return p


def band_round_head(fig, colour, width=0.015):
    """A woollen band round the head at the hairline (to keep the hair off the face)."""
    C, (fwd, up, left), radii = head_frame(fig)
    buf = creatures.Buf()
    pts = []
    for t in np.linspace(0, 2 * math.pi, 41):
        u = fwd * math.cos(t) + left * math.sin(t)
        tilt = up * (0.035 + 0.02 * math.cos(t))   # across the top of the forehead, lower at the nape
        p = C + tilt + u * 0.15
        p = _skull_push_one(p, C, (fwd, up, left), radii, 0.010, project=True)
        pts.append(p)
    creatures.loft(buf, pts, np.full(41, 0.003), np.full(41, width / 2), 0, np.asarray(colour, float), sides=6,
                   ref=tuple(up), cap0=False, cap1=False)
    v, f, _m, c = buf.arrays()
    return mesh_object("band", v, f, mat_wool("band", colour), c, subsurf=1)


def brow_arc(fig, key, s, n=13):
    """Points along the brow above one eye (inner end t=-0.35 to outer t=1)."""
    fwd, up, left = fig.head_axes()
    e = fig.lm[key]
    ts = np.linspace(-0.35, 1.0, n)
    return ts, [e + left * s * (0.006 + 0.024 * t) + up * (0.017 + 0.006 * math.sin(math.pi * (t + 0.35) / 1.35)
                                                         - 0.004 * t) + fwd * 0.02 for t in ts]


def brows(fig, colour, rng, density=1.0, grey=0.0):
    fwd, up, left = fig.head_axes()
    strands = []
    for key, s in (("eye_l", 1), ("eye_r", -1)):
        ts, arc = brow_arc(fig, key, s)
        A = np.array(arc)
        # brow region on the skin: close to the arc (ignoring depth)
        d = fig.V[:, None, :] - A[None]
        dl = np.abs(d @ left)
        du = np.abs(d @ up)
        df = np.abs(d @ fwd)
        w = np.exp(-0.5 * ((du / 0.0045) ** 2 + (df / 0.02) ** 2)) * (dl < 0.008)
        wmax = w.max(1)
        tidx = w.argmax(1)
        mask = np.zeros(len(fig.V), bool)
        mask[fig.body_ids] = wmax[fig.body_ids] > 0.15
        P, N = sample_surface(fig.V, fig.body_faces, mask, int(900 * density), rng)
        for p, nrm in zip(P, N):
            j = np.argmin(np.linalg.norm(A - p, axis=1))
            t = ts[j]
            if rng.uniform() > np.exp(-0.5 * (((p - A[j]) @ up) / 0.004) ** 2):
                continue
            if t > 0.8 and rng.uniform() < (t - 0.8) * 3:
                continue
            dirn = left * s * (0.8 + 0.2 * t) + up * (0.5 - 0.8 * max(t, 0))
            dirn = dirn - nrm * (dirn @ nrm)
            dirn /= np.linalg.norm(dirn)
            L = rng.uniform(0.004, 0.007)
            strands.append(np.array([p - nrm * 0.0003, p + dirn * L * 0.5 + nrm * 0.0007, p + dirn * L + nrm * 0.0003]))
    mat = mat_hair(colour[0], colour[1], grey, name="brow")
    return curves_object("brows", strands, (0.00018, 0.00006), mat,
                         [1.0 if rng.uniform() < grey else 0.0 for _ in strands] if grey > 0 else None)


def beard(fig, colour, rng, length=0.015, n=5000, grey=0.0, moustache=True):
    fwd, up, left = fig.head_axes()
    C, ax, radii = head_frame(fig)
    m = fig.lm["mouth"]
    d = fig.V - C
    r = np.linalg.norm(d, axis=1)
    u = d / np.maximum(r[:, None], 1e-9)
    y, f, x = u @ up, u @ fwd, u @ left
    dm = fig.V - m
    ly, lf, lx = dm @ up, dm @ fwd, dm @ left
    lipzone = (np.abs(lx) < 0.026) & (ly > -0.008) & (ly < 0.008) & (lf > -0.02)
    jaw = (y < -0.18) & (f > -0.45) & (r < 0.16) & (ly < 0.02) & (fig.V[:, 2] > fig.lm["mouth"][2] - 0.10)
    upper = (ly > 0.006) & (ly < 0.022) & (np.abs(lx) < 0.03) & (lf > -0.01) if moustache else np.zeros(len(r), bool)
    cheek = (ly < 0.03) & (ly > -0.01) & (np.abs(lx) > 0.035) & (np.abs(lx) < 0.07) & (lf < 0.0) & (f > -0.3)
    mask = np.zeros(len(fig.V), bool)
    sel = (jaw | upper | cheek) & ~lipzone
    mask[fig.body_ids] = sel[fig.body_ids]
    P, N = sample_surface(fig.V, fig.body_faces, mask, n, rng)
    strands = []
    for p, nrm in zip(P, N):
        g = np.array([0, 0, -1.0])
        tang = g - nrm * (g @ nrm)
        tn = np.linalg.norm(tang)
        tang = tang / tn if tn > 1e-6 else g
        L = length * rng.uniform(0.5, 1.2)
        dirn = 0.55 * tang + 0.45 * nrm + rng.normal(0, 0.25, 3)
        dirn /= np.linalg.norm(dirn)
        q1 = p + dirn * L * 0.5
        q2 = q1 + (0.7 * tang + 0.3 * dirn) * L * 0.5
        strands.append(np.array([p - nrm * 0.0005, q1, q2]))
    mat = mat_hair(colour[0], colour[1], grey, name="beard")
    return curves_object("beard", strands, (0.00012, 0.00005), mat,
                         [1.0 if rng.uniform() < grey else 0.0 for _ in strands] if grey > 0 else None)


# ----------------------------------------------------------------------------- wool and garments
def mat_wool(name, colour, weave=1.0, fade=0.0):
    """Coarse wool: uneven colour (patchy plant dye, paler where it is worn: `fade` 0..1), hairy
    sheen and a visible weave."""
    m, nt, bsdf = build.mat_nodes(name)
    L = nt.links
    tc = nt.nodes.new("ShaderNodeTexCoord")
    colour = tuple(float(c) for c in colour)
    a = nt.nodes.new("ShaderNodeVertexColor")
    a.layer_name = "col"
    n1 = build.noise(nt, 18.0, 5, 0.6, tc.outputs["Object"])
    grey_ = sum(colour) / 3
    dull = tuple(0.55 * c + 0.45 * grey_ for c in colour)          # dye taken unevenly
    pale = tuple(min(1.0, (0.5 * c + 0.5 * grey_) * (1.35 + 0.5 * fade)) for c in colour)
    r0 = build.ramp(nt, n1.outputs["Fac"], [(0.3, tuple(c * 0.82 for c in colour)), (0.7, tuple(c * 1.12 for c in colour))])
    n2 = build.noise(nt, 2.2, 3, 0.55, tc.outputs["Object"])
    r = build.ramp(nt, n2.outputs["Fac"], [(0.35, (0, 0, 0)), (0.65, (1, 1, 1))])
    mx = nt.nodes.new("ShaderNodeMix")
    mx.data_type = "RGBA"
    mx.inputs[7].default_value = (dull if fade <= 0 else pale) + (1,)
    mx.inputs[0].default_value = 0.0
    fm = nt.nodes.new("ShaderNodeMath")
    fm.operation = "MULTIPLY"
    fm.inputs[1].default_value = 0.45 + 0.4 * fade
    nt.links.new(r.outputs["Color"], fm.inputs[0])
    nt.links.new(fm.outputs[0], mx.inputs[0])
    nt.links.new(r0.outputs["Color"], mx.inputs[6])
    r = type("R", (), {"outputs": {"Color": mx.outputs[2]}})()
    # Vertex colour (white where not painted) multiplies the base, for borders and stains.
    mm = nt.nodes.new("ShaderNodeMix")
    mm.data_type = "RGBA"
    mm.blend_type = "MULTIPLY"
    mm.inputs["Factor"].default_value = 0.0
    L.new(r.outputs["Color"], mm.inputs[6])
    L.new(a.outputs["Color"], mm.inputs[7])
    L.new(mm.outputs[2], bsdf.inputs["Base Color"])
    m["vc"] = mm.name
    bsdf.inputs["Roughness"].default_value = 0.92
    bsdf.inputs["Sheen Weight"].default_value = 0.4
    bsdf.inputs["Sheen Roughness"].default_value = 0.5
    bsdf.inputs["Sheen Tint"].default_value = tuple(min(1.0, (0.4 * c + 0.6 * grey_) * 2.2) for c in colour) + (1,)
    w1 = nt.nodes.new("ShaderNodeTexWave")
    w1.inputs["Scale"].default_value = 260.0 * weave
    w1.inputs["Distortion"].default_value = 1.5
    w1.bands_direction = "Z"
    L.new(tc.outputs["Object"], w1.inputs["Vector"])
    w2 = nt.nodes.new("ShaderNodeTexWave")
    w2.inputs["Scale"].default_value = 260.0 * weave
    w2.inputs["Distortion"].default_value = 1.5
    w2.bands_direction = "X"
    L.new(tc.outputs["Object"], w2.inputs["Vector"])
    fz = build.noise(nt, 900.0, 3, 0.7, tc.outputs["Object"])
    s1 = nt.nodes.new("ShaderNodeMath")
    s1.operation = "MULTIPLY"
    L.new(w1.outputs["Fac"], s1.inputs[0])
    L.new(w2.outputs["Fac"], s1.inputs[1])
    s2 = nt.nodes.new("ShaderNodeMath")
    s2.operation = "ADD"
    L.new(s1.outputs[0], s2.inputs[0])
    L.new(fz.outputs["Fac"], s2.inputs[1])
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.35
    bump.inputs["Distance"].default_value = 0.0012
    L.new(s2.outputs[0], bump.inputs["Height"])
    L.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def use_vertex_colour(mat):
    mm = mat.node_tree.nodes[mat["vc"]]
    mm.inputs["Factor"].default_value = 1.0


def mat_leather(name, colour, rough=0.7):
    m, nt, bsdf = build.mat_nodes(name)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    n1 = build.noise(nt, 30.0, 6, 0.65, tc.outputs["Object"])
    r = build.ramp(nt, n1.outputs["Fac"], [(0.3, tuple(c * 0.7 for c in colour)), (0.75, tuple(c * 1.2 for c in colour))])
    nt.links.new(r.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    n2 = build.noise(nt, 400.0, 4, 0.6, tc.outputs["Object"])
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    bump.inputs["Distance"].default_value = 0.001
    nt.links.new(n2.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def stretch_skirt(f, hem_y_frac=1.0, flare=1.0):
    """Edit of the rest mesh before posing: lengthen (hem_y_frac > 1) and flare the skirt helper.
    f: shaped figure dict (decimetres, Y up)."""
    V = f["V"]
    ids = humano.group_verts("helper-skirt")
    top = V[ids, 1].max()
    y = V[ids, 1]
    t = (top - y) / (top - y.min())
    V[ids, 1] = top - (top - y) * hem_y_frac
    cx = V[ids, 0].mean() * 0
    cz = V[ids, 2].mean()
    k = 1 + (flare - 1) * t
    V[ids, 0] = cx + (V[ids, 0] - cx) * k
    V[ids, 2] = cz + (V[ids, 2] - cz) * k


def garment(fig, name, colour, rng, sleeve=0.45, neck_drop=0.30, hem=None, skirt=True, offset=0.004,
            fold=1.0, belt_z=None, border=None, border_w=0.05, thickness=0.003, tunic_top=True,
            hang_iters=20, blouse_depth=0.016, fade=0.0):
    """Dress or tunic from the tights (torso, sleeves) and skirt helpers of the base mesh.
    sleeve: fraction of the upper arm covered; neck_drop: depth of the round neckline (dm in the
    base mesh); hem: lowest height (m, Blender) kept, None = all of the skirt helper."""
    Vr = fig.mh["V_rest"]
    nk = humano._joint(Vr, "neck01____head")
    sh = humano._joint(Vr, "upperarm01.L____head")
    el = humano._joint(Vr, "lowerarm01.L____head")
    xs = abs(sh[0]) + sleeve * (abs(el[0]) - abs(sh[0]))
    sk_ids = humano.group_verts("helper-skirt")
    sk_top = Vr[sk_ids, 1].max()
    faces = []
    hip = humano._joint(Vr, "upperleg01.L____head")
    for gname in ("body",) + (("helper-skirt",) if skirt else ()):
        for fc in humano.group_faces(gname):
            P = Vr[fc]
            if gname == "body":
                # The top: a shell over the torso and the upper arms, from the hips to a round
                # neckline (lower at the front), and no further down the arm than `sleeve`.
                if not tunic_top:
                    continue
                if P[:, 1].min() < (hip[1] + 0.3 if skirt else hip[1] - 0.5):
                    continue
                if (np.abs(P[:, 0]) > xs).any():
                    continue
                drop = neck_drop * np.clip(P[:, 2] / 0.9, 0, 1)
                if (P[:, 1] > nk[1] - 0.05 - drop).any():
                    continue
            faces.append(fc)
    V = fig.V
    Vg, F, _c, ids = compact(V, faces)
    N = vertex_normals(Vg, F)
    # Ease and folds: offset along the normal, with vertical folds that deepen down the skirt.
    rest = Vr[ids]
    theta = np.arctan2(rest[:, 0], rest[:, 2])
    hz = Vg[:, 2]
    zt = fig.conv(np.array([0, sk_top, 0]))[2]
    depth = np.clip((zt - hz) / max(zt - hz.min(), 1e-6), 0, 1)
    ph1, ph2 = rng.uniform(0, 6.28, 2)
    folds = fold * (0.004 + 0.022 * depth) * (0.6 * np.sin(7 * theta + ph1) + 0.4 * np.sin(13 * theta + ph2)
                                              + 0.25 * np.sin(23 * theta + 2 * ph1))
    folds = np.maximum(folds, -0.6 * (0.004 + 0.022 * depth))
    # Coarse wool does not follow the body like knitwear: a little ease and soft vertical folds on
    # the torso too, then the hollows (under the bust, the waist, the small of the back) are bridged
    # by relaxing the surface outwards only, so the cloth hangs from the shoulders and the chest.
    top_fold = fold * 0.006 * (1 - depth) * np.clip((Vg[:, 2] - (belt_z if belt_z is not None else zt)) / 0.25 + 1.0, 0, 1)
    off = offset + 0.004 * (1 - depth) + folds + 0.006 * depth \
        + top_fold * np.maximum(0.0, np.sin(5 * theta + ph2) + 0.3 * np.sin(11 * theta + ph1))
    body = Vg.copy()
    Vg = Vg + N * off[:, None]
    Vg = relax_out(Vg, F, N, iters=hang_iters, rate=0.5)
    if belt_z is not None:
        # The sash pulls the cloth in, and the wool bags out over it.
        k = np.exp(-0.5 * ((hz - belt_z) / 0.02) ** 2)
        blouse = np.exp(-0.5 * ((hz - belt_z - 0.04) / 0.028) ** 2)
        Vg = body + (Vg - body) * (1 - 0.85 * k)[:, None] + N * (blouse_depth * blouse)[:, None]
    if hem is not None:
        keep = [f for f in F if (Vg[f][:, 2] >= hem).all()]
        Vg, F, _c, _ids = compact(Vg, keep)
        depth = depth[_ids]
        rest = rest[_ids]
    Vg, loops = hem_edges(Vg, F)
    cols = None
    mat = mat_wool(name, colour, fade=fade)
    roll(name + "_hem", Vg, loops, mat)
    if border is not None:
        # A woven border at the hem.
        zmin = Vg[:, 2].min()
        cols = np.ones((len(Vg), 3))
        bsel = Vg[:, 2] < zmin + border_w
        cols[bsel] = np.asarray(border) / np.maximum(np.asarray(colour), 1e-3)
        use_vertex_colour(mat)
    return mesh_object(name, Vg, F, mat, cols, subsurf=1, solidify=thickness)


def relax_out(V, F, N, iters=30, rate=0.6):
    """Laplacian relaxation that never moves a vertex inwards (along its normal N): the surface
    bridges hollows like cloth hung over them, without sinking into the body."""
    if iters <= 0:
        return V
    E = []
    for f in F:
        for i in range(len(f)):
            E.append((f[i], f[(i + 1) % len(f)]))
    E = np.array(E)
    a, b = np.concatenate([E[:, 0], E[:, 1]]), np.concatenate([E[:, 1], E[:, 0]])
    deg = np.bincount(a, minlength=len(V)).astype(float)
    deg[deg == 0] = 1
    V = V.copy()
    V0 = V.copy()
    # open edges (neckline, sleeves, hem) stay where they are
    pin = np.zeros(len(V), bool)
    for loop in boundary_loops(F):
        pin[list(loop)] = True
    for _ in range(iters):
        acc = np.zeros_like(V)
        np.add.at(acc, a, V[b])
        d = (acc / deg[:, None] - V) * rate
        d[pin] = 0.0
        V = V + d
        dv = V - V0
        dn = (dv * N).sum(1)
        V = V - N * np.minimum(dn, 0.0)[:, None]      # never inside the first, eased surface
        # and never more than a few centimetres off it, along the normal or across
        dv = V - V0
        ln = np.linalg.norm(dv, axis=1)
        k = np.minimum(1.0, 0.025 / np.maximum(ln, 1e-9))
        V = V0 + dv * k[:, None]
    return V


def boundary_loops(F):
    """Ordered loops of boundary vertices of a face list."""
    from collections import defaultdict
    cnt = defaultdict(int)
    for f in F:
        for k in range(len(f)):
            e = (f[k], f[(k + 1) % len(f)])
            cnt[tuple(sorted(e))] += 1
    adj = defaultdict(list)
    for (a, b), c in cnt.items():
        if c == 1:
            adj[a].append(b)
            adj[b].append(a)
    loops, seen = [], set()
    for start in list(adj):
        if start in seen:
            continue
        loop, prev, cur = [start], None, start
        seen.add(start)
        while True:
            nxt = [x for x in adj[cur] if x != prev and x not in seen]
            if not nxt:
                break
            prev, cur = cur, nxt[0]
            loop.append(cur)
            seen.add(cur)
        if len(loop) > 4:
            loops.append(loop)
    return loops


def hem_edges(V, F, iters=6, keep_z=False):
    """Even out the ragged open edges left by cutting along faces: each boundary loop is smoothed
    along itself (Laplacian), and the next ring of vertices is pulled along with it."""
    V = V.copy()
    loops = boundary_loops(F)
    for loop in loops:
        L = np.array(loop)
        for _ in range(iters):
            P = V[L]
            Q = 0.5 * P + 0.25 * (np.roll(P, 1, 0) + np.roll(P, -1, 0))
            if keep_z:
                Q[:, 2] = P[:, 2]
            V[L] = Q
    return V, loops


def roll(name, V, loops, mat, r=0.0035):
    """A rolled, sewn hem along each open edge."""
    buf = creatures.Buf()
    for loop in loops:
        P = V[np.array(loop + loop[:1])]
        if len(P) < 5:
            continue
        creatures.loft(buf, P, np.full(len(P), r), np.full(len(P), r * 0.8), 0, (1, 1, 1), sides=6,
                       ref=(0, 0, 1), cap0=False, cap1=False)
    v, f, _m, _c = buf.arrays()
    return mesh_object(name, v, f, mat, None, subsurf=1)


def drape(fig, name, colour, rng, z_top, z_bot, gap_deg=70.0, gap_centre_deg=-20.0, offset=0.018, fold=1.0,
          edge=None, pin_side=-1):
    """A cloak (sayo or manto) hanging from the neck over the shoulders and arms: a sheet on the
    convex outline of the body at each height, open at the front."""
    Vb = fig.V[fig.body_ids]
    neck = fig.joint("neck01____head")
    cx, cy = neck[0], neck[1] + 0.01
    nz, na = 40, 72
    zs = np.linspace(z_top, z_bot, nz)
    ang = np.linspace(-math.pi, math.pi, na, endpoint=False)
    dx, dy = Vb[:, 0] - cx, Vb[:, 1] - cy
    a_v = np.arctan2(dx, -dy)            # 0 = front (-Y), +pi/2 = the figure's left (+X)
    r_v = np.hypot(dx, dy)
    R = np.zeros((nz, na))
    for i, z in enumerate(zs):
        sel = (Vb[:, 2] > z - 0.035) & (Vb[:, 2] < z + 0.035)
        if not sel.any():
            R[i] = R[i - 1] if i else 0.08
            continue
        for j, a in enumerate(ang):
            da = np.abs(np.angle(np.exp(1j * (a_v[sel] - a))))
            k = da < 0.35
            R[i, j] = (r_v[sel][k] * np.cos(da[k])).max() if k.any() else 0.0
    # The sheet does not follow hollows: running max downwards (it hangs from the shoulders)
    for i in range(1, nz):
        R[i] = np.maximum(R[i], R[i - 1] * 0.90)
    # smooth over angle
    for _ in range(3):
        R = 0.5 * R + 0.25 * (np.roll(R, 1, 1) + np.roll(R, -1, 1))
    gc = math.radians(gap_centre_deg)
    order = np.argsort(np.angle(np.exp(1j * (ang - gc - math.pi))))
    ang_o = ang[order]
    cols_j = list(range(na))
    nc = na
    ph = rng.uniform(0, 6.28, 2)
    V, cols = [], []
    for i, z in enumerate(zs):
        t = i / (nz - 1)
        # The opening: narrow at the pin by the neck, wider below, so the free edges run
        # diagonally across the chest. The columns are squeezed into what is left.
        gh = math.radians(gap_deg * (0.35 + 0.65 * min(1.0, t * 2.5))) / 2
        a_lo, a_hi = gc + gh, gc + 2 * math.pi - gh
        for j in range(nc):
            a = a_lo + (a_hi - a_lo) * j / (nc - 1)
            jj = int(np.argmin(np.abs(np.angle(np.exp(1j * (ang - a))))))
            rr = R[i, jj] + offset + fold * (0.004 + 0.035 * t) * (0.6 * math.sin(7 * a + ph[0]) + 0.4 * math.sin(13 * a + ph[1]))
            V.append([cx + rr * math.sin(a), cy - rr * math.cos(a), z - 0.01 * t * math.cos(3 * a)])
            c = np.ones(3)
            if edge is not None and (j < 3 or nc - 1 - j < 3):
                c = np.asarray(edge) / np.maximum(np.asarray(colour), 1e-3)
            cols.append(c)
    F = []
    for i in range(nz - 1):
        for j in range(nc - 1):
            a0 = i * nc + j
            F.append([a0, a0 + 1, a0 + nc + 1, a0 + nc])
    mat = mat_wool(name, colour)
    if edge is not None:
        use_vertex_colour(mat)
    return mesh_object(name, np.array(V), F, mat, np.array(cols), subsurf=2, solidify=0.004)


# ----------------------------------------------------------------------------- props
def _resample(pts, n):
    pts = np.asarray(pts, float)
    seg = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    t = np.concatenate([[0], np.cumsum(seg)])
    u = np.linspace(0, t[-1], n)
    return np.stack([np.interp(u, t, pts[:, k]) for k in range(3)], 1)


def lay_on(fig, pts, names=("cloak", "dress", "body"), off=0.004, n=48, smooth=2, level=False):
    """Lay a strap or cord on the outermost layer of the figure: each point of the resampled
    path is replaced by the first hit of a ray shot inward from outside (towards the spine, from
    above over the shoulders), lifted by `off` along the surface normal. The garments hang and
    blouse away from the body, so a path built from the body profile alone ends up under the
    cloth. level=True: horizontal rays (a brooch at the neck, where a ray from above would hit
    the chin). Returns (points, normals)."""
    from mathutils import Vector
    from mathutils.bvhtree import BVHTree
    dg = bpy.context.evaluated_depsgraph_get()
    trees = [BVHTree.FromObject(bpy.data.objects[nm], dg) for nm in names if nm in bpy.data.objects]
    P = _resample(pts, n)
    axis_y = fig.joint("spine03____head")[1]
    z_sh = fig.joint("upperarm01.L____head")[2]
    out, nor = [], []
    for p in P:
        c = np.array([0.0, axis_y, p[2] if level else min(p[2], z_sh - 0.14)])
        d = p - c
        d /= max(np.linalg.norm(d), 1e-9)
        o = c + d * 0.9
        best = None
        for t in trees:
            loc, nrm, _i, dist = t.ray_cast(Vector(o), Vector(-d), 1.0)
            if loc is not None and (best is None or dist < best[2]):
                best = (np.array(loc), np.array(nrm), dist)
        if best is None:
            out.append(p)
            nor.append(d)
            continue
        q, nn, _ = best
        if np.dot(nn, d) < 0:
            nn = -nn
        out.append(q + nn * off)
        nor.append(nn)
    out, nor = np.array(out), np.array(nor)
    # bridge the folds: a strap under tension does not follow every hollow of the cloth
    c0 = np.stack([np.zeros(len(out)), np.full(len(out), axis_y),
                   out[:, 2] if level else np.minimum(out[:, 2], z_sh - 0.14)], 1)
    r = np.linalg.norm(out - c0, axis=1)
    for _ in range(smooth):
        rm = np.maximum(r, np.maximum(np.roll(r, 1), np.roll(r, -1)))
        rm[0], rm[-1] = r[0], r[-1]
        out = c0 + (out - c0) * (rm / np.maximum(r, 1e-9))[:, None]
        r = rm
    for _ in range(smooth):
        out[1:-1] = 0.5 * out[1:-1] + 0.25 * (out[:-2] + out[2:])
    return out, nor


def ribbon(name, P, N, width, thick, mat, cols=None):
    """A flat strap along P lying on normals N (leather straps, woven bands)."""
    P, N = np.asarray(P, float), np.asarray(N, float)
    T = np.gradient(P, axis=0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    S = np.cross(T, N)
    S /= np.maximum(np.linalg.norm(S, axis=1, keepdims=True), 1e-9)
    Nn = np.cross(S, T)
    V = []
    for p, s, nn in zip(P, S, Nn):
        for a, b in ((-1, 0), (1, 0), (1, 1), (-1, 1)):
            V.append(p + s * width / 2 * a + nn * thick * b)
    F = []
    for i in range(len(P) - 1):
        for k in range(4):
            a0, a1 = 4 * i + k, 4 * i + (k + 1) % 4
            F.append([a0, a1, a1 + 4, a0 + 4])
    F.append([3, 2, 1, 0])
    j = 4 * (len(P) - 1)
    F.append([j, j + 1, j + 2, j + 3])
    return mesh_object(name, np.array(V), F, mat, cols, subsurf=1)


def props_object(name, buf, mats):
    v, f, mi, c = buf.arrays()
    return build.new_mesh_object(name, v, f, mats=mats, mat_idx=mi, colors=c)


def ring_at(fig, z, off=0.01, n=40, sel_ids=None):
    """Outline of the body at height z (a closed loop), pushed out by `off`."""
    if sel_ids is None:
        # the trunk only: leave out the arms (outside the shoulders in the rest pose)
        Vr = fig.mh["V_rest"]
        shx = abs(humano._joint(Vr, "upperarm01.L____head")[0])
        sel_ids = fig.body_ids[np.abs(Vr[fig.body_ids, 0]) < 0.8 * shx]
    Vb = fig.V[sel_ids]
    sel = np.abs(Vb[:, 2] - z) < 0.015
    P = Vb[sel]
    c = P[:, :2].mean(0)
    pts = []
    for a in np.linspace(0, 2 * math.pi, n, endpoint=False):
        d = np.array([math.sin(a), -math.cos(a)])
        proj = (P[:, :2] - c) @ d
        da = np.abs(np.angle(np.exp(1j * (np.arctan2((P[:, 0] - c[0]), -(P[:, 1] - c[1])) - a))))
        k = da < 0.4
        r = proj[k].max() if k.any() else 0.1
        pts.append([c[0] + d[0] * (r + off), c[1] + d[1] * (r + off), z])
    return np.array(pts), c
