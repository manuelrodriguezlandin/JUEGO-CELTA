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
import random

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


# ---------------------------------------------------------------------------------------------------------------
# v5i (17-12): the granite lintel of the El común header (granito-cabecera) and, apart, a slate variant with a
# fossil (cabecera-pizarra-fosil) that is NOT used in the mock-up (Castrolandín is granite; the director decides).
# Geology after Iria (docs/historia/castros/castrolandin.md §1.3 and her note of 17-12): medium to coarse grain,
# grey glassy quartz, white or cream feldspar, white mica that glints and black mica; a pale quartz or aplite vein and
# a little rust in the cracks; no big feldspar crystals (not checked in Cuntis). Crustose lichens grey, white and
# yellow-green, moss in the joints, a touch of orange. Petroglyph of the area (Campo Lameiro, ~12 km): concentric
# rings with a central cup and a groove leaving it, and loose cups; pecked, wide, shallow and worn.
# Everything in relief stays outside the text zone (HEAD_FREE: x ranges with no text, measured on the page).

HEAD_W, HEAD_H = 1600, 66
FACE_Y0, FACE_Y1 = 9, 55                  # the dressed face where the text sits
# x ranges free of text in the header (CSS px of the 1600 px stage), measured with the page laid out:
HEAD_FREE = [(0, 88), (293, 326), (925, 958), (1248, 1276), (1528, 1600)]   # v6: the prestige sits at 1135-1245
# joints between the three blocks: they take the place of the two separators of the header (.vsep, hidden)
HEAD_JOINTS = [309, 941]


def _blob(rng, cx, cy, r, n=14, rough=0.35):
    """An irregular closed blob (lichen thallus, chip, weathering pan)."""
    pts_ = []
    for i in range(n):
        a = 2 * math.pi * i / n
        rr = r * (1 + rough * (rng.random() * 2 - 1))
        pts_.append((cx + rr * math.cos(a), cy + rr * 0.8 * math.sin(a)))
    d = f"M{pts_[0][0]:.1f} {pts_[0][1]:.1f}"
    for i in range(n):
        p0, p1 = pts_[i], pts_[(i + 1) % n]
        mx, my = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2
        d += f" Q{p0[0]:.1f} {p0[1]:.1f} {mx:.1f} {my:.1f}"
    return d + "Z"


def _grain_filter(fid, freq, seed, table, color):
    """Mineral grains as thresholded noise: a flat colour where the noise passes the table."""
    return (f'<filter id="{fid}" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">'
            f'<feTurbulence type="fractalNoise" baseFrequency="{freq}" numOctaves="2" seed="{seed}" result="n"/>'
            f'<feColorMatrix in="n" type="matrix" values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  1 0 0 0 0" result="a"/>'
            f'<feComponentTransfer in="a" result="m"><feFuncA type="discrete" tableValues="{table}"/></feComponentTransfer>'
            f'<feFlood flood-color="{color}"/><feComposite in2="m" operator="in"/></filter>')


def _pecked(rng, path_pts, width=3.4, depth=0.5):
    """A pecked groove: a soft wide shadow, a lit lower lip and the pick marks along it."""
    d = "M" + " L".join(f"{x:.1f} {y:.1f}" for x, y in path_pts)
    out = (f'<path d="{d}" fill="none" stroke="#000" stroke-opacity="{depth}" stroke-width="{width}" '
           f'stroke-linecap="round" stroke-linejoin="round" filter="url(#soft)"/>'
           f'<path d="{d}" fill="none" stroke="#fff3df" stroke-opacity=".10" stroke-width="1" transform="translate(0 1.3)" '
           f'stroke-linecap="round"/>')
    for (x0, y0), (x1, y1) in zip(path_pts, path_pts[1:]):
        seg = math.hypot(x1 - x0, y1 - y0)
        for k in range(max(1, int(seg / 1.6))):
            t = rng.random()
            x, y = x0 + (x1 - x0) * t + rng.gauss(0, 0.6), y0 + (y1 - y0) * t + rng.gauss(0, 0.6)
            out += f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{0.45 + rng.random() * 0.5:.2f}" fill="#0c0a08" fill-opacity="{0.25 + rng.random() * 0.25:.2f}"/>'
    return out


def _ring(cx, cy, r, gap_from=None, gap_to=None, n=64):
    pts_ = []
    for i in range(n + 1):
        a = 2 * math.pi * i / n
        if gap_from is not None and gap_from < a < gap_to:
            continue
        pts_.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts_


def _cup(cx, cy, r):
    return (f'<circle cx="{cx}" cy="{cy}" r="{r + 0.9:.1f}" fill="#000" fill-opacity=".22" filter="url(#soft)"/>'
            f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="url(#cup)"/>'
            f'<path d="M{cx - r * 0.8:.1f} {cy + r * 0.55:.1f} A{r} {r} 0 0 0 {cx + r * 0.8:.1f} {cy + r * 0.55:.1f}" '
            f'fill="none" stroke="#fff1da" stroke-opacity=".14" stroke-width=".9"/>')


def _free(x, pad=0):
    return any(a + pad <= x <= b - pad for a, b in HEAD_FREE)


def granito_cabecera():
    rng = random.Random(1717)
    W, H = HEAD_W, HEAD_H
    # Outline of the lintel: straight top (it meets the edge of the screen), a chipped lower arris.
    bottom = []
    x = 0.0
    while x < W:
        bottom.append((x, H - 3.2 - abs(rng.gauss(0, 1.1)) - (2.2 if rng.random() < 0.06 else 0)))
        x += 6 + rng.random() * 10
    bottom.append((W, H - 3))
    outline = "M0 0 H1600 V" + f"{H - 3}" + " " + " ".join(f"L{px:.1f} {py:.1f}" for px, py in reversed(bottom)) + " Z"
    defs = ('<clipPath id="stone"><path d="' + outline + '"/></clipPath>'
            '<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation=".7"/></filter>'
            '<filter id="soft3" x="-20%" y="-50%" width="140%" height="200%"><feGaussianBlur stdDeviation="3"/></filter>'
            '<radialGradient id="cup" cx=".45" cy=".4" r=".6"><stop offset="0" stop-color="#0b0907" stop-opacity=".75"/>'
            '<stop offset=".7" stop-color="#14110d" stop-opacity=".45"/><stop offset="1" stop-color="#1d1915" stop-opacity="0"/></radialGradient>'
            '<linearGradient id="arris" x1="0" y1="0" x2="0" y2="1">'
            '<stop offset="0" stop-color="#8c8579"/><stop offset=".12" stop-color="#5d5850"/><stop offset=".5" stop-color="#4b4741"/>'
            '<stop offset=".88" stop-color="#3f3b36"/><stop offset="1" stop-color="#2a2723"/></linearGradient>'
            '<linearGradient id="face" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#16120e" stop-opacity="0"/>'
            '<stop offset=".2" stop-color="#16120e" stop-opacity=".58"/><stop offset=".8" stop-color="#16120e" stop-opacity=".58"/>'
            '<stop offset="1" stop-color="#16120e" stop-opacity="0"/></linearGradient>'
            # one noise posterised into the minerals: biotite (black), quartz (grey, glassy, three tones), feldspar
            # (cream and white); medium to coarse grain, no big feldspar crystals
            '<filter id="gran" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">'
            '<feTurbulence type="fractalNoise" baseFrequency=".16" numOctaves="3" seed="5"/>'
            '<feColorMatrix type="matrix" values="1 0 0 0 0  1 0 0 0 0  1 0 0 0 0  0 0 0 0 1"/>'
            '<feComponentTransfer><feFuncR type="linear" slope="1.9" intercept="-.45"/><feFuncG type="linear" slope="1.9" intercept="-.45"/>'
            '<feFuncB type="linear" slope="1.9" intercept="-.45"/></feComponentTransfer>'
            '<feComponentTransfer><feFuncR type="discrete" tableValues=".20 .34 .38 .42 .45 .48 .52 .60 .68 .74"/>'
            '<feFuncG type="discrete" tableValues=".19 .33 .37 .41 .44 .47 .51 .58 .66 .71"/>'
            '<feFuncB type="discrete" tableValues=".18 .32 .36 .39 .42 .45 .48 .54 .61 .66"/></feComponentTransfer></filter>'
            + _grain_filter("bt", ".7", 13, "0 0 0 0 0 0 0 0 0 0 0 .9", "#151311")
            + '<filter id="fine" x="0" y="0" width="100%" height="100%"><feTurbulence type="fractalNoise" baseFrequency="1.2" '
              'numOctaves="1" seed="21"/><feColorMatrix values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0 0 0 .5 -.2"/></filter>')
    body = f'<g clip-path="url(#stone)"><rect width="{W}" height="{H}" fill="url(#arris)"/>'
    # Three blocks, each a little different in tone.
    edges = [0] + HEAD_JOINTS + [W]
    for i, (a, b) in enumerate(zip(edges, edges[1:])):
        tint = ["#000", "#3a2a1a", "#000"][i]
        body += f'<rect x="{a}" width="{b - a}" height="{H}" fill="{tint}" fill-opacity="{[.0, .07, .05][i]}"/>'
    body += (f'<rect width="{W}" height="{H}" filter="url(#gran)" opacity=".92"/>'
             f'<rect width="{W}" height="{H}" filter="url(#bt)" opacity=".8"/>'
             f'<rect width="{W}" height="{H}" filter="url(#fine)"/>')
    # The dressed face: smoother and darker where the text goes (soft-edged), the live rock only at the arrises.
    body += (f'<rect x="0" y="{FACE_Y0}" width="{W}" height="{FACE_Y1 - FACE_Y0}" fill="url(#face)"/>'
             f'<rect x="88" y="{FACE_Y0 + 5}" width="{W - 180}" height="{FACE_Y1 - FACE_Y0 - 10}" fill="#16120e" opacity=".32" filter="url(#soft3)"/>')
    # Lit top arris (the light comes from above) and a shadowed lower one.
    body += (f'<rect width="{W}" height="1.4" fill="#cfc6b6" opacity=".35"/>'
             f'<rect y="{H - 9}" width="{W}" height="9" fill="#000" opacity=".22" filter="url(#soft)"/>')
    # A natural weathering pan (pía) on the top arris of the third block: a soft hollow, not a carving.
    body += f'<path d="{_blob(rng, 1566, 3.5, 7, 16, .25)}" fill="#1b1814" opacity=".35" filter="url(#soft)"/>'
    # Joints between blocks: a dark irregular seam with moss in it, a hair of rust in a crack nearby.
    for jx in HEAD_JOINTS:
        pts_ = [(jx + rng.gauss(0, .8), y) for y in range(0, H + 1, 6)]
        d = "M" + " L".join(f"{px:.1f} {py}" for px, py in pts_)
        body += (f'<path d="{d}" stroke="#0a0806" stroke-width="2.6" fill="none" opacity=".9"/>'
                 f'<path d="{d}" stroke="#d8cfbf" stroke-width=".7" fill="none" opacity=".25" transform="translate(1.6 0)"/>')
        for y0 in (2, H - 10):
            for k in range(9):
                mx, my = jx + rng.gauss(0, 2.2), y0 + rng.random() * 7
                body += (f'<circle cx="{mx:.1f}" cy="{my:.1f}" r="{0.9 + rng.random() * 1.3:.1f}" '
                         f'fill="{rng.choice(["#4f5a24", "#5d6b2b", "#3f4a1d", "#6f7d35"])}" opacity=".9"/>')
    crack = [(950, H - 4), (954, H - 14), (951, H - 22), (956, H - 30)]
    d = "M" + " L".join(f"{px} {py}" for px, py in crack)
    body += (f'<path d="{d}" stroke="#8a4a1c" stroke-width="3.2" fill="none" opacity=".35" filter="url(#soft)"/>'
             f'<path d="{d}" stroke="#0d0a07" stroke-width=".8" fill="none"/>')
    # A pale quartz-aplite vein across the third block, in the gap between the prestige and the speed.
    vx = 1262
    pts_ = [(vx + 5 * math.sin(y / 9.0) + (y - H / 2) * 0.22 + rng.gauss(0, .4), y) for y in range(-2, H + 3, 3)]
    d = "M" + " L".join(f"{px:.1f} {py}" for px, py in pts_)
    body += (f'<path d="{d}" stroke="#2b2722" stroke-width="5" fill="none" opacity=".35" filter="url(#soft)"/>'
             f'<path d="{d}" stroke="#bdb6a8" stroke-width="3.4" fill="none" opacity=".62"/>'
             f'<path d="{d}" stroke="#d9d3c6" stroke-width="1.6" fill="none" opacity=".5" stroke-dasharray="7 2 11 3 5 2" transform="translate(-.5 0)"/>')
    # White mica glints (muscovite) only outside the text: on the arrises and in the free ranges.
    for k in range(200):
        mx, my = rng.random() * W, rng.random() * H
        if not (_free(mx, 4) or my < FACE_Y0 - 2 or my > FACE_Y1 + 2):
            continue
        a = rng.random() * 180
        body += (f'<rect x="{mx:.1f}" y="{my:.1f}" width="{0.7 + rng.random() * 0.9:.1f}" height=".7" fill="#fbf8ef" '
                 f'opacity="{0.3 + rng.random() * 0.45:.2f}" transform="rotate({a:.0f} {mx:.1f} {my:.1f})"/>')
    # Petroglyph at the left end: three rings, central cup and a groove leaving it downwards (pecked, worn).
    cx, cy = 42, 31
    glyph = _cup(cx, cy, 3.1)
    glyph += _pecked(rng, _ring(cx, cy, 8.0, 1.25, 1.95))
    glyph += _pecked(rng, _ring(cx, cy, 13.5, 1.30, 1.85))
    glyph += _pecked(rng, _ring(cx, cy, 19.0, 1.35, 1.80))
    glyph += _pecked(rng, [(cx + 0.6, cy + 3.5), (cx + 1.2, cy + 12), (cx + 2.4, cy + 22), (cx + 4.5, cy + 32)], 2.8)
    body += f'<g opacity=".95">{glyph}</g>'
    # Loose cups at the right end.
    for ux, uy, ur in ((1552, 26, 2.6), (1569, 36, 2.2), (1546, 42, 1.9)):
        body += _cup(ux, uy, ur)
    # Crustose lichens: grey-white and pale grey-green crusts with dark fruits, a yellow-green map lichen with its black
    # rim, a single small orange spot. Only on the arrises and the free ranges.
    lich = [(14, 57, 6, "crust", .8), (72, 6, 4.5, "green", .75), (1590, 50, 8, "crust", .78),
            (1584, 13, 5.5, "map", .9), (1536, 58, 4, "green", .7), (1262, 60, 3.5, "crust", .7),
            (318, 6, 3, "map", .85), (931, 59, 3, "crust", .7), (1566, 61, 1.6, "orange", .7)]
    for lx, ly, lr, kind, op in lich:
        if kind == "map":            # Rhizocarpon-like: yellow-green areoles on a black rim and black lines
            body += f'<path d="{_blob(rng, lx, ly, lr + 1.2, 18, .2)}" fill="#1a1714" opacity=".75"/>'
            for k in range(int(lr * 3)):
                ax, ay = lx + rng.gauss(0, lr / 2.4), ly + rng.gauss(0, lr / 3)
                body += f'<path d="{_blob(rng, ax, ay, .9 + rng.random() * .8, 6, .3)}" fill="#a9b247" opacity="{op}"/>'
        elif kind == "orange":       # a single small Xanthoria-like spot
            body += f'<path d="{_blob(rng, lx, ly, lr, 10, .3)}" fill="#c27a2e" opacity="{op}"/>'
        else:                        # crusts: grey-white or pale grey-green, a paler growing rim and dark-disc fruits
            col = "#c4c1b5" if kind == "crust" else "#a3a98b"
            body += (f'<path d="{_blob(rng, lx, ly, lr, 20, .28)}" fill="{col}" opacity="{op * .55:.2f}"/>'
                     f'<path d="{_blob(rng, lx, ly, lr * .75, 16, .25)}" fill="{col}" opacity="{op * .7:.2f}"/>')
            for k in range(int(lr * 1.2)):
                fx, fy = lx + rng.gauss(0, lr / 3), ly + rng.gauss(0, lr / 4)
                body += (f'<circle cx="{fx:.1f}" cy="{fy:.1f}" r=".95" fill="#d8d4c8" opacity=".75"/>'
                         f'<circle cx="{fx:.1f}" cy="{fy:.1f}" r=".55" fill="#5a4c3a" opacity=".85"/>')
    body += "</g>"
    return svg(W, H, body, defs)


def cabecera_pizarra_fosil():
    """Variant for zones of slate (not Castrolandín): dark grey-blue slate with its cleavage and a small crinoid stem
    and a brachiopod, both a little stretched by the metamorphism. Never ammonites (none in Galicia)."""
    rng = random.Random(2424)
    W, H = HEAD_W, HEAD_H
    defs = ('<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation=".6"/></filter>'
            '<linearGradient id="sl" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#4c535a"/><stop offset=".15" stop-color="#363c42"/>'
            '<stop offset=".85" stop-color="#2c3136"/><stop offset="1" stop-color="#1c2024"/></linearGradient>'
            '<filter id="sh" x="0" y="0" width="100%" height="100%"><feTurbulence type="fractalNoise" baseFrequency=".004 .6" '
            'numOctaves="2" seed="4"/><feColorMatrix values="0 0 0 0 .75  0 0 0 0 .8  0 0 0 0 .85  0 0 0 .35 -.1"/></filter>')
    body = f'<rect width="{W}" height="{H}" fill="url(#sl)"/><rect width="{W}" height="{H}" filter="url(#sh)"/>'
    for k in range(9):      # cleavage planes, almost horizontal
        y = 4 + rng.random() * (H - 8)
        body += f'<path d="M0 {y:.1f} L{W} {y + rng.gauss(0, 2):.1f}" stroke="#0e1114" stroke-width=".6" opacity=".45"/>'
    body += f'<rect x="0" y="{FACE_Y0}" width="{W}" height="{FACE_Y1 - FACE_Y0}" fill="#0f1215" opacity=".35"/>'
    # crinoid stem: a row of stacked discs, sheared
    for i in range(9):
        x = 18 + i * 3.4
        y = 22 + i * 2.6
        body += (f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="2.1" ry="3.4" transform="rotate(-28 {x:.1f} {y:.1f})" fill="#5b636a" '
                 f'stroke="#15191c" stroke-width=".6"/>')
    # brachiopod: a ribbed shell, stretched along the cleavage
    bx, by = 66, 40
    body += f'<g transform="translate({bx} {by}) scale(1.25 .8) rotate(-12)">'
    body += '<path d="M0 -8 Q9 -6 10 2 Q6 9 0 9 Q-6 9 -10 2 Q-9 -6 0 -8Z" fill="#59616a" stroke="#15191c" stroke-width=".7"/>'
    for a in range(-60, 61, 15):
        r = math.radians(a)
        body += f'<path d="M0 -7 L{9 * math.sin(r):.1f} {-7 + 15 * math.cos(r):.1f}" stroke="#2a3035" stroke-width=".6"/>'
    body += '</g>'
    return svg(W, H, body, defs)


def main():
    os.makedirs(OUT, exist_ok=True)
    files = {"sogueado-h": sogueado(), "sogueado-v": sogueado(True), "trenzado-h": trenzado(),
             "trenzado-v": trenzado(True), "roseta": roseta(), "trisquel": trisquel(), "circulos": circulos(),
             "estampillas": estampillas(), "cordel-esquina": cordel_esquina(),
             "entrelazado-licencia-h": entrelazado_licencia(), "entrelazado-licencia-v": entrelazado_licencia(True),
             "triquetra-licencia": triquetra_licencia(),
             "granito-cabecera": granito_cabecera(), "cabecera-pizarra-fosil": cabecera_pizarra_fosil()}
    files.update(materials())
    for name, text in files.items():
        with open(os.path.join(OUT, name + ".svg"), "w", encoding="utf-8") as fh:
            fh.write(text + "\n")
    print(len(files), "SVG in", OUT)


if __name__ == "__main__":
    main()
