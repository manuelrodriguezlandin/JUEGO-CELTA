"""Castrolandin third sample: a hot July afternoon, reaping the winter cereal with iron sickles.
Heard from the edge of the field on the slope below the croa: three reapers, wind in the ripe
cereal, field crickets, a skylark, swallows hunting over the stubble, livestock far up on the hill.
No threshing (flail not confirmed by Iria), no cicadas (Mediterranean), no metal besides the sickle.
Usage: python3 -I mezcla_verano.py <rawdir> <out.raw>   (stereo float32, 44.1 kHz)
"""
import sys
import numpy as np

SR = 44100
DUR = 80.0
N = int(SR * DUR)
RAW = sys.argv[1]
rng = np.random.default_rng(302)  # fixed seed: reproducible
mix = np.zeros((N, 2), np.float32)
t = np.arange(N) / SR


def load(sid):
    return np.fromfile(f"{RAW}/{sid}.raw", dtype=np.float32).reshape(-1, 2).copy()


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
        g *= (np.maximum(f, 20) / 1000) ** (tilt / 6.02)
    return np.fft.irfft(X * g[:, None] if x.ndim == 2 else X * g, n=len(x), axis=0).astype(np.float32)


def reverb(x, t60=0.9, wet=0.3, hi=3000):
    n = int(SR * t60)
    tt = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)).astype(np.float32) * np.exp(-6.9 * tt / t60)[:, None]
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
    """Constant-power pan; p may be a scalar or a per-sample array (moving source)."""
    m = x.mean(1)
    a = (np.asarray(p) + 1) * np.pi / 4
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
    return x[int(a * SR) : int(b * SR)]


def distant(x, dist_m, p=0.0, wet=0.25):
    """Open field: little reverb (no walls), air absorption on the highs."""
    hi = max(1500, 14000 - dist_m * 45)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=0.8, wet=min(0.6, wet + dist_m / 800), hi=3000)
    return pan(y, p) * 0.7 + y * 0.3 if p else y


def pitch_up(x, semitones):
    r = 2 ** (semitones / 12)
    tt = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(tt, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Design doc 4.1: Iron Age cattle ~108.5 cm at the withers -> +1.5 semitones, less low end."""
    return spectral(pitch_up(x, 1.5), lo=160)


def put(x, at, gain_db, fin=0.05, fout=0.05):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    mix[i : i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


# ---------- Bed: wind in the ripe cereal and the oak edge ----------
wind = spectral(clip("38976", 10, 90), lo=120)                          # wind through a wheat field (CC0, England)
put(wind, 0, 0, fin=3, fout=4)
leaves = spectral(clip("276294", 5, 85), hi=6000)     # oak edge of the field, far left (CC0)
put(distant(leaves, 80, p=-0.7), 0, -7, fin=3, fout=4)
river = spectral(clip("446019", 0, 63), hi=2500)      # the Gallo far below, low in July (CC0)
river = np.concatenate([river, river[::-1]])          # mirrored loop: no click at the seam
put(river, 0, -30, fin=4, fout=4)


# ---------- Insects: field crickets (own synthesis) and bees ----------
def cricket(dur, f0, rate, nsyl=4):
    """Field cricket (Gryllus campestris) calling song: chirps of 3-4 syllables (~22 ms, every ~40 ms),
    ~3 chirps/s on a hot afternoon, pure carrier around 4.2-5 kHz [RECONSTRUCTION: approximate
    parameters from general bioacoustics, not measured]. Includes short silences between bouts."""
    n = int(dur * SR)
    y = np.zeros(n, np.float32)
    syl = int(0.022 * SR)
    st = np.arange(syl) / SR
    shape = np.sin(np.pi * np.arange(syl) / syl) ** 0.6
    k = rng.uniform(0, 0.3)
    while k < dur - 0.3:
        if rng.random() < 0.04:                          # a pause between bouts
            k += rng.uniform(1.0, 3.0)
            continue
        for j in range(nsyl if rng.random() < 0.7 else nsyl - 1):
            i = int((k + j * 0.040) * SR)
            if i + syl >= n:
                break
            ff = f0 * (1 - 0.015 * st / st[-1])           # slight downward glide in each syllable
            ph = 2 * np.pi * np.cumsum(ff) / SR
            y[i : i + syl] += (np.sin(ph) + 0.08 * np.sin(2 * ph)) * shape
        k += 1.0 / rate * rng.uniform(0.93, 1.07)
    return np.stack([y, y], 1)


for f0, rate, dist, p, g in ((4650, 3.3, 6, 0.55, -25), (4380, 3.0, 18, -0.3, -27),
                             (4900, 3.6, 30, 0.1, -29), (4500, 3.1, 45, -0.75, -31), (4750, 3.4, 60, 0.8, -32)):
    put(distant(cricket(DUR, f0, rate), dist, p=p, wet=0.15)[:N], 0, g - 2, fin=2, fout=4)
bees = spectral(clip("407172", 2, 30), lo=150, hi=6000)  # bees on the heather by the field edge (CC0)
put(distant(bees, 12, p=0.7), 3, -24, fin=4, fout=5)

# ---------- Birds (native species, single-species recordings or own synthesis) ----------
lark = spectral(clip("387426", 8, 52), lo=1500)          # skylark high over the field (CC0, Denmark)
put(distant(lark, 90, p=-0.2), 4, -16, fin=4, fout=6)
swallows = spectral(clip("640200", 30, 39), lo=1200)     # swallows (CC0); dry them, they are in the open
for at, p0, p1, g in ((13.0, -0.8, 0.8, -15), (51.0, 0.9, -0.6, -16)):
    s = distant(swallows, 15, wet=0.1)
    ps = np.linspace(p0, p1, len(s))                     # a flyby across the field
    put(pan(s, ps) * 1.2, at, g, fin=1.5, fout=2.0)
sparrows = spectral(clip("404663", 2, 14), lo=1500)      # house sparrows at the edge of the croa (CC0)
put(distant(sparrows, 70, p=0.35), 27.0, -14, fin=1, fout=2)
put(distant(clip("607224", 0, 3.08), 90, p=-0.8), 8.0, -27, fin=0.05, fout=0.3)   # wood pigeon (CC0)
put(distant(clip("607224", 0, 3.08), 95, p=-0.75), 61.5, -28, fin=0.05, fout=0.3)
put(distant(clip("56234", 0, 4.7), 140, p=0.6), 41.5, -12)                        # carrion crows far


def buzzard(dur=1.1, f_hi=2650.0, f_lo=1850.0):
    """Common buzzard mew, a drawn-out descending 'peee-oo' [RECONSTRUCTION: own synthesis,
    approximate contour]. Up to f_hi in the first 10 %, then a slow fall to f_lo."""
    n = int(dur * SR)
    u = np.arange(n) / n
    f = np.where(u < 0.1, f_hi * (0.9 + u), f_hi - (f_hi - f_lo) * (np.maximum(u - 0.1, 0) / 0.9) ** 1.3)
    f = f * (1 + 0.004 * np.sin(2 * np.pi * 28 * u * dur))
    ph = 2 * np.pi * np.cumsum(f) / SR
    a = np.minimum(u / 0.06, 1) * (1 - u) ** 0.7
    breath = spectral(rng.standard_normal(n).astype(np.float32), lo=1500, hi=3500) * 0.05
    y = (np.sin(ph) + 0.25 * np.sin(2 * ph) + 0.08 * np.sin(3 * ph)) * a + breath * a
    return np.stack([y, y], 1).astype(np.float32) / np.max(np.abs(y))


for at, ff in ((18.0, 1.0), (20.4, 0.97), (57.5, 1.02)):
    put(distant(buzzard(1.1 * ff, 2650 * ff, 1850 * ff), 250, p=0.3), at, -22, fin=0.01, fout=0.05)

# ---------- The reapers: iron sickles in the cereal ----------
# Cuts taken from 81721 (sickle in a wheat field, Gers, CC0) and 705228 (grass cut with a sickle, CC0),
# re-sequenced with each reaper's own rhythm: a few cuts (grab a handful, cut), then lay the handful down.
onsets = [1.18, 2.61, 4.01, 5.41, 6.83, 8.13, 9.37, 10.47, 11.79, 12.92, 14.27]
cuts = [spectral(clip("81721", o - 0.06, o + 0.85), lo=110) for o in onsets]   # remove handling rumble
cuts += [spectral(clip("705228", o - 0.05, o + 0.8), lo=110) for o in (0.22, 1.29, 2.56, 3.7)]


def reaper(start, end, period, dist, p, gain, rests):
    k = start
    while k < end:
        if any(a <= k < b for a, b in rests):           # straightens up, ties a sheaf, drinks
            k = next(b for a, b in rests if a <= k < b)
            continue
        c = cuts[rng.integers(len(cuts))]
        c = c * db(rng.uniform(-2.5, 1.0))
        put(distant(c, dist, p=p, wet=0.1), k, gain, fin=0.01, fout=0.15)
        k += period * rng.uniform(0.85, 1.25) + (rng.uniform(0.6, 1.4) if rng.random() < 0.22 else 0)


reaper(3.0, 74.0, 1.45, 5, 0.45, -7, [(29.5, 34.0), (64.0, 67.5)])     # near, right
reaper(5.5, 72.0, 1.7, 16, -0.35, -8, [(21.0, 25.5), (44.0, 49.0)])    # mid, left
reaper(9.0, 70.0, 1.6, 35, 0.05, -11, [(36.0, 41.0), (55.0, 58.5)])     # far, centre
# Sheaves: straw gathered and tied with a twist of straw (dry grass handled by hand, CC0)
for at, src, p, dist, g in ((22.0, 8.0, -0.35, 16, -10), (30.2, 30.0, 0.45, 5, -9),
                            (37.0, 55.0, 0.05, 35, -12), (64.5, 75.0, 0.45, 5, -9)):
    put(distant(spectral(clip("776155", src, src + 3.2), lo=150), dist, p=p, wet=0.1), at, g, fin=0.2, fout=0.6)

# ---------- Voices: no intelligible words (filtered to 150-650 Hz) ----------
talk = spectral(clip("465699", 0, 27.5), lo=150, hi=650)              # people talking (CC0), filtered
put(distant(talk, 25, p=-0.1, wet=0.2), 6.0, -15, fin=4, fout=4)
put(distant(np.roll(talk, int(13 * SR), axis=0), 28, p=0.15, wet=0.2), 40.0, -16, fin=4, fout=5)
kids = spectral(clip("342838", 1, 9), lo=250, hi=3500)                # children gleaning, laughing (CC0)
put(distant(kids, 55, p=-0.55), 46.5, -17, fin=0.5, fout=1.5)

# ---------- Livestock far up on the hill (July: herds in the hill pastures) ----------
put(distant(small_cow(clip("163727", 0, 2.6)), 400, p=0.75, wet=0.4), 35.0, -27, fout=0.4)
put(distant(clip("210511", 0, 4.0), 300, p=-0.6, wet=0.4), 52.5, -18, fout=0.5)  # sheep
put(distant(clip("440865", 0.3, 4.5), 450, p=0.8, wet=0.45), 70.0, -12)          # the shepherd's dog

# master fade
mix *= env(N, 2.0, 4.0)[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("peak", float(np.max(np.abs(mix))))
