"""First person in Una vida (sonido.md 20; U4a): about 32 s of walking barefoot from the croa to
the cabin at dusk in early September, a bundle of firewood on the back, going in past the
hide hung at the door, putting the bundle down and sitting on the earth bench by the hearth.

   0-11 s  outside, on the trodden earth of the croa: own steps (barefoot), own breath (a load,
           not a race), the wool of the sayo; the castro around at 20-60 m (wordless voices,
           a small cow, sheep, a robin), the calm bed of U1a.
  11-13 s  the hide at the door pushed aside: leather and wool; the outside closes in 1.5 s
           (wall: highs cut, -10 dB, sonido.md 7.1) and the hearth opens close.
  13-17 s  three steps on the earth floor (short room), the bundle put down by the wall.
  17-20 s  sitting down: wool, the body on the bench, one long breath out.
  20-32 s  by the fire: crackle close on the right, the breath settles, the castro muffled.

No music, no voice with words (0020), no metal, no hen, no shoe sound (barefoot in summer near
home: indumentaria-y-aspecto.md 2.6). Only CC0 previews listed in docs/audio/fuentes.md 11 and
the calm bed of U1a (our own mix of CC0); no synthesis.
Usage: python3 -I mezcla_primera_persona.py <rawdir> <out.raw>  (stereo float32, 44.1 kHz)
<rawdir> holds the previews decoded to <id>.raw and docs/audio/u1a/lecho_calma.ogg as
lecho_calma.raw.
"""
import sys
import numpy as np

SR = 44100
RAW, OUT = sys.argv[1], sys.argv[2]
DUR = 32.0
N = int(SR * DUR)
rng = np.random.default_rng(2048)  # fixed seed: reproducible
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


def room(x):
    """The cabin: about 6 m across, earth floor, thatch and wattle: short and dull (t60 ~0.45 s)."""
    return reverb(x, t60=0.45, wet=0.22, hi=3000)


def pan(x, p):
    m = x.mean(1)
    a = (p + 1) * np.pi / 4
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
    return load(sid)[int(a * SR): int(b * SR)]


def level(x, rms_db=-20.0):
    r = np.sqrt((x ** 2).mean()) + 1e-9
    return (x * (db(rms_db) / r)).astype(np.float32)


def distant(x, dist_m, p=0.0, wet=0.3):
    """Section 7.1: air loss of highs with distance, more reverb."""
    y = spectral(x, hi=max(900, 12000 - dist_m * 60))
    y = reverb(y, t60=1.4, wet=min(0.8, wet + dist_m / 400))
    return pan(y, p) * 0.6 + y * 0.4 if p else y


def resample(x, r):
    t = np.arange(int(len(x) / r)) * r
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(2)], 1).astype(np.float32)


def small_cow(x):
    """Section 4.1: Iron Age cattle -> +1.5 semitones, less low end."""
    return spectral(resample(x, 2 ** (1.5 / 12)), lo=160)


def put(x, at, gain_db, fin=0.02, fout=0.05, bus=None):
    i = int(at * SR)
    x = x[: max(0, N - i)]
    (mix if bus is None else bus)[i: i + len(x)] += x * env(len(x), fin, fout)[:, None] * db(gain_db)


def curve(points):
    t = np.arange(N) / SR
    ts, gs = zip(*points)
    return db(np.interp(t, ts, gs)).astype(np.float32)[:, None]


def loop(x, dur):
    n = int(dur * SR)
    reps = int(np.ceil(n / len(x))) + 1
    return np.concatenate([x if k % 2 == 0 else x[::-1] for k in range(reps)])[:n]


def tame(x, over_db=12.0):
    r = np.sqrt((x ** 2).mean()) + 1e-9
    c = r * db(over_db)
    return (np.tanh(x / c) * c).astype(np.float32)


DOOR = 11.2      # the hide pushed aside
INSIDE = 12.7    # the outside fully muffled

# ---------------------------------------------------------------- outside bus (muffled at the door)
out = np.zeros((N, 2), np.float32)
bed = level(spectral(loop(clip("lecho_calma", 5, 65), DUR), lo=50), -20)
put(bed, 0, -14, 1.5, 0.5, out)
murmur = spectral(resample(clip("465699", 2, 30), 0.92), lo=140, hi=650)  # no intelligible words
put(distant(level(murmur, -20), 30, -0.3), 0, -24, 1.5, 0.5, out)
put(distant(pan(level(small_cow(clip("163727", 0, 6)), -20), 0.6), 70), 3.2, -21, 0.2, 0.5, out)
put(distant(pan(level(spectral(clip("210511", 2, 8), lo=200), -20), -0.6), 60), 7.5, -23, 0.3, 0.6, out)
robin = distant(pan(level(spectral(clip("418425", 2, 14), lo=1500), -20), 0.4), 25)
put(robin, 1.0, -22, 0.4, 1.0, out)
put(distant(pan(level(spectral(clip("418425", 18, 26), lo=1500), -20), 0.5), 35), 22.0, -24, 0.5, 1.0, out)
put(distant(pan(level(spectral(clip("440865", 0, 3), lo=150, hi=3000), -20), -0.8), 200), 25.5, -26, 0.1, 0.3, out)

# The wall (7.1): after the door the outside loses its highs and 10 dB, in 1.5 s, no cut.
t = np.arange(N) / SR
w = np.clip((t - DOOR) / (INSIDE - DOOR), 0, 1)[:, None].astype(np.float32)
muffled = spectral(out, hi=900) * db(-10)
mix += out * (1 - w) + muffled * w

# ---------------------------------------------------------------- the person (layer G, 2 voices)
# Own steps: barefoot on earth and dry grass (720441), close, centred, a little low-mid weight
# for the load. Outside 0.4-10.9 s; the recording is continuous walking, cut on a quiet frame.
steps = spectral(clip("720441", 11.0, 21.6), lo=70, hi=9000)
put(level(steps, -20), 0.35, -17, 0.3, 0.25)
# Inside: three steps on the earth floor, duller and in the small room.
for k, (a, at) in enumerate([(13.96, 13.15), (14.63, 13.75), (15.69, 14.35)]):
    s = spectral(clip("720441", a - 0.03, a + 0.42), lo=60, hi=3200)
    put(room(pan(level(s, -20), 0.05 * (k - 1))), at, -18, 0.005, 0.15)

# Own breath (512741, its slow part; hums above 7 kHz cut): a load on the back, not a race.
breath = spectral(clip("512741", 1.0, 11.4), lo=120, hi=5000)
put(level(breath, -20), 0.2, -29, 0.8, 0.8)
# One long breath out on sitting down, then quiet: the body at rest.
put(room(level(spectral(clip("512741", 8.3, 10.6), lo=120, hi=4500), -20)), 18.6, -28, 0.1, 0.6)
put(room(level(spectral(clip("512741", 3.5, 5.9), lo=120, hi=4000), -20)), 24.0, -33, 0.2, 0.8)

# The wool of the sayo with the walk (188208, heavy wool coat), soft, under the steps.
wool = spectral(clip("188208", 30.5, 41.0), lo=250, hi=6000)
put(level(wool, -20), 0.5, -31, 0.8, 0.6)

# ---------------------------------------------------------------- the door, the bundle, the bench
# The hide hung at the door (Iria, sonido.md 12: leather or wattle, no metal), pushed aside.
hide = spectral(clip("399540", 0.2, 1.3), lo=150, hi=6000)
put(pan(level(hide, -20), -0.2), DOOR - 0.1, -19, 0.01, 0.2)
put(room(pan(level(spectral(clip("399540", 3.2, 3.9), lo=150, hi=5000), -20), 0.2)), DOOR + 1.0, -25, 0.01, 0.2)
put(level(spectral(clip("188208", 41.6, 43.0), lo=250, hi=6000), -20), DOOR + 0.1, -27, 0.05, 0.3)

# The bundle of firewood put down by the wall (787860: sticks), set down, not thrown.
sticks = spectral(clip("787860", 0.25, 1.6), lo=120, hi=4500)
put(room(pan(level(sticks, -20), -0.35)), 15.3, -21, 0.01, 0.3)

# Sitting on the earth bench by the wall: wool and the body settling (a step slice, only lows).
put(room(level(spectral(clip("188208", 47.4, 49.3), lo=200, hi=5000), -20)), 17.3, -25, 0.05, 0.4)
thump = spectral(clip("720441", 20.03, 20.35), lo=50, hi=400)
put(room(level(thump, -20)), 17.9, -22, 0.005, 0.15)
put(room(level(spectral(clip("188208", 53.2, 54.6), lo=250, hi=5000), -20)), 21.5, -31, 0.1, 0.4)

# ---------------------------------------------------------------- the hearth (close, right)
# 734248: a fire in a small cabin, binaural and close; its rumble below 150 Hz cut.
fire = spectral(clip("734248", 30.0, 52.0), lo=150, hi=9000)
fire = level(tame(pan(fire, 0.35) * 0.5 + fire * 0.5, 16.0), -20)  # the closest crackles tamed
fire_gain = curve([(0, -90), (DOOR, -90), (DOOR + 0.3, -32), (INSIDE, -20), (17.0, -17), (20.0, -14),
                   (29.5, -14), (32.0, -40)])
i0 = int((DOOR - 0.2) * SR)
seg = fire[: N - i0]
mix[i0: i0 + len(seg)] += seg * fire_gain[i0: i0 + len(seg)]

# Fade out at the end.
mix *= curve([(0, 0), (29.5, 0), (32.0, -60)])
mix = tame(mix, 30.0)  # only a safety net: the limiter of the render does the rest
mix.astype(np.float32).tofile(OUT)
