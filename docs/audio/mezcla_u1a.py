"""U1a of the Unreal demo: the weather beds of the first flight over Castrolandin (sonido.md section 17).

Four seamless 120 s loops, one per weather state of the core (weather.hpp, DayWeather), and short
one-shots that the game scatters at random over them (so the 2-minute loop is never heard repeating
its events, sonido.md section 7.2):
  lecho_calma    dry day without wind: leaves barely moving, the Gallo far below in the valley
  lecho_viento   a windy dry day (DayWeather::wind): gusts in the scrub and the oaks, river masked
  lecho_orballo  drizzle (weather_code::kDrizzle): fine hiss, drips from leaves, the river still there
  lecho_lluvia   rain (kRain); with lecho_viento on top it is the storm (kStorm, sonido.md 17.3)
  trueno_1..3    thunder (storm only), aves: petirrojo_1..3 (day), carabo_1..2 (night)
Listener: no position (2D beds), between the camera and the croa, a few tens of metres up (the
PlayerStart of the level Primera); only grabaciones CC0 and one CC BY 4.0 (28136), no synthesis.

Usage: python3 -I mezcla_u1a.py <rawdir> <outdir>
<rawdir> holds the Freesound previews decoded to <id>.raw (float32 stereo 44.1 kHz; ids and licences
in docs/licencias.md); writes <name>.raw (float32 stereo) in <outdir>, plus levels.txt.
Render each to Ogg Vorbis with render_u1a.sh (gain to its target, no limiter: peaks are tamed here).
"""
import os
import sys

import numpy as np

SR = 44100
LOOP = 120.0          # seconds of each bed (section 7.2: no bed repeating in under 2-3 minutes)
XF = 6.0              # crossfade at the seam of each loop and of each looped layer
RAW, OUT = sys.argv[1], sys.argv[2]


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


def clip(x, a, b):
    return x[int(a * SR): int(b * SR)]


def fades(x, fin, fout):
    x = x.copy()
    a, b = int(fin * SR), int(fout * SR)
    if a:
        x[:a] *= np.sin(np.linspace(0, np.pi / 2, a))[:, None] ** 2
    if b:
        x[-b:] *= np.cos(np.linspace(0, np.pi / 2, b))[:, None] ** 2
    return x


def loop_layer(x, n_out, xf=XF):
    """Repeat x to n_out samples with equal-power crossfades (uncorrelated noise) at each join."""
    k = int(xf * SR)
    up = np.sin(np.linspace(0, np.pi / 2, k))[:, None]
    down = np.cos(np.linspace(0, np.pi / 2, k))[:, None]
    out = x.copy()
    while len(out) < n_out:
        out = np.concatenate([out[:-k], out[-k:] * down + x[:k] * up, x[k:]])
    return out[:n_out].astype(np.float32)


def seamless(mix):
    """mix has LOOP + XF seconds: fold the tail over the head so that the file loops without a seam."""
    n, k = int(LOOP * SR), int(XF * SR)
    up = np.sin(np.linspace(0, np.pi / 2, k))[:, None]
    down = np.cos(np.linspace(0, np.pi / 2, k))[:, None]
    out = mix[:n].copy()
    out[:k] = mix[:k] * up + mix[n:n + k] * down
    return out


def swing(n, period, depth_db, phase=0.0):
    """Slow level movement (gusts, rain that thickens and thins), periodic in the loop length."""
    t = np.arange(n) / SR
    cycles = max(1, round(LOOP / period))
    g = np.sin(2 * np.pi * cycles * t / LOOP + phase) * 0.6 + np.sin(2 * np.pi * (cycles * 2 + 1) * t / LOOP + phase * 1.7) * 0.4
    return db(depth_db / 2 * g).astype(np.float32)[:, None]


def width(x, w):
    """Stereo width: 0 = mono, 1 = as recorded."""
    m = x.mean(1, keepdims=True)
    return m + (x - m) * w


def tame(x, crest_db=12):
    """Soft-clip crests above crest_db over the RMS (tanh) so that no limiter is needed."""
    r = np.sqrt((x ** 2).mean()) + 1e-12
    c = r * db(crest_db)
    return (np.tanh(x / c) * c).astype(np.float32)


N = int((LOOP + XF) * SR)


def bed_calma():
    leaves = spectral(load(276294), lo=120) * db(10)          # quiet source (-51 dB RMS): lift it
    leaves = loop_layer(clip(leaves, 1, 90), N) * swing(N, 30, 5)
    river = spectral(clip(load(446019), 0.5, 63.5), lo=60, hi=3500)  # far below: highs lost in the air
    river = width(loop_layer(river, N), 0.5) * db(-14)
    return leaves + river


def bed_viento():
    wind = spectral(load(656680), lo=90)   # 90 Hz: less of the buffeting on the microphone
    wind = loop_layer(clip(wind, 0, 200), N) * swing(N, 24, 4, 1.0)   # its own gusts, plus slow ones
    leaves = spectral(load(276294), lo=150) * db(12)
    leaves = loop_layer(clip(leaves, 1, 90), N) * swing(N, 17, 6, 2.0)
    river = width(loop_layer(spectral(clip(load(446019), 0.5, 63.5), lo=60, hi=2500), N), 0.4) * db(-22)
    return tame(wind * db(-4) + leaves * db(-6) + river, 11)


def bed_orballo():
    # 28136 (CC BY 4.0) from 27 s: the two far thunders of the recording are at 8-10 s and 24-26 s;
    # the high-pass takes what is left of any rumble.
    drizzle = spectral(clip(load(28136), 27, 51), lo=250)
    drizzle = loop_layer(drizzle, N, xf=4.0) * swing(N, 40, 3, 0.5) * db(6)
    drips = spectral(load(459983), lo=300, hi=9000) * db(22)        # very quiet source (-64 dB RMS)
    drips = width(loop_layer(clip(drips, 5, 120), N), 0.8)
    river = width(loop_layer(spectral(clip(load(446019), 0.5, 63.5), lo=60, hi=3000), N), 0.5) * db(-16)
    leaves = loop_layer(clip(spectral(load(276294), lo=150), 1, 90), N) * db(4)
    return drizzle + drips * db(-6) + river + leaves


def bed_lluvia():
    # 651189 (CC0): heavy rain in a wood (Wald) by the Kaiserturm, Harz (Germany), with no
    # building, gutter or road (sonido.md 17.6; it replaced 26220, recorded from a third floor over a
    # gutter). Two clean stretches around the knock at 34.5 s; the wind thumps on the microphone
    # (41-46 s, 56-59 s, below 120 Hz) go with the high-pass.
    src = load(651189)
    k = int(2.0 * SR)
    a, b = clip(src, 0.5, 34.2), clip(src, 35.2, 58.5)
    up = np.sin(np.linspace(0, np.pi / 2, k))[:, None]
    down = np.cos(np.linspace(0, np.pi / 2, k))[:, None]
    joined = np.concatenate([a[:-k], a[-k:] * down + b[:k] * up, b[k:]])
    rain = spectral(joined, lo=160, hi=10000)  # softer top: heard from tens of metres
    rain = loop_layer(rain, N) * swing(N, 35, 3, 2.5)
    river = width(loop_layer(spectral(clip(load(446019), 0.5, 63.5), lo=80, hi=2000), N), 0.4) * db(-26)
    return tame(rain + river, 12)


def one_shot(x, fin=0.15, fout=0.6):
    return fades(x, fin, fout)


def far_bird(x, hi, lo=None):
    """A bird some tens of metres away: highs lost, a little room of the wood."""
    y = spectral(x, lo=lo, hi=hi)
    return width(y, 0.3)


def shots():
    out = {}
    robin = load(418425)
    for i, (a, b) in enumerate([(0.2, 2.6), (5.4, 8.5), (30.9, 33.2)], 1):
        out[f"petirrojo_{i}"] = one_shot(far_bird(clip(robin, a, b), hi=6500, lo=1500), 0.1, 0.3)
    # corneja_1..2 (56234) withdrawn: the recording names no species nor place (sonido.md 17.6)
    owl = load(688869)
    for i, (a, b) in enumerate([(1.9, 3.8), (14.1, 15.9)], 1):
        out[f"carabo_{i}"] = one_shot(far_bird(clip(owl, a, b), hi=2500, lo=250), 0.1, 0.4)
    thunder = load(778374)
    out["trueno_1"] = one_shot(spectral(clip(thunder, 0, 23.5), hi=2500), 0.3, 3.0)
    # farther: slower and darker (resampled 0.85), and a roll that starts already rumbling
    t = clip(thunder, 0, 23.5)
    idx = np.arange(0, len(t) - 1, 0.85)
    slow = np.stack([np.interp(idx, np.arange(len(t)), t[:, c]) for c in (0, 1)], 1).astype(np.float32)
    out["trueno_2"] = one_shot(spectral(slow, hi=700), 1.0, 4.0) * db(-4)
    out["trueno_3"] = one_shot(spectral(clip(thunder, 9.0, 23.5), hi=1500), 1.5, 3.0) * db(-2)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    beds = {"lecho_calma": bed_calma(), "lecho_viento": bed_viento(),
            "lecho_orballo": bed_orballo(), "lecho_lluvia": bed_lluvia()}
    lines = []
    for name, mix in beds.items():
        x = seamless(mix.astype(np.float32))
        x.astype(np.float32).tofile(f"{OUT}/{name}.raw")
        lines.append(f"{name} {len(x) / SR:.1f}")
    for name, x in shots().items():
        x.astype(np.float32).tofile(f"{OUT}/{name}.raw")
        lines.append(f"{name} {len(x) / SR:.1f}")
    with open(f"{OUT}/levels.txt", "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))


main()
