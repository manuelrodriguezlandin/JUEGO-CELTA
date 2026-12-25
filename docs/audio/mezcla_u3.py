"""U3b and U3c samples for the Unreal demo (sonido.md section 18).

  colocar: a May morning on the croa. The player hovers over the marked sites (the cord tick of
           "it fits"), tries one where the hut does not fit (a dull stake that does not go in),
           chooses two sites (a stake knocked in), paints a field (soft strokes) and confirms; then,
           the next morning, the house stakes out its site in the world (pole knocked in with a
           log, the cord tightened, low voices without words).
  cercado: an autumn night by the cattle pen. The cattle get restless, the dog growls, the thieves
           are heard taking the cattle out; the house runs out shouting (short calls, no words, men and
           women), a brand from the hearth, one
           short confused fight with sticks and stones (no spears, no caetra: Iria, conflictos.md
           17.12), a body falls in the grass, the cattle bolt, the thieves run off with part of the
           herd. Cut to dawn: the party on the trail, the herd heard ahead, the encounter (they
           drop the cattle and run), "let them go", and the way back with the cows.

Usage: python3 -I mezcla_u3.py colocar|cercado <rawdir> <out.raw>  (stereo float32, 44.1 kHz)
<rawdir> holds the Freesound previews decoded to <id>.raw and the interface sounds to ui_*.raw.
Only CC0 recordings, no synthesis (docs/audio/fuentes.md section 9).
"""
import sys
import numpy as np

SR = 44100
MODE, RAW, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
DUR = {"colocar": 58.0, "cercado": 104.0}[MODE]
N = int(SR * DUR)
rng = np.random.default_rng(1805 if MODE == "colocar" else 1807)  # fixed seed: reproducible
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


# Pole knocked in with a wooden log (369816, Tierra del Fuego). Between blows there are birds that
# are not ours (tonal 2-3.6 kHz): only the 0.25 s after a blow, only the six blows whose slice has
# no tone over 16 dB in 1.5-6 kHz (by analysis; 6.1, 7.82, 15.0, 16.56, 22.02 and 24.06 s out),
# and low-passed at 1.2 kHz, where the blow lives and the birds do not (Iria, sonido.md 18.12).
STAKE_HITS = (4.36, 11.12, 13.28, 18.4, 26.14, 20.12)


def stake(k, dur=0.25):
    h = STAKE_HITS[k % len(STAKE_HITS)]
    s = clip("369816", h - 0.03, h - 0.03 + dur)
    return peak(spectral(s, lo=70, hi=1200) * env(len(s), 0.004, 0.1)[:, None], -6)


# Cattle hooves: only 47-56 s of 438152 (no tone, no calls by analysis), high-passed above the hum.
def hooves():
    return spectral(clip("438152", 47.0, 56.0), lo=250, hi=3500)


def shuffle(dur, gap=(1.5, 4.5)):
    """A few hoof shifts in the pen: short irregular slices of the hoof recording."""
    H = hooves()
    n = int(dur * SR)
    y = np.zeros((n, 2), np.float32)
    k = 0.3
    while k < dur - 1.0:
        a = rng.uniform(0, len(H) / SR - 1.0)
        L = rng.uniform(0.35, 0.8)
        s = H[int(a * SR): int(a * SR) + int(L * SR)]
        s = s * env(len(s), 0.03, 0.12)[:, None]
        i = int(k * SR)
        y[i: i + len(s)] += s[: n - i] * rng.uniform(0.4, 1.0)
        k += rng.uniform(*gap)
    return y


def shout(a, b, p, dist):
    """Short alarm calls without words (sonido.md 18.12): 480805 (men shouting outdoors in a modern
    language) played backwards, so no syllable of that language is left, slowed x0.85, low-passed
    under 600 Hz and cut into calls of 0.4-0.9 s with gaps: no war cry, nothing sustained."""
    s = spectral(resample(clip("480805", a, b)[::-1].copy(), 0.85), lo=140, hi=600)
    n = len(s)
    g = np.zeros(n, np.float32)
    k = 0.0
    while k < n / SR - 0.4:
        L = rng.uniform(0.4, 0.9)
        i, j = int(k * SR), min(n, int((k + L) * SR))
        g[i:j] = env(j - i, 0.03, 0.15)
        k += L + rng.uniform(0.3, 0.8)
    return distant(pan(level(s * g[:, None], -20), p), dist)


def woman(p, dist, r=1.0):
    """A woman's alarm call: 852535 (a single wordless yell, «oh»), 1.0-1.9 s, pitch varied a little.
    Marker until our own recording of women's voices (Iria: obligatory before 30-7)."""
    s = spectral(resample(clip("852535", 0.95, 1.9), r), lo=180, hi=1500)
    return distant(pan(level(s, -20), p), dist)


def brand(p, swing_at):
    """The brand from the hearth (Iria: no torch): close crackle of burning wood and, when it is
    swung, the air (a stick swing, low-passed: no film whoosh) and the crackle swelling."""
    c = spectral(level(clip("414767", 0, 14), -20), lo=300, hi=7000)
    sw = spectral(level(load("485279"), -20), hi=2500)
    i = int(swing_at * SR)
    c[i: i + int(0.8 * SR)] *= (1 + 1.2 * np.hanning(int(0.8 * SR)))[:, None][: len(c) - i]
    c[i: i + len(sw)] += sw[: len(c) - i] * db(-4)
    return pan(c, p)


def thud():
    """A body that falls in the grass: a stick hit on dry grass (319208) an octave down, dull."""
    h = rng.choice((0.2, 2.1, 3.98, 5.18, 6.76, 8.0))
    s = clip("319208", h - 0.02, h + 0.5)
    return peak(spectral(resample(s, 0.55), hi=900) * env(int(len(s) / 0.55), 0.005, 0.2)[:, None], -6)


def staff(k):
    """Wood on wood (574444, quarterstaff hits): one of its six blows."""
    h = (0.16, 0.4, 0.96, 1.18, 1.4, 1.58)[k % 6]
    s = clip("574444", h - 0.01, h + 0.2)
    return peak(s * env(len(s), 0.002, 0.08)[:, None], -6)


if MODE == "colocar":
    # ================= bed: a May morning on the croa =================
    put(spectral(loop(clip("276294", 5, 60), DUR), hi=4000), 0, -19, fin=3, fout=3)       # light wind
    put(distant(loop(clip("446019", 0, 50), DUR), 300)[:N], 0, -16, fin=3, fout=3)          # river far below
    put(distant(clip("346853", 5, 5 + 26), 50, p=-0.6), 1.0, -13, fin=2, fout=2)             # blackbird
    put(distant(clip("418425", 0, 18), 30, p=0.6), 12.0, -13, fin=1, fout=2)                 # robin
    # the castro at work, far: a mallet and stone work, low voices without words
    for at in (3.0, 9.5, 17.0, 24.0):
        put(distant(pan(level(clip("535629", 0.5, 3.0), -20), -0.4), 90), at, -24, fout=0.4)
    put(distant(pan(level(clip("179365", 2, 9), -20), 0.5), 120), 6.0, -30, fin=0.5, fout=1)
    put(distant(pan(spectral(level(clip("465699", 3, 27), -20), lo=150, hi=700), -0.2), 60), 2.0, -30,
        fin=2, fout=2)

    # ================= 4-21 s: choosing the site of each hut (interface, layer G) =================
    tick = peak(spectral(clip("664929", 2.2, 2.55), lo=300), -6)   # the cord: a soft taut tick
    for at, p in ((4.5, -0.3), (6.3, 0.1), (8.2, 0.4)):            # hover: three marked sites, "it fits"
        put(pan(tick, p), at, -28, fout=0.1)
    # 10.2 s: a site where the hut does not fit (hatched ghost): a dull stake that does not go in
    nope = peak(spectral(stake(3, 0.22), hi=380), -6)
    put(pan(nope, 0.2), 10.2, -12, fout=0.1)
    # 12.4 s: choose the first site: the stake knocked in, close and dry
    put(reverb(pan(stake(0), 0.1), t60=0.4, wet=0.12), 12.4, -4, fout=0.1)
    # the next house lights up on the card: cloth (ui_pano_abrir), then hover and choose
    put(load("ui_pano_abrir"), 13.6, -14)
    for at, p in ((15.2, -0.5), (16.6, -0.1)):
        put(pan(tick, p), at, -28, fout=0.1)
    put(reverb(pan(stake(1), -0.1), t60=0.4, wet=0.12), 18.2, -4, fout=0.1)
    # ================= 21-31 s: painting a field (interface): soft strokes, then confirm =========
    roce = level(load("ui_rueda_roce"), -20)
    for k, at in enumerate((21.0, 21.8, 22.5, 23.4, 24.1, 25.0, 25.7)):
        put(pan(resample(roce, 0.85 + 0.05 * (k % 3)), -0.4 + 0.12 * k), at, -31, fin=0.01, fout=0.15)
    put(load("ui_piedra_confirmar"), 27.4, -10)

    # ================= 30-33 s: fade (in the game, the night passes) =================
    # ================= 33-58 s: next morning, the house stakes out its site in the world ==========
    T0 = 33.5
    put(reverb(pan(level(clip("231317", 0, 3.2), -20), 0.3), t60=0.4, wet=0.15), T0 + 0.5, -24, fout=0.4)
    put(distant(pan(spectral(level(clip("465699", 8, 20), -20), lo=150, hi=700), 0.2), 12), T0 + 1.5, -24,
        fin=1, fout=1.5)                                           # two of the house talk low, no words
    # the central stake: 7 blows with the log, a little uneven, as a person tiring
    t = T0 + 4.0
    for k in range(7):
        put(reverb(pan(stake(k + 2), -0.15), t60=0.6, wet=0.18), t, -8 - 0.6 * (k % 2), fout=0.12)
        t += rng.uniform(1.35, 1.75)
    # the cord pulled out round the stake and tightened (leather-like creak, very soft)
    cord = level(spectral(clip("664929", 2.0, 4.6), lo=250, hi=6000), -20)
    put(reverb(moving_pan(cord, -0.1, 0.6), t60=0.5, wet=0.2), t + 0.4, -22, fin=0.05, fout=0.4)
    # a second stake at the edge, further right, three blows
    t += 3.4
    for k in range(3):
        put(distant(pan(stake(k + 8), 0.55), 9), t, -11, fout=0.12)
        t += rng.uniform(1.4, 1.7)
else:
    # ================= 0-52 s: autumn night by the pen =================
    NIGHT = 55.0
    put(spectral(loop(clip("276294", 5, 60), NIGHT), hi=4000), 0, -17, fin=3, fout=3)
    put(distant(loop(clip("446019", 0, 50), NIGHT), 250)[: int(NIGHT * SR)], 0, -15, fin=3, fout=3)
    put(pan(spectral(loop(level(clip("414767", 20, 60), -20), NIGHT), hi=1100), 0.7), 0, -36, fin=3, fout=3)
    put(distant(spectral(clip("688869", 2.2, 9.6), lo=450), 140, p=-0.6), 2.5, -4, fin=0.3, fout=0.5)
    # the pen, settled; then restless (more shifts, closer together)
    put(distant(pan(shuffle(12.0), 0.25), 8), 0.5, -16, fin=1, fout=1)
    put(distant(pan(shuffle(9.0, (0.6, 1.6)), 0.3), 8), 12.5, -11, fin=1, fout=0.5)
    # 11 s: the dog lifts its head: one growl and a dry bark, from the side where they come
    put(distant(clip("440865", 0.3, 2.6), 40, p=0.7), 11.0, -4, fout=0.4)
    # 14-20 s: they are taking the cattle out: a cow lows loud and close, poles of the pen moved
    put(distant(small_cow(clip("163727", 0, 2.6)), 10, p=0.5), 14.0, -16, fout=0.4)
    for at in (15.3, 16.1):
        put(distant(pan(spectral(stake(5, 0.2), hi=1800), 0.55), 14), at, -22, fout=0.1)
    put(distant(pan(hooves()[: int(4 * SR)], 0.6), 14), 16.5, -14, fin=0.4, fout=1)
    put(distant(clip("440865", 3.0, 9.0), 30, p=0.6), 17.0, -2, fout=0.6)                 # the dog barks on
    # 19 s: someone of the house runs out shouting (no words); doors; more voices come
    put(shout(0.5, 3.0, -0.2, 6), 19.0, -13, fin=0.02, fout=0.3)
    put(reverb(moving_pan(level(spectral(clip("770097", 18.0, 21.0), lo=120, hi=6000), -20), -0.4, 0.3),
               t60=0.5, wet=0.2), 19.4, -20, fout=0.4)
    put(shout(4.0, 7.5, -0.5, 18), 20.6, -17, fout=0.4)
    put(shout(8.0, 11.5, 0.1, 25), 21.8, -19, fout=0.4)
    # women of the house answer (Iria, conflictos.md 17.12: the whole house comes)
    put(woman(-0.6, 12, 1.0), 20.1, -15, fout=0.2)
    put(woman(0.3, 22, 0.94), 21.3, -17, fout=0.2)
    # 22 s: a brand from the hearth: close crackle, swung once (the air, the crackle swells)
    put(brand(-0.2, 1.2), 22.0, -21, fin=0.6, fout=2)
    # ================= 24-30 s: one short confused fight (one round): sticks and stones =========
    t = 24.0
    for k in range(9):                                          # wood on wood, irregular
        put(distant(pan(staff(k), rng.uniform(-0.2, 0.7)), rng.uniform(6, 12)), t, -12 - 3 * rng.random(),
            fout=0.08)
        if k in (1, 4, 6):
            put(distant(pan(level(load("485279"), -20), rng.uniform(-0.1, 0.6)), 8), t - 0.18, -24)
        t += rng.uniform(0.28, 0.7)
    put(distant(pan(level(clip("179365", 3.0, 3.6), -20), 0.8), 10), 25.6, -14)            # a stone thrown
    put(distant(pan(level(clip("179365", 7.0, 7.6), -20), 0.3), 14), 27.1, -16)
    put(distant(shout(1.0, 4.0, 0.4, 8), 2), 24.6, -12, fout=0.3)
    put(shout(5.0, 9.0, -0.2, 10), 26.4, -13, fout=0.3)
    put(woman(-0.4, 9, 1.04), 25.3, -14, fout=0.2)
    put(distant(pan(thud(), 0.35), 7), 28.3, -9, fout=0.15)                                 # someone falls
    put(distant(pan(level(clip("321669", 5.0, 9.0), -20), 0.3), 5), 28.9, -16, fout=0.6)    # breath, short
    # 27-36 s: the cattle bolt: hooves scatter, cows low; the thieves run off right with part of the herd
    H = hooves()
    put(distant(moving_pan(H, 0.3, 0.95), 15)[: len(H)], 27.0, -9, fin=0.3, fout=3)
    put(distant(small_cow(clip("163727", 3.0, 5.5)), 20, p=0.8), 29.5, -15, fout=0.5)
    for k, at in enumerate((29.6, 30.0, 30.5)):
        r = level(spectral(clip("770097", 20.0 + 0.7 * k, 24.5), lo=120), -20)
        fade = np.linspace(1, 0.1, len(r))[:, None]
        put(distant(moving_pan(r, 0.4, 0.95), 20 + 8 * k)[: len(r)] * fade, at, -16, fout=1.2)
    put(distant(clip("440865", 13.0, 19.0), 120, p=0.95), 31.0, -6, fout=1.0)            # the dog after them
    put(distant(small_cow(clip("163727", 0, 2.6)), 180, p=0.95), 35.0, -18, fout=0.5)     # a stolen cow, far
    # 36-52 s: after: breathing, low voices without words, the cows left in the pen settle
    put(pan(level(clip("321669", 1.0, 11.0), -20), -0.1), 36.5, -24, fin=0.5, fout=2)
    put(distant(pan(spectral(level(clip("465699", 2, 16), -20), lo=150, hi=700), -0.1), 6), 37.0, -18,
        fin=1, fout=2.5)
    put(distant(pan(shuffle(14.0), 0.25), 8), 38.0, -16, fin=1, fout=1)
    put(distant(small_cow(clip("163727", 0, 2.6)), 10, p=0.3), 44.5, -18, fout=0.5)
    put(pan(spectral(level(clip("414767", 14, 30), -20), lo=300, hi=7000), -0.2), 36.0, -26, fin=0.5, fout=3)

    # ================= 52-56 s: cut to dawn =================
    # ================= 56-104 s: the party on the trail, the encounter, the way back ===========
    D = 56.0
    DL = DUR - D
    put(spectral(loop(clip("276294", 70, 130), DL), hi=4000), D, -20, fin=3, fout=3)
    # autumn dawn: the robin sings in autumn, the blackbird does not (its song is February-July)
    put(distant(clip("418425", 15, 37), 60, p=-0.6), D + 0.5, -10, fin=3, fout=3)          # robin, far
    # quick steps in the wet grass, breathing, the dog pulling ahead (66-70: they hear the herd)
    for k, at in enumerate((D + 1.0, D + 4.2, D + 7.4)):
        r = level(spectral(clip("770097", 18.0 + k, 21.5 + k), lo=120, hi=6000), -20)
        put(reverb(pan(r, -0.1 + 0.15 * k), t60=0.5, wet=0.15), at, -19, fout=0.4)
    put(pan(level(clip("321669", 5.0, 11.0), -20), -0.05), D + 2.0, -24, fin=0.5, fout=1)
    put(distant(clip("440865", 0.3, 2.6), 15, p=0.3), D + 8.5, -12, fout=0.4)
    put(distant(pan(H, 0.6), 120)[: len(H)], D + 9.0, -14, fin=2, fout=1)                  # the herd ahead
    put(distant(small_cow(clip("163727", 0, 2.6)), 100, p=0.6), D + 11.0, -16, fout=0.5)
    # D+15: the encounter. Everything stops a moment: breathing, the cattle.
    put(pan(level(clip("321669", 1.0, 6.0), -20), 0.0), D + 15.0, -22, fin=0.3, fout=0.8)
    put(distant(pan(shuffle(5.0, (0.8, 1.6)), 0.5), 35), D + 15.0, -16)
    # D+19: they drop the cattle and run up the hill: shouts far, running away, hooves scatter
    put(shout(8.0, 11.0, 0.7, 60), D + 19.0, -14, fout=0.4)
    for k, at in enumerate((D + 19.6, D + 20.0)):
        r = level(spectral(clip("770097", 21.0 + k, 25.0), lo=120), -20)
        put(distant(moving_pan(r, 0.6, 1.0), 50 + 20 * k)[: len(r)] * np.linspace(1, 0.1, len(r))[:, None],
            at, -19, fout=1.2)
    put(distant(pan(H[: int(5 * SR)], 0.5), 40), D + 19.5, -12, fin=0.2, fout=2)
    put(distant(small_cow(clip("163727", 3.0, 5.5)), 30, p=0.5), D + 21.0, -14, fout=0.5)
    # D+25: "let them go": the party walks up to the cows; a cow calls and is answered; drove back
    put(pan(level(load("ui_madera_elegir"), -20), 0.0), D + 24.0, -26)                    # the card's choice
    put(reverb(pan(level(clip("231317", 0, 3.2), -20), 0.2), t60=0.4, wet=0.15), D + 25.0, -22, fout=0.4)
    put(distant(small_cow(clip("163727", 0, 2.6)), 15, p=0.4), D + 27.5, -14, fout=0.5)
    put(distant(pan(spectral(level(clip("465699", 4, 20), -20), lo=150, hi=700), 0.0), 8), D + 28.0, -20,
        fin=1, fout=2)
    drove = np.concatenate([H, H[::-1]])[: int(18 * SR)]
    put(distant(moving_pan(drove, 0.5, -0.6), 12)[: len(drove)], D + 29.0, -14, fin=2, fout=4)
    put(distant(clip("418425", 0, 14), 30, p=-0.5), D + 34.0, -9, fin=1, fout=2)           # robin

# master: fade in, the cut (2 s down, 1.5 s silence, 3 s up), fade out
m = np.ones(N, np.float32)
m[: int(1.5 * SR)] = np.linspace(0, 1, int(1.5 * SR))
cut = {"colocar": (29.5, 31.5, 32.5, 33.5), "cercado": (50.5, 52.5, 54.0, 56.0)}[MODE]
a, b, c, d = (int(v * SR) for v in cut)
m[a:b] = np.linspace(1, 0, b - a)
m[b:c] = 0
m[c: d + int(1.5 * SR)] = np.linspace(0, 1, d + int(1.5 * SR) - c)
m[-int(4 * SR):] *= np.linspace(1, 0, int(4 * SR))
mix *= m[:, None]
mix = tame(mix, 30.0)
mix.astype(np.float32).tofile(OUT)
print("peak", float(np.max(np.abs(mix))), "nan", bool(np.isnan(mix).any()))
