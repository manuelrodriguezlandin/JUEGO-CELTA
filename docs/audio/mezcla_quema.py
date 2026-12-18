"""Castrolandin, M1 sample: the winter burn of the castro's hillside (sonido.md section 16).
A February morning cutting the firebreak with sickles or billhook-knives (hoz o podadera; the axe only
for stumps), the burn in the afternoon lit with hearth embers and heather bundles, kept with green
branches and thrown earth, the wind that turns and the fire that jumps, a roof that catches in the
castro (v2, Iria section 16.10: nobody saves that house; they save its things and guard the next roofs),
and the burnt hill the day after.
Listener: one of the burning crew, on the firebreak line (the castro behind, to the left); in the
roof part, at the castro, by the neighbouring house.
Usage: python3 -I mezcla_quema.py <rawdir> <out.raw>   (stereo float32, 44.1 kHz)
<rawdir> holds the Freesound previews decoded to <id>.raw (ids in docs/audio/fuentes.md section 8).
"""
import sys
import numpy as np

SR = 44100
DUR = 106.0
N = int(SR * DUR)
RAW = sys.argv[1]
rng = np.random.default_rng(870)  # fixed seed: reproducible
mix = np.zeros((N, 2), np.float32)


def load(sid):
    return np.fromfile(f"{RAW}/{sid}.raw", dtype=np.float32).reshape(-1, 2).copy()


def db(x):
    return 10 ** (x / 20)


def spectral(x, lo=None, hi=None):
    """Zero-phase band filter via FFT with smooth skirts."""
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = np.ones_like(f)
    if hi:
        g /= np.sqrt(1 + (f / hi) ** 4)
    if lo:
        g /= np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** 4)
    return np.fft.irfft(X * g[:, None], n=len(x), axis=0).astype(np.float32)


def reverb(x, t60=1.0, wet=0.25, hi=2500):
    n = int(SR * t60)
    t = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)).astype(np.float32) * np.exp(-6.9 * t / t60)[:, None]
    ir = spectral(ir, hi=hi)
    ir /= np.sqrt((ir ** 2).sum(0, keepdims=True))
    L = len(x) + n
    nf = 1 << int(np.ceil(np.log2(L)))
    y = np.fft.irfft(np.fft.rfft(x, nf, axis=0) * np.fft.rfft(ir, nf, axis=0), nf, axis=0)[:L]
    out = np.zeros((L, 2), np.float32)
    out[: len(x)] += x * (1 - wet)
    out += y.astype(np.float32) * wet
    return out


def pan(x, p):
    m = x.mean(1)
    a = (p + 1) * np.pi / 4
    return np.stack([m * np.cos(a), m * np.sin(a)], 1).astype(np.float32)


def moving_pan(x, p0, p1):
    m = x.mean(1)
    a = (np.linspace(p0, p1, len(m)) + 1) * np.pi / 4
    return np.stack([m * np.cos(a), m * np.sin(a)], 1).astype(np.float32)


def env(n, fin=0.05, fout=0.05):
    e = np.ones(n, np.float32)
    a, b = int(fin * SR), int(fout * SR)
    if a:
        e[:a] = np.linspace(0, 1, a)
    if b:
        e[-b:] = np.minimum(e[-b:], np.linspace(1, 0, b))
    return e


def clip(sid, a, b):
    x = load(sid)
    return x[int(a * SR): int(b * SR)]


def distant(x, dist_m, p=0.0, wet=0.2):
    """Section 7.1: air loss of highs with distance, a little more reverb (open hillside: short)."""
    hi = max(900, 12000 - dist_m * 60)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=0.9, wet=min(0.6, wet + dist_m / 500))
    return pan(y, p) * 0.6 + y * 0.4 if p else y


def put(x, at, gain_db, fin=0.05, fout=0.05, curve=None):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    e = env(len(x), fin, fout)
    if curve is not None:
        curve = np.pad(curve, (0, max(0, len(x) - len(curve))), mode="edge")
        e = e * curve[: len(x)]
    mix[i: i + len(x)] += x * e[:, None] * db(gain_db)


def loop(x, dur):
    n = int(dur * SR)
    reps = int(np.ceil(n / len(x))) + 1
    y = np.concatenate([x if k % 2 == 0 else x[::-1] for k in range(reps)])
    return y[:n]


def tame(x, crest_db=12):
    """Soft-clip the sharpest crackles of a noisy layer to crest_db over its RMS (fire is all transients)."""
    c = np.sqrt(np.mean(x ** 2)) * db(crest_db)
    return (c * np.tanh(x / c)).astype(np.float32)


def ramp(dur, points):
    """Gain curve in dB through (time, dB) points, returned as linear factors."""
    t = np.arange(int(dur * SR)) / SR
    ts, ds = zip(*points)
    return db(np.interp(t, ts, ds)).astype(np.float32)


# Stonechat calls (850408, Brittany, single species): the loud call groups, by analysis
CHAT = [(5.6, 6.9), (8.1, 9.4), (10.7, 12.0), (15.5, 16.9), (19.3, 20.7), (23.0, 24.2)]


def chat(k, dist, p, at, g):
    a, b = CHAT[k]
    put(distant(spectral(clip("850408", a, b), lo=1500), dist, p=p), at, g, fin=0.02, fout=0.2)


# Sickle cut into gorse (705228: "cut and drag the grass with a knife and sickle"); the strokes
SICKLE = tame(spectral(clip("705228", 0.6, 6.2), lo=180), 14)


def sickle_work(dur, every=(1.2, 2.6)):
    """One person cutting the firebreak: short slices of the sickle recording, irregular."""
    n = int(dur * SR)
    y = np.zeros((n, 2), np.float32)
    k = 0.2
    while k < dur - 1.2:
        a = rng.uniform(0, len(SICKLE) / SR - 1.0)
        s = SICKLE[int(a * SR): int(a * SR) + int(rng.uniform(0.5, 0.9) * SR)]
        s = s * env(len(s), 0.01, 0.15)[:, None]
        i = int(k * SR)
        y[i: i + len(s)] += s * rng.uniform(0.6, 1.0)
        k += rng.uniform(*every)
    return y


# Beating the flames with a leafy branch: the swish of 254866 (3.0-4.6 s), low-passed (a heavier branch)
SWISH = tame(spectral(clip("254866", 2.9, 4.7), lo=120, hi=3000), 10)


def beat(at, p, g, dist=6):
    put(distant(pan(SWISH, p), dist), at, g, fin=0.01, fout=0.2)


# Earth thrown on embers with a wooden spade (Iria 16.10): only the falls of soil in 384362, not the digging
SOIL = [(7.85, 8.75), (11.85, 12.75), (23.35, 24.55)]


def soil(k, at, p, g, dist=6):
    a, b = SOIL[k]
    s = tame(spectral(clip("384362", a, b), lo=90, hi=5000), 12)
    put(distant(pan(s, p), dist), at, g, fin=0.02, fout=0.25)


# Lighting (Iria 16.10): embers brought from the hearth in a pot, a heather or straw bundle handled,
# a breath on the ember, the first small crackle catching. Puffs of 432170 (male mouth, by analysis)
PUFF = [(4.5, 5.2), (7.5, 8.2), (8.4, 9.0), (10.5, 11.1)]


def light(at, p, dist, g):
    put(distant(pan(spectral(clip("770112", 1.0, 3.5), lo=200), p), dist), at, g + 2, fin=0.1, fout=0.4)
    for j, k in enumerate((0, 1)):
        a, b = PUFF[(k + int(at)) % len(PUFF)]
        put(distant(pan(spectral(clip("432170", a, b), lo=150, hi=6000), p), dist), at + 1.6 + j * 0.9, g - 2,
            fin=0.02, fout=0.15)
    catch = tame(spectral(clip("483309", 2.0 + at % 7, 9.0 + at % 7), lo=300), 12)
    put(distant(pan(catch, p), dist), at + 2.6, g, fin=1.2, fout=1.5)


# ================= 0-17 s: February morning, the firebreak =================
M = 17.0
put(spectral(loop(clip("276294", 5, 40), M + 2), lo=200, hi=3000), 0, 10, fin=2, fout=2)
put(distant(loop(clip("446019", 0, 30), M + 2), 400)[: int((M + 2) * SR)], 0, -13, fin=2, fout=2)
put(distant(pan(sickle_work(M), -0.35), 4), 0.4, -11, fin=0.5, fout=1)        # one cutter, close left
put(distant(pan(sickle_work(M, (1.6, 3.2)), 0.45), 14), 1.1, -15, fin=0.5, fout=1)  # another, further right
chat(0, 35, 0.7, 2.5, -10)
chat(2, 35, 0.7, 9.0, -11)
put(distant(clip("56234", 0, 4.6), 150, p=-0.8), 12.0, -14, fout=0.5)          # carrion crows, far
put(distant(pan(spectral(clip("465699", 2, 9), lo=150, hi=700), 0.1), 20), 6.0, -24, fin=1, fout=1.5)

# ================= 18-44 s: the afternoon burn, going well =================
B = 18.0
put(spectral(loop(clip("276294", 40, 70), 26), lo=200, hi=3000), B, 8, fin=2, fout=0.5)
# Lighting along the line: three people, a little apart, one after another
light(B + 0.3, -0.4, 4, -12)
light(B + 1.8, 0.1, 9, -14)
light(B + 3.2, 0.55, 16, -17)
# The fire, from small to steady, in front (it moves away from the line: the right direction)
small = loop(tame(spectral(clip("564621", 0, 11), lo=60)), 26)
put(distant(pan(small, 0.05), 15), B + 4.0, -1, fin=4, fout=0.5,
    curve=ramp(26, [(0, -12), (6, -4), (25, 0)]))
crackle = loop(tame(clip("755366", 2, 34)), 26)
put(distant(pan(crackle, 0.15), 22), B + 6.0, -8, fin=4, fout=0.5,
    curve=ramp(26, [(0, -10), (8, -2), (25, 0)]))
# The crew on the line: voices without words, low and calm (section 6)
put(distant(pan(spectral(clip("465699", 9, 21), lo=150, hi=700), -0.3), 10), B + 4.0, -13, fin=1.5, fout=2)
# Someone beats a tongue of fire back at the edge, now and then
for at, p in ((B + 9.0, -0.5), (B + 9.7, -0.5), (B + 15.5, 0.4), (B + 21.0, -0.2), (B + 21.6, -0.2)):
    beat(at, p, -17)
# ...and someone throws a spadeful of earth on the embers at the edge, between the branches
soil(0, B + 12.5, -0.35, 1)
soil(2, B + 23.0, 0.1, -1, dist=9)
chat(3, 60, -0.8, B + 12.0, -16)                         # the stonechat, further now
put(distant(clip("56234", 0, 4.6), 200, p=0.9), B + 18.0, -18, fout=0.5)

# ================= 44-60 s: the wind turns, the fire jumps =================
W = 44.0
# A gust rises from the right: wind up 14 dB, broader
gust = spectral(loop(clip("276294", 70, 100), 17), lo=120, hi=5000)
put(pan(gust, 0.5) * 0.5 + gust * 0.5, W, 6, fin=0.5, fout=2.5,
    curve=ramp(17, [(0, 0), (3, 12), (8, 14), (13, 10), (17, 4)]))
# The fire roars and comes round to the right (towards the next patch of the hill)
roar = loop(tame(spectral(clip("564621", 0, 11), lo=50)), 17)
put(distant(moving_pan(roar, 0.05, 0.85), 10), W, -3, fin=0.3, fout=3,
    curve=ramp(17, [(0, 0), (3, 7), (9, 8), (17, 0)]))
crack2 = loop(tame(clip("755366", 4, 30)), 17)
put(distant(moving_pan(crack2, 0.15, 0.9), 12), W, -9, fin=0.3, fout=3,
    curve=ramp(17, [(0, 0), (3, 8), (9, 8), (17, -4)]))
# Voices rise: calls without words, closer and quicker; people run along the edge
put(distant(pan(spectral(clip("465699", 14, 26), lo=180, hi=900), 0.2), 12), W + 2.0, -10, fin=0.5, fout=2)
for at, p0, p1 in ((W + 3.0, -0.2, 0.6), (W + 4.2, -0.4, 0.5), (W + 6.0, 0.0, 0.8)):
    r = spectral(clip("770097", 18.0 + rng.uniform(0, 3), 24.5), lo=120)
    put(distant(moving_pan(r, p0, p1), 8), at, -14, fout=0.8)
for at, p in ((W + 5.0, 0.5), (W + 5.6, 0.5), (W + 7.5, 0.7), (W + 8.1, 0.7), (W + 8.7, 0.7)):
    beat(at, p, -14, dist=8)
soil(1, W + 9.6, 0.6, 4, dist=9)

# ================= 61-83 s: the roof that catches (sonido.md 16.6), heard at the castro =================
R = 61.0
RL = 22.0
put(spectral(loop(clip("276294", 20, 50), RL), lo=200, hi=3000), R, 10, fin=1.5, fout=1.5)
# Straw roof on fire (846861, by analysis: rumble below 300 Hz cut, the hiss and crackle above), front right:
# a dry hiss that grows fast, a short roar, then lower
roof = loop(tame(spectral(clip("846861", 14, 50), lo=700), 12), RL)
put(distant(pan(roof, 0.45), 14), R + 0.5, 28, fin=1.0, fout=2,
    curve=ramp(RL, [(0, -14), (4, -2), (9, 2), (15, 0), (21, -6)]))
put(distant(pan(loop(tame(spectral(clip("564621", 0, 8), lo=80, hi=4000)), RL), 0.4), 16), R + 3.0, -8,
    fin=2, fout=2, curve=ramp(RL, [(0, -10), (5, 0), (12, 0), (19, -8)]))
# Warning calls without words (454062, shouting heard far, low-passed and slowed to adult pitch)


def call(a, b, at, p, g, dist=20):
    c = spectral(clip("454062", a, b), lo=200, hi=1000)
    t = np.arange(0, len(c) - 1, 0.82)
    c = np.stack([np.interp(t, np.arange(len(c)), c[:, ch]) for ch in (0, 1)], 1).astype(np.float32)
    put(distant(pan(c, p), dist), at, g, fin=0.05, fout=0.3)


call(30.9, 32.6, R + 2.5, 0.6, 1)
call(13.9, 15.4, R + 5.0, -0.5, -1, dist=25)
call(35.2, 36.4, R + 9.5, 0.2, 0)
call(45.8, 47.2, R + 15.5, -0.3, -1, dist=25)
put(distant(pan(spectral(clip("465699", 14, 34), lo=180, hi=900), -0.1), 12), R + 3.0, -9, fin=1, fout=2)
# Neighbours guarding the next roof: sticks on thatch (319208), close left, in bursts
HITS = [0.0, 2.0, 5.0, 11.0, 13.5, 16.5, 19.5]
k = 0
for at in (4.0, 4.5, 5.2, 7.8, 8.3, 10.6, 11.0, 11.6, 14.2, 14.7, 17.3, 17.9):
    h0 = HITS[k % len(HITS)]
    k += 1
    put(distant(pan(spectral(clip("319208", h0, h0 + 0.6), lo=120), -0.45), 5), R + at, 1, fin=0.01, fout=0.2)
# A pot of water thrown on a neighbouring roof (763461, poured on grass), twice
put(distant(pan(spectral(clip("763461", 0.4, 3.4), lo=150), -0.3), 7), R + 9.0, 1, fin=0.05, fout=0.8)
put(distant(pan(spectral(clip("763461", 4.0, 6.5), lo=150), -0.6), 9), R + 16.0, 2, fin=0.05, fout=0.8)
# Running steps between the houses
for at, p0, p1 in ((R + 1.5, 0.3, -0.5), (R + 12.5, -0.6, 0.2)):
    r = spectral(clip("770097", 18.0 + rng.uniform(0, 3), 23.5), lo=120)
    put(distant(moving_pan(r, p0, p1), 8), at, -14, fout=0.8)

# ================= 83-85 s: cut (in the game, the night passes) =================
# ================= 85-106 s: the day after, the burnt hill =================
D = 85.0
DL = DUR - D
# Wind over bare ground: no leaves to rustle, so only the low body of it, quieter
put(spectral(loop(clip("276294", 60, 85), DL), lo=150, hi=1200), D, 14, fin=3, fout=3)
put(distant(loop(clip("446019", 30, 55), DL), 400)[: int(DL * SR)], D, -13, fin=3, fout=3)
# Embers still ticking here and there, very low and close
put(pan(spectral(clip("755366", 10, 10 + DL), lo=1500, hi=6000), -0.4), D + 1.0, -30, fin=3, fout=4)
put(distant(clip("56234", 0, 4.6), 80, p=0.6), D + 5.0, -10, fout=0.5)        # crows come to the burnt ground
chat(4, 50, -0.7, D + 10.0, -14)                         # a stonechat on a burnt stem
# Slow steps of someone walking the black ground to look (no voices)
put(distant(pan(spectral(clip("231317", 0, 3.2), lo=150), 0.2), 6), D + 13.0, -16, fin=0.1, fout=0.5)
chat(5, 50, -0.6, D + 16.0, -15)

# master: fade in, the cut (2 s down, 1 s silence, 2 s up), fade out; and the morning-to-afternoon dip
m = np.ones(N, np.float32)
m[: int(1.5 * SR)] = np.linspace(0, 1, int(1.5 * SR))
a, b = int(16.0 * SR), int(17.0 * SR)
m[a:b] = np.linspace(1, 0.15, b - a)
c = int(19.0 * SR)
m[b:c] = np.linspace(0.15, 1, c - b)
# escape to roof: a 2 s dip (same evening, another place)
a, b, c = int(59.0 * SR), int(61.0 * SR), int(62.5 * SR)
m[a:b] = np.linspace(1, 0.1, b - a)
m[b:c] = np.linspace(0.1, 1, c - b)
a, b, c = int(81.0 * SR), int(83.0 * SR), int(84.0 * SR)
m[a:b] = np.linspace(1, 0, b - a)
m[b:c] = 0
m[c: int(D * SR) + int(1.5 * SR)] = np.linspace(0, 1, int(D * SR) + int(1.5 * SR) - c)
m[-int(4 * SR):] *= np.linspace(1, 0, int(4 * SR))
mix *= m[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("peak", float(np.max(np.abs(mix))), "nan", bool(np.isnan(mix).any()))
