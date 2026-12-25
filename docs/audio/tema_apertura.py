"""The soft theme under the 60-second opening (decision 0089 section 2; Iria's rules in sonido.md 19.7,
Roi's timing in demo-unreal.md 17.2). Everything is our own synthesis; no recording.

  - A cane pipe (caramillo de cana, edge-blown) made with a physical model: a bore and a jet delay
    line with a cubic jet table, after the classic waveguide flute (Cook, STK Flute). Five notes in
    natural (just) ratios over D5, each with a small random mistuning: no equal temperament.
  - A drone (bordon) of one wordless female hum on D4: a glottal pulse train with jitter and
    shimmer through the formants of a closed "m/u", so no vowel of any real language comes out.
  - Free rhythm: four phrases the length of a breath with silences between them; no metre, no
    chords, no 6/8, no ornaments of the bagpipe.
  - Timing over the opening (60 s): silence in A0 (0-4 s); the pipe enters low in A1 (from 5 s),
    goes on under A2 (16-34 s) and everything has faded before 40 s, early in A3, long before the
    empty hilltop comes into view.

Usage: python3 -I tema_apertura.py <out.raw>   (stereo float32, 44.1 kHz, 60 s; peak about -6 dBFS)
"""
import math
import sys
import numpy as np

SR = 44100
DUR = 60.0
N = int(SR * DUR)
rng = np.random.default_rng(890)  # fixed seed: reproducible
BASE = 587.33  # D5
# Just ratios: C (8/9), D (1), E (9/8), F (6/5, a minor third), G (4/3).
STEP = {"C": 8 / 9, "D": 1.0, "E": 9 / 8, "F": 6 / 5, "G": 4 / 3}

# Phrases: (start in s, [(note, seconds), ...]); a breath each, silences between them.
PHRASES = [
    (5.5, [("D", 1.4), ("E", 0.7), ("F", 1.7), ("E", 0.5), ("D", 1.9)]),
    (12.4, [("E", 0.6), ("F", 0.6), ("G", 2.3), ("F", 0.8), ("E", 1.7)]),
    (20.3, [("D", 0.9), ("C", 1.3), ("D", 2.6)]),
    (28.2, [("F", 0.8), ("E", 0.9), ("D", 1.1), ("C", 0.7), ("D", 3.2)]),
]
DRONE_IN, DRONE_FULL, DRONE_OUT, DRONE_END = 9.0, 14.0, 33.0, 39.0
FADE_END = 39.5


def spectral(x, lo=None, hi=None):
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = np.ones_like(f)
    if hi:
        g /= np.sqrt(1 + (f / hi) ** 4)
    if lo:
        g /= np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** 4)
    shape = (-1,) + (1,) * (x.ndim - 1)
    return np.fft.irfft(X * g.reshape(shape), n=len(x), axis=0)


def pipe():
    """Waveguide flute: per-sample loop over the phrases only (silence elsewhere)."""
    out = np.zeros(N)
    for start, notes in PHRASES:
        total = sum(d for _, d in notes) + 0.4
        n = int(total * SR)
        # Pitch and breath envelopes for the phrase.
        freq = np.empty(n)
        breath = np.zeros(n)
        t0 = 0
        cents = rng.uniform(-9, 9, len(notes))  # natural tuning: no two notes quite equal
        for k, (name, d) in enumerate(notes):
            m = int(d * SR)
            f = BASE * STEP[name] * 2 ** (cents[k] / 1200)
            freq[t0:t0 + m] = f
            # Soft tonguing: a dip of the breath at each new note, not at slurs.
            env = np.ones(m)
            a = int(0.06 * SR)
            if k == 0 or rng.random() < 0.5:
                env[:a] = np.linspace(0.55 if k else 0.0, 1, a) ** 1.5
            breath[t0:t0 + m] = env
            t0 += m
        freq[t0:] = freq[t0 - 1]
        rel = int(0.35 * SR)  # the breath runs out at the end of the phrase
        breath[t0 - rel:t0] *= np.linspace(1, 0, rel) ** 1.2
        # Glide between notes (about 25 ms) so the delay changes smoothly.
        g = int(0.025 * SR)
        kern = np.ones(g) / g
        freq = np.convolve(np.pad(freq, (g, g), mode="edge"), kern, mode="same")[g:-g]
        swell = 0.85 + 0.15 * np.sin(np.linspace(0, np.pi, n))  # the phrase swells a little
        vib = 1 + 0.035 * np.sin(2 * np.pi * 4.6 * np.arange(n) / SR + rng.uniform(0, 6))
        noise = rng.standard_normal(n)
        pressure = 0.92 * breath * swell * (vib + 0.16 * noise)

        size = 4096
        bore = [0.0] * size
        jet = [0.0] * size
        pressure = pressure.tolist()
        w = 0
        lp = 0.0
        dc_x = dc_y = 0.0
        pole = 0.7 - 0.1 * 22050 / SR
        # As in STK, the model overblows, so the bore is tuned about two thirds lower (0.6555
        # measured here so that the pipe sits on the drone, not 30 cents sharp of it).
        bore_len = (SR / (freq * 0.6555) - 2.0).tolist()
        jet_len = [b * 0.32 for b in bore_len]
        y = [0.0] * n
        for i in range(n):
            bl = bore_len[i]
            jl = jet_len[i]
            # Read the bore (fractional delay, linear).
            rp = w - bl
            ri = math.floor(rp)
            fr = rp - ri
            bout = bore[ri % size] * (1 - fr) + bore[(ri + 1) % size] * fr
            lp = (1 - pole) * (-bout) + pole * lp  # one-pole low-pass, gain -1
            dc_y = lp - dc_x + 0.995 * dc_y
            dc_x = lp
            temp = dc_y
            pd = pressure[i] - 0.5 * temp
            jet[w % size] = pd
            rp = w - jl
            ri = math.floor(rp)
            fr = rp - ri
            jout = jet[ri % size] * (1 - fr) + jet[(ri + 1) % size] * fr
            jt = jout * (jout * jout - 1.0)
            jt = 1.0 if jt > 1.0 else (-1.0 if jt < -1.0 else jt)
            bore[w % size] = jt + 0.5 * temp
            y[i] = 0.3 * bout
            w += 1
        y = np.array(y)
        s = int(start * SR)
        out[s:s + n] += y[: max(0, min(n, N - s))]
    # Cane, not metal: soften the top and keep a little breath hiss.
    return spectral(out, lo=200, hi=5200)


def hum():
    """Wordless female hum on D4 (glottal pulses through a closed m/u)."""
    t = np.arange(N) / SR
    f0 = BASE / 2 * (1 + 0.004 * np.sin(2 * np.pi * 0.23 * t))
    f0 *= 1 + 0.003 * spectral(rng.standard_normal(N), hi=6)  # slow jitter
    phase = np.cumsum(f0) / SR
    ph = phase % 1.0
    # Rosenberg pulse: open 60 %, closing 25 %, closed the rest; derivative as the source.
    g = np.where(ph < 0.6, 0.5 * (1 - np.cos(np.pi * ph / 0.6)),
                 np.where(ph < 0.85, np.cos(np.pi * (ph - 0.6) / 0.5), 0.0))
    src = np.diff(g, prepend=0.0)
    src *= 1 + 0.08 * spectral(rng.standard_normal(N), hi=20)  # shimmer
    src += 0.004 * rng.standard_normal(N)  # a little breath
    X = np.fft.rfft(src)
    f = np.fft.rfftfreq(N, 1 / SR)
    resp = np.zeros_like(f)
    for fc, bw, amp in ((300, 90, 1.0), (850, 160, 0.18), (2300, 250, 0.05), (3000, 300, 0.03)):
        resp += amp / (1 + ((f - fc) / (bw / 2)) ** 2)
    resp += 0.12 / (1 + (f / 250) ** 2)  # nasal murmur of the closed mouth
    y = np.fft.irfft(X * resp, n=N)
    env = np.interp(t, [0, DRONE_IN, DRONE_FULL, DRONE_OUT, DRONE_END, DUR], [0, 0, 1, 1, 0, 0]) ** 2
    # The singer breathes: short gaps that do not line up with the pipe's silences.
    for b in (17.6, 26.4, 31.3):
        env *= 1 - 0.9 * np.exp(-((t - b) / 0.18) ** 2)
    return y * env


def reverb(x, t60=1.8, wet=0.28):
    n = int(SR * t60)
    tt = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)) * np.exp(-6.9 * tt / t60)[:, None]
    ir = spectral(ir, hi=3000)
    ir /= np.sqrt((ir ** 2).sum(0, keepdims=True))
    L = len(x) + n
    nf = 1 << (L - 1).bit_length()
    w = np.fft.irfft(np.fft.rfft(x, nf, axis=0) * np.fft.rfft(ir, nf, axis=0), nf, axis=0)[: len(x)]
    return (1 - wet) * x + wet * w


def pan(x, p):
    return np.stack([x * np.sqrt((1 - p) / 2), x * np.sqrt((1 + p) / 2)], axis=1)


def main():
    p = pipe()
    h = hum()
    p /= np.max(np.abs(p)) + 1e-12
    h /= np.max(np.abs(h)) + 1e-12
    mix = pan(p, -0.15) + pan(h * 0.30, 0.2)  # the drone well under the pipe
    mix = reverb(mix)
    t = np.arange(N) / SR
    mix *= np.interp(t, [0, 34, FADE_END, DUR], [1, 1, 0, 0])[:, None]  # gone early in A3
    mix *= 0.5 / (np.max(np.abs(mix)) + 1e-12)
    mix.astype(np.float32).tofile(sys.argv[1])


if __name__ == "__main__":
    main()
