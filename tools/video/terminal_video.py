#!/usr/bin/env python3
"""Turn a played galsim_texto script into a video of the terminal.

INTERNAL TOOL of the studio (Uxía, 28-12-2026): it is not part of the game and
nothing in the game depends on it. It only needs the standard library, Pillow
(PIL) and the `ffmpeg` program, which are in the cloud environment.

How it works:
  1. It plays the script (`galsim_texto --guion <script>`) once, exactly as a
     player would, with stdin closed and a timeout.
  2. It cuts the output by the echo of each command («> orden»).
  3. The comment lines that start with «#@» in the script say which outputs go
     into the video, with which caption, what to highlight and how long. The
     game ignores them (every line that starts with «#» is a comment).
  4. It paints each screen with PIL (1280 x 720, dark background, monospaced
     font) and joins the frames into an MP4 with ffmpeg.

Annotations (all in the script, one per line):
  #@ opciones: --seed 42 ...      options for galsim_texto
  #@ titulo: line | line | ...    the opening card
  #@ escena N: title              the title of scene N (a card before its screens)
  #@ cierre: line | line | ...    the closing card
  #@ variante: <command>          a second run without that exact command line
  #@ pantalla N: caption          the NEXT command's output is a screen of scene N
  then, before that command, options of that screen:
  #@ juntar: K          the screen shows this command and the K-1 that follow
  #@ desde: REGEX       start at the first line that matches (the command stays)
  #@ hasta: REGEX       stop at the first line that matches (inclusive)
  #@ solo: REGEX        keep only the lines that match (and the «== date ==» line)
  #@ quitar: REGEX      drop the lines that match (the screen says how many)
  #@ resaltar: REGEX    highlight the lines that match
  #@ nota: text         a second caption at the bottom (what to look at, what failed)
  #@ segundos: S        how long the full screen stays (default 4.5)
  #@ lamina             this screen goes into the contact sheet
  #@ en-variante        take this output from the variant run

Several «pantalla» blocks may come before the same command: each one is a
screen. Screens are ordered by scene and, inside a scene, by their place in
the script, so the result of an action can be shown next to it even if it
happened months later in the game.

Usage:
  python3 tools/video/terminal_video.py sim/tests/guiones/video_texto.txt \
      --exe build/uxia-video/sim/galsim_texto --salida docs/capturas/video
  python3 tools/video/terminal_video.py <script> --texto   # the screens as text, no video
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import textwrap
from dataclasses import dataclass, field

W, H = 1280, 720
TOP = 58          # caption bar
BOTTOM_NOTE = 44  # note bar
MARGIN = 22
FONT_SIZE = 15
LINE_H = 19

FONT_DIRS = ["/usr/share/fonts/truetype/jetbrains-mono", "/usr/share/fonts/truetype/dejavu"]
MONO = ["JetBrainsMono-Regular.ttf", "DejaVuSansMono.ttf"]
MONO_BOLD = ["JetBrainsMono-Bold.ttf", "DejaVuSansMono-Bold.ttf"]
SANS_BOLD = ["DejaVuSans-Bold.ttf"]
SANS = ["DejaVuSans.ttf"]

BG = (14, 18, 23)
FG = (201, 209, 217)
DIM = (125, 133, 144)
CMD = (126, 231, 135)
HEAD = (121, 192, 255)
HI_BG = (70, 58, 12)
HI_FG = (255, 220, 110)
BAR_BG = (31, 42, 54)
BAR_FG = (255, 255, 255)
TAG_FG = (150, 190, 230)
NOTE_BG = (48, 36, 20)
NOTE_FG = (255, 200, 140)


@dataclass
class Screen:
    scene: int
    caption: str
    command_index: int            # index in the command list
    order: int                    # place in the script
    join: int = 1
    since: str | None = None
    until: str | None = None
    only: str | None = None
    drop: str | None = None
    highlight: str | None = None
    note: str | None = None
    seconds: float = 4.5
    sheet: bool = False
    variant: bool = False


@dataclass
class Script:
    options: list[str] = field(default_factory=list)
    title: list[str] = field(default_factory=list)
    closing: list[str] = field(default_factory=list)
    scenes: dict[int, str] = field(default_factory=dict)
    commands: list[str] = field(default_factory=list)
    screens: list[Screen] = field(default_factory=list)
    variant_drop: str | None = None


def parse_script(path: str) -> Script:
    s = Script()
    pending: list[Screen] = []
    order = 0
    with open(path, encoding="utf-8") as f:
        for raw in f:
            line = raw.rstrip("\n")
            stripped = line.strip()
            if stripped.startswith("#@"):
                body = stripped[2:].strip()
                key, _, value = body.partition(":")
                key, value = key.strip(), value.strip()
                if key == "opciones":
                    s.options = value.split()
                elif key == "titulo":
                    s.title = [p.strip() for p in value.split("|")]
                elif key == "cierre":
                    s.closing += [p.strip() for p in value.split("|")]
                elif key == "variante":
                    s.variant_drop = value
                elif key.startswith("escena"):
                    s.scenes[int(key.split()[1])] = value
                elif key.startswith("pantalla"):
                    order += 1
                    pending.append(Screen(scene=int(key.split()[1]), caption=value, command_index=-1, order=order))
                elif key == "lamina":
                    pending[-1].sheet = True
                elif key == "en-variante":
                    pending[-1].variant = True
                elif pending:
                    scr = pending[-1]
                    if key == "juntar":
                        scr.join = int(value)
                    elif key == "desde":
                        scr.since = value
                    elif key == "hasta":
                        scr.until = value
                    elif key == "solo":
                        scr.only = value
                    elif key == "quitar":
                        scr.drop = value
                    elif key == "resaltar":
                        scr.highlight = value
                    elif key == "nota":
                        scr.note = value
                    elif key == "segundos":
                        scr.seconds = float(value)
                    else:
                        raise SystemExit(f"{path}: anotación desconocida: {stripped}")
                else:
                    raise SystemExit(f"{path}: anotación fuera de una pantalla: {stripped}")
                continue
            if not stripped or stripped.startswith("#"):
                continue
            s.commands.append(stripped)
            for scr in pending:
                scr.command_index = len(s.commands) - 1
                s.screens.append(scr)
            pending = []
    if pending:
        raise SystemExit(f"{path}: hay pantallas sin orden detrás")
    return s


def run_game(exe: str, script: Script, commands: list[str], timeout: int) -> list[list[str]]:
    """Plays the commands and returns, for each one, the lines it printed."""
    with tempfile.TemporaryDirectory(prefix="video_texto_") as tmp:
        guion = os.path.join(tmp, "guion.txt")
        with open(guion, "w", encoding="utf-8") as f:
            f.write("\n".join(commands) + "\n")
        res = subprocess.run([os.path.abspath(exe), *script.options, "--guion", guion],
                             stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             cwd=tmp, timeout=timeout)
    lines = res.stdout.decode("utf-8", errors="replace").splitlines()
    chunks: list[list[str]] = []
    pos = 0
    starts = []
    for cmd in commands:
        echo = "> " + cmd
        while pos < len(lines) and lines[pos].rstrip() != echo:
            pos += 1
        if pos >= len(lines):
            raise SystemExit(f"no encuentro el eco de «{cmd}» en la salida del juego")
        starts.append(pos)
        pos += 1
    for i, st in enumerate(starts):
        end = starts[i + 1] if i + 1 < len(starts) else len(lines)
        chunk = lines[st:end]
        while chunk and not chunk[-1].strip():
            chunk.pop()
        chunks.append(chunk)
    return chunks


def select_lines(scr: Screen, chunks: list[list[str]]) -> list[list[str]]:
    """The lines of each command of a screen, after its window and filters."""
    parts = [list(chunks[scr.command_index + k]) for k in range(scr.join)]
    flat = [(k, ln) for k, part in enumerate(parts) for ln in part]
    body = flat
    if scr.since:
        rx = re.compile(scr.since)
        idx = next((i for i, (_, ln) in enumerate(flat) if rx.search(ln)), None)
        if idx is None:
            raise SystemExit(f"«desde: {scr.since}» no aparece en la pantalla «{scr.caption}»")
        keep_echo = [(k, ln) for k, ln in flat[:idx] if ln.startswith("> ") and ln[2:].strip() in _CMDS]
        body = keep_echo + flat[idx:]
    if scr.until:
        rx = re.compile(scr.until)
        start = 1 if body and body[0][1].startswith("> ") else 0  # never stop on the echo
        idx = next((i for i, (_, ln) in enumerate(body) if i >= start and rx.search(ln)), None)
        if idx is None:
            raise SystemExit(f"«hasta: {scr.until}» no aparece en la pantalla «{scr.caption}»")
        body = body[:idx + 1]
    if scr.only:
        rx = re.compile(scr.only)
        before = len([1 for _, ln in body if ln.strip()])
        body = [(k, ln) for k, ln in body if rx.search(ln) or ln.startswith("== ")
                or (ln.startswith("> ") and ln[2:].strip() in _CMDS)]
        hidden = before - len(body)
        if hidden > 0:
            body.append((scr.join - 1, f"[vídeo: solo lo de esta escena; el resto de la pantalla ({hidden} líneas), fuera]"))
    if scr.drop:
        rx = re.compile(scr.drop)
        kept = []
        dropped = 0
        place = -1
        for k, ln in body:
            if rx.search(ln):
                dropped += 1
                if place < 0:
                    place = len(kept)
                continue
            kept.append((k, ln))
        if dropped:
            # The screen says what it hides, where it was.
            kept.insert(place, (kept[place - 1][0] if place > 0 else 0,
                                f"[vídeo: quito {dropped} {'línea' if dropped == 1 else 'líneas'} de otras escenas]"))
        body = kept
    out = [[] for _ in range(scr.join)]
    for k, ln in body:
        # The menu line of Una vida («> seguir · hacer …») only once, at the end of the screen.
        if k < scr.join - 1 and ln.startswith("> ") and ln[2:].strip() not in _CMDS:
            continue
        out[k].append(ln)
    return out


_CMDS: set[str] = set()


# ---------------------------------------------------------------- painting

def find_font(names: list[str], size: int):
    from PIL import ImageFont
    for d in FONT_DIRS:
        for n in names:
            p = os.path.join(d, n)
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
    return ImageFont.load_default()


class Painter:
    def __init__(self) -> None:
        self.set_size(FONT_SIZE)
        self.caps = {size: find_font(SANS_BOLD, size) for size in (23, 21, 19, 17)}
        self.cap = self.caps[23]
        self.tag = find_font(SANS, 15)
        self.note = find_font(SANS, 17)
        self.big = find_font(SANS_BOLD, 38)
        self.mid = find_font(SANS, 24)

    def set_size(self, size: int) -> None:
        """The monospaced font of the body; wide tables and long screens use a smaller one."""
        self.size = size
        self.line_h = round(size * LINE_H / FONT_SIZE)
        self.mono = find_font(MONO, size)
        self.mono_bold = find_font(MONO_BOLD, size)
        self.char_w = self.mono.getlength("M")
        self.cols = int((W - 2 * MARGIN) // self.char_w)

    def fit(self, lines: list[str], note: bool) -> None:
        """The biggest size (18 to 10) at which the screen fits without wrapping tables or cutting:
        short screens read big, wide tables small."""
        bottom = H - (BOTTOM_NOTE if note else 8)
        for size in (18, 17, 16, FONT_SIZE, 14, 13, 12, 11, 10):
            self.set_size(size)
            rows = sum(len(self.wrap(ln)) for ln in lines)
            widest = max((len(ln) for ln in lines), default=0)
            table = any(ln.startswith(" n.º") for ln in lines)
            if rows <= int((bottom - TOP - 12) // self.line_h) and (not table or widest <= self.cols):
                return

    def wrap(self, line: str) -> list[str]:
        if len(line) <= self.cols:
            return [line]
        indent = len(line) - len(line.lstrip(" "))
        sub = " " * min(indent + 4, 24)
        return textwrap.wrap(line, width=self.cols, subsequent_indent=sub, break_long_words=True,
                             drop_whitespace=True, replace_whitespace=False) or [line]

    def classify(self, line: str, hi: re.Pattern | None) -> str:
        if line.startswith("> ") and line[2:].strip() in _CMDS:
            return "cmd"
        if hi is not None and hi.search(line):
            return "hi"
        if line.startswith("[vídeo:") or line.startswith("> ") or line.startswith("«1», «2»"):
            return "dim"
        s = line.strip()
        if line.startswith("== ") or line.startswith("— ") or (len(s) > 6 and s.split("·")[0].strip().isupper()):
            return "head"
        return "text"

    def screen(self, caption: str, tag: str, lines: list[str], hi: str | None, note: str | None):
        from PIL import Image, ImageDraw
        img = Image.new("RGB", (W, H), BG)
        d = ImageDraw.Draw(img)
        d.rectangle([0, 0, W, TOP], fill=BAR_BG)
        tw = d.textlength(tag, font=self.tag)
        d.text((W - MARGIN - tw, 20), tag, font=self.tag, fill=TAG_FG)
        room = W - 2 * MARGIN - tw - 20
        self.fit(lines, bool(note))
        self.cap = next((f for f in self.caps.values() if d.textlength(caption, font=f) <= room), self.caps[17])
        cap = caption
        while d.textlength(cap, font=self.cap) > room and len(cap) > 10:
            cap = cap[:-2]
        if cap != caption:
            cap = cap.rstrip() + "…"
        d.text((MARGIN, 15), cap, font=self.cap, fill=BAR_FG)
        rx = re.compile(hi) if hi else None
        rows: list[tuple[str, str]] = []
        for ln in lines:
            kind = self.classify(ln, rx)
            for piece in self.wrap(ln):
                rows.append((kind, piece))
        bottom = H - (BOTTOM_NOTE if note else 8)
        max_rows = int((bottom - TOP - 12) // self.line_h)
        if len(rows) > max_rows:
            cut = len(rows) - (max_rows - 1)
            rows = rows[:max_rows - 1] + [("dim", f"[vídeo: {cut} líneas más, que no caben]")]
        y = TOP + 10
        for kind, piece in rows:
            if kind == "hi":
                d.rectangle([MARGIN - 6, y - 1, W - MARGIN + 6, y + self.line_h - 2], fill=HI_BG)
            font = self.mono_bold if kind in ("cmd", "hi", "head") else self.mono
            colour = {"cmd": CMD, "hi": HI_FG, "dim": DIM, "head": HEAD}.get(kind, FG)
            d.text((MARGIN, y), piece, font=font, fill=colour)
            y += self.line_h
        if note:
            d.rectangle([0, H - BOTTOM_NOTE, W, H], fill=NOTE_BG)
            nt = note
            while d.textlength(nt, font=self.note) > W - 2 * MARGIN and len(nt) > 10:
                nt = nt[:-2]
            if nt != note:
                nt = nt.rstrip() + "…"
            d.text((MARGIN, H - BOTTOM_NOTE + 11), nt, font=self.note, fill=NOTE_FG)
        return img

    def card(self, big: str, lines: list[str]):
        from PIL import Image, ImageDraw
        img = Image.new("RGB", (W, H), BAR_BG)
        d = ImageDraw.Draw(img)
        total = 60 + len(lines) * 40
        y = (H - total) // 2
        bw = d.textlength(big, font=self.big)
        d.text(((W - bw) / 2, y), big, font=self.big, fill=BAR_FG)
        y += 72
        for ln in lines:
            for piece in textwrap.wrap(ln, 80) or [""]:
                lw = d.textlength(piece, font=self.mid)
                d.text(((W - lw) / 2, y), piece, font=self.mid, fill=TAG_FG)
                y += 36
        return img


# ---------------------------------------------------------------- main

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("guion")
    ap.add_argument("--exe", default="build/debug/sim/galsim_texto")
    ap.add_argument("--salida", default="docs/capturas/video")
    ap.add_argument("--nombre", default="video_texto")
    ap.add_argument("--texto", action="store_true", help="solo las pantallas en texto, sin vídeo")
    ap.add_argument("--timeout", type=int, default=600)
    args = ap.parse_args()

    script = parse_script(args.guion)
    _CMDS.update(script.commands)
    chunks = run_game(args.exe, script, script.commands, args.timeout)
    variant_chunks = None
    if any(s.variant for s in script.screens):
        if not script.variant_drop:
            raise SystemExit("hay pantallas «en-variante» sin «#@ variante:»")
        # The variant drops one command: map indices so screens point to the same command.
        keep = [i for i, c in enumerate(script.commands) if c != script.variant_drop]
        vchunks = run_game(args.exe, script, [script.commands[i] for i in keep], args.timeout)
        variant_chunks = [[] for _ in script.commands]
        for j, i in enumerate(keep):
            variant_chunks[i] = vchunks[j]

    screens = sorted(script.screens, key=lambda s: (s.scene, s.order))
    n_scenes = len(script.scenes)
    rendered: list[tuple[str, object]] = []  # (kind, data)

    if args.texto:
        for scr in screens:
            parts = select_lines(scr, variant_chunks if scr.variant else chunks)
            print(f"\n######## escena {scr.scene} · {scr.caption}  ({scr.seconds:g} s)")
            if scr.note:
                print(f"######## nota: {scr.note}")
            for part in parts:
                for ln in part:
                    mark = ">>" if scr.highlight and re.search(scr.highlight, ln) else "  "
                    print(mark, ln)
        return 0

    from PIL import Image  # noqa: F401  (fails early if PIL is missing)
    if shutil.which("ffmpeg") is None:
        raise SystemExit("falta ffmpeg")
    painter = Painter()
    os.makedirs(args.salida, exist_ok=True)
    frames: list[tuple[object, float]] = []
    sheet: list[object] = []
    if script.title:
        frames.append((painter.card(script.title[0], script.title[1:]), 5.0))
    last_scene = None
    for scr in screens:
        if scr.scene != last_scene:
            last_scene = scr.scene
            frames.append((painter.card(f"Escena {scr.scene}", [script.scenes.get(scr.scene, "")]), 2.0))
        tag = f"escena {scr.scene}/{n_scenes}"
        parts = select_lines(scr, variant_chunks if scr.variant else chunks)
        # First the commands typed (a short beat), then the outputs one by one.
        shown: list[str] = []
        for k, part in enumerate(parts):
            echo = [ln for ln in part[:1] if ln.startswith("> ")]
            if echo:
                frames.append((painter.screen(scr.caption, tag, shown + echo, None, scr.note), 0.7))
            shown = shown + part
            last = k == len(parts) - 1
            img = painter.screen(scr.caption, tag, shown, scr.highlight, scr.note)
            frames.append((img, scr.seconds if last else 1.8))
        if scr.sheet:
            sheet.append(frames[-1][0])
    if script.closing:
        frames.append((painter.card(script.closing[0], script.closing[1:]), 8.0))

    total = sum(t for _, t in frames)
    with tempfile.TemporaryDirectory(prefix="video_frames_") as tmp:
        listing = []
        for i, (img, secs) in enumerate(frames):
            p = os.path.join(tmp, f"f{i:04d}.png")
            img.save(p)
            listing.append(f"file '{p}'\nduration {secs:.3f}\n")
        listing.append(f"file '{os.path.join(tmp, f'f{len(frames) - 1:04d}.png')}'\n")
        lst = os.path.join(tmp, "lista.txt")
        with open(lst, "w") as f:
            f.writelines(listing)
        mp4 = os.path.join(args.salida, args.nombre + ".mp4")
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0",
                        "-i", lst, "-vf", "fps=25,format=yuv420p", "-c:v", "libx264", "-preset", "slow",
                        "-tune", "stillimage", "-crf", "22", "-movflags", "+faststart", mp4], check=True)
    if sheet:
        from PIL import Image
        thumbs = sheet[:6]
        tw, th = W // 2, H // 2
        rows = (len(thumbs) + 1) // 2
        lam = Image.new("RGB", (tw * 2 + 12, rows * th + (rows + 1) * 6), (0, 0, 0))
        for i, img in enumerate(thumbs):
            t = img.resize((tw, th), Image.LANCZOS)
            lam.paste(t, (4 + (i % 2) * (tw + 4), 6 + (i // 2) * (th + 6)))
        lam.save(os.path.join(args.salida, args.nombre + "_lamina.jpg"), quality=88)
    size = os.path.getsize(mp4) / 1e6
    print(f"{mp4}: {len(frames)} pantallas, {total:.0f} s, {size:.1f} MB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
