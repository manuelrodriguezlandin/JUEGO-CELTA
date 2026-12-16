"""Interface sound layer (design doc sonido.md layer G, menus.md section 13, P198).

Synthesises a small set of "material" UI sounds (no chimes, no electronic tones) plus the
assembly horn heard inside the world, and a 42 s walkthrough of the menu mock-up over the
autumn ambience sample.

Usage: python3 -I interfaz.py <ambience.raw> <outdir>
  <ambience.raw>: castrolandin-otono-llovizna.ogg decoded to float32 stereo 44.1 kHz
                  (ffmpeg -i castrolandin-otono-llovizna.ogg -f f32le -ac 2 -ar 44100 amb.raw)
  Writes <outdir>/ui_*.raw (mono) and <outdir>/recorrido.raw (stereo), all float32 44.1 kHz.
Fixed seed: reproducible.
"""
import sys
import numpy as np

SR = 44100
rng = np.random.default_rng(250)


def db(x):
    return 10 ** (x / 20)


def spectral(x, lo=None, hi=None):
    """Zero-phase band filter via FFT with smooth skirts (same as the other mixes)."""
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = np.ones_like(f)
    if hi:
        g /= np.sqrt(1 + (f / hi) ** 4)
    if lo:
        g /= np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** 4)
    return np.fft.irfft(X * g[:, None] if x.ndim == 2 else X * g, n=len(x), axis=0).astype(np.float32)


def secs(d):
    return np.arange(int(d * SR)) / SR


def modal(freqs, decays, amps, dur, jitter=0.0):
    """Sum of exponentially decaying partials: struck wood or stone."""
    t = secs(dur)
    y = np.zeros_like(t)
    for f, d, a in zip(freqs, decays, amps):
        f *= 1 + jitter * rng.uniform(-1, 1)
        y += a * np.sin(2 * np.pi * f * t + rng.uniform(0, 6.28)) * np.exp(-t / d)
    return y.astype(np.float32)


def click(dur, lo, hi, tau):
    """Short filtered noise burst: the contact itself."""
    t = secs(dur)
    return spectral(rng.standard_normal(len(t)).astype(np.float32) * np.exp(-t / tau), lo=lo, hi=hi)


def norm(x, peak_db):
    return (x / (np.abs(x).max() + 1e-9) * db(peak_db)).astype(np.float32)


def fade(x, fin=0.002, fout=0.01):
    x = x.copy()
    a, b = int(fin * SR), int(fout * SR)
    if a:
        x[:a] *= np.linspace(0, 1, a)
    if b:
        x[-b:] *= np.linspace(1, 0, b)
    return x


# ---------- 1. Wood against wood (choose an option) ----------
def wood_select():
    """Two small pieces of dry oak knocking: a hollow, short 'tok', low level."""
    body = modal([520, 1340, 2210, 3050], [0.035, 0.018, 0.010, 0.006], [1, 0.45, 0.25, 0.1], 0.18, jitter=0.03)
    y = body + 0.6 * click(0.18, 800, 5000, 0.002)
    return fade(norm(spectral(y, lo=180), -12))


# ---------- 2. Cloth rustle (open a panel) ----------
def cloth_open():
    """A woollen cloth drawn aside: a swell of soft noise with tiny fibre crackles."""
    d = 0.42
    t = secs(d)
    env = np.sin(np.pi * np.clip(t / d, 0, 1)) ** 1.5
    n = rng.standard_normal(len(t)).astype(np.float32)
    crackle = np.zeros_like(t)
    idx = rng.integers(0, len(t), 60)
    crackle[idx] = rng.uniform(0.3, 1.0, 60)
    crackle = np.convolve(crackle, np.exp(-np.arange(80) / 12), "same")
    y = spectral(n * (0.6 + 0.4 * crackle), lo=700, hi=5500) * env
    y += spectral(n, lo=150, hi=600) * env * 0.25          # the body of the cloth, a little low end
    return fade(norm(y, -16), 0.01, 0.05)


# ---------- 3. Small stone (confirm) ----------
def stone_confirm():
    """A pebble set firmly on a flat stone: a dull knock, a brighter clack, a tiny settle."""
    thunk = modal([310, 780], [0.02, 0.01], [1, 0.4], 0.12)
    clack = modal([2350, 3900, 5600], [0.012, 0.007, 0.004], [1, 0.6, 0.3], 0.12, jitter=0.02)
    y = thunk * 0.7 + clack * 0.5 + 0.5 * click(0.12, 1500, 9000, 0.0012)
    settle = 0.25 * modal([2700, 4300], [0.006, 0.004], [1, 0.5], 0.05) + 0.2 * click(0.05, 2000, 9000, 0.0008)
    out = np.zeros(int(0.2 * SR), np.float32)
    out[: len(y)] += y
    i = int(0.055 * SR)
    out[i : i + len(settle)] += settle
    return fade(norm(spectral(out, lo=120), -11))


# ---------- 4. Wheel rub (person mode) ----------
def wheel_rub():
    """Leather sliding over a worn wooden ring: stick-slip grains under a soft friction noise."""
    d = 0.3
    t = secs(d)
    env = np.clip(t / 0.04, 0, 1) * np.clip((d - t) / 0.12, 0, 1)
    rate = 55 + 25 * t / d                                  # stick-slip speeds up a little
    phase = np.cumsum(rate / SR)
    grains = (np.diff(np.floor(phase), prepend=0) > 0).astype(np.float32)
    grains = np.convolve(grains * rng.uniform(0.5, 1, len(t)), np.exp(-np.arange(200) / 30), "same")
    n = rng.standard_normal(len(t)).astype(np.float32)
    y = spectral(n * (0.35 + grains), lo=350, hi=2600) * env
    return fade(norm(y, -17), 0.005, 0.03)


# ---------- 5. Saved (a bundle tied and set down) ----------
def saved():
    """Cloth folded over, then a soft thump of the wooden lid of a box closing (Iria: a box, not a chest)."""
    fold = cloth_open()[: int(0.28 * SR)] * np.linspace(1, 0.3, int(0.28 * SR))
    lid = modal([140, 330, 610], [0.06, 0.03, 0.015], [1, 0.5, 0.2], 0.3) + 0.4 * click(0.3, 200, 2500, 0.004)
    lid = spectral(lid, lo=70)
    out = np.zeros(int(0.62 * SR), np.float32)
    out[: len(fold)] += norm(fold, -18)
    i = int(0.25 * SR)
    out[i : i + len(lid)] += norm(lid, -12)
    return fade(out, 0.005, 0.05)


# ---------- 6. Ox horn (assembly call, inside the world) ----------
def horn_call(dur, f0=233.0, scoop=-2.5):
    """A short conical cow/ox horn blown with the lips [RECONSTRUCTION]: one note, buzzy,
    with a pitch scoop at the start, unsteady breath and a dark spectrum (few strong partials)."""
    t = secs(dur)
    bend = scoop * np.exp(-t / 0.12)                                           # semitones
    wobble = 0.12 * np.sin(2 * np.pi * 4.3 * t) + 0.08 * np.cumsum(rng.standard_normal(len(t))) / np.sqrt(SR * 2)
    f = f0 * 2 ** ((bend + wobble) / 12)
    ph = 2 * np.pi * np.cumsum(f) / SR
    y = np.zeros_like(t)
    for k in range(1, 14):                                                     # formant near 700-1100 Hz
        a = (1 / k) * np.exp(-((k * f0 - 900) / 900) ** 2) + 0.3 / k ** 1.6
        y += a * np.sin(k * ph)
    att = np.clip(t / 0.18, 0, 1)
    rel = np.clip((dur - t) / 0.35, 0, 1)
    swell = 0.8 + 0.2 * np.sin(np.pi * np.clip(t / dur, 0, 1))
    amp = att * rel * swell
    y = np.tanh(1.2 * y * amp)                                                 # lip buzz
    y = spectral(y.astype(np.float32), hi=1600)                                # a horn is dark: little above 2 kHz
    breath = spectral(rng.standard_normal(len(t)).astype(np.float32), lo=1500, hi=6000) * amp * 0.06
    return (y + breath).astype(np.float32)


def assembly_horn():
    """Two long calls and a short one, as a signal (not music)."""
    parts = [(0.0, horn_call(2.4)), (3.0, horn_call(2.0, f0=231.0)), (5.6, horn_call(0.9, f0=235.0, scoop=-1.5))]
    out = np.zeros(int(7.0 * SR), np.float32)
    for at, p in parts:
        i = int(at * SR)
        out[i : i + len(p)] += p
    return norm(out, -3)


def reverb(x, t60, wet, hi=2500):
    n = int(SR * t60)
    t = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)).astype(np.float32) * np.exp(-6.9 * t / t60)[:, None]
    ir = spectral(ir, hi=hi)
    ir /= np.sqrt((ir ** 2).sum(0, keepdims=True))
    L = len(x) + n
    nf = 1 << int(np.ceil(np.log2(L)))
    xs = np.stack([x, x], 1) if x.ndim == 1 else x
    y = np.fft.irfft(np.fft.rfft(xs, nf, axis=0) * np.fft.rfft(ir, nf, axis=0), nf, axis=0)[:L]
    out = np.zeros((L, 2), np.float32)
    out[: len(xs)] += xs * (1 - wet)
    out += y.astype(np.float32) * wet
    return out


def distant(x, dist_m, p=0.0):
    """Air absorption + valley reverb + pan, as in sonido.md 7.1."""
    y = spectral(x, hi=max(1200, 9000 - dist_m * 25))
    y = reverb(y, t60=2.2, wet=min(0.75, 0.3 + dist_m / 600))
    a = (p + 1) * np.pi / 4
    m = y.mean(1)
    return (np.stack([m * np.cos(a), m * np.sin(a)], 1) * 0.6 + y * 0.4).astype(np.float32)


# ---------- Walkthrough of the mock-up (42 s) ----------
def walkthrough(amb):
    D = 42.0
    N = int(D * SR)
    t = np.arange(N) / SR
    amb = amb[:N]
    # Ambience perspective. Menu (0-15 s): the castro seen from Alto do Castro, far and dark.
    # Manager view (17-34 s): closer, full band. Pause (from 35.5 s): world down to -22 dB, muffled.
    far = spectral(amb, hi=1800) * db(-5)
    near = amb * db(-2)
    muffled = spectral(amb, hi=900) * db(-22)
    k_near = np.clip((t - 15.0) / 2.5, 0, 1) * np.clip((35.5 - t) / 1.5, 0, 1)
    k_pause = np.clip((t - 35.5) / 1.5, 0, 1)
    k_far = 1 - k_near - k_pause
    fade_in = np.clip(t / 4.0, 0, 1) ** 2
    mix = (far * k_far[:, None] + near * k_near[:, None] + muffled * k_pause[:, None]) * fade_in[:, None]
    # With a panel open in the manager view the world dips 4 dB (27.8-33.3 s), so the UI never has to shout.
    duck = 1 - (1 - db(-4)) * np.clip((t - 27.6) / 0.4, 0, 1) * np.clip((33.3 - t) / 0.6, 0, 1)
    mix = (mix * duck[:, None]).astype(np.float32)

    def put(x, at, gain_db, p=0.0):
        if x.ndim == 1:                                   # UI: centred, slightly wide, dry
            a = (p + 1) * np.pi / 4
            x = np.stack([x * np.cos(a), x * np.sin(a)], 1) * np.sqrt(2)
        i = int(at * SR)
        x = x[: N - i]
        mix[i : i + len(x)] += x * db(gain_db)

    ui = -3  # common trim for the whole UI layer
    # 6.0 choose «Campaña» · 8.5 choose «Los fundadores» · 10.0 the card opens · 13.0 confirm «Empezar»
    put(wood_select(), 6.0, ui)
    put(wood_select(), 8.5, ui - 1)
    put(cloth_open(), 10.0, ui)
    put(stone_confirm(), 13.0, ui)
    # 20.0 assembly horn from the croa (inside the world, ~150 m, left of centre)
    put(distant(assembly_horn(), 150, p=-0.3), 20.0, -12)
    # 28.0 open the Assembly panel · 30.0 choose a proposal · 31.5 confirm the vote
    put(cloth_open(), 28.0, ui)
    put(wood_select(), 30.0, ui)
    put(stone_confirm(), 31.5, ui)
    # 33.5 person-mode wheel (rub) · 35.5 pause: the panel opens, the world goes down · 38.5 save
    put(wheel_rub(), 33.5, ui)
    put(cloth_open(), 35.5, ui - 1)
    put(wood_select(), 37.3, ui - 1)
    put(saved(), 38.5, ui)
    tail = np.clip((D - t) / 2.0, 0, 1)
    return (mix * tail[:, None]).astype(np.float32)


if __name__ == "__main__":
    amb_path, out = sys.argv[1], sys.argv[2]
    sounds = {
        "ui_madera_elegir": wood_select(),
        "ui_pano_abrir": cloth_open(),
        "ui_piedra_confirmar": stone_confirm(),
        "ui_rueda_roce": wheel_rub(),
        "ui_guardado": saved(),
        "mundo_cuerno_asamblea": assembly_horn(),
    }
    for name, x in sounds.items():
        x.astype(np.float32).tofile(f"{out}/{name}.raw")
    amb = np.fromfile(amb_path, dtype=np.float32).reshape(-1, 2)
    walkthrough(amb).tofile(f"{out}/recorrido.raw")
