"""Sound level of detail by camera distance (decision 0040 section 5; sonido.md section 14).

One autumn morning in Castrolandin heard from a camera that comes down from the district view
(~1500 m) to the castro, the street and first person, and goes back up. Recordings only (Freesound
CC0 previews, licences in docs/licencias.md); no synthesis.

Model (what Unreal should do, simplified here):
  - listener at an effective distance: D = sqrt((K_LISTEN * H)^2 + r^2), H = camera height, r = the
    source's horizontal distance to the focus point (game convention, sonido.md 14.2);
  - spreading loss -20 log10(D / 10 m) from each source's level at 10 m, air absorption by
    cross-fading three low-passed versions, more reverb with distance;
  - detail bands with hysteresis (down/up thresholds) and smoothed fades; individual sources and the
    aggregated croa bed are equal-power complements; first-person sounds only in person mode.

Usage: python3 -I camara_lod.py <wavdir> <out.raw>   (stereo float32 44.1 kHz). Fixed seed.
"""
import sys

import numpy as np

SR = 44100
DUR = 56.0
N = int(SR * DUR)
WAV = sys.argv[1]
rng = np.random.default_rng(290)
T = np.arange(N) / SR
K_LISTEN = 0.5


def db(x):
    return 10 ** (x / 20)


def load(sid):
    return np.fromfile(f"{WAV}/{sid}.raw", dtype=np.float32).reshape(-1, 2).copy()


def spectral(x, lo=None, hi=None):
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = np.ones_like(f)
    if hi:
        g /= np.sqrt(1 + (f / hi) ** 4)
    if lo:
        g /= np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** 4)
    return np.fft.irfft(X * g[:, None], n=len(x), axis=0).astype(np.float32)


def env(n, fin, fout):
    e = np.ones(n, np.float32)
    a, b = int(fin * SR), int(fout * SR)
    if a:
        e[:a] = np.linspace(0, 1, a)
    if b:
        e[-b:] = np.minimum(e[-b:], np.linspace(1, 0, b))
    return e


def clip(sid, a, b, fin=0.02, fout=0.05):
    x = load(sid)[int(a * SR) : int(b * SR)]
    return x * env(len(x), fin, fout)[:, None]


def loop(sid, a, b, xf=0.6):
    """The clip repeated with cross-fades to cover the whole timeline (a bed or a steady worker)."""
    x = load(sid)[int(a * SR) : int(b * SR)]
    k = int(xf * SR)
    out = np.zeros((N + len(x), 2), np.float32)
    i = 0
    while i < N:
        out[i : i + len(x)] += x * env(len(x), xf, xf)[:, None]
        i += len(x) - k
    return out[:N]


def at(x, t0):
    """Place a one-shot on the timeline."""
    out = np.zeros((N, 2), np.float32)
    i = int(t0 * SR)
    x = x[: N - i]
    out[i : i + len(x)] = x
    return out


def reverb(x, t60=2.0, hi=2500):
    n = int(SR * t60)
    t = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)).astype(np.float32) * np.exp(-6.9 * t / t60)[:, None]
    ir = spectral(ir, hi=hi)
    nf = 1 << int(np.ceil(np.log2(len(x) + n)))
    # unit mean power gain over 100 Hz-2 kHz (a plain energy normalisation of a low-passed IR
    # boosts the lows by ~9 dB and makes a steady tone like the horn jump by bin)
    R = np.abs(np.fft.rfft(ir, axis=0)) ** 2
    f = np.fft.rfftfreq(n, 1 / SR)
    ir /= np.sqrt(R[(f > 100) & (f < 2000)].mean(0, keepdims=True))
    y = np.fft.irfft(np.fft.rfft(x, nf, axis=0) * np.fft.rfft(ir, nf, axis=0), nf, axis=0)
    return y[: len(x)].astype(np.float32)


def small_cow(x):
    """sonido.md 4.1: Iron Age cattle were smaller: +1.5 semitones, less low end."""
    r = 2 ** (1.5 / 12)
    t = np.arange(int(len(x) / r)) * r
    y = np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)
    return spectral(y, lo=160)


# ---------- Camera: height H(t) in metres and person mode ----------
KEYS = [(0, 1500), (7, 1500), (17, 250), (21, 120), (29, 15), (30.5, 1.7), (41, 1.7), (42.5, 15),
        (52, 1500), (56, 1500)]
kt, kh = zip(*KEYS)
H = np.exp(np.interp(T, kt, np.log(kh)))                       # log-linear: steady feel of zoom
person = ((T >= 30.0) & (T < 41.5)).astype(np.float32)          # person mode switch

# ---------- Detail bands with hysteresis (sonido.md 14.1) ----------
FR = 100                                                      # control rate, Hz
Hc = H[:: SR // FR]
# band 0 district, 1 castro, 2 street; (enter going down, leave going up)
DOWN = {1: 500.0, 2: 80.0}
UP = {1: 700.0, 2: 120.0}
band = np.zeros(len(Hc), int)
b = 0
for i, h in enumerate(Hc):
    if b < 2 and h < DOWN[b + 1]:
        b += 1
    elif b > 0 and h > UP[b]:
        b -= 1
    band[i] = b
SHORT_DOWN, SHORT_UP = 30.0, 45.0                             # short-range sources (fire, robin)
short = np.zeros(len(Hc))
s = 0
for i, h in enumerate(Hc):
    s = 1 if (h < SHORT_DOWN or (s and h < SHORT_UP)) else 0
    short[i] = s


def smooth(target, seconds):
    """One-pole fade at the control rate (about `seconds` to 95 %)."""
    a = 1 - np.exp(-3 / (seconds * FR))
    y = np.zeros(len(target))
    v = target[0]
    for i, x in enumerate(target):
        v += (x - v) * a
        y[i] = v
    return np.interp(T, np.arange(len(target)) / FR, y)


w_ind = smooth((band == 2).astype(float), 1.5)                # individual sources (street and closer)
w_short = smooth(short, 1.0)
w_bed = np.sqrt(np.clip(1 - w_ind ** 2, 0, 1))                # the aggregated croa bed, equal power
w_self = smooth(person[:: SR // FR], 0.8)

mix = np.zeros((N, 2), np.float32)
log = []


def source(x, r, level10, pan=0.0, weight=None, name="", wet_max=0.75):
    """A point source at horizontal distance r from the focus, `level10` dB at 10 m."""
    D = np.sqrt((K_LISTEN * H) ** 2 + r ** 2)
    g = db(level10) * np.minimum(10 / np.maximum(D, 1.0), 3.0)
    if weight is not None:
        g = g * weight
    # air absorption: full band -> 4 kHz -> 1.2 kHz as D goes 30 -> 150 -> 700 m
    u = np.clip(np.log(D / 30) / np.log(150 / 30), 0, 1)
    v = np.clip(np.log(D / 150) / np.log(700 / 150), 0, 1)
    y = x * (1 - u)[:, None] + spectral(x, hi=4000) * (u * (1 - v))[:, None] + spectral(x, hi=1200) * v[:, None]
    wet = np.clip(0.15 + D / 900, 0.15, wet_max)
    y = y * (1 - wet)[:, None] + reverb(y) * wet[:, None]
    # from high up everything sits near the centre of the picture
    p = pan * np.clip(1 - H / 500, 0.15, 1.0)
    a = (p + 1) * np.pi / 4
    m = y.mean(1)
    st = np.stack([m * np.cos(a), m * np.sin(a)], 1) * np.sqrt(2) * 0.7 + y * 0.3
    c = (st * g[:, None]).astype(np.float32)
    mix[:] += c
    k = N // SR
    r = 20 * np.log10(np.sqrt((c[: k * SR].reshape(k, SR, 2) ** 2).mean((1, 2))) + 1e-9)
    log.append(f"{name} (dB RMS by second: " + " ".join(f"{v:.0f}" for v in r) + ")")


# ---------- A. Beds (always): river below, wind that grows with height ----------
river = spectral(loop("446019", 0, 60), hi=1500)
mix += river * db(-27)
wind = loop("276294", 5, 85)
w_high = np.clip(np.log(H / 60) / np.log(1500 / 60), 0, 1)
mix += wind * (db(-16) + (db(-2) - db(-16)) * w_high)[:, None]

# ---------- Long range (always on, physics only): horn, dog, axe, crows ----------
horn = load("835316")[int(0.2 * SR) : int(11.7 * SR)]           # two real blasts of the cattle horn
source(at(horn * env(len(horn), 0.01, 0.4)[:, None], 2.5), 150, 4, -0.3, name="cuerno", wet_max=0.35)  # steady tone: a drier mix keeps the
# random reverb from lifting one blast by several dB
for t0, a, b_ in ((9.0, 0.8, 2.8), (47.0, 5.0, 7.1), (53.0, 8.6, 10.0)):
    source(at(clip("440865", a, b_), t0), 220, 36, 0.6, name="perro")
axe = np.zeros((N, 2), np.float32)
for t0 in (0.5, 13.0, 26.0, 39.0):
    axe += at(clip("753925", 0.0, 12.9, 0.01, 0.3), t0)
source(axe, 400, 16, -0.7, name="hacha en el robledal")
for t0, p in ((15.0, 0.8), (49.5, -0.6)):
    source(at(clip("56234", 0, 4.7), t0), 250, 6, p, name="cornejas")

# ---------- The croa as one bed (district and castro views) ----------
croa = (spectral(loop("465699", 0, 27.5), lo=150, hi=650) * db(-4)      # voices, no words
        + loop("179365", 0, 15) * db(-6)                              # stone work
        + loop("535629", 2, 12.3) * db(-9))                           # wooden mallet
source(croa, 60, 14, 0.0, weight=w_bed, name="lecho de la croa")

# ---------- Individual sources (street view and closer) ----------
source(loop("179365", 0, 15), 22, -3, -0.65, weight=w_ind, name="canteria")
source(loop("535629", 2, 12.3), 38, -6, 0.55, weight=w_ind, name="mazo")
source(spectral(loop("371377", 0, 38), hi=2500), 30, -12, 0.3, weight=w_ind, name="ninos")
source(loop("210511", 0, 30), 55, -9, -0.35, weight=w_ind, name="ovejas")
cow = np.zeros((N, 2), np.float32)
for t0 in (23.5, 33.0, 45.0):
    cow += at(small_cow(clip("163727", 0, 4.5)), t0)
source(cow, 45, -10, 0.75, weight=w_ind, name="vaca")
# short range: fire at a doorway, the robin on a roof
source(loop("414767", 0, 60), 7, -20, 0.25, weight=w_short, name="fuego")
source(loop("418425", 0.5, 15.5), 16, -16, -0.5, weight=w_short, name="petirrojo")

# ---------- First person only: steps, breath, wool, own tool, the talk beside you ----------
steps = at(clip("231317", 0.2, 6.2, 0.05, 0.3), 31.0) * db(-12)
breath = at(clip("512741", 0.2, 11.5, 0.3, 0.6), 30.5) * db(-12)
cloth = np.zeros((N, 2), np.float32)
for t0, a in ((31.4, 20.0), (33.2, 41.0), (35.0, 77.0), (37.2, 102.0)):
    cloth += at(spectral(clip("188208", a, a + 0.6, 0.05, 0.2), lo=120), t0) * db(-10)
tool = at(clip("535629", 5.42, 8.46, 0.01, 0.2), 37.4) * db(-7)          # the mallet in your hands
talk = spectral(at(clip("465699", 4.0, 9.0, 0.4, 0.6), 35.5), lo=180, hi=700) * db(-6)
a = (0.55 + 1) * np.pi / 4
talk = np.stack([talk.mean(1) * np.cos(a), talk.mean(1) * np.sin(a)], 1) * np.sqrt(2)
mix += (steps + breath + cloth + tool + talk) * w_self[:, None]

# ---------- Out ----------
mix *= env(N, 2.0, 2.5)[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("sources:\n" + "\n".join(log))
print("band changes (s):", [round(i / FR, 2) for i in np.flatnonzero(np.diff(band)) + 1])
print("short-range changes (s):", [round(i / FR, 2) for i in np.flatnonzero(np.diff(short)) + 1])
