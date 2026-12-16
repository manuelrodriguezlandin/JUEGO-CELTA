"""Interface sound layer from real recordings (decision 0040 section 5; replaces the synthesis of P250).

Every sound is cut from a Freesound CC0 recording (licence read on each sound page on 2026-12-16;
list in docs/audio/fuentes.md section 6). The old synthesis (archivo-sintesis/interfaz.py) is kept as an archived
placeholder; this script reuses only its walkthrough timeline and distance helpers.

Usage: python3 -I interfaz_grabada.py <wavdir> <ambience.raw> <outdir>
  <wavdir>: Freesound previews decoded to <id>.raw (float32 stereo 44.1 kHz)
  <ambience.raw>: castrolandin-otono-llovizna.ogg decoded the same way
  Writes <outdir>/ui_*.raw (mono) and <outdir>/recorrido.raw (stereo), float32 44.1 kHz.
Deterministic (no randomness in the cuts).
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "archivo-sintesis"))
import interfaz as base  # noqa: E402  (archived synthesis: only the walkthrough and helpers)

SR = 44100
WAV = sys.argv[1]


def load(sid):
    return np.fromfile(f"{WAV}/{sid}.raw", dtype=np.float32).reshape(-1, 2).mean(1)


def cut(sid, a, b, fin=0.002, fout=0.03):
    x = load(sid)[int(a * SR) : int(b * SR)].copy()
    x -= x.mean()                                      # no DC offset
    return base.fade(x, fin, fout)


def loudest(sid, win, lo=0.0, hi=None):
    """Start time of the window of length win (s) with the most energy: picks the gesture itself."""
    x = load(sid)
    hi = len(x) / SR if hi is None else hi
    h = int(0.01 * SR)
    e = np.convolve((x ** 2)[: len(x) // h * h].reshape(-1, h).sum(1), np.ones(int(win / 0.01)), "valid")
    i0, i1 = int(lo / 0.01), min(len(e), int((hi - win) / 0.01))
    return (i0 + int(np.argmax(e[i0:i1]))) * 0.01


def onset(x, thr_db=-30):
    """Trim silence before the first transient (relative to the peak)."""
    i = int(np.argmax(np.abs(x) > np.abs(x).max() * base.db(thr_db)))
    return x[max(0, i - int(0.003 * SR)) :]


WOOD_TAKES = [1.60, 5.00, 9.20]   # three strokes of 788998: a different take on each use
_wood_use = [0]


def wood_select():
    # Claves (two hardwood sticks, 788998), made a little duller (oak, not rosewood).
    a = WOOD_TAKES[_wood_use[0] % len(WOOD_TAKES)]
    _wood_use[0] += 1
    x = onset(cut("788998", a, a + 0.35, fout=0.06))
    return base.norm(base.spectral(x, lo=150, hi=5000)[: int(0.20 * SR)] * base.fade(np.ones(int(0.20 * SR)), 0, 0.05), -12)


def cloth_open():
    # Heavy wool coat moved by hand (188208): the loudest 0.45 s gesture of the first minute.
    a = loudest("188208", 0.45, 0, 60)
    return base.norm(base.spectral(cut("188208", a, a + 0.45, fin=0.04, fout=0.12), lo=120), -16)


def stone_confirm():
    # A stone slab set down on other slabs (700537): contact and the short scrape as it settles.
    x = onset(cut("700537", 0.22, 0.75, fout=0.08), -12)
    return base.norm(base.spectral(x, lo=80), -12.5)


def wheel_rub():
    # Two old leather moccasins rubbed together (399540): leather on leather, not on wood (see fuentes.md).
    a = loudest("399540", 0.30, 9.8, 11.0)
    return base.norm(cut("399540", a, a + 0.30, fin=0.03, fout=0.08), -17)


def saved():
    # Wool folded (188208, another gesture) and a small wooden box shut (676420: sliding lid, so no
    # metal hinge in the sound; dry, short knock). 475294 was dropped: a roomy, ringing take.
    a = loudest("188208", 0.30, 60, 140)
    cloth = cut("188208", a, a + 0.30, fin=0.03, fout=0.08) * base.db(-4)
    lid = onset(cut("676420", 7.35, 7.95, fout=0.15), -12)
    lid = base.spectral(lid, lo=90, hi=5000)                    # duller, a box of old wood
    out = np.zeros(int(0.30 * SR) + len(lid), np.float32)
    out[: len(cloth)] += cloth / (np.abs(cloth).max() + 1e-9) * base.db(-6)
    out[int(0.26 * SR) : int(0.26 * SR) + len(lid)] += lid / (np.abs(lid).max() + 1e-9)
    return base.norm(out, -12)


def assembly_horn():
    """Cattle horn (835316, ~70 cm, CC0), f0 ~220 Hz: two long calls and a short one (P253).
    The blasts are real; they are shortened with a natural-sounding release so the call keeps its 7 s."""
    def blast(a, keep, release):
        x = cut("835316", a, a + keep + release, fin=0.005, fout=release)
        return x
    parts = [(0.0, blast(0.20, 2.2, 0.45)), (3.0, blast(6.76, 1.8, 0.40)), (5.6, blast(13.48, 0.7, 0.25))]
    out = np.zeros(int(7.0 * SR), np.float32)
    for at, p in parts:
        i = int(at * SR)
        out[i : i + len(p)] += p[: len(out) - i]
    return base.norm(out, -3)


if __name__ == "__main__":
    amb_path, out = sys.argv[2], sys.argv[3]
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
    # Same timeline as the archived walkthrough, with the recorded sounds swapped in.
    for fn in ("wood_select", "cloth_open", "stone_confirm", "wheel_rub", "saved", "assembly_horn"):
        setattr(base, fn, globals()[fn])
    amb = np.fromfile(amb_path, dtype=np.float32).reshape(-1, 2)
    base.walkthrough(amb).tofile(f"{out}/recorrido.raw")
