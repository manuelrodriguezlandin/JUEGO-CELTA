"""Castrolandin sample soundscape: autumn morning, drizzle, croa at work, a shower arrives.
Usage: python3 -I mix.py <wavdir> <out.raw>   (stereo float32, 44.1 kHz)
"""
import sys
import numpy as np

SR = 44100
DUR = 80.0
N = int(SR * DUR)
WAV = sys.argv[1]
rng = np.random.default_rng(300)  # fixed seed: reproducible
mix = np.zeros((N, 2), np.float32)


def load(sid):
    return np.fromfile(f"{WAV}/{sid}.raw", dtype=np.float32).reshape(-1, 2).copy()


def db(x):
    return 10 ** (x / 20)


def spectral(x, lo=None, hi=None, tilt=0.0):
    """Zero-phase band filter via FFT with smooth (2nd-order-like) skirts."""
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = np.ones_like(f)
    if hi:
        g /= np.sqrt(1 + (f / hi) ** 4)
    if lo:
        g /= np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** 4)
    if tilt:
        g *= (np.maximum(f, 20) / 1000) ** (tilt / 6.02)  # dB per octave
    return np.fft.irfft(X * g[:, None] if x.ndim == 2 else X * g, n=len(x), axis=0).astype(np.float32)


def reverb(x, t60=0.9, wet=0.3, hi=3000):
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
    """p in [-1, 1]; constant power on a mono fold-down."""
    m = x.mean(1)
    a = (p + 1) * np.pi / 4
    return np.stack([m * np.cos(a), m * np.sin(a)], 1).astype(np.float32)


def env(n, fin=0.05, fout=0.05):
    e = np.ones(n, np.float32)
    a, b = int(fin * SR), int(fout * SR)
    if a:
        e[:a] = np.linspace(0, 1, a)
    if b:
        e[-b:] = np.minimum(e[-b:], np.linspace(1, 0, b))
    return e


def place(x, at, gain_db, fin=0.05, fout=0.05):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    mix[i : i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


def clip(sid, a, b):
    x = load(sid)
    return x[int(a * SR) : int(b * SR)]


def pitch_up(x, semitones):
    """Resample to raise pitch (and shorten): a smaller animal, a shorter call."""
    r = 2 ** (semitones / 12)
    t = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Design doc 4.1: Iron Age cattle ~108.5 cm at the withers -> +1.5 semitones, less low end."""
    return spectral(pitch_up(x, 1.5), lo=160)


def distant(x, dist_m, p=0.0, wet=0.35):
    """Distance cue: high-frequency loss and more reverb with distance."""
    hi = max(1200, 12000 - dist_m * 60)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=1.2, wet=min(0.8, wet + dist_m / 400), hi=2500)
    return pan(y, p) * 0.6 + y * 0.4 if p else y


# ---------- 1. Bed: drizzle (0-55 s), then the shower (52-80 s) ----------
bed = clip("28136", 0, 51)          # light rain under trees, N Spain (CC BY 4.0)
place(bed, 0, -6, fin=3, fout=6)
# Small birds in the oak wood: only single-species recordings with a known species.
# (521360, "Birds in Rain (Scotland)", was dropped: its species are not listed, see README.)
for at, a0, a1, d, p_, g in ((9, 3.3, 10.0, 70, -0.6, -14), (30, 27.6, 34.0, 90, -0.75, -16),
                             (41, 38.8, 45.8, 80, -0.5, -17)):
    place(distant(spectral(clip("734533", a0, a1), lo=2500), d, p=p_), at, g, fin=0.3, fout=0.5)  # wren
heavy = clip("26220", 5, 40)        # heavy rain (CC0)
place(heavy, 47, -9, fin=8, fout=0.1)
# Wind in the leaves: a gust front precedes the shower
wind = clip("276294", 20, 80)
w = np.ones(len(wind), np.float32) * db(-20)
gust = (np.arange(len(wind)) / SR)
w *= 1 + 2.5 * np.exp(-((gust - 30) / 6) ** 2)   # peak at ~50 s on the timeline
mix[int(20 * SR) : int(20 * SR) + len(wind)] += wind * w[:, None] * env(len(wind), 4, 6)[:, None]
# River Gallo, far below
river = spectral(clip("446019", 0, 55), hi=1500)
place(river, 0, -24, fin=4, fout=6)

# ---------- 2. Birds and wild animals ----------
place(distant(clip("418425", 0.5, 8.6), 25, p=0.5), 4, -9)     # robin (autumn song)
place(distant(clip("418425", 10.5, 15.5), 30, p=0.6), 21, -12)
place(distant(clip("56234", 0, 4.7), 120, p=-0.7), 2, -10)    # crows, far
place(distant(clip("56234", 0, 4.7), 160, p=0.8), 45, -13)

# ---------- 3. Work in the croa ----------
# 3a. Saddle quern (synthesised): stone rubbing stone, ~0.75 strokes/s, house door at left
def quern(dur):
    n = int(dur * SR)
    t = np.arange(n) / SR
    rate = 0.75 + 0.03 * np.sin(2 * np.pi * 0.05 * t)
    ph = np.cumsum(rate) / SR
    stroke = np.abs(np.sin(np.pi * ph)) ** 1.5            # push and pull
    grit = rng.standard_normal(n).astype(np.float32)
    grit *= 1 + 0.8 * (rng.random(n) < 0.002)               # grain crunches
    body = spectral(grit, lo=180, hi=2200, tilt=-2)
    bump = spectral(rng.standard_normal(n).astype(np.float32), lo=60, hi=250) * 0.6
    y = (body + bump) * stroke * (0.9 + 0.1 * np.sin(2 * np.pi * 0.21 * t))
    y /= np.sqrt(np.mean(y ** 2)) + 1e-9
    return np.stack([y, y], 1) * 0.1


q = reverb(pan(quern(34), -0.55), t60=0.5, wet=0.25)
place(q, 7, -15, fin=2, fout=3)

# 3b. Stone dressing at the parapet (synthesised hammer-stone / pick blows + recorded chips)
def stone_blow():
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    click = rng.standard_normal(n).astype(np.float32) * np.exp(-t / 0.004)
    ring = sum(np.sin(2 * np.pi * f * t + rng.random() * 6) * np.exp(-t / d) * a
               for f, d, a in ((rng.uniform(1700, 2300), 0.035, 0.5),
                               (rng.uniform(2900, 3600), 0.02, 0.35),
                               (rng.uniform(450, 650), 0.05, 0.4)))
    thud = spectral(rng.standard_normal(n).astype(np.float32), lo=80, hi=600) * np.exp(-t / 0.03)
    y = spectral(click, lo=600) * 0.8 + ring + thud * 0.8
    return (y / np.max(np.abs(y))).astype(np.float32)


blows = np.zeros((int(26 * SR), 2), np.float32)
t = 0.0
while t < 25:
    b = stone_blow()
    i = int(t * SR)
    blows[i : i + len(b)] += np.stack([b, b], 1) * rng.uniform(0.6, 1.0)
    t += rng.uniform(0.9, 1.5) if rng.random() > 0.15 else rng.uniform(3, 5)   # pauses
place(distant(blows, 35, p=0.45), 12, -19, fin=0.5, fout=2)
chips = clip("179365", 0, 12)       # small rock hits (CC0)
place(distant(chips, 40, p=0.5), 15, -18)
# Stones rolling off the heap at the wall, and a larger one later
place(distant(clip("567251", 0, 4.2), 30, p=0.6), 26.5, -12)
place(distant(clip("567249", 0, 4.2), 45, p=0.3), 39, -13)

# 3c. Axe in the oak wood beyond the croa
place(distant(clip("753925", 0, 12.9), 180, p=-0.8), 18, -14, fin=0.2, fout=1)
place(distant(clip("753925", 0, 9), 180, p=-0.8), 31.5, -15, fin=0.2, fout=1)

# 3d. Wooden mallet driving stakes (fence of the cattle pen)
place(distant(clip("535629", 2, 12.3), 60, p=-0.2), 42, -14)

# ---------- 4. Voices without words (P3) ----------
# Crowd murmur, band-limited so no word is intelligible
murmur = spectral(clip("465699", 0, 27.5), lo=150, hi=650)
murmur = np.concatenate([murmur, murmur[::-1]])          # 55 s, no seam click
place(reverb(murmur, t60=1.0, wet=0.4, hi=1500), 3, -17, fin=3, fout=5)
# Children playing, far (in the croa, under the drizzle)
kids = spectral(clip("371377", 0, 22), hi=2500)
place(distant(kids, 50, p=-0.3), 23, -17, fin=2, fout=3)
place(distant(spectral(clip("342838", 12.6, 15.2), hi=3000), 25, p=0.2), 33, -15)  # giggle

# ---------- 5. Livestock and dog ----------
place(distant(small_cow(clip("163727", 0, 2.6)), 90, p=-0.4), 11, -18, fout=0.4)    # cow, pen (smaller Iron Age cow)
place(distant(clip("210511", 0.9, 2.6), 70, p=0.7), 19, -12)            # sheep
place(distant(clip("210511", 5.8, 7.2), 80, p=0.75), 22.5, -14)
place(distant(clip("581240", 0, 1.5), 40, p=-0.6), 35, -12)            # goat
place(distant(clip("257858", 0.4, 3.0), 30, p=-0.1), 44, -16)          # pig
place(distant(clip("440865", 0.3, 9.0), 140, p=0.9), 29, -12)          # dog, far

# ---------- 6. The shower: thunder, running steps, shelter ----------
place(clip("778374", 2, 23.8), 49.5, -8, fin=1, fout=4)
place(spectral(clip("231317", 0, 6), hi=6000), 58, -12, fin=0.3, fout=0.8)
# 66 s: we step inside the hut — outside becomes muffled, the hearth fire takes over
cut = int(66 * SR)
tail = mix[cut:].copy()
ramp = np.clip((np.arange(len(tail)) / SR) / 1.5, 0, 1)[:, None]
mix[cut:] = tail * (1 - ramp) + spectral(tail, hi=900) * db(-4) * ramp
fire = clip("414767", 5, 20)
place(reverb(fire, t60=0.4, wet=0.2), 65.5, -12, fin=2, fout=3)
place(reverb(pan(quern(12), 0.3), t60=0.35, wet=0.2), 70, -22, fin=2, fout=3)  # grinding resumes indoors

# master fade
mix *= env(N, 1.0, 3.0)[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("peak", float(np.max(np.abs(mix))))
