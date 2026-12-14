"""Assemble the orbit flyover frames into an MP4 with an opening title and a closing note.

Usage:
    python montar_vuelo.py --fotogramas orbita/ --salida vuelo.mp4 [--fps 24] [--crf 20]

The frames come from `build.py --view orbit --frames N --out orbita/f####.png`. The title
fades in and out over the first seconds; the last frame is held with a note that says what
is data and what is reconstruction. Needs Pillow and ffmpeg (docs/licencias.md).
"""

from __future__ import annotations

import argparse
import glob
import os
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

SERIF_B = "/usr/share/fonts/truetype/crosextra/Caladea-Bold.ttf"
SERIF_I = "/usr/share/fonts/truetype/crosextra/Caladea-Italic.ttf"
SANS = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
SANS_SB = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"

TITLE = "Castrolandín"
SUBTITLE = "Cuntis (Pontevedra), reconstrucción hacia el 50 a. C."
KICKER = "LETHES: TERRA CASTREXA · VUELO DE PRUEBA"
NOTE = [
    "Dato: relieve MDT05 y MDT25 del IGN (CC BY 4.0) y planta de los zócalos visibles en la ortofoto PNOA.",
    "Reconstrucción: muralla, alzados y cubiertas, foso y parapeto, vegetación, gente y piedra (provisional).",
    "Render de Blender en la nube para enseñar el castro; no es el motor del juego.",
]


def shade(img: Image.Image, box: tuple[int, int, int, int], alpha: float) -> Image.Image:
    """Darken a soft band behind the text so it reads on any part of the landscape."""
    mask = Image.new("L", img.size, 0)
    ImageDraw.Draw(mask).rectangle(box, fill=int(255 * alpha))
    mask = mask.filter(ImageFilter.GaussianBlur(40))
    dark = Image.new("RGB", img.size, (8, 10, 8))
    return Image.composite(dark, img, mask)


def draw_title(img: Image.Image, alpha: float) -> Image.Image:
    if alpha <= 0:
        return img
    w, h = img.size
    s = h / 720
    img = shade(img, (0, int(h * 0.62), w, h), 0.55 * alpha)
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    a = int(255 * alpha)
    x = int(56 * s)
    d.text((x, int(h - 210 * s)), KICKER, font=ImageFont.truetype(SANS_SB, int(15 * s)), fill=(225, 210, 170, a))
    d.text((x, int(h - 185 * s)), TITLE, font=ImageFont.truetype(SERIF_B, int(78 * s)), fill=(250, 246, 236, a))
    d.text((x, int(h - 88 * s)), SUBTITLE, font=ImageFont.truetype(SERIF_I, int(27 * s)), fill=(235, 228, 210, a))
    return Image.alpha_composite(img.convert("RGBA"), layer).convert("RGB")


def draw_note(img: Image.Image, alpha: float) -> Image.Image:
    if alpha <= 0:
        return img
    w, h = img.size
    s = h / 720
    img = shade(img, (0, int(h * 0.74), w, h), 0.6 * alpha)
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    f = ImageFont.truetype(SANS, int(17 * s))
    y = int(h - 118 * s)
    for line in NOTE:
        d.text((int(56 * s), y), line, font=f, fill=(240, 236, 226, int(255 * alpha)))
        y += int(30 * s)
    return Image.alpha_composite(img.convert("RGBA"), layer).convert("RGB")


def ramp(k: int, start: int, length: int) -> float:
    return min(1.0, max(0.0, (k - start) / max(length, 1)))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--fotogramas", required=True, help="folder with f0000.png, f0001.png...")
    ap.add_argument("--salida", required=True)
    ap.add_argument("--fps", type=int, default=24)
    ap.add_argument("--crf", type=int, default=20)
    ap.add_argument("--final", type=float, default=4.0, help="seconds the last frame is held")
    args = ap.parse_args()

    frames = sorted(glob.glob(os.path.join(args.fotogramas, "f[0-9][0-9][0-9][0-9].png")))
    if not frames:
        print("no frames found", file=sys.stderr)
        return 1
    w, h = Image.open(frames[0]).size
    fps = args.fps
    hold = int(args.final * fps)
    total = len(frames) + hold
    cmd = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{w}x{h}",
           "-r", str(fps), "-i", "-", "-c:v", "libx264", "-preset", "slow", "-crf", str(args.crf),
           "-pix_fmt", "yuv420p", "-movflags", "+faststart", args.salida]
    proc = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    assert proc.stdin is not None
    for k in range(total):
        img = Image.open(frames[min(k, len(frames) - 1)]).convert("RGB")
        # Title: in over 0.5 s from 0.3 s, out over 0.8 s from 3.5 s.
        title = min(ramp(k, int(0.3 * fps), int(0.5 * fps)), 1.0 - ramp(k, int(3.5 * fps), int(0.8 * fps)))
        img = draw_title(img, title)
        img = draw_note(img, ramp(k, len(frames) - int(0.5 * fps), int(0.8 * fps)))
        if k >= total - int(0.6 * fps):  # fade to black at the very end
            fade = 1.0 - ramp(k, total - int(0.6 * fps), int(0.6 * fps) - 1)
            img = Image.blend(Image.new("RGB", img.size), img, fade)
        proc.stdin.write(img.tobytes())
    proc.stdin.close()
    return proc.wait()


if __name__ == "__main__":
    sys.exit(main())
