"""The gestures of the people, written by script (docs/tareas-pc.md 3.36; demo-unreal.md 3, U2 criterion 3).

First version, "de bloqueo": the poses of the gestures of game/Datos/gestos.json (and sitting on the bench) as numbers,
solved with two-bone inverse kinematics on Epic's mannequin and saved as AnimSequence in /Game/Castro/Gestos. Xoan's
hand-made ones take their place with the same names. Run it with tools/unreal/cabanas.ps1 -Solo Gestos.

Space: that of the mannequin, centimetres of a body 180 cm tall: it looks along +Y, its left is +X, Z up. Of a pose:
  p      where the pelvis is (standing, 0 0 94); pt, how far it tilts forward (degrees); py, turned to its left
  s, sy  the back beyond the pelvis, forward and turned; h, hy the head, from upright
  L, R   the wrists; Le, Re where the elbows point; Lh, Rh the hand turned up (+) or down from the forearm
  l, r   the ankles (standing, 9 cm up); lk, rk where the knees point; lt, rt the toes down
  flat   the whole body laid back (90: face up)
The pure part (solve) has no Unreal in it; "python tools/unreal/gestos_crear.py" checks that every foot and hand gets
where its pose says and that nothing goes through the ground.
"""
import math

FPS = 30
FOLDER = "/Game/Castro/Gestos"
IDLE = "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"

STAND = dict(p=(0, 0, 93), pt=0, py=0, s=4, sy=0, h=4, hy=0, L=(24, 6, 86), R=(-24, 6, 86), Le=(0.4, -1, 0), Re=(-0.4, -1, 0),
             Lh=0, Rh=0, l=(11, 2, 9), r=(-11, -2, 9), lk=(0.15, 1, 0), rk=(-0.15, 1, 0), lt=0, rt=0, flat=0)
STOOP = dict(STAND, p=(0, -14, 86), pt=30, s=28, h=38, l=(16, 8, 9), r=(-16, -8, 9))
SEAT = dict(STAND, p=(0, 0, 13), pt=-12, s=26, h=12, l=(15, 47, 9), r=(-15, 44, 9), lk=(0.5, 0.2, 1), rk=(-0.5, 0.2, 1),
            L=(20, 30, 43), R=(-20, 30, 43), Le=(1, -0.6, -0.4), Re=(-1, -0.6, -0.4))
BENCH = dict(SEAT, p=(0, 0, 50), pt=-4, s=22, h=14, l=(13, 43, 9), r=(-13, 41, 9), lk=(0.3, 1, 0.3), rk=(-0.3, 1, 0.3),
             L=(14, 30, 62), R=(-14, 30, 62))
KNEEL = dict(STAND, p=(0, -22, 34), pt=14, s=34, h=38, l=(12, -28, 9), r=(-12, -28, 9), lk=(0.2, 1, -0.3), rk=(-0.2, 1, -0.3), lt=130, rt=130)

# id of the gesture: seconds of the loop and its keys (moment 0 to 1, the pose it starts from, what changes in it).
GESTURES = {
    "trabajar": (2.6, STOOP, [
        (0.0, dict(L=(20, 40, 74), R=(-14, 46, 68), sy=8)),
        (0.5, dict(L=(14, 48, 66), R=(-20, 38, 76), sy=-8, s=32))]),
    "moler": (1.7, KNEEL, [
        (0.0, dict(L=(9, 22, 27), R=(-9, 22, 27), Le=(1, -0.5, 0.3), Re=(-1, -0.5, 0.3), s=26, h=34)),
        (0.45, dict(p=(0, -15, 37), L=(9, 43, 26), R=(-9, 43, 26), Le=(1, -0.5, 0.3), Re=(-1, -0.5, 0.3), s=46, h=48))]),
    "acarrear": (4.0, STAND, [
        (0.0, dict(p=(1.5, -4, 91), pt=8, s=16, h=10, L=(13, 20, 128), R=(-13, 20, 128), Le=(0.6, 0, -1), Re=(-0.6, 0, -1))),
        (0.5, dict(p=(-1.5, -4, 90), pt=9, s=18, h=8, L=(13, 21, 126), R=(-13, 21, 126), Le=(0.6, 0, -1), Re=(-0.6, 0, -1)))]),
    "cavar": (2.1, dict(STAND, l=(17, 16, 9), r=(-17, -12, 9)), [
        (0.0, dict(p=(0, 0, 90), pt=4, s=0, h=8, R=(-3, 36, 134), L=(3, 22, 112), Re=(-1, -0.3, -0.4), Le=(1, -0.3, -0.4), Rh=35, Lh=20)),
        (0.3, dict(p=(0, -10, 80), pt=30, s=30, h=42, R=(-3, 47, 63), L=(3, 31, 81), Re=(-1, -0.2, 0.2), Le=(1, -0.2, 0.2), Rh=-10, Lh=-10)),
        (0.5, dict(p=(0, -12, 80), pt=28, s=26, h=40, R=(-3, 42, 64), L=(3, 27, 82), Re=(-1, -0.2, 0.2), Le=(1, -0.2, 0.2), Rh=-10, Lh=-10))]),
    "segar": (1.9, dict(STOOP, p=(0, -24, 74), pt=46, s=34, h=52, l=(18, 14, 9), r=(-18, -10, 9)), [
        (0.0, dict(L=(12, 48, 46), R=(-34, 40, 44), sy=-10, Lh=-10)),
        (0.45, dict(L=(12, 46, 46), R=(-4, 42, 44), sy=8, Lh=-10)),
        (0.7, dict(L=(26, 36, 56), R=(-16, 40, 52), sy=4, Lh=-10))]),
    "cortar_lena": (2.2, dict(STAND, l=(20, 10, 9), r=(-20, -4, 9)), [
        (0.0, dict(p=(0, 2, 91), pt=-4, s=-4, h=6, R=(-3, 2, 180), L=(4, 16, 164), Re=(-1, 0.6, 0.2), Le=(1, 0.6, 0.2), Rh=40, Lh=30)),
        (0.28, dict(p=(0, -14, 76), pt=32, s=30, h=44, R=(-3, 53, 63), L=(3, 37, 76), Re=(-1, -0.2, 0), Le=(1, -0.2, 0), Rh=-10)),
        (0.45, dict(p=(0, -14, 77), pt=30, s=30, h=44, R=(-3, 51, 64), L=(3, 35, 77), Re=(-1, -0.2, 0), Le=(1, -0.2, 0), Rh=-10)),
        (0.7, dict(p=(0, -6, 86), pt=12, s=10, h=20, R=(-4, 46, 114), L=(4, 34, 100), Re=(-1, -0.2, -0.3), Le=(1, -0.2, -0.3)))]),
    "sentarse_fuego": (6.0, SEAT, [
        (0.0, dict()),
        (0.4, dict(s=28, h=16, hy=10)),
        (0.7, dict(s=27, h=10, hy=-12))]),
    "sentarse_banco": (6.0, BENCH, [
        (0.0, dict()),
        (0.4, dict(s=24, h=17, hy=-10)),
        (0.7, dict(s=23, h=11, hy=12))]),
    "cuidar_ganado": (9.0, STAND, [
        (0.0, dict(p=(-2, 0, 92), R=(-27, 30, 112), Re=(-0.6, -0.4, -1), hy=30)),
        (0.3, dict(p=(-2, 0, 92), R=(-27, 30, 112), Re=(-0.6, -0.4, -1), hy=24, sy=8)),
        (0.5, dict(p=(2, 0, 92), R=(-26, 31, 111), Re=(-0.6, -0.4, -1), hy=-32, sy=-8)),
        (0.8, dict(p=(2, 0, 92), R=(-26, 31, 111), Re=(-0.6, -0.4, -1), hy=-26, sy=-6))]),
    "amasar_barro": (2.4, dict(STAND, l=(15, 14, 9), r=(-15, -10, 9)), [
        (0.0, dict(p=(0, -2, 88), pt=8, s=12, h=14, L=(20, 44, 136), R=(-10, 48, 122), Le=(1, -0.2, -0.5), Re=(-1, -0.2, -0.5), Lh=45, Rh=45, sy=6)),
        (0.33, dict(p=(0, 0, 88), pt=10, s=14, h=14, L=(10, 48, 120), R=(-20, 46, 138), Le=(1, -0.2, -0.5), Re=(-1, -0.2, -0.5), Lh=45, Rh=45, sy=-6)),
        (0.66, dict(p=(0, -2, 87), pt=12, s=16, h=16, L=(22, 48, 114), R=(-22, 46, 116), Le=(1, -0.2, -0.5), Re=(-1, -0.2, -0.5), Lh=45, Rh=45))]),
    "poner_postes": (3.0, dict(STAND, l=(14, 6, 9), r=(-14, -6, 9)), [
        (0.0, dict(p=(0, 0, 92), s=-6, h=-18, L=(10, 26, 186), R=(-12, 30, 178), Le=(1, 0.3, -0.6), Re=(-1, 0.3, -0.6))),
        (0.5, dict(p=(0, 0, 92), s=-4, h=-20, L=(6, 30, 177), R=(-14, 26, 188), Le=(1, 0.3, -0.6), Re=(-1, 0.3, -0.6)))]),
    "cuidar_nino": (5.0, dict(STAND, s=8), [
        (0.0, dict(p=(-2, 0, 92), R=(-30, 9, 88), Re=(-0.6, -1, 0), L=(4, 24, 100), Le=(1, -0.3, -0.5), h=26, hy=-24, sy=-6)),
        (0.5, dict(p=(1, 0, 92), R=(-31, 11, 88), Re=(-0.6, -1, 0), L=(4, 25, 101), Le=(1, -0.3, -0.5), h=20, hy=-14, sy=-4))]),
    "comer": (4.2, SEAT, [
        (0.0, dict(L=(6, 30, 46), R=(-8, 32, 48), Re=(-1, -0.2, -0.4), h=20)),
        (0.35, dict(L=(6, 30, 47), R=(-5, 27, 67), Re=(-1, 0.1, -0.2), h=22)),
        (0.5, dict(L=(6, 30, 47), R=(-5, 27, 67), Re=(-1, 0.1, -0.2), h=20)),
        (0.8, dict(L=(6, 30, 46), R=(-8, 32, 48), Re=(-1, -0.2, -0.4), h=12, hy=14))]),
    # Standing: the wool in the left hand, up; the right one gives the spindle its turn and goes down with the thread.
    "hilar": (3.6, dict(STAND, s=6, h=24), [
        (0.0, dict(p=(-1, 0, 92), L=(13, 25, 134), Le=(1, -0.2, -0.7), R=(-7, 30, 128), Re=(-1, -0.2, -0.6), hy=-4)),
        (0.18, dict(p=(-1, 0, 92), L=(13, 25, 134), Le=(1, -0.2, -0.7), R=(-6, 31, 126), Re=(-1, -0.2, -0.6), hy=-4)),
        (0.7, dict(p=(1, 0, 92), L=(13, 24, 136), Le=(1, -0.2, -0.7), R=(-10, 33, 106), Re=(-1, -0.3, -0.5), h=32, hy=-8))]),
    # Crouched, from the ground to the basket that the right hand holds.
    "recolectar": (3.0, dict(STAND, p=(0, -20, 44), pt=42, s=40, h=52, l=(17, 10, 9), r=(-15, -14, 17), lk=(0.4, 1, 0.1), rk=(-0.4, 1, 0.1), rt=35,
                             R=(-27, 34, 47), Re=(-1, -0.4, 0.1), Le=(1, -0.3, 0.2)), [
        (0.0, dict(L=(16, 44, 22), sy=-4)),
        (0.2, dict(L=(9, 46, 20), sy=-8)),
        (0.55, dict(L=(-15, 38, 46), sy=-10, s=34, hy=-14)),
        (0.7, dict(L=(-13, 38, 44), sy=-8, s=34, hy=-12))]),
    "dormir": (5.0, dict(STAND, p=(0, 0, 93), s=6, h=12, L=(9, 15, 104), R=(-9, 16, 98), Le=(1, -0.3, 0), Re=(-1, -0.3, 0), l=(9, 10, 14),
                         r=(-7, 20, 20), lt=30, rt=30, flat=90), [
        (0.0, dict()),
        (0.45, dict(L=(9, 17, 104), R=(-9, 18, 98), s=5))]),
    # The assembly in a ring (P1830, 0100 69 a; Xoan 28-12): the one who speaks talks with her hands and looks round
    # the ring; the others listen with the weight on one leg (the right), the other knee loose.
    "hablar_manos": (6.0, dict(STAND, s=6, h=6, l=(12, 6, 9), r=(-12, -4, 9)), [
        (0.0, dict(p=(1, 0, 92), L=(16, 28, 108), R=(-16, 28, 108), Le=(0.7, -0.4, -1), Re=(-0.7, -0.4, -1), Lh=20, Rh=20, hy=-6)),
        (0.22, dict(p=(1, 0, 92), L=(12, 30, 112), R=(-26, 34, 120), Le=(0.7, -0.4, -1), Re=(-0.8, -0.3, -1), Lh=15, Rh=45, hy=-22, sy=-6)),
        (0.45, dict(p=(-1, 0, 92), L=(26, 30, 110), R=(-26, 30, 110), Le=(0.8, -0.3, -1), Re=(-0.8, -0.3, -1), Lh=40, Rh=40, hy=0, h=10)),
        (0.7, dict(p=(-1, 0, 92), L=(24, 34, 120), R=(-12, 30, 110), Le=(0.8, -0.3, -1), Re=(-0.7, -0.4, -1), Lh=45, Rh=15, hy=24, sy=6)),
        (0.88, dict(p=(0, 0, 92), L=(10, 26, 104), R=(-10, 26, 104), Le=(0.7, -0.4, -1), Re=(-0.7, -0.4, -1), Lh=10, Rh=10, hy=8))]),
    "escuchar": (8.0, dict(STAND, p=(-5, 0, 91), py=-6, s=3, h=10, l=(15, 12, 14), r=(-9, -2, 9), lk=(0.4, 1, 0), lt=22,
                           L=(3, 19, 94), R=(-4, 19, 93), Le=(1, -0.3, -0.5), Re=(-1, -0.3, -0.5)), [
        (0.0, dict(hy=10)),
        (0.4, dict(hy=4, h=12)),
        (0.6, dict(hy=-10, h=8, sy=-4)),
        (0.85, dict(hy=-4, h=10))]),
    # The cold (P1833): hunched with the arms crossed and hands under the armpits, a small shiver; and crouched at the
    # fire with the palms to it, rubbing them now and then.
    "encogido": (2.4, dict(STAND, pt=4, s=16, h=22, l=(7, 2, 9), r=(-7, -2, 9), lk=(0.1, 1, 0), rk=(-0.1, 1, 0),
                           L=(-11, 27, 122), R=(11, 25, 118), Le=(0.4, 1, -0.6), Re=(-0.4, 1, -0.6)), [
        (0.0, dict(p=(0.8, 0, 92))),
        (0.25, dict(p=(-0.8, 0, 92), L=(-11, 27, 123), R=(11, 25, 119))),
        (0.5, dict(p=(0.8, 0, 91.5), s=18)),
        (0.75, dict(p=(-0.8, 0, 92), L=(-11, 26, 121), R=(11, 24, 117)))]),
    "manos_fuego": (5.0, dict(STAND, p=(0, -18, 44), pt=34, s=18, h=20, l=(15, 8, 15), r=(-15, 6, 15), lk=(0.5, 1, 0.2), rk=(-0.5, 1, 0.2),
                              lt=25, rt=25, Le=(1, -0.2, -0.6), Re=(-1, -0.2, -0.6)), [
        (0.0, dict(L=(13, 44, 62), R=(-13, 44, 62), Lh=55, Rh=55)),
        (0.45, dict(L=(14, 45, 61), R=(-14, 45, 61), Lh=60, Rh=60, h=24)),
        (0.62, dict(L=(3, 38, 64), R=(-3, 38, 63), Lh=0, Rh=0)),
        (0.72, dict(L=(3, 39, 66), R=(-3, 37, 62), Lh=0, Rh=0)),
        (0.82, dict(L=(3, 38, 63), R=(-3, 39, 65), Lh=0, Rh=0))]),
}


def hurried_walk():
    """The party after a theft (0100 69 a): a hurried walk in place, staff in the right hand, the body leaning on.
    LINEAR keys: each foot goes back at the pace of the body while on the ground (WALK_CM_S), then forward lifted."""
    seconds, ground, half = 1.5, 0.56, 31.0     # two strides of 0.75 s in the loop
    keys = []
    count = 20
    for i in range(count):
        loop = i / count
        t = (2 * loop) % 1.0
        pose = {}
        for side, key, toe, phase, x in (("l", "l", "lt", 0.0, 11.0), ("r", "r", "rt", 0.5, -11.0)):
            u = (t - phase) % 1.0
            if u < ground:
                toes = 22.0 * max(0.0, (u - ground + 0.12) / 0.12)    # the heel comes up before the foot leaves
                y, z = half - 2 * half * u / ground, 9.0 + 0.28 * toes
            else:
                w = (u - ground) / (1 - ground)
                y, z, toes = -half + 2 * half * w, 9.0 + 14.0 * math.sin(math.pi * w), 0.0
            pose[key], pose[toe] = (x, y, z), toes
        bob = 84.0 + 2.5 * abs(math.sin(2 * math.pi * t))
        swing = math.sin(2 * math.pi * t)          # the left arm goes with the right leg
        pose.update(p=(1.2 * math.cos(2 * math.pi * t), -3, bob), sy=-5 * swing,
                    L=(22, 4 + 22 * swing, 88 + 4 * abs(swing)), Le=(0.5, -1, -0.2),
                    R=(-24, 14 + 4 * swing, 98), Re=(-0.6, -0.6, -1), Rh=-20)
        keys.append((round(loop, 3), pose))
    return seconds, dict(STAND, pt=10, s=6, h=2, lk=(0.12, 1, 0), rk=(-0.12, 1, 0)), keys


GESTURES["andar_palo"] = hurried_walk()
# Keys of these gestures are joined in straight lines (no easing): a foot on the ground must not stop at each key.
LINEAR = {"andar_palo"}
WALK_CM_S = {"andar_palo": round(2 * 31.0 / (0.56 * 0.75))}   # 148 cm/s, the pace of the body

# Those that hold a handle, and with which hands: the fingers close on it.
HOLDING = {"cavar": "lr", "cortar_lena": "lr", "segar": "r", "cuidar_ganado": "r", "moler": "lr", "recolectar": "r",
           "andar_palo": "r"}
CLOSED = {"thumb": 22.0, "index": 48.0, "middle": 52.0, "ring": 54.0, "pinky": 54.0}

PARENTS = {"pelvis": "root", "spine_01": "pelvis", "spine_02": "spine_01", "spine_03": "spine_02", "spine_04": "spine_03",
           "spine_05": "spine_04", "neck_01": "spine_05", "neck_02": "neck_01", "head": "neck_02"}
for _s in "lr":
    PARENTS.update({"clavicle_" + _s: "spine_05", "upperarm_" + _s: "clavicle_" + _s, "lowerarm_" + _s: "upperarm_" + _s,
                    "hand_" + _s: "lowerarm_" + _s, "thigh_" + _s: "pelvis", "calf_" + _s: "thigh_" + _s, "foot_" + _s: "calf_" + _s,
                    "ball_" + _s: "foot_" + _s})
ORDER = list(PARENTS)


# ---------------------------------------------------------------------------- vectors and quaternions (x, y, z, w)
def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(a, k):
    return tuple(x * k for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(a):
    size = math.sqrt(dot(a, a))
    return mul(a, 1.0 / size) if size > 1e-9 else (0.0, 0.0, 1.0)


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def qinv(q):
    return (-q[0], -q[1], -q[2], q[3])


def rotate(q, v):
    return qmul(qmul(q, (v[0], v[1], v[2], 0.0)), qinv(q))[:3]


def about(axis, degrees):
    half = math.radians(degrees) * 0.5
    return mul(axis, math.sin(half)) + (math.cos(half),)


def forward(degrees):
    return about((1.0, 0.0, 0.0), -degrees)  # the top goes to +Y


def turn(degrees):
    return about((0.0, 0.0, 1.0), -degrees)  # to the left (+X)


def basis(along, pole):
    a = norm(along)
    p = norm(sub(pole, mul(a, dot(pole, a))))
    return a, p, cross(a, p)


def between(old, new):
    """The rotation that takes the frame `old` (three axes) to `new`."""
    m = [[sum(new[k][i] * old[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    trace = m[0][0] + m[1][1] + m[2][2]
    if trace > 0:
        s = math.sqrt(trace + 1.0) * 2
        return ((m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, 0.25 * s)
    i = max(range(3), key=lambda k: m[k][k])
    j, k = (i + 1) % 3, (i + 2) % 3
    s = math.sqrt(max(1.0 + m[i][i] - m[j][j] - m[k][k], 1e-12)) * 2
    q = [0.0, 0.0, 0.0, (m[k][j] - m[j][k]) / s]
    q[i], q[j], q[k] = 0.25 * s, (m[j][i] + m[i][j]) / s, (m[k][i] + m[i][k]) / s
    return tuple(q)


# ---------------------------------------------------------------------------- the pose
def limb(start, target, pole, first, second):
    """Where the middle joint and the end of a limb of two lengths go."""
    way = sub(target, start)
    far = min(math.sqrt(dot(way, way)), (first + second) * 0.995)
    far = max(far, abs(first - second) + 1.0)
    along, side, _ = basis(way, pole)
    near = (first * first - second * second + far * far) / (2 * far)
    out = math.sqrt(max(first * first - near * near, 0.0))
    return add(start, add(mul(along, near), mul(side, out))), add(start, mul(along, far))


def solve(rest, pose):
    """rest: bone -> (place, rotation) of the body at rest; gives the same for the pose."""
    turned = {"root": (0.0, 0.0, 0.0, 1.0)}
    place = {"root": (0.0, 0.0, 0.0)}

    def put(bone, delta):
        parent = PARENTS[bone]
        place[bone] = add(place[parent], rotate(turned[parent], sub(rest[bone][0], rest[parent][0])))
        turned[bone] = delta

    place["pelvis"] = tuple(pose["p"])
    turned["pelvis"] = qmul(turn(pose["py"]), forward(pose["pt"]))
    for step in range(1, 6):
        put("spine_0%d" % step, qmul(turn(pose["py"] + pose["sy"] * step / 5.0), forward(pose["pt"] + pose["s"] * step / 5.0)))
    chest_tilt, chest_turn = pose["pt"] + pose["s"], pose["py"] + pose["sy"]
    for bone, share in (("neck_01", 0.35), ("neck_02", 0.7), ("head", 1.0)):
        put(bone, qmul(turn(chest_turn + (pose["hy"] - chest_turn) * share), forward(chest_tilt + (pose["h"] - chest_tilt) * share)))
    for side, hand, elbow, lift, foot, knee, toes in (("l", "L", "Le", "Lh", "l", "lk", "lt"), ("r", "R", "Re", "Rh", "r", "rk", "rt")):
        put("clavicle_" + side, turned["spine_05"])
        for bones, target, pole, back in ((("upperarm_", "lowerarm_", "hand_"), pose[hand], pose[elbow], (0.0, -1.0, 0.0)),
                                          (("thigh_", "calf_", "foot_"), pose[foot], pose[knee], (0.0, 1.0, 0.0))):
            one, two, end = [b + side for b in bones]
            put(one, (0.0, 0.0, 0.0, 1.0))
            first = math.dist(rest[one][0], rest[two][0])
            second = math.dist(rest[two][0], rest[end][0])
            joint, tip = limb(place[one], target, pole, first, second)
            _a, bent, _b = basis(sub(target, place[one]), pole)
            turned[one] = between(basis(sub(rest[two][0], rest[one][0]), back), basis(sub(joint, place[one]), bent))
            put(two, between(basis(sub(rest[end][0], rest[two][0]), back), basis(sub(tip, joint), bent)))
            put(end, turned[two])
        turned["hand_" + side] = qmul(about((1.0, 0.0, 0.0), pose[lift]), turned["lowerarm_" + side])
        turned["foot_" + side] = forward(pose[toes])
        put("ball_" + side, turned["foot_" + side] if pose["flat"] or pose[toes] == 0 or pose[toes] > 90 else forward(max(pose[toes] - 40.0, 0.0)))
    if pose["flat"]:
        # Laid back: the feet to where she looked, the head behind, in the middle of the bed and a hand over it.
        laid = about((1.0, 0.0, 0.0), pose["flat"])
        for bone in ORDER:
            x, y, z = rotate(laid, place[bone])
            place[bone] = (x, y + 88.0, z + 14.0)
            turned[bone] = qmul(laid, turned[bone])
    return {bone: (place[bone], qmul(turned[bone], rest[bone][1])) for bone in ORDER}


def pose_at(base, keys, moment, ease=True):
    """Between the keys of a loop, easing in and out of each (or in a straight line, ease=False)."""
    count = len(keys)
    after = next((i for i in range(count) if keys[i][0] > moment), count)
    start, end = keys[after - 1], keys[after % count]
    until = end[0] if after < count else 1.0 + end[0]
    share = (moment - start[0]) / (until - start[0])
    if ease:
        share = share * share * (3 - 2 * share)
    a, b = dict(base, **start[1]), dict(base, **end[1])
    out = {}
    for key, value in a.items():
        other = b[key]
        out[key] = tuple(v + (o - v) * share for v, o in zip(value, other)) if isinstance(value, tuple) else value + (other - value) * share
    return out


def closing(chain, degrees):
    """The axis of a finger (local place and rotation of its three bones) that takes its tip nearest the hand: it was a
    little bent already, so that is closing it and not bending it back."""
    def tip(axis):
        place, turned = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0)
        for local_place, local_turn in chain:
            place = add(place, rotate(turned, local_place))
            turned = qmul(turned, qmul(local_turn, about(axis, degrees)))
        return math.sqrt(dot(place, place))
    axes = [tuple(sign if i == k else 0.0 for i in range(3)) for k in range(3) for sign in (1.0, -1.0)]
    return min(axes, key=tip)


def frames(rest, name):
    seconds, base, keys = GESTURES[name]
    count = int(round(seconds * FPS))
    return [solve(rest, pose_at(base, keys, (i % count) / count, name not in LINEAR)) for i in range(count + 1)]


# ---------------------------------------------------------------------------- in the editor
def make():
    import unreal

    ext = unreal.AnimPoseExtensions
    spaces = unreal.AnimPoseSpaces
    idle = unreal.load_asset(IDLE)
    if idle is None:
        raise RuntimeError("no %s (tools/unreal/maniqui.ps1)" % IDLE)
    options = unreal.AnimPoseEvaluationOptions()
    now = ext.get_anim_pose_at_time(idle, 0.0, options)
    bones = [str(n) for n in ext.get_bone_names(now)]

    def read(transform):
        t, q = transform.translation, transform.rotation
        return (t.x, t.y, t.z), (q.x, q.y, q.z, q.w)

    rest = {bone: read(ext.get_ref_bone_pose(now, bone, spaces.WORLD)) for bone in ["root"] + ORDER}
    fingers = ("thumb", "index", "middle", "ring", "pinky")
    others = {bone: read(ext.get_bone_pose(now, bone, spaces.LOCAL) if bone.startswith(fingers) else ext.get_ref_bone_pose(now, bone, spaces.LOCAL))
              for bone in bones if bone not in PARENTS}
    closed = {}
    for side in "lr":
        for finger, degrees in CLOSED.items():
            chain = ["%s_0%d_%s" % (finger, step, side) for step in (1, 2, 3)]
            if all(bone in others for bone in chain):
                axis = closing([others[bone] for bone in chain], degrees)
                for bone in chain:
                    closed[bone] = (others[bone][0], qmul(others[bone][1], about(axis, degrees)))
    unreal.log("Cabanas: %d huesos de los dedos para coger" % len(closed))
    unreal.EditorAssetLibrary.make_directory(FOLDER)
    for name, (seconds, _base, _keys) in GESTURES.items():
        path = "%s/A_Gesto_%s" % (FOLDER, name)
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            unreal.EditorAssetLibrary.delete_asset(path)
        anim = unreal.EditorAssetLibrary.duplicate_asset(IDLE, path)
        every = frames(rest, name)
        control = anim.controller
        control.open_bracket(unreal.Text("gesto"), False)
        control.set_frame_rate(unreal.FrameRate(FPS, 1), False)
        control.set_number_of_frames(unreal.FrameNumber(len(every) - 1), False)
        control.remove_all_bone_tracks(False)
        ones = [unreal.Vector(1.0, 1.0, 1.0)] * len(every)
        for bone in bones:
            control.add_bone_curve(bone, False)
            if bone in PARENTS:
                places, turns = [], []
                for frame in every:
                    parent = PARENTS[bone]
                    base_place, base_turn = frame[parent] if parent != "root" else rest["root"]
                    places.append(rotate(qinv(base_turn), sub(frame[bone][0], base_place)))
                    turns.append(qmul(qinv(base_turn), frame[bone][1]))
            else:
                still = closed.get(bone, others[bone]) if bone[-1] in HOLDING.get(name, "") else others[bone]
                places = [still[0]] * len(every)
                turns = [still[1]] * len(every)
            control.set_bone_track_keys(bone, [unreal.Vector(*p) for p in places], [unreal.Quat(*q) for q in turns], ones, False)
        control.close_bracket(False)
        unreal.EditorAssetLibrary.save_loaded_asset(anim, False)
        unreal.log("Cabanas: gesto %s, %.1f s, %d fotogramas" % (name, seconds, len(every) - 1))
    return len(GESTURES)


# ---------------------------------------------------------------------------- the check, with no editor
def check_rest():
    """A body with the measures of the mannequin at rest (also for the sheet of tools/render/escenas_juego.py)."""
    one = (0.0, 0.0, 0.0, 1.0)
    rest = {"root": ((0, 0, 0), one), "pelvis": ((0, 0, 94), one), "head": ((0, 4, 160), one), "neck_01": ((0, 1, 149), one), "neck_02": ((0, 2, 155), one)}
    for step, z in enumerate((98, 104, 111, 120, 139), 1):
        rest["spine_0%d" % step] = ((0, 0, z), one)
    for side, k in (("l", 1), ("r", -1)):
        rest.update({"clavicle_" + side: ((k * 2, 0, 144), one), "upperarm_" + side: ((k * 17, 0, 142), one), "lowerarm_" + side: ((k * 32, 0, 120), one),
                     "hand_" + side: ((k * 50, 4, 100), one), "thigh_" + side: ((k * 10, 0, 92), one), "calf_" + side: ((k * 11, 2, 49), one),
                     "foot_" + side: ((k * 12, -2, 9), one), "ball_" + side: ((k * 13, 14, 1), one)})
    return rest


def check():
    """The rest body of check_rest: hands and feet where the poses say, and above the ground."""
    rest = check_rest()
    problems = []
    for name, (seconds, base, keys) in GESTURES.items():
        if [k[0] for k in keys] != sorted({k[0] for k in keys}) or keys[0][0] != 0.0 or not 1.0 <= seconds <= 12.0:
            problems.append("%s: momentos" % name)
        for moment, change in keys:
            pose = dict(base, **change)
            body = solve(rest, pose)
            for bone, key in (("hand_l", "L"), ("hand_r", "R"), ("foot_l", "l"), ("foot_r", "r")):
                away = math.dist(body[bone][0], pose[key])
                if not pose["flat"] and away > 5.0:
                    problems.append("%s en %.2f: %s se queda a %.0f cm" % (name, moment, bone, away))
            low = min(ORDER, key=lambda b: body[b][0][2])
            if body[low][0][2] < -1.5:
                problems.append("%s en %.2f: %s a %.0f cm bajo el suelo" % (name, moment, low, -body[low][0][2]))
    return problems


if __name__ == "__main__":
    found = check()
    print("\n".join(found) if found else "gestos: %d, bien" % len(GESTURES))
    raise SystemExit(1 if found else 0)
