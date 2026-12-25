"""The 60-second opening of the Unreal demo (demo-unreal.md 17.2, sonido.md 19.2): the group leaves
Alto do Castro on 20 March and walks to the empty hill of Castrolandin (Iria, alto-do-castro.md 8).

  A0  0-4 s   black: the spring bed comes in from silence (wind in bare oaks, a wren, a robin).
  A1  4-16 s  the old castro from 300 m: cattle and sheep far away, wordless voices, one dog, wind.
  A2 16-34 s  travelling at 15 m along the trodden path: hooves ahead, feet in March mud, wool,
              sheep and a goat, a voice calling the cattle, the stream of the ford behind; the pigs
              last, driven with a stick.
  A3 34-48 s  the camera flies up to the hill: the wind of the height grows, the herd stays behind,
              a wren in the gorse.
  A4 48-56 s  the loads put down; quick fade to the first night (the fires of the shelters, a tawny
              owl), quick fade to dawn (robin).
  A5 56-60 s  the placing card opens (the wool cloth of the interface); the spring bed goes on.

No bells on the cattle (sonido.md 1), no music, no horn, no instrument, no hen (Iria 8.3).
Usage: python3 -I mezcla_apertura.py <rawdir> <out.raw>  (stereo float32, 44.1 kHz)
<rawdir> holds the Freesound previews decoded to <id>.raw and ui_pano_abrir.raw.
Only CC0 recordings already listed in docs/audio/fuentes.md and our own interface; no synthesis.
"""
import sys
import numpy as np

SR = 44100
RAW, OUT = sys.argv[1], sys.argv[2]
DUR = 60.0
N = int(SR * DUR)
rng = np.random.default_rng(1708)  # fixed seed: reproducible
mix = np.zeros((N, 2), np.float32)
_cache = {}


def load(sid):
    if sid not in _cache:
        _cache[sid] = np.fromfile(f"{RAW}/{sid}.raw", dtype=np.float32).reshape(-1, 2).copy()
    return _cache[sid]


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
    a, b = min(int(fin * SR), n), min(int(fout * SR), n)
    if a:
        e[:a] = np.linspace(0, 1, a)
    if b:
        e[-b:] = np.minimum(e[-b:], np.linspace(1, 0, b))
    return e


def clip(sid, a, b):
    x = load(sid)
    return x[int(a * SR): int(b * SR)]


def level(x, rms_db=-20.0):
    """Bring a clip to a reference RMS so that the gains below are relative and readable."""
    r = np.sqrt((x ** 2).mean()) + 1e-9
    return (x * (db(rms_db) / r)).astype(np.float32)


def peak(x, pk_db=-6.0):
    return (x * (db(pk_db) / (np.abs(x).max() + 1e-9))).astype(np.float32)


def distant(x, dist_m, p=0.0, wet=0.3):
    """Section 7.1: air loss of highs with distance, more reverb, a little stereo spread."""
    hi = max(900, 12000 - dist_m * 60)
    y = spectral(x, hi=hi)
    y = reverb(y, t60=1.4, wet=min(0.8, wet + dist_m / 400))
    return pan(y, p) * 0.6 + y * 0.4 if p else y


def resample(x, r):
    """r > 1 raises pitch and shortens; r < 1 lowers and slows (section 6: voices without words)."""
    t = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Section 4.1: Iron Age cattle ~108.5 cm at the withers -> +1.5 semitones, less low end."""
    return spectral(resample(x, 2 ** (1.5 / 12)), lo=160)


def put(x, at, gain_db, fin=0.02, fout=0.05):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    mix[i: i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


def loop(x, dur):
    n = int(dur * SR)
    reps = int(np.ceil(n / len(x))) + 1
    y = np.concatenate([x if k % 2 == 0 else x[::-1] for k in range(reps)])
    return y[:n]


def tame(x, over_db=12.0):
    """Soft-clip crests above over_db over the clip RMS (as in mezcla_quema.py)."""
    r = np.sqrt((x ** 2).mean()) + 1e-9
    c = r * db(over_db)
    return (np.tanh(x / c) * c).astype(np.float32)



def hooves():
    """Cattle hooves: only 47-56 s of 438152 (no tone, no calls by analysis), above the hum."""
    return spectral(clip("438152", 47.0, 56.0), lo=250, hi=3500)


def curve(points):
    """Gain envelope over the whole sample from (time, dB) points; -inf as -90 dB."""
    t = np.arange(N) / SR
    ts, gs = zip(*points)
    return db(np.interp(t, ts, gs)).astype(np.float32)[:, None]


def bed(sid, a, b, lo=None, hi=None, rms=-20.0):
    return level(spectral(loop(clip(sid, a, b), DUR), lo=lo, hi=hi), rms)


def steps(dur, rate, gain_var=0.5):
    """Many feet on the path: short slices of 231317 (mud and grass) at random times and sides."""
    S = spectral(load("231317"), lo=90, hi=6000)
    n = int(dur * SR)
    y = np.zeros((n, 2), np.float32)
    k = 0.0
    while k < dur - 0.6:
        a = rng.uniform(0, len(S) / SR - 0.6)
        s = S[int(a * SR): int(a * SR) + int(0.45 * SR)] * env(int(0.45 * SR), 0.01, 0.2)[:, None]
        s = pan(s, rng.uniform(-0.7, 0.7))
        i = int(k * SR)
        y[i: i + len(s)] += s[: n - i] * rng.uniform(1 - gain_var, 1.0)
        k += rng.exponential(1 / rate)
    return level(y, -20)


# --- the bed: wind in bare oaks (276294), from silence; louder and lower on the height (A3)
wind = bed("276294", 0, 88, lo=60, rms=-20)
gust = bed("656680", 20, 120, lo=50, hi=2500, rms=-20)
mix += wind * curve([(0, -90), (1.5, -60), (4, -24), (16, -22), (34, -24), (40, -12), (48, -15),
                     (51, -26), (54, -32), (56, -24), (60, -22)])
mix += gust * curve([(0, -90), (34, -90), (38, -24), (44, -17), (48, -26), (50, -90), (60, -90)])

# --- birds of a March morning (A0, A3, A5): wren in the gorse, robin; nothing at night
wren = distant(pan(level(spectral(clip("734533", 10, 22), lo=1500), -20), -0.5), 60)
put(wren, 1.8, -20, 0.8, 1.0)
put(distant(pan(level(clip("734533", 40, 50), -20), 0.4), 35), 38.5, -18, 0.3, 1.0)
robin = distant(pan(level(spectral(clip("418425", 2, 14), lo=1500), -20), 0.5), 50)
put(robin, 6.0, -22, 0.5, 1.0)
put(distant(pan(level(spectral(clip("418425", 18, 26), lo=1500), -20), -0.3), 40), 54.4, -20, 1.0, 1.5)

# --- A1: the old castro from about 300 m: everything far, cattle without bells
cow = small_cow(clip("163727", 0, 15))
put(distant(pan(level(cow, -20), -0.2), 280)[: int(10.6 * SR)], 5.0, -14, 0.3, 0.3)  # hard cut at 16 s
sheep = spectral(clip("210511", 0, 30), lo=200)
put(distant(pan(level(sheep[: int(9.2 * SR)], -20), 0.2), 300)[: int(9.4 * SR)], 6.5, -16, 0.5, 0.3)
murmur = spectral(resample(clip("465699", 0, 20), 0.9), lo=120, hi=650)
put(distant(level(murmur[: 12 * SR], -20), 300)[: int(11.9 * SR)], 4.0, -22, 1.5, 0.3)
calls = spectral(resample(clip("454062", 13.6, 15.2), 0.82), lo=150, hi=1000)
put(distant(pan(level(calls, -20), 0.3), 300), 10.5, -20)
dog = spectral(clip("440865", 0, 4), lo=150, hi=3000)
put(distant(pan(level(dog, -20), -0.4), 300), 13.2, -24)

# --- A2: travelling at 15 m (hard cut at 16 s): hooves ahead, feet, wool, a voice calling the herd
H = level(hooves(), -20)
put(moving_pan(loop(H, 9.5), -0.6, 0.5), 16.0, -12, 0.05, 1.5)
put(moving_pan(loop(H[::-1].copy(), 8.0), -0.3, 0.7), 18.0, -16, 0.5, 2.0)
put(steps(16.0, 7.0), 17.0, -13, 0.6, 1.5)
put(steps(10.0, 4.0), 24.0, -16, 0.5, 2.0)
wool = spectral(clip("188208", 20, 36), lo=200, hi=6000)
put(moving_pan(level(wool, -20), 0.5, -0.5), 18.0, -27, 1.0, 1.5)
put(distant(pan(level(sheep[12 * SR: 24 * SR], -20), -0.3), 25), 17.5, -15, 0.4, 1.5)
put(distant(pan(level(load("581240"), -20), 0.4), 18), 21.0, -17)
call = spectral(resample(clip("454062", 30.6, 32.0), 0.82), lo=150, hi=1000)
put(distant(pan(level(call, -20), -0.5), 30), 22.3, -15)
put(distant(pan(level(cow[6 * SR: 11 * SR], -20), -0.6), 40), 24.0, -16, 0.3, 1.0)
murmur_near = distant(level(spectral(clip("465699", 0, 14), lo=150, hi=700), -20), 25)
put(murmur_near, 19.0, -26, 1.5, 2.0)
ford = level(spectral(clip("446019", 0, 18), lo=120), -20)
put(distant(pan(ford, 0.6), 50), 17.0, -24, 2.0, 3.0)
pig = spectral(clip("257858", 0, 8), lo=120, hi=5000)
put(distant(pan(level(pig, -20), -0.5), 20), 28.5, -17, 0.3, 1.5)
put(distant(pan(level(spectral(clip("319208", 2.0, 3.4), lo=300), -20), -0.5), 18), 30.2, -20)  # the stick

# --- A3: up to the hill (34-48 s, no cut): the herd stays behind
put(distant(moving_pan(loop(H, 10.0), 0.0, -0.8), 60), 34.0, -18, 0.2, 6.0)
put(distant(steps(8.0, 5.0), 80), 34.0, -18, 0.2, 5.0)

# --- A4: loads put down on the croa (48-50), quick night (51-54), dawn (54-56)
sticks = spectral(load("787860"), lo=100, hi=5000)
put(distant(pan(level(sticks, -20), -0.3), 30), 48.4, -16)
put(distant(pan(level(clip("179365", 0.5, 1.6), -20), 0.3), 30), 49.3, -20)
put(distant(pan(level(sticks[::-1].copy(), -20), 0.5), 35), 49.9, -19)
fire = level(spectral(clip("414767", 10, 14), lo=200, hi=6000), -20)
put(distant(pan(fire, 0.2), 25), 51.0, -16, 0.8, 1.0)
owl = spectral(clip("688869", 0, 6), lo=250)
put(distant(pan(level(owl, -20), -0.5), 120), 52.0, -18, 0.1, 0.5)

# --- A5: the placing card (interface layer G: the wool cloth opening)
put(peak(load("ui_pano_abrir"), -10), 56.6, 0, 0.005, 0.05)

mix = tame(mix, 14.0)
mix.astype(np.float32).tofile(OUT)
