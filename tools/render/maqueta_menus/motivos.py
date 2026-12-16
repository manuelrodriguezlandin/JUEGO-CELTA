"""Decorative motifs and material textures of the warm interface (decision 0042 §2, menus.md §20.1),
drawn here as SVG: own procedural drawing, nothing traced from photos or other games.

Castro repertoire accepted by Iria for the interface (historia/04-hierro-castreno/
decoracion-y-objetos-personales.md §1.2): rope moulding (sogueado), two-strand plait (trenzado,
a continuous band with no cut ends), six-petal compass rosette, curvilinear triskele, concentric
circles and stamped circles. Never drawn: swastikas, tetraskele, four-armed whirl (§1.5), uncials.

Option b of question 15 (insular "Celtic knot", 7th-9th c. AD): a ribbon interlace with closed
loops and a trefoil knot, written to files ending in "-licencia" and only used on the comparison
sheet of the mock-up, labelled "licencia, solo muestra".

  python3 tools/render/maqueta_menus/motivos.py     # writes tools/render/maqueta_menus/motivos/*.svg
Standard library only.
"""
import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "motivos")

# Carved oak: groove, body, highlight (same in every band so they sit on the same frame).
GROOVE, BODY, LIGHT, BACK = "#24160b", "#7d5a39", "#b48c5e", "#3b2818"


def svg(w, h, body, extra_defs=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            f'{"<defs>" + extra_defs + "</defs>" if extra_defs else ""}{body}</svg>')


def pts(points):
    return " ".join(f"{x:.2f},{y:.2f}" for x, y in points)


def poly(points, stroke, width, opacity=1.0, cap="round"):
    return (f'<polyline points="{pts(points)}" fill="none" stroke="{stroke}" stroke-width="{width}" '
            f'stroke-linecap="{cap}" stroke-linejoin="round" opacity="{opacity}"/>')


def strand(points, w=3.6, cap="round"):
    """A carved strand: dark groove all round, rounded body, a light edge on top."""
    hi = [(x, y - w * 0.18) for x, y in points]
    return (poly(points, GROOVE, w + 1.8, cap=cap) + poly(points, BODY, w, cap=cap)
            + poly(hi, LIGHT, w * 0.32, 0.75, cap=cap))


# ------------------------------------------------------------------ castro repertoire (option a)
def sogueado(vertical=False):
    """Rope moulding: S-shaped ridges running across the band, like a twisted cord."""
    W, H = 9, 16
    shade = ('<linearGradient id="s" x1="0" y1="0" x2="0" y2="1">'
             '<stop offset="0" stop-color="#000" stop-opacity=".45"/>'
             '<stop offset=".45" stop-color="#fff" stop-opacity=".10"/>'
             '<stop offset="1" stop-color="#000" stop-opacity=".55"/></linearGradient>')
    body = f'<rect width="{W}" height="{H}" fill="{BODY}"/>'
    for dx in (-W, 0, W):
        c = lambda o: f"M{o + dx:.1f},{H} C{o + dx + 2:.1f},{H - 5} {o + dx + 7:.1f},5 {o + dx + 9:.1f},0"
        body += f'<path d="{c(6.2)}" fill="none" stroke="#000" stroke-opacity=".35" stroke-width="2.6"/>'
        body += f'<path d="{c(1.9)}" fill="none" stroke="{LIGHT}" stroke-opacity=".7" stroke-width="1.3"/>'
        body += f'<path d="{c(0)}" fill="none" stroke="{GROOVE}" stroke-width="1.5"/>'
    body += f'<rect width="{W}" height="{H}" fill="url(#s)"/>'
    if vertical:
        return svg(H, W, f'<g transform="translate({H},0) rotate(90)">{body}</g>', shade)
    return svg(W, H, body, shade)


def sine(x0, x1, y0, amp, period, phase=0.0, n=48):
    return [(x0 + (x1 - x0) * i / n,
             y0 + amp * math.sin(2 * math.pi * (x0 + (x1 - x0) * i / n) / period + phase)) for i in range(n + 1)]


def trenzado(vertical=False):
    """Two-strand plait (guilloche): continuous strands over and under, no ends, no knots."""
    P, H = 24, 16
    y0, amp = H / 2, 4.6
    body = f'<rect width="{P}" height="{H}" fill="{BACK}"/>'
    a = sine(-P, 2 * P, y0, -amp, P)
    b = sine(-P, 2 * P, y0, amp, P)
    body += strand(a) + strand(b)
    # Over pieces around each crossing: a over b at x = P/2 (+kP), b over a at x = kP.
    for k in range(-1, 2):
        body += strand(sine(k * P + P / 2 - 5, k * P + P / 2 + 5, y0, -amp, P, n=12), cap="butt")
        body += strand(sine(k * P - 5, k * P + 5, y0, amp, P, n=12), cap="butt")
    if vertical:
        return svg(H, P, f'<g transform="translate({H},0) rotate(90)">{body}</g>')
    return svg(P, H, body)


def roseta(size=64, ring=True):
    """Six-petal rosette traced with a compass (the 'rosácea' of the stones)."""
    c = size / 2
    r = size * 0.36
    out = ""
    if ring:
        out += (f'<circle cx="{c}" cy="{c}" r="{r + 4.2}" fill="{BACK}" stroke="{GROOVE}" stroke-width="2.6"/>'
                f'<circle cx="{c}" cy="{c}" r="{r + 4.2}" fill="none" stroke="{LIGHT}" stroke-width=".9" '
                f'stroke-opacity=".6" transform="translate(0,-.8)"/>')
    for k in range(6):
        a = math.radians(60 * k - 90)
        vx, vy = c + r * math.cos(a), c + r * math.sin(a)
        d = f"M{c},{c} A{r},{r} 0 0 1 {vx:.2f},{vy:.2f} A{r},{r} 0 0 1 {c},{c}Z"
        out += f'<path d="{d}" fill="{BODY}" stroke="{GROOVE}" stroke-width="1.6" stroke-linejoin="round"/>'
        # light edge on the upper side of each petal
        out += (f'<path d="M{c},{c} A{r},{r} 0 0 1 {vx:.2f},{vy:.2f}" fill="none" stroke="{LIGHT}" '
                f'stroke-width=".8" stroke-opacity=".7" transform="translate(0,-.6)"/>')
    out += f'<circle cx="{c}" cy="{c}" r="{size * 0.05:.2f}" fill="{GROOVE}"/>'
    return svg(size, size, out)


def trisquel(size=64):
    """Curvilinear triskele: three spirals joined at the centre, all turning the same way, with
    round ends and no angles (Iria §1.5: never the angular 'three sevens')."""
    c = size / 2
    s = size / 64
    d = 11.5 * s                       # distance from the centre to the eye of each spiral
    out = f'<circle cx="{c}" cy="{c}" r="{28 * s}" fill="{BACK}" stroke="{GROOVE}" stroke-width="2.6"/>'
    for k in range(3):
        th = math.radians(-90 + 120 * k)
        ex, ey = c + d * math.cos(th), c + d * math.sin(th)
        arm = []
        turns = 1.55 * 2 * math.pi
        for i in range(90):
            phi = turns * i / 89
            r = d * (1 - 0.80 * phi / turns)
            a = th + math.pi - phi        # starts at the centre and winds round the eye
            arm.append((ex + r * math.cos(a), ey + r * math.sin(a)))
        out += strand(arm, 4.2 * s)
    out += f'<circle cx="{c}" cy="{c}" r="{3.0 * s}" fill="{BODY}" stroke="{GROOVE}" stroke-width="1.4"/>'
    return svg(size, size, out)


def circulos(size=40):
    """Concentric circles with a dot: the motif that is also on incised pottery of the year 1."""
    c = size / 2
    out = f'<circle cx="{c}" cy="{c}" r="{c - 2}" fill="{BACK}" stroke="{GROOVE}" stroke-width="2.4"/>'
    for r, wd in ((c - 7, 1.6), (c - 12, 1.4)):
        out += (f'<circle cx="{c}" cy="{c}" r="{r}" fill="none" stroke="{GROOVE}" stroke-width="{wd + 1}"/>'
                f'<circle cx="{c}" cy="{c - .6}" r="{r}" fill="none" stroke="{LIGHT}" stroke-width=".7" stroke-opacity=".7"/>')
    out += f'<circle cx="{c}" cy="{c}" r="2.6" fill="{GROOVE}"/>'
    return svg(size, size, out)


def estampillas():
    """A band of stamped circles with a dot, as on the stamped pottery (tile 14 x 10)."""
    out = (f'<rect width="14" height="10" fill="none"/>'
           f'<circle cx="7" cy="5" r="3.3" fill="none" stroke="{GROOVE}" stroke-width="1.6"/>'
           f'<circle cx="7" cy="4.5" r="3.3" fill="none" stroke="{LIGHT}" stroke-width=".6" stroke-opacity=".6"/>'
           f'<circle cx="7" cy="5" r="1" fill="{GROOVE}"/>')
    return svg(14, 10, out)


def cordel_esquina(size=34):
    """A corner lashed with cord: four turns crossing the joint of the frame."""
    out = ""
    for k in range(4):
        o = 8 + k * 4.6
        d = f"M{o},1 L1,{o}"
        out += (f'<path d="{d}" stroke="#20160b" stroke-width="4.2" stroke-linecap="round"/>'
                f'<path d="{d}" stroke="#a88c5f" stroke-width="2.6" stroke-linecap="round"/>'
                f'<path d="{d}" stroke="#6e5634" stroke-width="2.6" stroke-linecap="round" stroke-dasharray="1.1 1.7"/>')
    return svg(size, size, out)


# ------------------------------------------------------------------ materials (procedural noise)
def turb(name, w, h, freq, octaves, matrix, seed=3):
    return svg(w, h, f'<rect width="{w}" height="{h}" filter="url(#{name})"/>',
               f'<filter id="{name}" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">'
               f'<feTurbulence type="fractalNoise" baseFrequency="{freq}" numOctaves="{octaves}" seed="{seed}" '
               f'stitchTiles="stitch"/><feColorMatrix type="matrix" values="{matrix}"/></filter>')


# Colour matrices map the noise (in R) onto a material ramp: R' = a*R + b and so on.
def ramp(lo, hi, alpha=1.0):
    lo = [int(lo[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    hi = [int(hi[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    rows = []
    for k in range(3):
        g = (hi[k] - lo[k]) * 1.8
        rows.append(f"{g:.3f} 0 0 0 {lo[k] - g * 0.22:.3f}")
    rows.append(f"0 0 0 0 {alpha}")
    return " ".join(rows)


def materials():
    return {
        # Oak with the grain along the board (frames, buttons, the bottom bar).
        "roble-h": turb("w", 512, 64, "0.0035 0.16", 4, ramp("#4a3019", "#8e663e")),
        "roble-v": turb("w", 64, 512, "0.16 0.0035", 4, ramp("#4a3019", "#8e663e")),
        # Light oak for the tokens and hanging tablets (dark carving reads on it).
        "roble-claro": turb("w", 256, 256, "0.004 0.12", 4, ramp("#c09a6c", "#e6cda4")),
        # Wool: a faint heather in the yarn under the twill drawn in CSS.
        "lana": turb("l", 256, 256, "0.9 0.35", 2, ramp("#2a1d13", "#3f2c1d")),
        # Leather: mottled tan.
        "cuero": turb("c", 256, 256, "0.035", 4, ramp("#3f2513", "#6c4527")),
        # Tanned hide for the map and the "Tú" sheet: pale, uneven.
        "piel": turb("p", 512, 512, "0.012", 5, ramp("#b49670", "#e2cba3")),
        # Bone: creamy with faint pores.
        "hueso": turb("h", 128, 128, "0.08 0.02", 3, ramp("#d8cbab", "#f5ecd8")),
        # Field notebook (the códice): squared paper, the voice of today.
        "cuaderno": svg(24, 24, '<rect width="24" height="24" fill="#ece5d3"/>'
                                '<path d="M24 0 V24 M0 24 H24" stroke="#9fb3c2" stroke-opacity=".45" stroke-width="1"/>'),
    }


# ------------------------------------------------------------------ option b: insular interlace
def ribbon(points, w=4.2, cap="round"):
    """Insular ribbon: dark edge, light band and a dark centre line (the double-line strap)."""
    return (poly(points, "#1b1209", w + 2.2, cap=cap) + poly(points, "#c9a56b", w, cap=cap)
            + poly(points, "#1b1209", 0.9, cap=cap))


def _crossings(curves):
    """Self and mutual crossings of polylines: list of (curve, index, t) pairs per crossing."""
    segs = []
    for ci, c in enumerate(curves):
        for i in range(len(c) - 1):
            segs.append((ci, i, c[i], c[i + 1]))
    out = []
    for a in range(len(segs)):
        for b in range(a + 1, len(segs)):
            ca, ia, p1, p2 = segs[a]
            cb, ib, q1, q2 = segs[b]
            if ca == cb and abs(ia - ib) <= 1:
                continue
            if ca == cb and {ia, ib} == {0, len(curves[ca]) - 2} and curves[ca][0] == curves[ca][-1]:
                continue
            d = (p2[0] - p1[0]) * (q2[1] - q1[1]) - (p2[1] - p1[1]) * (q2[0] - q1[0])
            if abs(d) < 1e-9:
                continue
            t = ((q1[0] - p1[0]) * (q2[1] - q1[1]) - (q1[1] - p1[1]) * (q2[0] - q1[0])) / d
            u = ((q1[0] - p1[0]) * (p2[1] - p1[1]) - (q1[1] - p1[1]) * (p2[0] - p1[0])) / d
            if 0 <= t < 1 and 0 <= u < 1:
                out.append(((ca, ia + t), (cb, ib + u)))
    return out


def interlace(curves, w=4.2):
    """Draw curves as ribbons with alternating over and under along each curve."""
    xs = _crossings(curves)
    over = {}
    for ci in range(len(curves)):
        events = sorted([(pa[1], k, 0) for k, (pa, pb) in enumerate(xs) if pa[0] == ci] +
                        [(pb[1], k, 1) for k, (pa, pb) in enumerate(xs) if pb[0] == ci])
        parity = None
        for pos, k, side in events:
            if k in over:
                parity = (over[k] == side)
                break
        flip = True if parity is None else parity
        for n, (pos, k, side) in enumerate(events):
            mine = flip if n % 2 == 0 else not flip
            if k not in over:
                over[k] = side if mine else 1 - side
    out = "".join(ribbon(c, w) for c in curves)
    for k, (pa, pb) in enumerate(xs):
        ci, pos = (pa if over[k] == 0 else pb)
        c = curves[ci]
        i = int(pos)
        piece = c[max(0, i - 2): i + 4]
        out += ribbon(piece, w, cap="butt")
    return out


def entrelazado_licencia(vertical=False):
    """Band of option b: two ribbons crossing like a plait, plus a closed loop in every lobe."""
    P, H = 40, 24
    a = sine(-P, 2 * P, H / 2, -7.5, P, n=150)
    b = sine(-P, 2 * P, H / 2, 7.5, P, n=150)
    loops = []
    for k in range(-2, 5):
        cx = k * P / 2 + P / 4
        loops.append([(cx + 5.2 * math.cos(2 * math.pi * i / 36), H / 2 + 5.2 * math.sin(2 * math.pi * i / 36))
                      for i in range(37)])
    body = f'<rect width="{P}" height="{H}" fill="#2a1f14"/>' + interlace([a, b] + loops, 3.2)
    if vertical:
        return svg(H, P, f'<g transform="translate({H},0) rotate(90)">{body}</g>')
    return svg(P, H, body)


def triquetra_licencia(size=64):
    """Trefoil knot as a triquetra with its ring: the emblem of option b."""
    c = size / 2
    s = size / 64 * 6.0
    knot = [(c + s * (math.sin(t) + 2 * math.sin(2 * t)), c + s * (math.cos(t) - 2 * math.cos(2 * t)) + 1.5)
            for t in [2 * math.pi * i / 240 for i in range(241)]]
    body = f'<circle cx="{c}" cy="{c}" r="{c - 1}" fill="#2a1f14"/>' + interlace([knot], 3.6)
    return svg(size, size, body)


def main():
    os.makedirs(OUT, exist_ok=True)
    files = {"sogueado-h": sogueado(), "sogueado-v": sogueado(True), "trenzado-h": trenzado(),
             "trenzado-v": trenzado(True), "roseta": roseta(), "trisquel": trisquel(), "circulos": circulos(),
             "estampillas": estampillas(), "cordel-esquina": cordel_esquina(),
             "entrelazado-licencia-h": entrelazado_licencia(), "entrelazado-licencia-v": entrelazado_licencia(True),
             "triquetra-licencia": triquetra_licencia()}
    files.update(materials())
    for name, text in files.items():
        with open(os.path.join(OUT, name + ".svg"), "w", encoding="utf-8") as fh:
            fh.write(text + "\n")
    print(len(files), "SVG in", OUT)


if __name__ == "__main__":
    main()
