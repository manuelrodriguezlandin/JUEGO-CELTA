#!/usr/bin/env python3
"""Página de los yacimientos documentados (data/yacimientos.json).

Dibuja un mapa de los castros de Cuntis alrededor de Castrolandín, la cronología
de las fases fechadas con su certeza y una tabla con distancias. Escribe
docs/informes/yacimientos.html. Solo usa la biblioteca estándar.

Uso: python3 tools/informe_yacimientos.py [--html RUTA]
"""
from __future__ import annotations

import argparse
import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import html_report as hr  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HOME = "castrolandin"
PARTNER = "alto_do_castro"
GAME_START = 1 - 300  # 300 a. C., numeración astronómica
CERTAINTY_TEXT = {"consenso": "consenso", "debatido": "debatido", "reconstruccion": "reconstrucción",
                  "equilibrio": "equilibrio"}
COMPASS = ["N", "NE", "E", "SE", "S", "SO", "O", "NO"]

EXTRA_CSS = """
<style>
.chart.site-map { min-width: 0; max-width: 600px; margin: 8px auto; }
.site-map .ring { fill: none; stroke: var(--grid); stroke-dasharray: 4 4; }
.site-map .other { fill: var(--text-2); }
.site-map .label { fill: var(--text); font-size: 14px; }
.site-map .ring-label, .site-map .scale text { fill: var(--text-2); font-size: 12px; }
.site-map .scale line { stroke: var(--text-2); stroke-width: 2; }
.site-map .mark { stroke: var(--surface); stroke-width: 2; }
.timeline .axis line { stroke: var(--grid); }
.timeline .axis text, .timeline .row-label { fill: var(--text-2); font-size: 12px; }
.timeline .row-label.main { fill: var(--text); font-size: 13px; }
.timeline .start line { stroke: var(--text); stroke-width: 1.5; stroke-dasharray: 3 3; }
.timeline .start text { fill: var(--text); font-size: 12px; }
.key { display: flex; flex-wrap: wrap; gap: 16px; font-size: .9rem; margin: 4px 0 12px; align-items: center; }
.key svg { vertical-align: middle; margin-right: 6px; }
</style>
"""


def year_text(year: int) -> str:
    return f"{1 - year} a. C." if year <= 0 else f"{year} d. C."


def load_sites() -> list[dict]:
    doc = json.loads((ROOT / "data" / "yacimientos.json").read_text(encoding="utf-8"))
    return doc["registros"]


def distance(a: dict, b: dict) -> tuple[float, str]:
    dx = a["utm"]["x"] - b["utm"]["x"]
    dy = a["utm"]["y"] - b["utm"]["y"]
    bearing = (math.degrees(math.atan2(dx, dy)) + 360) % 360
    return math.hypot(dx, dy), COMPASS[int((bearing + 22.5) // 45) % 8]


def color_of(site: dict) -> str | None:
    if site["id"] == HOME:
        return "var(--series-1)"
    if site["id"] == PARTNER:
        return "var(--series-2)"
    return None


def site_map(sites: list[dict], home: dict) -> str:
    """Equal-scale map in UTM metres centred on Castrolandín, with distance rings."""
    size, pad = 560, 30
    radius_m = 5300
    scale = (size / 2 - pad) / radius_m
    cx = cy = size / 2

    def at(site: dict) -> tuple[float, float]:
        return (cx + (site["utm"]["x"] - home["utm"]["x"]) * scale,
                cy - (site["utm"]["y"] - home["utm"]["y"]) * scale)

    out = [f'<div class="chart site-map"><svg viewBox="0 0 {size} {size}" role="img" '
           'aria-label="Mapa de los castros de Cuntis alrededor de Castrolandín">']
    for km in (1, 2.5, 5):
        r = km * 1000 * scale
        out.append(f'<circle class="ring" cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}"/>')
        out.append(f'<text class="ring-label" x="{cx + r * 0.71 + 4:.1f}" y="{cy - r * 0.71 - 4:.1f}">'
                   f'{str(km).replace(".", ",")} km</text>')
    # North arrow and scale bar.
    out.append(f'<g class="scale"><text x="{size - 28}" y="24" text-anchor="middle">N</text>'
               f'<line x1="{size - 28}" y1="30" x2="{size - 28}" y2="54"/>'
               f'<line x1="24" y1="{size - 24}" x2="{24 + 1000 * scale:.1f}" y2="{size - 24}"/>'
               f'<text x="24" y="{size - 32}">1 km</text></g>')
    ordered = sorted(sites, key=lambda s: color_of(s) is not None)  # Highlighted marks on top.
    for site in ordered:
        x, y = at(site)
        color = color_of(site)
        metres, direction = distance(site, home)
        altitude = f", {site['altitud_m']} m de altitud" if "altitud_m" in site else ""
        where = "" if site is home else f" · {metres / 1000:.1f} km al {direction} de Castrolandín".replace(".", ",")
        tip = hr._esc(f"{site['nombre']}{altitude}{where}")
        if color:
            out.append(f'<circle class="mark" cx="{x:.1f}" cy="{y:.1f}" r="7" style="fill:{color}">'
                       f"<title>{tip}</title></circle>")
        else:
            out.append(f'<circle class="other mark" cx="{x:.1f}" cy="{y:.1f}" r="5"><title>{tip}</title></circle>')
        left = x > cx + 120
        anchor = "end" if left else "start"
        dx = -10 if left else 10
        dy = 16 if site["id"] == PARTNER else 4
        name = site["nombre"].replace("Castro de ", "").replace("Castro da ", "").replace("Castro ", "")
        weight = ' style="font-weight:650"' if color else ""
        out.append(f'<text class="label" x="{x + dx:.1f}" y="{y + dy:.1f}" text-anchor="{anchor}"{weight}>'
                   f"{hr._esc(name)}</text>")
    out.append("</svg></div>")
    return "".join(out)


def timeline(sites: list[dict]) -> str:
    """Phases of the dated sites as bars; certainty by fill style, not by colour."""
    dated = [s for s in sites if s.get("fases")]
    lo, hi = -599, 150
    width, left, right, row_h, top = 760, 130, 20, 44, 30
    plot_w = width - left - right
    height = top + row_h * len(dated) + 34

    def x_of(year: float) -> float:
        return left + (year - lo) / (hi - lo) * plot_w

    out = [f'<div class="chart-scroll"><div class="chart timeline"><svg viewBox="0 0 {width} {height}" role="img" '
           'aria-label="Fases de ocupación fechadas">']
    out.append('<defs>')
    for site in dated:
        color = color_of(site) or "var(--text-2)"
        out.append(f'<pattern id="hatch-{site["id"]}" width="6" height="6" patternUnits="userSpaceOnUse" '
                   f'patternTransform="rotate(45)"><rect width="6" height="6" fill="var(--surface)"/>'
                   f'<line x1="0" y1="0" x2="0" y2="6" style="stroke:{color}" stroke-width="3"/></pattern>')
    out.append('</defs><g class="axis">')
    for year in range(-500, 151, 100):
        x = x_of(year)
        out.append(f'<line x1="{x:.1f}" y1="{top - 8}" x2="{x:.1f}" y2="{height - 26}"/>'
                   f'<text x="{x:.1f}" y="{height - 8}" text-anchor="middle">{year_text(year)}</text>')
    out.append("</g>")
    for i, site in enumerate(dated):
        y = top + i * row_h
        color = color_of(site) or "var(--text-2)"
        out.append(f'<text class="row-label main" x="{left - 10}" y="{y + 22}" text-anchor="end">'
                   f'{hr._esc(site["nombre"])}</text>')
        for phase in site["fases"]:
            x0, x1 = x_of(phase["desde"]), x_of(phase["hasta"] + 1)
            certainty = phase["certeza"]
            if certainty == "consenso":
                fill = f'style="fill:{color}"'
            elif certainty == "debatido":
                fill = f'fill="url(#hatch-{site["id"]})" style="stroke:{color}" stroke-width="1.5"'
            else:
                fill = f'fill="var(--surface)" style="stroke:{color}" stroke-width="2" stroke-dasharray="4 3"'
            tip = hr._esc(f"{year_text(phase['desde'])} – {year_text(phase['hasta'])} "
                          f"({CERTAINTY_TEXT[certainty]}). {phase.get('nota', '')}")
            out.append(f'<rect x="{x0 + 1:.1f}" y="{y + 8}" width="{max(2.0, x1 - x0 - 2):.1f}" height="22" rx="4" '
                       f"{fill}><title>{tip}</title></rect>")
    xs = x_of(GAME_START)
    out.append(f'<g class="start"><line x1="{xs:.1f}" y1="{top - 14}" x2="{xs:.1f}" y2="{height - 26}"/>'
               f'<text x="{xs + 6:.1f}" y="{top - 16}">inicio de la partida (300 a. C.)</text></g>')
    out.append("</svg></div></div>")
    return "".join(out)


def key() -> str:
    def swatch(kind: str) -> str:
        if kind == "consenso":
            body = '<rect x="1" y="1" width="26" height="12" rx="3" style="fill:var(--text-2)"/>'
        elif kind == "debatido":
            body = ('<defs><pattern id="k-hatch" width="5" height="5" patternUnits="userSpaceOnUse" '
                    'patternTransform="rotate(45)"><line x1="0" y1="0" x2="0" y2="5" style="stroke:var(--text-2)" '
                    'stroke-width="2.5"/></pattern></defs><rect x="1" y="1" width="26" height="12" rx="3" '
                    'fill="url(#k-hatch)" style="stroke:var(--text-2)"/>')
        else:
            body = ('<rect x="1" y="1" width="26" height="12" rx="3" fill="none" style="stroke:var(--text-2)" '
                    'stroke-width="2" stroke-dasharray="4 3"/>')
        return f'<span><svg width="28" height="14">{body}</svg>{CERTAINTY_TEXT[kind]}</span>'

    return '<div class="key">' + "".join(swatch(k) for k in ("consenso", "debatido", "reconstruccion")) + "</div>"


def write_html(path: Path) -> None:
    sites = load_sites()
    by_id = {s["id"]: s for s in sites}
    home, partner = by_id[HOME], by_id[PARTNER]
    metres, direction = distance(partner, home)
    undated = sum(1 for s in sites if not s.get("fases"))

    body = [EXTRA_CSS]
    body.append(
        "<p>Los castros documentados que el juego colocará en el mapa, leídos de <code>data/yacimientos.json</code>. "
        "Castrolandín es el castro del jugador; Alto do Castro, el castro del que sale el grupo fundador y su socio "
        "principal. Los demás salen del inventario de castros de Cuntis de 2002: están localizados pero "
        "<b>sin excavar ni fechar</b>, así que si estaban habitados hacia el 300 a. C. es una reconstrucción.</p>")
    body.append('<div class="tiles">'
                + hr.tile("Castros documentados", str(len(sites)), f"{undated} sin fechar")
                + hr.tile("Alto do Castro", f"{metres / 1000:.1f} km".replace(".", ","),
                          f"al {direction} de Castrolandín; sus excavadores hablan de «apenas 750 metros»")
                + hr.tile("Fases fechadas de Alto do Castro", "3", "ss. V–I a. C., por carbono 14 y cerámica")
                + "</div>")
    body.append("<h2>Mapa</h2>")
    body.append('<div class="legend"><span style="--c:var(--series-1)">Castrolandín</span>'
                '<span style="--c:var(--series-2)">Alto do Castro</span>'
                '<span style="--c:var(--text-2)">Otros castros de Cuntis (sin fechar)</span></div>')
    body.append(site_map(sites, home))
    body.append('<p class="note">Coordenadas UTM del huso 29 publicadas en las hojas 1:25 000, sin datum declarado '
                "(probablemente ED50, a unos 200 m del actual ETRS89; las distancias entre castros no cambian). "
                "Pasa el ratón por un punto para ver su altitud y su distancia. El relieve real llegará con el "
                "modelo digital del terreno.</p>")
    body.append("<h2>Cronología</h2>")
    body.append(key())
    body.append(timeline(sites))
    body.append(
        '<p class="note">El relleno indica la certeza de cada fase. Entre las fases de Alto do Castro hubo '
        "abandonos de duración desconocida. La fase de Castrolandín del s. IV–III a. C. es «debatido»: la propone "
        "un póster de 2015 sin base publicada que hayamos localizado; es la fecha que usa la partida (ADR 0009). "
        "Sus excavadores ven la ocupación de Castrolandín como «claramente sucesiva» a la de Alto do Castro.</p>")
    body.append("<h2>Tabla</h2>")
    rows = []
    for site in sorted(sites, key=lambda s: distance(s, home)[0]):
        m, d = distance(site, home)
        rows.append([site["nombre"], ", ".join(site.get("otros_nombres", [])) or "—",
                     f"{site['altitud_m']} m" if "altitud_m" in site else "—",
                     "—" if site is home else f"{m / 1000:.1f} km {d}".replace(".", ","),
                     "sí" if site.get("fases") else "no"])
    body.append('<div class="scroll">' + hr.data_table(
        ["Castro", "Otros nombres", "Altitud", "Desde Castrolandín", "Fechado"], rows) + "</div>")
    body.append('<p class="note">Fuentes: Cobas Fernández y Parcero Oubiña (2006), <i>TAPA</i> 37; Ayán Vila '
                "(coord., 2002), <i>TAPA</i> 29; Parcero Oubiña (2000). Fichas completas en "
                "<code>docs/historia/castros/</code>. Reproducir: <code>python3 tools/informe_yacimientos.py</code>.</p>")
    path.write_text(hr.page("Yacimientos de Cuntis", "Castrolandín, Alto do Castro y sus vecinos documentados",
                            "".join(body)), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--html", default=str(ROOT / "docs" / "informes" / "yacimientos.html"))
    args = parser.parse_args()
    write_html(Path(args.html))
    print(f"Informe: {args.html}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
