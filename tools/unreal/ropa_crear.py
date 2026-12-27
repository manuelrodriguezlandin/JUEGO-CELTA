"""The clothes and the hair of the people, by script, over Epic's mannequin (docs/arte/biblia-visual.md 2.1 and 2.2).

Three skeletal meshes in /Game/Castro/Ropa on the skeleton of the mannequin, cut to its body: SK_Ropa_Hombre (short tunic,
belt, cloak with its brooch, hair, beard), SK_Ropa_Mujer (dress to the ankle, belt, cloak, hair) and SK_Ropa_Nina (tunic to the knee; the boys wear
the one of the men). Each with two LOD and the slots SLOTS, that ALethesPerson paints and shows: the
hair of the skull goes with the braid or with the tail, and with the band or without it.
Over them, until the real clothes (MetaHuman, U4): the painted mannequin is only what shows of arms, legs and face.

Run with tools/unreal/cabanas.ps1 -Solo Ropa (after tools/unreal/maniqui.ps1). Needs the plugin GeometryScripting (engine).
The pure part (garments) has no Unreal in it; "python tools/unreal/ropa_crear.py" cuts them on a body of cylinders and checks
them. Space of the mannequin: cm of a body 180 cm tall, it looks along +Y, its left is +X, Z up. Shapes: [RECONSTRUCCION].
"""
import math
import os
import sys

FOLDER = "/Game/Castro/Ropa"
BODIES = {"Hombre": "Manny", "Mujer": "Quinn", "Nina": "Quinn"}
SLOTS = ("Tunica", "Cinto", "Manto", "Pelo", "Trenza", "Coleta", "Cinta", "Barba", "Broche")  # LethesClothes::ESlot
# Hem of the tunic and of the cloak as a share of the way from the ankle (0) to the hip (1); how much it opens; the braid.
CUTS = {
    "Hombre": dict(hem=0.62, cloak=0.72, flare=0.16, fold=1.3, sleeve=0.80, braid=16.0),
    "Mujer": dict(hem=0.04, cloak=0.42, flare=0.30, fold=1.9, sleeve=1.12, braid=34.0),
    "Nina": dict(hem=0.50, cloak=0.60, flare=0.24, fold=1.4, sleeve=0.90, braid=24.0),
}
TORSO = ("pelvis", "spine_", "clavicle_")
UPPER_ARM = ("upperarm_",)
THIGH = ("thigh_",)


def lerp(a, b, t):
    return a + (b - a) * t


def smooth(a, b, x):
    t = max(0.0, min(1.0, (x - a) / float(b - a)))
    return t * t * (3.0 - 2.0 * t)


def away(p, q):
    return tuple(a - b for a, b in zip(p, q))


def dot(p, q):
    return sum(a * b for a, b in zip(p, q))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(v):
    long = math.sqrt(dot(v, v)) or 1.0
    return tuple(c / long for c in v)


class Body:
    """points: [(x, y, z)]; bones: the bone that moves each point most; joints: {bone: (x, y, z)} at rest."""

    def __init__(self, points, bones, joints):
        self.joints = joints
        self.torso = [p for p, b in zip(points, bones) if b.startswith(TORSO)]
        self.legs = [p for p, b in zip(points, bones) if b.startswith(THIGH)]
        self.head = [p for p, b in zip(points, bones) if b == "head"]
        self.arms = {side: [p for p, b in zip(points, bones) if b.startswith(UPPER_ARM + ("lowerarm_",)) and b.endswith("_" + side)] for side in "lr"}
        self.cap = [p for side in "lr" for p in self.arms[side] if p[2] > joints["upperarm_" + side][2] - 6.0]


def widest(points, middle, way, least=0.0):
    """How far the points reach that way from the middle (the plan of a cloth held taut round them)."""
    return max([least] + [(p[0] - middle[0]) * way[0] + (p[1] - middle[1]) * way[1] for p in points])


class Piece:
    """A garment: a grid of points (rows of columns) per call, all of one slot, with a colour (R how deep in a fold,
    G how near the hem) and for each point how it follows the skeleton: None, as the body nearest to it."""

    def __init__(self):
        self.points, self.uvs, self.shades, self.follows, self.triangles = [], [], [], [], []

    def grid(self, rows, outwards):
        """rows: lists of (point, uv, shade, follow); outwards(point) says which side is out."""
        first, wide = len(self.points), len(rows[0])
        for row in rows:
            for point, uv, shade, follow in row:
                self.points.append(point)
                self.uvs.append(uv)
                self.shades.append(shade)
                self.follows.append(follow)
        for r in range(len(rows) - 1):
            for c in range(wide - 1):
                a, b = first + r * wide + c, first + (r + 1) * wide + c
                for corners in ((a, a + 1, b + 1), (a, b + 1, b)):
                    p, q, s = (self.points[k] for k in corners)
                    face = cross(away(s, p), away(q, p))  # Unreal: the face looks along (C - A) x (B - A)
                    if dot(face, face) < 1.0e-8:
                        continue
                    centre = tuple(sum(t) / 3.0 for t in zip(p, q, s))
                    self.triangles.append(corners if dot(face, outwards(centre)) > 0.0 else (corners[0], corners[2], corners[1]))

    def normals(self):
        key = lambda p: tuple(int(round(c * 50.0)) for c in p)  # noqa: E731 - the two edges of a seam are one
        sums = {}
        for corners in self.triangles:
            p, q, s = (self.points[k] for k in corners)
            face = cross(away(s, p), away(q, p))
            for k in corners:
                old = sums.get(key(self.points[k]), (0.0, 0.0, 0.0))
                sums[key(self.points[k])] = tuple(a + b for a, b in zip(old, face))
        return [unit(sums.get(key(p), (0.0, 0.0, 1.0))) for p in self.points]


def garments(body, kind, lod):
    """{slot: Piece} for that body."""
    cut, joints = CUTS[kind], body.joints
    around = (44, 20)[lod]
    hip, ankle, knee = joints["thigh_l"][2], joints["foot_l"][2], joints["calf_l"][2]
    shoulder, neck = joints["upperarm_l"], joints["neck_01"]
    waist = joints["spine_01"][2] + 5.0
    hem = lerp(ankle, hip, cut["hem"])
    armpit = shoulder[2] - 13.0
    middle = (0.0, sum(p[1] for p in body.torso) / len(body.torso))
    ways = [(math.cos(2 * math.pi * k / around), math.sin(2 * math.pi * k / around)) for k in range(around + 1)]
    out_of_axis = lambda p: (p[0] - middle[0], p[1] - middle[1], 0.0)  # noqa: E731
    pieces = {slot: Piece() for slot in SLOTS}

    def taut(points, z, below=1.5, above=400.0):
        near = [p for p in points if z - below <= p[2] <= z + above]
        return [widest(near, middle, way, 3.0) for way in ways]

    def ring(z, radii, follow, depth=0.0, folds=None, slot_v=None):
        row, u = [], 0.0
        for k, way in enumerate(ways):
            if k:
                u += 0.5 * (radii[k] + radii[k - 1]) * 2 * math.pi / around
            r = radii[k] + (folds[k] * depth if folds else 0.0)
            crease = max(0.0, -folds[k]) * min(depth, 1.0) if folds else 0.0
            row.append(((middle[0] + way[0] * r, middle[1] + way[1] * r, z), (u / 100.0, (z if slot_v is None else slot_v) / 100.0), (crease, 0.0), follow))
        return row

    # Uneven folds: seven, of different width, deeper towards the hem.
    folds = [0.62 * math.sin(7 * a + 1.3 * math.sin(2 * a + 0.4)) + 0.38 * math.sin(11 * a + 2.0 + math.sin(3 * a)) for a in (2 * math.pi * k / around for k in range(around + 1))]
    # --- the tunic, from the neck down
    tunic = pieces["Tunica"]
    rows = []
    collar = 8.0 if kind == "Hombre" else 7.2
    rows.append(ring(neck[2] + 1.0, [collar] * (around + 1), None))
    trunk = body.torso + body.cap
    for share in ((0.18, 0.4, 0.65, 0.85, 1.0), (0.4, 1.0))[lod]:
        z = lerp(neck[2] + 1.0, armpit, share)
        rows.append(ring(z, [max(r + 1.3, collar) for r in taut(trunk if share < 0.8 else body.torso, z)], None))
    chest = taut(body.torso, armpit)
    for share in ((0.25, 0.5, 0.75, 0.92), (0.5, 0.92))[lod]:  # down to the belt, loose over it
        z = lerp(armpit, waist, share)
        loose = [max(r + 1.8, lerp(c, r, share) + 1.6) for r, c in zip(taut(body.torso, z, 3.0, 3.0), chest)]
        rows.append(ring(z, [r + 1.2 * smooth(0.6, 0.9, share) for r in loose], None, 0.5 * share, folds))
    belt = [r + 1.2 for r in taut(body.torso, waist, 3.0, 3.0)]
    rows.append(ring(waist, belt, None))
    legs = body.torso + body.legs
    below = [p for p in legs if p[2] < waist + 2.0]
    for share in ((0.06, 0.14, 0.24, 0.36, 0.5, 0.64, 0.78, 0.9, 1.0), (0.1, 0.3, 0.6, 1.0))[lod]:
        z = lerp(waist, hem, share)
        held = taut(below, z)  # as wide as anything above it: it hangs
        fall = (waist - z) / (waist - ankle)
        row = ring(z, [(r + 1.6) * (1.0 + cut["flare"] * smooth(0.0, 1.0, fall)) + 2.2 * smooth(0.0, 0.5, share) for r in held], ("skirt", 0.0), cut["fold"] * smooth(0.0, 0.8, share), folds)
        row = [((x, y, h), uv, (shade[0], smooth(0.8, 1.0, share)), skirt_follow(x, h, waist, hip, knee, ankle)) for (x, y, h), uv, shade, _f in row]
        rows.append(row)
    tunic.grid(rows, out_of_axis)
    # --- its sleeves
    for side in "lr":
        start, elbow, hand = (joints[name + side] for name in ("upperarm_", "lowerarm_", "hand_"))
        long = math.sqrt(dot(away(elbow, start), away(elbow, start)))
        axis = unit(away(elbow, start))
        fore = unit(away(hand, elbow))
        rows = []
        turns = (16, 9)[lod]
        for share in ((-0.22, -0.12, 0.05, 0.3, 0.55, 0.8, 1.0), (-0.2, 0.05, 0.5, 1.0))[lod]:
            at = share * cut["sleeve"] * long
            along = axis if at <= long else fore
            centre = tuple(s + a * min(at, long) + f * max(at - long, 0.0) for s, a, f in zip(start, axis, fore))
            u_way = unit(cross(along, (0.0, 1.0, 0.0)))
            v_way = cross(along, u_way)
            near = [p for p in body.arms[side] if abs(dot(away(p, centre), along)) < 3.5]
            row = []
            for k in range(turns + 1):
                a = 2 * math.pi * k / turns
                way = tuple(u * math.cos(a) + v * math.sin(a) for u, v in zip(u_way, v_way))
                r = max([3.0] + [min(dot(away(p, centre), way), 9.5) for p in near]) + 1.0 + 1.1 * max(share, 0.0)
                r *= {True: 0.55, False: 1.0}[share < -0.15]
                r += 0.35 * math.sin(3 * a + 5.0 * share)
                row.append((tuple(c + w * r for c, w in zip(centre, way)), (r * a / 100.0, at / 100.0), (0.0, 0.0), None))
            rows.append(row)
        tunic.grid(rows, lambda p, s=start, ax=axis: away(away(p, s), tuple(c * dot(away(p, s), ax) for c in ax)))
    # --- the belt: a strap of leather with its end hanging
    strap = pieces["Cinto"]
    strap.grid([ring(waist + d, [r + w for r in belt], None, slot_v=waist + d) for d, w in ((2.0, 0.1), (1.7, 1.1), (-1.7, 1.1), (-2.0, 0.1))], out_of_axis)
    side = (belt[around // 4] + 1.4) + middle[1]
    end = [[((x, side + 0.5 + 0.04 * drop, waist - drop), (x / 100.0, -drop / 100.0), (0.0, 0.0), skirt_follow(4.0, waist - drop, waist, hip, knee, ankle)) for x in (3.2, 5.6)] for drop in (0.0, 8.0, 17.0)]
    strap.grid(end, lambda p: (0.0, 1.0, 0.0))
    # --- the cloak: over the shoulders and down the back, closed on the chest by its brooch and open from there down
    cloak = pieces["Manto"]
    bottom = lerp(ankle, hip, cut["cloak"])
    span = (30, 13)[lod]
    rows = []
    top = neck[2] + 2.5
    for share in ((0.0, 0.05, 0.11, 0.18, 0.27, 0.4, 0.55, 0.7, 0.85, 1.0), (0.0, 0.1, 0.27, 0.6, 1.0))[lod]:
        z = lerp(top, bottom, share)
        row, u = [], 0.0
        open_way = math.radians(lerp(179.0, 104.0, smooth(0.10, 0.42, share)))
        lap = math.radians(-14.0) * (1.0 - smooth(0.10, 0.42, share))  # the seam, towards the right shoulder
        near = [p for p in trunk + body.legs if p[2] >= z - 1.5]
        for k in range(span + 1):
            a = -math.pi / 2.0 - lap + lerp(-open_way, open_way, k / float(span))  # from the back (-Y) both ways
            way = (math.cos(a), math.sin(a))
            r = max(collar + 1.6, widest(near, middle, way) + 4.8 + 2.0 * share)
            wave = math.sin(6.0 * a + 0.8 * math.sin(3.0 * a)) * smooth(0.1, 0.8, share)
            r += 1.7 * wave
            # Room at the sides for the arms that hang under it: the round of the shoulder, then the elbow and the hand.
            r += way[0] * way[0] * (3.4 * smooth(0.02, 0.11, share) + 6.5 * smooth(0.35, 0.8, share))
            u += r * 2.0 * open_way / span if k else 0.0
            shade = (max(0.0, -wave), smooth(0.9, 1.0, share))
            row.append(((middle[0] + way[0] * r, middle[1] + way[1] * r, z), (u / 100.0, z / 100.0), shade, cloak_follow(z, shoulder[2], waist, hip)))
        rows.append(row)
    cloak.grid(rows, out_of_axis)
    # --- its brooch: a plain bronze bow with its spring, across the seam; no type in particular (Iria, indumentaria 2.7)
    pin = pieces["Broche"]
    z = lerp(top, bottom, 0.10)
    a = math.pi / 2.0 + math.radians(14.0)
    out_way, across = (math.cos(a), math.sin(a), 0.0), (-math.sin(a), math.cos(a), 0.0)
    r = widest([p for p in trunk + body.legs if p[2] >= z - 1.5], middle, out_way) + 5.6
    centre = (middle[0] + out_way[0] * r, middle[1] + out_way[1] * r, z)
    held, sides, links = cloak_follow(z, shoulder[2], waist, hip), (8, 5)[lod], (10, 4)[lod]

    def rod(way, points, other, shift=0.0):
        """A tube along those points (along way, outwards), of those radii; other: the third axis; shift: along it."""
        rows = []
        for along, off, radius in points:
            spot = tuple(c + w * along + o * off + q * shift for c, w, o, q in zip(centre, way, out_way, other))
            rows.append([(tuple(s + radius * (math.cos(t) * q + math.sin(t) * o) for s, q, o in zip(spot, other, out_way)), (t * 0.01, along / 100.0), (0.0, 0.0), held)
                         for t in (2 * math.pi * k / sides for k in range(sides + 1))])
        pin.grid(rows, lambda p, w=way, q=other: away(away(p, centre), tuple(c * dot(away(p, centre), w) + d * shift for c, d in zip(w, q))))
    # Aslant, with a short spring: level over the upright seam it read as a crucifix.
    slant = math.radians(58.0)
    bow = tuple(math.cos(slant) * c + math.sin(slant) * u for c, u in zip(across, (0.0, 0.0, 1.0)))
    up = tuple(math.cos(slant) * u - math.sin(slant) * c for c, u in zip(across, (0.0, 0.0, 1.0)))
    rod(bow, [(lerp(-2.7, 2.7, k / float(links)), 1.5 * math.sin(math.pi * k / float(links)), lerp(0.42, 0.24, k / float(links))) for k in range(links + 1)], up)
    rod(up, [(h, 0.15, w) for h, w in ((-0.8, 0.0), (-0.8, 0.55), (0.8, 0.55), (0.8, 0.0))], bow, -2.7)
    # --- the hair: a cap over the skull and, down the back, a braid or a loose tail
    hair = pieces["Pelo"]
    low, high = min(p[2] for p in body.head), max(p[2] for p in body.head)
    skull = (0.0, sum(p[1] for p in body.head) / len(body.head), lerp(low, high, 0.58))
    beams = [(unit(away(p, skull)), math.sqrt(dot(away(p, skull), away(p, skull)))) for p in body.head]
    turns, steps = (60, 14)[lod], (9, 4)[lod]
    rows = []
    for step in range(steps + 1):
        row = []
        for k in range(turns + 1):
            a = 2 * math.pi * k / turns  # from the face (+Y)
            front = math.degrees(abs(math.atan2(math.sin(a), math.cos(a))))
            edge = lerp(44.0, 8.0, smooth(25.0, 75.0, front)) if front < 75.0 else lerp(8.0, -48.0, smooth(75.0, 125.0, front))
            # Locks, not a cap: the edge uneven, and furrows that run back from the brow.
            edge += (2.6 * math.sin(7 * a + 0.6) + 1.8 * math.sin(17 * a)) * (1.0 - lod)
            rise = math.radians(lerp(90.0, edge, step / float(steps)))
            way = (math.sin(a) * math.cos(rise), math.cos(a) * math.cos(rise), math.sin(rise))
            r = max([6.0] + [d for b, d in beams if dot(b, way) > 0.985])
            thick = lerp(1.5, 0.25, smooth(0.86, 1.0, step / float(steps))) + (0.25 * math.sin(9 * a + step) if lod else 0.34 * smooth(0.0, 0.35, step / float(steps)) * (math.sin(15 * a + 1.1 * math.sin(3 * a)) + 0.5 * math.sin(26 * a + 0.5 * step)))
            row.append((tuple(c + w * (r + thick) for c, w in zip(skull, way)), (a * 0.09, r * (math.pi / 2 - rise) / 100.0), (0.0, 0.0), {"head": 1.0}))
        rows.append(row)
    hair.grid(rows, lambda p: away(p, skull))
    def face(front, rise):
        """A point of the head: degrees from the face (+Y) towards its left, and over the horizon."""
        a, b = math.radians(front), math.radians(rise)
        way = (math.sin(a) * math.cos(b), math.cos(a) * math.cos(b), math.sin(b))
        return way, max([5.0] + [d for beam, d in beams if dot(beam, way) > 0.985])

    # The band over the brow, and the short beard: from the ears down round the chin, under the mouth.
    band = []
    for up, thick in ((1.3, 0.0), (1.1, 0.45), (-1.1, 0.45), (-1.3, 0.0)):
        row = []
        for k in range(turns + 1):
            front = 360.0 * k / turns
            way, r = face(front, lerp(36.0, 2.0, 0.5 - 0.5 * math.cos(math.radians(front))) + up * 2.2)
            lies = lerp(0.35, 1.75, smooth(50.0, 95.0, min(front, 360.0 - front)))  # on the skin of the brow, then over the hair
            row.append((tuple(c + w * (r + lies + thick) for c, w in zip(skull, way)), (math.radians(front) * 0.09, up / 100.0), (0.0, 0.0), {"head": 1.0}))
        band.append(row)
    pieces["Cinta"].grid(band, lambda p: away(p, skull))
    beard, columns, levels = [], (18, 8)[lod], (5, 2)[lod]
    for level in range(levels + 1):
        row, share = [], level / float(levels)
        for k in range(columns + 1):
            front = lerp(-88.0, 88.0, k / float(columns))
            wide = smooth(8.0, 80.0, abs(front))
            rise = lerp(lerp(-42.0, 4.0, wide), lerp(-74.0, -34.0, wide), share)
            way, r = face(front, rise)
            thick = 0.15 + 1.0 * math.sin(math.pi * min(share * 1.1, 1.0)) * (1.0 - 0.6 * wide) * (0.0 if k in (0, columns) else 1.0) + 0.1 * math.sin(1.7 * k + level)
            row.append((tuple(c + w * (r + thick) for c, w in zip(skull, way)), (front / 1000.0, share * 0.08), (0.0, 0.0), {"head": 1.0}))
        beard.append(row)
    pieces["Barba"].grid(beard, lambda p: away(p, skull))
    nape = min(p[1] for p in body.head) - 0.4
    out_of_back = lambda p: (p[0], p[1] - nape, 0.0) if p[2] > neck[2] + 10.0 else (p[0], -1.0, 0.0) if abs(p[0]) < 0.4 else (p[0], 0.0, 0.0)  # noqa: E731
    for slot in ("Trenza", "Coleta"):
        tail = slot == "Coleta"
        rows, links = [], (14, 6)[lod]
        long = cut["braid"] * (0.7 if tail else 1.0) + (low + 4.0 - neck[2])
        for link in range(links + 1):
            share = link / float(links)
            z = low + 5.0 - long * share
            back = widest([p for p in trunk if p[2] >= z - 1.5], middle, (0.0, -1.0)) + 5.8
            y = lerp(nape, min(nape, middle[1] - back), smooth(0.05, 0.45, share)) if z < neck[2] + 14.0 else nape
            if tail:  # tied at the nape, then loose and flat
                r = 2.6 if share < 0.08 else 1.7 if share < 0.16 else lerp(2.2, 4.2, smooth(0.16, 0.6, share)) * (1.0 - 0.45 * smooth(0.75, 1.0, share))
                flat = 0.45
            else:
                r = lerp(2.5, 1.1, share) * (1.0 + 0.16 * math.sin(share * 9 * math.pi))
                flat = 0.75
            r *= 0.3 if link == links else 1.0
            follow = {"head": 1.0 - smooth(0.05, 0.4, share), "spine_05": smooth(0.05, 0.4, share)}
            rows.append([((math.cos(a) * r, y + math.sin(a) * r * flat, z), (a * 0.03, z / 100.0), (0.0, 0.0), follow) for a in (2 * math.pi * k / 8 for k in range(9))])
        pieces[slot].grid(rows, out_of_back)
    return pieces


def skirt_follow(x, z, waist, hip, knee, ankle):
    """A skirt goes with both thighs, each side with its own, more towards the knee, and below it a little with the calf."""
    thighs = 0.97 * smooth(waist - 2.0, hip - 9.0, z)
    left = smooth(-9.0, 9.0, x)
    calf = 0.55 * smooth(knee + 4.0, ankle, z) if z < knee + 4.0 else 0.0
    return {"pelvis": 1.0 - thighs, "thigh_l": thighs * left * (1.0 - calf), "thigh_r": thighs * (1.0 - left) * (1.0 - calf),
            "calf_l": thighs * left * calf, "calf_r": thighs * (1.0 - left) * calf}


def cloak_follow(z, shoulder, waist, hip):
    """It hangs from the shoulders: the arms do not carry it."""
    down = smooth(shoulder - 2.0, waist, z)
    low = 0.5 * smooth(waist, hip - 20.0, z)
    return {"spine_05": 1.0 - down, "spine_03": down * (1.0 - low), "pelvis": down * low}


# ------------------------------------------------------------------------------------------- editor
CLOTH_CODE = """
float weave = 0.5 + 0.25 * sin(UV.x * 1257.0) + 0.25 * sin((UV.x + UV.y) * 942.0);
float seen = saturate(1.4 - fwidth(UV.x) * 320.0);
float2 q = UV * float2(13.0, 5.0);
float2 i = floor(q);
float2 f = q - i;
f = f * f * (3.0 - 2.0 * f);
#define CELL(I) frac(sin(dot((I) - 289.0 * floor((I) / 289.0), float2(12.9898, 78.233))) * 4375.8545)
float worn = lerp(lerp(CELL(i), CELL(i + float2(1, 0)), f.x), lerp(CELL(i + float2(0, 1)), CELL(i + float2(1, 1)), f.x), f.y);
float3 cloth = lerp(Color, Cenefa, step(0.45, Shade.g) * step(Shade.g, 0.93) * Orla);
cloth *= (0.80 + 0.40 * worn) * lerp(1.0, 0.72 + 0.56 * weave, seen * Trama) * (1.0 - 0.55 * Shade.r);
cloth *= lerp(1.0, 0.55 + 0.9 * CELL(float2(floor(UV.x * 620.0), 3.0)), Hebra * saturate(1.5 - fwidth(UV.x) * 420.0));
cloth = lerp(cloth, float3(0.075, 0.055, 0.038), 0.55 * smoothstep(0.5, 1.0, Shade.g) * worn * Barro);
uint2 At = uint2(Parameters.SvPosition.xy);
const float Pattern[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
float there = LethesFundido >= 0.999 ? 1.0 : step((Pattern[(At.x & 3u) + 4u * (At.y & 3u)] + 0.5) / 16.0, LethesFundido);
return float4(cloth, there);
"""


def make_material(kit):
    import unreal
    expression, connect, parameter = kit["expression"], kit["connect"], kit["parameter"]
    material = kit["new_material"]("M_Lethes_Ropa", FOLDER)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    scalar, vector, colour = unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter, unreal.LinearColor
    inputs = {"UV": expression(material, unreal.MaterialExpressionTextureCoordinate, -1000, 0),
              "Shade": expression(material, unreal.MaterialExpressionVertexColor, -1000, 100)}
    for row, (cls, name, value) in enumerate(((vector, "Color", colour(0.07, 0.04, 0.025, 1.0)), (vector, "Cenefa", colour(0.2, 0.15, 0.1, 1.0)),
                                              (scalar, "Orla", 0.0), (scalar, "Trama", 1.0), (scalar, "Hebra", 0.0), (scalar, "Barro", 1.0), (scalar, "LethesFundido", 1.0))):
        inputs[name] = parameter(material, cls, name, value, -1000, 250 + 170 * row)
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    rows = []
    for name in inputs:
        row = unreal.CustomInput()
        row.set_editor_property("input_name", name)
        rows.append(row)
    custom.set_editor_property("inputs", rows)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", CLOTH_CODE.strip())
    for name, node in inputs.items():
        connect(node, "", custom, name)
    mel = unreal.MaterialEditingLibrary
    for prop, channels in ((unreal.MaterialProperty.MP_BASE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY_MASK, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    for value, prop, y in ((0.95, unreal.MaterialProperty.MP_ROUGHNESS, 400), (0.2, unreal.MaterialProperty.MP_SPECULAR, 480)):
        flat = expression(material, unreal.MaterialExpressionConstant, -200, y)
        flat.set_editor_property("r", value)
        mel.connect_material_property(flat, "", prop)
    kit["allow_use"](material, "MATUSAGE_SKELETAL_MESH")
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def out(result, cls):
    """The value of that class among what a function of Geometry Script returns (the mesh first, or a tuple)."""
    for value in result if isinstance(result, tuple) else (result,):
        if isinstance(value, cls):
            return value
    return None


def read_body(kit, name):
    import unreal
    path = "/Game/Characters/Mannequins/Meshes/SKM_%s_Simple" % name
    source = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if source is None:
        raise kit["Failure"]("ropa: falta %s (maniqui.ps1)" % path)
    mesh = unreal.DynamicMesh()
    lod = unreal.GeometryScriptMeshReadLOD()
    lod.set_editor_property("lod_type", unreal.GeometryScriptLODType.RENDER_DATA)
    lod.set_editor_property("lod_index", 1)
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(source, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
    weights = unreal.GeometryScript_BoneWeights
    infos = out(weights.get_all_bones_info(mesh), unreal.Array)
    names = {info.get_editor_property("index"): str(info.get_editor_property("name")) for info in infos}
    joints = {}
    for info in infos:
        at = info.get_editor_property("world_transform").translation
        joints[str(info.get_editor_property("name"))] = (at.x, at.y, at.z)
    listed = out(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False), unreal.GeometryScriptVectorList)
    points = [(v.x, v.y, v.z) for v in unreal.GeometryScript_List.convert_vector_list_to_array(listed)]
    bones = []
    for k in range(len(points)):
        most = out(weights.get_largest_vertex_bone_weight(mesh, k), unreal.GeometryScriptBoneWeight)
        bones.append(names.get(most.get_editor_property("bone_index"), "") if most is not None else "")
    kit["log"]("ropa: %s, %d puntos, %d huesos" % (name, len(points), len(names)))
    return source, mesh, Body(points, bones, joints), {name: index for index, name in names.items()}


def make(kit):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals). Returns how many meshes."""
    import unreal
    library = unreal.EditorAssetLibrary
    library.make_directory(FOLDER)
    material = make_material(kit)
    weights, edits = unreal.GeometryScript_BoneWeights, unreal.GeometryScript_MeshEdits
    bodies = {name: read_body(kit, name) for name in sorted(set(BODIES.values()))}
    for kind, who in BODIES.items():
        source, skin, body, index = bodies[who]
        # Where a sheath hangs, on the right and forward: LethesBelt of LethesPerson.cpp.
        strap = garments(body, kind, 0)["Cinto"].points
        kit["log"]("ropa: %s, cinto a 140 grados en %s" % (kind, "%.1f, %.1f, %.1f" % max((p for p in strap if abs(math.degrees(math.atan2(p[1], p[0])) - 140.0) < 5.0), key=lambda p: math.hypot(p[0], p[1]))))
        lods = []
        for lod in (0, 1):
            mesh = unreal.DynamicMesh()
            follows, count = [], 0
            for slot_id, slot in enumerate(SLOTS):
                piece = garments(body, kind, lod)[slot]
                buffers = unreal.GeometryScriptSimpleMeshBuffers()
                buffers.set_editor_property("vertices", [unreal.Vector(*p) for p in piece.points])
                buffers.set_editor_property("normals", [unreal.Vector(*n) for n in piece.normals()])
                buffers.set_editor_property("uv0", [unreal.Vector2D(*t) for t in piece.uvs])
                buffers.set_editor_property("vertex_colors", [unreal.LinearColor(r, g, 0.0, 1.0) for r, g in piece.shades])
                buffers.set_editor_property("triangles", [unreal.IntVector(*t) for t in piece.triangles])
                edits.append_buffers_to_mesh(mesh, buffers, slot_id)
                follows += piece.follows
                count += len(piece.points)
            if mesh.get_vertex_count() != count if hasattr(mesh, "get_vertex_count") else False:
                raise kit["Failure"]("ropa: %s perdio puntos" % kind)
            weights.copy_bones_from_mesh(skin, mesh)
            weights.transfer_bone_weights_from_mesh(skin, mesh)
            for k, follow in enumerate(follows):
                if follow is None:
                    continue
                rows = []
                for bone, share in follow.items():
                    if share > 0.004:
                        row = unreal.GeometryScriptBoneWeight()
                        row.set_editor_property("bone_index", index[bone])
                        row.set_editor_property("weight", share)
                        rows.append(row)
                weights.set_vertex_bone_weights(mesh, k, rows)
            lods.append(mesh)
        path = "%s/SK_Ropa_%s" % (FOLDER, kind)
        if library.does_asset_exist(path):
            library.delete_asset(path)
        options = unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()
        options.set_editor_property("enable_recompute_tangents", True)
        options.set_editor_property("materials", {slot: material for slot in SLOTS})
        made = out(unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh_lods(lods, source.get_editor_property("skeleton"), path, options), unreal.SkeletalMesh)
        if made is None:
            raise kit["Failure"]("ropa: no se creo %s" % path)
        got = [str(m.get_editor_property("material_slot_name")) for m in made.get_editor_property("materials")]
        if got != list(SLOTS):
            raise kit["Failure"]("ropa: %s con huecos %s" % (path, got))
        kit["log"]("%s: %d LOD, pantalla %s" % (path, kit["skeletal_lod_count"](made), kit["skeletal_screen_sizes"](made, [1.0, 0.18])))
        library.save_loaded_asset(made, False)
    library.save_directory(FOLDER, True, True)
    return len(BODIES)


# -------------------------------------------------------------------------------------------- check
def dummy():
    """A body of cylinders with the joints of the mannequin, roughly."""
    joints = {"thigh_l": (10, 0, 95), "calf_l": (13, 0, 52), "foot_l": (16, 0, 9), "upperarm_l": (17, -2, 147), "lowerarm_l": (36, -4, 126), "hand_l": (54, 8, 108),
              "neck_01": (0, -3, 153), "spine_01": (0, 0, 100), "spine_03": (0, 0, 120), "spine_05": (0, 0, 140)}
    joints.update({name[:-1] + "r": (-p[0], p[1], p[2]) for name, p in list(joints.items()) if name.endswith("_l")})
    points, bones = [], []

    def tube(a, b, r, bone, flat=0.7):
        for step in range(13):
            centre = tuple(lerp(p, q, step / 12.0) for p, q in zip(a, b))
            for k in range(20):
                t = 2 * math.pi * k / 20
                points.append((centre[0] + r * math.cos(t), centre[1] + r * flat * math.sin(t), centre[2]))
                bones.append(bone)
    tube((0, 0, 92), (0, 0, 150), 16, "spine_03")
    for s in (1, -1):
        side = "l" if s > 0 else "r"
        tube(joints["thigh_" + side], joints["calf_" + side], 8, "thigh_" + side, 1.0)
        tube(joints["upperarm_" + side], joints["lowerarm_" + side], 5, "upperarm_" + side, 1.0)
        tube(joints["lowerarm_" + side], joints["hand_" + side], 4, "lowerarm_" + side, 1.0)
    for k in range(400):
        z = 1 - 2 * (k + 0.5) / 400
        flat = math.sqrt(1 - z * z)
        points.append((8 * flat * math.cos(k * 2.399963), 10 * flat * math.sin(k * 2.399963), 168 + 12 * z))
        bones.append("head")
    return Body(points, bones, joints)


if __name__ == "__main__":
    BODY = dummy()
    for KIND in BODIES:
        for LOD in (0, 1):
            MADE = garments(BODY, KIND, LOD)
            print(KIND, LOD, {s: len(p.triangles) for s, p in MADE.items()}, "bajo a %.0f cm" % min(p[2] for p in MADE["Tunica"].points))
            for SLOT, PIECE in MADE.items():
                assert len(PIECE.points) == len(PIECE.normals()) == len(PIECE.follows) and PIECE.triangles, (KIND, SLOT)
                assert all(abs(sum(F.values()) - 1.0) < 1e-6 for F in PIECE.follows if F), (KIND, SLOT)
                assert all(math.isfinite(c) and abs(c) < 260 for p in PIECE.points for c in p), (KIND, SLOT)
    sys.exit(0)
