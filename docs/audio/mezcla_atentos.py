"""Castrolandin, C1 stage 4 sample: a night "on watch" (Atentos), the theft, the alarm,
the pursuit party leaving, and the dawn with the pen half empty (sonido.md section 15).
Listener: the night watcher, by the cattle pen, then (after the cut) the same pen at dawn.
Usage: python3 -I mezcla_atentos.py <rawdir> <out.raw>   (stereo float32, 44.1 kHz)
<rawdir> holds the Freesound previews decoded to <id>.raw and the assembly horn to cuerno.raw.
"""
import sys
import numpy as np

SR = 44100
DUR = 82.0
N = int(SR * DUR)
RAW = sys.argv[1]
rng = np.random.default_rng(404)  # fixed seed: reproducible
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


def reverb(x, t60=1.2, wet=0.3, hi=2500):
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


def distant(x, dist_m, p=0.0, wet=0.3):
    """Section 7.1: air loss of highs with distance, more reverb, a little stereo spread."""
    hi = max(900, 12000 - dist_m * 60)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=1.4, wet=min(0.8, wet + dist_m / 400))
    return pan(y, p) * 0.6 + y * 0.4 if p else y


def pitch_up(x, semitones):
    r = 2 ** (semitones / 12)
    t = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Section 4.1: Iron Age cattle ~108.5 cm at the withers -> +1.5 semitones, less low end."""
    return spectral(pitch_up(x, 1.5), lo=160)


def put(x, at, gain_db, fin=0.05, fout=0.05):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    mix[i: i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


def loop(x, dur):
    n = int(dur * SR)
    reps = int(np.ceil(n / len(x))) + 1
    y = np.concatenate([x if k % 2 == 0 else x[::-1] for k in range(reps)])
    return y[:n]


# Hooves: only 47-56 s of 438152 (broadband, no tonal content by analysis); high-passed above the hum.
HOOVES = spectral(clip("438152", 47.0, 56.0), lo=250, hi=3500)


def shuffle(dur):
    """A few hoof shifts in the pen: short slices of the hoof recording, irregular."""
    n = int(dur * SR)
    y = np.zeros((n, 2), np.float32)
    k = 0.3
    while k < dur - 1.0:
        a = rng.uniform(0, len(HOOVES) / SR - 1.0)
        L = rng.uniform(0.35, 0.8)
        s = HOOVES[int(a * SR): int(a * SR) + int(L * SR)]
        s = s * env(len(s), 0.03, 0.12)[:, None]
        i = int(k * SR)
        y[i: i + len(s)] += s * rng.uniform(0.4, 1.0)
        k += rng.uniform(1.5, 4.5)
    return y


# ================= 0-52 s: the night "on watch" =================
NIGHT = 54.0
t = np.arange(N) / SR
# Bed: light wind in the oaks, the river Gallo far below. Constant under the whole night.
wind = spectral(loop(clip("276294", 5, 60), NIGHT), hi=4000)
put(wind, 0, -17, fin=3, fout=3)
river = distant(loop(clip("446019", 0, 50), NIGHT), 250)
put(river[: int(NIGHT * SR)], 0, -12, fin=3, fout=3)
# The house fires banked for the night, through a wall, to the right
fire = spectral(clip("414767", 20, 60), hi=1100)
put(pan(loop(fire, NIGHT), 0.7), 0, -30, fin=3, fout=3)
# Tawny owl in the oaks (high-passed above 450 Hz, as in the winter sample)
put(distant(spectral(clip("688869", 2.2, 9.6), lo=450), 140, p=-0.6), 3.0, -4, fin=0.3, fout=0.5)
# The pen: cattle settled; a few hoof shifts and one low moo. Small cattle (section 4.1).
put(distant(pan(shuffle(24.0), 0.25), 8), 0.5, -14, fin=1, fout=1)
put(distant(small_cow(clip("177253", 0, 3.0)), 12, p=0.35), 11.0, -22, fout=0.6)
# The watcher shifts his weight and walks a few steps along the pen (close, slow)
steps = spectral(clip("231317", 0, 3.2), lo=90)
put(reverb(pan(steps, -0.1), t60=0.4, wet=0.15), 7.5, -14, fin=0.1, fout=0.3)
put(distant(spectral(clip("688869", 14.6, 22.0), lo=450), 150, p=-0.5), 16.5, -5, fin=0.3, fout=0.5)

# 23-27 s: the silence breaks. The dog growls/barks once, far, from the side where they come.
put(distant(clip("440865", 0.3, 2.6), 150, p=0.8), 23.0, -6, fout=0.4)
# 25.5 s: the cattle stir; a cow lows, loud and close; more hoof shifts
put(distant(small_cow(clip("163727", 0, 2.6)), 10, p=0.5), 25.5, -12, fout=0.4)
put(distant(pan(shuffle(6.0), 0.4), 8), 25.0, -8)
# 27-40 s: part of the herd driven away: hooves moving right and away, losing highs
drive = HOOVES[: int(9.0 * SR)]
drive = np.concatenate([drive, drive[::-1]])[: int(13 * SR)]
far = np.linspace(0, 1, len(drive))
near_part = distant(moving_pan(drive, 0.4, 0.95), 15)[: len(drive)]
far_part = distant(moving_pan(drive, 0.4, 0.95), 200)[: len(drive)]
put(near_part * (1 - far[:, None]) + far_part * far[:, None] * 0.7, 27.0, -10, fin=0.8, fout=3)
# The dog goes on barking, nearer
put(distant(clip("440865", 3.0, 12.5), 60, p=0.6), 27.5, -4, fout=0.6)
put(distant(small_cow(clip("177253", 0, 3.0)), 60, p=0.9), 31.0, -16, fout=0.6)  # a driven cow calls back
# 29.5 s: the watcher runs to the gap
run = spectral(clip("770097", 18.0, 22.0), lo=120, hi=6000)
put(reverb(moving_pan(run, -0.1, 0.5), t60=0.5, wet=0.2), 29.0, -12, fin=0.05, fout=0.6)
# 32 s: the alarm. The watcher blows the horn (two calls) from the pen: close and loud,
# the valley answers. (Section 15.3: the horn as alarm is [RECONSTRUCTION] -> Iria.)
horn = spectral(load("cuerno"), lo=120)
put(reverb(pan(horn, 0.0), t60=2.2, wet=0.35, hi=3000), 32.5, -5, fin=0.02, fout=1.5)
# 35-46 s: the castro wakes. Voices without words (band 150-700 Hz, section 6), doors, people running.
voices = spectral(clip("465699", 2, 14), lo=150, hi=700)
put(distant(pan(voices, -0.3), 25), 35.5, -10, fin=1.5, fout=2.5)
for at, p, g in ((36.5, -0.6, -20), (38.0, -0.2, -18), (39.2, 0.1, -19)):
    put(distant(pan(spectral(clip("770097", 19.0 + rng.uniform(0, 4), 25.0), lo=120), p), 20), at, g, fout=0.8)
# 42-48 s: the party leaves "ya" after the tracks: several runners go out to the right and fade
for k, (at, g) in enumerate(((42.0, -12), (42.6, -13), (43.3, -14))):
    r = spectral(clip("770097", 20.0 + 0.7 * k, 25.5), lo=120)
    fade = np.linspace(1, 0.15, len(r))[:, None]
    put(distant(moving_pan(r, 0.0, 0.9), 30 + 10 * k) [: len(r)] * fade, at, g, fout=1.5)
put(distant(clip("440865", 13.0, 17.0), 300, p=0.95), 45.5, -10, fout=1.0)       # dog, far, with them
# 47-52 s: back to the night. One cow left in the pen calls; nobody answers.
put(distant(small_cow(clip("163727", 0, 2.6)), 12, p=0.3), 48.5, -15, fout=0.5)

# ================= 52-56 s: cut to dawn (in the game, the night passes) =================
# ================= 56-82 s: dawn, the pen half empty =================
DAWN = 56.0
DL = DUR - DAWN
put(spectral(loop(clip("276294", 70, 130), DL), hi=4000), DAWN, -22, fin=3, fout=3)
put(distant(loop(clip("446019", 60, 110), DL), 250)[: int(DL * SR)], DAWN, -13, fin=3, fout=3)
put(distant(clip("346853", 30, 30 + DL), 60, p=-0.5), DAWN, -2, fin=3, fout=3)    # blackbird at dawn
put(distant(clip("418425", 0, 18), 25, p=0.6), DAWN + 4.0, -4, fin=1, fout=2)        # robin
# The pen: few hooves, and the same cow calling for the others, at intervals, without answer
put(distant(pan(shuffle(DL - 2), 0.25), 8), DAWN + 0.5, -20, fin=1, fout=1)
for at in (DAWN + 2.5, DAWN + 11.0, DAWN + 19.5):
    put(distant(small_cow(clip("163727", 0, 2.6)), 14, p=0.3), at, -17, fout=0.5)
# The house fire being revived, close; low voices at the doors, without words
put(pan(spectral(clip("414767", 0, DL), hi=6000), -0.5), DAWN + 1.0, -26, fin=3, fout=3)
put(distant(pan(spectral(clip("465699", 5, 5 + DL - 6), lo=150, hi=700), -0.2), 30), DAWN + 5.0, -20,
    fin=3, fout=3)

# master: fade in, the cut to dawn (2 s down, 1.5 s silence, 3 s up), fade out
m = np.ones(N, np.float32)
m[: int(1.5 * SR)] = np.linspace(0, 1, int(1.5 * SR))
a, b, c = int(51.0 * SR), int(53.0 * SR), int(54.5 * SR)
m[a:b] = np.linspace(1, 0, b - a)
m[b:c] = 0
m[c: int(DAWN * SR) + int(1.5 * SR)] = np.linspace(0, 1, int(DAWN * SR) + int(1.5 * SR) - c)
m[-int(4 * SR):] *= np.linspace(1, 0, int(4 * SR))
mix *= m[:, None]
mix.astype(np.float32).tofile(sys.argv[2])
print("peak", float(np.max(np.abs(mix))), "nan", bool(np.isnan(mix).any()))
