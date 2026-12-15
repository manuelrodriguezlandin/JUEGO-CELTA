#!/usr/bin/env python3
"""Animated chronicle of a founding run: the real output of galsim over a render.

Runs (or reads) a `galsim --alto N --grupo M --exportar` JSON and writes an MP4
in which the years pass over a still render of Castrolandín: the population of
the two castros, a chart of both over time and a feed with every birth, death,
union and move in Castrolandín, with the names and ages of the people involved.

Nothing in the feed is invented: each line is an event of the core's event log.
The picture behind it is a still render (tools/render/build.py); the core does
not yet simulate where people are or what they do during the day (H1.5).

Needs Pillow and ffmpeg (ADR 0013: render tools may use third-party tools).

Usage:
    python3 tools/render/cronica.py --fondo castrolandin-aerial.png --salida cronica.mp4
    python3 tools/render/cronica.py --json sim.json --fondo bg.png --salida out.mp4 --seg-anio 2.0
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
from informe_fundacion import (FEMALE, KIND_BIRTH, KIND_DEATH, KIND_MOVE, KIND_UNION,  # noqa: E402
                               REASON_FOLLOWS, REASON_FOUNDING, REASON_UNION, load_export)
from informe_simulacion import ROOT, find_galsim  # noqa: E402

W, H = 1920, 1080
CASTRO, ALTO = 2, 1
SERIF_B = "/usr/share/fonts/truetype/crosextra/Caladea-Bold.ttf"
SERIF_I = "/usr/share/fonts/truetype/crosextra/Caladea-Italic.ttf"
SANS = "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
SANS_M = "/usr/share/fonts/opentype/inter/Inter-Medium.otf"
SANS_SB = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"

INK = (246, 241, 230)
INK_2 = (200, 193, 178)
INK_3 = (150, 144, 132)
C_CASTRO = (236, 168, 72)
C_ALTO = (125, 178, 228)
PANEL = (18, 16, 13)

MONTHS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
SEASON = ["invierno", "invierno", "primavera", "primavera", "primavera", "verano",
          "verano", "verano", "otoño", "otoño", "otoño", "invierno"]


def font(path: str, size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(path, size)


def month_of(day_of_year: int) -> int:
    for m, n in enumerate(MONTHS):
        if day_of_year < n:
            return m
        day_of_year -= n
    return 11


class Chronicle:
    def __init__(self, run):
        self.run = run
        self.by_id = {p.id: p for p in run.people}
        self.by_name = {}
        for p in run.people:
            if p.name:
                self.by_name.setdefault(p.name, []).append(p)

    def filiation(self, pid: int, day: int) -> str:
        """'el de Reburrus' when a namesake lives in the same castro that day (the father's name, or
        the mother's), as the inscriptions of the Northwest do (ADR 0015 §1); '' otherwise."""
        p = self.by_id.get(pid)
        if p is None or not p.name:
            return ""
        home = p.home_on(day)
        if not any(q.id != pid and q.birth <= day and (q.death is None or q.death >= day)
                   and q.home_on(day) == home for q in self.by_name[p.name]):
            return ""
        for parent_id in (p.father, p.mother):
            parent = self.by_id.get(parent_id)
            if parent is not None and parent.name and parent.name != p.name:
                return f"{'la' if p.sex == FEMALE else 'el'} de {parent.name}"
        return ""

    def name(self, pid: int, day: int, age: bool = False, close: bool = False) -> str:
        """Name, optional age in brackets and, for namesakes, the filiation between commas
        ('Camalus (26), el de Aetura,'); `close` adds the closing comma when the sentence goes on."""
        p = self.by_id.get(pid)
        if p is None:
            return "?"
        text = p.name or f"n.º {pid}"
        if age:
            text += f" ({self.age(pid, day)})"
        fil = self.filiation(pid, day)
        if fil:
            text += f", {fil}" + ("," if close else "")
        return text

    def year_bce(self, day: int) -> int:
        return 1 - (self.run.start_year + day // self.run.year_days)

    def when(self, day: int) -> str:
        doy = day % self.run.year_days
        return f"{SEASON[month_of(doy)]} del {self.year_bce(day)} a. C."

    def age(self, pid: int, day: int) -> int:
        return self.run.age_on(self.by_id[pid], day)

    def events(self, raw):
        """Feed lines for Castrolandín and population deltas for both castros."""
        feed, deltas = [], []
        start = self.run.start_day
        for day, kind, subj, obj, value in raw:
            if day <= start:
                continue
            if kind == KIND_BIRTH:
                home = self.by_id[subj].home_on(day)
                deltas.append((day, home, +1))
                if home == CASTRO:
                    child = self.by_id[subj]
                    who = "hija" if child.sex == FEMALE else "hijo"
                    # Ages after the parents' names: names repeat across families.
                    parents = self.name(obj, day, age=True, close=bool(value))
                    if value:
                        parents += f" y {self.name(value, day, age=True)}"
                    feed.append((day, "birth", f"Nace {self.by_id[subj].name or self.name(subj, day)}, {who} de {parents}"))
            elif kind == KIND_DEATH:
                p = self.by_id[subj]
                home = p.home_on(day)
                deltas.append((day, home, -1))
                if home == CASTRO:
                    a = self.age(subj, day)
                    if value == 2:
                        text = f"Muere {self.name(subj, day)}, a los {a} años, en el parto"
                    elif a == 0:
                        text = f"Muere {self.name(subj, day)}, de pocos meses"
                    elif a == 1:
                        text = f"Muere {self.name(subj, day)}, de 1 año"
                    elif a < 15:
                        text = f"Muere {self.name(subj, day)}, de {a} años"
                    else:
                        text = f"Muere {self.name(subj, day)}, a los {a} años"
                    feed.append((day, "death", text))
            elif kind == KIND_UNION:
                if value == CASTRO:
                    feed.append((day, "union", f"{self.name(subj, day, age=True, close=True)} y "
                                               f"{self.name(obj, day, age=True, close=True)} forman pareja"))
            elif kind == KIND_MOVE:
                origin, reason = value & 0xFFFFFFFF, value >> 32
                deltas.append((day, origin, -1))
                deltas.append((day, obj, +1))
                if reason == REASON_FOUNDING:
                    continue
                if obj == CASTRO or origin == CASTRO:
                    dest = self.run.settlements.get(obj, "?")
                    src = self.run.settlements.get(origin, "?")
                    if reason == REASON_UNION and obj == CASTRO:
                        text = f"{self.name(subj, day, close=True)} llega de {src} para vivir con su pareja"
                    elif reason == REASON_UNION:
                        text = f"{self.name(subj, day, close=True)} se va a vivir a {dest} con su pareja"
                    elif reason == REASON_FOLLOWS:
                        a = self.age(subj, day)
                        years = "de meses" if a == 0 else ("de 1 año" if a == 1 else f"de {a} años")
                        text = f"{self.name(subj, day)}, {years}, se muda con su familia a {dest}"
                    else:
                        text = f"{self.name(subj, day, close=True)} se muda a {dest}"
                    feed.append((day, "move", text))
        return feed, deltas


def gradient_overlay() -> Image.Image:
    """Darkens the left-bottom (feed) and right (panel) areas so text reads on any render."""
    ov = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    px = ov.load()
    for y in range(H):
        for x in range(0, W, 1):
            a = 0.0
            fy = max(0.0, (y - 560) / 520)          # bottom band
            a = max(a, min(1.0, fy * 1.25) * 0.82)
            ft = max(0.0, (260 - y) / 260)          # top band for the year
            a = max(a, ft * 0.55 * max(0.0, 1 - x / 1400))
            px[x, y] = (8, 7, 5, int(255 * a))
    return ov


def rounded_panel(size, radius=18, alpha=200) -> Image.Image:
    p = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(p)
    d.rounded_rectangle([0, 0, size[0] - 1, size[1] - 1], radius, fill=(*PANEL, alpha),
                        outline=(255, 255, 255, 28), width=1)
    return p


def icon(d: ImageDraw.ImageDraw, kind: str, x: int, y: int, alpha: int):
    r = 7
    if kind == "birth":
        d.ellipse([x - r, y - r, x + r, y + r], fill=(150, 205, 120, alpha))
    elif kind == "death":
        d.ellipse([x - r, y - r, x + r, y + r], outline=(*INK_3, alpha), width=2)
    elif kind == "union":
        d.ellipse([x - r - 4, y - r, x + r - 4, y + r], outline=(*C_CASTRO, alpha), width=2)
        d.ellipse([x - r + 4, y - r, x + r + 4, y + r], outline=(*C_CASTRO, alpha), width=2)
    else:
        d.polygon([(x - 7, y - 7), (x + 8, y), (x - 7, y + 7)], fill=(*C_ALTO, alpha))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--json", help="export of a founding run (otherwise galsim is run)")
    ap.add_argument("--semilla", type=int, default=42)
    ap.add_argument("--anios", type=int, default=50)
    ap.add_argument("--fondo", required=True, help="still render behind the chronicle")
    ap.add_argument("--salida", required=True)
    ap.add_argument("--seg-anio", type=float, default=2.0, help="seconds of video per simulated year")
    ap.add_argument("--fps", type=int, default=30)
    ap.add_argument("--crf", type=int, default=23, help="x264 quality (lower is better and bigger)")
    ap.add_argument("--limite", type=int, default=0, help="render only N frames (tests)")
    ap.add_argument("--fotogramas", default="", help="comma-separated seconds: save those frames as PNG and stop")
    args = ap.parse_args()
    CAPTION = "Imagen: el castro hacia el 50 a. C. (reconstrucción)"

    if args.json:
        path = Path(args.json)
    else:
        tmp = Path(tempfile.mkdtemp())
        path = tmp / "sim.json"
        galsim = find_galsim(None)
        subprocess.run([str(galsim), "--seed", str(args.semilla), "--start-bce", "300", "--years", str(args.anios),
                        "--alto", "70", "--grupo", "28", "--exportar", str(path)], check=True,
                       stdout=subprocess.DEVNULL)
    import json
    raw = json.loads(path.read_text(encoding="utf-8"))["sucesos"]
    run = load_export(path)
    ch = Chronicle(run)
    feed, deltas = ch.events(raw)
    start, end = run.start_day, run.days
    pop0 = {h: len(run.living_in(h, start)) for h in (ALTO, CASTRO)}
    founders = sorted((p for p in run.living_in(CASTRO, start)), key=lambda p: -run.age_on(p, start))

    # Daily population series (for the chart and the counters).
    days = end - start
    series = {h: [0] * (days + 1) for h in (ALTO, CASTRO)}
    di = 0
    deltas.sort()
    cur = dict(pop0)
    for k in range(days + 1):
        day = start + k
        while di < len(deltas) and deltas[di][0] <= day:
            _, h, dv = deltas[di]
            if h in cur:
                cur[h] += dv
            di += 1
        for h in (ALTO, CASTRO):
            series[h][k] = cur[h]
    counts = {"birth": [], "death": [], "union": [], "move": []}
    for day, kind, _ in feed:
        counts[kind].append(day)

    bg = Image.open(args.fondo).convert("RGB").resize((W, H), Image.LANCZOS)
    shade = gradient_overlay()
    f_title = font(SERIF_B, 104)
    f_small_caps = font(SANS_SB, 22)
    f_sub = font(SERIF_I, 34)
    f_feed = font(SANS_M, 28)
    f_feed_when = font(SANS, 20)
    f_panel_h = font(SANS_SB, 20)
    f_big = font(SERIF_B, 64)
    f_label = font(SANS, 22)
    f_axis = font(SANS, 17)
    f_intro = font(SERIF_B, 76)
    f_intro2 = font(SERIF_I, 40)
    f_names = font(SANS, 24)
    f_caption = font(SANS_M, 24)

    fps = args.fps
    intro_s, outro_s = 9.0, 11.0
    main_s = args.anios * args.seg_anio
    total = int((intro_s + main_s + outro_s) * fps)
    if args.limite:
        total = min(total, args.limite)
    ymax = max(max(series[ALTO]), max(series[CASTRO]))
    ymax = int((ymax // 20 + 1) * 20)

    stills = [float(v) for v in args.fotogramas.split(",") if v.strip()]
    ff = None if stills else subprocess.Popen(["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                           "-s", f"{W}x{H}", "-r", str(fps), "-i", "-", "-c:v", "libx264", "-preset", "medium",
                           "-crf", str(args.crf), "-pix_fmt", "yuv420p", "-movflags", "+faststart", args.salida],
                          stdin=subprocess.PIPE)

    panel_box = (1428, 60, 1868, 760)
    panel = rounded_panel((panel_box[2] - panel_box[0], panel_box[3] - panel_box[1]))
    feed_box = (40, 640, 940, 1044)
    feed_panel = rounded_panel((feed_box[2] - feed_box[0], feed_box[3] - feed_box[1]), alpha=150)

    def background(t_total: float) -> Image.Image:
        z = 1.0 + 0.10 * t_total
        cw, chh = W / z, H / z
        cx = W * (0.5 - 0.04 * t_total)
        cy = H * (0.5 - 0.02 * t_total)
        box = (cx - cw / 2, cy - chh / 2, cx + cw / 2, cy + chh / 2)
        return bg.resize((W, H), Image.BICUBIC, box=box).convert("RGBA")

    def draw_main(img: Image.Image, day: int, fade: float = 1.0):
        k = day - start
        layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(layer)
        a = int(255 * fade)
        # year block
        d.text((64, 52), "CASTROLANDÍN", font=f_small_caps, fill=(*INK_2, a))
        d.text((60, 76), f"{ch.year_bce(day)} a. C.", font=f_title, fill=(*INK, a))
        years_in = k // run.year_days
        sub = f"{SEASON[month_of(day % run.year_days)].capitalize()}, año {years_in + 1} de la fundación"
        d.text((64, 196), sub, font=f_sub, fill=(*INK_2, a))
        # panel
        img.alpha_composite(panel.point(lambda v: int(v * fade)) if fade < 1 else panel, panel_box[:2])
        x0, y0 = panel_box[0] + 28, panel_box[1] + 26
        d.text((x0, y0), "POBLACIÓN", font=f_panel_h, fill=(*INK_3, a))
        for i, (h, col, label) in enumerate(((CASTRO, C_CASTRO, "Castrolandín"), (ALTO, C_ALTO, "Alto do Castro"))):
            yy = y0 + 40 + i * 92
            d.text((x0, yy), str(series[h][k]), font=f_big, fill=(*INK, a))
            d.ellipse([x0 + 150, yy + 30, x0 + 164, yy + 44], fill=(*col, a))
            d.text((x0 + 176, yy + 24), label, font=f_label, fill=(*INK_2, a))
        # chart
        cx0, cy0, cx1, cy1 = x0 + 34, y0 + 250, panel_box[2] - 30, y0 + 470
        for v in range(0, ymax + 1, 20):
            yy = cy1 - (cy1 - cy0) * v / ymax
            d.line([cx0, yy, cx1, yy], fill=(255, 255, 255, int(22 * fade)), width=1)
            d.text((cx0 - 8, yy), str(v), font=f_axis, fill=(*INK_3, a), anchor="rm")
        for yr in range(0, args.anios + 1, 10):
            xx = cx0 + (cx1 - cx0) * yr / args.anios
            d.text((xx, cy1 + 12), f"{300 - yr}", font=f_axis, fill=(*INK_3, a), anchor="mt")
        d.text((cx1, cy1 + 36), "años a. C.", font=f_axis, fill=(*INK_3, a), anchor="rt")
        step = max(1, days // 400)
        for h, col in ((ALTO, C_ALTO), (CASTRO, C_CASTRO)):
            pts = [(cx0 + (cx1 - cx0) * kk / days, cy1 - (cy1 - cy0) * series[h][kk] / ymax)
                   for kk in range(0, k + 1, step)]
            pts.append((cx0 + (cx1 - cx0) * k / days, cy1 - (cy1 - cy0) * series[h][k] / ymax))
            if len(pts) > 1:
                d.line(pts, fill=(*col, a), width=3, joint="curve")
            ex, ey = pts[-1]
            d.ellipse([ex - 5, ey - 5, ex + 5, ey + 5], fill=(*col, a))
        # counters for Castrolandín
        yy = cy1 + 74
        d.text((x0, yy), "EN CASTROLANDÍN DESDE LA FUNDACIÓN", font=f_panel_h, fill=(*INK_3, a))
        labels = (("birth", "nacimientos"), ("death", "muertes"), ("union", "parejas"), ("move", "mudanzas"))
        for i, (kind, label) in enumerate(labels):
            n = sum(1 for dd in counts[kind] if dd <= day)
            xx = x0 + (i % 2) * 200
            y2 = yy + 38 + (i // 2) * 44
            icon(d, kind, xx + 8, y2 + 14, a)
            d.text((xx + 28, y2), f"{n} {label}", font=f_label, fill=(*INK, a))
        # feed: the last events, newest at the bottom
        img.alpha_composite(feed_panel.point(lambda v: int(v * fade)) if fade < 1 else feed_panel, feed_box[:2])
        recent = [e for e in feed if e[0] <= day][-6:]
        base_y = H - 74
        for i, (eday, kind, text) in enumerate(reversed(recent)):
            age_days = day - eday
            appear = min(1.0, age_days / 25.0 + 0.15)
            alpha = int(a * appear * max(0.25, 1.0 - i * 0.13))
            yy = base_y - i * 62
            icon(d, kind, 78, yy - 12, alpha)
            d.text((102, yy - 30), text, font=f_feed, fill=(*INK, alpha))
            d.text((102, yy + 6), ch.when(eday), font=f_feed_when, fill=(*INK_3, alpha))
        img.alpha_composite(layer)

    frames = [min(total - 1, int(v * fps)) for v in stills] if stills else range(total)
    for fi in frames:
        t = fi / fps
        t_total = fi / max(1, total - 1)
        img = background(t_total)
        img.alpha_composite(shade)
        if t < intro_s:
            # Intro: fade in, the departure and the founders by name.
            dark = Image.new("RGBA", (W, H), (0, 0, 0, int(255 * max(0.0, 1 - t / 1.5) * 0.9 + 255 * 0.35)))
            img.alpha_composite(dark)
            layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
            d = ImageDraw.Draw(layer)
            fa = min(1.0, max(0.0, (t - 0.6) / 1.0)) * min(1.0, max(0.0, (intro_s - t) / 0.8))
            a = int(255 * fa)
            d.text((W // 2, 250), "Primavera del 300 a. C.", font=f_intro, fill=(*INK, a), anchor="mm")
            d.text((W // 2, 335), f"{len(founders)} personas salen de Alto do Castro para fundar Castrolandín",
                   font=f_intro2, fill=(*INK_2, a), anchor="mm")
            cols = 4
            per = (len(founders) + cols - 1) // cols
            for i, p in enumerate(founders):
                na = min(1.0, max(0.0, (t - 2.0 - i * 0.12) / 0.6)) * fa
                c, r = divmod(i, per)
                x = W // 2 - 690 + c * 360
                y = 430 + r * 40
                d.text((x, y), f"{p.name or '?'}, {run.age_on(p, start)}", font=f_names,
                       fill=(*INK, int(255 * na)))
            img.alpha_composite(layer)
        elif t < intro_s + main_s:
            tm = (t - intro_s) / main_s
            day = start + int(tm * days)
            fade = min(1.0, (t - intro_s) / 0.8)
            draw_main(img, day, fade)
        else:
            to = t - intro_s - main_s
            draw_main(img, end, 1.0)
            dim = Image.new("RGBA", (W, H), (0, 0, 0, int(232 * min(1.0, to / 1.2))))
            img.alpha_composite(dim)
            layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
            d = ImageDraw.Draw(layer)
            fa = min(1.0, max(0.0, (to - 0.8) / 1.0)) * min(1.0, max(0.0, (outro_s - to) / 0.8))
            a = int(255 * fa)
            d.text((W // 2, 260), f"{args.anios} años después", font=f_intro, fill=(*INK, a), anchor="mm")
            d.text((W // 2, 345), f"Castrolandín: {series[CASTRO][-1]} personas · Alto do Castro: {series[ALTO][-1]}",
                   font=f_intro2, fill=(*INK_2, a), anchor="mm")
            lines = [
                "Cada nombre es una persona de la simulación, con sus padres, su pareja y su edad:",
                f"la salida real del núcleo galsim (semilla {args.semilla}), sin retoques.",
                "Aún no se simulan el trabajo, la comida, las casas ni las emociones (hitos H1.2–H1.6),",
                "y la imagen es un render fijo del castro de piedra hacia el 50 a. C.: en el 300 a. C. no lo había.",
                "",
                "Relieve: MDT05 del IGN · Planta: ortofoto PNOA (IGN, CC BY 4.0) y Parcero-Oubiña et al. 2009",
            ]
            for i, line in enumerate(lines):
                d.text((W // 2, 470 + i * 44), line, font=f_label if i < 4 else f_axis,
                       fill=(*(INK if i < 4 else INK_3), a), anchor="mm")
            img.alpha_composite(layer)
        # Fixed caption (Iria's veto 15-12): the background is the stone castro c. 50 BCE, not the founding.
        cap = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        dc = ImageDraw.Draw(cap)
        bx = dc.textbbox((W - 48, H - 40), CAPTION, font=f_caption, anchor="rd")
        dc.rounded_rectangle((bx[0] - 16, bx[1] - 10, bx[2] + 16, bx[3] + 10), radius=10, fill=(0, 0, 0, 170))
        dc.text((W - 48, H - 40), CAPTION, font=f_caption, fill=(*INK, 255), anchor="rd")
        img.alpha_composite(cap)
        if ff is None:
            out = Path(args.salida).with_suffix("").as_posix() + f"-{fi / fps:05.1f}s.png"
            img.convert("RGB").save(out)
            print("saved", out)
            continue
        ff.stdin.write(img.convert("RGB").tobytes())
        if fi % 300 == 0:
            print(f"frame {fi}/{total}", flush=True)
    if ff is None:
        return 0
    ff.stdin.close()
    ff.wait()
    print("written", args.salida, total, "frames")
    return ff.returncode


if __name__ == "__main__":
    sys.exit(main())
