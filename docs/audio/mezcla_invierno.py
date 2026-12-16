"""Castrolandin second sample: a winter night with an Atlantic storm, heard from inside a house.
Contrast with the autumn morning: no work, few voices, the storm outside and then the calm.
Usage: python3 -I mezcla_invierno.py <wavdir> <out.raw>   (stereo float32, 44.1 kHz)
"""
import sys
import numpy as np

SR = 44100
DUR = 75.0
N = int(SR * DUR)
WAV = sys.argv[1]
rng = np.random.default_rng(301)  # fixed seed: reproducible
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
        g *= (np.maximum(f, 20) / 1000) ** (tilt / 6.02)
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


def clip(sid, a, b):
    x = load(sid)
    return x[int(a * SR) : int(b * SR)]


def distant(x, dist_m, p=0.0, wet=0.35):
    hi = max(1200, 12000 - dist_m * 60)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=1.2, wet=min(0.8, wet + dist_m / 400), hi=2500)
    return pan(y, p) * 0.6 + y * 0.4 if p else y


def pitch_up(x, semitones):
    r = 2 ** (semitones / 12)
    t = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Design doc 4.1: Iron Age cattle ~108.5 cm at the withers -> +1.5 semitones, less low end."""
    return spectral(pitch_up(x, 1.5), lo=160)


# ---------- Perspective: inside the house, except 33-46 s with the door open ----------
# "Wall" = what the stone wall and the thatch leave of the outside: a strong low-pass.
t = np.arange(N) / SR
door = np.clip((t - 33.0) / 0.8, 0, 1) * np.clip((46.5 - t) / 0.5, 0, 1)   # 0 closed, 1 open
outside = np.zeros((N, 2), np.float32)    # everything outdoors goes here, then the wall is applied
inside = np.zeros((N, 2), np.float32)


def put(buf, x, at, gain_db, fin=0.05, fout=0.05):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    buf[i : i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


# Storm intensity: full until ~47 s, dies away by ~62 s (the front has passed)
storm = np.clip((62.0 - t) / 15.0, 0, 1) ** 1.5

# ---------- Outdoors ----------
wind = clip("656680", 20, 95)                  # heavy wind gusts through grass and bushes (CC0)
put(outside, wind * storm[: len(wind), None], 0, -4, fin=2, fout=2)
rain = clip("26220", 40, 115)                  # heavy rain (CC0)
put(outside, rain * (0.15 + 0.85 * storm[: len(rain), None]), 0, -8, fin=2, fout=2)
put(outside, distant(clip("778374", 2, 20), 400), 3, -10, fin=0.5, fout=3)         # thunder, far
put(outside, clip("778374", 2, 23.8), 37, -6, fin=0.5, fout=4)                     # thunder rolls
put(outside, distant(clip("567249", 0, 4.2), 15, p=0.5), 25.5, -6)                 # stones fall off the wall
put(outside, distant(clip("440865", 0.3, 9.0), 40, p=0.6), 27.5, -9)               # dog warns (pen)
put(outside, distant(clip("440865", 9.5, 17.0), 35, p=0.55), 37.5, -10)
put(outside, distant(small_cow(clip("163727", 0, 2.6)), 25, p=-0.6), 41, -14, fout=0.4)  # cow in the byre
# After the storm: dripping eaves, tawny owl, wolves far away on the mountain
put(inside, spectral(clip("459983", 0, 30), hi=3500), 52, -13, fin=6, fout=3)       # eaves dripping by the door (CC0)
owl = spectral(clip("688869", 2.2, 9.6), lo=450)                                    # tawny owl (CC0)
put(outside, distant(owl, 120, p=-0.5), 57.5, 2, fin=0.3, fout=0.5)
put(outside, distant(spectral(clip("688869", 14.6, 22.0), lo=450), 130, p=-0.55), 66.5, 1, fin=0.3, fout=0.5)
wolves = spectral(clip("753896", 0, 3.3), lo=250)                                   # wolves, far (CC0)
put(outside, distant(wolves, 600, p=0.7, wet=0.6), 62, -3, fin=0.2, fout=0.6)

# The wall: muffled outside, opening the door lets the full band in (and a little more level)
walled = spectral(outside, hi=700) * db(-6)
outside_mix = walled * (1 - door[:, None]) + outside * db(-3) * door[:, None]
mix += outside_mix


# ---------- Indoors (synthesised house sounds + recorded fire and cough) ----------
def creak(dur, f0=420.0, rate=(35, 70)):
    """Timber creak by stick-slip: a jittered pulse train through wood resonances (own synthesis)."""
    n = int(dur * SR)
    x = np.zeros(n, np.float32)
    k = 0.0
    while k < dur:
        r = rate[0] + (rate[1] - rate[0]) * np.sin(np.pi * k / dur)
        x[int(k * SR)] = rng.uniform(0.5, 1.0)
        k += 1.0 / r * rng.uniform(0.8, 1.25)
    tt = np.arange(int(0.03 * SR)) / SR
    ir = sum(np.sin(2 * np.pi * f * tt) * np.exp(-tt / d) * a
             for f, d, a in ((f0, 0.012, 1.0), (f0 * 2.1, 0.008, 0.6), (f0 * 3.3, 0.005, 0.4)))
    y = np.convolve(x, ir)[:n]
    y *= env(n, 0.08, 0.15)
    return np.stack([y, y], 1) / (np.max(np.abs(y)) + 1e-9)


def thud(f=95.0):
    n = int(0.4 * SR)
    tt = np.arange(n) / SR
    y = np.sin(2 * np.pi * f * tt) * np.exp(-tt / 0.06) + \
        spectral(rng.standard_normal(n).astype(np.float32), lo=60, hi=400) * np.exp(-tt / 0.03) * 0.8
    return np.stack([y, y], 1).astype(np.float32) / np.max(np.abs(y))


# Roof timbers working under the gusts; the house "breathes" with the wind
for at, dur, f0, g in ((8.0, 0.9, 380, -24), (19.5, 1.3, 330, -22), (31.0, 0.7, 450, -26), (44.0, 1.0, 360, -25)):
    put(inside, reverb(pan(creak(dur, f0), 0.2), t60=0.35, wet=0.3), at, g)
buffet = spectral(rng.standard_normal(N).astype(np.float32), hi=90)
w_env = np.convolve(np.abs(wind.mean(1)), np.ones(4410) / 4410, mode="same")
w_env = np.concatenate([w_env, np.zeros(max(0, N - len(w_env)))])[:N] * storm
buffet *= w_env / (np.max(w_env) + 1e-9)
inside += np.stack([buffet, buffet], 1) * (db(-8) / (np.sqrt(np.mean(buffet ** 2)) + 1e-9) * 0.05)
# Rain on the thatch: soft, close, dull (outdoor rain through a thatch-like filter)
thatch = spectral(rain, lo=200, hi=2200, tilt=-1.5)
put(inside, thatch * (0.1 + 0.9 * storm[: len(thatch), None]), 0, -16, fin=2, fout=3)
# The hearth, banked for the night: embers, a few crackles
fire = spectral(clip("414767", 20, 60), hi=5000)
fire = np.concatenate([fire, fire[::-1]])
put(inside, reverb(pan(fire, -0.15), t60=0.4, wet=0.25), 0, -20, fin=2, fout=4)
# An old man coughs in his sleep (12 s); someone gets up to look after the noise (door 33-46)
cough = spectral(clip("743360", 0, 1.15), lo=120, hi=5000)
put(inside, reverb(pan(cough, 0.45), t60=0.4, wet=0.3), 12.0, -15)
# Door: a wooden door on a pivot (stone threshold with a pivot hole) [RECONSTRUCTION]
put(inside, reverb(pan(creak(0.7, 520, (25, 50)), 0.6), t60=0.35, wet=0.25), 32.6, -18)
put(inside, reverb(pan(thud(), 0.6), t60=0.35, wet=0.25), 46.3, -12)
put(inside, reverb(pan(creak(0.5, 560, (30, 60)), 0.6), t60=0.35, wet=0.25), 45.8, -20)
mix += inside

# master fade
mix *= env(N, 1.5, 4.0)[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("peak", float(np.max(np.abs(mix))))
