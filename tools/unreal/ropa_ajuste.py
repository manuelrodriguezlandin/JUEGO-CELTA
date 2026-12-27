"""The fit of the provisional clothes to Epic's mannequin, in plain Python (no numpy, no Unreal): the editor's Python
(tools/unreal/ropa_crear.py) and the cloud (tools/render/ropa_maniqui.py --comprobar) run the same code.

- move(points, src, dst): each vertex of a garment made over the stand-in (joints src) goes to the same place
  relative to the bones of the real mannequin (joints dst): along the nearest bones by the share of their length, and
  across them turned as the bone turns. Several bones share a vertex by distance, so the change is smooth.
- apply_rules(weights, z_cm, rules): the rules of the manifest on the skin weights of one vertex (bones folded into
  others, bones that give a share of their weight to another, the two thighs shared below the crotch, at most N bones).
- segment_weights(point, joints): skin weights from the distance to the bones, if the editor cannot transfer them
  from the body (the fallback; docs/tareas-pc.md 3.37).
Coordinates: centimetres in the mannequin's own space (looking along +Y, its left on +X, Z up).
"""
import math

# The heads of the bones that the garments are moved by; and the bones as segments between two heads.
JOINTS = ["pelvis", "spine_03", "spine_05", "neck_01", "head",
          "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
          "thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"]
SEGMENTS = [("pelvis", "spine_03"), ("spine_03", "spine_05"), ("spine_05", "neck_01"), ("neck_01", "head"),
            ("spine_05", "clavicle_l"), ("clavicle_l", "upperarm_l"), ("upperarm_l", "lowerarm_l"), ("lowerarm_l", "hand_l"),
            ("spine_05", "clavicle_r"), ("clavicle_r", "upperarm_r"), ("upperarm_r", "lowerarm_r"), ("lowerarm_r", "hand_r"),
            ("pelvis", "thigh_l"), ("thigh_l", "calf_l"), ("calf_l", "foot_l"),
            ("pelvis", "thigh_r"), ("thigh_r", "calf_r"), ("calf_r", "foot_r")]
# The bone that owns each segment (for segment_weights).
SEGMENT_BONE = {("pelvis", "spine_03"): "spine_01", ("spine_03", "spine_05"): "spine_03", ("spine_05", "neck_01"): "spine_05",
                ("neck_01", "head"): "neck_01", ("pelvis", "thigh_l"): "pelvis", ("pelvis", "thigh_r"): "pelvis",
                ("spine_05", "clavicle_l"): "spine_05", ("spine_05", "clavicle_r"): "spine_05"}
FAR_CM = 6.0      # the softness of the share between bones: within this of the nearest, a bone still counts


def _sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _add(a, b, k=1.0):
    return (a[0] + k * b[0], a[1] + k * b[1], a[2] + k * b[2])


def _dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _norm(a):
    return math.sqrt(_dot(a, a))


def _turn(u, v):
    """The rotation (3x3, rows) that takes the direction u to v by the shortest way."""
    nu, nv = _norm(u), _norm(v)
    if nu < 1e-9 or nv < 1e-9:
        return ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    u = (u[0] / nu, u[1] / nu, u[2] / nu)
    v = (v[0] / nv, v[1] / nv, v[2] / nv)
    axis = _cross(u, v)
    s = _norm(axis)
    c = _dot(u, v)
    if s < 1e-9:
        return ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    x, y, z = axis[0] / s, axis[1] / s, axis[2] / s
    C = 1.0 - c
    return ((c + x * x * C, x * y * C - z * s, x * z * C + y * s),
            (y * x * C + z * s, c + y * y * C, y * z * C - x * s),
            (z * x * C - y * s, z * y * C + x * s, c + z * z * C))


def _apply(R, v):
    return (_dot(R[0], v), _dot(R[1], v), _dot(R[2], v))


class Fit:
    """The change from one skeleton to another (joints: name -> (x, y, z) in cm)."""

    def __init__(self, src, dst, ease_cm=0.0):
        self.parts = []
        for a, b in SEGMENTS:
            if a not in src or b not in src or a not in dst or b not in dst:
                continue
            sa, sb, da, db = tuple(src[a]), tuple(src[b]), tuple(dst[a]), tuple(dst[b])
            d = _sub(sb, sa)
            self.parts.append(dict(a=sa, d=d, dd=max(_dot(d, d), 1e-9), da=da, ddst=_sub(db, da),
                                   R=_turn(d, _sub(db, da)), bone=SEGMENT_BONE.get((a, b), a)))
        self.ease = ease_cm
        if not self.parts:
            raise ValueError("no hay huesos en comun entre los dos esqueletos")

    def nearest(self, p):
        """(distance, t, foot of the perpendicular, part) of every bone, nearest first."""
        out = []
        for part in self.parts:
            t = min(1.0, max(0.0, _dot(_sub(p, part["a"]), part["d"]) / part["dd"]))
            q = _add(part["a"], part["d"], t)
            out.append((_norm(_sub(p, q)), t, q, part))
        out.sort(key=lambda x: x[0])
        return out

    def move(self, p):
        near = self.nearest(p)
        d0 = near[0][0]
        acc, wsum = (0.0, 0.0, 0.0), 0.0
        for dist, t, q, part in near:
            if dist > d0 + 3.0 * FAR_CM:
                break
            w = math.exp(-(dist - d0) / FAR_CM)
            off = _sub(p, q)
            if self.ease and _norm(off) > 1e-6:
                off = _add(off, off, self.ease / _norm(off))
            moved = _add(_add(part["da"], part["ddst"], t), _apply(part["R"], off))
            acc = _add(acc, moved, w)
            wsum += w
        return (acc[0] / wsum, acc[1] / wsum, acc[2] / wsum)


def move(points, src, dst, ease_cm=0.0):
    fit = Fit(src, dst, ease_cm)
    return [fit.move(tuple(p)) for p in points]


def apply_rules(weights, z_cm, rules):
    """weights: bone -> weight of one vertex; z_cm its height on the stand-in. Returns the new dict."""
    fold = rules.get("juntar", {})
    half = rules.get("juntar_parte", {})
    out = {}
    for bone, w in weights.items():
        seen = 0
        while bone in fold and seen < 8:
            bone = fold[bone]
            seen += 1
        out[bone] = out.get(bone, 0.0) + w
    # bones that give only a share of their weight to another (the cloak half follows the forearm)
    for bone, (to, share) in half.items():
        if out.get(bone, 0.0) > 0.0:
            moved = out[bone] * share
            out[bone] -= moved
            out[to] = out.get(to, 0.0) + moved
    low = rules.get("falda_bajo_cm")
    if low is not None and z_cm < low:
        share = rules.get("falda_mezcla", 0.5)
        wl, wr = out.get("thigh_l", 0.0), out.get("thigh_r", 0.0)
        if wl + wr > 0:
            mid = 0.5 * (wl + wr)
            out["thigh_l"] = (1 - share) * wl + share * mid
            out["thigh_r"] = (1 - share) * wr + share * mid
    keep = sorted(((w, b) for b, w in out.items() if w > 1e-4), reverse=True)[:rules.get("max_huesos", 4)]
    total = sum(w for w, _b in keep) or 1.0
    return {b: w / total for w, b in keep}


def segment_weights(p, joints, fit=None):
    """Skin weights from the distance to the bones (the fallback when the body's cannot be transferred)."""
    fit = fit or Fit(joints, joints)
    near = fit.nearest(tuple(p))
    d0 = near[0][0]
    out = {}
    for dist, _t, _q, part in near:
        if dist > d0 + 3.0 * FAR_CM:
            break
        out[part["bone"]] = out.get(part["bone"], 0.0) + math.exp(-(dist - d0) / FAR_CM)
    total = sum(out.values())
    return {b: w / total for b, w in out.items()}
